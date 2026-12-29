#include <Windows.h>
#include <CppUnitTest.h>

#include "Slipway.Core/FileSystem/FileChoice.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace slipway::tests
{

namespace
{

const std::vector<std::wstring> Songs{L".mid", L".midi"};

std::wstring Names(const std::vector<FileItem>& items)
{
    std::wstring names;
    for (const FileItem& item : items)
    {
        names += item.name + L"|";
    }
    return names;
}

std::vector<FileItem> Folder()
{
    return {{.name = L"b.MID", .size = 5},
            {.name = L"notes.txt", .size = 1},
            {.name = L"hidden.mid", .isHidden = true},
            {.name = L"Old songs", .isFolder = true},
            {.name = L"a.midi", .size = 9}};
}

} // namespace

TEST_CLASS(FileChoiceTests)
{
public:
    TEST_METHOD(EndingsFitInAnyCase)
    {
        Assert::IsTrue(HasEnding(L"Song.MIDI", Songs));
        Assert::IsFalse(HasEnding(L"Song.midi.txt", Songs));
        Assert::IsFalse(HasEnding(L"id", Songs));
        Assert::IsTrue(HasEnding(L"anything", {}));
    }

    TEST_METHOD(OnlyWhatFitsIsListed)
    {
        Assert::AreEqual(L"Old songs|a.midi|b.MID|", Names(ListChoices(Folder(), true, Songs, {})).c_str());
        Assert::AreEqual(L"Old songs|a.midi|b.MID|notes.txt|",
                         Names(ListChoices(Folder(), true, {}, {})).c_str());
        Assert::AreEqual(L"Old songs|", Names(ListChoices(Folder(), false, {}, {})).c_str());
    }

    TEST_METHOD(TheOrderCanBeChosen)
    {
        const SortOrder largestFirst{SortKey::Size, true};
        Assert::AreEqual(L"Old songs|a.midi|b.MID|",
                         Names(ListChoices(Folder(), true, Songs, largestFirst)).c_str());
        const SortOrder smallestFirst{SortKey::Size, false};
        Assert::IsTrue(largestFirst.AfterClickOn(SortKey::Size) == smallestFirst);
        Assert::IsTrue(smallestFirst.AfterClickOn(SortKey::Size) == largestFirst);
        Assert::IsTrue(largestFirst.AfterClickOn(SortKey::Name) == SortOrder{SortKey::Name, false});
        Assert::AreEqual(L"Old songs|b.MID|a.midi|",
                         Names(ListChoices(Folder(), true, Songs, smallestFirst)).c_str());
    }

    TEST_METHOD(AMissingEndingIsAdded)
    {
        Assert::AreEqual(L"Song.mid", WithEnding(L"Song", Songs).c_str());
        Assert::AreEqual(L"Song.v2.mid", WithEnding(L"Song.v2", Songs).c_str());
        Assert::AreEqual(L"Song.midi", WithEnding(L"Song.midi", Songs).c_str());
        Assert::AreEqual(L"Song", WithEnding(L"Song", {}).c_str());
    }
};

} // namespace slipway::tests
