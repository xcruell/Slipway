#include "Slipway.Core/Platform/ShellThread.h"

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
            THROW_LAST_ERROR_IF(MsgWaitForMultipleObjectsEx(1, &wake, INFINITE, QS_ALLINPUT,
                                                            MWMO_INPUTAVAILABLE) == WAIT_FAILED);
            MSG message{};
            while (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE))
            {
                TranslateMessage(&message);
                DispatchMessageW(&message);
            }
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
