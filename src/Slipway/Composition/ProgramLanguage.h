#pragma once

namespace slipway
{

// Sets the language of the program, Windows dialogs and WinUI. chosen comes from the settings and is empty if
// it follows Windows. An open window keeps its texts and has to be replaced.
void ApplyLanguage(std::wstring_view chosen);

} // namespace slipway
