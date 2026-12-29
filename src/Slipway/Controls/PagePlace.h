#pragma once

#include <cstdint>

namespace slipway
{

// Where the user was on a page with topics. Lives longer than the page, but not longer than the program.
struct PagePlace
{
    uint32_t topic = 0;
    double offset = 0;
};

} // namespace slipway
