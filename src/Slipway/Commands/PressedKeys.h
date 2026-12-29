#pragma once

namespace slipway
{

// Whether the user is holding the key at the moment, for example during a click.
[[nodiscard]] bool IsKeyDown(winrt::Windows::System::VirtualKey key);

} // namespace slipway
