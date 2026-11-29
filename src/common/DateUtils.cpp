#include "eventmgr/common/DateUtils.h"

#include "eventmgr/common/Exceptions.h"

#include <charconv>
#include <cstdio>

namespace eventmgr::date {

namespace {
bool parseInt(std::string_view text, int& out) {
    const char* begin = text.data();
    const char* end = text.data() + text.size();
    auto [ptr, ec] = std::from_chars(begin, end, out);
    return ec == std::errc{} && ptr == end;
}
} // namespace

std::optional<std::chrono::sys_days> tryParse(std::string_view text) {
    // Очікуваний формат: РРРР-ММ-ДД (рівно 10 символів)
    if (text.size() != 10 || text[4] != '-' || text[7] != '-') {
        return std::nullopt;
    }
    int y = 0, m = 0, d = 0;
    if (!parseInt(text.substr(0, 4), y) || !parseInt(text.substr(5, 2), m) ||
        !parseInt(text.substr(8, 2), d)) {
        return std::nullopt;
    }
    if (m < 1 || m > 12 || d < 1 || d > 31) {
        return std::nullopt;
    }
    const std::chrono::year_month_day ymd{std::chrono::year{y},
                                          std::chrono::month{static_cast<unsigned>(m)},
                                          std::chrono::day{static_cast<unsigned>(d)}};
    if (!ymd.ok()) {
        return std::nullopt;
    }
    return std::chrono::sys_days{ymd};
}

std::chrono::sys_days parse(std::string_view text) {
    if (auto day = tryParse(text)) {
        return *day;
    }
    throw ValidationException("дата «" + std::string(text) + "» не відповідає формату РРРР-ММ-ДД");
}

std::string format(std::chrono::sys_days day) {
    const std::chrono::year_month_day ymd{day};
    char buffer[16]{};
    std::snprintf(buffer, sizeof(buffer), "%04d-%02u-%02u", static_cast<int>(ymd.year()),
                  static_cast<unsigned>(ymd.month()), static_cast<unsigned>(ymd.day()));
    return buffer;
}

std::chrono::sys_days today() {
    return std::chrono::floor<std::chrono::days>(std::chrono::system_clock::now());
}

int daysBetween(std::chrono::sys_days from, std::chrono::sys_days to) {
    return static_cast<int>((to - from).count());
}

std::string monthKey(std::string_view isoDate) {
    return std::string(isoDate.substr(0, 7));
}

} // namespace eventmgr::date
