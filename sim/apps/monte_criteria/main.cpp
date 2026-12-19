// Criteria of the mountain that comes back, M1a, M1b and M1c (ADR 0075;
// design monte.md §10.9, P829; §10.14, P982-P984; P985, P987): MV1, MV3-MV7,
// MV4b, MV9, MV9b, MV10-MV16, MV17, MV18, MV19 and (QA 1) MV20 and CM1. MV8 (the cost without
// burning) is measured with galsim_bench --fundacion --perfil --monte; MV16
// (the cost of a burn day) here, timing the mountain with an observer.
//
//   galsim_monte_criteria [--semillas N] [--anios Y] [--largas M] [--anios-largas Y]
//                         [--crisis-semillas N] [--solo corta|larga|crisis|nunca|cada|lena|viento|fuego]
//                         [--detalle SEMILLA] [--comprobar]
//
// Tandas (the founding with everything on and no orders: «la costumbre»):
//  - corta: N seeds x Y years (100 x 10), each one also without the mountain
//    (same seed) for MV17;
//  - larga: M seeds x Y years (20 x 50), also paired for MV17;
//  - crisis: a third of the castro dies at year 5 (a test hook: the
//    demography's kill), measured 10 years later (MV6); MV18 (P983) is judged
//    here, where free fields are left; MV19 (P998) too, the burns of a
//    house's field left for want of people, and the same seeds again with the
//    neighbours and the conflicts on for the conflicts between houses (A).
// MV4 (P982) counts the sites walked in 3 or more of the last 12 months (the
// tool keeps the months, the core does not); MV4b the seasonal ones (1-2).
// Houses that clear (P984) are reported without a target.
// M1b, automatic players (§10.9): «costumbre» (no orders), «nunca» (720 p2 2
// on the common mountain every year and a 114 «no» for each shared one at the
// winter assembly) and «cada año» (720 on the castro's mountain every year).
// Tandas: «nunca» with the seeds of the corta (MV9b), «cada año» and «leña»
// (a wood zone on the castro's mountain from the first day; MV14b), 20 x 10;
// «cada año» 20 x 50 (M x the years of the larga) for MV12 there (P997).
// M1c, the fire that escapes: MV10, MV10b and MV12 (costumbre) in the corta
// and the larga, with the escapes by the crew of the afternoon (Roi, P990:
// whether the real crew of 2-5 holds the fire); «viento» (720 «mañana» the
// first windy day of each window on the castro's mountain, the crew forced to
// 3; MV11, MV12); «fuego» (the costumbre with the neighbours and the
// conflicts on; MV15, the conflicts of the cause 7), both 100 x 10.
// MV18 of the spring (P987) judges only the houses with 2 free adults in the
// mornings of November to March (on average, adults of 14-65 not minding
// anyone nor building); the rest are reported.
// Output in Spanish; logic integers and Fixed, doubles only for the report.

#include <algorithm>
#include <array>
#include <bit>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "galsim/agenda.hpp"
#include "galsim/calendar.hpp"
#include "galsim/demography.hpp"
#include "galsim/event_kinds.hpp"
#include "galsim/food.hpp"
#include "galsim/assembly.hpp"
#include "galsim/conflicts.hpp"
#include "galsim/mountain.hpp"
#include "galsim/needs.hpp"
#include "galsim/orders.hpp"
#include "galsim/scenario.hpp"
#include "galsim/zones.hpp"

using namespace galsim;
using namespace galsim::mountain_code;

namespace {

enum class Player { kCustom, kNever, kEveryYear, kWindy };

// MV16: the time of the mountain's day, on days with a burn and without.
class Timer final : public SystemObserver {
public:
    std::size_t index = SIZE_MAX;
    std::chrono::steady_clock::time_point start;
    std::int64_t last_ns = 0;
    void before(std::size_t i) override {
        if (i == index) start = std::chrono::steady_clock::now();
    }
    void after(std::size_t i) override {
        if (i == index) last_ns = std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now() - start).count();
    }
};

struct Run {
    bool ok = false;
    // MV1: the years to closed scrub of every field without work (its
    // threshold), apart for the sites that accelerate; and the free fields
    // that got there, and those on the exact day.
    std::vector<double> scrub_years;
    std::vector<double> scrub_fast_years;
    std::int64_t scrub_seen = 0;
    std::int64_t scrub_exact = 0;
    // MV3: path changes to covered or closed, and those at the exact day.
    std::int64_t path_changes = 0;
    std::int64_t path_exact = 0;
    std::uint64_t seed = 0;
    // MV4: paths walked in >= 3 of the last 12 months x days, and those covered or closed.
    std::int64_t used_days = 0;
    std::int64_t used_bad = 0;
    std::array<std::int64_t, 32> bad_by_site{};
    // MV4b: seasonal paths (1-2 months walked) x days, covered and closed; the
    // worst year (covered days of one site) with its year and site.
    std::int64_t season_days = 0;
    std::int64_t season_covered = 0;
    std::int64_t season_closed = 0;
    std::int64_t season_worst = 0;
    std::int32_t season_worst_year = 0;
    std::int32_t season_worst_site = -1;
    // P984: houses that cleared (distinct heads of house).
    std::int64_t clear_houses = 0;
    // MV18 (P983): the houses that took a field in stage 2-3 on 1 October.
    struct Taker {
        std::size_t field = 0;
        std::int64_t taken_day = 0;
        bool two_adults = false;
        PersonId owner = kNobody;
        std::int64_t free_mornings = 0;  // P987: adults not minding nor building, summed over the mornings
        std::int64_t two_free = 0;       // mornings with 2 or more of them
        std::int64_t mornings = 0;
        double winter = -1;  // per person, / the houses without a field to clear
        double spring = 2;   // the part open on the eve of each spring sowing (the lower)
        bool lost = false;   // the field changed hands before the spring
    };
    std::vector<Taker> takers;
    // MV5: patches with the brake x days, and those in stage 3.
    std::int64_t braked_days = 0;
    std::int64_t braked_scrub = 0;
    // MV7: by year, slots of clearing / work slots of the castro.
    std::vector<double> clear_share;
    // MV17: milk (kcal) by year.
    std::vector<std::int64_t> milk;
    // MV6 (crisis): at the end, a field in stage 3 and a path covered or closed.
    bool field_closed = false;
    bool path_closed = false;
    double pasture_mean = 0;
    std::int64_t pasture_n = 0;
    std::int64_t living_end = 0;
    // M1b
    std::int64_t burns = 0;                 // MV9: burns of the castro (event 80, burnt)
    std::array<std::int64_t, 8> by_origin{};
    std::int64_t no_catch = 0, no_crew = 0, window_over = 0, neighbour = 0;
    std::int64_t custom_votes = 0, custom_passed = 0;  // MV9b: the custom's 114
    std::int64_t player_votes = 0, player_passed = 0;  // MV9b with «nunca»: the player's «no»
    double tender_sum = 0;                   // MV13: burnt / not burnt, May-September
    std::int64_t tender_n = 0;
    std::int64_t home_scrub_days = 0;        // MV14, MV14b: the castro's mountain in stage 3
    std::int32_t soil_first_year = 0;        // MV14: the year of the first soil loss and of the third (0 = none)
    std::int32_t soil_third_year = 0;
    std::int32_t soil_first_burns = 0;       // the castro's mountain's burns when it first lost soil (the rule: 3)
    std::int32_t home_burns = 0;
    double burn_day_ns = 0, quiet_day_ns = 0;  // MV16
    std::int64_t burn_days = 0, quiet_days = 0;
    // M1c: by burn of the castro (one a day at most), whether its fire reached
    // what is not our mountain (fields, roofs, neighbours; MV10, MV11) or
    // another patch of ours (MV10b), by the crew of the afternoon (index
    // min(crew, 8)) and for the burns of the order 720 (MV11).
    std::array<std::int64_t, 9> crew_burns{}, crew_out{}, crew_own{};
    std::int64_t out = 0, own = 0, wood = 0;
    std::array<std::int64_t, 6> nodes{};  // nodes reached by kind (mountain_code)
    std::int64_t order_burns = 0, order_out = 0, order_windy = 0, order_windy_out = 0;
    std::int64_t sown_hits = 0, sown_loss = 0;  // fields with sowing reached, and their loss per mille
    std::int64_t fire_a = 0, fire_b = 0, fire_forbidden = 0;  // MV15: conflicts of the cause 7 opened
    // MV19 (P998): the burns of a house's field, burnt or left at the end of
    // the window, and those left whose last try had too few people.
    std::int64_t field_burnt = 0, field_left = 0, field_left_crew = 0;
    // MV20 (P1011): the shared patches in stage 3 at 3 years, and by day in the years 10-50.
    double shared_scrub_3 = -1;
    double shared_scrub_late = 0;
    std::int64_t shared_scrub_late_n = 0;
    // CM1 (P1004, P1005): the days the mountain cuts the time in El común, by year.
    std::vector<std::int64_t> cuts;
    // P1024: the days that cut, by motive (mountain_code::kCut…: escape, soil, wind, late).
    std::array<std::int64_t, 5> cut_kinds{};
};

