#pragma once

namespace slipway
{

// For example "Ctrl+Shift+N", with the names of the keys in the current language.
[[nodiscard]] std::wstring DescribeKeys(winrt::Windows::System::VirtualKeyModifiers modifiers,
                                        winrt::Windows::System::VirtualKey key);

} // namespace slipway
