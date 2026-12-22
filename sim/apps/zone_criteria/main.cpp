// Criteria of the work zones and errands (ADR 0055; modos-de-juego.md §12,
// R4 and R6, and the studio's own): does a castro with sensible zones work
// and yield better than without them, does the "no" of the errands stay in
// its range, and does a hunting zone with its prudent quota keep the monte?
//
//   galsim_zone_criteria [--semillas N] [--anios Y] [--largas M] [--comprobar]
//
// Three games per seed, all with the zones counting from the departure
// (FoundingOptions::zones), so "without" and "with" are measured the same way:
//  - sin:      no zone: everyone works "where it falls" (the place's defaults);
//  - con:      the help's layout on day 1 (zona sugerir): one zone per common
//              kind on the best site and a field offered to every house;
//  - encargos: like "con", plus an errand to a random adult every 10 days.
// Long games (--largas, 20 years) check the hunting zone's stock (R6).
// Output in Spanish; logic integers and Fixed, doubles only for the report.

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <string_view>
#include <vector>

#include "galsim/agenda.hpp"
#include "galsim/calendar.hpp"
#include "galsim/construction.hpp"
#include "galsim/event_kinds.hpp"
#include "galsim/food.hpp"
#include "galsim/needs.hpp"
#include "galsim/random.hpp"
#include "galsim/scenario.hpp"
#include "galsim/zones.hpp"
#include "galsim/demography.hpp"

using namespace galsim;
using namespace galsim::zone_code;

