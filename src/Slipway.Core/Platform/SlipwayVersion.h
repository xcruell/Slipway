#pragma once

// Goes up with new parts. Also used by the resource compiler, for the example.
#define SLIPWAY_VERSION_NUMBERS 0, 3, 0, 0
#define SLIPWAY_VERSION_TEXT "0.3.0"

#ifndef RC_INVOKED

namespace slipway
{

inline constexpr const wchar_t* SlipwayVersion = L"" SLIPWAY_VERSION_TEXT;
inline constexpr const wchar_t* SlipwayRepository = L"xcruell/Slipway";

} // namespace slipway

#endif
