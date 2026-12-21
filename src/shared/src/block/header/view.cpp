#include "view.hpp"
#include "block/chain/height.hpp"
#include "block/header/header_impl.hpp"
#include "crypto/hasher_sha256.hpp"
#include "crypto/verushash/verushash.hpp"
#include "custom_float.hpp"
#include "difficulty.hpp"
#include "general/params.hpp"

[[nodiscard]] inline bool below_target(const CustomFloat& hashproduct, TargetV2 t)
{
    auto zerosTarget { t.zeros10() };
    assert(hashproduct.positive());
    assert(hashproduct.exponent() <= 0);
    uint32_t zerosHashproduct(-hashproduct.exponent());
    if (zerosTarget > zerosHashproduct)
        return false;
    if (zerosTarget < zerosHashproduct)
        return true;
    uint64_t bits32 { t.bits22() << 10 };
    return hashproduct.mantissa() < bits32;
}

[[nodiscard]] inline std::string to_bin(Hash v)
{
    std::string s;
    s.resize(256);
    for (size_t i = 0; i < 32; ++i) {
        uint8_t u = ((uint8_t*)(&v))[i];
        auto p = s.data() + 8 * i;
        for (int j = 0; j < 8; ++j) {
            p[j] = ((u & 1 << (7 - j)) != 0 ? '1' : '0');
        }
    }
    return "0b_" + s;
}


template <>
bool HeaderView::validPOW<POWVersion::Original>(const Hash& h) const
{
    return target_v1().compatible(h);
}

template <>
bool HeaderView::validPOW<POWVersion::Janus1>(const Hash& h) const
{
    auto verusHash { verus_hash(POWVersion::Janus1::verusVersion) };
    auto verusFloat { CustomFloat(verusHash) };
    auto sha256tFloat { CustomFloat(hashSHA256(h)) };
    auto hashProduct { verusFloat * sha256tFloat };
    return verusHash[0] == 0 && below_target(hashProduct, target_v2());
}

template <>
bool HeaderView::validPOW<POWVersion::Janus2>(const Hash& h) const
{
    auto verusHash { verus_hash(POWVersion::Janus2::verusVersion) };
    auto verusFloat { CustomFloat(verusHash) };
    auto sha256tFloat { CustomFloat(hashSHA256(h)) };
    auto hashProduct { verusFloat * pow(sha256tFloat, 0.7) }; // 0.7 can be decreased if necessary
    return verusHash[0] == 0 && below_target(hashProduct, target_v2());
}

template <>
bool HeaderView::validPOW<POWVersion::Janus3>(const Hash& h) const
{
    auto verusHash { verus_hash(POWVersion::Janus3::verusVersion) };
    auto verusFloat { CustomFloat(verusHash) };
    auto sha256tFloat { CustomFloat(hashSHA256(h)) };
    auto hashProduct { verusFloat * pow(sha256tFloat, 0.7) };
    if (!(verusHash < 7.582560425899165e-10)) {
        // reject verushash with log_e not less than -21
        return false;
    }
    return verusHash[0] == 0 && below_target(hashProduct, target_v2());
}

template <>
bool HeaderView::validPOW<POWVersion::Janus4>(const Hash& h) const
{
    auto verusHash { verus_hash(POWVersion::Janus4::verusVersion) };
    auto verusFloat { CustomFloat(verusHash) };
    auto sha256tFloat { CustomFloat(hashSHA256(h)) };
    auto hashProduct { verusFloat * pow(sha256tFloat, 0.7) };
    if (!(verusHash < 1.0261879630009581e-10)) {
        // reject verushash with log_e not less than -23
        return false;
    }
    return verusHash[0] == 0 && below_target(hashProduct, target_v2());
}

template <>
bool HeaderView::validPOW<POWVersion::Janus5>(const Hash& h) const
{
    auto verusHash { verus_hash(POWVersion::Janus5::verusVersion) };
    auto verusFloat { CustomFloat(verusHash) };
    auto sha256tFloat { CustomFloat(hashSHA256(h)) };
    auto hashProduct { verusFloat * pow(sha256tFloat, 0.7) };
    if (!(verusHash < 1.0261879630009581e-10)) {
        // reject verushash with log_e less than -23
        return false;
    }
    if (sha256tFloat < 0.0015034391929775724)
        return false;
    return verusHash[0] == 0 && below_target(hashProduct, target_v2());
}

template <>
bool HeaderView::validPOW<POWVersion::Janus6>(const Hash& h) const
{
    auto verusFloat { CustomFloat(verus_hash(POWVersion::Janus6::verusVersion)) };
    auto sha256tFloat { CustomFloat(hashSHA256(h)) };
    if (sha256tFloat < 0.005) {
        sha256tFloat = 0.005;
    }
    auto hashProduct { verusFloat * pow(sha256tFloat, 0.7) };
    return below_target(hashProduct, target_v2());
}

template <>
bool HeaderView::validPOW<POWVersion::Janus7>(const Hash& h) const
{
    auto verusFloat { CustomFloat(verus_hash(POWVersion::Janus7::verusVersion)) };
    auto sha256tFloat { CustomFloat(hashSHA256(h)) };
    if (sha256tFloat < 0.005) {
        return false;
    }
    auto hashProduct { verusFloat * pow(sha256tFloat, 0.7) };
    return below_target(hashProduct, target_v2());
}

template <>
bool HeaderView::validPOW<POWVersion::Janus8>(const Hash& h) const
{
    auto verusFloat { CustomFloat(verus_hash(POWVersion::Janus8::verusVersion)) };
    auto sha256tFloat { CustomFloat(hashSHA256(h)) };
    if (sha256tFloat < 0.005) {
        return false;
    }
    auto hashProduct { verusFloat * pow(sha256tFloat, 0.7) };
    return below_target(hashProduct, target_v2());
}

template <>
bool HeaderView::validPOW<POWVersion::Janus9>(const Hash& h) const
{
    auto verusFloat { CustomFloat(verus_hash(POWVersion::Janus9::verusVersion)) };
    auto sha256tFloat { CustomFloat(hashSHA256(h)) };
    if (sha256tFloat < 0.005) {
        return false;
    }
    auto hashProduct { verusFloat * pow(sha256tFloat, 0.7) };
    return below_target(hashProduct, target_v2());
}

bool HeaderView::validPOW(const Hash& h, POWVersion version) const
{
    return version.visit([this, &h](auto version) -> bool {
        return validPOW<std::remove_cv_t<decltype(version)>>(h);
    });
}

double HeaderView::janus_number(Verus::Version v) const
{
    CustomFloat verusFloat { verus_hash(v) };
    CustomFloat sha256tFloat { hashSHA256(hashSHA256(hashSHA256(data(), size()))) };
    if (sha256tFloat < 0.005)
        return 1.0;

    return (verusFloat * pow(sha256tFloat, 0.7)).to_double();
}

Hash HeaderView::verus_hash(Verus::Version v) const
{
    return ::verus_hash(v, { data(), size() });
}
