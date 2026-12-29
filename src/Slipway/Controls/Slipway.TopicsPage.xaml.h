#pragma once

#include "Slipway.TopicsPage.g.h"

#include "Slipway/Composition/ErrorReporter.h"
#include "Slipway/Controls/PagePlace.h"
#include "Slipway/Controls/WheelScrolling.h"
#include "Slipway/Themes/IconProvider.h"

namespace winrt::Slipway::implementation
{

// Topics on the left, and the cards of the chosen one beside them. The program adds the topics and fills the
// page.
struct TopicsPage : TopicsPageT<TopicsPage>
{
    using Topic = Microsoft::UI::Xaml::Controls::RadioButton;

    // Without close, the page has no button for it.
    TopicsPage(const wchar_t* heading, slipway::WheelScrolling& scrolling, slipway::IconProvider& icons,
               slipway::ErrorReporter& errors, std::function<void()> close);

    void InitializeComponent();

    // show adds the cards to Page. It runs whenever the user chooses the topic.
    Topic AddTopic(const wchar_t* name, slipway::IconName icon, std::function<void()> show);
    static void Open(Topic const& topic);
    // Goes back to where the user was, and keeps place up to date from then on.
    void OpenLast(slipway::PagePlace& place);

    // Runs now, and with every call of Update as long as the topic is shown.
    void KeepUpdated(std::function<void()> update);
    // For settings that may have changed elsewhere.
    void Update();

private:
    // Without their names, the topics fit into a narrow window as well.
    void FitTopics();

    std::wstring m_heading;
    slipway::WheelScrolling& m_scrolling;
    slipway::IconProvider& m_icons;
    slipway::ErrorReporter& m_errors;
    std::function<void()> m_close;
    std::vector<Microsoft::UI::Xaml::Controls::TextBlock> m_topicNames;
    std::vector<std::function<void()>> m_updates;
    slipway::PagePlace* m_place = nullptr;
    // Waits for the cards, because nothing can be scrolled before.
    winrt::event_token m_cardsArrived;
};

} // namespace winrt::Slipway::implementation
