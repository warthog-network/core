#pragma once

#include "block/chain/height.hpp"
#include "crypto/verushash/version.hpp"
#include <optional>
#include <variant>
class POWVersion {
    struct NonV2_2 {
        static constexpr bool verusv2_2 = false;
    };
    struct V2_2 {
        static constexpr bool verusv2_2 = true;
    };
    template <Verus::Version v>
    struct WithVerus {
        static constexpr const auto verusVersion = v;
    };

public:
    struct Original : public WithVerus<Verus::Version::V2_1> { };
    struct Janus1 : public WithVerus<Verus::Version::V2_1> { };
    struct Janus2 : public WithVerus<Verus::Version::V2_1> { };
    struct Janus3 : public WithVerus<Verus::Version::V2_1> { };
    struct Janus4 : public WithVerus<Verus::Version::V2_1> { };
    struct Janus5 : public WithVerus<Verus::Version::V2_1> { };
    struct Janus6 : public WithVerus<Verus::Version::V2_1> { };
    struct Janus7 : public WithVerus<Verus::Version::V2_1> { };
    struct Janus8 : public WithVerus<Verus::Version::V2_2> { };
    struct Janus9 : public WithVerus<Verus::Version::V2_3> { };
    [[nodiscard]] static std::optional<POWVersion> from_params(
        NonzeroHeight height, uint32_t version, bool testnet);
    auto visit(const auto& lambda) const
    {
        return std::visit(lambda, data);
    }
    [[nodiscard]] auto verus_version() const
    {
        return visit([](auto& e) { return e.verusVersion; });
    }

private:
    using variant_t = std::variant<Original, Janus1, Janus2, Janus3, Janus4, Janus5, Janus6, Janus7, Janus8, Janus9>;
    POWVersion(variant_t data)
        : data(data)
    {
    }

    variant_t data;
};
