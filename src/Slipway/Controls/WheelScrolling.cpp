#include "pch.h"
#include "Slipway/Controls/WheelScrolling.h"

#include "Slipway.Core/Platform/MouseSettings.h"
#include "Slipway/Themes/ThemeResource.h"

namespace slipway
{

using namespace winrt::Microsoft::UI::Xaml;
using namespace winrt::Microsoft::UI::Xaml::Controls;

namespace
{

constexpr const wchar_t* ErrorContext = L"Scrolling";
constexpr std::chrono::milliseconds ScrollDuration{120};
// ScrollTo returns this if there is nothing to do.
constexpr int32_t NoMovement = -1;

} // namespace

WheelScrolling::WheelScrolling(UserSettings& settings, ErrorReporter& errors)
    : m_settings{settings}, m_errors{errors}
{
}

double WheelScrolling::Speed() const noexcept
{
    // The file may contain any number.
    return std::clamp(m_settings.Current().scrollSpeed.value_or(1), MinimumSpeed, MaximumSpeed);
}

void WheelScrolling::Speed(double speed)
{
    const double adjusted = std::clamp(speed, MinimumSpeed, MaximumSpeed);
    if (adjusted != Speed())
    {
        m_settings.Change([adjusted](Settings& settings) { settings.scrollSpeed = adjusted; });
    }
}

double WheelScrolling::DistancePerNotch(ScrollView const& view) const
{
    const auto lines = WheelScrollLines();
    if (!lines)
    {
        return view.ViewportHeight();
    }
    const double lineHeight = ThemeResource<double>(L"WheelLineHeight");
    // A page is the most that makes sense, otherwise entries would be skipped unseen.
    return std::min(*lines * lineHeight * Speed(), view.ViewportHeight());
}

void WheelScrolling::Enable(ScrollView const& view)
{
    // Shared by the handlers below.
    struct Movement
    {
        double target{};
        int32_t id{NoMovement};
    };
    const auto movement = std::make_shared<Movement>();

    view.IgnoredInputKinds(ScrollingInputKinds::MouseWheel);
    view.ScrollAnimationStarting(
        [&errors = m_errors](auto&&, ScrollingScrollAnimationStartingEventArgs const& args) {
            errors.Guard(ErrorContext, [&] {
                args.Animation().as<winrt::Microsoft::UI::Composition::KeyFrameAnimation>().Duration(
                    ScrollDuration);
            });
        });
    view.ScrollCompleted([movement](auto&&, ScrollingScrollCompletedEventArgs const& args) {
        // Movements that were replaced by a newer one end here as well.
        if (args.CorrelationId() == movement->id)
        {
            movement->id = NoMovement;
        }
    });
    view.PointerWheelChanged([this, movement](winrt::Windows::Foundation::IInspectable const& sender,
                                              Input::PointerRoutedEventArgs const& args) {
        m_errors.Guard(ErrorContext, [&] {
            const auto scrollView = sender.as<ScrollView>();
            const auto properties = args.GetCurrentPoint(scrollView).Properties();
            if (properties.IsHorizontalMouseWheel() ||
                args.KeyModifiers() != winrt::Windows::System::VirtualKeyModifiers::None)
            {
                return;
            }
            args.Handled(true);
            // Further notches during the movement add up, instead of starting again from the middle of it.
            const double start = movement->id == NoMovement ? scrollView.VerticalOffset() : movement->target;
            const double notches = static_cast<double>(properties.MouseWheelDelta()) / WHEEL_DELTA;
            movement->target = std::clamp(start - notches * DistancePerNotch(scrollView), 0.0,
                                          scrollView.ScrollableHeight());
            movement->id = scrollView.ScrollTo(scrollView.HorizontalOffset(), movement->target);
        });
    });
}

} // namespace slipway
