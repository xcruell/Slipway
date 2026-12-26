#include <CppUnitTest.h>

#include <objbase.h>
#include <wil/resource.h>
#include <wil/result.h>

#include "Slipway.Core/Domain/TextSearch.h"
#include "Slipway.Core/Settings/Settings.h"

using Microsoft::VisualStudio::CppUnitTestFramework::Assert;

namespace slipway::tests
{

TEST_CLASS(CommandTests)
{
public:
    TEST_METHOD(EveryWordMustAppear)
    {
        Assert::IsTrue(RankMatch(L"", L"New folder").has_value());
        Assert::IsTrue(RankMatch(L"  fol new ", L"New folder").has_value());
        Assert::IsFalse(RankMatch(L"new file", L"New folder").has_value());
        Assert::IsFalse(RankMatch(L"a", L"").has_value());
    }

    TEST_METHOD(UpperCaseAndAccentsDoNotMatter)
    {
        Assert::IsTrue(RankMatch(L"offnen", L"In Ordner öffnen").has_value());
        Assert::IsTrue(RankMatch(L"ÖFF", L"Öffnen").has_value());
        Assert::IsTrue(RankMatch(L"НОВ", L"Новая папка").has_value());
    }

    TEST_METHOD(TheStartOfTheNameIsTheBestMatch)
    {
        const auto start = RankMatch(L"cop", L"Copy path");
        const auto word = RankMatch(L"pat", L"Copy path");
        const auto inside = RankMatch(L"opy", L"Copy path");
        Assert::IsTrue(start < word && word < inside);
    }

    TEST_METHOD(KeysForTypingCannotBeShortcuts)
    {
        constexpr auto Control = KeyCombination::Control;
        constexpr auto Alt = KeyCombination::Alt;
        constexpr auto Shift = KeyCombination::Shift;
        for (const KeyCombination& keys :
             {KeyCombination{'T', Control}, KeyCombination{'T', Control | Shift}, KeyCombination{VK_F2, 0},
              KeyCombination{VK_F2, Shift}, KeyCombination{VK_LEFT, Alt}, KeyCombination{VK_F24, 0}})
        {
            Assert::IsTrue(CanBeShortcut(keys));
        }
        for (const KeyCombination& keys :
             {KeyCombination{}, KeyCombination{'T', 0}, KeyCombination{'T', Shift},
              // AltGr+Q types @.
              KeyCombination{'Q', Control | Alt}, KeyCombination{VK_F4, Alt},
              KeyCombination{VK_CONTROL, Control}, KeyCombination{VK_ESCAPE, Control}, KeyCombination{'T', 8},
              KeyCombination{5000, Control}})
        {
            Assert::IsFalse(CanBeShortcut(keys));
        }
    }

    TEST_METHOD(ChangedShortcutsAreLoadedAgain)
    {
        const auto com = wil::CoInitializeEx(COINIT_APARTMENTTHREADED);
        const std::vector<CustomShortcut> shortcuts{{L"newTab", {'N', KeyCombination::Control}},
                                                    {L"closeTab", {}}};
        const JsonObject json = CreateJsonObject();
        WriteSettings(json.get(), {.shortcuts = shortcuts});
        Settings loaded;
        ReadSettings(json.get(), loaded);
        Assert::IsTrue(loaded.shortcuts == shortcuts);
    }

    TEST_METHOD(ADamagedShortcutHasNoKey)
    {
        const auto com = wil::CoInitializeEx(COINIT_APARTMENTTHREADED);
        Settings loaded;
        ReadSettings(
            ParseJsonObject(R"({"shortcuts": [{"command": "a", "key": -7, "modifiers": 1e99}]})").get(),
            loaded);
        Assert::AreEqual(size_t{1}, loaded.shortcuts.size());
        Assert::IsFalse(CanBeShortcut(loaded.shortcuts.front().keys));
    }
};

} // namespace slipway::tests
