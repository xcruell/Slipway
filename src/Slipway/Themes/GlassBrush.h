#pragma once

#include "Slipway.GlassBrush.g.h"

#include "Slipway.Core/Themes/GlassMaterial.h"

namespace winrt::Slipway::implementation
{

struct GlassBrush : GlassBrushT<GlassBrush>
{
    GlassBrush() = default;

    // A tint that is completely opaque makes it a plain color.
    void Show(const slipway::GlassMaterial& glass);

    void OnConnected();
    void OnDisconnected();

private:
    void CreateBrush();

    slipway::GlassMaterial m_glass;
    bool m_isConnected{};
};

} // namespace winrt::Slipway::implementation

namespace winrt::Slipway::factory_implementation
{

struct GlassBrush : GlassBrushT<GlassBrush, implementation::GlassBrush>
{
};

} // namespace winrt::Slipway::factory_implementation
