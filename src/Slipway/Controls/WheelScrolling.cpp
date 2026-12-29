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
// The scrolling methods return this if there is nothing to do.
constexpr int32_t NoMovement = -1;

// The share of its speed that a movement loses in a second. It covers most of the way in the first tenth.
constexpr float Decay = 0.99999f;
// WinUI ends a movement as soon as it is slower than this.
constexpr double SlowestSpeed = 30;
// Windows limits the speed, which would cost a part of longer ways.
constexpr double LongestPush = 800;

// The speed that is needed to move by distance.
double SpeedFor(double distance)
{
    static const double Rate = -std::log(1 - static_cast<double>(Decay));
    return distance * Rate;
}

// 1, 0 or -1.
double DirectionOf(double distance)
{
    return distance == 0 ? 0 : std::copysign(1, distance);
}

} // namespace

WheelScrolling::WheelScrolling(UserSettings& settings, ErrorReporter& errors)
    : m_settings{settings}, m_errors{errors}
{
}

double WheelScrolling::Speed() const noexcept
{
    // The file may contain any number.
    const Settings& settings = m_settings.Current();
    return std::clamp(settings.scrollSpeed.value_or(settings.standard.scrollSpeed), MinimumSpeed,
                      MaximumSpeed);
}

void WheelScrolling::Speed(double speed)
{
    const double adjusted = std::clamp(speed, MinimumSpeed, MaximumSpeed);
    if (adjusted != Speed())
    {
        m_settings.Change([adjusted](Settings& settings) { settings.scrollSpeed = adjusted; });
    }
}

void WheelScrolling::ResetSpeed()
{
    m_settings.Change([](Settings& settings) { settings.scrollSpeed.reset(); });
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
        // 0 at rest, and for movements without a push.
        double direction{};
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
            movement->direction = 0;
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
            const double notches = static_cast<double>(properties.MouseWheelDelta()) / WHEEL_DELTA;
            const double distance = -notches * DistancePerNotch(scrollView);
            const double offset = scrollView.VerticalOffset();
            const bool isMoving = movement->id != NoMovement;
            const double previous = isMoving ? movement->target : offset;
            // Turning around starts at once, instead of first using up the rest of the way.
            const double start = (previous - offset) * distance < 0 ? offset : previous;
            // Never beyond the end, where the view would spring back.
            const double target = std::clamp(start + distance, 0.0, scrollView.ScrollableHeight());
            if (target == previous)
            {
                return;
            }
            movement->target = target;
            // A push would not replace such a movement, but add to it.
            const bool isMovingWithoutPush = isMoving && movement->direction == 0;
            if (!m_animations.AnimationsEnabled() || isMovingWithoutPush ||
                std::abs(target - offset) > LongestPush)
            {
                movement->direction = 0;
                movement->id = scrollView.ScrollTo(scrollView.HorizontalOffset(), target);
                return;
            }
            // Adds to a push that is still going on, so that several notches become one even movement.
            // Windows draws it at the rate of the screen. The last bit of the way needs some extra speed,
            // because WinUI already stops before the end.
            const double direction = DirectionOf(target - offset);
            const double speed =
                SpeedFor(target - previous) + (direction - movement->direction) * SlowestSpeed;
            movement->direction = direction;
            movement->id = scrollView.AddScrollVelocity(
                {0, static_cast<float>(speed)}, winrt::Windows::Foundation::Numerics::float2{Decay, Decay});
        });
    });
}

} // namespace slipway
