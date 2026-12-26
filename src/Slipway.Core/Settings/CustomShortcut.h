#pragma once

#include <cstdint>
#include <string>

namespace slipway
{

// A key and those that are held with it, with the numbers of Windows::System::VirtualKeyModifiers.
struct KeyCombination
{
    static constexpr uint32_t Control = 1;
    static constexpr uint32_t Alt = 2;
    static constexpr uint32_t Shift = 4;

    // Zero for none.
    uint32_t key{};
    uint32_t modifiers{};

    [[nodiscard]] friend bool operator==(const KeyCombination&, const KeyCombination&) = default;
};

// What the user has chosen instead of the standard of a command.
struct CustomShortcut
{
    std::wstring command;
    KeyCombination keys;

    [[nodiscard]] friend bool operator==(const CustomShortcut&, const CustomShortcut&) = default;
};

// False for keys that the user needs for typing or that belong to Windows.
[[nodiscard]] bool CanBeShortcut(const KeyCombination& keys) noexcept;

} // namespace slipway
