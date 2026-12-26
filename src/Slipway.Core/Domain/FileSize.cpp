#include "Slipway.Core/Domain/FileSize.h"

#include <Windows.h>
#include <Shlwapi.h>
#include <wil/result.h>

namespace slipway
{

std::wstring FormatSize(uint64_t bytes)
{
    wchar_t size[64]{};
    THROW_IF_FAILED(
        StrFormatByteSizeEx(bytes, SFBS_FLAGS_ROUND_TO_NEAREST_DISPLAYED_DIGIT, size, ARRAYSIZE(size)));
    return size;
}

} // namespace slipway
