#pragma once

#include <span>
#include <string>

#include <Windows.h>
#include <bcrypt.h>
#include <wil/resource.h>

namespace slipway
{

// Calculates a checksum piece by piece.
class Sha256
{
public:
    Sha256();

    void Add(std::span<const char> bytes);
    // Lowercase hexadecimal digits. Nothing can be added afterwards.
    [[nodiscard]] std::wstring Finish();

private:
    wil::unique_bcrypt_hash m_hash;
};

} // namespace slipway
