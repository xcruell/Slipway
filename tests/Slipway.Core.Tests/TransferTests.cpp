#include <CppUnitTest.h>

#include <chrono>
#include <fstream>
#include <future>
#include <iterator>
#include <memory>
#include <thread>

#include <sherrors.h>
#include <shobjidl_core.h>
#include <wil/com.h>
#include <wil/resource.h>

#include "Slipway.Core/Operations/FileOperationService.h"
#include "Slipway.Core/Operations/OperationRecorder.h"
#include "Slipway.Core/Operations/TransferPlan.h"
#include "TestFolder.h"

using Microsoft::VisualStudio::CppUnitTestFramework::Assert;

namespace slipway::tests
{

namespace fs = std::filesystem;

namespace
{

using Paths = std::vector<std::wstring>;
using Choices = std::optional<std::vector<ClashChoice>>;

void WriteFile(const fs::path& path, std::string_view content)
{
    fs::create_directories(path.parent_path());
    std::ofstream file{path, std::ios::binary};
    file << content;
    Assert::IsTrue(file.good());
}

std::string ReadFile(const fs::path& path)
{
    std::ifstream file{path, std::ios::binary};
    Assert::IsTrue(file.good(), path.c_str());
    return {std::istreambuf_iterator<char>{file}, {}};
}

// Copies or moves with a control, like a program does. All files lie below a TestFolder.
class Transfers
{
public:
    // Answers the question about names with choices, and keeps the question.
    FileOperationOutcome Run(TransferKind kind, Paths paths, const fs::path& folder, Choices choices = {})
    {
        clashes.clear();
        reports.clear();
        const auto control = std::make_shared<OperationControl>(
            [this](const OperationProgress& progress) {
                reports.push_back(progress);
                if (onReport)
                {
                    onReport();
                }
            },
            [this, choices](std::vector<NameClash> found, OperationControl::Answer answer) {
                clashes = std::move(found);
                answer(choices);
            });
        current = control;
        return Wait([&](FileOperationService::Completion completed) {
            kind == TransferKind::Move
                ? m_service.Move(std::move(paths), folder.wstring(), completed, control)
                : m_service.Copy(std::move(paths), folder.wstring(), NameConflict::Ask, completed, control);
        });
    }

    FileOperationOutcome Undo(const FileOperationOutcome& outcome)
    {
        return Wait(
            [&](FileOperationService::Completion completed) { m_service.Undo(outcome.undo, completed); });
    }

    std::vector<NameClash> clashes;
    std::vector<OperationProgress> reports;
    // Runs on the thread of the operation.
    std::function<void()> onReport;
    std::shared_ptr<OperationControl> current;

private:
    template <typename Start> FileOperationOutcome Wait(Start start)
    {
        const auto done = std::make_shared<std::promise<FileOperationOutcome>>();
        auto future = done->get_future();
        start([done](FileOperationOutcome outcome) { done->set_value(std::move(outcome)); });
        Assert::IsTrue(future.wait_for(std::chrono::seconds{30}) == std::future_status::ready,
                       L"The operation did not finish. Is a dialog open?");
        return future.get();
    }

    ShellThread m_thread{[] { std::abort(); }};
    FileOperationService m_service{m_thread, WindowsDialogs::Suppress};
};

void AssertSucceeded(const FileOperationOutcome& outcome)
{
    Assert::IsFalse(outcome.error.has_value());
    Assert::IsFalse(outcome.wasCancelled);
}

// Folders "from\d" and "to\d" with one file that both have, one that only the first has, and one deeper that
// both have.
struct TwoFolders
{
    TwoFolders()
    {
        WriteFile(from / L"d" / L"both.txt", "new");
        WriteFile(from / L"d" / L"only.txt", "only");
        WriteFile(from / L"d" / L"deep" / L"both.txt", "new deep");
        WriteFile(to / L"d" / L"both.txt", "old");
        WriteFile(to / L"d" / L"deep" / L"both.txt", "old deep");
    }

