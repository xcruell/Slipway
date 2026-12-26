#pragma once

namespace slipway
{

// The direct child of the repeater that contains source, or is source itself. Null if there is none.
[[nodiscard]] winrt::Microsoft::UI::Xaml::UIElement FindElementOf(
    winrt::Microsoft::UI::Xaml::Controls::ItemsRepeater const& repeater,
    winrt::Windows::Foundation::IInspectable const& source);

// The index of the visible entry at a position inside of the repeater. -1 if there is none.
[[nodiscard]] int32_t FindIndexAt(winrt::Microsoft::UI::Xaml::Controls::ItemsRepeater const& repeater,
                                  winrt::Windows::Foundation::Point position);

// Scrolls to an entry and returns its element, which has its final place afterwards. Null if index does not
// exist. Replaces ItemsView::StartBringItemIntoView, which searches without end while the layout is outdated.
winrt::Microsoft::UI::Xaml::UIElement BringIntoView(
    winrt::Microsoft::UI::Xaml::Controls::ItemsView const& list, int32_t index,
    winrt::Microsoft::UI::Xaml::BringIntoViewOptions const& options);

void SelectOnly(winrt::Microsoft::UI::Xaml::Controls::ItemsView const& list, int32_t index);

} // namespace slipway
