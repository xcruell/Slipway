#include <Windows.h>
#include <CppUnitTest.h>

#include <fstream>

#include <wil/result.h>

#include "Slipway.Core/Updates/ReleaseNotes.h"
#include "TestFolder.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace slipway::tests
{

TEST_CLASS(ReleaseNotesTests)
{
public:
    TEST_METHOD(VersionsAndChangesAreRead)
    {
        const auto notes =
            ParseReleaseNotes(L"# 1.2.0\r\n\r\n- First\n- Second, which\n  is long\n\n# 1.1.0\n- Old");
        Assert::IsTrue(notes == std::vector<ReleaseNotes>{{{1, 2, 0}, {L"First", L"Second, which is long"}},
                                                          {{1, 1, 0}, {L"Old"}}});
        Assert::IsTrue(ParseReleaseNotes(L"").empty());
        for (const wchar_t* const wrong : {L"- No version", L"# next", L"# 1.0.0\nText", L"# 1.0.0\n  Text"})
        {
            Assert::ExpectException<wil::ResultException>(
                [wrong] { std::ignore = ParseReleaseNotes(wrong); });
        }
    }

    TEST_METHOD(MissingLanguagesGetEnglish)
    {
        const TestFolder folder;
        Assert::IsTrue(ReadReleaseNotes(folder.Path(), L"de-DE").empty());
        const auto write = [&folder](const wchar_t* name, const char* text) {
            std::ofstream{folder.Path() / name, std::ios::binary} << text;
        };
        write(L"en.md", "# 1.0.0\n- New");
        Assert::AreEqual(L"New", ReadReleaseNotes(folder.Path(), L"de-DE").front().changes.front().c_str());
        write(L"de.md", "# 1.0.0\n- F\xC3\xBCr dich");
        Assert::AreEqual(L"F\u00FCr dich",
                         ReadReleaseNotes(folder.Path(), L"de-DE").front().changes.front().c_str());
        Assert::AreEqual(L"New", ReadReleaseNotes(folder.Path(), L"fr-FR").front().changes.front().c_str());
    }

    TEST_METHOD(OnlyUpdatesAreNew)
    {
        Assert::IsFalse(IsNewToUser(L"", L"1.0.0", true));
        // From a version that did not remember anything.
        Assert::IsTrue(IsNewToUser(L"", L"1.0.0", false));
        Assert::IsTrue(IsNewToUser(L"0.9.9", L"1.0.0", false));
        Assert::IsFalse(IsNewToUser(L"1.0.0", L"1.0.0", false));
        Assert::IsFalse(IsNewToUser(L"1.1.0", L"1.0.0", false));
    }
};

} // namespace slipway::tests
