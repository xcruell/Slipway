#pragma once

#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <vector>

#include <Windows.h>
#include <wil/resource.h>

namespace slipway
{

struct OperationProgress
{
    // From 0 to 1. Empty as long as Windows is still counting.
    std::optional<double> share;
    // 0 if nothing has to be written, for example when moving within a drive.
    uint64_t bytes{};
    uint64_t allBytes{};
    uint64_t items{};
    uint64_t allItems{};
};

// An entry that should go to a place where another one with this name already is.
struct NameClash
{
    struct Entry
    {
        std::wstring path;
        bool isFolder{};
        uint64_t size{};
        // FILETIME: 100 ns steps since 1601, UTC.
        uint64_t modified{};
    };

    Entry incoming;
    Entry existing;
    // Only a file can take the place of a file. Two folders are no clash, their content goes together.
    bool canReplace{};
};

enum class ClashChoice
{
    Skip,
    // The existing file is gone afterwards. Windows does not put it into the recycle bin.
    Replace,
    // The incoming entry gets another name, such as "Text (2).txt".
    KeepBoth,
};

// Follows a running operation, and can hold or cancel it. The operation and its owner share it.
class OperationControl
{
public:
    // Comes from the thread of the operation, a few times per second.
    using Report = std::function<void(const OperationProgress& progress)>;
    // One choice for each clash, or nothing to cancel everything. May be called on any thread.
    using Answer = std::function<void(std::optional<std::vector<ClashChoice>> choices)>;
    // Comes from the thread of the operation before anything has changed. That thread does not wait for the
    // answer.
    using Question = std::function<void(std::vector<NameClash> clashes, Answer answer)>;

    OperationControl(Report report, Question question);

    void Cancel() noexcept;
    void Pause(bool isPaused) noexcept;

    // For the operation itself.
    [[nodiscard]] bool IsCancelled() const noexcept;
    void WaitWhilePaused() const;
    void Tell(const OperationProgress& progress) const;
    void Ask(std::vector<NameClash> clashes, Answer answer) const;

private:
    Report m_report;
    Question m_question;
    wil::unique_event m_cancelled{wil::EventOptions::ManualReset};
    // Set unless the user has paused the operation.
    wil::unique_event m_running{wil::EventOptions::ManualReset | wil::EventOptions::Signaled};
};

} // namespace slipway
