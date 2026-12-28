#include <CppUnitTest.h>

#include <format>
#include <string>

#include <objbase.h>
#include <wil/resource.h>
#include <wil/result.h>

#include "Slipway.Core/Updates/Release.h"

using Microsoft::VisualStudio::CppUnitTestFramework::Assert;

namespace slipway::tests
{

namespace
{

constexpr ProgramIdentity Program{L"Two Words", L"xcruell/Example"};
constexpr const wchar_t* Url =
    L"https://github.com/xcruell/Example/releases/download/v0.2.0/Two-Words-0.2.0-x64.zip";

std::string Reply(std::string_view fileName)
{
    return std::format(
        R"({{"tag_name":"v0.2.0","assets":[{{"name":"{}","size":3,"browser_download_url":"https://github.com/xcruell/Example/releases/download/v0.2.0/{}","digest":"sha256:{}"}}]}})",
        fileName, fileName, std::string(64, 'a'));
}

} // namespace

TEST_CLASS(ReleaseTests)
{
public:
    // GitHub replaces spaces in the names of uploaded files, so the package has none.
    TEST_METHOD(FindsPackageOfProgramWithSpaceInItsName)
    {
        const auto com = wil::CoInitializeEx(COINIT_APARTMENTTHREADED);
        const auto release = ParseRelease(Program, Reply("Two-Words-0.2.0-x64.zip"));
        Assert::IsTrue(release.HasValue());
        Assert::AreEqual(std::wstring{Url}, release.Value().downloadUrl);
    }

    TEST_METHOD(DoesNotTakeAnotherFileOfTheRelease)
    {
        const auto com = wil::CoInitializeEx(COINIT_APARTMENTTHREADED);
        Assert::IsFalse(ParseRelease(Program, Reply("Two-Words-0.2.0-x64.exe")).HasValue());
    }
};

} // namespace slipway::tests
