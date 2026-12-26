#pragma once

#include <string>
#include <vector>

namespace slipway
{

// Puts path at the front and removes what is too much at the end. No path appears twice, whatever its case.
void PutFirst(std::vector<std::wstring>& paths, const std::wstring& path, size_t limit);
void RemovePath(std::vector<std::wstring>& paths, const std::wstring& path);

} // namespace slipway
