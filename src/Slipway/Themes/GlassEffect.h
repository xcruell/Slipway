#pragma once

#include <winrt/Windows.Graphics.Effects.h>

#include "Slipway.Core/Themes/GlassMaterial.h"

namespace slipway
{

// Describes glass for a compositor: source is blurred, its brightness limited, and the tint laid over it.
// Works with the compositor of Windows as well as with the one of WinUI. Unlike the acrylic of WinUI, it does
// not turn itself off together with the transparency effects of Windows: glass is only shown if the user has
// chosen it in the program.
[[nodiscard]] winrt::Windows::Graphics::Effects::IGraphicsEffect CreateGlassEffect(
    const GlassMaterial& glass, winrt::Windows::Graphics::Effects::IGraphicsEffectSource const& source);

// The parts of this effect that a finished brush can change, by the name it knows them by. That is everything
// except for the saturation.
[[nodiscard]] std::vector<std::pair<winrt::hstring, float>> ChangeableProperties(const GlassMaterial& glass);

} // namespace slipway
