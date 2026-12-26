#pragma once

#include <utility>
#include <variant>

#include "Slipway.Core/Domain/FileError.h"

namespace slipway
{

// The value of an operation, or the expected error that prevented it.
template <typename T> class [[nodiscard]] Result
{
public:
    Result(T value) : m_content{std::in_place_index<0>, std::move(value)} {}
    Result(FileError error) : m_content{std::in_place_index<1>, std::move(error)} {}

    [[nodiscard]] bool HasValue() const noexcept
    {
        return m_content.index() == 0;
    }
    // Accessing the wrong alternative is a programming error and throws std::bad_variant_access.
    [[nodiscard]] const T& Value() const&
    {
        return std::get<0>(m_content);
    }
    [[nodiscard]] T&& Value() &&
    {
        return std::get<0>(std::move(m_content));
    }
    [[nodiscard]] const FileError& Error() const
    {
        return std::get<1>(m_content);
    }

private:
    std::variant<T, FileError> m_content;
};

} // namespace slipway
