#pragma once

#include <optional>
#include <string>

#include <Windows.h>
#include <wincodec.h>
#include <wil/com.h>

#include "Slipway.Core/Domain/Picture.h"

namespace slipway
{

// Scales a size so that its longer side is targetSize.
[[nodiscard]] PixelSize FitInto(PixelSize size, int targetSize);

// An image in one of the formats that Windows can decode. Blocks. Needs COM on the calling thread.
class ImageFile
{
public:
    // Empty if Windows cannot decode the file, for example because it is damaged or a codec is missing.
    [[nodiscard]] static std::optional<ImageFile> Open(const std::wstring& path);

    // As stored in the file. Photos may have to be turned.
    [[nodiscard]] PixelSize Size() const noexcept;

    // Both are empty if the pixels are damaged.
    [[nodiscard]] std::optional<Picture> Read() const;
    // Smoothly, and upright.
    [[nodiscard]] std::optional<Picture> Scale(int longerSide) const;

private:
    ImageFile(wil::com_ptr<IWICImagingFactory> factory, wil::com_ptr<IWICBitmapFrameDecode> frame,
              PixelSize size) noexcept;

    wil::com_ptr<IWICImagingFactory> m_factory;
    wil::com_ptr<IWICBitmapFrameDecode> m_frame;
    PixelSize m_size;
};

} // namespace slipway
