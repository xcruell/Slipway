#include <CppUnitTest.h>

#include <objbase.h>
#include <wil/resource.h>
#include <wil/result.h>

#include "Slipway.Core/Domain/RecentPaths.h"
#include "Slipway.Core/Domain/TabGroups.h"
#include "Slipway.Core/Domain/TabList.h"
#include "Slipway.Core/Domain/WholeNumber.h"
#include "Slipway.Core/Settings/Settings.h"

using Microsoft::VisualStudio::CppUnitTestFramework::Assert;

namespace slipway::tests
{

namespace
{

TabList<int> ThreeTabs(int active)
{
    TabList<int> tabs;
    for (const int tab : {1, 2, 3})
    {
        tabs.Add(tab);
    }
    tabs.Activate(active);
    return tabs;
}

int ActiveAfterRemoving(int active, int removed)
{
    TabList<int> tabs = ThreeTabs(active);
    Assert::IsTrue(tabs.Remove(removed));
    return tabs.Active();
}

} // namespace

TEST_CLASS(ListTests)
{
public:
    TEST_METHOD(OnlyWholeNumbersInRangeAreRead)
    {
        constexpr NumberRange Range{1, 999'999};
        Assert::AreEqual(7, ParseWholeNumber(L"7", Range).value());
        Assert::AreEqual(7, ParseWholeNumber(L"007", Range).value());
        Assert::AreEqual(999'999, ParseWholeNumber(L"999999", Range).value());
        for (const wchar_t* const text :
             {L"", L"0", L"-1", L" 1", L"1a", L"1000000", L"99999999999999999999"})
        {
            Assert::IsFalse(ParseWholeNumber(text, Range).has_value(), text);
        }
    }

    TEST_METHOD(NumbersStepWithinTheirRange)
    {
        constexpr NumberRange Range{1, 10};
        Assert::AreEqual(5, StepNumber(L"4", 1, Range));
        Assert::AreEqual(2, StepNumber(L"4", -2, Range));
        Assert::AreEqual(1, StepNumber(L"1", -1, Range));
        Assert::AreEqual(10, StepNumber(L"9", 3, Range));
        Assert::AreEqual(1, StepNumber(L"", 1, Range));
    }

    TEST_METHOD(TheFirstTabIsActive)
    {
        TabList<int> tabs;
        tabs.Add(1);
        tabs.Add(2);
        Assert::AreEqual(1, tabs.Active());
        tabs.Activate(7);
        Assert::AreEqual(1, tabs.Active());
    }

    TEST_METHOD(AMovedTabStaysActive)
    {
        TabList<int> tabs = ThreeTabs(1);
        tabs.Move(0, 2);
        Assert::IsTrue(tabs.All() == std::vector{2, 3, 1});
        Assert::AreEqual(1, tabs.Active());
        tabs.Move(1, 0);
        Assert::IsTrue(tabs.All() == std::vector{3, 2, 1});
        Assert::AreEqual(1, tabs.Active());
    }

    TEST_METHOD(TabsOfAGroupLieSideBySide)
    {
        const std::vector<int> groups{0, 7, 7, 0, 0};
        // Joining from both sides.
        Assert::AreEqual(size_t{2}, PlaceInGroup(groups, 0, 7));
        Assert::AreEqual(size_t{3}, PlaceInGroup(groups, 4, 7));
        // Leaving from the front and from the end.
        Assert::AreEqual(size_t{2}, PlaceInGroup(groups, 1, TabGroup::None));
        Assert::AreEqual(size_t{2}, PlaceInGroup(groups, 2, TabGroup::None));
        // The first one of a new group, and one without a group that stays that way.
        Assert::AreEqual(size_t{3}, PlaceInGroup(groups, 3, 8));
        Assert::AreEqual(size_t{3}, PlaceInGroup(groups, 3, TabGroup::None));
    }

    TEST_METHOD(ADraggedTabJoinsAndLeavesGroups)
    {
        constexpr int None = TabGroup::None;
        // Between two tabs of a group, no matter where it comes from.
        Assert::AreEqual(7, GroupAfterDrag({7, None, 7}, 1));
        Assert::AreEqual(7, GroupAfterDrag({7, 8, 7, 8}, 1));
        // Only beside a group.
        Assert::AreEqual(None, GroupAfterDrag({7, 7, None}, 2));
        Assert::AreEqual(None, GroupAfterDrag({None, 7, 7}, 0));
        Assert::AreEqual(None, GroupAfterDrag({7, None, 8}, 1));
        // To another place within its own group, or away from it.
        Assert::AreEqual(7, GroupAfterDrag({7, 7, None}, 0));
        Assert::AreEqual(7, GroupAfterDrag({None, 7, 7}, 2));
        Assert::AreEqual(None, GroupAfterDrag({7, None, 7}, 2));
        Assert::AreEqual(None, GroupAfterDrag({7, None, None, 7}, 0));
        // The only one of its group.
        Assert::AreEqual(7, GroupAfterDrag({None, None, 7}, 2));
        Assert::AreEqual(7, GroupAfterDrag({7}, 0));
        Assert::AreEqual(None, GroupAfterDrag({None}, 0));
    }

    TEST_METHOD(NeighborsGoAround)
    {
        Assert::AreEqual(1, ThreeTabs(3).Next());
        Assert::AreEqual(3, ThreeTabs(1).Previous());
        Assert::AreEqual(3, ThreeTabs(2).Next());
    }

    TEST_METHOD(OnlyExistingPlacesHaveATab)
    {
        const auto tabs = ThreeTabs(1);
        Assert::IsTrue(tabs.At(2) == 3);
        Assert::IsTrue(tabs.At(TabList<int>::Last) == 3);
        Assert::IsFalse(tabs.At(3).has_value());
        Assert::IsFalse(TabList<int>{}.At(TabList<int>::Last).has_value());
    }

    TEST_METHOD(RemovingKeepsTheActiveTab)
    {
        Assert::AreEqual(3, ActiveAfterRemoving(3, 1));
        Assert::AreEqual(1, ActiveAfterRemoving(1, 3));
        // The one behind takes its place, or the last one.
        Assert::AreEqual(3, ActiveAfterRemoving(2, 2));
        Assert::AreEqual(2, ActiveAfterRemoving(3, 3));
        TabList<int> tabs = ThreeTabs(2);
        Assert::IsFalse(tabs.Remove(9));
    }

    TEST_METHOD(ATabCanFollowTheLastOne)
    {
        TabList<int> tabs;
        tabs.Add(1);
        Assert::IsTrue(tabs.Remove(1));
        tabs.Add(2);
        Assert::AreEqual(2, tabs.Active());
    }

    TEST_METHOD(RecentPathsAreUniqueAndLimited)
    {
        std::vector<std::wstring> paths{L"C:\\a", L"C:\\b", L"C:\\c"};
        PutFirst(paths, L"c:\\B", 3);
        Assert::IsTrue(paths == std::vector<std::wstring>{L"c:\\B", L"C:\\a", L"C:\\c"});
        PutFirst(paths, L"C:\\d", 3);
        Assert::IsTrue(paths == std::vector<std::wstring>{L"C:\\d", L"c:\\B", L"C:\\a"});
        PutFirst(paths, paths.back(), 3);
        Assert::IsTrue(paths == std::vector<std::wstring>{L"C:\\a", L"C:\\d", L"c:\\B"});
        RemovePath(paths, L"C:\\A");
        Assert::AreEqual(size_t{2}, paths.size());
    }

    TEST_METHOD(RecentFilesAreSavedButTheFirstStartIsNot)
    {
        const auto com = wil::CoInitializeEx(COINIT_APARTMENTTHREADED);
        const JsonObject json = CreateJsonObject();
        WriteSettings(json.get(), {.recentFiles = {L"C:\\a.txt"}, .isFirstStart = true});
        Settings loaded;
        ReadSettings(json.get(), loaded);
        Assert::IsTrue(loaded.recentFiles == std::vector<std::wstring>{L"C:\\a.txt"});
        Assert::IsFalse(loaded.isFirstStart);
    }
};

} // namespace slipway::tests
