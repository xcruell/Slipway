#include <algorithm>
#include <fstream>
#include <string>

#include <Windows.h>
#include <CppUnitTest.h>
#include <wil/resource.h>
#include <wil/result.h>

#include "Slipway.Core/Operations/SafeFileWriter.h"
#include "TestFolder.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace std::string_literals;

namespace slipway::tests
{

namespace
{

void Put(const std::filesystem::path& path, std::string_view bytes)
{
    std::ofstream file{path, std::ios::binary};
    file.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
    Assert::IsTrue(file.good());
}

std::string Get(const std::filesystem::path& path)
{
    std::ifstream file{path, std::ios::binary};
    Assert::IsTrue(file.good());
    return {std::istreambuf_iterator{file}, {}};
}

FileStamp Stamp(const std::filesystem::path& path)
{
    return StampOf(path.wstring()).Value();
}

size_t CountFiles(const std::filesystem::path& folder)
{
    return static_cast<size_t>(std::ranges::distance(std::filesystem::directory_iterator{folder}));
}

void AssertFails(FileErrorKind kind, const Result<WrittenFile>& result)
{
    Assert::IsFalse(result.HasValue());
    Assert::IsTrue(kind == result.Error().kind);
}

} // namespace

TEST_CLASS(SafeFileWriterTests)
{
public:
    TEST_METHOD(CreatesANewFile)
    {
        const TestFolder folder;
        const auto path = folder.Path() / L"new.txt";
        const auto written = WriteFileSafely(path, "text", std::nullopt);
        Assert::IsTrue(written.HasValue());
        Assert::IsTrue(written.Value().stamp == Stamp(path));
        Assert::IsFalse(written.Value().leftover.has_value());
        Assert::AreEqual("text"s, Get(path));
        Assert::AreEqual(size_t{1}, CountFiles(folder.Path()));
    }

    TEST_METHOD(NeverReplacesAnUnexpectedFile)
    {
        const TestFolder folder;
        const auto path = folder.Path() / L"file.txt";
        Put(path, "old");
        const FileStamp known = Stamp(path);
        AssertFails(FileErrorKind::AlreadyExists, WriteFileSafely(path, "mine", std::nullopt));
        Put(path, "changed by somebody else");
        AssertFails(FileErrorKind::AlreadyExists, WriteFileSafely(path, "mine", known));
        Assert::AreEqual("changed by somebody else"s, Get(path));
        Assert::AreEqual(size_t{1}, CountFiles(folder.Path()));
    }

    TEST_METHOD(NoticesChangesOfTheSameLength)
    {
        const TestFolder folder;
        const auto path = folder.Path() / L"file.txt";
        Put(path, "old");
        const FileStamp known = Stamp(path);
        Put(path, "new");
        std::filesystem::last_write_time(path,
                                         std::filesystem::last_write_time(path) + std::chrono::seconds{2});
        AssertFails(FileErrorKind::AlreadyExists, WriteFileSafely(path, "mine", known));
    }

    TEST_METHOD(CreatesAFileThatWasDeleted)
    {
        const TestFolder folder;
        const auto path = folder.Path() / L"file.txt";
        Put(path, "old");
        const FileStamp known = Stamp(path);
        std::filesystem::remove(path);
        Assert::IsTrue(WriteFileSafely(path, "mine", known).HasValue());
        Assert::AreEqual("mine"s, Get(path));
    }

    TEST_METHOD(KeepsAFileThatIsInUse)
    {
        const TestFolder folder;
        const auto path = folder.Path() / L"file.txt";
        Put(path, "old");
        {
            const wil::unique_hfile user{CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr,
                                                     OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr)};
            Assert::IsTrue(user.is_valid());
            Assert::IsFalse(WriteFileSafely(path, "mine", Stamp(path)).HasValue());
        }
        Assert::AreEqual("old"s, Get(path));
        Assert::AreEqual(size_t{1}, CountFiles(folder.Path()));
    }

    TEST_METHOD(KeepsAReadOnlyFile)
    {
        const TestFolder folder;
        const auto path = folder.Path() / L"file.txt";
        Put(path, "old");
        Assert::IsTrue(SetFileAttributesW(path.c_str(), FILE_ATTRIBUTE_READONLY));
        AssertFails(FileErrorKind::AccessDenied, WriteFileSafely(path, "mine", Stamp(path)));
        Assert::AreEqual("old"s, Get(path));
        Assert::AreEqual(size_t{1}, CountFiles(folder.Path()));
        Assert::IsTrue(SetFileAttributesW(path.c_str(), FILE_ATTRIBUTE_NORMAL));
    }

    TEST_METHOD(KeepsAttributesAndCreationDate)
    {
        const TestFolder folder;
        const auto path = folder.Path() / L"file.txt";
        Put(path, "old");
        Assert::IsTrue(SetFileAttributesW(path.c_str(), FILE_ATTRIBUTE_HIDDEN));
        WIN32_FILE_ATTRIBUTE_DATA before{};
        Assert::IsTrue(GetFileAttributesExW(path.c_str(), GetFileExInfoStandard, &before));
        Assert::IsTrue(WriteFileSafely(path, "mine", Stamp(path)).HasValue());
        WIN32_FILE_ATTRIBUTE_DATA after{};
        Assert::IsTrue(GetFileAttributesExW(path.c_str(), GetFileExInfoStandard, &after));
        Assert::IsTrue(WI_IsFlagSet(after.dwFileAttributes, FILE_ATTRIBUTE_HIDDEN));
        Assert::AreEqual(0L, CompareFileTime(&before.ftCreationTime, &after.ftCreationTime));
    }

    TEST_METHOD(ReportsAMissingFolder)
    {
        const TestFolder folder;
        AssertFails(FileErrorKind::NotFound,
                    WriteFileSafely(folder.Path() / L"missing" / L"file.txt", "text", std::nullopt));
    }

    TEST_METHOD(WritesFilesLargerThanOnePiece)
    {
        const TestFolder folder;
        const auto path = folder.Path() / L"large.bin";
        std::string bytes(5 * 1024 * 1024 + 3, '\0');
        for (size_t index = 0; index < bytes.size(); ++index)
        {
            bytes[index] = static_cast<char>(index * 31 % 251);
        }
        Assert::IsTrue(WriteFileSafely(path, bytes, std::nullopt).HasValue());
        Assert::IsTrue(bytes == Get(path));
        // Shorter than before, nothing of the old content may remain.
        Assert::IsTrue(WriteFileSafely(path, "", Stamp(path)).HasValue());
        Assert::IsTrue(Get(path).empty());
    }
};

} // namespace slipway::tests