    const TestFolder folder;
    const fs::path from = folder.Path() / L"from";
    const fs::path to = folder.Path() / L"to";
};

} // namespace

TEST_CLASS(TransferTests)
{
public:
    TEST_METHOD(AsksAboutEveryNameBeforeAnythingChanges)
    {
        const TwoFolders folders;
        Transfers transfers;
        // Without choices, the user has cancelled.
        const auto outcome = transfers.Run(TransferKind::Move, {folders.from / L"d"}, folders.to);
        Assert::IsTrue(outcome.wasCancelled);
        Assert::AreEqual(size_t{2}, transfers.clashes.size());
        for (const NameClash& clash : transfers.clashes)
        {
            Assert::IsTrue(clash.canReplace);
            Assert::AreEqual(fs::file_size(clash.incoming.path), clash.incoming.size);
            Assert::AreEqual(fs::file_size(clash.existing.path), clash.existing.size);
            Assert::AreNotEqual(uint64_t{}, clash.existing.modified);
        }
        Assert::IsFalse(fs::exists(folders.to / L"d" / L"only.txt"));
        Assert::AreEqual("old", ReadFile(folders.to / L"d" / L"both.txt").c_str());
        Assert::AreEqual("new", ReadFile(folders.from / L"d" / L"both.txt").c_str());
    }

    TEST_METHOD(EveryNameGetsItsOwnChoice)
    {
        for (const TransferKind kind : {TransferKind::Copy, TransferKind::Move})
        {
            const TestFolder folder;
            const fs::path to = folder.Path() / L"to";
            Paths sources;
            for (const wchar_t* name : {L"skip.txt", L"replace.txt", L"keep.txt", L"free.txt"})
            {
                WriteFile(folder.Path() / name, "new");
                sources.push_back(folder.Path() / name);
            }
            for (const wchar_t* name : {L"skip.txt", L"replace.txt", L"keep.txt", L"keep (2).txt"})
            {
                WriteFile(to / name, "old");
            }
            Transfers transfers;
            AssertSucceeded(transfers.Run(
                kind, sources, to, {{ClashChoice::Skip, ClashChoice::Replace, ClashChoice::KeepBoth}}));
            Assert::AreEqual("old", ReadFile(to / L"skip.txt").c_str());
            Assert::AreEqual("new", ReadFile(to / L"replace.txt").c_str());
            Assert::AreEqual("old", ReadFile(to / L"keep.txt").c_str());
            Assert::AreEqual("old", ReadFile(to / L"keep (2).txt").c_str());
            Assert::AreEqual("new", ReadFile(to / L"keep (3).txt").c_str());
            Assert::AreEqual("new", ReadFile(to / L"free.txt").c_str());
            const bool isCopy = kind == TransferKind::Copy;
            // What was skipped stays where it is, also when moving.
            Assert::IsTrue(fs::exists(folder.Path() / L"skip.txt"));
            Assert::AreEqual(isCopy, fs::exists(folder.Path() / L"replace.txt"));
            Assert::AreEqual(isCopy, fs::exists(folder.Path() / L"keep.txt"));
        }
    }

    TEST_METHOD(MovingIntoAnExistingFolderLeavesNoEmptyFolderBehind)
    {
        const TwoFolders folders;
        Transfers transfers;
        const auto outcome = transfers.Run(TransferKind::Move, {folders.from / L"d"}, folders.to,
                                           {{ClashChoice::Replace, ClashChoice::Replace}});
        AssertSucceeded(outcome);
        Assert::IsFalse(fs::exists(folders.from / L"d"));
        Assert::AreEqual("new", ReadFile(folders.to / L"d" / L"both.txt").c_str());
        Assert::AreEqual("new deep", ReadFile(folders.to / L"d" / L"deep" / L"both.txt").c_str());
        Assert::AreEqual("only", ReadFile(folders.to / L"d" / L"only.txt").c_str());
        Assert::IsTrue(outcome.created == Paths{folders.to / L"d"});
        // Only what replaced nothing can go back. Its folder has to be created again.
        Assert::AreEqual(size_t{1}, outcome.undo.size());
        AssertSucceeded(transfers.Undo(outcome));
        Assert::AreEqual("only", ReadFile(folders.from / L"d" / L"only.txt").c_str());
        Assert::AreEqual("new", ReadFile(folders.to / L"d" / L"both.txt").c_str());
    }

    TEST_METHOD(SkippedFilesKeepTheirFolder)
    {
        const TwoFolders folders;
        Transfers transfers;
        AssertSucceeded(transfers.Run(TransferKind::Move, {folders.from / L"d"}, folders.to,
                                      {{ClashChoice::Skip, ClashChoice::Skip}}));
        Assert::AreEqual("new", ReadFile(folders.from / L"d" / L"both.txt").c_str());
        Assert::AreEqual("new deep", ReadFile(folders.from / L"d" / L"deep" / L"both.txt").c_str());
        Assert::IsFalse(fs::exists(folders.from / L"d" / L"only.txt"));
        Assert::AreEqual("old", ReadFile(folders.to / L"d" / L"both.txt").c_str());
    }

    TEST_METHOD(AFileNeverReplacesAFolder)
    {
        const TestFolder folder;
        WriteFile(folder.Path() / L"same", "file");
        WriteFile(folder.Path() / L"to" / L"same" / L"inside.txt", "inside");
        Transfers transfers;
        AssertSucceeded(transfers.Run(TransferKind::Copy, {folder.Path() / L"same"}, folder.Path() / L"to",
                                      {{ClashChoice::KeepBoth}}));
        Assert::IsFalse(transfers.clashes.front().canReplace);
        Assert::AreEqual("file", ReadFile(folder.Path() / L"to" / L"same (2)").c_str());
        Assert::AreEqual("inside", ReadFile(folder.Path() / L"to" / L"same" / L"inside.txt").c_str());
    }

    TEST_METHOD(CancellingLeavesNoHalfFile)
    {
        const TestFolder folder;
        constexpr size_t Size = size_t{24} * 1024 * 1024;
        WriteFile(folder.Path() / L"large.bin", std::string(Size, 'x'));
        const fs::path to = folder.Path() / L"to";
        fs::create_directory(to);
        Transfers transfers;
        transfers.onReport = [&] { transfers.current->Cancel(); };
        const auto outcome = transfers.Run(TransferKind::Copy, {folder.Path() / L"large.bin"}, to);
        Assert::IsTrue(outcome.wasCancelled);
        Assert::IsTrue(fs::is_empty(to));
        Assert::AreEqual(uintmax_t{Size}, fs::file_size(folder.Path() / L"large.bin"));
    }

    TEST_METHOD(CancellingDoesNotWaitForOtherOperations)
    {
        const TestFolder folder;
        WriteFile(folder.Path() / L"a.txt", "a");
        const fs::path to = folder.Path() / L"to";
        fs::create_directory(to);
        std::promise<void> otherIsDone;
        std::promise<FileOperationOutcome> done;
        auto outcome = done.get_future();
        bool isInTime = false;
        {
            // Waits for its tasks at the end, so that the file could no longer be moved afterwards.
            ShellThread thread{[] { std::abort(); }};
            FileOperationService service{thread, WindowsDialogs::Suppress};
            // Ends in any case, so that a failed test does not hang.
            thread.Post([end = otherIsDone.get_future().share()] { end.wait_for(std::chrono::seconds{30}); });
            const auto control =
                std::make_shared<OperationControl>([](auto&&) {}, [](auto&&, auto&&) { std::abort(); });
            service.Move(
                {folder.Path() / L"a.txt"}, to.wstring(),
                [&](FileOperationOutcome result) { done.set_value(std::move(result)); }, control);
            control->Cancel();
            isInTime = outcome.wait_for(std::chrono::seconds{0}) == std::future_status::ready;
            otherIsDone.set_value();
            // The move would have had its turn before this one.
            std::promise<void> reached;
            thread.Post([&] { reached.set_value(); });
            reached.get_future().wait();
        }
        Assert::IsTrue(isInTime);
        Assert::IsTrue(outcome.get().wasCancelled);
        Assert::IsTrue(fs::exists(folder.Path() / L"a.txt"));
        Assert::IsTrue(fs::is_empty(to));
    }

    TEST_METHOD(APausedCopyWaitsAndThenFinishes)
    {
        const TestFolder folder;
        WriteFile(folder.Path() / L"a.txt", "a");
        const fs::path to = folder.Path() / L"to";
        fs::create_directory(to);
        Transfers transfers;
        std::jthread resume;
        bool wasMissing = false;
        transfers.onReport = [&] {
            transfers.onReport = nullptr;
            transfers.current->Pause(true);
            resume = std::jthread{[&, control = transfers.current] {
                std::this_thread::sleep_for(std::chrono::milliseconds{200});
                wasMissing = !fs::exists(to / L"a.txt");
                control->Pause(false);
            }};
        };
        AssertSucceeded(transfers.Run(TransferKind::Copy, {folder.Path() / L"a.txt"}, to));
        resume.join();
        Assert::IsTrue(wasMissing);
        Assert::AreEqual("a", ReadFile(to / L"a.txt").c_str());
        Assert::IsFalse(transfers.reports.empty());
        for (const OperationProgress& progress : transfers.reports)
        {
            Assert::IsTrue(!progress.share || (*progress.share >= 0 && *progress.share <= 1));
        }
    }

    TEST_METHOD(AskingForMoreRightsIsNotTheResult)
    {
        const TestFolder folder;
        const auto apartment = wil::CoInitializeEx(COINIT_APARTMENTTHREADED);
        const auto itemAt = [&](const wchar_t* name) {
            WriteFile(folder.Path() / name, "a");
            wil::com_ptr<IShellItem> item;
            THROW_IF_FAILED(
                SHCreateItemFromParsingName((folder.Path() / name).c_str(), nullptr, IID_PPV_ARGS(&item)));
            return item;
        };
        const auto item = itemAt(L"old.txt");
        const auto recycled = itemAt(L"recycled.txt");
        const auto recorder = Microsoft::WRL::Make<OperationRecorder>(std::wstring{}, false, false);
        // What Windows reports if another program is just reading the file: first this, then the real result.
        THROW_IF_FAILED(recorder->PostDeleteItem(0, item.get(), COPYENGINE_E_REQUIRES_ELEVATION, nullptr));
        THROW_IF_FAILED(
            recorder->PostDeleteItem(0, item.get(), COPYENGINE_S_DONT_PROCESS_CHILDREN, recycled.get()));
        const FileOperationOutcome outcome = recorder->TakeOutcome();
        AssertSucceeded(outcome);
        Assert::AreEqual(size_t{1}, outcome.undo.size());
    }

    TEST_METHOD(TidyingUpNeverAsks)
    {
        const TestFolder folder;
        const fs::path old = folder.Path() / L"old";
        WriteFile(old / L"a.txt", "a");
        ShellThread thread{[] { std::abort(); }};
        // Like in a program. A question would be visible, and the operation would wait for its answer.
        FileOperationService service{thread, WindowsDialogs::Show};
        const auto tidyUp = [&] {
            const auto done = std::make_shared<std::promise<FileOperationOutcome>>();
            auto future = done->get_future();
            service.TidyUp({old.wstring()},
                           [done](FileOperationOutcome outcome) { done->set_value(std::move(outcome)); });
            Assert::IsTrue(future.wait_for(std::chrono::seconds{30}) == std::future_status::ready);
            return future.get();
        };
        {
            const wil::unique_hfile reading{CreateFileW((old / L"a.txt").c_str(), GENERIC_READ,
                                                        FILE_SHARE_READ | FILE_SHARE_DELETE, nullptr,
                                                        OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr)};
            Assert::IsTrue(reading.is_valid());
            Assert::IsTrue(tidyUp().error.has_value());
            Assert::IsTrue(fs::exists(old / L"a.txt"));
        }
        AssertSucceeded(tidyUp());
        Assert::IsFalse(fs::exists(old));
    }
};

} // namespace slipway::tests
