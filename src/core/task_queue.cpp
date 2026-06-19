#include "task_queue.hpp"
#include "logger.hpp"
#include <iostream>

namespace app {

TaskQueue::TaskQueue() = default;

TaskQueue::~TaskQueue()
{
    Shutdown();
}

void TaskQueue::Initialize()
{
    if (m_initialized.exchange(true))
        return;

    Logger::Info("TaskQueue: Initializing background worker thread");
    m_workerThread = std::make_unique<std::jthread>([this](std::stop_token stoken) {
        WorkerLoop(stoken);
    });
}

void TaskQueue::Shutdown()
{
    if (!m_initialized.exchange(false))
        return;

    Logger::Info("TaskQueue: Shutting down worker thread");
    if (m_workerThread && m_workerThread->joinable())
    {
        m_workerThread->request_stop();
        m_cv.notify_all();
        m_workerThread->join();
        m_workerThread.reset();
    }
}

void TaskQueue::WorkerLoop(std::stop_token stoken)
{
    Logger::Debug("TaskQueue: Worker thread started successfully");

    while (!stoken.stop_requested())
    {
        std::function<void()> task;

        {
            std::unique_lock<std::mutex> lock(m_mutex);
            m_cv.wait(lock, [this, &stoken] {
                return stoken.stop_requested() || !m_tasks.empty();
            });

            if (stoken.stop_requested() && m_tasks.empty())
                break;

            if (!m_tasks.empty())
            {
                task = std::move(m_tasks.front());
                m_tasks.pop();
            }
        }

        if (task)
        {
            try {
                task();
            } catch (const std::exception& e) {
                Logger::Error(std::string("TaskQueue: Uncaught exception in worker task: ") + e.what());
            } catch (...) {
                Logger::Error("TaskQueue: Unknown exception in worker task");
            }
        }
    }

    Logger::Debug("TaskQueue: Worker thread terminating gracefully");
}

} // namespace app
