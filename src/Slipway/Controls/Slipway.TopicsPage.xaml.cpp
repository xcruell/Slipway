#include "pch.h"
#include "Slipway/Controls/Slipway.TopicsPage.xaml.h"
#if __has_include("Slipway.TopicsPage.g.cpp")
#include "Slipway.TopicsPage.g.cpp"
#endif

#include "Slipway/Controls/PageClosing.h"
#include "Slipway/Controls/StyledElements.h"
#include "Slipway/Themes/ThemeResource.h"

namespace winrt::Slipway::implementation
{

using namespace Microsoft::UI::Xaml;

namespace
{

constexpr const wchar_t* ErrorContext = L"Page";

} // namespace

TopicsPage::TopicsPage(const wchar_t* heading, slipway::WheelScrolling& scrolling,
                       slipway::IconProvider& icons, slipway::ErrorReporter& errors,
                       std::function<void()> close)
    : m_heading{heading}, m_scrolling{scrolling}, m_icons{icons}, m_errors{errors}, m_close{std::move(close)}
{
}

void TopicsPage::InitializeComponent()
{
    TopicsPageT::InitializeComponent();
    PageHeading().Text(m_heading);
    m_scrolling.Enable(PageScroller());
    m_scrolling.Enable(TopicScroller());
    if (m_close)
    {
        slipway::EnablePageClosing(*this, CloseButton(), m_errors, m_close);
    }
    else
    {
        CloseButton().Visibility(Visibility::Collapsed);
    }
    SizeChanged(m_errors.Handler(get_weak(), ErrorContext,
                                 [](TopicsPage& self, auto&&, auto&&) { self.FitTopics(); }));
}

TopicsPage::Topic TopicsPage::AddTopic(const wchar_t* name, slipway::IconName icon,
                                       std::function<void()> show)
{
    const auto text = slipway::CreateText(name, L"TopicNameStyle");
    Controls::StackPanel content;
    content.Orientation(Controls::Orientation::Horizontal);
    content.Spacing(slipway::ThemeResource<double>(L"MenuColumnSpacing"));
    content.Children().Append(slipway::CreateIcon(m_icons.Get(icon), L"RowIconSize"));
    content.Children().Append(text);
    Topic topic;
    topic.Style(slipway::ThemeResource<Microsoft::UI::Xaml::Style>(L"TopicStyle"));
    topic.Content(content);
    Automation::AutomationProperties::SetName(topic, name);
    Controls::ToolTipService::SetToolTip(topic, box_value(hstring{name}));
    topic.Checked(m_errors.Handler(
        get_weak(), ErrorContext,
        [show = std::move(show), index = Topics().Children().Size()](TopicsPage& self, auto&&, auto&&) {
            if (self.m_place)
            {
                *self.m_place = {.topic = index};
            }
            self.m_updates.clear();
            self.Page().Children().Clear();
            show();
            self.PageScroller().ScrollTo(
                0, 0, Controls::ScrollingScrollOptions{Controls::ScrollingAnimationMode::Disabled});
        }));
    Topics().Children().Append(topic);
    m_topicNames.push_back(text);
    return topic;
}

void TopicsPage::Open(Topic const& topic)
{
    topic.IsChecked(true);
}

void TopicsPage::OpenLast(slipway::PagePlace& place)
{
    const slipway::PagePlace last = place;
    const auto topics = Topics().Children();
    Open(topics.GetAt(std::min(last.topic, topics.Size() - 1)).as<Topic>());
    m_place = &place;
    place = last;
    m_cardsArrived =
        Page().SizeChanged(m_errors.Handler(get_weak(), ErrorContext, [](TopicsPage& self, auto&&, auto&&) {
            self.Page().SizeChanged(self.m_cardsArrived);
            const auto scroller = self.PageScroller();
            scroller.ScrollTo(0, self.m_place->offset,
                              Controls::ScrollingScrollOptions{Controls::ScrollingAnimationMode::Disabled});
            scroller.ViewChanged(
                self.m_errors.Handler(self.get_weak(), ErrorContext, [](TopicsPage& page, auto&&, auto&&) {
                    page.m_place->offset = page.PageScroller().VerticalOffset();
                }));
        }));
}

void TopicsPage::FitTopics()
{
    const bool isWide = ActualWidth() >= slipway::ThemeResource<double>(L"SettingsTopicNamesMinWidth");
    for (const auto& name : m_topicNames)
    {
        name.Visibility(isWide ? Visibility::Visible : Visibility::Collapsed);
    }
    // A ScrollView that is as wide as its text can end the program: when the window moves to a monitor with
    // another scale, the rounded widths of both may never agree, and WinUI gives up after some attempts.
    constexpr float Unlimited = std::numeric_limits<float>::infinity();
    Topics().Measure({Unlimited, Unlimited});
    constexpr double RoomForRounding = 1;
    TopicScroller().Width(std::ceil(Topics().DesiredSize().Width) + RoomForRounding);
}

void TopicsPage::KeepUpdated(std::function<void()> update)
{
    update();
    m_updates.push_back(std::move(update));
}

void TopicsPage::Update()
{
    for (const auto& update : m_updates)
    {
        update();
    }
}

} // namespace winrt::Slipway::implementation
