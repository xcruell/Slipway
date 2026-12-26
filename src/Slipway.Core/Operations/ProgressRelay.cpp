#include "Slipway.Core/Operations/ProgressRelay.h"

#include <utility>

#include <wil/result.h>

namespace slipway
{

ProgressRelay::ProgressRelay(std::shared_ptr<OperationControl> control, uint64_t bytesBefore,
                             uint64_t bytesAfter)
    : m_control{std::move(control)}, m_bytesBefore{bytesBefore}, m_bytesAfter{bytesAfter}
{
}

bool ProgressRelay::IsCancelled() const noexcept
{
    return m_control->IsCancelled();
}

uint64_t ProgressRelay::AllBytes() const noexcept
{
    return m_allBytes;
}

IFACEMETHODIMP ProgressRelay::UpdateProgress(ULONGLONG points, ULONGLONG allPoints, ULONGLONG bytes,
                                             ULONGLONG allBytes, ULONGLONG items, ULONGLONG allItems) noexcept
try
{
    // Windows calls this between two pieces of a file, so waiting here holds the operation.
    m_control->WaitWhilePaused();
    m_allBytes = allBytes;
    constexpr std::chrono::milliseconds Pause{100};
    const auto now = std::chrono::steady_clock::now();
    if (now - m_lastReport < Pause)
    {
        return S_OK;
    }
    m_lastReport = now;
    OperationProgress progress{.bytes = m_bytesBefore + bytes,
                               .allBytes = m_bytesBefore + allBytes + m_bytesAfter,
                               .items = items,
                               .allItems = allItems};
    // Windows counts first, and has no points until then.
    if (allPoints > 0)
    {
        const double share = static_cast<double>(points) / static_cast<double>(allPoints);
        progress.share = progress.allBytes == 0
                             ? share
                             : (static_cast<double>(m_bytesBefore) + share * static_cast<double>(allBytes)) /
                                   static_cast<double>(progress.allBytes);
    }
    m_control->Tell(progress);
    return S_OK;
}
CATCH_RETURN();

IFACEMETHODIMP ProgressRelay::GetOperationStatus(PDOPSTATUS* status) noexcept
try
{
    // Windows does not follow PDOPS_PAUSED while it copies a file.
    m_control->WaitWhilePaused();
    *status = IsCancelled() ? PDOPS_CANCELLED : PDOPS_RUNNING;
    return S_OK;
}
CATCH_RETURN();

IFACEMETHODIMP ProgressRelay::GetMilliseconds(ULONGLONG* elapsed, ULONGLONG* remaining) noexcept
{
    *elapsed = 0;
    *remaining = 0;
    return S_OK;
}

IFACEMETHODIMP ProgressRelay::StartProgressDialog(HWND, OPPROGDLGF) noexcept
{
    return S_OK;
}

IFACEMETHODIMP ProgressRelay::StopProgressDialog() noexcept
{
    return S_OK;
}

IFACEMETHODIMP ProgressRelay::SetOperation(SPACTION) noexcept
{
    return S_OK;
}

IFACEMETHODIMP ProgressRelay::SetMode(PDMODE) noexcept
{
    return S_OK;
}

IFACEMETHODIMP ProgressRelay::UpdateLocations(IShellItem*, IShellItem*, IShellItem*) noexcept
{
    return S_OK;
}

IFACEMETHODIMP ProgressRelay::ResetTimer() noexcept
{
    return S_OK;
}

IFACEMETHODIMP ProgressRelay::PauseTimer() noexcept
{
    return S_OK;
}

IFACEMETHODIMP ProgressRelay::ResumeTimer() noexcept
{
    return S_OK;
}

} // namespace slipway
