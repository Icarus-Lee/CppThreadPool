#ifndef THREAD_POOL_H
#define THREAD_POOL_H

#include <condition_variable>
#include <functional>
#include <future>
#include <mutex>
#include <queue>
#include <thread>
#include <vector>

class ThreadPool {
   private:
    std::vector<std::thread>          workers_;
    std::queue<std::function<void()>> tasks_;
    std::mutex                        queue_mutex_;
    std::condition_variable           condition_variable_;
    bool                              stop_;

   public:
    ThreadPool(size_t workers_num) : stop_(false) {
        workers_.reserve(workers_num);
        for (size_t i = 0; i < workers_num; ++i) {
            workers_.emplace_back(std::thread([this] {
                for (;;) {
                    std::function<void()> task;
                    {
                        std::unique_lock lock(queue_mutex_);
                        condition_variable_.wait(
                            lock, [this] { return !this->tasks_.empty() || this->stop_; });
                        if (stop_ && tasks_.empty()) return;
                        task = std::move(tasks_.front());
                        tasks_.pop();
                    }
                    task();
                }
            }));
        }
    }

    template <class Function, class... Arguments>
    auto enqueue(Function&& function, Arguments&&... arguments)
        -> std::future<std::result_of_t<Function(Arguments...)>> {
        using result_type = std::result_of_t<Function(Arguments...)>;
        auto task         = std::make_shared<std::packaged_task<result_type>>(
            std::packaged_task<result_type>(std::bind(std::forward<Function>(function),
                                                      std::forward<Arguments>(arguments)...)));
        std::future<result_type> future = task.get_future();
        {
            std::unique_lock lock(queue_mutex_);
            if (stop_) throw std::runtime_error("ThreadPool Stopped...");
            tasks_.emplace_back(task);
            condition_variable_.notify_one();
        }
        return future;
    }

    ~ThreadPool() {
        {
            std::unique_lock lock(queue_mutex_);
            stop_ = true;
        }
        condition_variable_.notify_all();
        for (auto& worker : workers_) {
            if (worker.joinable()) worker.join();
        }
    }
};

#endif