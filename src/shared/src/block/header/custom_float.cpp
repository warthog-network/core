#include "custom_float.hpp"
#include <bit>
#include <limits>

static_assert(std::numeric_limits<double>::is_iec559,
    "CustomFloat requires IEEE-754 double");
static_assert(std::numeric_limits<double>::radix == 2,
    "CustomFloat requires binary floating point");
static_assert(std::numeric_limits<double>::digits == 53,
    "CustomFloat requires binary64 precision");
static_assert(std::numeric_limits<double>::min_exponent == -1021,
    "CustomFloat requires binary64 minimum exponent");
static_assert(std::numeric_limits<double>::max_exponent == 1024,
    "CustomFloat requires binary64 maximum exponent");
static_assert(sizeof(double) == sizeof(std::uint64_t),
    "CustomFloat requires a 64-bit double");

static_assert(std::bit_cast<std::uint64_t>(1.0) == 0x3ff0000000000000ull);
static_assert(std::bit_cast<std::uint64_t>(-2.0) == 0xc000000000000000ull);
static_assert(std::bit_cast<std::uint64_t>(0.5) == 0x3fe0000000000000ull);
static_assert(std::bit_cast<std::uint64_t>(
                  std::numeric_limits<double>::denorm_min())
    == 0x0000000000000001ull);