namespace {

struct Totals {
    std::array<std::int64_t, kKinds> minutes{};
    std::array<std::int64_t, kKinds> walk{};
    std::array<std::int64_t, kKinds> slots{};
    std::array<double, kKinds> yield{};
    std::int64_t kcal = 0;            // wild kcal handed to the food
    std::int64_t hunger_deaths = 0;
    std::int64_t deaths = 0;
    std::int64_t person_days = 0;
    std::int64_t hungry_person_days = 0;  // ration below 100 %
    double rest_sum = 0;
    std::int64_t rest_n = 0;
    std::int64_t zone_slot_days = 0;      // asked > 0
    std::int64_t short_days = 0;          // got < asked
    std::int64_t busy_days = 0;           // ... because everyone free was busy (field, building...)
    std::int64_t answers = 0;
    std::int64_t no = 0;
    std::int64_t later = 0;
    std::array<std::int64_t, 16> reasons{};
    std::int64_t greyed = 0;         // adults in grey when choosing (P518)
    std::int64_t fields_offered = 0; // fields of the suggestion, first answer (Z11)
    std::int64_t fields_taken = 0;
    // The woodpile (P510).
    std::int64_t house_days = 0;      // houses x days
    std::int64_t poor_nights = 0;     // house-nights of poor fire
    std::int64_t cold_nights = 0;     // house-nights without fire
    std::int64_t cold_no_cause = 0;   // ... without a storm nor a house without arms (must be 0)
    std::int64_t run_minutes = 0;     // minutes of whoever went for wood on their own
    std::int64_t empty_days = 0;      // days the woodpile ended empty
    std::int64_t days = 0;
    double build_hours = 0;           // real hours of building (P511)
    double pile_saved = 0;            // effective hours the pile of stone and clay saved
    double pile_loads = 0;
    // P512: weeks of acorns in the houses' stores on 1 December, by year (all,
    // and those with a year factor below 0.3), and the day the stores filled.
    double acorn_weeks = 0;
    std::int64_t acorn_years = 0;
    double acorn_weeks_poor = 0;
    std::int64_t acorn_years_poor = 0;
    std::int64_t full_before_mid_nov = 0;
    std::int64_t full_house_slots = 0;    // slots in an oak zone of a house with its store full (P592: 0)
    // TI1 (P1306, P1352): person-slots in stone or wood zones, and of them with the store over its line.
    std::int64_t store_slots = 0;
    std::int64_t store_over = 0;
    std::int64_t store_events = 0;  // kStockpile (stops and comes back)
    // AC1 (P1403): days a work wanted clay from the pile and did not find it, of
    // them with the stone and clay zone stopped («(parada: sobra)») that
    // morning; the highest pile with no work asking (loads).
    std::int64_t clay_short_days = 0;
    std::int64_t clay_short_plenty = 0;
    double idle_pile_max = 0;
    double idle_line = 0;  // the pile's line with no work asking (P1403)
    double autumn_wild = 0;               // wild kcal of October-November, acorns included (P592, Z4)
    // P593 (Z10c): nights with 4 or more houses without fire, and the deaths of
    // mal de pecho in the 20 days after them.
    std::int64_t mass_nights = 0;
    std::int64_t chest_after = 0;
    void add(const Totals& o) {
        full_house_slots += o.full_house_slots;
        store_slots += o.store_slots;
        store_over += o.store_over;
        store_events += o.store_events;
        clay_short_days += o.clay_short_days;
        clay_short_plenty += o.clay_short_plenty;
        idle_pile_max = std::max(idle_pile_max, o.idle_pile_max);
        idle_line = std::max(idle_line, o.idle_line);
        autumn_wild += o.autumn_wild;
        mass_nights += o.mass_nights;
        chest_after += o.chest_after;
        acorn_weeks += o.acorn_weeks;
        acorn_years += o.acorn_years;
        acorn_weeks_poor += o.acorn_weeks_poor;
        acorn_years_poor += o.acorn_years_poor;
        full_before_mid_nov += o.full_before_mid_nov;
        build_hours += o.build_hours;
        pile_saved += o.pile_saved;
        pile_loads += o.pile_loads;
        house_days += o.house_days;
        poor_nights += o.poor_nights;
        cold_nights += o.cold_nights;
        cold_no_cause += o.cold_no_cause;
        run_minutes += o.run_minutes;
        empty_days += o.empty_days;
        days += o.days;
        greyed += o.greyed;
        fields_offered += o.fields_offered;
        fields_taken += o.fields_taken;
        for (std::size_t k = 0; k < kKinds; ++k) {
            minutes[k] += o.minutes[k];
            walk[k] += o.walk[k];
            slots[k] += o.slots[k];
            yield[k] += o.yield[k];
        }
        kcal += o.kcal;
        hunger_deaths += o.hunger_deaths;
        deaths += o.deaths;
        person_days += o.person_days;
        hungry_person_days += o.hungry_person_days;
        rest_sum += o.rest_sum;
        rest_n += o.rest_n;
        zone_slot_days += o.zone_slot_days;
        short_days += o.short_days;
        busy_days += o.busy_days;
        answers += o.answers;
        no += o.no;
        later += o.later;
        for (std::size_t i = 0; i < reasons.size(); ++i) reasons[i] += o.reasons[i];
    }
};

// Season accumulators of the castro and its zones, by kind.
void season_of(const ZonesSystem& zones, SettlementId castro, Totals& t) {
    const CastroZones* c = zones.castro(castro);
    if (c == nullptr) return;
    for (std::size_t k = 0; k < kKinds; ++k) {
        t.minutes[k] += c->minutes[k];
        t.walk[k] += c->walk[k];
        t.slots[k] += c->slots[k];
        t.yield[k] += c->yield[k].to_double();
    }
    for (const Zone& z : zones.zones()) {
        if (z.settlement != castro) continue;
        t.minutes[z.kind] += z.season_minutes;
        t.walk[z.kind] += z.season_walk;
        t.slots[z.kind] += z.season_slots;
        t.yield[z.kind] += z.season_yield.to_double();
    }
}

enum class Arm { kWithout, kWith, kErrands };

bool g_mountain = false;  // --monte: the mountain that comes back on (ADR 0075, MV17)

// shares: lowest stock / K at the end of a year of the hunting [0] and fishing [1] zones.
Totals play(std::uint64_t seed, std::int32_t years, Arm arm, std::array<double, 2>* shares = nullptr) {
    FoundingOptions options;
    options.zones = true;
    options.mountain = g_mountain;
    FoundingSetup setup = create_founding(seed, from_bce(300), GALSIM_DATA_DIR, options);
    Totals total;
    if (!setup) {
        std::fprintf(stderr, "semilla %llu: %s\n", static_cast<unsigned long long>(seed), setup.error.c_str());
        return total;
    }
    World& world = *setup.world;
    const ZonesSystem& zones = *setup.zones;
    const SettlementId castro = setup.founded;
    if (arm != Arm::kWithout) {
        for (const OrderRequest& r : zones.suggested(world, castro, world.days_elapsed() + 1)) world.submit_order(r);
    }
    Rng rng(seed ^ 0x5A4F4E45ULL);
    const std::int64_t days = std::int64_t{years} * kDaysPerYear;
    std::int32_t season = static_cast<std::int32_t>(galsim::season_of(world.date().day_of_year));
    Totals current;
    // A stock zone's stock as a share of its K.
    const auto share_now = [&](std::uint8_t kind) {
        double share = 2;
        for (const Zone& z : zones.zones()) {
            if (z.kind != kind || !z.open || z.settlement != castro) continue;
            const ZoneSite& site = zones.data().sites[z.site];
            const ZoneKind& k = zones.data().kinds[kind];
            const double cap = site.hectares.to_double() * k.stock_per_ha.to_double() * site.quality.to_double();
            share = std::min(share, z.stock.to_double() / cap);
        }
        return share;
    };
    if (shares != nullptr) *shares = {2, 2};
    const std::int64_t first_event = static_cast<std::int64_t>(world.events().events().size());
    for (std::int64_t d = 0; d < days; ++d) {
        if (arm == Arm::kErrands && d % 10 == 5) {
            const auto kind = static_cast<std::uint8_t>(rng.uniform_int(0, kErrands - 1));
            std::vector<std::uint8_t> places;
            for (std::uint8_t p = 0; p < 32; ++p) {
                if (((zones.data().errands[kind].places >> p) & 1U) != 0) places.push_back(p);
            }
            const std::uint8_t place = places[static_cast<std::size_t>(rng.uniform_int(0, static_cast<std::int64_t>(places.size()) - 1))];
            // A sensible player asks adults (16-60) and not those in grey, who
            // will surely say no for what the organiser knows (P518).
            std::vector<PersonId> pool;
            for (const PersonId id : world.people().living()) {
                const Person& p = world.people().all()[id - 1];
                const std::int64_t age = People::age_years(p, world.days_elapsed());
                if (p.home != castro || age < 16 || age > 60) continue;
                if (zones.foreseen_no(world, id, kind, place) != kOk) {
                    ++total.greyed;
                    continue;
                }
                pool.push_back(id);
            }
            if (!pool.empty()) {
                OrderRequest r;
                r.kind = order_kind::kErrand;
                r.day = world.days_elapsed() + 1;
                r.target = pool[static_cast<std::size_t>(rng.uniform_int(0, static_cast<std::int64_t>(pool.size()) - 1))];
                r.params = {kind, place, rng.uniform_int(1, 5), 0};
                world.submit_order(r);
            }
        }
        // The accumulators of the season before it resets.
        Totals before;
        season_of(zones, castro, before);
        const std::int32_t month_before = month_of(world.date().day_of_year);
        const CastroZones* cb = zones.castro(castro);
        const std::int64_t wild_before = cb != nullptr ? cb->kcal_brought + cb->acorn_kcal : 0;
        // Who belonged to a full house before the day: a house filled today was planned before it filled.
        std::vector<PersonId> full_before;
        if (month_before == 9 || month_before == 10) {
            for (const PersonId id : world.people().living()) {
                if (world.people().all()[id - 1].home == castro && zones.acorns_full(castro, setup.agenda->household_of(id))) {
                    full_before.push_back(id);
                }
            }
        }
        // TI1: the stores as the agenda sees them this morning (the line itself, not the way back).
        std::array<bool, kKinds> over{};
        if (cb != nullptr) {
            const std::int64_t wd = zones.wood_days(castro, month_before);
            over[kWood] = wd >= zones.data().params.wood_plenty_days;
            over[kStone] = cb->stone >= zones.pile_line(castro);
        }
        const bool stone_stopped = zones.plenty(castro, kStone);
        world.step_days(1);
        if (setup.construction != nullptr) {
            bool clay = false;
            for (const ConstructionSystem::PileShort& ps : setup.construction->pile_short()) {
                const auto& mats = setup.construction->data().materials;
                clay = clay || (ps.material < mats.size() && mats[ps.material].from_pile);
            }
            total.clay_short_days += clay ? 1 : 0;
            total.clay_short_plenty += clay && stone_stopped ? 1 : 0;
            const CastroZones* ca = zones.castro(castro);
            if (ca != nullptr && zones.pile_asked(castro) <= Fixed::zero()) {
                total.idle_pile_max = std::max(total.idle_pile_max, ca->stone.to_double());
                total.idle_line = std::max(total.idle_line, zones.pile_line(castro).to_double());
            }
        }
        for (const PersonId id : world.people().living()) {
            if (world.people().all()[id - 1].home != castro) continue;
            for (std::size_t s = 0; s < 2; ++s) {
                const Zone* z = zones.zone(zones.worked_zone(id, s));
                if (z == nullptr || (z->kind != kWood && z->kind != kStone)) continue;
                ++total.store_slots;
                total.store_over += over[z->kind] ? 1 : 0;
            }
        }
        if (const CastroZones* ca = zones.castro(castro); ca != nullptr && (month_before == 9 || month_before == 10)) {
            total.autumn_wild += static_cast<double>(ca->kcal_brought + ca->acorn_kcal - wild_before);
        }
        const std::int32_t now = static_cast<std::int32_t>(galsim::season_of(world.date().day_of_year));
        if (now != season) {
            current.add(before);
            season = now;
        }
        if (shares != nullptr && (d + 1) % kDaysPerYear == 0) {
            (*shares)[0] = std::min((*shares)[0], share_now(kHunt));
            (*shares)[1] = std::min((*shares)[1], share_now(kFish));
        }
        // Today.
        // P592: nobody of a full house in an oak zone; the wild kcal of October-November.
        {
            const std::int32_t m = month_of(world.date().day_of_year);
            const CastroZones* cz = zones.castro(castro);
            if (cz != nullptr && (m == 9 || m == 10)) {
                for (const PersonId id : full_before) {
                    for (std::size_t s = 0; s < 2; ++s) {
                        const Zone* z = zones.zone(zones.worked_zone(id, s));
                        if (z != nullptr && z->kind == kGather && zones.data().kinds[kGather].acorns_at(z->site, month_before)) {
                            ++total.full_house_slots;
                        }
                    }
                }
            }
        }
        // The acorns (P512): the stores on 1 December (day of the year 334), and full by 15 November (318)?
        const std::int32_t doy = world.date().day_of_year;
        if (doy == 334 || doy == 318) {
            std::int64_t acorns = 0;
            std::int64_t need = 0;
            for (const HouseFood& h : setup.food->houses(world, castro)) {
                acorns += h.acorns;
                need += h.need_day;
            }
            const double weeks = need > 0 ? static_cast<double>(acorns) / static_cast<double>(need * 7) : 0;
            const double cap = zones.data().kinds[kGather].acorn_max_weeks;
            const CastroZones* cz = zones.castro(castro);
            if (doy == 318 && weeks >= cap - 0.25) ++total.full_before_mid_nov;
            if (doy == 334 && cz != nullptr && cz->acorn_year != 0) {
                total.acorn_weeks += weeks;
                ++total.acorn_years;
                if (cz->acorn_factor < Fixed::lit(0.3)) {
                    total.acorn_weeks_poor += weeks;
                    ++total.acorn_years_poor;
                }
            }
        }
        if (setup.construction != nullptr) {
            for (const ConstructionSystem::Assignment& a : setup.construction->today()) total.build_hours += a.hours.to_double();
        }
        if (const CastroZones* cz = zones.castro(castro)) {
            total.house_days += cz->houses;
            ++total.days;
            if (cz->wood <= Fixed::zero()) ++total.empty_days;
        }
        for (const Zone& z : zones.zones()) {
            if (!z.open || z.settlement != castro) continue;
            for (std::size_t s = 0; s < 2; ++s) {
                if (z.asked[s] == 0 || z.why[s] == kWhySeason || z.why[s] == kWhyFeast || z.why[s] == kWhyNoHouse ||
                    z.why[s] == kWhyQuota || z.why[s] == kWhyCleared) {
                    continue;
                }
                ++total.zone_slot_days;
                if (z.got[s] < z.asked[s]) ++total.short_days;
                if (z.why[s] == kWhyBusy) ++total.busy_days;
            }
        }
        if (setup.needs != nullptr) {
            for (const PersonId id : world.people().living()) {
                if (world.people().all()[id - 1].home != castro) continue;
                ++total.person_days;
                if (setup.food->ate_pct(id) < 100) ++total.hungry_person_days;
                if (const NeedsSystem::PersonNeeds* n = setup.needs->person(id)) {
                    total.rest_sum += n->rest.to_double();
                    ++total.rest_n;
                }
            }
        }
    }
    season_of(zones, castro, current);
    const CastroZones* c = zones.castro(castro);
    if (setup.construction != nullptr) {
        total.pile_saved = setup.construction->stats().pile_hours_saved.to_double();
        total.pile_loads = setup.construction->stats().pile_loads.to_double();
    }
    if (c != nullptr) {
        total.kcal = c->kcal_brought + c->acorn_kcal;  // P592: the acorns count as wild food (Z4)
        total.poor_nights = c->poor_nights;
        total.cold_nights = c->cold_nights;
        total.run_minutes = c->run_minutes;
    }
    const std::span<const Event> events = world.events().events();
    std::vector<std::uint32_t> offered;  // zones whose first offer is counted
    for (std::size_t i = static_cast<std::size_t>(first_event); i < events.size(); ++i) {
        const Event& e = events[i];
        if (e.kind == event_kind::kStockpile) ++total.store_events;
        if (e.kind == event_kind::kDeath) {
            const Person& p = world.people().all()[e.subject - 1];
            if (p.home != castro) continue;
            ++total.deaths;
            if (e.value == death_cause::kHunger) ++total.hunger_deaths;
        } else if (e.kind == event_kind::kFirewood && (e.value & 0xFF) == kWoodNone) {
            const auto cause = (e.value >> 8) & 0xFF;
            if (cause != kNoFireStorm && cause != kNoFireNoArms) ++total.cold_no_cause;
        } else if (e.kind == event_kind::kZoneOffered) {
            if (std::find(offered.begin(), offered.end(), e.subject) != offered.end()) continue;
            offered.push_back(e.subject);
            ++total.fields_offered;
            if ((e.value & 0xFF) == kYes) ++total.fields_taken;
        } else if (e.kind == event_kind::kErrandAnswer) {
            ++total.answers;
            const auto answer = static_cast<std::uint8_t>(e.value & 0xFF);
            const auto reason = static_cast<std::uint8_t>((e.value >> 8) & 0xFF);
            if (answer == kNo) ++total.no;
            if (answer == kLater) ++total.later;
            if (reason < total.reasons.size()) ++total.reasons[reason];
        }
    }
    // P593 (Z10c): nights with 4 or more houses without fire and the mal de
    // pecho deaths in the 20 days after them.
    {
        std::vector<std::pair<std::int64_t, int>> nights;  // day, houses
        for (std::size_t i = static_cast<std::size_t>(first_event); i < events.size(); ++i) {
            const Event& e = events[i];
            if (e.kind != event_kind::kFirewood || (e.value & 0xFF) != kWoodNone || e.object != castro) continue;
            if (nights.empty() || nights.back().first != e.day) nights.emplace_back(e.day, 0);
            ++nights.back().second;
        }
        std::vector<std::int64_t> mass;
        for (const auto& [day, n] : nights) {
            if (n >= 4) mass.push_back(day);
        }
        total.mass_nights = static_cast<std::int64_t>(mass.size());
        for (std::size_t i = static_cast<std::size_t>(first_event); i < events.size() && !mass.empty(); ++i) {
            const Event& e = events[i];
            if (e.kind != event_kind::kDeath || e.value != death_cause::kRespiratory) continue;
            if (world.people().all()[e.subject - 1].home != castro) continue;
            if (std::any_of(mass.begin(), mass.end(), [&](std::int64_t d) { return e.day > d && e.day <= d + 20; })) {
                ++total.chest_after;
            }
        }
    }
    for (std::size_t k = 0; k < kKinds; ++k) {
        total.minutes[k] = current.minutes[k];
        total.walk[k] = current.walk[k];
        total.slots[k] = current.slots[k];
        total.yield[k] = current.yield[k];
    }
    return total;
}

double hours(std::int64_t minutes) { return static_cast<double>(minutes) / 60.0; }

}  // namespace

