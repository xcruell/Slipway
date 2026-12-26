#pragma once

namespace slipway
{

// A size or style from the dictionaries in Themes, for code that cannot use {StaticResource}.
template <typename Value> [[nodiscard]] Value ThemeResource(const wchar_t* name)
{
    return winrt::unbox_value<Value>(
        winrt::Microsoft::UI::Xaml::Application::Current().Resources().Lookup(winrt::box_value(name)));
}

} // namespace slipway
