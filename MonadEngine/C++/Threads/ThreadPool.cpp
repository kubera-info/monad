// ##########################################################################
// ### Copyright © Wlodzimierz O. Kubera. Licensed under the MIT License. ###
// ##########################################################################

// Me
#include "stdafx.h"
#include "ThreadPool.h"

// Monad
#include "Kernel/Templates.h"

namespace Monad
{
    using namespace Exceptions;

    namespace Threads
    {
#pragma region ITask

        /// <summary>
        /// Base struct for a task executed by ThreadPool.
        /// </summary>
        /// <param name="ifDelete">
        /// Determines whether the task should be automatically deleted
        /// after execution.
        /// </param>
        ThreadManager::ITask::ITask(
            bool ifDelete) noexcept : c_ifDelete{ifDelete}
        {}

        /// <summary>
        /// Deletes the task if it was created with ownership enabled.
        /// Used after task execution.
        /// </summary>
        void ThreadManager::ITask::Delete() noexcept
        {
            if (c_ifDelete)
                Release();
        }
#pragma endregion

#pragma region WorkerThread

        /// <summary>
        /// Worker thread bound to a ThreadPool instance.
        /// Each worker executes tasks from the shared queue.
        /// </summary>
        ThreadPool::ThreadWorker::ThreadWorker(
            ThreadPool* const threadPool) noexcept : m_threadPool(threadPool)
        {}

        /// <summary>
        /// Entry point for worker thread execution.
        /// Delegates logic to ThreadPool::RoutineWrap().
        /// </summary>
        void ThreadPool::ThreadWorker::Routine()
        {
            m_threadPool->RoutineWrap(m_stopToken);
        }
#pragma endregion

#pragma region ThreadPool
        /// <summary>
        /// Constructs a thread pool with a given number of worker threads.
        /// Each worker is started immediately.
        /// </summary>
        ThreadPool::ThreadPool(
            std::wstring_view const name,
            size_t workersCount)
        {
            if (!Kernel::Between(1ull, 1024ull, workersCount))
                THROW_EXC(
                    Exceptions::OutOfRange,
                    HRESULT_FROM_WIN32(ERROR_INVALID_PARAMETER),
                    L"ThreadPool workers count must be in range [1, 1024]");
            m_threadPool.reserve(workersCount);

            for (size_t i = 0; i < workersCount; ++i)
                m_threadPool.emplace_back(
                                std::make_unique<ThreadWorker>(this))
                    ->RunThread(name);
            MND_LOG(std::wstring(L"ThreadPool created, name ") + std::wstring(name));
        }

        /// <summary>
        /// Gracefully shuts down the thread pool.
        ///
        /// Order of shutdown:
        /// 1. Request stop for all worker threads
        /// 2. Wake them using condition variable
        /// 3. Join all threads
        /// 4. Clear remaining queued tasks
        /// </summary>
        ThreadPool::~ThreadPool()
        {
            // Request stop for all workers.
            m_threadPool.request_stops();
            // Wake all sleeping workers.
            m_ev.notify_all();
            MND_LOG(L"ThreadPool destroyed");
        }

        /// <summary>
        /// Main worker loop.
        ///
        /// Each worker:
        /// - waits for new commands or stop request
        /// - executes task
        /// - handles exceptions
        /// - destroys task if required
        /// </summary>
        inline void ThreadPool::RoutineWrap(
            std::stop_token stopToken)
        {
            while (true)
            {
                ITask* task = nullptr;

                {
                    // Wait until either:
                    //  - a task appears
                    //  - stop is requested
                    auto ul = m_ev.LockingWait(
                        [this, &stopToken]() noexcept
                        {
                            return HasSignal(stopToken);
                        });

                    // Exit condition
                    if (stopToken.stop_requested())
                        break;

                    // Defensive: queue may be empty due to spurious wakeups
                    if (m_taskQueue.empty())
                        continue;

                    task = m_taskQueue.front();
                    m_taskQueue.pop();
                }

                // Execute task safely
                try
                {
                    task->Run();
                }
                MONAD_CATCH;

                // Cleanup if task owns itself
                task->Delete();
            }
        }

        /// <summary>
        /// Determines whether worker should wake up.
        /// </summary>
        /// <returns>
        /// <para>true → if there is pending work or stop was requested</para>
        /// <para>false → otherwise</para>
        /// </returns>
        inline bool ThreadPool::HasSignal(
            std::stop_token stopToken) const noexcept
        {
            return !m_taskQueue.empty() || stopToken.stop_requested();
        }

        /// <summary>
        /// Clears all pending commands from queue.
        /// Tasks are properly released.
        /// </summary>
        ThreadPool::QueueTask::~QueueTask() noexcept
        {
            while (!empty())
            {
                auto const task = front();
                pop();
                task->Delete();
            }
        }

        void ThreadPool::VectorThreads::request_stops() noexcept
        {
            for (auto& thread : *this)
                thread->request_stop();
        }
#pragma endregion

#pragma region ThreadWndMessage
        void ThreadWndMessage::InsertTask(
            ITask* task)
        {
            InsertTasks({task});
        }

        void ThreadWndMessage::DequeueAndRunTask()
        {
            try
            {
                std::lock_guard const lg(m_lockMessageQueue);
                while (!m_taskQueue.empty())
                {
                    auto const task = m_taskQueue.front();
                    m_taskQueue.pop();
                    task->Run();
                    task->Delete();
                }
            }
            MONAD_CATCH;
        }
#pragma endregion
    } // namespace Threads
} // namespace Monad