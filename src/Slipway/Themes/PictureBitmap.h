#pragma once

#include "Slipway.Core/Domain/Picture.h"

namespace slipway
{

// The pixels in the form that XAML can show. Call it only on the UI thread.
[[nodiscard]] winrt::Microsoft::UI::Xaml::Media::ImageSource CreateBitmap(const Picture& picture);

} // namespace slipway
