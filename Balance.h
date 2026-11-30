#pragma once

#include <charconv>
#include <cstdint>
#include <string>
#include <string_view>

namespace Balance {

inline std::string formatRubles(std::int64_t kopecks, char separator = '.') {
    const auto rubles = kopecks / 100;
    const auto remainder = kopecks % 100;
    const auto fraction = remainder < 0 ? -remainder : remainder;

    std::string result = rubles == 0 && kopecks < 0 ? "-0" : std::to_string(rubles);
    result += separator;
    if (fraction < 10) {
        result += '0';
    }
    return result + std::to_string(fraction);
}

inline bool parseRubles(std::string_view text, std::int64_t& kopecks) {
    const auto point = text.find('.');
    const auto whole = text.substr(0, point);
    const auto digits = !whole.empty() && whole.front() == '-' ? whole.substr(1) : whole;
    const auto fraction = point == std::string_view::npos
        ? std::string_view{} : text.substr(point + 1);

    constexpr auto decimalDigits = "0123456789";
    if (digits.empty() || digits.find_first_not_of(decimalDigits) != std::string_view::npos ||
        (point != std::string_view::npos && fraction.empty()) || fraction.size() > 2 ||
        fraction.find_first_not_of(decimalDigits) != std::string_view::npos) {
        return false;
    }

    std::string minorUnits(whole);
    minorUnits.append(fraction);
    minorUnits.append(2 - fraction.size(), '0');
    const char* end = minorUnits.data() + minorUnits.size();
    const auto parsed = std::from_chars(minorUnits.data(), end, kopecks);
    return parsed.ec == std::errc{} && parsed.ptr == end;
}

}
