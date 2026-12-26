#pragma once

#include <chrono>
#include <memory>

#include <Windows.h>
#include <ShObjIdl_core.h>
#include <shlobj_core.h>
#include <wrl/implements.h>

#include "Slipway.Core/Operations/OperationControl.h"

namespace slipway
{

// Takes the place of the progress dialog of Windows. Only FileOperationService uses it.
class ProgressRelay
    : public Microsoft::WRL::RuntimeClass<Microsoft::WRL::RuntimeClassFlags<Microsoft::WRL::ClassicCom>,
                                          IOperationsProgressDialog>
{
public:
    // An operation may consist of several parts. The bytes of the others count as well.
    ProgressRelay(std::shared_ptr<OperationControl> control, uint64_t bytesBefore, uint64_t bytesAfter);

    [[nodiscard]] bool IsCancelled() const noexcept;
    // How much this part had to write.
    [[nodiscard]] uint64_t AllBytes() const noexcept;

    IFACEMETHODIMP StartProgressDialog(HWND owner, OPPROGDLGF flags) noexcept override;
    IFACEMETHODIMP StopProgressDialog() noexcept override;
    IFACEMETHODIMP SetOperation(SPACTION action) noexcept override;
    IFACEMETHODIMP SetMode(PDMODE mode) noexcept override;
    IFACEMETHODIMP UpdateProgress(ULONGLONG points, ULONGLONG allPoints, ULONGLONG bytes, ULONGLONG allBytes,
                                  ULONGLONG items, ULONGLONG allItems) noexcept override;
    IFACEMETHODIMP UpdateLocations(IShellItem* source, IShellItem* target,
                                   IShellItem* item) noexcept override;
    IFACEMETHODIMP ResetTimer() noexcept override;
    IFACEMETHODIMP PauseTimer() noexcept override;
    IFACEMETHODIMP ResumeTimer() noexcept override;
    IFACEMETHODIMP GetMilliseconds(ULONGLONG* elapsed, ULONGLONG* remaining) noexcept override;
    IFACEMETHODIMP GetOperationStatus(PDOPSTATUS* status) noexcept override;

private:
    std::shared_ptr<OperationControl> m_control;
    uint64_t m_bytesBefore;
    uint64_t m_bytesAfter;
    uint64_t m_allBytes{};
    std::chrono::steady_clock::time_point m_lastReport;
};

} // namespace slipway
