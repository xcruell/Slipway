#pragma once

#include "Services.h"

namespace example
{

using Panel = winrt::Microsoft::UI::Xaml::Controls::StackPanel;

// Adds the cards of one topic. services outlives them.
using ShowPage = void (*)(Panel const& page, Services& services);

void ShowControls(Panel const& page, Services& services);
void ShowLists(Panel const& page, Services& services);
void ShowDialogs(Panel const& page, Services& services);
void ShowNotices(Panel const& page, Services& services);
void ShowMenus(Panel const& page, Services& services);
void ShowDocuments(Panel const& page, Services& services);
void ShowSplitView(Panel const& page, Services& services);
void ShowColorsAndIcons(Panel const& page, Services& services);
void ShowWindowsParts(Panel const& page, Services& services);

// Shows a folder, or a page of the Windows settings.
void OpenWithWindows(const std::wstring& target);

} // namespace example
