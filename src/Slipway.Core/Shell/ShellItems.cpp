#include "Slipway.Core/Shell/ShellItems.h"

#include <memory>
#include <utility>

#include <ShlObj.h>
#include <wil/resource.h>
#include <wil/result.h>

namespace slipway
{

namespace
{

using unique_item_id_list = wil::unique_any<PIDLIST_ABSOLUTE, decltype(&::ILFree), ::ILFree>;

} // namespace

Result<wil::com_ptr<IShellItem>> FindShellItem(const std::wstring& path)
{
    wil::com_ptr<IShellItem> item;
    if (const HRESULT result = SHCreateItemFromParsingName(path.c_str(), nullptr, IID_PPV_ARGS(&item));
        FAILED(result))
    {
        return FileError::FromHresult(result, path);
    }
    return item;
}

Result<std::vector<wil::com_ptr<IShellItem>>> FindShellItems(const std::vector<std::wstring>& paths)
{
    std::vector<wil::com_ptr<IShellItem>> items;
    // Windows would otherwise look up the whole path again for every file.
    std::wstring folderPath;
    wil::com_ptr<IShellItem> folder;
    for (const std::wstring& path : paths)
    {
        const size_t separator = path.rfind(L'\\');
        const bool hasName = separator != std::wstring::npos && separator + 1 < path.size();
        // Drives have no parent folder, and for a single path the detour is not worth it.
        if (!hasName || paths.size() == 1)
        {
            const auto item = FindShellItem(path);
            if (!item.HasValue())
            {
                return item.Error();
            }
            items.push_back(item.Value());
            continue;
        }
        if (const std::wstring parent = path.substr(0, separator + 1); !folder || parent != folderPath)
        {
            const auto found = FindShellItem(parent);
            if (!found.HasValue())
            {
                return found.Error();
            }
            folder = found.Value();
            folderPath = parent;
        }
        wil::com_ptr<IShellItem> item;
        if (const HRESULT result = SHCreateItemFromRelativeName(folder.get(), path.c_str() + separator + 1,
                                                                nullptr, IID_PPV_ARGS(&item));
            FAILED(result))
        {
            return FileError::FromHresult(result, path);
        }
        items.push_back(std::move(item));
    }
    return items;
}

Result<wil::com_ptr<IShellItemArray>> CreateShellItemArray(const std::vector<std::wstring>& paths)
{
    // Not vectors, because their algorithms do not support the unaligned pointers of the shell.
    const auto count = static_cast<UINT>(paths.size());
    const auto owners = std::make_unique<unique_item_id_list[]>(count);
    const auto items = std::make_unique<PCIDLIST_ABSOLUTE[]>(count);
    for (UINT index = 0; index < count; ++index)
    {
        if (const HRESULT result =
                SHParseDisplayName(paths[index].c_str(), nullptr, owners[index].put(), 0, nullptr);
            FAILED(result))
        {
            return FileError::FromHresult(result, paths[index]);
        }
        items[index] = owners[index].get();
    }
    wil::com_ptr<IShellItemArray> array;
    THROW_IF_FAILED(SHCreateShellItemArrayFromIDLists(count, items.get(), &array));
    return array;
}

Result<wil::com_ptr<IDataObject>> CreateFileDataObject(const std::vector<std::wstring>& paths)
{
    const auto items = CreateShellItemArray(paths);
    if (!items.HasValue())
    {
        return items.Error();
    }
    wil::com_ptr<IDataObject> data;
    THROW_IF_FAILED(items.Value()->BindToHandler(nullptr, BHID_DataObject, IID_PPV_ARGS(&data)));
    return data;
}

} // namespace slipway
