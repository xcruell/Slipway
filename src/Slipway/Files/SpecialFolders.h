#pragma once

#include "Slipway.Core/Platform/KnownFolders.h"
#include "Slipway/Themes/Icons.h"

namespace slipway
{

// How the folders of the user are called in the present language. Home has the name of the user instead.
[[nodiscard]] std::wstring NameOf(SpecialFolder folder);
[[nodiscard]] IconName IconOf(SpecialFolder folder);

} // namespace slipway