// MV15: the castros the fire never reaches (vecinos.json «fuego» no):
// Castroloureiro, Castrovite and those from outside.
bool neighbour_fire_forbidden(std::uint8_t code) {
    if (code >= kNeighbourIds.size()) return true;
    const std::string_view id = kNeighbourIds[code];
    return id != "alto_do_castro" && id != "meira" && id != "xinzo" && id != "montesandeu";
}

// The adults (clear_age_min to clear_age_max) of a person's house.
std::int32_t house_adults(const World& world, const AgendaSystem& agenda, SettlementId castro, PersonId member,
                          const MountainParams& p) {
    const PersonId house = agenda.household_of(member);
    const std::span<const Person> all = world.people().all();
    std::int32_t n = 0;
    for (const PersonId id : world.people().living()) {
        const Person& person = all[id - 1];
        if (person.home != castro || agenda.household_of(id) != house) continue;
        const std::int64_t age = People::age_years(person, world.days_elapsed());
        n += age >= p.clear_age_min && age <= p.clear_age_max ? 1 : 0;
    }
    return n;
}

Run play(std::uint64_t seed, std::int32_t years, bool mountain, std::int32_t crisis_year, bool detail,
         Player player = Player::kCustom, bool wood = false, bool timed = false, bool conflicts = false) {
    Run r;
    r.seed = seed;
    FoundingOptions options;
    options.mountain = mountain;
    options.neighbours = conflicts;
    options.conflicts = conflicts;
    FoundingSetup setup = create_founding(seed, from_bce(300), GALSIM_DATA_DIR, options);
    if (!setup) {
        std::fprintf(stderr, "semilla %llu: %s\n", static_cast<unsigned long long>(seed), setup.error.c_str());
        return r;
    }
    World& world = *setup.world;
    const SettlementId castro = setup.founded;
    const MountainSystem& m = *setup.mountain;
    const AgendaData& ad = setup.agenda->data();
    const MountainParams& p = m.data().params;
    const FoodParams& fp = setup.food->data().params;
    const Activity* clear_activity = ad.find_activity("rozar");
    const auto clear_code = clear_activity != nullptr ? static_cast<std::uint8_t>(clear_activity - ad.activities.data()) : 0xFF;
    const auto code_of = [&](const char* id) {
        const Activity* a = ad.find_activity(id);
        return a != nullptr ? static_cast<std::uint8_t>(a - ad.activities.data()) : std::uint8_t{0xFF};
    };
    const std::uint8_t mind_code = code_of("cuidar");
    const std::uint8_t build_code = code_of("construir");
    const ZonesData& zd = m.zones()->data();
    std::uint8_t home_site = 0xFF;  // the castro's own mountain (MV14)
    for (std::size_t s = 0; s < zd.sites.size(); ++s) {
        if (zd.sites[s].id == "monte_del_castro") home_site = static_cast<std::uint8_t>(s);
    }
    Timer timer;
    if (timed && mountain) {
        for (std::size_t i = 0; i < world.system_count(); ++i) {
            if (world.system_name(i) == "mountain") timer.index = i;
        }
        world.set_observer(&timer);
    }
    if (mountain && wood && home_site != 0xFF) {
        OrderRequest o;
        o.day = world.days_elapsed() + 1;
        o.kind = order_kind::kZoneMark;
        o.target = castro;
        o.params = {zone_code::kWood, home_site, 0, 0};
        (void)world.submit_order(o);
    }
    const std::int32_t winter_doy = [] {
        for (std::int32_t d = 1; d < kDaysPerYear; ++d) {
            if (season_of(d) == Season::Winter && season_of(d - 1) != Season::Winter) return d;
        }
        return 0;
    }();
    std::vector<PersonId> clear_houses;
    if (mountain && player == Player::kWindy) setup.mountain->set_crew_for_test(3);
    std::int32_t windy_year = INT32_MIN;  // the window the windy player already ordered
    if (mountain) {
        for (const MountainField& f : m.fields()) {
            const double y = static_cast<double>(m.scrub_days(world, kField, f.site, f.index)) / kDaysPerYear;
            (m.zones()->data().sites[f.site].accelerates ? r.scrub_fast_years : r.scrub_years).push_back(y);
        }
    }
    std::vector<std::uint8_t> state(m.paths().size(), kOpen);
    std::vector<std::uint8_t> field_stage(m.fields().size(), kWorked);
    std::vector<std::uint16_t> months(m.paths().size(), 0);  // bit m: walked some day of month m (the last 12)
    std::array<std::int64_t, 32> covered_year{};            // MV4b: covered days of each seasonal site this year
    const std::int64_t start = world.days_elapsed();
    std::vector<std::pair<std::uint16_t, std::uint8_t>> field_last;  // MV19: (site, index) -> the last try of a field's burn
    std::int64_t milk_before = setup.food->ledger(castro) != nullptr ? setup.food->ledger(castro)->milk : 0;
    std::int64_t clear_before = m.clear_slots();
    std::int64_t work_slots = 0;
    std::int64_t year_cuts = 0;
    for (std::int32_t y = 0; y < years; ++y) {
        if (crisis_year > 0 && y == crisis_year) {
            // The crisis (test hook): one house in three dies out, whole, in
            // house order (about a third of the people; the castro loses houses).
            std::vector<std::pair<PersonId, PersonId>> here;  // (house, person)
            for (const PersonId id : world.people().living()) {
                if (world.people().all()[id - 1].home == castro) here.emplace_back(setup.agenda->household_of(id), id);
            }
            std::sort(here.begin(), here.end());
            std::size_t house = 0;
            for (std::size_t i = 0; i < here.size(); ++i) {
                if (i > 0 && here[i].first != here[i - 1].first) ++house;
                if (house % 3 == 0) (void)setup.demography->kill(world, here[i].second, death_cause::kBackground);
            }
        }
        for (std::int32_t d = 0; d < kDaysPerYear; ++d) {
            // The players' orders, for tomorrow (M1b).
            if (mountain && player != Player::kCustom) {
                const std::int32_t next_doy = date_from_days(world.config().start_year, world.days_elapsed() + 1).day_of_year;
                OrderRequest o;
                o.day = world.days_elapsed() + 1;
                o.target = castro;
                if (next_doy == 0 && home_site != 0xFF && player != Player::kWindy) {  // 1 January: the common mountain
                    o.kind = order_kind::kBurn;
                    o.params = {home_site, 0, player == Player::kNever ? kNotThisYear : kFirstGoodDay, 0};
                    (void)world.submit_order(o);
                }
                // «Mañana con viento»: the first windy day of each window, the castro's mountain «mañana».
                if (player == Player::kWindy && home_site != 0xFF && m.in_window(next_doy) &&
                    windy_year != m.window_year(world, world.days_elapsed() + 1) && setup.needs->weather_tomorrow(world).wind) {
                    windy_year = m.window_year(world, world.days_elapsed() + 1);
                    o.kind = order_kind::kBurn;
                    o.params = {home_site, 0, kTomorrow, 0};
                    (void)world.submit_order(o);
                }
                if (next_doy == winter_doy && player == Player::kNever) {  // the winter assembly: «no» to each shared 114
                    for (std::size_t s = 0; s < zd.sites.size(); ++s) {
                        if (zd.sites[s].shared_with == 0) continue;
                        o.kind = order_kind::kBurnShared;
                        o.params = {static_cast<std::int64_t>(s), 0, 0, 0};
                        if (setup.assembly->probe(world, o).reason == order_reason::kNotPossible) continue;  // not our turn
                        (void)world.submit_order(o);
                    }
                }
            }
            world.step_days(1);
            const std::int64_t today = world.days_elapsed();
            if (timer.index != SIZE_MAX) {
                bool burnt_today = false;
                for (const Event& e : world.events().between(today, today)) {
                    burnt_today = burnt_today || e.kind == event_kind::kBurn || e.kind == event_kind::kNeighbourBurn;
                }
                (burnt_today ? r.burn_day_ns : r.quiet_day_ns) += static_cast<double>(timer.last_ns);
                ++(burnt_today ? r.burn_days : r.quiet_days);
            }
            const std::span<const Person> all = world.people().all();
            for (const PersonId id : world.people().living()) {
                const Person& person = all[id - 1];
                if (person.home != castro || People::age_years(person, today) < 14) continue;
                for (std::size_t s = 0; s < 2; ++s) {
                    const SlotPlan* plan = setup.agenda->plan(id, s);
                    if (plan != nullptr && plan->activity != agenda_code::kRest) ++work_slots;
                }
            }
            if (!mountain) continue;
            const std::int32_t doy = world.date().day_of_year;
            const std::int32_t month = month_of(doy);
            // MV9, MV9b, MV14: the burns, the votes and the soil.
            const bool soil_before = r.soil_first_year > 0;
            for (const Event& e : world.events().between(today, today)) {
                if (e.kind == event_kind::kBurn && static_cast<SettlementId>(e.object) == castro) {
                    const std::uint8_t result = mountain_value::stage_of(e.value);
                    if (result == kBurnt) {
                        ++r.burns;
                        ++r.by_origin[mountain_value::origin_of(e.value) & 7U];
                        if (mountain_value::kind_of(e.value) == kPatch && mountain_value::site_of(e.value) == home_site) ++r.home_burns;
                    }
                    r.no_catch += result == kNoCatch ? 1 : 0;
                    r.no_crew += result == kNoCrew ? 1 : 0;
                    r.window_over += result == kWindowOver ? 1 : 0;
                    if (mountain_value::kind_of(e.value) == kField) {  // MV19
                        const auto key = static_cast<std::uint16_t>(mountain_value::site_of(e.value) << 8 | mountain_value::index_of(e.value));
                        auto it = std::find_if(field_last.begin(), field_last.end(), [&](const auto& x) { return x.first == key; });
                        if (result == kBurnt || result == kWindowOver) {
                            r.field_burnt += result == kBurnt ? 1 : 0;
                            r.field_left += result == kWindowOver ? 1 : 0;
                            r.field_left_crew += result == kWindowOver && it != field_last.end() && it->second == kNoCrew ? 1 : 0;
                            if (it != field_last.end()) field_last.erase(it);
                        } else if (it != field_last.end()) {
                            it->second = result;
                        } else {
                            field_last.emplace_back(key, result);
                        }
                    }
                } else if (e.kind == event_kind::kFireEscape && mountain_value::kind_of(e.value) == kPatch &&
                           mountain_value::site_of(e.value) == home_site) {
                    ++r.home_burns;  // M1c: the fire that escaped burns it as a burn (its soil too)
                } else if (e.kind == event_kind::kNeighbourBurn) {
                    ++r.neighbour;
                } else if (e.kind == event_kind::kSoilLoss && mountain_value::site_of(e.value) == home_site) {
                    const std::uint8_t lost = mountain_value::stage_of(e.value);
                    if (r.soil_first_year == 0) r.soil_first_year = y + 1;
                    if (lost >= 30 && r.soil_third_year == 0) r.soil_third_year = y + 1;
                }
            }
            if (!soil_before && r.soil_first_year > 0) r.soil_first_burns = r.home_burns;
            // M1c: the fire that escaped from today's burn (MV10-MV12), and the
            // conflicts of the cause 7 opened today (MV15).
            {
                std::int32_t crew = -1;
                std::uint8_t origin = 0;
                bool out = false, own = false, wood_hit = false;
                for (const Event& e : world.events().between(today, today)) {
                    if (e.kind == event_kind::kBurn && static_cast<SettlementId>(e.object) == castro &&
                        mountain_value::stage_of(e.value) == kBurnt) {
                        crew = mountain_value::people_of(e.value);
                        origin = mountain_value::origin_of(e.value);
                    } else if (e.kind == event_kind::kFireEscape) {
                        const std::uint8_t kind = mountain_value::kind_of(e.value);
                        ++r.nodes[std::min<std::size_t>(kind, 5)];
                        out = out || kind == kField || kind == kRoof || kind == kNeighbour;
                        own = own || kind == kPatch;
                        wood_hit = wood_hit || kind == kWood;
                        if (kind == kField && mountain_value::fire_loss(e.value) > 0) {
                            ++r.sown_hits;
                            r.sown_loss += mountain_value::fire_loss(e.value);
                        }
                    } else if (e.kind == event_kind::kConflictOpened &&
                               ((static_cast<std::uint64_t>(e.value) >> 32) & 0xFF) == conflict_code::kCauseFire) {
                        const auto from = static_cast<std::uint8_t>((static_cast<std::uint64_t>(e.value) >> 48) & 0xFF);
                        ++(from == 0 ? r.fire_a : r.fire_b);
                        if (from > 0 && neighbour_fire_forbidden(from - 1)) ++r.fire_forbidden;
                    }
                }
                if (crew >= 0) {
                    const auto c = static_cast<std::size_t>(std::min(crew, 8));
                    ++r.crew_burns[c];
                    r.crew_out[c] += out ? 1 : 0;
                    r.crew_own[c] += own ? 1 : 0;
                    r.out += out ? 1 : 0;
                    r.own += own ? 1 : 0;
                    r.wood += wood_hit ? 1 : 0;
                    if (origin == kOriginOrder) {
                        ++r.order_burns;
                        r.order_out += out ? 1 : 0;
                        if (setup.needs->weather_today(world).wind) {
                            ++r.order_windy;
                            r.order_windy_out += out ? 1 : 0;
                        }
                    }
                }
            }
            for (const AssemblyDecision& dec : setup.assembly->decisions()) {
                if (dec.day != today || dec.kind != order_kind::kBurnShared) continue;
                const bool passed = dec.outcome == assembly_outcome::kPassed || dec.outcome == assembly_outcome::kReduced;
                if (dec.order == kNoOrder) {
                    ++r.custom_votes;
                    r.custom_passed += passed ? 1 : 0;
                } else {
                    ++r.player_votes;
                    r.player_passed += passed ? 1 : 0;
                }
            }
            // MV13: a burnt patch from May to September, against the same without the burn.
            if (month >= 4 && month <= 8) {
                for (const MountainPatch& patch : m.patches()) {
                    if (patch.kind != kPatch || patch.burns[0] == MountainPatch::kNeverBurnt || today - patch.burns[0] > 240) continue;
                    const MountainParams& mp = m.data().params;
                    const Fixed base = std::max(Fixed::zero(), mp.pasture[m.patch_stage(world, patch)] -
                                                                   std::min(mp.soil_cap, mp.soil_loss * Fixed::from_int(patch.soil)));
                    if (base <= Fixed::zero()) continue;
                    r.tender_sum += m.patch_pasture(world, patch, today).to_double() / base.to_double();
                    ++r.tender_n;
                }
            }
            for (const MountainPatch& patch : m.patches()) {
                if (patch.site == home_site && patch.kind == kPatch && m.patch_stage(world, patch) == kScrub) ++r.home_scrub_days;
            }
            // P984: the houses that clear.
            for (const AgendaSystem::Clearer& c : setup.agenda->clearers()) {
                const SlotPlan* plan = setup.agenda->plan(c.person, c.slot);
                if (plan == nullptr || plan->activity != clear_code || c.path) continue;
                const PersonId house = setup.agenda->household_of(c.person);
                if (std::find(clear_houses.begin(), clear_houses.end(), house) == clear_houses.end()) clear_houses.push_back(house);
            }
            // MV18: who takes a field in stage 2-3 on 1 October, and their sowings.
            if (month == 9 && day_of_month(doy) == 1) {
                for (std::size_t i = 0; i < m.fields().size(); ++i) {
                    const MountainField& f = m.fields()[i];
                    if (f.owner == kNobody || f.taken_day != today || f.taken_stage < kGorse) continue;
                    Run::Taker t;
                    t.field = i;
                    t.taken_day = today;
                    t.two_adults = house_adults(world, *setup.agenda, castro, f.owner, p) >= 2;
                    t.owner = f.owner;
                    r.takers.push_back(t);
                }
            }
            // P987: the free adults of each taker's house in the mornings of
            // November to March (not minding anyone, not building).
            if (!r.takers.empty() && (month >= 10 || month <= 2)) {
                for (Run::Taker& t : r.takers) {
                    if (t.lost || today - t.taken_day > 200) continue;
                    const MountainField& f = m.fields()[t.field];
                    if (f.owner == kNobody || f.taken_day != t.taken_day) continue;
                    const PersonId house = setup.agenda->household_of(f.owner);
                    std::int64_t free_today = 0;
                    for (const PersonId id : world.people().living()) {
                        const Person& person = world.people().all()[id - 1];
                        if (person.home != castro || setup.agenda->household_of(id) != house) continue;
                        const std::int64_t age = People::age_years(person, today);
                        if (age < p.clear_age_min || age > p.clear_age_max) continue;
                        const SlotPlan* plan = setup.agenda->plan(id, agenda_code::kMorning);
                        if (plan != nullptr && plan->activity != mind_code && plan->activity != build_code) ++free_today;
                    }
                    t.free_mornings += free_today;
                    t.two_free += free_today >= 2 ? 1 : 0;
                    ++t.mornings;
                }
            }
            if (!r.takers.empty()) {
                const bool winter = doy == fp.day_sow_winter;
                const bool spring_eve = doy + 1 == fp.day_sow_beans || doy + 1 == fp.day_sow_millets;
                if (winter || spring_eve) {
                    std::vector<HouseFood> houses;
                    double reference = 0;  // per person, the houses without a field to clear
                    if (winter) {
                        houses = setup.food->houses(world, castro);
                        for (const HouseFood& h : houses) {
                            if (h.members.empty() || m.field_open_share(castro, h.members) < Fixed::one()) continue;
                            const auto area = static_cast<double>(h.area_m2[food_code::kSpelt] + h.area_m2[food_code::kBarley]);
                            reference = std::max(reference, area / static_cast<double>(h.members.size()));
                        }
                    }
                    for (Run::Taker& t : r.takers) {
                        const MountainField& f = m.fields()[t.field];
                        if (t.lost) continue;
                        if (f.owner == kNobody || f.taken_day != t.taken_day) {
                            if (t.spring > 1.5) t.lost = true;
                            continue;
                        }
                        const std::array<PersonId, 1> owner{f.owner};
                        if (spring_eve && t.winter >= 0 && today - t.taken_day <= kDaysPerYear) t.spring = std::min(t.spring, m.field_open_share(castro, owner).to_double());
                        if (!winter || t.winter >= 0 || today - t.taken_day > kDaysPerYear) continue;
                        for (const HouseFood& h : houses) {
                            if (std::find(h.members.begin(), h.members.end(), f.owner) == h.members.end()) continue;
                            const auto area = static_cast<double>(h.area_m2[food_code::kSpelt] + h.area_m2[food_code::kBarley]);
                            t.winter = reference > 0 ? area / static_cast<double>(h.members.size()) / reference : 0.0;
                        }
                    }
                }
            }
            // MV3, MV4 and MV4b: the paths, by the months walked of the last 12.
            if (day_of_month(doy) == 1) {
                for (std::uint16_t& mask : months) mask = static_cast<std::uint16_t>(mask & ~(1U << month));
            }
            // P1007: the crew of a burn walks its site's path, but a site walked
            // only to burn it is not a seasonal use (MV4b): those days do not count.
            std::uint32_t burn_walk = 0;
            for (const Event& e : world.events().between(today, today)) {
                if (e.kind == event_kind::kBurn && static_cast<SettlementId>(e.object) == castro && mountain_value::people_of(e.value) > 0 &&
                    mountain_value::site_of(e.value) < 32) {
                    burn_walk |= 1U << mountain_value::site_of(e.value);
                }
            }
            for (std::size_t i = 0; i < m.paths().size(); ++i) {
                const std::uint8_t site = m.paths()[i].site;
                if (site < 32 && ((burn_walk >> site) & 1U) != 0) continue;
                if (m.paths()[i].last_walked == today) months[i] = static_cast<std::uint16_t>(months[i] | (1U << month));
            }
            for (std::size_t i = 0; i < m.paths().size(); ++i) {
                const MountainPath& path = m.paths()[i];
                const std::uint8_t now = m.path_state(path, today);
                if (now != state[i] && (now == kCovered || now == kClosed)) {
                    ++r.path_changes;
                    const std::int64_t idle = today - path.last_walked;
                    std::int64_t want = now == kCovered ? p.path_covered_days : p.path_closed_days;
                    if (now == kClosed && ad.places[m.zones()->data().sites[path.site].place].id == "bosque") {
                        want = (Fixed::from_int(static_cast<std::int32_t>(want)) * p.path_wood_factor).floor_int();
                    }
                    if (idle == want) ++r.path_exact;
                }
                state[i] = now;
                const int walked = std::popcount(static_cast<unsigned>(months[i]));
                if (walked >= 3 && path.site < 32) {
                    ++r.used_days;
                    if (now >= kCovered) {
                        ++r.used_bad;
                        ++r.bad_by_site[path.site];
                    }
                } else if (walked >= 1 && path.site < 32) {
                    ++r.season_days;
                    if (now == kCovered) {
                        ++r.season_covered;
                        ++covered_year[path.site];
                    }
                    if (now == kClosed) ++r.season_closed;
                }
            }
            // MV5: the braked patches.
            for (const MountainPatch& patch : m.patches()) {
                if (patch.kind != kPatch || m.sites()[patch.site].brake == kNoBrake) continue;
                ++r.braked_days;
                if (m.patch_stage(world, patch) == kScrub) ++r.braked_scrub;
            }
            // MV1: free fields that reach closed scrub.
            for (std::size_t i = 0; i < m.fields().size(); ++i) {
                const MountainField& f = m.fields()[i];
                const std::uint8_t st = m.field_stage(world, f);
                if (st == kScrub && field_stage[i] != kScrub && f.owner == kNobody) {
                    ++r.scrub_seen;
                    if (f.days == m.scrub_days(world, kField, f.site, f.index)) ++r.scrub_exact;
                }
                field_stage[i] = st;
            }
            r.pasture_mean += m.pasture_factor(castro).to_double();
            ++r.pasture_n;
            // MV20: the shared patches in closed scrub.
            if ((d == kDaysPerYear - 1 && y == 2) || y >= 9) {
                std::int64_t shared = 0, scrub = 0;
                for (const MountainPatch& patch : m.patches()) {
                    if (patch.kind != kPatch || zd.sites[patch.site].shared_with == 0) continue;
                    ++shared;
                    scrub += m.patch_stage(world, patch) == kScrub ? 1 : 0;
                }
                const double share = shared > 0 ? static_cast<double>(scrub) / static_cast<double>(shared) : 0.0;
                if (d == kDaysPerYear - 1 && y == 2) r.shared_scrub_3 = share;
                if (y >= 9) {
                    r.shared_scrub_late += share;
                    ++r.shared_scrub_late_n;
                }
            }
            // CM1: a day the mountain cuts the time (one definition with the text).
            std::array<bool, 5> why{};
            for (const Event& e : world.events().between(today, today)) why[MountainSystem::cut_of(e)] = true;
            if (why[kCutEscape] || why[kCutSoil] || why[kCutWind] || why[kCutLate]) ++year_cuts;
            for (std::size_t k = 1; k < why.size(); ++k) r.cut_kinds[k] += why[k] ? 1 : 0;
        }
        for (std::size_t s = 0; s < covered_year.size(); ++s) {
            if (covered_year[s] > r.season_worst) {
                r.season_worst = covered_year[s];
                r.season_worst_year = y + 1;
                r.season_worst_site = static_cast<std::int32_t>(s);
            }
        }
        covered_year.fill(0);
        if (mountain) r.cuts.push_back(year_cuts);
        year_cuts = 0;
        const std::int64_t milk_now = setup.food->ledger(castro) != nullptr ? setup.food->ledger(castro)->milk : 0;
        r.milk.push_back(milk_now - milk_before);
        milk_before = milk_now;
        const std::int64_t cleared = m.clear_slots() - clear_before;
        r.clear_share.push_back(work_slots > 0 ? static_cast<double>(cleared) / static_cast<double>(work_slots) : 0.0);
        clear_before = m.clear_slots();
        work_slots = 0;
        if (detail && !mountain) std::printf("  año %2d: leche %8lld kcal\n", y + 1, static_cast<long long>(r.milk.back()));
        if (detail && mountain) {
            std::int64_t owned = 0;
            std::int64_t to_clear = 0;
            for (const MountainField& f : m.fields()) {
                owned += f.owner != kNobody ? 1 : 0;
                to_clear += f.need > Fixed::zero() ? 1 : 0;
            }
            // The castro's own mountain (the default pasture): load and stage.
            const std::uint8_t home = m.zones()->default_site(m.zones()->data().sites[0].place, zone_code::kPasture);
            std::uint8_t pasture_site = 0xFF;
            for (std::size_t s = 0; s < m.sites().size(); ++s) {
                if (m.zones()->data().sites[s].id == "monte_del_castro") pasture_site = static_cast<std::uint8_t>(s);
            }
            (void)home;
            std::uint8_t st = 0;
            for (const MountainPatch& patch : m.patches()) {
                if (patch.site == pasture_site) st = m.patch_stage(world, patch);
            }
            const MountainSite* ms = pasture_site < m.sites().size() ? &m.sites()[pasture_site] : nullptr;
            const HerdView hv = setup.food->herd_view(world, castro);
            std::printf("  año %2d: leche %8lld kcal · pasto %.2f · monte del castro etapa %d, carga %.2f, cabras %.3f "
                        "(vacas %.0f, ovejas %.0f, cabras %.0f) · campos con casa %lld, por rozar %lld · rozar %.2f %% del trabajo\n",
                        y + 1, static_cast<long long>(r.milk.back()), m.pasture_factor(castro).to_double(), st,
                        ms ? ms->load.to_double() : 0.0, ms ? ms->goats.to_double() : 0.0, hv.heads[0].to_double(),
                        hv.heads[1].to_double(), hv.heads[2].to_double(), static_cast<long long>(owned),
                        static_cast<long long>(to_clear), 100.0 * r.clear_share.back());
        }
    }
    if (mountain) {
        const std::int64_t today = world.days_elapsed();
        for (const MountainField& f : m.fields()) r.field_closed = r.field_closed || m.field_stage(world, f) == kScrub;
        for (const MountainPath& path : m.paths()) r.path_closed = r.path_closed || m.path_state(path, today) >= kCovered;
    }
    r.clear_houses = static_cast<std::int64_t>(clear_houses.size());
    // P987: 2 free adults (not minding anyone, not building) in 3 of each 4
    // mornings of November to March.
    for (Run::Taker& t : r.takers) t.two_adults = t.mornings > 0 && t.two_free * 4 >= t.mornings * 3;
    world.set_observer(nullptr);
    for (const PersonId id : world.people().living()) r.living_end += world.people().all()[id - 1].home == castro ? 1 : 0;
    (void)start;
    r.ok = true;
    return r;
}

