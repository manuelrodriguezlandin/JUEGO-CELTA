#include "galsim/calendar.hpp"

#include <array>

namespace galsim {

namespace {

// First day of each month in a 365-day year.
constexpr std::array<std::int32_t, 13> kMonthStart = {0,   31,  59,  90,  120, 151, 181,
                                                      212, 243, 273, 304, 334, 365};

constexpr std::array<const char*, 12> kMonthNamesEs = {
    "enero", "febrero", "marzo",      "abril",   "mayo",      "junio",
    "julio", "agosto",  "septiembre", "octubre", "noviembre", "diciembre"};

// Day-of-year (0-based) of the astronomical season starts.
constexpr std::int32_t kSpringStart = 78;   // 20 March
constexpr std::int32_t kSummerStart = 171;  // 21 June
constexpr std::int32_t kAutumnStart = 264;  // 22 September
constexpr std::int32_t kWinterStart = 354;  // 21 December

// Floor division/modulo so that negative day counts work.
constexpr std::int64_t floor_div(std::int64_t a, std::int64_t b) noexcept {
    const std::int64_t q = a / b;
    return (a % b != 0 && ((a < 0) != (b < 0))) ? q - 1 : q;
}

}  // namespace

Date date_from_days(std::int32_t start_year, std::int64_t days_elapsed) noexcept {
    const std::int64_t years = floor_div(days_elapsed, kDaysPerYear);
    const std::int64_t day = days_elapsed - years * kDaysPerYear;
    return Date{static_cast<std::int32_t>(start_year + years), static_cast<std::int32_t>(day)};
}

std::int64_t days_since(std::int32_t start_year, const Date& date) noexcept {
    return static_cast<std::int64_t>(date.year - start_year) * kDaysPerYear + date.day_of_year;
}

std::int32_t month_of(std::int32_t day_of_year) noexcept {
    for (std::int32_t m = 0; m < 12; ++m) {
        if (day_of_year < kMonthStart[static_cast<std::size_t>(m + 1)]) {
            return m;
        }
    }
    return 11;
}

std::int32_t day_of_month(std::int32_t day_of_year) noexcept {
    const std::int32_t m = month_of(day_of_year);
    return day_of_year - kMonthStart[static_cast<std::size_t>(m)] + 1;
}

Season season_of(std::int32_t day_of_year) noexcept {
    if (day_of_year >= kWinterStart || day_of_year < kSpringStart) {
        return Season::Winter;
    }
    if (day_of_year < kSummerStart) {
        return Season::Spring;
    }
    if (day_of_year < kAutumnStart) {
        return Season::Summer;
    }
    return Season::Autumn;
}

std::string format_year_es(std::int32_t year) {
    if (year <= 0) {
        return std::to_string(1 - static_cast<std::int64_t>(year)) + " a. C.";
    }
    return std::to_string(year) + " d. C.";
}

std::string format_date_es(const Date& date) {
    const std::int32_t m = month_of(date.day_of_year);
    return std::to_string(day_of_month(date.day_of_year)) + " de " +
           kMonthNamesEs[static_cast<std::size_t>(m)] + " de " + format_year_es(date.year);
}

const char* season_name_es(Season season) noexcept {
    switch (season) {
        case Season::Winter: return "invierno";
        case Season::Spring: return "primavera";
        case Season::Summer: return "verano";
        case Season::Autumn: return "otoño";
    }
    return "?";
}

}  // namespace galsim
