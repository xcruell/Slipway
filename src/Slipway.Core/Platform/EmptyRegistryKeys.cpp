#include "Slipway.Core/Platform/EmptyRegistryKeys.h"

#include <Windows.h>
#include <wil/resource.h>

namespace slipway
{

long RemoveEmptyKeys(std::filesystem::path key, const std::filesystem::path& last)
{
    while (true)
    {
        wil::unique_hkey handle;
        LSTATUS status = RegOpenKeyExW(HKEY_CURRENT_USER, key.c_str(), 0, KEY_READ, &handle);
        if (status == ERROR_SUCCESS)
        {
            DWORD keys = 0;
            DWORD values = 0;
            status = RegQueryInfoKeyW(handle.get(), nullptr, nullptr, nullptr, &keys, nullptr, nullptr,
                                      &values, nullptr, nullptr, nullptr, nullptr);
            if (status == ERROR_SUCCESS && (keys != 0 || values != 0))
            {
                return ERROR_SUCCESS;
            }
            handle.reset();
            if (status == ERROR_SUCCESS)
            {
                status = RegDeleteKeyW(HKEY_CURRENT_USER, key.c_str());
            }
        }
        if (status != ERROR_SUCCESS && status != ERROR_FILE_NOT_FOUND && status != ERROR_PATH_NOT_FOUND)
        {
            return status;
        }
        if (key == last)
        {
            return ERROR_SUCCESS;
        }
        key = key.parent_path();
    }
}

} // namespace slipway
