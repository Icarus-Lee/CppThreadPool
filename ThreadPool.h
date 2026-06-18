#ifndef THREAD_POOL_HPP
#define THREAD_POOL_HPP

#include <vector>
#include <queue>
#include <memory>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <future>
#include <functional>
#include <stdexcept>

class ThreadPool {
public:
    // 构造函数：启动指定数量的工作线程
    explicit ThreadPool(size_t threads) : stop(false) {
        for (size_t i = 0; i < threads; ++i) {
            // 创建线程并直接放入工作阵列
            workers.emplace_back([this] {
                while (true) {
                    std::function<void()> task;
                    {
                        std::unique_lock<std::mutex> lock(this->queue_mutex);

                        // 第三集群：核心协同指挥。若线程池未停机且队列为空，则进入内核级休眠，防虚假唤醒
                        this->cv.wait(lock, [this] {
                            return this->stop || !this->tasks.empty();
                        });

                        // 若收到停机指令且任务已排空，工作线程优雅退出
                        if (this->stop && this->tasks.empty()) return;

                        // 从队列中截获通用 void() 任务
                        task = std::move(this->tasks.front());
                        this->tasks.pop();
                    } // 🔒 离开大括号，自动释放锁！让工作线程“裸奔”去执行耗时任务，降低锁粒度

                    task(); // 执行包装好的具体业务
                }
            });
        }
    }

    // 终极任务提交函数 (融合了第一、二、三、四集群的精髓)
    template<class F, class... Args>
    auto enqueue(F&& f, Args&&... args)
        -> std::future<std::result_of_t<F(Args...)>>
    {
        // 1. C++14 编译期推导函数返回值类型
        using return_type = std::result_of_t<F(Args...)>;

        // 2. 将函数与参数绑定。用 make_shared 将不可拷贝的 packaged_task 挂在堆上，托管生命周期
        auto task = std::make_shared<std::packaged_task<return_type()>>(
            std::bind(std::forward<F>(f), std::forward<Args>(args)...)
        );

        // 3. 提前抽取“未来凭证(未来取货小票)”准备返回给调用者
        std::future<return_type> res = task->get_future();
        {
            std::unique_lock<std::mutex> lock(queue_mutex);

            // 严禁在已经停止的线程池上继续塞任务
            if (stop) throw std::runtime_error("enqueue on stopped ThreadPool");

            // 类型擦除：利用 Lambda 闭包值捕获智能指针，将 return_type() 擦除并塑造成统一的 void() 放入队列
            tasks.emplace([task]() { (*task)(); });
        }

        // 4. 唤醒一个正在挂起休眠的工作线程起来干活
        cv.notify_one();
        return res;
    }

    // 析构函数：负责安全、严密的善后清场
    ~ThreadPool() {
        {
            std::unique_lock<std::mutex> lock(queue_mutex);
            stop = true; // 开启停机标志
        }
        cv.notify_all(); // 📢 广播通知所有正在休眠的线程“天亮了，该收工了”

        for (std::thread &worker : workers) {
            if (worker.joinable()) {
                worker.join(); // 主线程原地坐下，等待所有子线程把手头的活彻底干完
            }
        }
    }

private:
    std::vector<std::thread> workers;        // 线程发动机阵列
    std::queue<std::function<void()>> tasks; // 类型擦除后的通用任务队列

    std::mutex queue_mutex;                  // 保护队列和stop标志的互斥看门狗
    std::condition_variable cv;              // 内核级线程协同指挥官
    bool stop;                               // 线程池停机控制开关
};

#endif // THREAD_POOL_HPP
