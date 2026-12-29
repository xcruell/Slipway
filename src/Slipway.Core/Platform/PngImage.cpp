#include "Slipway.Core/Platform/PngImage.h"

#include <shlwapi.h>
#include <wil/com.h>
#include <wil/result.h>
#include <wil/safecast.h>

namespace slipway
{

HRESULT EncodePng(IWICImagingFactory& factory, IWICBitmapSource& source, std::vector<char>& png)
{
    wil::com_ptr<IStream> output;
    output.attach(SHCreateMemStream(nullptr, 0));
    RETURN_IF_NULL_ALLOC(output);
    wil::com_ptr<IWICBitmapEncoder> encoder;
    RETURN_IF_FAILED(factory.CreateEncoder(GUID_ContainerFormatPng, nullptr, &encoder));
    RETURN_IF_FAILED(encoder->Initialize(output.get(), WICBitmapEncoderNoCache));
    wil::com_ptr<IWICBitmapFrameEncode> encodedFrame;
    RETURN_IF_FAILED(encoder->CreateNewFrame(&encodedFrame, nullptr));
    RETURN_IF_FAILED(encodedFrame->Initialize(nullptr));
    WICPixelFormatGUID format = GUID_WICPixelFormat32bppBGRA;
    RETURN_IF_FAILED(encodedFrame->SetPixelFormat(&format));
    RETURN_IF_FAILED(encodedFrame->WriteSource(&source, nullptr));
    RETURN_IF_FAILED(encodedFrame->Commit());
    RETURN_IF_FAILED(encoder->Commit());

    STATSTG info{};
    RETURN_IF_FAILED(output->Stat(&info, STATFLAG_NONAME));
    RETURN_IF_FAILED(output->Seek({}, STREAM_SEEK_SET, nullptr));
    png.resize(wil::safe_cast<size_t>(info.cbSize.QuadPart));
    ULONG read = 0;
    RETURN_IF_FAILED(output->Read(png.data(), wil::safe_cast<ULONG>(png.size()), &read));
    return read == png.size() ? S_OK : E_UNEXPECTED;
}

std::vector<char> EncodePng(const Picture& picture)
{
    const auto factory = wil::CoCreateInstance<IWICImagingFactory>(CLSID_WICImagingFactory);
    wil::com_ptr<IWICBitmap> bitmap;
    THROW_IF_FAILED(factory->CreateBitmapFromMemory(
        static_cast<UINT>(picture.size.width), static_cast<UINT>(picture.size.height),
        GUID_WICPixelFormat32bppPBGRA, static_cast<UINT>(ByteCount({picture.size.width, 1})),
        static_cast<UINT>(picture.pixels.size()), const_cast<BYTE*>(picture.pixels.data()), &bitmap));
    std::vector<char> png;
    THROW_IF_FAILED(EncodePng(*factory, *bitmap, png));
    return png;
}

} // namespace slipway
