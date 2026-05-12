#include "task_manager.hpp"
#include "logger.hpp"
#include <iostream>

namespace app {

TaskManager::TaskManager() = default;

TaskManager::~TaskManager()
{
    Shutdown();
}

void TaskManager::Initialize()
{
    if (m_initialized.exchange(true))
        return;

    Logger::Info("TaskManager: Initializing background worker thread pool");
    m_workerThread = std::make_unique<std::jthread>([this](std::stop_token stoken) {
        WorkerLoop(stoken);
    });
}

void TaskManager::Shutdown()
{
    if (!m_initialized.exchange(false))
        return;

    Logger::Info("TaskManager: Shutting down worker thread pool");
    if (m_workerThread && m_workerThread->joinable())
    {
        m_workerThread->request_stop();
        m_cv.notify_all();
        m_workerThread->join();
        m_workerThread.reset();
    }
}

void TaskManager::WorkerLoop(std::stop_token stoken)
{
    Logger::Debug("TaskManager: Worker thread started successfully");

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
                Logger::Error(std::string("TaskManager: Uncaught exception in worker task: ") + e.what());
            } catch (...) {
                Logger::Error("TaskManager: Unknown exception in worker task");
            }
        }
    }

    Logger::Debug("TaskManager: Worker thread terminating gracefully");
}

} // namespace app
