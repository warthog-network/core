#pragma once

#include <optional>

namespace Verus {
enum class Version {
    V2_1,
    V2_2,
    V2_3
};

inline std::optional<Version> version_from_int(int i)
{
    switch (i) {
    case 1:
        return Version::V2_1;
    case 2:
        return Version::V2_2;
    case 3:
        return Version::V2_3;
    default:
        return {};
    }
}
}