struct Totals {
    std::vector<double> scrub_years;
    std::vector<double> scrub_fast_years;
    std::int64_t scrub_seen = 0;
    std::int64_t scrub_exact = 0;
    std::int64_t path_changes = 0;
    std::int64_t path_exact = 0;
    std::int64_t used_days = 0;
    std::int64_t used_bad = 0;
    std::array<std::int64_t, 32> bad_by_site{};
    std::int64_t season_days = 0;
    std::int64_t season_covered = 0;
    std::int64_t season_closed = 0;
    std::int64_t season_worst = 0;
    std::uint64_t season_worst_seed = 0;
    std::int32_t season_worst_year = 0;
    std::int32_t season_worst_site = -1;
    std::int64_t clear_houses = 0;
    std::int64_t clear_houses_max = 0;
    // MV18
    std::int64_t takers = 0;
    std::int64_t winter_equal = 0;
    double winter_low = 99;
    std::int64_t two_adults = 0;
    std::int64_t spring_ok = 0;
    double spring_low = 99;
    std::int64_t rest = 0;
    double rest_spring = 0;
    std::int64_t lost = 0;
    std::string spring_short;  // the first cases below 95 % (seed and field, for --detalle)
    std::int64_t braked_days = 0;
    std::int64_t braked_scrub = 0;
    double clear_max = 0;
    double clear_sum = 0;
    std::int64_t clear_n = 0;
    std::vector<double> milk_ratio;  // by run and year, with / without
    double pasture_sum = 0;
    std::int64_t pasture_n = 0;
    std::int64_t runs = 0;
    std::int64_t crisis_ok = 0;
    // M1b
    std::int64_t burns = 0;
    std::array<std::int64_t, 8> by_origin{};
    std::int64_t no_catch = 0, no_crew = 0, window_over = 0, neighbour = 0;
    std::int64_t years = 0;
    std::int64_t custom_votes = 0, custom_passed = 0, player_votes = 0, player_passed = 0;
    double tender_sum = 0;
    std::int64_t tender_n = 0;
    std::int64_t home_scrub_days = 0;
    std::int64_t soil_runs = 0;           // runs with some soil loss on the castro's mountain
    std::int32_t soil_first_max = 0;      // the latest first loss (0 = some run without)
    std::int32_t soil_third_max = 0;
    std::int64_t soil_first_missing = 0, soil_third_missing = 0;
    std::int64_t soil_at_third = 0;       // runs whose first loss came with the third burn (the rule)
    std::array<std::int64_t, 12> soil_first_years{};  // by year of the first loss
    std::int64_t home_burns = 0;
    double burn_day_ns = 0, quiet_day_ns = 0;
    std::int64_t burn_days = 0, quiet_days = 0;
    // M1c
    std::array<std::int64_t, 9> crew_burns{}, crew_out{}, crew_own{};
    std::int64_t out = 0, own = 0, wood = 0;
    std::array<std::int64_t, 6> nodes{};
    std::int64_t order_burns = 0, order_out = 0, order_windy = 0, order_windy_out = 0;
    std::int64_t sown_hits = 0, sown_loss = 0;
    std::int64_t fire_a = 0, fire_b = 0, fire_forbidden = 0;
    std::int64_t out_max = 0;  // the most burns escaping out in one run
    std::int64_t field_burnt = 0, field_left = 0, field_left_crew = 0;  // MV19
    double scrub3_sum = 0, scrub3_max = 0, late_sum = 0;  // MV20
    std::int64_t scrub3_n = 0, late_n = 0;
    std::int64_t cut_sum = 0, cut_years = 0, cut_max = 0;  // CM1
    std::array<std::int64_t, 5> cut_kinds{};                // CM1, by motive (P1024)
};

