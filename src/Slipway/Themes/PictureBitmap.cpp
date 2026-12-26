#include "pch.h"
#include "Slipway/Themes/PictureBitmap.h"

namespace slipway
{

winrt::Microsoft::UI::Xaml::Media::ImageSource CreateBitmap(const Picture& picture)
{
    const winrt::Microsoft::UI::Xaml::Media::Imaging::WriteableBitmap bitmap{picture.size.width,
                                                                             picture.size.height};
    const auto buffer = bitmap.PixelBuffer();
    THROW_HR_IF(E_BOUNDS, buffer.Capacity() < picture.pixels.size());
    std::ranges::copy(picture.pixels, buffer.data());
    bitmap.Invalidate();
    return bitmap;
}

} // namespace slipway
