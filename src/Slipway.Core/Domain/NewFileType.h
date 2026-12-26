#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace slipway
{

// A kind of file that can be created empty, or from a template.
struct NewFileType
{
    // With the dot, for example ".txt".
    std::wstring extension;
    // For example "Text Document".
    std::wstring name;
    // The new file is a copy of this one. Empty if there is none.
    std::wstring templateFile;
    // What the new file contains otherwise. Mostly nothing.
    std::vector<uint8_t> content;

    [[nodiscard]] bool operator==(const NewFileType&) const = default;
};

} // namespace slipway
