#include "Slipway.Core/Platform/ShellThread.h"

#include <algorithm>

#include <ole2.h>
#include <utility>
#include <wil/resource.h>
#include <wil/result.h>

namespace slipway
{

ShellThread::ShellThread(UnexpectedErrorHandler onUnexpectedError)
    : m_onUnexpectedError{std::move(onUnexpectedError)}, m_wake{wil::EventOptions::None},
      m_thread{[this](std::stop_token stop) { Run(std::move(stop)); }}
{
}

ShellThread::~ShellThread()
{
    m_thread.request_stop();
    m_wake.SetEvent();
}

void ShellThread::Post(std::function<void()> task)
{
    {
        const std::scoped_lock lock{m_mutex};
        m_tasks.push_back(std::move(task));
    }
    m_wake.SetEvent();
}

void ShellThread::PostLater(std::chrono::milliseconds delay, std::function<void()> task)
{
    {
        const std::scoped_lock lock{m_mutex};
        m_later.push_back({std::chrono::steady_clock::now() + delay, std::move(task)});
    }
    m_wake.SetEvent();
}

DWORD ShellThread::MostWaiting()
{
    const std::scoped_lock lock{m_mutex};
    const auto next = std::ranges::min_element(m_later, {}, &LaterTask::due);
    if (next == m_later.end())
    {
        return INFINITE;
    }
    const auto left =
        std::chrono::ceil<std::chrono::milliseconds>(next->due - std::chrono::steady_clock::now());
    return static_cast<DWORD>(std::max<long long>(0, left.count()));
}

void ShellThread::QueueDueTasks()
{
    const std::scoped_lock lock{m_mutex};
    const auto now = std::chrono::steady_clock::now();
    const auto waiting =
        std::ranges::stable_partition(m_later, [now](const LaterTask& later) { return later.due <= now; });
    for (auto due = m_later.begin(); due != waiting.begin(); ++due)
    {
        m_tasks.push_back(std::move(due->task));
    }
    m_later.erase(m_later.begin(), waiting.begin());
}

void ShellThread::Run(std::stop_token stop)
{
    try
    {
        // Also initializes COM. The clipboard needs OLE.
        THROW_IF_FAILED(OleInitialize(nullptr));
        const auto uninitialize = wil::scope_exit([] { OleUninitialize(); });
        while (!stop.stop_requested())
        {
            const HANDLE wake = m_wake.get();
            THROW_LAST_ERROR_IF(MsgWaitForMultipleObjectsEx(1, &wake, MostWaiting(), QS_ALLINPUT,
                                                            MWMO_INPUTAVAILABLE) == WAIT_FAILED);
            MSG message{};
            while (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE))
            {
                TranslateMessage(&message);
                DispatchMessageW(&message);
            }
            QueueDueTasks();
            while (!stop.stop_requested() && RunNextTask())
            {
            }
        }
    }
    catch (...)
    {
        m_onUnexpectedError();
    }
}

bool ShellThread::RunNextTask()
{
    std::function<void()> task;
    {
        const std::scoped_lock lock{m_mutex};
        if (m_tasks.empty())
        {
            return false;
        }
        task = std::move(m_tasks.front());
        m_tasks.pop_front();
    }
    try
    {
        task();
    }
    catch (...)
    {
        // One failed task must not end the thread for all later ones.
        m_onUnexpectedError();
    }
    return true;
}

} // namespace slipway
