#pragma once

#include "Slipway/Composition/ErrorReporter.h"

namespace slipway
{

// The card of running work.
struct WorkCard
{
    winrt::Microsoft::UI::Xaml::Controls::Border element;
    winrt::Microsoft::UI::Xaml::Controls::TextBlock detail{nullptr};
    winrt::Microsoft::UI::Xaml::Controls::ProgressBar bar;
    // Short work ends before the card appears.
    winrt::Microsoft::UI::Dispatching::DispatcherQueueTimer delay{nullptr};
};

// Work that takes a while, as a card with a bar at the bottom of the window. The card is gone together with
// this object. If the program closes first, nothing happens any more. Use it only on the UI thread.
class RunningWork
{
public:
    ~RunningWork();
    RunningWork(const RunningWork&) = delete;
    RunningWork& operator=(const RunningWork&) = delete;

    // Without a share from 0 to 1, the bar only shows that something is happening. detail may be empty.
    void Report(std::optional<double> share, std::wstring_view detail) const;

private:
    friend class Notices;
    RunningWork(Notices& notices, std::weak_ptr<WorkCard> card) noexcept;

    Notices& m_notices;
    // Belongs to Notices, because it must not live longer than XAML.
    std::weak_ptr<WorkCard> m_card;
};

// What the user should know but does not have to answer, at the bottom of the window.
class Notices
{
public:
    struct Action
    {
        std::wstring name;
        std::function<void()> run;
    };

    explicit Notices(ErrorReporter& errors);
    Notices(const Notices&) = delete;
    Notices& operator=(const Notices&) = delete;

    // surface fills the window. A new window takes over what the previous one shows.
    void Connect(winrt::Microsoft::UI::Xaml::Controls::Grid const& surface);
    // Call it when the last window closes.
    void Disconnect();

    // Replaces the previous one and disappears by itself, but not while the mouse or the focus is there.
    void Show(std::wstring_view text, std::optional<Action> action = std::nullopt);
    void Hide();
    // Without cancel, the user can only wait. Work that can be held gets a second button.
    [[nodiscard]] std::unique_ptr<RunningWork> ShowWork(std::wstring_view name, std::function<void()> cancel,
                                                        std::function<void(bool isPaused)> pause = {});

private:
    friend class RunningWork;
    void Remove(const std::shared_ptr<WorkCard>& card);
    void KeepWhileUsed(winrt::Microsoft::UI::Xaml::Controls::Border const& card) const;

    ErrorReporter& m_errors;
    winrt::Microsoft::UI::Xaml::Controls::Grid m_surface{nullptr};
    winrt::Microsoft::UI::Xaml::Controls::StackPanel m_panel{nullptr};
    winrt::Microsoft::UI::Xaml::Controls::Border m_notice{nullptr};
    std::vector<std::shared_ptr<WorkCard>> m_works;
    winrt::Microsoft::UI::Dispatching::DispatcherQueueTimer m_timer{nullptr};
};

} // namespace slipway
