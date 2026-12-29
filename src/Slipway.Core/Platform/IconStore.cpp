#include "Slipway.Core/Platform/IconStore.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <format>
#include <optional>
#include <vector>

#include <Windows.h>
#include <bcrypt.h>
#include <shlwapi.h>
#include <wincodec.h>
#include <wil/com.h>
#include <wil/filesystem.h>
#include <wil/resource.h>
#include <wil/result.h>
#include <wil/safecast.h>

#include "Slipway.Core/Platform/PngImage.h"
#include "Slipway.Core/Domain/FolderPath.h"

namespace slipway
{

namespace
{

constexpr UINT LargestSide = 256;
// Larger images are photos or damaged, and would only cost memory.
constexpr UINT LargestSourceSide = 8192;
constexpr LONGLONG LargestFile = 32 * 1024 * 1024;

// The same image always gets the same name.
std::wstring NameFor(std::span<const char> image)
{
    std::array<UCHAR, 32> hash{};
    THROW_IF_NTSTATUS_FAILED(BCryptHash(
        BCRYPT_SHA256_ALG_HANDLE, nullptr, 0, reinterpret_cast<PUCHAR>(const_cast<char*>(image.data())),
        wil::safe_cast<ULONG>(image.size()), hash.data(), static_cast<ULONG>(hash.size())));
    std::wstring name;
    for (const UCHAR byte : std::span{hash}.first(16))
    {
        name += std::format(L"{:02x}", byte);
    }
    return name + L".png";
}

// Files with the extension .ico contain the same image in several sizes.
HRESULT FindLargestFrame(IWICBitmapDecoder& decoder, wil::com_ptr<IWICBitmapFrameDecode>& largest,
                         UINT& width, UINT& height)
{
    UINT count = 0;
    RETURN_IF_FAILED(decoder.GetFrameCount(&count));
    width = height = 0;
    for (UINT index = 0; index < std::min(count, 32u); ++index)
    {
        wil::com_ptr<IWICBitmapFrameDecode> frame;
        UINT frameWidth = 0;
        UINT frameHeight = 0;
        RETURN_IF_FAILED(decoder.GetFrame(index, &frame));
        RETURN_IF_FAILED(frame->GetSize(&frameWidth, &frameHeight));
        if (!largest || frameWidth > width)
        {
            largest = frame;
            width = frameWidth;
            height = frameHeight;
        }
    }
    const bool isUsable =
        largest && width > 0 && height > 0 && width <= LargestSourceSide && height <= LargestSourceSide;
    return isUsable ? S_OK : WINCODEC_ERR_BADIMAGE;
}

HRESULT ConvertToPng(std::span<const char> image, std::vector<char>& png)
{
    const auto factory = wil::CoCreateInstance<IWICImagingFactory>(CLSID_WICImagingFactory);
    wil::com_ptr<IWICStream> input;
    RETURN_IF_FAILED(factory->CreateStream(&input));
    RETURN_IF_FAILED(input->InitializeFromMemory(reinterpret_cast<BYTE*>(const_cast<char*>(image.data())),
                                                 wil::safe_cast<DWORD>(image.size())));
    wil::com_ptr<IWICBitmapDecoder> decoder;
    RETURN_IF_FAILED(
        factory->CreateDecoderFromStream(input.get(), nullptr, WICDecodeMetadataCacheOnDemand, &decoder));
    wil::com_ptr<IWICBitmapFrameDecode> frame;
    UINT width = 0;
    UINT height = 0;
    RETURN_IF_FAILED(FindLargestFrame(*decoder, frame, width, height));

    wil::com_ptr<IWICFormatConverter> converter;
    RETURN_IF_FAILED(factory->CreateFormatConverter(&converter));
    RETURN_IF_FAILED(converter->Initialize(frame.get(), GUID_WICPixelFormat32bppPBGRA,
                                           WICBitmapDitherTypeNone, nullptr, 0.0,
                                           WICBitmapPaletteTypeCustom));
    wil::com_ptr<IWICBitmapSource> source = converter;
    if (const UINT side = std::max(width, height); side > LargestSide)
    {
        const auto scale = [side](UINT length) {
            return std::max(1u,
                            static_cast<UINT>(std::lround(static_cast<double>(length) * LargestSide / side)));
        };
        wil::com_ptr<IWICBitmapScaler> scaler;
        RETURN_IF_FAILED(factory->CreateBitmapScaler(&scaler));
        RETURN_IF_FAILED(scaler->Initialize(source.get(), scale(width), scale(height),
                                            WICBitmapInterpolationModeHighQualityCubic));
        source = scaler;
    }

    return EncodePng(*factory, *source, png);
}

} // namespace

IconStore::IconStore(std::filesystem::path folder) : m_folder{std::move(folder)} {}

Result<std::wstring> IconStore::Keep(std::span<const char> image) const
{
    std::vector<char> png;
    if (FAILED(ConvertToPng(image, png)))
    {
        // Not an image, damaged, or in a format that Windows does not know.
        return FileError::FromWin32(ERROR_FILE_CORRUPT, {});
    }
    std::wstring name = NameFor(image);
    const std::wstring path = PathOf(name);
    if (const HRESULT result = wil::CreateDirectoryDeepNoThrow(m_folder.c_str()); FAILED(result))
    {
        return FileError::FromHresult(result, m_folder);
    }
    const wil::unique_hfile file{
        CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr)};
    DWORD written = 0;
    if (!file || !WriteFile(file.get(), png.data(), wil::safe_cast<DWORD>(png.size()), &written, nullptr))
    {
        return FileError::FromWin32(GetLastError(), path);
    }
    return name;
}

Result<std::wstring> IconStore::KeepFile(const std::wstring& path) const
{
    const auto lastError = [&path] { return FileError::FromWin32(GetLastError(), path); };
    const wil::unique_hfile file{CreateFileW(ToExtendedPath(path).c_str(), GENERIC_READ, FILE_SHARE_READ,
                                             nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr)};
    LARGE_INTEGER size{};
    if (!file || !GetFileSizeEx(file.get(), &size))
    {
        return lastError();
    }
    if (size.QuadPart > LargestFile)
    {
        return FileError::FromWin32(ERROR_FILE_CORRUPT, path);
    }
    std::vector<char> image(static_cast<size_t>(size.QuadPart));
    DWORD read = 0;
    if (!ReadFile(file.get(), image.data(), static_cast<DWORD>(image.size()), &read, nullptr))
    {
        return lastError();
    }
    image.resize(read);
    return Keep(image);
}

std::wstring IconStore::PathOf(const std::wstring& name) const
{
    // The settings file may contain anything, but no name leads out of the folder.
    return (m_folder / std::filesystem::path{name}.filename()).wstring();
}

bool IconStore::Contains(const std::wstring& name) const
{
    return !name.empty() && PathFileExistsW(PathOf(name).c_str());
}

} // namespace slipway
