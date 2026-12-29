#include "pch.h"
#include "Slipway/Controls/TabStrip.h"

#include "Slipway.Core/Language/Language.h"
#include "Slipway/Controls/ColorButton.h"
#include "Slipway/Controls/MiddleClick.h"
#include "Slipway/Controls/Motion.h"
#include "Slipway/Controls/RightClick.h"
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

// Without a color, the element gets back the one of its style.
void Paint(Border const& element, DependencyProperty const& property, std::optional<uint32_t> color)
{
    if (color)
    {
        element.SetValue(property, Media::SolidColorBrush{ToColor(*color)});
    }
    else
    {
        element.ClearValue(property);
    }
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
    Apply({});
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

void TabStrip::Show(const std::vector<TabHeader>& tabs, const std::vector<TabGroupHeader>& groups)
{
    m_headers.resize(std::min(m_headers.size(), tabs.size()));
    while (m_headers.size() < tabs.size())
    {
        m_headers.push_back(CreateHeader(m_headers.size()));
    }
    m_groups.resize(std::min(m_groups.size(), groups.size()));
    while (m_groups.size() < groups.size())
    {
        m_groups.push_back(CreateGroupHeader(m_groups.size()));
    }
    for (size_t index = 0; index < tabs.size(); ++index)
    {
        const auto& group = tabs[index].group;
        Fill(m_headers[index], tabs[index], group ? &groups[*group] : nullptr);
    }
    for (size_t index = 0; index < groups.size(); ++index)
    {
        const auto count = std::ranges::count(tabs, std::optional{index}, &TabHeader::group);
        Fill(m_groups[index], groups[index], static_cast<size_t>(count));
    }
    if (std::vector<Column> columns = ArrangeColumns(tabs, groups); columns != m_columns)
    {
        Move(std::move(columns), tabs);
    }
    m_tabs = tabs;
}

void TabStrip::Fill(const Header& header, const TabHeader& tab, const TabGroupHeader* group) const
{
    const Texts& texts = CurrentTexts();
    header.icon.Source(tab.icon);
    if (header.name.Text() != tab.name)
    {
        header.name.Text(tab.name);
    }
    ToolTipService::SetToolTip(header.button, winrt::box_value(tab.toolTip));
    const std::wstring name = tab.hasUnsavedChanges ? texts.unsavedTab(tab.name) : tab.name;
    Automation::AutomationProperties::SetName(
        header.button, tab.state == TabState::Active ? texts.activeTab(name) : texts.tab(name));
    header.plate.Visibility(tab.state == TabState::Inactive ? Visibility::Collapsed : Visibility::Visible);
    header.plate.Opacity(tab.state == TabState::Active ? 1 : ThemeResource<double>(L"ChoicePlateOpacity"));
    header.unsaved.Visibility(tab.hasUnsavedChanges ? Visibility::Visible : Visibility::Collapsed);
    Paint(header.tint, Border::BackgroundProperty(), tab.color);
    Paint(header.plate, Border::BorderBrushProperty(), tab.color);
    Paint(header.line, Border::BackgroundProperty(), group ? group->color : std::nullopt);
    header.line.Visibility(group ? Visibility::Visible : Visibility::Collapsed);
}

void TabStrip::Fill(const GroupHeader& header, const TabGroupHeader& group, size_t tabs) const
{
    header.icon.Source(group.icon);
    header.icon.Visibility(group.icon ? Visibility::Visible : Visibility::Collapsed);
    header.name.Text(group.name);
    header.count.Text(std::to_wstring(tabs));
    header.count.Visibility(group.isCollapsed ? Visibility::Visible : Visibility::Collapsed);
    Paint(header.tint, Border::BackgroundProperty(), group.color);
    const winrt::hstring description{CurrentTexts().tabGroup(group.name, tabs)};
    ToolTipService::SetToolTip(header.button, winrt::box_value(description));
    Automation::AutomationProperties::SetName(header.button, description);
}

std::vector<TabStrip::Column> TabStrip::ArrangeColumns(const std::vector<TabHeader>& tabs,
                                                       const std::vector<TabGroupHeader>& groups)
{
    std::vector<Column> columns;
    // Even if its tabs are not side by side, a group has only one heading.
    std::vector<bool> hasHeading(groups.size());
    for (size_t index = 0; index < tabs.size(); ++index)
    {
        const auto& group = tabs[index].group;
        if (group && !hasHeading[*group])
        {
            hasHeading[*group] = true;
            columns.push_back({.isGroup = true, .index = *group});
        }
        if (!group || !groups[*group].isCollapsed || tabs[index].state != TabState::Inactive)
        {
            columns.push_back({.index = index});
        }
    }
    return columns;
}

FrameworkElement TabStrip::ElementOf(const Column& column) const
{
    return column.isGroup ? m_groups[column.index].button.as<FrameworkElement>()
                          : m_headers[column.index].element;
}

void TabStrip::Apply(std::vector<Column> columns)
{
    m_columns = std::move(columns);
    std::vector<FrameworkElement> elements;
    for (const Column& column : m_columns)
    {
        elements.push_back(ElementOf(column));
    }
    // The last child, so that the tab key reaches it last.
    elements.push_back(m_newTab);
    m_strip.ColumnDefinitions().Clear();
    for (size_t index = 0; index < elements.size(); ++index)
    {
        ColumnDefinition definition = AutoColumn();
        if (index < m_columns.size() && !m_columns[index].isGroup)
        {
            definition.Width(GridLengthHelper::FromValueAndType(1, GridUnitType::Star));
            definition.MaxWidth(ThemeResource<double>(L"TabMaxWidth"));
        }
        m_strip.ColumnDefinitions().Append(definition);
        Grid::SetColumn(elements[index], static_cast<int32_t>(index));
    }
    // Elements that stay keep the focus.
    const auto children = m_strip.Children();
    for (uint32_t index = children.Size(); index-- > 0;)
    {
        if (std::ranges::find(elements, children.GetAt(index).as<FrameworkElement>()) == elements.end())
        {
            children.RemoveAt(index);
        }
    }
    for (uint32_t index = 0; index < elements.size(); ++index)
    {
        uint32_t current = 0;
        const bool isThere = children.IndexOf(elements[index], current);
        if (isThere && current != index)
        {
            children.RemoveAt(current);
        }
        if (!isThere || current != index)
        {
            children.InsertAt(index, elements[index]);
        }
    }
}

void TabStrip::Move(std::vector<Column> columns, const std::vector<TabHeader>& tabs)
{
    PlacesBefore places{m_strip};
    const std::vector<Column> before = m_columns;
    const bool isMoving = m_strip.IsLoaded() && !before.empty();
    if (isMoving)
    {
        for (size_t index = 0; index < before.size(); ++index)
        {
            const FrameworkElement element =
                m_strip.Children().GetAt(static_cast<uint32_t>(index)).as<FrameworkElement>();
            places.Remember(static_cast<int32_t>(index), element);
        }
    }
    Apply(std::move(columns));
    if (!isMoving)
    {
        return;
    }
    m_strip.UpdateLayout();
    for (const Column& column : m_columns)
    {
        const auto same = std::ranges::find_if(before, [&](const Column& other) {
            if (column.isGroup || other.isGroup)
            {
                return column == other;
            }
            // Tabs have no name of their own, so what they show has to tell which one is which.
            const TabHeader& tab = tabs[column.index];
            const TabHeader& known = m_tabs[other.index];
            return tab.toolTip == known.toolTip && tab.name == known.name;
        });
        if (same == before.end())
        {
            FadeIn(ElementOf(column));
        }
        else
        {
            places.GlideFrom(static_cast<int32_t>(same - before.begin()), ElementOf(column));
        }
    }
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
    header.tint.Style(ThemeResource<Style>(L"TabTintStyle"));
    header.line.Style(ThemeResource<Style>(L"TabGroupLineStyle"));
    Grid content;
    content.Children().Append(header.tint);
    content.Children().Append(header.plate);
    content.Children().Append(header.line);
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
    if (m_actions->showMenu)
    {
        OnMenuRequested(header.element, m_errors,
                        [actions = m_actions, index, owner = winrt::make_weak(header.element)](
                            auto&&, std::optional<winrt::Windows::Foundation::Point> position) {
                            if (const auto element = owner.get())
                            {
                                actions->showMenu(index, element, position);
                            }
                        });
    }
    return header;
}

TabStrip::GroupHeader TabStrip::CreateGroupHeader(size_t index)
{
    GroupHeader header;
    header.icon = CreateIcon(nullptr, L"TabIconSize");
    header.name = CreateText({}, L"TabNameStyle");
    header.name.MaxWidth(ThemeResource<double>(L"TabGroupNameMaxWidth"));
    header.count = CreateText({}, L"TabNameStyle");
    header.tint.Style(ThemeResource<Style>(L"TabGroupTintStyle"));
    StackPanel label;
    label.Orientation(Orientation::Horizontal);
    label.Padding(ThemeResource<Thickness>(L"TabGroupPadding"));
    label.Spacing(ThemeResource<double>(L"ToolbarTextSpacing"));
    label.Children().Append(header.icon);
    label.Children().Append(header.name);
    label.Children().Append(header.count);
    Grid content;
    content.Children().Append(header.tint);
    content.Children().Append(label);
    header.button.Style(ThemeResource<Style>(L"TabStyle"));
    header.button.Height(ThemeResource<double>(L"TabHeight"));
    header.button.Margin(ThemeResource<Thickness>(L"TabMargin"));
    header.button.Content(content);
    header.button.Click([actions = m_actions, &errors = m_errors, index](auto&&, auto&&) {
        errors.Guard(ErrorContext, [&] { actions->toggleGroup(index); });
    });
    OnMenuRequested(header.button, m_errors,
                    [actions = m_actions, index, owner = winrt::make_weak(header.button)](
                        auto&&, std::optional<winrt::Windows::Foundation::Point> position) {
                        if (const auto element = owner.get())
                        {
                            actions->showGroupMenu(index, element, position);
                        }
                    });
    return header;
}

std::optional<size_t> TabStrip::TabAt(DragEventArgs const& position) const
{
    for (const Column& column : m_columns)
    {
        const FrameworkElement element = ElementOf(column);
        const float place = position.GetPosition(element).X;
        if (!column.isGroup && place >= 0 && place < element.ActualWidth())
        {
            return column.index;
        }
    }
    return std::nullopt;
}

FrameworkElement TabStrip::ElementOf(size_t tab) const
{
    return m_headers[tab].element;
}

} // namespace slipway
