#include "pch.h"
#include "Slipway/Themes/PictureBitmap.h"

#include <Shlwapi.h>
#include <shcore.h>

#pragma comment(lib, "shcore.lib")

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

winrt::Windows::Storage::Streams::IRandomAccessStream StreamOf(std::span<const char> file)
{
    winrt::com_ptr<IStream> bytes;
    bytes.attach(
        SHCreateMemStream(reinterpret_cast<const BYTE*>(file.data()), static_cast<UINT>(file.size())));
    THROW_IF_NULL_ALLOC(bytes);
    winrt::Windows::Storage::Streams::IRandomAccessStream stream{nullptr};
    THROW_IF_FAILED(CreateRandomAccessStreamOverStream(
        bytes.get(), BSOS_DEFAULT, winrt::guid_of<decltype(stream)>(), winrt::put_abi(stream)));
    return stream;
}

} // namespace slipway
