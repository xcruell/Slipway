#include "Slipway.Core/Platform/ImageFile.h"

#include <algorithm>
#include <cmath>
#include <utility>
#include <vector>

#include <wil/resource.h>
#include <wil/result.h>
#include <wil/safecast.h>

namespace slipway
{

namespace
{

HRESULT CopyPixels(IWICImagingFactory& factory, IWICBitmapSource& source, PixelSize size,
                   std::vector<uint8_t>& pixels)
{
    wil::com_ptr<IWICFormatConverter> converter;
    RETURN_IF_FAILED(factory.CreateFormatConverter(&converter));
    RETURN_IF_FAILED(converter->Initialize(&source, GUID_WICPixelFormat32bppPBGRA, WICBitmapDitherTypeNone,
                                           nullptr, 0.0, WICBitmapPaletteTypeCustom));
    pixels.resize(ByteCount(size));
    return converter->CopyPixels(nullptr, static_cast<UINT>(size.width * BytesPerPixel),
                                 wil::safe_cast<UINT>(pixels.size()), pixels.data());
}

// How a photo has to be turned, because the camera was held upright.
WICBitmapTransformOptions Orientation(IWICBitmapFrameDecode& frame)
{
    wil::com_ptr<IWICMetadataQueryReader> metadata;
    wil::unique_prop_variant value;
    // Most formats have no metadata at all.
    if (FAILED(frame.GetMetadataQueryReader(&metadata)) ||
        FAILED(metadata->GetMetadataByName(L"System.Photo.Orientation", &value)) || value.vt != VT_UI2)
    {
        return WICBitmapTransformRotate0;
    }
    // The meaning of the numbers is defined by Exif. Windows flips before rotating.
    switch (value.uiVal)
    {
    case 2:
        return WICBitmapTransformFlipHorizontal;
    case 3:
        return WICBitmapTransformRotate180;
    case 4:
        return WICBitmapTransformFlipVertical;
    case 5:
        return static_cast<WICBitmapTransformOptions>(WICBitmapTransformRotate270 |
                                                      WICBitmapTransformFlipHorizontal);
    case 6:
        return WICBitmapTransformRotate90;
    case 7:
        return static_cast<WICBitmapTransformOptions>(WICBitmapTransformRotate90 |
                                                      WICBitmapTransformFlipHorizontal);
    case 8:
        return WICBitmapTransformRotate270;
    default:
        return WICBitmapTransformRotate0;
    }
}

HRESULT ScaleSmoothly(IWICImagingFactory& factory, IWICBitmapFrameDecode& frame, PixelSize original,
                      int targetSize, Picture& picture)
{
    wil::com_ptr<IWICBitmapSource> source = &frame;
    WICPixelFormatGUID format{};
    RETURN_IF_FAILED(source->GetPixelFormat(&format));
    // Photos are scaled directly, which is a lot faster. With transparency, the invisible colors would blend
    // into the edges.
    if (format != GUID_WICPixelFormat24bppBGR)
    {
        wil::com_ptr<IWICFormatConverter> converter;
        RETURN_IF_FAILED(factory.CreateFormatConverter(&converter));
        RETURN_IF_FAILED(converter->Initialize(source.get(), GUID_WICPixelFormat32bppPBGRA,
                                               WICBitmapDitherTypeNone, nullptr, 0.0,
                                               WICBitmapPaletteTypeCustom));
        source = converter;
    }
    PixelSize size = FitInto(original, targetSize);
    wil::com_ptr<IWICBitmapScaler> scaler;
    RETURN_IF_FAILED(factory.CreateBitmapScaler(&scaler));
    RETURN_IF_FAILED(scaler->Initialize(source.get(), static_cast<UINT>(size.width),
                                        static_cast<UINT>(size.height),
                                        WICBitmapInterpolationModeHighQualityCubic));
    source = scaler;

    const WICBitmapTransformOptions orientation = Orientation(frame);
    if (orientation != WICBitmapTransformRotate0)
    {
        // Turning reads the pixels in another order. Without a copy, each one would be decoded many times.
        wil::com_ptr<IWICBitmap> copy;
        RETURN_IF_FAILED(factory.CreateBitmapFromSource(source.get(), WICBitmapCacheOnLoad, &copy));
        wil::com_ptr<IWICBitmapFlipRotator> rotator;
        RETURN_IF_FAILED(factory.CreateBitmapFlipRotator(&rotator));
        RETURN_IF_FAILED(rotator->Initialize(copy.get(), orientation));
        UINT width = 0;
        UINT height = 0;
        RETURN_IF_FAILED(rotator->GetSize(&width, &height));
        size = {static_cast<int>(width), static_cast<int>(height)};
        source = rotator;
    }
    RETURN_IF_FAILED(CopyPixels(factory, *source, size, picture.pixels));
    picture.size = size;
    return S_OK;
}

} // namespace

PixelSize FitInto(PixelSize size, int targetSize)
{
    const double factor = static_cast<double>(targetSize) / std::max(size.width, size.height);
    return {std::max(1, static_cast<int>(std::lround(size.width * factor))),
            std::max(1, static_cast<int>(std::lround(size.height * factor)))};
}

ImageFile::ImageFile(wil::com_ptr<IWICImagingFactory> factory, wil::com_ptr<IWICBitmapFrameDecode> frame,
                     PixelSize size) noexcept
    : m_factory{std::move(factory)}, m_frame{std::move(frame)}, m_size{size}
{
}

std::optional<ImageFile> ImageFile::Open(const std::wstring& path)
{
    auto factory = wil::CoCreateInstance<IWICImagingFactory>(CLSID_WICImagingFactory);
    wil::com_ptr<IWICBitmapDecoder> decoder;
    wil::com_ptr<IWICBitmapFrameDecode> frame;
    UINT width = 0;
    UINT height = 0;
    if (FAILED(factory->CreateDecoderFromFilename(path.c_str(), nullptr, GENERIC_READ,
                                                  WICDecodeMetadataCacheOnDemand, &decoder)) ||
        FAILED(decoder->GetFrame(0, &frame)) || FAILED(frame->GetSize(&width, &height)) || width == 0 ||
        height == 0)
    {
        return std::nullopt;
    }
    return ImageFile{
        std::move(factory), std::move(frame), {wil::safe_cast<int>(width), wil::safe_cast<int>(height)}};
}

PixelSize ImageFile::Size() const noexcept
{
    return m_size;
}

std::optional<Picture> ImageFile::Read() const
{
    Picture picture{.size = m_size};
    return SUCCEEDED(CopyPixels(*m_factory, *m_frame, m_size, picture.pixels))
               ? std::optional{std::move(picture)}
               : std::nullopt;
}

std::optional<Picture> ImageFile::Scale(int longerSide) const
{
    Picture picture;
    return SUCCEEDED(ScaleSmoothly(*m_factory, *m_frame, m_size, longerSide, picture))
               ? std::optional{std::move(picture)}
               : std::nullopt;
}

} // namespace slipway
