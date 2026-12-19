#pragma once

// The weather of each day (contract docs/diseno/necesidades-y-persona-contrato.md
// §23, P394; ADR 0049): rain in each period of the day (morning, afternoon,
// evening and night: none, drizzle, rain or storm), frost at dawn and heat in
// the afternoon. It changes no harvest: the food draws the weather of the year
// (YearWeather, 1 October) and only that moves the crops.
//
// How a day is drawn (data in clima.json: "dia_mes" records and parameters):
//  - Rain or not: a two-state chain per agricultural year. p = rain days of the
//    month / days of the month, x lluvia_anio_lluvioso in a wet year, x
//    lluvia_suceso_humedo in the months of a wet event of the year
//    ("meses_lluvia"), x lluvia_verano_seco in the months of the dry summer,
//    never above lluvia_maxima. After a rain day p11 = max(persistencia, p);
//    after a dry one p01 = p (1 - p11) / (1 - p), so the mean of the month is p.
//    The first day of the agricultural year (1 October) is drawn with p of its
//    month and no modifiers, from the stationary state: it is known before the
//    food draws the year that day, and it is the same before and after.
//  - Intensity of a rain day: drizzle, rain or storm with the shares of the
//    cold (October-March) or warm half of the year.
//  - Periods: each of the four rains with tramo_orballo / tramo_lluvia /
//    tramo_temporal; if none does, one drawn at random.
//  - Frost and heat: each day with days of the month / days of the month.
//  - The streak: days in a row with rain in some period, counted from
//    1 October (it does not cross the start of the agricultural year).
//  - The wind (M1b of the mountain, monte.md §10.6, P820): a windy day with
//    "viento" of its month, from a stream of its own (tag "WIND"), so adding
//    it moved no rain, frost or heat. It is known the day before (the text).
// Each day draws from its own stream (tag "WDAY", agricultural year, day), so a
// day never depends on who asked first. The year is a pure function of the
// seed, the data and the weather of the year: it is derived, never saved, and
// rebuilt after a load (ADR 0029).

#include <array>
#include <cstdint>
#include <vector>

#include "galsim/calendar.hpp"
#include "galsim/fixed.hpp"
#include "galsim/world.hpp"

namespace galsim {

class FoodData;
struct YearWeather;

namespace weather_code {
// Rain of a period (fixed codes).
inline constexpr std::uint8_t kDry = 0;
inline constexpr std::uint8_t kDrizzle = 1;  // orballo
inline constexpr std::uint8_t kRain = 2;     // lluvia
inline constexpr std::uint8_t kStorm = 3;    // temporal
// Periods: the three slots of the agenda and the night.
inline constexpr std::size_t kNight = 3;
inline constexpr std::size_t kPeriods = 4;
}  // namespace weather_code

struct DayWeather {
    std::array<std::uint8_t, weather_code::kPeriods> rain{};  // weather_code::kDry...
    bool frost = false;          // at dawn
    bool heat = false;           // in the afternoon
    bool wind = false;           // a windy day: no burning (M1b of the mountain; stream "WIND", ADR 0075)
    std::int32_t streak = 0;     // days in a row with rain in some period, this one included (0 if dry)
    std::int32_t dry_run = 0;    // days in a row without rain, this one included (0 if it rains)
    std::int32_t ended_streak = 0;  // on the first dry day after rain, the streak it ended (0 otherwise)
    bool rains() const noexcept {
        for (const std::uint8_t r : rain) {
            if (r != weather_code::kDry) return true;
        }
        return false;
    }
    friend bool operator==(const DayWeather&, const DayWeather&) = default;
};

// Index of the agricultural year of a day and of the day inside it.
struct AgriculturalDay {
    std::int32_t year = 0;   // astronomical year of its 1 October
    std::int32_t index = 0;  // 0 = 1 October
};
AgriculturalDay agricultural_day(const Date& date, std::int32_t year_start_day) noexcept;

// The 365 days of the agricultural year `agricultural_year`. `year` is the
// weather of that year (its modifiers), or nullptr for none.
std::vector<DayWeather> weather_year(const World& world, const FoodData& data, std::int32_t agricultural_year,
                                     const YearWeather* year);

// A cache of one agricultural year (derived, never saved). today() regenerates
// it when the year or its modifiers change; the first day is the same with and
// without modifiers.
class DailyWeather {
public:
    // Today's weather. `year` may be null or of another agricultural year
    // (1 October, before the food draws the year): no modifiers then.
    const DayWeather& today(const World& world, const FoodData& data, const YearWeather* year);
    // The weather of `days_ahead` days after today (the text's warning of the
    // afternoon before, P593). Use a cache of its own: it moves this one.
    const DayWeather& ahead(const World& world, const FoodData& data, const YearWeather* year, std::int64_t days_ahead);

private:
    std::int64_t day_ = -1;   // the day of index_ (fast path)
    std::size_t index_ = 0;
    bool valid_ = false;
    std::int32_t year_ = 0;
    bool modified_ = false;
    bool wet_ = false;
    std::uint32_t events_ = 0;
    std::vector<DayWeather> days_;
};

}  // namespace galsim