void add(Totals& t, const Run& with, const Run* without) {
    ++t.runs;
    t.burns += with.burns;
    for (std::size_t k = 0; k < t.by_origin.size(); ++k) t.by_origin[k] += with.by_origin[k];
    t.no_catch += with.no_catch;
    t.no_crew += with.no_crew;
    t.window_over += with.window_over;
    t.neighbour += with.neighbour;
    t.years += static_cast<std::int64_t>(with.milk.size());
    t.custom_votes += with.custom_votes;
    t.custom_passed += with.custom_passed;
    t.player_votes += with.player_votes;
    t.player_passed += with.player_passed;
    t.tender_sum += with.tender_sum;
    t.tender_n += with.tender_n;
    t.home_scrub_days += with.home_scrub_days;
    t.soil_runs += with.soil_first_year > 0 ? 1 : 0;
    t.soil_first_missing += with.soil_first_year == 0 ? 1 : 0;
    t.soil_third_missing += with.soil_third_year == 0 ? 1 : 0;
    t.soil_first_max = std::max(t.soil_first_max, with.soil_first_year);
    t.soil_third_max = std::max(t.soil_third_max, with.soil_third_year);
    t.soil_at_third += with.soil_first_burns == 3 ? 1 : 0;
    if (with.soil_first_year > 0) ++t.soil_first_years[static_cast<std::size_t>(std::min(with.soil_first_year, 11))];
    t.home_burns += with.home_burns;
    t.burn_day_ns += with.burn_day_ns;
    t.quiet_day_ns += with.quiet_day_ns;
    t.burn_days += with.burn_days;
    t.quiet_days += with.quiet_days;
    for (std::size_t k = 0; k < t.crew_burns.size(); ++k) {
        t.crew_burns[k] += with.crew_burns[k];
        t.crew_out[k] += with.crew_out[k];
        t.crew_own[k] += with.crew_own[k];
    }
    t.out += with.out;
    t.own += with.own;
    t.wood += with.wood;
    t.out_max = std::max(t.out_max, with.out);
    for (std::size_t k = 0; k < t.nodes.size(); ++k) t.nodes[k] += with.nodes[k];
    t.order_burns += with.order_burns;
    t.order_out += with.order_out;
    t.order_windy += with.order_windy;
    t.order_windy_out += with.order_windy_out;
    t.sown_hits += with.sown_hits;
    t.sown_loss += with.sown_loss;
    t.fire_a += with.fire_a;
    t.fire_b += with.fire_b;
    t.fire_forbidden += with.fire_forbidden;
    t.field_burnt += with.field_burnt;
    t.field_left += with.field_left;
    t.field_left_crew += with.field_left_crew;
    if (with.shared_scrub_3 >= 0) {
        t.scrub3_sum += with.shared_scrub_3;
        t.scrub3_max = std::max(t.scrub3_max, with.shared_scrub_3);
        ++t.scrub3_n;
    }
    t.late_sum += with.shared_scrub_late;
    t.late_n += with.shared_scrub_late_n;
    for (const std::int64_t c : with.cuts) {
        t.cut_sum += c;
        ++t.cut_years;
        t.cut_max = std::max(t.cut_max, c);
    }
    for (std::size_t k = 0; k < t.cut_kinds.size(); ++k) t.cut_kinds[k] += with.cut_kinds[k];
    t.scrub_years.insert(t.scrub_years.end(), with.scrub_years.begin(), with.scrub_years.end());
    t.scrub_fast_years.insert(t.scrub_fast_years.end(), with.scrub_fast_years.begin(), with.scrub_fast_years.end());
    t.scrub_seen += with.scrub_seen;
    t.scrub_exact += with.scrub_exact;
    t.path_changes += with.path_changes;
    t.path_exact += with.path_exact;
    t.used_days += with.used_days;
    t.used_bad += with.used_bad;
    for (std::size_t s = 0; s < 32; ++s) t.bad_by_site[s] += with.bad_by_site[s];
    t.season_days += with.season_days;
    t.season_covered += with.season_covered;
    t.season_closed += with.season_closed;
    if (with.season_worst > t.season_worst) {
        t.season_worst = with.season_worst;
        t.season_worst_seed = with.seed;
        t.season_worst_year = with.season_worst_year;
        t.season_worst_site = with.season_worst_site;
    }
    t.clear_houses += with.clear_houses;
    t.clear_houses_max = std::max(t.clear_houses_max, with.clear_houses);
    for (const Run::Taker& k : with.takers) {
        if (k.winter < 0) continue;  // taken after this year's winter sowing could be read (the end of the run)
        ++t.takers;
        // Equal but for the rounding of the seed (a few m² a house).
        if (k.winter >= 0.995 && k.winter <= 1.005) ++t.winter_equal;
        t.winter_low = std::min(t.winter_low, k.winter);
        if (k.lost || k.spring > 1.5) {
            t.lost += k.lost ? 1 : 0;
            continue;
        }
        if (k.two_adults) {
            if (k.spring < 0.95 && t.spring_short.size() < 400) {
                t.spring_short += " semilla " + std::to_string(with.seed) + " campo " + std::to_string(k.field) + " día " + std::to_string(k.taken_day) + " (" +
                                  std::to_string(static_cast<int>(100.0 * k.spring)) + " %);";
            }
            ++t.two_adults;
            t.spring_ok += k.spring >= 0.95 ? 1 : 0;
            t.spring_low = std::min(t.spring_low, k.spring);
        } else {
            ++t.rest;
            t.rest_spring += k.spring;
        }
    }
    t.braked_days += with.braked_days;
    t.braked_scrub += with.braked_scrub;
    for (const double c : with.clear_share) {
        t.clear_max = std::max(t.clear_max, c);
        t.clear_sum += c;
        ++t.clear_n;
    }
    if (without != nullptr) {
        for (std::size_t y = 0; y < with.milk.size() && y < without->milk.size(); ++y) {
            if (without->milk[y] > 0) t.milk_ratio.push_back(static_cast<double>(with.milk[y]) / static_cast<double>(without->milk[y]));
        }
    }
    t.pasture_sum += with.pasture_mean;
    t.pasture_n += with.pasture_n;
    t.crisis_ok += with.field_closed && with.path_closed ? 1 : 0;
}

