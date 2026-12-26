#include <CppUnitTest.h>

#include <vector>

#include <objbase.h>
#include <wil/resource.h>
#include <wil/result.h>

#include "Slipway.Core/Domain/SavedWindow.h"
#include "Slipway.Core/Settings/Settings.h"

using Microsoft::VisualStudio::CppUnitTestFramework::Assert;

namespace slipway::tests
{

namespace
{

// The second screen is on the left, slightly lower and smaller.
const std::vector<ScreenArea> TwoScreens{{0, 0, 1920, 1040}, {-1280, 200, 1280, 680}};

std::optional<SavedWindow> ReadBack(const std::string& json)
{
    Settings settings;
    ReadSettings(ParseJsonObject(json).get(), settings);
    return settings.window;
}

} // namespace

TEST_CLASS(WindowTests)
{
public:
    TEST_METHOD(AVisibleWindowStaysWhereItIs)
    {
        for (const ScreenArea& window :
             {ScreenArea{100, 100, 800, 600}, ScreenArea{0, 0, 1920, 1040}, ScreenArea{-1000, 300, 700, 500},
              // Across both screens.
              ScreenArea{-300, 300, 900, 500}})
        {
            Assert::IsTrue(FitToScreens(window, TwoScreens) == window);
        }
    }

    TEST_METHOD(AWindowOnARemovedScreenMovesToTheMainOne)
    {
        Assert::IsTrue(FitToScreens({2500, 300, 800, 600}, TwoScreens) == ScreenArea{1120, 300, 800, 600});
        Assert::IsTrue(FitToScreens({-1000, 300, 700, 500}, {TwoScreens.front()}) ==
                       ScreenArea{0, 300, 700, 500});
    }

    TEST_METHOD(AWindowThatIsPartlyOutsideStaysOnItsScreen)
    {
        Assert::IsTrue(FitToScreens({-1400, 700, 800, 400}, TwoScreens) == ScreenArea{-1280, 480, 800, 400});
    }

    TEST_METHOD(AWindowThatIsTooLargeBecomesSmaller)
    {
        Assert::IsTrue(FitToScreens({-200, -100, 3000, 2000}, {TwoScreens.front()}) ==
                       ScreenArea{0, 0, 1920, 1040});
    }

    TEST_METHOD(ThePlaceOfTheWindowIsLoadedAgain)
    {
        const auto com = wil::CoInitializeEx(COINIT_APARTMENTTHREADED);
        const SavedWindow window{{-1200, 250, 900, 500}, true};
        const JsonObject json = CreateJsonObject();
        WriteSettings(json.get(), {.window = window});
        Settings loaded;
        ReadSettings(json.get(), loaded);
        Assert::IsTrue(loaded.window == window);
    }

    TEST_METHOD(ADamagedPlaceIsIgnored)
    {
        const auto com = wil::CoInitializeEx(COINIT_APARTMENTTHREADED);
        Assert::IsFalse(ReadBack("{}").has_value());
        Assert::IsFalse(ReadBack(R"({"window": 5})").has_value());
        Assert::IsFalse(ReadBack(R"({"window": {"left": 1, "top": 1, "width": 100}})").has_value());
        Assert::IsFalse(
            ReadBack(R"({"window": {"left": 1, "top": 1, "width": 0, "height": 100}})").has_value());
        Assert::IsFalse(
            ReadBack(R"({"window": {"left": 1e300, "top": 1, "width": 9, "height": 9}})").has_value());
        Assert::IsTrue(ReadBack(R"({"window": {"left": 1, "top": 1, "width": 9, "height": 9}})").has_value());
    }
};

} // namespace slipway::tests
