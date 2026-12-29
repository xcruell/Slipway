#pragma once

#include "Slipway.Core/Domain/Picture.h"

namespace slipway
{

// The pixels in the form that XAML can show. Call it only on the UI thread.
[[nodiscard]] winrt::Microsoft::UI::Xaml::Media::ImageSource CreateBitmap(const Picture& picture);

// A copy of a file in the memory, such as an image, as Windows and image sources want to read it.
[[nodiscard]] winrt::Windows::Storage::Streams::IRandomAccessStream StreamOf(std::span<const char> file);

} // namespace slipway
