#include "pch.h"
#include "Slipway/Commands/KeyNames.h"

#include "Slipway.Core/Language/Language.h"

namespace slipway
{

using winrt::Windows::System::VirtualKey;
using winrt::Windows::System::VirtualKeyModifiers;

namespace
{

std::wstring NameOf(VirtualKey key)
{
    const Texts& texts = CurrentTexts();
    switch (static_cast<int>(key))
    {
    case VK_LEFT:
        return texts.leftKey();
    case VK_RIGHT:
        return texts.rightKey();
    case VK_UP:
        return texts.upKey();
    case VK_HOME:
        return texts.homeKey();
    case VK_BACK:
        return texts.backspaceKey();
    case VK_DELETE:
        return texts.deleteKey();
    case VK_RETURN:
        return texts.enterKey();
    case VK_OEM_PLUS:
        return texts.plusKey();
    case VK_OEM_MINUS:
        return texts.minusKey();
    case VK_OEM_COMMA:
        return texts.commaKey();
    case VK_TAB:
        return L"Tab";
    case VK_ESCAPE:
        return L"Esc";
    case VK_SPACE:
        return texts.spaceKey();
    }
    if (key >= VirtualKey::F1 && key <= VirtualKey::F24)
    {
        return std::format(L"F{}", static_cast<int>(key) - static_cast<int>(VirtualKey::F1) + 1);
    }
    // The codes of letters and digits are the characters themselves.
    const bool isCharacter = (key >= VirtualKey::A && key <= VirtualKey::Z) ||
                             (key >= VirtualKey::Number0 && key <= VirtualKey::Number9);
    if (isCharacter)
    {
        return std::wstring(1, static_cast<wchar_t>(key));
    }
    // As printed on the keyboard, in the language of Windows.
    const UINT scanCode = MapVirtualKeyW(static_cast<UINT>(key), MAPVK_VK_TO_VSC_EX);
    constexpr UINT ExtendedPrefix = 0xE000;
    constexpr LONG ExtendedKey = 1 << 24;
    const LONG parameter = static_cast<LONG>((scanCode & 0xFF) << 16) |
                           ((scanCode & ExtendedPrefix) == ExtendedPrefix ? ExtendedKey : 0);
    std::array<wchar_t, 64> name{};
    const int length = GetKeyNameTextW(parameter, name.data(), static_cast<int>(name.size()));
    return length > 0 ? std::wstring{name.data()} : std::format(L"#{}", static_cast<int>(key));
}

} // namespace

std::wstring DescribeKeys(VirtualKeyModifiers modifiers, VirtualKey key)
{
    const Texts& texts = CurrentTexts();
    std::wstring text;
    for (const auto& [modifier, name] : {std::pair{VirtualKeyModifiers::Control, texts.controlKey()},
                                         std::pair{VirtualKeyModifiers::Menu, texts.altKey()},
                                         std::pair{VirtualKeyModifiers::Shift, texts.shiftKey()}})
    {
        if ((modifiers & modifier) != VirtualKeyModifiers::None)
        {
            text += std::format(L"{}+", name);
        }
    }
    return text + NameOf(key);
}

} // namespace slipway
