#pragma once

#include <vector>

#include <Windows.h>
#include <wincodec.h>

#include "Slipway.Core/Domain/Picture.h"

namespace slipway
{

// The content of a PNG file with this image. Needs COM on the calling thread.
[[nodiscard]] HRESULT EncodePng(IWICImagingFactory& factory, IWICBitmapSource& source,
                                std::vector<char>& png);
[[nodiscard]] std::vector<char> EncodePng(const Picture& picture);

} // namespace slipway
