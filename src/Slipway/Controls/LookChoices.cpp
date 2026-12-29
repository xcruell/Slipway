#include "pch.h"
#include "Slipway/Controls/LookChoices.h"

#include <array>

#include "Slipway.Core/Language/Language.h"
#include "Slipway/Composition/BackgroundWork.h"
#include "Slipway/Controls/ChoiceButton.h"
#include "Slipway/Controls/ColorButton.h"
#include "Slipway/Controls/StyledElements.h"
#include "Slipway/Themes/ThemeResource.h"

namespace slipway
{

using namespace winrt::Microsoft::UI::Xaml;
using namespace winrt::Microsoft::UI::Xaml::Controls;

namespace
{

constexpr const wchar_t* ErrorContext = L"Look";

constexpr std::array<uint32_t, 11> Colors{0x3A9BF5, 0x2BB8C4, 0x3FA66B, 0x9BC53D, 0xF2C230, 0xF2793A,
                                          0xE5484D, 0xF0627A, 0xC65BCF, 0x9A6BF5, 0x7C8DA3};

VariableSizedWrapGrid CreateChoices()
{
    VariableSizedWrapGrid choices;
    choices.Orientation(Orientation::Horizontal);
    choices.HorizontalAlignment(HorizontalAlignment::Left);
    return choices;
}

RadioButton AddChoice(Panel const& panel, std::wstring_view name, UIElement const& content, bool isChosen,
                      ErrorReporter& errors, std::function<void()> choose)
{
    const auto choice =
        CreateChoiceButton(winrt::hstring{name}, content, isChosen, errors, std::move(choose));
    choice.Width(ThemeResource<double>(L"LookChoiceSize"));
    choice.Height(ThemeResource<double>(L"LookChoiceSize"));
    panel.Children().Append(choice);
    return choice;
}

// Choosing it brings back the last own color, and a click also opens the choice of another one.
void AddOwnColor(Panel const& colors, std::optional<uint32_t> current, ErrorReporter& errors,
                 const std::function<void(std::optional<uint32_t>)>& pick)
{
    const auto own = std::make_shared<uint32_t>(current.value_or(Colors.front()));
    const ColorFlyout picker{errors, [pick, own](uint32_t color) {
                                 *own = color;
                                 pick(color);
                             }};
    picker.Show(*own);
    Shapes::Ellipse dot;
    dot.Style(ThemeResource<Style>(L"RainbowDotStyle"));
    const winrt::hstring name{CurrentTexts().ownColor()};
    const auto choice =
        AddChoice(colors, name, dot, current && std::ranges::find(Colors, *current) == Colors.end(), errors,
                  [pick, own] { pick(*own); });
    ToolTipService::SetToolTip(choice, winrt::box_value(name));
    choice.Click([&errors, picker](winrt::Windows::Foundation::IInspectable const& sender, auto&&) {
        errors.Guard(ErrorContext, [&] { picker.Element().ShowAt(sender.as<FrameworkElement>()); });
    });
}

} // namespace

UIElement CreateColorChoices(std::optional<uint32_t> current, UIElement const& usual, ErrorReporter& errors,
                             std::function<void(std::optional<uint32_t>)> pick)
{
    const auto colors = CreateChoices();
    AddChoice(colors, CurrentTexts().usualColor(), usual, !current, errors, [pick] { pick(std::nullopt); });
    for (const uint32_t color : Colors)
    {
        Shapes::Ellipse dot;
        dot.Style(ThemeResource<Style>(L"ColorDotStyle"));
        dot.Fill(Media::SolidColorBrush{ToColor(color)});
        AddChoice(colors, std::format(L"#{:06X}", color), dot, current == color, errors,
                  [pick, color] { pick(color); });
    }
    AddOwnColor(colors, current, errors, pick);
    return colors;
}

UIElement CreateSymbolChoices(const std::wstring& current, IconProvider& icons, ErrorReporter& errors,
                              std::function<void(const std::wstring&)> pick)
{
    const auto symbols = CreateChoices();
    AddChoice(symbols, CurrentTexts().noSymbol(), CreateText(L"–", L"FormTextStyle"), current.empty(), errors,
              [pick] { pick({}); });
    for (const wchar_t* symbol : LookSymbols)
    {
        AddChoice(symbols, symbol, CreateIcon(icons.ForSymbol(symbol), L"ColorDotSize"), current == symbol,
                  errors, [pick, symbol] { pick(symbol); });
    }
    return symbols;
}

void ChooseOwnImage(const IconStore& store, const FileChooser& chooser, ErrorReporter& errors,
                    std::function<void(Result<std::wstring>)> chosen)
{
    chooser.ChooseFile(ImageEndings(),
                       [&store, &errors, chosen = std::move(chosen)](const std::wstring& path) {
                           RunInBackground(
                               errors, ErrorContext, {},
                               [&store, path] {
                                   const auto com = wil::CoInitializeEx(COINIT_MULTITHREADED);
                                   return store.KeepFile(path);
                               },
                               chosen);
                       });
}

std::wstring DescribeImageError(const FileError& error, std::wstring_view programName)
{
    return error.kind == FileErrorKind::Damaged ? CurrentTexts().notAnImage(programName) : error.Message();
}

} // namespace slipway
