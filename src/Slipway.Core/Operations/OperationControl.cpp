#include "Slipway.Core/Operations/OperationControl.h"

#include <array>
#include <utility>

#include <combaseapi.h>
#include <wil/result.h>

namespace slipway
{

OperationControl::OperationControl(Report report, Question question)
    : m_report{std::move(report)}, m_question{std::move(question)}
{
}

void OperationControl::Cancel()
{
    m_cancelled.SetEvent();
    std::function<void()> cancelled;
    {
        const std::scoped_lock lock{m_mutex};
        cancelled = std::exchange(m_cancelledWhileWaiting, nullptr);
    }
    if (cancelled)
    {
        cancelled();
    }
}

void OperationControl::WaitForBegin(std::function<void()> cancelled)
{
    {
        const std::scoped_lock lock{m_mutex};
        if (!IsCancelled())
        {
            m_cancelledWhileWaiting = std::move(cancelled);
            return;
        }
    }
    cancelled();
}

bool OperationControl::Begin()
{
    const std::scoped_lock lock{m_mutex};
    return std::exchange(m_cancelledWhileWaiting, nullptr) != nullptr;
}

void OperationControl::Pause(bool isPaused) noexcept
{
    isPaused ? m_running.ResetEvent() : m_running.SetEvent();
}

bool OperationControl::IsCancelled() const noexcept
{
    return m_cancelled.is_signaled();
}

void OperationControl::WaitWhilePaused() const
{
    if (m_running.is_signaled())
    {
        return;
    }
    // Other programs may send messages to all windows, and this thread owns some that nobody sees.
    std::array<HANDLE, 2> events{m_running.get(), m_cancelled.get()};
    DWORD index = 0;
    THROW_IF_FAILED(CoWaitForMultipleHandles(COWAIT_DISPATCH_CALLS | COWAIT_DISPATCH_WINDOW_MESSAGES,
                                             INFINITE, static_cast<ULONG>(events.size()), events.data(),
                                             &index));
}

void OperationControl::Tell(const OperationProgress& progress) const
{
    m_report(progress);
}

void OperationControl::Ask(std::vector<NameClash> clashes, Answer answer) const
{
    m_question(std::move(clashes), std::move(answer));
}

void PostOperation(ShellThread& thread, const std::shared_ptr<OperationControl>& control,
                   std::function<void()> cancelled, std::function<void()> work)
{
    if (!control)
    {
        thread.Post(std::move(work));
        return;
    }
    control->WaitForBegin(std::move(cancelled));
    thread.Post([control, work = std::move(work)] {
        if (control->Begin())
        {
            work();
        }
    });
}

} // namespace slipway
