// Despensa v2, D3 (docs/diseno/despensa-v2.md §4.6, P1379): the month that
// comes. A pure function of what the larder saw on the last day processed and
// of the food's forecasts: no draw, no state, nothing written anywhere.

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <vector>

#include "galsim/calendar.hpp"
#include "galsim/larder.hpp"
#include "galsim/orders.hpp"

namespace galsim {

using namespace larder_code;
using larder_rules::times;

namespace {

// The day of the year `ahead` days after `doy` (0-based, a year of kDaysPerYear).
std::int32_t doy_after(std::int32_t doy, std::int64_t ahead) {
    return static_cast<std::int32_t>((doy + ahead) % kDaysPerYear);
}

// The days from `doy` to the day of the year `day`, in (0, kDaysPerYear].
std::int64_t ahead_to(std::int32_t doy, std::int32_t day) {
    const std::int64_t d = (day - doy + kDaysPerYear) % kDaysPerYear;
    return d == 0 ? kDaysPerYear : d;
}

}  // namespace

LarderProjection LarderSystem::house_projection(const World& world, const Castro& castro, const LarderHouse& v,
                                                std::int32_t days) const {
    const LarderParams& lp = data_.params;
    const FoodData& fd = food_->data();
    const FoodParams& fp = fd.params;
    const SettlementId sid = castro.view.id;
    const std::int32_t doy = world.date().day_of_year;
    const auto n = static_cast<std::size_t>(days);
    LarderProjection out;
    out.on = true;
    out.day = castro.view.day;
    // What enters on each day ahead (index k: day + k), by each edge.
    std::vector<std::int64_t> in_lo(n + 1, 0);
    std::vector<std::int64_t> in_hi(n + 1, 0);
    const Fixed low = fp.forecast_herd_low;
    const auto at_normal = [&](std::int64_t kcal_low) {
        return low > Fixed::zero() ? food_classes::mul_div(kcal_low, Fixed::kOneRaw, low.raw()) : kcal_low;
    };
    // The milk and the meat (P1065): the same count as lo justo, within the window.
    const HerdView* herd = castro.herd_day >= 0 ? &castro.herd : nullptr;
    const FoodSystem::SownFloor f = food_->sown_floor(world, sid, v.members, v.area_m2, &v.heads, herd, days + 1);
    for (std::size_t k = 1; k <= n; ++k) {
        const std::int32_t d = doy_after(doy, static_cast<std::int64_t>(k));
        if (d < fp.day_milk_from || d > fp.day_milk_to) continue;
        // The milk is eaten first and what is left spoils (P1196): never more than the need.
        in_lo[k] += std::min(times(f.milk_day, low), v.need_day);
        in_hi[k] += std::min(f.milk_day, v.need_day);
    }
    if (f.meat > 0) {
        for (const std::int32_t day : {fp.day_selection, fp.day_pig_slaughter}) {
            const std::int64_t k = ahead_to(doy, day);
            if (k > days) continue;
            in_lo[static_cast<std::size_t>(k)] += f.meat;
            in_hi[static_cast<std::size_t>(k)] += at_normal(f.meat);
            break;  // a window of a month holds one slaughter day at most
        }
    }
    // The harvests that fall inside (P1063): the percentiles of the forecast.
    for (std::size_t c = 0; c < food_code::kCrops; ++c) {
        if (v.area_m2[c] <= 0) continue;
        const HarvestForecast hf = food_->harvest_forecast(world, sid, v.members, v.area_m2[c], c, true);
        const std::int64_t k = hf.harvest_day - out.day;
        if (!hf.on || k < 1 || k > days) continue;
        in_lo[static_cast<std::size_t>(k)] += hf.kcal_lo;
        in_hi[static_cast<std::size_t>(k)] += std::max(hf.kcal_lo, hf.kcal_hi);
    }
    // The sowing (P1202): the seed short comes out of its grain, the seed over
    // what is sown goes back to it.
    for (std::size_t c = 0; c < food_code::kCrops; ++c) {
        if (((static_cast<unsigned>(v.seed_window) >> c) & 1U) == 0) continue;
        const std::int32_t sow = c == food_code::kBean                                   ? fp.day_sow_beans
                                 : c == food_code::kMillet || c == food_code::kFoxtail ? fp.day_sow_millets
                                                                                         : fp.day_sow_winter;
        const std::int64_t k = ahead_to(doy, sow);
        if (k > days) continue;
        const std::int64_t delta = v.seed_g[c] >= v.seed_just_g[c]
                                       ? times(v.seed_g[c] - v.seed_just_g[c], k_.kcal_per_g)
                                       : -std::min(times(v.seed_just_g[c] - v.seed_g[c], k_.kcal_per_g), v.classes[c]);
        in_lo[static_cast<std::size_t>(k)] += delta;
        in_hi[static_cast<std::size_t>(k)] += delta;
    }
    // The norms in force (what the assembly already decided, P1379): the
    // reserve set aside and the feast at the winter harvest (106), the acorns
    // gathered (108) and the solstice feast (112).
    {
        const std::int64_t today = out.day;
        const std::int64_t k_winter = ahead_to(doy, fp.day_harvest_winter);
        if (k_winter <= days) {
            if (const auto n106 = food_->norm_in_force(order_kind::kHarvestStore, sid, today)) {
                const std::int64_t target = v.need_day * 7 * (*n106)[0];
                // Out of what there will be that day (the low edge's; the same on both).
                const std::int64_t moved = std::max<std::int64_t>(0, target - v.reserve);
                std::int64_t feast = (*n106)[2] != 0 ? v.need_day * fp.harvest_feast_days : 0;
                in_lo[static_cast<std::size_t>(k_winter)] -= moved + feast;
                in_hi[static_cast<std::size_t>(k_winter)] -= moved + feast;
            }
        }
        const std::int64_t k_acorns = ahead_to(doy, fp.day_acorns);
        if (k_acorns <= days && v.acorn_weeks >= 0) {
            in_lo[static_cast<std::size_t>(k_acorns)] += v.need_day * 7 * v.acorn_weeks;
            in_hi[static_cast<std::size_t>(k_acorns)] += v.need_day * 7 * v.acorn_weeks;
        }
        const std::int64_t k_solstice = ahead_to(doy, fp.day_solstice_feast);
        if (k_solstice <= days) {
            if (const auto n112 = food_->norm_in_force(order_kind::kSolsticeFeast, sid, today); n112 && (*n112)[0] > 0) {
                in_lo[static_cast<std::size_t>(k_solstice)] -= v.need_day * (*n112)[0];
                in_hi[static_cast<std::size_t>(k_solstice)] -= v.need_day * (*n112)[0];
            }
        }
    }
    // What the zones bring (hunting, fishing, gathering): the high edge goes on
    // as the castro's last days, by the house's share of the need; the low edge, nothing.
    std::int64_t wild_day = 0;
    if (castro.view.arrow_days > 0 && castro.view.need_day > 0) {
        std::int64_t wild = castro.view.week.wild;
        // The acorns of the zones, but not the lump of the norm 108.
        if (ahead_to(fp.day_acorns, doy) > castro.view.arrow_days || doy == fp.day_acorns) wild += castro.view.week.acorns_gathered;
        wild_day = food_classes::mul_div(std::max<std::int64_t>(0, wild), v.need_day,
                                         castro.view.need_day * castro.view.arrow_days);
    }
    // The walk: full ration below; above, the ration of today if lower, and
    // what the castro ate of its need in the last days (who works far skips
    // the midday meal); the storage losses of every day on what there is.
    const Fixed daily_loss = fd.economy.storage_loss_per_year.value / Fixed::from_int(kDaysPerYear);
    const std::int64_t eat_lo = v.need_day;
    std::int64_t eat_hi = v.ration_pct < 100 ? v.need_day * std::max(0, v.ration_pct) / 100 : v.need_day;
    if (castro.view.arrow_days > 0 && castro.view.week.need > castro.view.week.eaten && castro.view.week.eaten > 0) {
        eat_hi = std::min(eat_hi, food_classes::mul_div(v.need_day, castro.view.week.eaten, castro.view.week.need));
    }
    // The house's noise (§7.1: widen before touching the percentiles): a share
    // of what is eaten in the window, opening with the days.
    const std::int64_t noise_day = times(eat_lo, lp.forecast_slack);
    std::int64_t lo = v.food;
    std::int64_t hi = v.food;
    out.lo.reserve(n);
    out.hi.reserve(n);
    std::int64_t entered_lo = 0;
    for (std::size_t k = 1; k <= n; ++k) {
        lo = std::max<std::int64_t>(0, lo - times(lo, daily_loss) - eat_lo + in_lo[k]);
        hi = std::max<std::int64_t>(0, hi - times(hi, daily_loss) - eat_hi + in_hi[k] + wild_day);
        const std::int64_t slack = noise_day * static_cast<std::int64_t>(k);
        out.lo.push_back(std::max<std::int64_t>(0, lo - slack));
        out.hi.push_back(std::max(lo, hi) + slack);
        entered_lo += in_lo[k];
    }
    // The rayas at the end, as they would be: lo justo less what the low edge
    // ate and counted in the window (both its own); after the winter harvest,
    // the need to the next one.
    const std::int64_t days_to_harvest = v.days_to_harvest;
    std::int64_t just = 0;
    if (days_to_harvest > days) {
        just = std::max(v.food_just - (eat_lo * days - std::max<std::int64_t>(0, entered_lo)), v.need_day * lp.min_food_days);
    } else {
        just = std::max(v.need_day * (kDaysPerYear - (days - days_to_harvest)), v.need_day * lp.min_food_days);
    }
    const std::int64_t margin = just + std::max(times(just, lp.food_margin), v.reserve_weeks * 7 * v.need_day);
    out.lines = {{std::min(v.food_short, just), just, margin, trade_rules::spare_line(margin)}};
    return out;
}

LarderProjection LarderSystem::projection(const World& world, SettlementId settlement, PersonId house, std::size_t thing,
                                          std::int32_t days) const {
    LarderProjection out;
    const Castro* c = find(settlement);
    if (c == nullptr || food_ == nullptr || thing != kFood || days <= 0 || days > kDaysPerYear ||
        c->view.day != world.days_elapsed()) {
        return out;
    }
    bool any = false;
    for (const LarderHouse& v : c->houses) {
        if (house != kNobody && v.house != house) continue;
        const LarderProjection one = house_projection(world, *c, v, days);
        if (!any) {
            out = one;
            any = true;
            continue;
        }
        for (std::size_t k = 0; k < out.lo.size(); ++k) {
            out.lo[k] += one.lo[k];
            out.hi[k] += one.hi[k];
        }
        for (std::size_t i = 0; i < out.lines.at.size(); ++i) out.lines.at[i] += one.lines.at[i];
    }
    if (!any) return LarderProjection{};
    out.state_lo = larder_rules::state(out.lo.back(), out.lines, kNoState, Fixed::zero());
    out.state_hi = larder_rules::state(out.hi.back(), out.lines, kNoState, Fixed::zero());
    return out;
}

}  // namespace galsim
