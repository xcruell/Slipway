#pragma once

namespace slipway
{

// The movements that all programs share. None of them delays anything: what moves is in its final place
// already and can be used. All of them do nothing if the user has turned off animations in Windows.
[[nodiscard]] bool AnimationsEnabled();

// How long a window takes to appear or disappear.
constexpr std::chrono::milliseconds WindowFadeTime{140};

// From transparent to opaque. Comes from offset, in pixels of the layout, if there is one.
void FadeIn(winrt::Microsoft::UI::Xaml::UIElement const& element,
            winrt::Windows::Foundation::Numerics::float3 offset = {});
// Stays transparent, for a window that is about to close.
void FadeOut(winrt::Microsoft::UI::Xaml::UIElement const& element);

// Lets elements glide to new places in a list. Create it before the change with the place of each one, then
// call GlideFrom for those that are still there after the layout.
class PlacesBefore
{
public:
    // Places are measured against container.
    explicit PlacesBefore(winrt::Microsoft::UI::Xaml::UIElement const& container);

    void Remember(int32_t key, winrt::Microsoft::UI::Xaml::UIElement const& element);
    // Nothing happens for a key without a place.
    void GlideFrom(int32_t key, winrt::Microsoft::UI::Xaml::UIElement const& element) const;

private:
    winrt::Microsoft::UI::Xaml::UIElement m_container;
    std::map<int32_t, winrt::Windows::Foundation::Point> m_places;
};

} // namespace slipway
