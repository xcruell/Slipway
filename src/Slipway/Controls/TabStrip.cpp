#include "pch.h"
#include "Slipway/Controls/TabStrip.h"

#include "Slipway.Core/Language/Language.h"
#include "Slipway/Controls/MiddleClick.h"
#include "Slipway/Controls/StyledElements.h"
#include "Slipway/Themes/ThemeResource.h"

namespace slipway
{

using namespace winrt::Microsoft::UI::Xaml;
using namespace winrt::Microsoft::UI::Xaml::Controls;

namespace
{

constexpr const wchar_t* ErrorContext = L"Tabs";

ColumnDefinition AutoColumn()
{
    ColumnDefinition column;
    column.Width(GridLengthHelper::Auto());
    return column;
}

} // namespace

TabStrip::TabStrip(Actions actions, IconProvider& icons, ErrorReporter& errors)
    : m_actions{std::make_shared<const Actions>(std::move(actions))}, m_errors{errors}
{
    m_newTab.Style(ThemeResource<Style>(L"ToolbarButtonStyle"));
    m_newTab.Content(CreateIcon(icons.Get(Icon::NewTab), L"ToolbarIconSize"));
    Automation::AutomationProperties::SetName(m_newTab, CurrentTexts().newTab());
    NewTabShortcut({});
    m_newTab.Click([actions = m_actions, &errors](auto&&, auto&&) {
        errors.Guard(ErrorContext, [&] { actions->openNew(); });
    });
    m_strip.ColumnDefinitions().Append(AutoColumn());
    m_strip.Children().Append(m_newTab);
}

const Grid& TabStrip::Element() const noexcept
{
    return m_strip;
}

void TabStrip::NewTabShortcut(std::wstring_view keys) const
{
    const std::wstring_view name = CurrentTexts().newTab();
    ToolTipService::SetToolTip(
        m_newTab, winrt::box_value(keys.empty() ? std::wstring{name} : std::format(L"{} ({})", name, keys)));
}

void TabStrip::Show(const std::vector<TabHeader>& tabs)
{
    Resize(tabs.size());
    const Texts& texts = CurrentTexts();
    for (size_t index = 0; index < tabs.size(); ++index)
    {
        const TabHeader& tab = tabs[index];
        const Header& header = m_headers[index];
        header.icon.Source(tab.icon);
        if (header.name.Text() != tab.name)
        {
            header.name.Text(tab.name);
        }
        ToolTipService::SetToolTip(header.button, winrt::box_value(tab.toolTip));
        const std::wstring name = tab.hasUnsavedChanges ? texts.unsavedTab(tab.name) : tab.name;
        Automation::AutomationProperties::SetName(
            header.button, tab.state == TabState::Active ? texts.activeTab(name) : texts.tab(name));
        header.plate.Visibility(tab.state == TabState::Inactive ? Visibility::Collapsed
                                                                : Visibility::Visible);
        header.plate.Opacity(tab.state == TabState::Active ? 1
                                                           : ThemeResource<double>(L"ChoicePlateOpacity"));
        header.unsaved.Visibility(tab.hasUnsavedChanges ? Visibility::Visible : Visibility::Collapsed);
    }
}

void TabStrip::Resize(size_t count)
{
    // The button stays the last child, so that the tab key reaches it last.
    while (m_headers.size() > count)
    {
        const auto last = static_cast<uint32_t>(m_headers.size()) - 1;
        m_strip.Children().RemoveAt(last);
        m_strip.ColumnDefinitions().RemoveAt(last);
        m_headers.pop_back();
    }
    while (m_headers.size() < count)
    {
        const size_t index = m_headers.size();
        m_headers.push_back(CreateHeader(index));
        ColumnDefinition column;
        column.Width(GridLengthHelper::FromValueAndType(1, GridUnitType::Star));
        column.MaxWidth(ThemeResource<double>(L"TabMaxWidth"));
        m_strip.ColumnDefinitions().InsertAt(static_cast<uint32_t>(index), column);
        Grid::SetColumn(m_headers.back().element, static_cast<int32_t>(index));
        m_strip.Children().InsertAt(static_cast<uint32_t>(index), m_headers.back().element);
    }
    Grid::SetColumn(m_newTab, static_cast<int32_t>(count));
}

TabStrip::Header TabStrip::CreateHeader(size_t index)
{
    Header header;
    header.icon = CreateIcon(nullptr, L"TabIconSize");
    header.name = CreateText({}, L"TabNameStyle");
    header.unsaved.Style(ThemeResource<Style>(L"UnsavedDotStyle"));

    Grid label;
    label.Padding(ThemeResource<Thickness>(L"TabPadding"));
    label.ColumnSpacing(ThemeResource<double>(L"ToolbarTextSpacing"));
    label.ColumnDefinitions().Append(AutoColumn());
    label.ColumnDefinitions().Append(ColumnDefinition{});
    label.ColumnDefinitions().Append(AutoColumn());
    Grid::SetColumn(header.name, 1);
    Grid::SetColumn(header.unsaved, 2);
    label.Children().Append(header.icon);
    label.Children().Append(header.name);
    label.Children().Append(header.unsaved);
    header.plate.Style(ThemeResource<Style>(L"TabPlateStyle"));
    Grid content;
    content.Children().Append(header.plate);
    content.Children().Append(label);
    header.button.Style(ThemeResource<Style>(L"TabStyle"));
    header.button.Content(content);

    Button close;
    close.Style(ThemeResource<Style>(L"TabCloseButtonStyle"));
    close.HorizontalAlignment(HorizontalAlignment::Right);
    close.VerticalAlignment(VerticalAlignment::Center);
    close.Content(ThemeResource<DataTemplate>(L"CloseGlyph").LoadContent());
    Automation::AutomationProperties::SetName(close, CurrentTexts().closeTab());

    // Side by side, because a button must not contain another one.
    header.element.Height(ThemeResource<double>(L"TabHeight"));
    header.element.Margin(ThemeResource<Thickness>(L"TabMargin"));
    header.element.Children().Append(header.button);
    header.element.Children().Append(close);

    const auto run = [actions = m_actions, &errors = m_errors, index](auto action) {
        return [actions, &errors, index, action](auto&&, auto&&) {
            errors.Guard(ErrorContext, [&] { ((*actions).*action)(index); });
        };
    };
    header.button.Click(run(&Actions::activate));
    close.Click(run(&Actions::close));
    OnMiddleClick(header.element, m_errors, [actions = m_actions, index](auto&&) { actions->close(index); });
    return header;
}

std::optional<size_t> TabStrip::TabAt(DragEventArgs const& position) const
{
    for (size_t index = 0; index < m_headers.size(); ++index)
    {
        const auto& element = m_headers[index].element;
        const float place = position.GetPosition(element).X;
        if (place >= 0 && place < element.ActualWidth())
        {
            return index;
        }
    }
    return std::nullopt;
}

FrameworkElement TabStrip::ElementOf(size_t tab) const
{
    return m_headers[tab].element;
}

} // namespace slipway
