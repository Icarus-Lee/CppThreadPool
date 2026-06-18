// #include "_ThreadPool2.h"
// #include <iostream>
// #include <chrono>
// #include <string>

// // 场景 A：纯粹的耗时无返回值任务
// void slowPrint(int id, const std::string& msg) {
//     std::this_thread::sleep_for(std::chrono::milliseconds(500));
//     // 注意：std::cout 在多线程下虽然不会崩溃，但画面可能会错位，这里只是演示
//     std::cout << "[Task " << id << "] 异步打印: " << msg << std::endl;
// }

// // 场景 B：复杂的带返回值数学计算
// int complexCalculate(int a, int b) {
//     std::this_thread::sleep_for(std::chrono::seconds(1)); // 模拟高密度计算
//     return a * b + 100;
// }

// // 场景 C：中途可能抛出异常的任务
// double dangerousDivide(double dummy) {
//     std::this_thread::sleep_for(std::chrono::milliseconds(200));
//     throw std::runtime_error("后台突发严重异常");
//     return dummy;
// }

// int main() {
//     try {
//         std::cout << "=== 主线程：正在初始化一个拥有 4 个核心线程的线程池 ===" << std::endl;
//         ThreadPool pool(4);

//         // -------------------------------------------------------------
//         // 测试 1：批量提交无返回值任务 (Perfect Forwarding 测试)
//         // -------------------------------------------------------------
//         std::cout << "\n[测试 1] 提交 4 个无返回值异步打印任务..." << std::endl;
//         for (int i = 1; i <= 4; ++i) {
//             pool.enqueue(slowPrint, i, "Hello Modern C++!");
//         }

//         // -------------------------------------------------------------
//         // 测试 2：异步获取计算结果 (std::future & std::packaged_task 测试)
//         // -------------------------------------------------------------
//         std::cout << "\n[测试 2] 提交 2 个高密度计算任务并抽取未来凭证..." << std::endl;
//         auto future1 = pool.enqueue(complexCalculate, 5, 6);  // 期望结果: 5*6 + 100 = 130
//         auto future2 = pool.enqueue(complexCalculate, 10, 10); // 期望结果: 10*10 + 100 = 200

//         std::cout << "主线程：此时不阻塞，我可以继续干别的事..." << std::endl;
//         std::this_thread::sleep_for(std::chrono::milliseconds(100));

//         // 跨线程安全收取期票结果，若没算完主线程会在此处优雅休眠等待
//         std::cout << ">>> 收到 Future1 的计算答案: " << future1.get() << std::endl;
//         std::cout << ">>> 收到 Future2 的计算答案: " << future2.get() << std::endl;

//         // -------------------------------------------------------------
//         // 测试 3：跨线程异常捕获 (第三集群：栈回溯与异常安全测试)
//         // -------------------------------------------------------------
//         std::cout << "\n[测试 3] 提交一个高危任务，验证跨线程异常传递..." << std::endl;
//         auto error_future = pool.enqueue(dangerousDivide, 3.14);

//         try {
//             // 当你在主线程调用 .get() 时，子线程抛出的异常会被无缝传回主线程并在此处炸开！
//             error_future.get();
//         } catch (const std::exception& e) {
//             std::cout << ">>> 主线程成功拦截子线程抛出的异常: " << e.what() << std::endl;
//         }

//         std::cout << "\n=== 主线程结束：离开 main 作用域，准备触发 ThreadPool 析构，优雅停机 ==="
//         << std::endl;
//     } catch (const std::exception& e) {
//         std::cerr << "致命错误: " << e.what() << std::endl;
//     }
//     return 0;
// }

#include <chrono>
#include <future>
#include <iostream>
#include <mutex>
#include <vector>

#include "_ThreadPool3.h"

std::vector<int> vec{1};
std::mutex       mutex;

void push(int val) {
    std::this_thread::sleep_for(std::chrono::milliseconds(1));
    std::unique_lock lock(mutex);
    vec.push_back(val);
}

int main() {
    ThreadPool                     threadPool(5);
    std::vector<std::future<void>> futures;
    for (int i = 0; i < 20; ++i) futures.emplace_back(threadPool.enqueue(push, i));
    // for (int i = 0; i < 6; ++i) futures.emplace_back(threadPool.enqueue(push, 3));
    // for (int i = 0; i < 6; ++i) futures.emplace_back(threadPool.enqueue(push, 4));
    for (auto& future : futures) future.get();
    for (auto x : vec) std::cout << x << ' ';
    std::cout << std::endl;
    return 0;
}