bool verdict(const char* id, bool ok, const char* what) {
    std::printf("  %-5s %-9s %s\n", id, ok ? "cumple" : "NO CUMPLE", what);
    return ok;
}

}  // namespace

int main(int argc, char** argv) {
    std::int32_t seeds = 100;
    std::int32_t years = 10;
    std::int32_t long_seeds = 20;
    std::int32_t long_years = 50;
    std::int32_t crisis_seeds = 100;
    std::string only;
    std::optional<std::uint64_t> detail;
    bool check = false;
    for (int i = 1; i < argc; ++i) {
        const std::string_view a = argv[i];
        const auto next = [&]() -> const char* { return i + 1 < argc ? argv[++i] : "0"; };
        if (a == "--semillas") seeds = std::atoi(next());
        else if (a == "--anios") years = std::atoi(next());
        else if (a == "--largas") long_seeds = std::atoi(next());
        else if (a == "--anios-largas") long_years = std::atoi(next());
        else if (a == "--crisis-semillas") crisis_seeds = std::atoi(next());
        else if (a == "--solo") only = next();
        else if (a == "--detalle") detail = std::strtoull(next(), nullptr, 10);
        else if (a == "--comprobar") check = true;
        else {
            std::fprintf(stderr,
                         "uso: galsim_monte_criteria [--semillas N] [--anios Y] [--largas M] [--anios-largas Y] "
                         "[--crisis-semillas N] [--solo corta|larga|crisis|nunca|cada|lena|viento|fuego] [--detalle SEMILLA] [--comprobar]\n");
            return 2;
        }
    }
    if (detail) {
        std::printf("Semilla %llu, %d años, con el monte:\n", static_cast<unsigned long long>(*detail), years);
        (void)play(*detail, years, true, 0, true, only == "viento" ? Player::kWindy : Player::kCustom);
        std::printf("Sin el monte:\n");
        (void)play(*detail, years, false, 0, true);
        return 0;
    }
    bool all_ok = true;
    const auto tanda = [&](const char* name, std::int32_t n, std::int32_t y) {
        Totals t;
        std::printf("Tanda %s: %d semillas x %d años (con y sin el monte)\n", name, n, y);
        for (std::int32_t s = 1; s <= n; ++s) {
            const Run with = play(static_cast<std::uint64_t>(s), y, true, 0, false, Player::kCustom, false, true);
            const Run without = play(static_cast<std::uint64_t>(s), y, false, 0, false);
            if (!with.ok || !without.ok) continue;
            add(t, with, &without);
        }
        return t;
    };
    const auto report = [&](const char* name, const Totals& t) {
        char line[240];
        std::printf("Resultados de la tanda %s (%lld partidas):\n", name, static_cast<long long>(t.runs));
        const auto stats = [](const std::vector<double>& v, double& mean, double& lo, double& hi) {
            mean = 0;
            lo = 99;
            hi = 0;
            for (const double x : v) {
                mean += x;
                lo = std::min(lo, x);
                hi = std::max(hi, x);
            }
            if (!v.empty()) mean /= static_cast<double>(v.size());
        };
        double mean = 0, lo = 0, hi = 0, fmean = 0, flo = 0, fhi = 0;
        stats(t.scrub_years, mean, lo, hi);
        stats(t.scrub_fast_years, fmean, flo, fhi);
        std::snprintf(line, sizeof line,
                      "años hasta matorral cerrado sin trabajo: %.1f de media (%.1f a %.1f; %zu campos); en la vega, "
                      "que acelera (x0,8), %.1f (%.1f a %.1f); campos libres que llegan: %lld, el día exacto %lld",
                      mean, lo, hi, t.scrub_years.size(), fmean, flo, fhi, static_cast<long long>(t.scrub_seen),
                      static_cast<long long>(t.scrub_exact));
        all_ok &= verdict("MV1", lo >= 4.0 && hi <= 8.0 && mean >= 5.5 && mean <= 6.5 && flo >= 3.2 && fhi <= 6.4 &&
                                     t.scrub_seen == t.scrub_exact,
                          line);
        std::snprintf(line, sizeof line, "sendas que se tapan o se cierran: %lld, el día exacto %lld",
                      static_cast<long long>(t.path_changes), static_cast<long long>(t.path_exact));
        all_ok &= verdict("MV3", t.path_changes == t.path_exact, line);
        std::string bad;
        for (std::size_t s = 0; s < 32; ++s) {
            if (t.bad_by_site[s] > 0) bad += " sitio " + std::to_string(s) + ": " + std::to_string(t.bad_by_site[s]) + " días;";
        }
        std::snprintf(line, sizeof line, "sendas de los sitios usados abiertas o estrechas: %.2f %% de %lld días%s%s",
                      t.used_days > 0 ? 100.0 * static_cast<double>(t.used_days - t.used_bad) / static_cast<double>(t.used_days) : 100.0,
                      static_cast<long long>(t.used_days), bad.empty() ? "" : " ·", bad.c_str());
        all_ok &= verdict("MV4", t.used_bad == 0, line);
        std::string worst = "ninguno";
        if (t.season_worst_site >= 0) {
            worst = std::to_string(t.season_worst) + " días (semilla " + std::to_string(t.season_worst_seed) + ", año " +
                    std::to_string(t.season_worst_year) + ", sitio " + std::to_string(t.season_worst_site) + ")";
        }
        std::snprintf(line, sizeof line,
                      "sendas de temporada (1-2 meses pisados de 12): %lld días, tapadas %lld, cerradas %lld; "
                      "el peor año, %s (tope 45)",
                      static_cast<long long>(t.season_days), static_cast<long long>(t.season_covered),
                      static_cast<long long>(t.season_closed), worst.c_str());
        all_ok &= verdict("MV4b", t.season_worst <= 45 && t.season_closed == 0, line);
        std::snprintf(line, sizeof line, "trozos con carga de freno en matorral cerrado: %lld de %lld días",
                      static_cast<long long>(t.braked_scrub), static_cast<long long>(t.braked_days));
        all_ok &= verdict("MV5", t.braked_scrub == 0, line);
        const double clear_mean = t.clear_n > 0 ? t.clear_sum / static_cast<double>(t.clear_n) : 0;
        std::snprintf(line, sizeof line, "rozar, parte del trabajo del año: media %.2f %%, el peor año %.2f %%", 100.0 * clear_mean,
                      100.0 * t.clear_max);
        all_ok &= verdict("MV7", t.clear_max < 0.03 && clear_mean < 0.01, line);
        std::printf("  P984  casas que rozan por partida: %.2f de media, como mucho %lld (sin objetivo)\n",
                    t.runs > 0 ? static_cast<double>(t.clear_houses) / static_cast<double>(t.runs) : 0.0,
                    static_cast<long long>(t.clear_houses_max));
        double milk_mean = 0;
        double milk_low = 99;
        for (const double v : t.milk_ratio) {
            milk_mean += v;
            milk_low = std::min(milk_low, v);
        }
        if (!t.milk_ratio.empty()) milk_mean /= static_cast<double>(t.milk_ratio.size());
        std::snprintf(line, sizeof line, "leche con el monte frente a sin él: media %.1f %%, el peor año %.1f %% (pasto medio %.2f)",
                      100.0 * milk_mean, t.milk_ratio.empty() ? 0.0 : 100.0 * milk_low,
                      t.pasture_n > 0 ? t.pasture_sum / static_cast<double>(t.pasture_n) : 1.0);
        all_ok &= verdict("MV17", milk_mean >= 0.85 && milk_low >= 0.70, line);
        // ---- M1b, the burn
        const double per_year = t.years > 0 ? static_cast<double>(t.burns) / static_cast<double>(t.years) : 0.0;
        std::snprintf(line, sizeof line,
                      "quemas al año de vuestro castro: %.2f (orden 720 %lld, asamblea 114 %lld, costumbre del monte del "
                      "castro %lld, casas %lld, orden 721 %lld; no prendió %lld, sin gente %lld, ventana sin día bueno %lld; "
                      "del castro viejo %lld)",
                      per_year, static_cast<long long>(t.by_origin[kOriginOrder]), static_cast<long long>(t.by_origin[kOriginAssembly]),
                      static_cast<long long>(t.by_origin[kOriginCustom]), static_cast<long long>(t.by_origin[kOriginHouse]),
                      static_cast<long long>(t.by_origin[kOriginAsked]), static_cast<long long>(t.no_catch),
                      static_cast<long long>(t.no_crew), static_cast<long long>(t.window_over), static_cast<long long>(t.neighbour));
        all_ok &= verdict("MV9", per_year >= 0.5 && per_year <= 2.0, line);
        std::snprintf(line, sizeof line, "la 114 de vuestro turno, con la costumbre: aprobada en %lld de %lld turnos (%.1f %%; objetivo >= 90 %%)",
                      static_cast<long long>(t.custom_passed), static_cast<long long>(t.custom_votes),
                      t.custom_votes > 0 ? 100.0 * static_cast<double>(t.custom_passed) / static_cast<double>(t.custom_votes) : 0.0);
        all_ok &= verdict("MV9b", t.custom_votes > 0 && t.custom_passed * 10 >= t.custom_votes * 9, line);
        const double tender = t.tender_n > 0 ? t.tender_sum / static_cast<double>(t.tender_n) - 1.0 : 0.0;
        std::snprintf(line, sizeof line, "pasto de un trozo quemado de mayo a septiembre frente al mismo sin quemar: %+.1f %% (%lld trozo-días)",
                      100.0 * tender, static_cast<long long>(t.tender_n));
        all_ok &= verdict("MV13", t.tender_n > 0 && tender >= 0.30 && tender <= 0.60, line);
        std::snprintf(line, sizeof line,
                      "monte del castro con la costumbre: %lld días en matorral cerrado, %lld partidas con suelo perdido; %lld quemas en %lld partidas "
                      "(con el fuego que le llega)",
                      static_cast<long long>(t.home_scrub_days), static_cast<long long>(t.soil_runs),
                      static_cast<long long>(t.home_burns), static_cast<long long>(t.runs));
        all_ok &= verdict("MV14", t.home_scrub_days == 0 && t.soil_runs == 0, line);
        if (t.burn_days > 0 && t.quiet_days > 0) {
            const double burn_ns = t.burn_day_ns / static_cast<double>(t.burn_days);
            const double quiet_ns = t.quiet_day_ns / static_cast<double>(t.quiet_days);
            std::snprintf(line, sizeof line,
                          "el monte, un día sin quema %.0f ns; un día de quema %.0f ns: la quema añade %.2f µs (%lld días de quema; "
                          "medir en release)",
                          quiet_ns, burn_ns, (burn_ns - quiet_ns) / 1000.0, static_cast<long long>(t.burn_days));
            all_ok &= verdict("MV16", burn_ns - quiet_ns <= 2000.0, line);
        }
        // ---- M1c, the fire that escapes
        const double burns = static_cast<double>(std::max<std::int64_t>(1, t.burns));
        std::snprintf(line, sizeof line,
                      "quemas cuyo fuego llegó a lo que no es vuestro monte (campos, tejados, vecinos): %lld de %lld (%.1f %%); "
                      "%.2f por partida (como mucho %lld)",
                      static_cast<long long>(t.out), static_cast<long long>(t.burns), 100.0 * static_cast<double>(t.out) / burns,
                      t.runs > 0 ? static_cast<double>(t.out) / static_cast<double>(t.runs) : 0.0, static_cast<long long>(t.out_max));
        // P866: below 1 % is accepted (§10.10), only above 8 % fails.
        all_ok &= verdict("MV10", t.burns > 0 && static_cast<double>(t.out) <= 0.08 * burns, line);
        std::snprintf(line, sizeof line, "quemas cuyo fuego pasó a otro trozo vuestro: %lld (%.1f %%); al bosque: %lld (%.1f %%)",
                      static_cast<long long>(t.own), 100.0 * static_cast<double>(t.own) / burns, static_cast<long long>(t.wood),
                      100.0 * static_cast<double>(t.wood) / burns);
        all_ok &= verdict("MV10b", t.burns > 0 && static_cast<double>(t.own) >= 0.03 * burns && static_cast<double>(t.own) <= 0.15 * burns,
                          line);
        std::snprintf(line, sizeof line,
                      "tejados quemados: %lld en %lld quemas (tope 1 cada 500 quemas del castro); del monte del castro, %lld quemas",
                      static_cast<long long>(t.nodes[kRoof]), static_cast<long long>(t.burns), static_cast<long long>(t.home_burns));
        all_ok &= verdict("MV12", t.nodes[kRoof] * 500 <= std::max<std::int64_t>(t.burns, 500), line);
        std::string crew_line;
        for (std::size_t k = 0; k < t.crew_burns.size(); ++k) {
            if (t.crew_burns[k] == 0) continue;
            char part[120];
            std::snprintf(part, sizeof part, " %zu%s: %lld quemas, fuera %.1f %%, a lo vuestro %.1f %%;", k, k == 8 ? "+" : "",
                          static_cast<long long>(t.crew_burns[k]),
                          100.0 * static_cast<double>(t.crew_out[k]) / static_cast<double>(t.crew_burns[k]),
                          100.0 * static_cast<double>(t.crew_own[k]) / static_cast<double>(t.crew_burns[k]));
            crew_line += part;
        }
        std::printf("  P990  el fuego por la gente de la quema (por la tarde):%s\n", crew_line.c_str());
        // ---- QA 1 (P1011, P1004, P1005)
        if (t.scrub3_n > 0) {
            const double at3 = t.scrub3_sum / static_cast<double>(t.scrub3_n);
            const double late = t.late_n > 0 ? t.late_sum / static_cast<double>(t.late_n) : -1.0;
            char late_text[64] = "";
            if (late >= 0) std::snprintf(late_text, sizeof late_text, "; años 10-50, %.1f %% (10-50 %%)", 100.0 * late);
            std::snprintf(line, sizeof line,
                          "trozos compartidos en matorral cerrado: a los 3 años %.1f %% de media (la peor partida %.1f %%; tope 50 %%)%s",
                          100.0 * at3, 100.0 * t.scrub3_max, late_text);
            all_ok &= verdict("MV20", at3 <= 0.50 && (late < 0 || (late >= 0.10 && late <= 0.50)), line);
        }
        if (t.cut_years > 0) {
            const double mean_cuts = static_cast<double>(t.cut_sum) / static_cast<double>(t.cut_years);
            std::snprintf(line, sizeof line, "cortes del tiempo por el monte en El común con la costumbre: %.2f al año de media, el peor año %lld (0,3-3; tope 5)",
                          mean_cuts, static_cast<long long>(t.cut_max));
            all_ok &= verdict("CM1", mean_cuts >= 0.3 && mean_cuts <= 3.0 && t.cut_max <= 5, line);
            // P1024: the motives, shown without a verdict (a day may cut for more than one).
            const auto cut_rate = [&](std::uint8_t k) { return static_cast<double>(t.cut_kinds[k]) / static_cast<double>(t.cut_years); };
            std::printf("        CM1 por motivo (días al año, sin veredicto): viento %.2f, siete días %.2f, escape %.2f, suelo %.2f\n",
                        cut_rate(kCutWind), cut_rate(kCutLate), cut_rate(kCutEscape), cut_rate(kCutSoil));
        }
        std::printf("        nodos alcanzados: trozos %lld, bosque %lld, campos %lld (con siembra %lld, pérdida media %.0f por mil), "
                    "tejados %lld, vecinos %lld\n",
                    static_cast<long long>(t.nodes[kPatch]), static_cast<long long>(t.nodes[kWood]),
                    static_cast<long long>(t.nodes[kField]), static_cast<long long>(t.sown_hits),
                    t.sown_hits > 0 ? static_cast<double>(t.sown_loss) / static_cast<double>(t.sown_hits) : 0.0,
                    static_cast<long long>(t.nodes[kRoof]), static_cast<long long>(t.nodes[kNeighbour]));
    };
    // M1b: the other players and the wood on the castro's mountain.
    const auto played = [&](const char* name, std::int32_t n, std::int32_t y, Player player, bool wood) {
        Totals t;
        std::printf("Tanda %s: %d semillas x %d años\n", name, n, y);
        for (std::int32_t s = 1; s <= n; ++s) {
            const Run with = play(static_cast<std::uint64_t>(s), y, true, 0, false, player, wood);
            if (with.ok) add(t, with, nullptr);
        }
        return t;
    };
    if (only.empty() || only == "corta") report("corta", tanda("corta", seeds, years));
    if (only.empty() || only == "larga") report("larga", tanda("larga", long_seeds, long_years));
    if (only.empty() || only == "nunca") {
        const Totals t = played("nunca (720 «no quemar» y «no» a la 114)", seeds, years, Player::kNever, false);
        char line[300];
        std::snprintf(line, sizeof line,
                      "el «no» del jugador a la 114 sale en %lld de %lld turnos (%.1f %%); la 114 de la costumbre, sin tu «no», en "
                      "%lld de %lld; quemas al año %.2f (casas %lld)",
                      static_cast<long long>(t.player_passed), static_cast<long long>(t.player_votes),
                      t.player_votes > 0 ? 100.0 * static_cast<double>(t.player_passed) / static_cast<double>(t.player_votes) : 0.0,
                      static_cast<long long>(t.custom_passed), static_cast<long long>(t.custom_votes),
                      t.years > 0 ? static_cast<double>(t.burns) / static_cast<double>(t.years) : 0.0,
                      static_cast<long long>(t.by_origin[kOriginHouse]));
        std::printf("  MV9b  %-9s %s\n", "(informa)", line);
    }
    if (only.empty() || only == "cada") {
        const Totals t = played("cada año (720 en el monte del castro)", long_seeds, long_years, Player::kEveryYear, false);
        char line[400];
        std::string years_text;
        for (std::size_t k = 1; k < t.soil_first_years.size(); ++k) {
            if (t.soil_first_years[k] > 0) years_text += " año " + std::to_string(k) + ": " + std::to_string(t.soil_first_years[k]) + ";";
        }
        // The rule (§3.6): the third burn in 10 years loses soil. «A los 3 años»
        // only if every window burns: a window without a good day puts it off a year.
        std::snprintf(line, sizeof line,
                      "monte del castro quemado cada año: pierde suelo con la tercera quema en %lld de %lld partidas "
                      "(primera pérdida por años:%s), la tercera pérdida (-0,3) como tarde el año %d (%lld sin ella); %lld quemas (con el fuego que le llega)",
                      static_cast<long long>(t.soil_at_third), static_cast<long long>(t.runs), years_text.c_str(), t.soil_third_max,
                      static_cast<long long>(t.soil_third_missing), static_cast<long long>(t.home_burns));
        all_ok &= verdict("MV14", t.runs > 0 && t.soil_at_third == t.runs && t.soil_third_missing == 0 && t.soil_third_max < 8, line);
        // P997: the castro's mountain, next to the roofs, burnt every year.
        std::snprintf(line, sizeof line, "tejados quemados: %lld en %lld quemas del monte del castro (tope 1 cada 500; con %lld, como mucho %lld)",
                      static_cast<long long>(t.nodes[kRoof]), static_cast<long long>(t.home_burns),
                      static_cast<long long>(t.home_burns), static_cast<long long>(std::max<std::int64_t>(t.home_burns, 500) / 500));
        all_ok &= verdict("MV12", t.home_burns > 0 && t.nodes[kRoof] * 500 <= std::max<std::int64_t>(t.home_burns, 500), line);
    }
    if (only.empty() || only == "lena") {
        const Totals t = played("leña (una zona de leña en el monte del castro todo el año)", long_seeds, years, Player::kCustom, true);
        char line[240];
        std::snprintf(line, sizeof line, "monte del castro con su leña: %lld días en matorral cerrado, %lld quemas de la costumbre allí",
                      static_cast<long long>(t.home_scrub_days), static_cast<long long>(t.by_origin[kOriginCustom]));
        all_ok &= verdict("MV14b", t.home_scrub_days == 0, line);
    }
    if (only.empty() || only == "viento") {
        Totals t;
        std::printf("Tanda viento (720 «mañana» el primer día con viento de cada ventana en el monte del castro, cuadrilla de 3, "
                    "con vecinos y conflictos): %d semillas x %d años\n", seeds, years);
        for (std::int32_t s = 1; s <= seeds; ++s) {
            const Run with = play(static_cast<std::uint64_t>(s), years, true, 0, false, Player::kWindy, false, false, true);
            if (with.ok) add(t, with, nullptr);
        }
        char line[400];
        // Judged on the burns of a windy day: one that did not catch (rain,
        // the eve not dry) burns «mañana» the next day, mostly without wind.
        const double n = static_cast<double>(std::max<std::int64_t>(1, t.order_windy));
        std::snprintf(line, sizeof line,
                      "quemas mandadas en día de viento cuyo fuego llegó a lo que no es vuestro monte: %lld de %lld (%.1f %%); "
                      "todas las mandadas (las que no prendieron queman al día siguiente): %lld de %lld (%.1f %%)",
                      static_cast<long long>(t.order_windy_out), static_cast<long long>(t.order_windy),
                      100.0 * static_cast<double>(t.order_windy_out) / n, static_cast<long long>(t.order_out),
                      static_cast<long long>(t.order_burns),
                      100.0 * static_cast<double>(t.order_out) / static_cast<double>(std::max<std::int64_t>(1, t.order_burns)));
        all_ok &= verdict("MV11", t.order_windy > 0 && static_cast<double>(t.order_windy_out) >= 0.20 * n &&
                                      static_cast<double>(t.order_windy_out) <= 0.45 * n,
                          line);
        std::snprintf(line, sizeof line, "tejados quemados: %lld (en %lld quemas mandadas)", static_cast<long long>(t.nodes[kRoof]),
                      static_cast<long long>(t.order_burns));
        all_ok &= verdict("MV12", t.nodes[kRoof] > 0, line);
        std::printf("        conflictos por el fuego: A %lld, B %lld (%.2f al año); con los que el fuego no alcanza %lld\n",
                    static_cast<long long>(t.fire_a), static_cast<long long>(t.fire_b),
                    t.years > 0 ? static_cast<double>(t.fire_a + t.fire_b) / static_cast<double>(t.years) : 0.0,
                    static_cast<long long>(t.fire_forbidden));
    }
    if (only.empty() || only == "fuego") {
        Totals t;
        std::printf("Tanda fuego (la costumbre con vecinos y conflictos): %d semillas x %d años\n", seeds, years);
        for (std::int32_t s = 1; s <= seeds; ++s) {
            const Run with = play(static_cast<std::uint64_t>(s), years, true, 0, false, Player::kCustom, false, false, true);
            if (with.ok) add(t, with, nullptr);
        }
        char line[300];
        const double per_year = t.years > 0 ? static_cast<double>(t.fire_a + t.fire_b) / static_cast<double>(t.years) : 0.0;
        std::snprintf(line, sizeof line,
                      "conflictos por el fuego (causa 7): %.3f al año por castro (A %lld, B %lld); con Castroloureiro, Castrovite "
                      "y los de fuera %lld; quemas %lld, fuera %lld",
                      per_year, static_cast<long long>(t.fire_a), static_cast<long long>(t.fire_b),
                      static_cast<long long>(t.fire_forbidden), static_cast<long long>(t.burns), static_cast<long long>(t.out));
        all_ok &= verdict("MV15", per_year <= 0.3 && t.fire_forbidden == 0, line);
    }
    if (only.empty() || only == "crisis") {
        std::printf("Tanda crisis: %d semillas x 15 años; a los 5 años muere un tercio del castro\n", crisis_seeds);
        Totals t;
        for (std::int32_t s = 1; s <= crisis_seeds; ++s) {
            const Run with = play(static_cast<std::uint64_t>(s), 15, true, 5, false);
            if (with.ok) add(t, with, nullptr);
        }
        char line[300];
        std::snprintf(line, sizeof line, "10 años después de la crisis, un campo en matorral cerrado y una senda tapada o cerrada: %lld de %lld partidas",
                      static_cast<long long>(t.crisis_ok), static_cast<long long>(t.runs));
        all_ok &= verdict("MV6", t.runs > 0 && t.crisis_ok * 10 >= t.runs * 9, line);
        std::printf("  P984  casas que rozan por partida: %.2f de media, como mucho %lld (sin objetivo)\n",
                    t.runs > 0 ? static_cast<double>(t.clear_houses) / static_cast<double>(t.runs) : 0.0,
                    static_cast<long long>(t.clear_houses_max));
        char mv18[400];
        std::snprintf(mv18, sizeof mv18,
                      "casas que cogen el 1-X un campo en etapa 2-3: %lld; siembra de invierno igual a la de sin campo "
                      "en %lld (la más baja %.1f %%); primavera >= 95 %% en %lld de %lld con 2 adultos libres 3 de cada 4 mañanas (P987; "
                      "la más baja %.1f %%); el resto, %lld casas, %.1f %% de media (sin juzgar); %lld cambian de manos antes",
                      static_cast<long long>(t.takers), static_cast<long long>(t.winter_equal),
                      t.takers > 0 ? 100.0 * t.winter_low : 0.0, static_cast<long long>(t.spring_ok),
                      static_cast<long long>(t.two_adults), t.two_adults > 0 ? 100.0 * t.spring_low : 0.0,
                      static_cast<long long>(t.rest), t.rest > 0 ? 100.0 * t.rest_spring / static_cast<double>(t.rest) : 0.0,
                      static_cast<long long>(t.lost));
        all_ok &= verdict("MV18", t.takers > 0 && t.winter_equal == t.takers && t.spring_ok == t.two_adults, mv18);
        if (!t.spring_short.empty()) std::printf("        primavera por debajo del 95 %%:%s\n", t.spring_short.c_str());
        // MV19 (P998): the burns of a house's field left at the end of the
        // window because too few came (the last try).
        const std::int64_t field_all = t.field_burnt + t.field_left;
        std::snprintf(line, sizeof line,
                      "quemas del campo de una casa: %lld, hechas %lld; sin hacer al acabar la ventana %lld, por falta de gente %lld (%.1f %%; tope 20 %%)",
                      static_cast<long long>(field_all), static_cast<long long>(t.field_burnt), static_cast<long long>(t.field_left),
                      static_cast<long long>(t.field_left_crew),
                      field_all > 0 ? 100.0 * static_cast<double>(t.field_left_crew) / static_cast<double>(field_all) : 0.0);
        all_ok &= verdict("MV19", field_all > 0 && t.field_left_crew * 5 <= field_all, line);
        // The conflicts between houses (cause 7, A): the same seeds with the
        // neighbours and the conflicts on (informs, no target).
        Totals c;
        for (std::int32_t s = 1; s <= crisis_seeds; ++s) {
            const Run with = play(static_cast<std::uint64_t>(s), 15, true, 5, false, Player::kCustom, false, false, true);
            if (with.ok) add(c, with, nullptr);
        }
        const std::int64_t c_all = c.field_burnt + c.field_left;
        std::printf("  MV19  %-9s con vecinos y conflictos: quemas de casa %lld, hechas %lld, sin gente al acabar %lld (%.1f %%); "
                    "conflictos por el fuego entre casas (A) %lld (%.3f al año), con vecinos (B) %lld\n",
                    "(informa)", static_cast<long long>(c_all), static_cast<long long>(c.field_burnt),
                    static_cast<long long>(c.field_left_crew),
                    c_all > 0 ? 100.0 * static_cast<double>(c.field_left_crew) / static_cast<double>(c_all) : 0.0,
                    static_cast<long long>(c.fire_a), c.years > 0 ? static_cast<double>(c.fire_a) / static_cast<double>(c.years) : 0.0,
                    static_cast<long long>(c.fire_b));
    }
    std::printf("MV8 (coste sin quema): galsim_bench --fundacion --perfil --monte\n");
    if (check && !all_ok) {
        std::printf("Algún criterio NO CUMPLE.\n");
        return 1;
    }
    return 0;
}
