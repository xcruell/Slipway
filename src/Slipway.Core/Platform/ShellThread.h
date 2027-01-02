#pragma once

#include <chrono>
#include <deque>
#include <functional>
#include <mutex>
#include <stop_token>
#include <thread>
#include <vector>

#include <Windows.h>
#include <wil/resource.h>

namespace slipway
{

// Is called inside a catch block when work on a background thread failed unexpectedly.
using UnexpectedErrorHandler = std::function<void()>;

// A single-threaded apartment with a message loop, as shell extensions of other programs require it.
class ShellThread
{
public:
    explicit ShellThread(UnexpectedErrorHandler onUnexpectedError);
    // Waits for the running task. Tasks that have not started are discarded.
    ~ShellThread();
    ShellThread(const ShellThread&) = delete;
    ShellThread& operator=(const ShellThread&) = delete;

    void Post(std::function<void()> task);
    // Others run meanwhile.
    void PostLater(std::chrono::milliseconds delay, std::function<void()> task);

private:
    struct LaterTask
    {
        std::chrono::steady_clock::time_point due;
        std::function<void()> task;
    };

    void Run(std::stop_token stop);
    [[nodiscard]] bool RunNextTask();
    // Until the next delayed task, for Windows.
    [[nodiscard]] DWORD MostWaiting();
    // Hands over the delayed tasks whose time has come.
    void QueueDueTasks();

    UnexpectedErrorHandler m_onUnexpectedError;
    std::mutex m_mutex;
    std::deque<std::function<void()>> m_tasks;
    std::vector<LaterTask> m_later;
    wil::unique_event m_wake;
    // Last member: the thread uses all others.
    std::jthread m_thread;
};

} // namespace slipway
