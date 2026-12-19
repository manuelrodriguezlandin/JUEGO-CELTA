#include "galsim/weather.hpp"

#include <algorithm>

#include "galsim/food.hpp"

namespace galsim {

namespace {

using namespace weather_code;

// Stream ids: a fixed tag, then the agricultural year and the day. Never
// renumber: it would change the weather of every saved world.
constexpr std::uint64_t kWeatherDayTag = 0x57444159ULL;  // "WDAY"
constexpr std::uint64_t kWindTag = 0x57494E44ULL;        // "WIND"

std::array<std::int32_t, 12> month_lengths() noexcept {
    std::array<std::int32_t, 12> days{};
    for (std::int32_t d = 0; d < kDaysPerYear; ++d) ++days[static_cast<std::size_t>(month_of(d))];
    return days;
}

bool cold_half(std::int32_t month) noexcept { return month >= 9 || month <= 2; }  // October-March

}  // namespace

AgriculturalDay agricultural_day(const Date& date, std::int32_t year_start_day) noexcept {
    AgriculturalDay a;
    if (date.day_of_year >= year_start_day) {
        a.year = date.year;
        a.index = date.day_of_year - year_start_day;
    } else {
        a.year = date.year - 1;
        a.index = date.day_of_year + kDaysPerYear - year_start_day;
    }
    return a;
}

std::vector<DayWeather> weather_year(const World& world, const FoodData& data, std::int32_t agricultural_year,
                                     const YearWeather* year) {
    const ClimateParams& c = data.climate;
    const std::array<std::int32_t, 12> lengths = month_lengths();
    // Per month (the modifiers of the year hold for whole months): the chance
    // of rain without and with the modifiers, after a dry day, of frost and heat.
    std::array<Fixed, 12> base{};
    std::array<Fixed, 12> after_wet{};
    std::array<Fixed, 12> after_dry{};
    std::array<Fixed, 12> frost{};
    std::array<Fixed, 12> heat{};
    for (std::size_t m = 0; m < 12; ++m) {
        const Fixed length = Fixed::from_int(lengths[m]);
        const DayClimate& dc = data.day_climate[m];
        base[m] = std::min(dc.rain_days / length, c.rain_max);
        Fixed p = dc.rain_days / length;
        if (year != nullptr) {
            if (year->wet) p = p * c.rain_wet_year;
            for (std::size_t e = 0; e < food_code::kEvents; ++e) {
                const WeatherEventDef& def = data.events[e];
                if (!year->has(e) || ((def.rain_months >> m) & 1U) == 0) continue;
                p = p * (def.wet ? c.rain_wet_event : c.rain_dry_summer);
            }
        }
        p = std::min(p, c.rain_max);
        after_wet[m] = std::max(c.rain_persistence, p);
        after_dry[m] = p < Fixed::one() ? p * (Fixed::one() - after_wet[m]) / (Fixed::one() - p) : Fixed::one();
        frost[m] = dc.frost_days / length;
        heat[m] = dc.heat_days / length;
    }
    std::vector<DayWeather> days(static_cast<std::size_t>(kDaysPerYear));
    bool wet_before = false;
    std::int32_t streak = 0;
    std::int32_t dry_run = 0;
    for (std::int32_t i = 0; i < kDaysPerYear; ++i) {
        const std::int32_t doy = (c.year_start_day + i) % kDaysPerYear;
        const std::int32_t month = month_of(doy);
        const auto m = static_cast<std::size_t>(month);
        Rng rng = world.stream(hash_mix(hash_mix(hash_mix(kHashSeed, kWeatherDayTag),
                                                 static_cast<std::uint64_t>(static_cast<std::int64_t>(agricultural_year))),
                                        static_cast<std::uint64_t>(i)));
        // The first day, without modifiers (known before the food draws the year).
        const Fixed chance = i == 0 ? base[m] : wet_before ? after_wet[m] : after_dry[m];
        const bool wet = rng.chance(chance);
        // Every draw of the day is taken, rain or not, so the order never shifts.
        const Fixed kind = rng.uniform_fixed();
        std::array<bool, kPeriods> falls{};
        DayWeather& w = days[static_cast<std::size_t>(i)];
        const bool cold = cold_half(month);
        const Fixed drizzle = cold ? c.drizzle_cold : c.drizzle_warm;
        const Fixed storm = cold ? c.storm_cold : c.storm_warm;
        const std::uint8_t intensity = kind < drizzle ? kDrizzle : kind < Fixed::one() - storm ? kRain : kStorm;
        const Fixed period = intensity == kDrizzle ? c.period_drizzle : intensity == kRain ? c.period_rain : c.period_storm;
        bool any = false;
        for (std::size_t k = 0; k < kPeriods; ++k) {
            falls[k] = rng.chance(period);
            any = any || falls[k];
        }
        const auto fallback = static_cast<std::size_t>(rng.uniform_int(0, static_cast<std::int64_t>(kPeriods) - 1));
        if (!any) falls[fallback] = true;
        w.frost = rng.chance(frost[m]);
        w.heat = rng.chance(heat[m]);
        if (wet) {
            for (std::size_t k = 0; k < kPeriods; ++k) w.rain[k] = falls[k] ? intensity : kDry;
        }
        // The wind (M1b of the mountain, ADR 0075): its own stream (tag "WIND",
        // agricultural year, day), so no rain, frost or heat moves.
        Rng wind = world.stream(hash_mix(hash_mix(hash_mix(kHashSeed, kWindTag),
                                                  static_cast<std::uint64_t>(static_cast<std::int64_t>(agricultural_year))),
                                         static_cast<std::uint64_t>(i)));
        w.wind = wind.chance(data.day_climate[m].wind);
        w.ended_streak = !wet && wet_before ? streak : 0;
        streak = wet ? streak + 1 : 0;
        dry_run = wet ? 0 : dry_run + 1;
        w.streak = streak;
        w.dry_run = dry_run;
        wet_before = wet;
    }
    return days;
}

const DayWeather& DailyWeather::today(const World& world, const FoodData& data, const YearWeather* year) {
    return ahead(world, data, year, 0);
}

const DayWeather& DailyWeather::ahead(const World& world, const FoodData& data, const YearWeather* year,
                                      std::int64_t days_ahead) {
    const std::int64_t day = world.days_elapsed() + days_ahead;
    if (valid_ && day_ == day) {
        const bool modified = year != nullptr && year->year == year_;
        if (modified == modified_ && (modified ? year->wet : false) == wet_ && (modified ? year->events : 0U) == events_) {
            return days_[index_];
        }
    }
    const Date date = days_ahead == 0 ? world.date() : date_from_days(world.config().start_year, day);
    const AgriculturalDay a = agricultural_day(date, data.climate.year_start_day);
    const bool modified = year != nullptr && year->year == a.year;
    const bool wet = modified && year->wet;
    const std::uint32_t events = modified ? year->events : 0;
    if (!valid_ || year_ != a.year || modified_ != modified || wet_ != wet || events_ != events) {
        days_ = weather_year(world, data, a.year, modified ? year : nullptr);
        valid_ = true;
        year_ = a.year;
        modified_ = modified;
        wet_ = wet;
        events_ = events;
    }
    day_ = day;
    index_ = static_cast<std::size_t>(a.index);
    return days_[index_];
}

}  // namespace galsim
