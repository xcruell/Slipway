#include "pch.h"
#include "Slipway/Themes/GlassBrush.h"
#if __has_include("Slipway.GlassBrush.g.cpp")
#include "Slipway.GlassBrush.g.cpp"
#endif

#include <winrt/Microsoft.UI.Composition.h>

#include "Slipway/Themes/GlassEffect.h"

namespace winrt::Slipway::implementation
{

using namespace Microsoft::UI::Composition;

void GlassBrush::Show(const slipway::GlassMaterial& glass)
{
    if (glass == m_glass)
    {
        return;
    }
    m_glass = glass;
    if (m_isConnected)
    {
        CreateBrush();
    }
}

void GlassBrush::OnConnected()
{
    m_isConnected = true;
    CreateBrush();
}

void GlassBrush::OnDisconnected()
{
    m_isConnected = false;
    CompositionBrush(nullptr);
}

void GlassBrush::CreateBrush()
{
    const auto compositor = Microsoft::UI::Xaml::Media::CompositionTarget::GetCompositorForCurrentThread();
    const slipway::ColorValue tint = m_glass.tint;
    if (tint.alpha == 255)
    {
        CompositionBrush(compositor.CreateColorBrush({255, tint.red, tint.green, tint.blue}));
        return;
    }
    constexpr const wchar_t* Source = L"Backdrop";
    const auto brush = compositor
                           .CreateEffectFactory(
                               slipway::CreateGlassEffect(m_glass, CompositionEffectSourceParameter{Source}))
                           .CreateBrush();
    brush.SetSourceParameter(Source, compositor.CreateBackdropBrush());
    CompositionBrush(brush);
}

} // namespace winrt::Slipway::implementation
