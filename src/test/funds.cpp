#include "general/funds.hpp"
#include <cstdint>
#include <iostream>
#include <optional>
#include <string>
#include <string_view>

namespace {

int failures = 0;

void expect(bool condition, std::string_view input, std::string_view message)
{
    if (!condition) {
        std::cerr << "FAIL: " << message << " for input \"" << input << "\"\n";
        ++failures;
    }
}

void expect_parse(std::string_view input, size_t decimals, std::optional<uint64_t> expected)
{
    auto parsed { Funds_uint64::parse(input, TokenDecimals(decimals)) };
    if (expected) {
        expect(parsed.has_value() && parsed->value() == *expected, input,
            "unexpected Funds_uint64 parse result at decimals " + std::to_string(decimals));
    } else {
        expect(!parsed.has_value(), input,
            "expected Funds_uint64 parse to fail at decimals " + std::to_string(decimals));
    }
}

void test_decimal_parse_and_format()
{
    struct Case {
        std::string_view input;
        uint64_t mantissa;
        uint8_t decimals;
    };
    constexpr Case cases[] = {
        { "1.123", 1123, 3 },
        { "101.123000", 101123000, 6 },
        { "101.1230001111", 1011230001111, 10 },
        { "101.00000000000000", 10100000000000000, 14 },
        { "123123101.001", 123123101001, 3 },
    };
    for (const auto& c : cases) {
        auto parsed { FundsDecimal::try_parse(c.input) };
        if (!parsed) {
            expect(false, c.input, "expected FundsDecimal::try_parse to accept input");
            continue;
        }
        expect(parsed->mantissa().value() == c.mantissa, c.input, "unexpected mantissa");
        expect(parsed->decimals.value() == c.decimals, c.input, "unexpected decimals");
        expect(parsed->to_string() == c.input, c.input, "to_string must preserve input");
    }
}

void test_funds_uint64_parse()
{
    expect_parse("1.123", 0, std::nullopt);
    expect_parse("1.123", 4, 11230);
    expect_parse("1.123", 12, 1123000000000);
    expect_parse("1.123", 16, 11230000000000000);

    expect_parse("101.123000", 0, std::nullopt);
    expect_parse("101.123000", 4, std::nullopt);
    expect_parse("101.123000", 12, 101123000000000);
    expect_parse("101.123000", 16, 1011230000000000000);

    expect_parse("101.1230001111", 0, std::nullopt);
    expect_parse("101.1230001111", 4, std::nullopt);
    expect_parse("101.1230001111", 12, 101123000111100);
    expect_parse("101.1230001111", 16, 1011230001111000000);

    expect_parse("101.00000000000000", 0, std::nullopt);
    expect_parse("101.00000000000000", 4, std::nullopt);
    expect_parse("101.00000000000000", 12, std::nullopt);
    expect_parse("101.00000000000000", 16, 1010000000000000000);

    expect_parse("123123101.001", 0, std::nullopt);
    expect_parse("123123101.001", 4, 1231231010010);
    expect_parse("123123101.001", 12, std::nullopt);
    expect_parse("123123101.001", 16, std::nullopt);

    expect_parse("1.000000000", 8, std::nullopt);
    expect_parse("1.00000000", 8, 100000000);
}

void test_invalid_inputs()
{
    constexpr std::string_view invalid[] = {
        "",
        ".",
        "abc",
        "1.1.1",
        "1,23",
        "123456789012345678901",
        "18446744073709551616",
        "0.0000000000000000001",
    };
    for (auto input : invalid) {
        expect(!FundsDecimal::try_parse(input).has_value(), input,
            "expected FundsDecimal::try_parse to reject input");
    }
    expect(FundsDecimal::try_parse("0.000000000000000001").has_value(),
        "0.000000000000000001", "expected 18 decimal places to be accepted");
}

void test_wart_parse()
{
    auto w { Wart::try_parse("1.123") };
    expect(w.has_value() && w->E8() == 112300000, "1.123", "unexpected Wart parse result");
    expect(!Wart::try_parse("1.123456789").has_value(), "1.123456789",
        "expected Wart parse to reject more than 8 decimal places");
    expect(!Wart::try_parse("1.000000000").has_value(), "1.000000000",
        "expected Wart parse to reject 9 decimal places even with trailing zeros");
    auto w8 { Wart::try_parse("1.00000000") };
    expect(w8.has_value() && w8->E8() == 100000000, "1.00000000",
        "expected Wart parse to accept 8 decimal places");
    auto w9 { Wart::try_parse("123123101.001") };
    expect(w9.has_value() && w9->E8() == 12312310100100000, "123123101.001",
        "unexpected Wart parse result");
}

} // namespace

int main()
{
    test_decimal_parse_and_format();
    test_funds_uint64_parse();
    test_invalid_inputs();
    test_wart_parse();
    return failures == 0 ? 0 : 1;
}
