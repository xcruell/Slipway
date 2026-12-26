#pragma once

#include <filesystem>

namespace slipway::tests
{

// A fresh, empty folder below %TEMP%\SlipwayTest that is removed again at the end of the test.
// Tests must not touch files anywhere else.
class TestFolder
{
public:
    TestFolder();
    ~TestFolder();
    TestFolder(const TestFolder&) = delete;
    TestFolder& operator=(const TestFolder&) = delete;

    [[nodiscard]] const std::filesystem::path& Path() const noexcept;

private:
    std::filesystem::path m_path;
};

} // namespace slipway::tests
