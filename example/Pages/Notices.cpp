#include "pch.h"
#include "Pages/Pages.h"

#include "Slipway/Controls/SettingsCard.h"

namespace example
{

namespace
{

constexpr int Files = 60;

// Pretends to copy files. A real program does its work on another thread and reports from there.
void PretendToWork(Services& services)
{
    using winrt::Microsoft::UI::Dispatching::DispatcherQueue;
    struct Work
    {
        std::unique_ptr<slipway::RunningWork> card;
        winrt::Microsoft::UI::Dispatching::DispatcherQueueTimer timer{
            DispatcherQueue::GetForCurrentThread().CreateTimer()};
        int finished{};
        bool isCancelled{};
        bool isPaused{};
    };
    const auto work = std::make_shared<Work>();
    work->card = services.notices.ShowWork(
        L"Copying files (only as an example)", [work] { work->isCancelled = true; },
        [work](bool isPaused) { work->isPaused = isPaused; });
    work->timer.Interval(std::chrono::milliseconds{100});
    work->timer.Tick([work, &services](auto&&, auto&&) {
        services.errors.Guard(L"Example", [&] {
            if (work->isCancelled || work->finished == Files)
            {
                work->timer.Stop();
                services.notices.Show(work->isCancelled ? L"Cancelled" : L"All files are copied");
                work->card.reset();
                return;
            }
            work->finished += work->isPaused ? 0 : 1;
            work->card->Report(static_cast<double>(work->finished) / Files,
                               std::format(L"{} of {} files", work->finished, Files));
        });
    });
    work->timer.Start();
}

} // namespace

void ShowNotices(Panel const& page, Services& services)
{
    auto& errors = services.errors;
    const auto notices = slipway::AddCard(page, services.sections, L"Notices", L"example.notices");
    slipway::AddHint(notices, L"They appear at the bottom of the window and disappear by themselves, but not "
                              L"while the mouse is over them.");
    slipway::AddButton(notices, L"Show a notice", errors, [&services] { services.notices.Show(L"Saved"); });
    slipway::AddButton(notices, L"With an action", errors, [&services] {
        services.notices.Show(
            L"Moved to the recycle bin (only as an example)",
            slipway::Notices::Action{L"Undo", [&services] { services.notices.Show(L"It is back again"); }});
    });

    const auto progress = slipway::AddCard(page, services.sections, L"Progress", L"example.progress");
    slipway::AddHint(progress, L"Work that ends within a moment does not show anything. Several can run at "
                               L"the same time.");
    slipway::AddButton(progress, L"Start work", errors, [&services] { PretendToWork(services); });

    const auto window = slipway::AddCard(page, services.sections, L"Window", L"example.window");
    slipway::AddHint(window,
                     L"The window opens where it was closed, also maximized. If that screen is gone, it "
                     L"moves to one that exists. A second window opens slightly beside the first one.");
}

} // namespace example
