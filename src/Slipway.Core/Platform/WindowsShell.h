#pragma once

#include <string>

namespace slipway
{

// Opens a folder, a page of the Windows settings or a website with the program that Windows has chosen for
// it. Throws if Windows cannot.
void OpenWithWindows(const std::wstring& target);

} // namespace slipway
