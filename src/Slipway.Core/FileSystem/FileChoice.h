#pragma once

#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "Slipway.Core/Domain/FileItem.h"
#include "Slipway.Core/Domain/SortOrder.h"

namespace slipway
{

// Whether name ends with one of the endings, such as ".mid". Without any, every name fits.
[[nodiscard]] bool HasEnding(std::wstring_view name, std::span<const std::wstring> endings);

// Which entries of a folder the user can choose or open, in this order. Folders are always among them, files
// only if wanted. Leaves out what Windows hides.
[[nodiscard]] std::vector<FileItem> ListChoices(std::vector<FileItem> items, bool withFiles,
                                                std::span<const std::wstring> endings, SortOrder order);

// What a typed name stands for if it is to get one of the endings: the first one is added if none is there.
[[nodiscard]] std::wstring WithEnding(std::wstring name, std::span<const std::wstring> endings);

// The endings of images that the user can choose as a background or symbol.
[[nodiscard]] const std::vector<std::wstring>& ImageEndings();

} // namespace slipway
