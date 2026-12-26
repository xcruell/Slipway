#include "Slipway.Core/Platform/LocalContent.h"

#include <Windows.h>
#include <wil/common.h>

namespace slipway
{

bool HasLocalContent(uint32_t attributes) noexcept
{
    constexpr DWORD NotLocal =
        FILE_ATTRIBUTE_OFFLINE | FILE_ATTRIBUTE_RECALL_ON_OPEN | FILE_ATTRIBUTE_RECALL_ON_DATA_ACCESS;
    return WI_AreAllFlagsClear(attributes, NotLocal);
}

} // namespace slipway
