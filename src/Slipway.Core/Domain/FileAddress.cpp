#include "Slipway.Core/Domain/FileAddress.h"

#include <format>

namespace slipway
{

std::wstring FileAddress(std::wstring_view path)
{
    // Those of a server begin with its name.
    const bool isOnServer = path.starts_with(L"\\\\");
    std::wstring address = isOnServer ? L"file://" : L"file:///";
    for (const wchar_t character : isOnServer ? path.substr(2) : path)
    {
        if (character == L'\\')
        {
            address += L'/';
        }
        // Have a meaning in an address, but may also be part of a name.
        else if (character <= L' ' ||
                 std::wstring_view{L"%#?[]^`{}"}.find(character) != std::wstring_view::npos)
        {
            address += std::format(L"%{:02X}", static_cast<unsigned>(character));
        }
        else
        {
            address += character;
        }
    }
    return address;
}

} // namespace slipway
