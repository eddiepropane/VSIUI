#pragma once

#include <functional>
#include <future>
#include <memory>
#include <mutex>
#include <queue>
#include <thread>
#include <condition_variable>
#include <atomic>

namespace app {

// TaskQueue: single-threaded task queue with future-based result retrieval
// Implements clean std::future return semantics for simple task synchronization
class TaskQueue
{
public:
    TaskQueue();
    ~TaskQueue();

    // Non-copyable, non-movable
    TaskQueue(const TaskQueue&) = delete;
    TaskQueue& operator=(const TaskQueue&) = delete;
    TaskQueue(TaskQueue&&) = delete;
    TaskQueue& operator=(TaskQueue&&) = delete;

    // Initialize worker thread
    void Initialize();

    // Shutdown worker thread cleanly
    void Shutdown();

    // Enqueue a functor/lambda returning a std::future representing its asynchronous result
    template <typename F, typename... Args>
    auto Enqueue(F&& f, Args&&... args) -> std::future<std::invoke_result_t<F, Args...>>
    {
        using return_type = std::invoke_result_t<F, Args...>;

        auto task = std::make_shared<std::packaged_task<return_type()>>(
            std::bind(std::forward<F>(f), std::forward<Args>(args)...)
        );

        std::future<return_type> res = task->get_future();

        {
            std::unique_lock<std::mutex> lock(m_mutex);
            m_tasks.emplace([task]() { (*task)(); });
        }

        m_cv.notify_one();
        return res;
    }

private:
    // Worker loop run by jthread
    void WorkerLoop(std::stop_token stoken);

    std::unique_ptr<std::jthread> m_workerThread;
    std::queue<std::function<void()>> m_tasks;
    std::mutex m_mutex;
    std::condition_variable m_cv;
    std::atomic<bool> m_initialized = false;
};

} // namespace app