int main(int argc, char** argv) {
    int seeds = 20;
    int years = 2;
    int longs = 5;
    bool check = false;
    for (int i = 1; i < argc; ++i) {
        const std::string_view a = argv[i];
        if (a == "--semillas" && i + 1 < argc) {
            seeds = std::atoi(argv[++i]);
        } else if (a == "--anios" && i + 1 < argc) {
            years = std::atoi(argv[++i]);
        } else if (a == "--largas" && i + 1 < argc) {
            longs = std::atoi(argv[++i]);
        } else if (a == "--comprobar") {
            check = true;
        } else if (a == "--monte") {
            g_mountain = true;
        } else {
            std::fprintf(stderr, "uso: galsim_zone_criteria [--semillas N] [--anios Y] [--largas M] [--monte] [--comprobar]\n");
            return 2;
        }
    }
    Totals without;
    Totals with;
    Totals errands;
    for (int s = 0; s < seeds; ++s) {
        const auto seed = static_cast<std::uint64_t>(1000 + s);
        without.add(play(seed, years, Arm::kWithout));
        with.add(play(seed, years, Arm::kWith));
        errands.add(play(seed, years, Arm::kErrands));
    }
    const char* names[kKinds] = {"campo", "pasto", "leña", "caza", "pesca", "recolección", "piedra"};
    std::printf("Zonas de trabajo y encargos (ADR 0055): %d semillas x %d años, Castrolandín (28 personas)\n", seeds, years);
    std::printf("Por año y castro           |  sin zonas: trabajo  camino  rinde       |  con zonas: trabajo  camino  rinde\n");
    const double per = 1.0 / (seeds * years);
    for (std::size_t k = 0; k < kKinds; ++k) {
        const char* unit = k == kWood || k == kStone ? "cargas" : k == kField || k == kPasture ? "" : "kcal";
        std::printf("  %-12s             | %8.0f h %6.0f h %9.0f %-6s | %8.0f h %6.0f h %9.0f %-6s\n", names[k],
                    hours(without.minutes[k]) * per, hours(without.walk[k]) * per, without.yield[k] * per, unit,
                    hours(with.minutes[k]) * per, hours(with.walk[k]) * per, with.yield[k] * per, unit);
    }
    const auto sum = [](const std::array<std::int64_t, kKinds>& v, std::initializer_list<std::size_t> kinds) {
        std::int64_t t = 0;
        for (const std::size_t k : kinds) t += v[k];
        return t;
    };
    const auto common = {std::size_t{kWood}, std::size_t{kHunt}, std::size_t{kFish}, std::size_t{kGather}, std::size_t{kStone}};
    const auto total_hours = [&](const Totals& t, std::size_t k) { return hours(t.minutes[k] + t.walk[k]); };
    const double field_walk_without = static_cast<double>(without.walk[kField]) / std::max<double>(1.0, static_cast<double>(without.minutes[kField]));
    const double field_walk_with = static_cast<double>(with.walk[kField]) / std::max<double>(1.0, static_cast<double>(with.minutes[kField]));
    const double work_without = hours(sum(without.minutes, common)) * per;
    const double work_with = hours(sum(with.minutes, common)) * per;
    const double kcal_without = static_cast<double>(without.kcal) * per;
    const double kcal_with = static_cast<double>(with.kcal) * per;
    const double wood_without = without.yield[kWood] * per;
    const double wood_with = with.yield[kWood] * per;
    const double wood_hour_without = without.yield[kWood] / std::max(1.0, total_hours(without, kWood));
    const double wood_hour_with = with.yield[kWood] / std::max(1.0, total_hours(with, kWood));
    const double kcal_h_without = without.yield[kHunt] + without.yield[kFish] + without.yield[kGather];
    const double kcal_h_with = with.yield[kHunt] + with.yield[kFish] + with.yield[kGather];
    const double per_hour_without = kcal_h_without / std::max(1.0, total_hours(without, kHunt) + total_hours(without, kFish) + total_hours(without, kGather));
    const double per_hour_with = kcal_h_with / std::max(1.0, total_hours(with, kHunt) + total_hours(with, kFish) + total_hours(with, kGather));
    const double rest_without = without.rest_n > 0 ? without.rest_sum / static_cast<double>(without.rest_n) : 0;
    const double rest_with = with.rest_n > 0 ? with.rest_sum / static_cast<double>(with.rest_n) : 0;
    const double hungry_without = without.person_days > 0 ? 100.0 * static_cast<double>(without.hungry_person_days) / static_cast<double>(without.person_days) : 0;
    const double hungry_with = with.person_days > 0 ? 100.0 * static_cast<double>(with.hungry_person_days) / static_cast<double>(with.person_days) : 0;
    const double refusals = errands.answers > 0 ? 100.0 * static_cast<double>(errands.no) / static_cast<double>(errands.answers) : 0;
    const double later = errands.answers > 0 ? 100.0 * static_cast<double>(errands.later) / static_cast<double>(errands.answers) : 0;
    const double busy = with.zone_slot_days > 0 ? 100.0 * static_cast<double>(with.short_days) / static_cast<double>(with.zone_slot_days) : 0;

    std::printf("\nResumen por año y castro (sin zonas → con zonas):\n");
    std::printf("  camino a los campos por hora de trabajo en ellos: %5.1f min → %5.1f min (%+.0f %%)\n", field_walk_without * 60,
                field_walk_with * 60, 100.0 * (field_walk_with / std::max(1e-9, field_walk_without) - 1));
    std::printf("  horas en leña, caza, pesca, recolección y piedra: %6.0f h → %6.0f h (%+.0f %%)\n", work_without, work_with,
                100.0 * (work_with / std::max(1e-9, work_without) - 1));
    std::printf("  comida del monte y del río (con la bellota): %7.0f → %7.0f kcal (%+.0f %%)\n", kcal_without, kcal_with,
                100.0 * (kcal_with / std::max(1.0, kcal_without) - 1));
    std::printf("  leña por hora, camino incluido:     %7.3f → %7.3f cargas (%+.0f %%)\n", wood_hour_without, wood_hour_with,
                100.0 * (wood_hour_with / std::max(1e-9, wood_hour_without) - 1));
    std::printf("  kcal por hora, camino incluido (caza, pesca y recolección): %5.0f → %5.0f (%+.0f %%)\n", per_hour_without, per_hour_with,
                100.0 * (per_hour_with / std::max(1e-9, per_hour_without) - 1));
    std::printf("  leña:                               %7.0f → %7.0f cargas (%+.0f %%)\n", wood_without, wood_with,
                100.0 * (wood_with / std::max(1.0, wood_without) - 1));
    std::printf("  piedra y barro:                     %7.0f → %7.0f cargas\n", without.yield[kStone] * per, with.yield[kStone] * per);
    std::printf("  descanso medio (0-100):             %7.1f → %7.1f\n", rest_without, rest_with);
    std::printf("  personas-día con menos de su ración: %5.1f %% → %5.1f %%;  muertes de hambre: %lld → %lld\n",
                hungry_without, hungry_with, static_cast<long long>(without.hunger_deaths),
                static_cast<long long>(with.hunger_deaths));
    std::printf("  franjas de zona con menos gente de la pedida: %.0f %% (de ellas, por siega, obra o ganado: %lld de %lld)\n",
                busy, static_cast<long long>(with.busy_days), static_cast<long long>(with.short_days));
    std::printf("  encargos: %lld pedidos; «no» %.0f %%, «sí, pero después» %.0f %%\n", static_cast<long long>(errands.answers),
                refusals, later);
    const char* reason_names[] = {"sí", "muy joven", "mayor", "en cama", "agotada/o", "niño pequeño", "enfermo en casa",
                                  "ya fuera", "otro de casa fuera", "ya dimos bastante", "sin brazos", "no lo veo", "siega",
                                  "ya tenemos campo", "lejos", "?"};
    std::printf("    (en gris al elegir, que no se piden: %lld)\n", static_cast<long long>(errands.greyed));
    const double fields_first = with.fields_offered > 0 ? 100.0 * static_cast<double>(with.fields_taken) / static_cast<double>(with.fields_offered) : 0;
    std::printf("  campos de la propuesta cogidos a la primera: %.0f %% (%lld de %lld)\n", fields_first,
                static_cast<long long>(with.fields_taken), static_cast<long long>(with.fields_offered));
    std::printf("    motivos:");
    for (std::size_t r = 1; r < 15; ++r) {
        if (errands.reasons[r] > 0) std::printf(" %s %lld ·", reason_names[r], static_cast<long long>(errands.reasons[r]));
    }
    std::printf("\n");

    // The woodpile (P510): nights per house and year, and the hours of whoever went on their own.
    const auto per_house_year = [](const Totals& t, std::int64_t nights) {
        return t.house_days > 0 ? static_cast<double>(nights) * kDaysPerYear / static_cast<double>(t.house_days) : 0.0;
    };
    const double poor_without = per_house_year(without, without.poor_nights);
    const double poor_with = per_house_year(with, with.poor_nights);
    const double cold_without = per_house_year(without, without.cold_nights);
    const double cold_with = per_house_year(with, with.cold_nights);
    const double run_without = hours(without.run_minutes) * per;
    const double run_with = hours(with.run_minutes) * per;
    const double empty_without = without.days > 0 ? 100.0 * static_cast<double>(without.empty_days) / static_cast<double>(without.days) : 0;
    const double empty_with = with.days > 0 ? 100.0 * static_cast<double>(with.empty_days) / static_cast<double>(with.days) : 0;
    std::printf("  leñera (P510), por casa y año:  fuego pobre %5.1f → %5.1f noches;  sin fuego %5.2f → %5.2f noches (sin causa: %lld)\n",
                poor_without, poor_with, cold_without, cold_with, static_cast<long long>(without.cold_no_cause + with.cold_no_cause));
    std::printf("    horas de quien va a por leña por su cuenta: %6.0f h → %6.0f h al año;  días con la leñera vacía: %4.1f %% → %4.1f %%\n",
                run_without, run_with, empty_without, empty_with);

    std::printf("  obras (P511): horas ahorradas con el montón de piedra y barro: %5.0f h → %5.0f h al año (%.1f %% → %.1f %% de %5.0f → %5.0f h de obra; %4.0f → %4.0f cargas tomadas)\n",
                without.pile_saved * per, with.pile_saved * per, 100.0 * without.pile_saved / std::max(1.0, without.build_hours),
                100.0 * with.pile_saved / std::max(1.0, with.build_hours), without.build_hours * per, with.build_hours * per,
                without.pile_loads * per, with.pile_loads * per);

    const double acorn_with = with.acorn_years > 0 ? with.acorn_weeks / static_cast<double>(with.acorn_years) : 0;
    const double acorn_without = without.acorn_years > 0 ? without.acorn_weeks / static_cast<double>(without.acorn_years) : 0;
    const std::int64_t normal_years = with.acorn_years - with.acorn_years_poor;
    const double acorn_normal = normal_years > 0 ? (with.acorn_weeks - with.acorn_weeks_poor) / static_cast<double>(normal_years) : 0;
    const double acorn_poor = with.acorn_years_poor > 0 ? with.acorn_weeks_poor / static_cast<double>(with.acorn_years_poor) : 0;
    std::printf("  bellota (P512), semanas en el almacén el 1 de diciembre: %4.1f → %4.1f (años normales %4.1f; con factor < 0,3, %4.1f en %lld de %lld años); llenos el 15 de noviembre: %lld\n",
                acorn_without, acorn_with, acorn_normal, acorn_poor, static_cast<long long>(with.acorn_years_poor),
                static_cast<long long>(with.acorn_years), static_cast<long long>(with.full_before_mid_nov));

    const double mass_per_year = static_cast<double>(without.mass_nights) * per;
    const double mass_with = static_cast<double>(with.mass_nights) * per;
    const double chest_per_10 = static_cast<double>(without.chest_after) * per * 10;
    std::printf("  P593: noches con 4 o más casas sin fuego %.2f al año sin zonas y %.2f con las sugeridas; muertes por mal de pecho en los 20 días siguientes %.2f cada 10 años\n",
                mass_per_year, mass_with, chest_per_10);
    std::printf("  P592: franjas en el robledal de casas con el almacén lleno: %lld; comida del monte de octubre-noviembre (con la bellota): %7.0f → %7.0f kcal\n",
                static_cast<long long>(with.full_house_slots), without.autumn_wild * per, with.autumn_wild * per);
    std::printf("  TI1 (P1352): medias jornadas en zonas de piedra y leña %lld; con el montón o la leñera por encima de su raya %lld (%.1f %%); "
                "paradas y vueltas %lld\n",
                static_cast<long long>(with.store_slots), static_cast<long long>(with.store_over),
                with.store_slots > 0 ? 100.0 * static_cast<double>(with.store_over) / static_cast<double>(with.store_slots) : 0.0,
                static_cast<long long>(with.store_events));
    std::printf("  AC1 (P1403): días con una obra sin barro del montón %lld (con las zonas sugeridas), de ellos con la zona de piedra y barro "
                "parada por sobra esa mañana %lld; el montón más alto sin obra que lo pida, %.0f cargas (raya sin obra: %.0f)\n",
                static_cast<long long>(with.clay_short_days), static_cast<long long>(with.clay_short_plenty), with.idle_pile_max,
                with.idle_line);

    // R6: the hunting and fishing zones with their prudent quotas, 20 years.
    double min_share = 2;
    double min_fish = 2;
    for (int s = 0; s < longs; ++s) {
        std::array<double, 2> shares{};
        play(static_cast<std::uint64_t>(5000 + s), 20, Arm::kWith, &shares);
        min_share = std::min(min_share, shares[0]);
        min_fish = std::min(min_fish, shares[1]);
    }
    if (longs > 0) {
        std::printf("  con cupo prudente, 20 años: la reserva más baja (a fin de año) queda al %.0f %% de K en la caza y al %.0f %% en la pesca\n",
                    100 * min_share, 100 * min_fish);
    }

    struct Criterion {
        const char* id;
        const char* what;
        bool ok;
    };
    const Criterion criteria[] = {
        {"Z1", "con zonas, los campos quedan más cerca: al menos un 25 % menos de camino por hora", field_walk_with <= 0.75 * field_walk_without},
        {"Z2", "con zonas, más leña por hora de trabajo y camino (al menos un 10 % más)", wood_hour_with >= 1.1 * wood_hour_without},
        {"Z3", "con zonas, más leña (+20 %) y piedra que sin ellas", wood_with >= 1.2 * wood_without && with.yield[kStone] > without.yield[kStone]},
        {"Z4", "con zonas, más kcal por hora en caza, pesca y recolección (+5 %), y el total no baja (P519)",
         per_hour_with >= 1.05 * per_hour_without && kcal_with >= kcal_without},
        {"Z5", "con zonas, el descanso no cae más de 5 puntos", rest_with >= rest_without - 5},
        {"Z6", "con zonas, no hay más hambre (personas-día sin su ración, +1 punto como mucho)", hungry_with <= hungry_without + 1},
        {"Z7", "R4: encargos rechazados entre el 10 y el 30 % (sin los que salen en gris, P518)", refusals >= 10 && refusals <= 30},
        {"Z8", "cuando falta gente en una zona hay motivo, y la siega, las obras o el ganado se notan", with.busy_days > 0},
        {"Z10", "P510: noches sin fuego por casa y año 0-5 (con zonas, 0-1), todas con temporal o sin brazos en casa",
         cold_without <= 5 && cold_with <= 1 && without.cold_no_cause + with.cold_no_cause == 0},
        {"Z10b", "P510: noches de fuego pobre por casa y año: sin zonas 3-15, con las zonas sugeridas 0-3",
         poor_without >= 3 && poor_without <= 15 && poor_with <= 3},
        {"Z12", "P510: sin zonas, las horas de quien va a por leña por su cuenta no pasan de 500 al año, y con zonas son menos",
         run_without <= 500 && run_with <= run_without},
        {"Z10c", "P593 (tope de daño): sin zonas, <= 1 muerto por mal de pecho cada 10 años en los 20 días tras una noche con 4 o más casas sin fuego",
         chest_per_10 <= 1},
        {"Z10d", "P593, P609: noches con 4 o más casas sin fuego, sin zonas <= 2 al año de media y 0 con las zonas sugeridas",
         mass_per_year <= 2 && with.mass_nights == 0},
        {"Z13", "P592: bellota el 1-XII con zona 6-8 semanas en años normales y 2-5 con factor < 0,3; nadie de una casa llena en el robledal; más comida del monte en otoño",
         acorn_normal >= 6 && acorn_normal <= 8.5 && (with.acorn_years_poor == 0 || (acorn_poor >= 2 && acorn_poor <= 5)) &&
             with.full_house_slots == 0 && with.autumn_wild >= without.autumn_wild},
        {"TI1", "P1306, P1352: en las zonas de piedra y leña, las medias jornadas con el montón o la leñera por encima de su raya, <= 5 %",
         with.store_slots == 0 || with.store_over * 20 <= with.store_slots},
        {"AC1", "P1403: ninguna obra sin barro del montón con la zona de piedra y barro parada por sobra", with.clay_short_plenty == 0},
        {"Z11", "P514: al menos el 70 % de los campos de la propuesta se cogen a la primera", fields_first >= 70},
        {"Z9", "R6 (parte 1): la caza y la pesca con cupo prudente dejan la reserva por encima del 60 % de K en 20 años",
         longs == 0 || (min_share >= 0.6 && min_fish >= 0.6)},
    };
    bool all = true;
    std::printf("\nCriterios:\n");
    for (const Criterion& c : criteria) {
        std::printf("  %s %s · %s\n", c.ok ? "OK  " : "FALLA", c.id, c.what);
        all = all && c.ok;
    }
    if (check && !all) return 1;
    return 0;
}
