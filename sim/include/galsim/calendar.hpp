#pragma once

// Simulation calendar.
//
// - Years use astronomical numbering: 1 = 1 CE, 0 = 1 BCE, -136 = 137 BCE.
//   This avoids the missing "year zero" of the historical convention and makes
//   arithmetic trivial. Use from_bce()/format_year_es() at the boundaries.
// - The simulated year is a 365-day solar year aligned with the solstices and
//   equinoxes (no leap days, no historical calendar). Month and day numbers are
//   only a convenient way to talk about the season to players and testers.
// - Dates follow today's Gregorian convention for that solar year: 21 June is
//   the summer solstice and 21 December the winter solstice (data files such as
//   data/actividades.json write their dates this way). This is a naming
//   convention only; the logic is the same 365-day year.

#include <compare>
#include <cstdint>
#include <string>

namespace galsim {

inline constexpr std::int32_t kDaysPerYear = 365;

enum class Season : std::uint8_t { Winter, Spring, Summer, Autumn };

struct Date {
    std::int32_t year = 0;         // Astronomical year number.
    std::int32_t day_of_year = 0;  // 0..364, day 0 = 1 January.

    friend constexpr auto operator<=>(const Date&, const Date&) = default;
};

// 137 BCE -> -136. Valid for bce_year >= 1.
constexpr std::int32_t from_bce(std::int32_t bce_year) noexcept { return 1 - bce_year; }

// Date reached after `days_elapsed` whole days from 1 January of `start_year`.
// Negative `days_elapsed` goes backwards in time.
Date date_from_days(std::int32_t start_year, std::int64_t days_elapsed) noexcept;

// Inverse of date_from_days.
std::int64_t days_since(std::int32_t start_year, const Date& date) noexcept;

// 0 = January ... 11 = December.
std::int32_t month_of(std::int32_t day_of_year) noexcept;

// 1..31.
std::int32_t day_of_month(std::int32_t day_of_year) noexcept;

// Astronomical seasons in the northern hemisphere (equinoxes ~20 Mar / 22 Sep,
// solstices ~21 Jun / 21 Dec).
Season season_of(std::int32_t day_of_year) noexcept;

// Spanish (Spain) formatting for reports and the CLI: "137 a. C.", "14 d. C.".
std::string format_year_es(std::int32_t year);

// "21 de junio de 137 a. C."
std::string format_date_es(const Date& date);

const char* season_name_es(Season season) noexcept;

}  // namespace galsim
