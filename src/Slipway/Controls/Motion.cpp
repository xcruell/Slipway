#include "pch.h"
#include "Slipway/Controls/Motion.h"

#include <winrt/Microsoft.UI.Composition.h>
#include <winrt/Microsoft.UI.Xaml.Hosting.h>
#include <winrt/Windows.UI.ViewManagement.h>

namespace slipway
{

using namespace winrt::Microsoft::UI::Composition;
using winrt::Microsoft::UI::Xaml::UIElement;
using winrt::Microsoft::UI::Xaml::Hosting::ElementCompositionPreview;
using winrt::Windows::Foundation::Point;
using winrt::Windows::Foundation::Numerics::float2;
using winrt::Windows::Foundation::Numerics::float3;

namespace
{

constexpr std::chrono::milliseconds FadeTime{180};
constexpr std::chrono::milliseconds GlideTime{200};

// Starts fast and comes to rest softly.
CompositionEasingFunction ComingToRest(Compositor const& compositor)
{
    return compositor.CreateCubicBezierEasingFunction({0.1f, 0.9f}, {0.2f, 1.0f});
}

void StartFade(UIElement const& element, float from, float to, std::chrono::milliseconds time)
{
    const Visual visual = ElementCompositionPreview::GetElementVisual(element);
    const auto fade = visual.Compositor().CreateScalarKeyFrameAnimation();
    fade.InsertKeyFrame(0, from);
    fade.InsertKeyFrame(1, to);
    fade.Duration(time);
    visual.StartAnimation(L"Opacity", fade);
}

void StartGlide(UIElement const& element, float3 offset)
{
    ElementCompositionPreview::SetIsTranslationEnabled(element, true);
    const Visual visual = ElementCompositionPreview::GetElementVisual(element);
    const auto glide = visual.Compositor().CreateVector3KeyFrameAnimation();
    glide.InsertKeyFrame(0, offset);
    glide.InsertKeyFrame(1, {}, ComingToRest(visual.Compositor()));
    glide.Duration(GlideTime);
    visual.StartAnimation(L"Translation", glide);
}

} // namespace

bool AnimationsEnabled()
{
    return winrt::Windows::UI::ViewManagement::UISettings{}.AnimationsEnabled();
}

void FadeIn(UIElement const& element, float3 offset)
{
    if (!AnimationsEnabled())
    {
        return;
    }
    StartFade(element, 0, 1, FadeTime);
    if (offset != float3{})
    {
        StartGlide(element, offset);
    }
}

void FadeOut(UIElement const& element)
{
    if (AnimationsEnabled())
    {
        StartFade(element, 1, 0, WindowFadeTime);
    }
}

PlacesBefore::PlacesBefore(UIElement const& container) : m_container{container} {}

void PlacesBefore::Remember(int32_t key, UIElement const& element)
{
    m_places.insert_or_assign(key, element.TransformToVisual(m_container).TransformPoint({}));
}

void PlacesBefore::GlideFrom(int32_t key, UIElement const& element) const
{
    const auto place = m_places.find(key);
    if (place == m_places.end())
    {
        return;
    }
    const Point now = element.TransformToVisual(m_container).TransformPoint({});
    if (now != place->second && AnimationsEnabled())
    {
        StartGlide(element, {place->second.X - now.X, place->second.Y - now.Y, 0});
    }
}

} // namespace slipway
