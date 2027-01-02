#pragma once

namespace slipway
{

// Puts text on the clipboard. It stays available after the program was closed.
void CopyText(std::wstring_view text);

} // namespace slipway
