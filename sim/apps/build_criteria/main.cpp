// Criteria of the construction, stage 1 (ADR 0043; contract
// docs/diseno/construccion-contrato.md §10, K1-K11): plays the founding of
// Castrolandín for many seeds (the first year, with the norm 100 "a" by default
// and forced "c") and a few seeds for decades, and prints each criterion with
// its target. Exit code 1 with --comprobar if any fails. Doubles are only for
// the report.
//
//   galsim_build_criteria [--semillas 200] [--largas 20] [--anios 50] [--datos data]
//                         [--comprobar] [--detalle SEMILLA] [--colocar]
//
// --detalle prints, for one seed, the houses and their huts at 31 October.
// CL1-CL3 and CL5 (P1603) of colocar (construccion.md §5.8, P1480-P1489) read the card of the year 1 of every
// seed; --colocar adds CL4: the year 1 again with FoundingOptions::sites off (the first free
// solar, nothing weighs) and K1, K2, K4 and K5 side by side.

#include <algorithm>
#include <cmath>
#include <array>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

#include "galsim/agenda.hpp"
#include "galsim/assembly.hpp"
#include "galsim/calendar.hpp"
#include "galsim/construction.hpp"
#include "galsim/event_kinds.hpp"
#include "galsim/food.hpp"
#include "galsim/scenario.hpp"
#include "text_game.hpp"

namespace {

using namespace galsim;
using Clock = std::chrono::steady_clock;

constexpr std::int32_t kOct31 = 303;  // day of the year (0 = 1 January)
constexpr std::int32_t kApr15 = 104;
constexpr std::int32_t kJun30 = 180;
// Without the construction: the same as test_construction.cpp («Without the
// construction the founding keeps the hash…»); it was left at 0x8ADDEF38970DEB08
// (ADR 0067) while the test moved on.
constexpr std::uint64_t kGoldenWithout = 0x361C8D20CF57A809ULL;  // 0x618CF2D3604144D6 until the data of the PC sources (P1632-P1637), 0x46E1AFBDC5B80CE8 until P1629-P1630, 0x2F31C0A81AEE99D9 until the mourning's second delivery, 0x15BF328C09324091 until the mourning (P854-P856), 0x1F1BA01A80D36786 until calidad 0082 e (event 77), 0x924846E98E43BD9B until calidad 0082c, 0xBE23F89F0B191B72 until calidad 0082

double seconds_since(Clock::time_point t0) { return std::chrono::duration<double>(Clock::now() - t0).count(); }

// Wall time of the construction against the whole day.
class Profile final : public SystemObserver {
public:
    explicit Profile(std::size_t construction) : construction_(construction) {}
    void before(std::size_t) override { start_ = Clock::now(); }
    void after(std::size_t index) override {
        const double s = seconds_since(start_);
        total += s;
        if (index == construction_) mine += s;
    }
    double total = 0;
    double mine = 0;

private:
    std::size_t construction_;
    Clock::time_point start_{};
};

struct Line {
    std::string id;
    std::string text;
    std::string measured;
    bool met = true;
};

std::string fmt(const char* f, double a, double b = 0, double c = 0) {
    char buffer[256];
    std::snprintf(buffer, sizeof(buffer), f, a, b, c);
    return buffer;
}

double median(std::vector<double> v) {
    if (v.empty()) return 0;
    std::sort(v.begin(), v.end());
    return v[v.size() / 2];
}

std::string date_text(double doy) {
    static const char* const kMonths[] = {"enero", "febrero", "marzo", "abril", "mayo", "junio",
                                          "julio", "agosto", "septiembre", "octubre", "noviembre", "diciembre"};
    if (doy >= kDaysPerYear) return "después del 31 de diciembre";
    const auto d = static_cast<std::int32_t>(doy);
    char buffer[64];
    std::snprintf(buffer, sizeof(buffer), "%d de %s", day_of_month(d), kMonths[month_of(d)]);
    return buffer;
}

std::size_t index_of(const World& world, std::string_view name) {
    for (std::size_t i = 0; i < world.system_count(); ++i) {
        if (world.system_name(i) == name) return i;
    }
    return world.system_count();
}

std::int64_t spring_area(const FoodSystem& food, const World& world, SettlementId settlement) {
    std::int64_t area = 0;
    for (const HouseFood& h : food.houses(world, settlement)) {
        area += h.area_m2[food_code::kMillet] + h.area_m2[food_code::kFoxtail] + h.area_m2[food_code::kBean];
    }
    return area;
}

// Counters of absurd cases (K5).
struct Absurd {
    std::int64_t opened_second = 0;  // a house opened a hut while it had one being built
    std::int64_t two_huts = 0;       // house-days with two huts of one house advancing (must stay 0, P367)
    std::int64_t parked = 0;         // house-days with a second hut waiting unworked (P367)
    std::int64_t handed = 0;         // huts handed over to kin (kWorkHandedOver)
    std::int64_t minors = 0;     // under-age people assigned
    std::int64_t ghost = 0;      // work-days that advanced without anybody
    std::int64_t build_slots = 0;
    std::int64_t lost_slots = 0;
    std::vector<PersonId> house_before;  // each work's household at the last check (a merge is P367, not absurd)
};

void check_absurd(const World& world, const ConstructionSystem& c, const AgendaSystem& agenda,
                  std::vector<std::int64_t>& done_before, Absurd& out) {
    const auto works = c.works();
    if (done_before.size() < works.size()) done_before.resize(works.size(), -1);
    std::vector<std::pair<PersonId, WorkId>> open;
    std::vector<std::uint8_t> advanced(works.size(), 0);
    for (const auto& w : works) {
        std::int64_t done = 0;
        for (const auto& t : w.tasks) done += t.done.raw();
        const std::int64_t before = done_before[w.id - 1];
        done_before[w.id - 1] = done;
        if (c.data().works[w.type].cls == build_code::kHouse && w.status == build_code::kBuilding && !w.paused &&
            w.owner != kNobody) {
            const Person* p = world.people().find(w.owner);
            if (p != nullptr && !p->is_dead()) open.emplace_back(agenda.household_of(w.owner), w.id);
        }
        if (before < 0 || done <= before || c.worked_day() != world.days_elapsed() - 1) continue;
        advanced[w.id - 1] = 1;
        bool someone = false;
        for (const auto& a : c.today()) someone = someone || a.work == w.id;
        if (!someone) ++out.ghost;
    }
    std::sort(open.begin(), open.end());
    std::vector<PersonId>& before_house = out.house_before;
    if (before_house.size() < works.size()) before_house.resize(works.size(), kNobody);
    std::vector<PersonId> now_house(works.size(), kNobody);
    for (const auto& [house, id] : open) now_house[id - 1] = house;
    for (std::size_t i = 1; i < open.size(); ++i) {
        if (open[i].first != open[i - 1].first || open[i].first == kNobody) continue;
        // A second hut opened by a house that had one is absurd; two huts in
        // a house because two houses became one (a union, an orphan taken in)
        // are handed to kin or wait unworked (P367): both advancing is absurd.
        const auto* first = c.find(open[i - 1].second);
        const auto* second = c.find(open[i].second);
        const std::int64_t newest = std::max(first->opened, second->opened);
        // The older hut came from another household since the last check: two houses became one.
        const auto* older = first->opened <= second->opened ? first : second;
        const bool merged = before_house[older->id - 1] != kNobody && before_house[older->id - 1] != open[i].first;
        if (first->opened != second->opened && newest >= world.days_elapsed() - 1 && !merged) {
            ++out.opened_second;
        } else if (newest < world.days_elapsed() - 1 || merged) {
            ++out.parked;
            if (advanced[first->id - 1] != 0 && advanced[second->id - 1] != 0) ++out.two_huts;
        }
    }
    before_house = std::move(now_house);
}

struct YearOne {
    double under_roof = 0;  // K1: share of houses
    std::vector<double> own_roof_doy;
    std::vector<double> hut_hours;  // K3: real hours / (1 - initial) of the founding huts finished
    std::int64_t area = 0;          // spring area after the millet sowing (m2)
    std::int64_t hunger_deaths = 0;
    std::int64_t moved = 0;  // field slots moved by the norm 100
    Absurd absurd;
    Fixed hard;
    Fixed hard_able;
    std::int64_t link_checks = 0;
    std::int64_t link_failures = 0;
    double construction_seconds = 0;
    double day_seconds = 0;
};

// Plays the first year of a founding; pct < 0: no order (the default norm). `sites`: colocar on.
YearOne play_year_one(std::uint64_t seed, const std::string& data_dir, std::int64_t pct, bool detail, bool sites = true) {
    YearOne r;
    FoundingOptions options;
    options.sites = sites;
    FoundingSetup setup = create_founding(seed, from_bce(300), data_dir, options);
    if (!setup || setup.construction == nullptr) {
        std::fprintf(stderr, "semilla %llu: %s\n", static_cast<unsigned long long>(seed), setup.error.c_str());
        std::exit(2);
    }
    World& world = *setup.world;
    const ConstructionSystem& c = *setup.construction;
    const AgendaSystem& agenda = *setup.agenda;
    const SettlementId castro = setup.founded;
    Profile profile(index_of(world, "construction"));
    world.set_observer(&profile);
    if (pct >= 0) {
        OrderRequest order;
        order.day = world.days_elapsed() + 1;
        order.kind = kTestBuildNorm;
        order.target = castro;
        order.params[0] = pct;
        world.submit_test_order(order);
    }
    // The founding huts and the day their house first sleeps under its own roof.
    std::vector<std::pair<WorkId, PersonId>> huts;
    for (const auto& w : c.works()) {
        if (c.data().works[w.type].cls == build_code::kHouse) huts.emplace_back(w.id, w.owner);
    }
    std::vector<double> own_day(huts.size(), static_cast<double>(kDaysPerYear));
    std::vector<std::int64_t> done_before;
    const std::int64_t end = setup.start_day + kDaysPerYear;
    const std::int32_t after_millets = setup.food->data().params.day_sow_millets + 1;
    bool k1_done = false;
    while (world.days_elapsed() < end) {
        world.step_days(1);
        const std::int32_t doy = world.date().day_of_year;
        check_absurd(world, c, agenda, done_before, r.absurd);
        for (std::size_t i = 0; i < huts.size(); ++i) {
            const auto* s = c.person(huts[i].second);
            if (own_day[i] >= kDaysPerYear && s != nullptr && s->housing >= build_code::kOwnHabitable &&
                world.days_elapsed() - setup.start_day < kDaysPerYear) {
                own_day[i] = static_cast<double>(doy);
            }
        }
        if (doy == after_millets) r.area = spring_area(*setup.food, world, castro);
        // K11: the assembly's sin_techo is the construction's roofless(), house by house.
        if ((world.days_elapsed() - setup.start_day) % 30 == 0) {
            const std::vector<PersonId> household =
                provisional_households(world, agenda.data().params, setup.demography, world.days_elapsed());
            std::int32_t roofless_houses = 0;
            for (const AssemblyHouse& h : setup.assembly->houses(world, world.days_elapsed())) {
                std::vector<PersonId> members;
                for (const PersonId id : world.people().living()) {
                    if (household[id - 1] == h.house && world.people().find(id)->home == castro) members.push_back(id);
                }
                ++r.link_checks;
                const Fixed value = c.roofless(members);
                if (h.indicators[assembly_code::kRoofless] != value) ++r.link_failures;
                bool housed = false;
                bool known = false;
                for (const PersonId id : members) {
                    const auto* s = c.person(id);
                    known = known || (s != nullptr && s->housing != build_code::kNoHousing);
                    housed = housed || (s != nullptr && s->housing >= build_code::kWithKin);
                }
                roofless_houses += known && !housed ? 1 : 0;
            }
            ++r.link_checks;
            if (roofless_houses != c.houses_without_roof(world, castro)) ++r.link_failures;
        }
        if (doy == kOct31 && !k1_done) {
            k1_done = true;
            std::int32_t houses = 0;
            std::int32_t under = 0;
            for (const PersonId id : world.people().living()) {
                if (world.people().find(id)->home != castro || agenda.household_of(id) != id) continue;
                ++houses;
                const auto* s = c.person(id);
                under += s != nullptr && s->housing >= build_code::kWithKin ? 1 : 0;
                if (detail) {
                    std::printf("  casa %u: vivienda %u\n", id, s != nullptr ? unsigned{s->housing} : 0U);
                }
            }
            r.under_roof = houses > 0 ? static_cast<double>(under) / houses : 0;
            if (detail) {
                for (const auto& w : c.works()) {
                    std::printf("  obra %u tipo %u dueño %u estado %u avance %d habitable %d horas %.0f inicial %.2f\n",
                                w.id, w.type, w.owner, w.status, c.progress(w), c.habitable_progress(w),
                                w.real_hours.to_double(), w.initial.to_double());
                }
            }
        }
    }
    r.own_roof_doy = own_day;
    for (const auto& [id, owner] : huts) {
        const auto* w = c.find(id);
        if (w != nullptr && w->finished_day >= 0 && w->initial < Fixed::one()) {
            r.hut_hours.push_back(w->real_hours.to_double() / (1.0 - w->initial.to_double()));
        }
    }
    for (const PersonId id : world.people().living()) {
        const auto* s = c.person(id);
        if (s != nullptr) r.moved += s->field_moved[0] + s->field_moved[1];
    }
    const FoodLedger* ledger = setup.food->ledger(castro);
    r.hunger_deaths = ledger != nullptr ? ledger->hunger_deaths : 0;
    r.absurd.minors = c.stats().minors;
    for (const Event& e : world.events().events()) r.absurd.handed += e.kind == event_kind::kWorkHandedOver ? 1 : 0;
    r.absurd.build_slots = c.stats().build_slots;
    r.absurd.lost_slots = c.stats().lost_slots;
    r.hard = c.stats().hard_hours;
    r.hard_able = c.stats().hard_hours_able;
    r.construction_seconds = profile.mine;
    r.day_seconds = profile.total;
    world.set_observer(nullptr);
    return r;
}

// Colocar at the card of the year 1 (CL1-CL3): the founding houses with a hut to place and the
// solars as the card shows them to each (provisional: the other huts of the card do not count).
struct Colocar {
    bool states = false;          // CL1: at least two states among the houses' solars
    std::int32_t houses = 0;
    std::int32_t with_good = 0;   // CL1: houses with at least one good free solar
    std::uint32_t reasons = 0;    // CL2: bit r = main reason r among the marked ones (bit 4: none)
    std::vector<double> days;     // CL3: workdays more on the house's worst free solar than on its first marked
    std::vector<double> wood;     // CL3: winter wood more, % of the house's
    bool same_first = false;      // CL5: two houses or more with the same first marked one
    bool distinct_first = false;  // CL6 (P1614): two houses with a different first marked one
    std::int32_t good_in_turn = 0;  // CL5: houses with a good free solar when their turn of the card comes
};

Colocar colocar_at_founding(std::uint64_t seed, const std::string& data_dir) {
    Colocar r;
    FoundingSetup setup = create_founding(seed, from_bce(300), data_dir);
    if (!setup) std::exit(2);
    const World& world = *setup.world;
    const ConstructionSystem& c = *setup.construction;
    const BuildParams& p = c.data().params;
    const std::int64_t tomorrow = world.days_elapsed() + 1;
    std::uint32_t states = 0;
    std::vector<std::size_t> firsts;  // CL5: the first marked one of each house
    std::vector<std::size_t> taken;   // CL5: the solars of the houses before, in the card's order
    for (const auto& w : c.works()) {
        if (w.settlement != setup.founded || !c.in_site_window(w, tomorrow) || w.owner == kNobody) continue;
        const PersonId house = setup.agenda->household_of(w.owner);
        std::int32_t members = 0;
        for (const PersonId id : world.people().living()) members += setup.agenda->household_of(id) == house ? 1 : 0;
        const std::vector<ConstructionSystem::SiteValue> values = c.site_values(world, setup.founded, house, w.diameter_dm, true);
        ++r.houses;
        bool good = false;
        const ConstructionSystem::SiteValue* first = nullptr;
        const ConstructionSystem::SiteValue* worst = nullptr;
        for (const auto& v : values) {
            if (v.free != solar_code::kFree) continue;
            states |= 1U << v.state;
            good = good || v.state == solar_code::kGood;
            if (v.rank > 0) r.reasons |= 1U << (v.reason < solar_code::kCriteria ? v.reason : 4U);
            if (v.rank == 1) first = &v;
            if (worst == nullptr || v.value < worst->value) worst = &v;
        }
        r.with_good += good ? 1 : 0;
        if (first != nullptr) {
            r.same_first = r.same_first || std::find(firsts.begin(), firsts.end(), first->site) != firsts.end();
            r.distinct_first = r.distinct_first || std::any_of(firsts.begin(), firsts.end(), [&](std::size_t s) { return s != first->site; });
            firsts.push_back(first->site);
        }
        // CL5: its turn of the card, with what the houses before took (each to its first marked one).
        bool good_now = false;
        std::size_t pick = solar_code::kNoSite;
        for (const auto& v : c.site_values(world, setup.founded, house, w.diameter_dm, true, taken)) {
            if (v.free != solar_code::kFree) continue;
            good_now = good_now || v.state == solar_code::kGood;
            if (v.rank == 1) pick = v.site;
        }
        r.good_in_turn += good_now ? 1 : 0;
        if (pick != solar_code::kNoSite) taken.push_back(pick);
        if (first == nullptr || worst == nullptr || first->state != solar_code::kGood || worst->state != solar_code::kBad) continue;
        // What each solar puts on the house (§5.8): levelling and hauling, the turns of water of a
        // year (half a workday each), the wood of the high-use months.
        const auto cost = [&](const ConstructionSystem::SiteValue& v) {
            const BuildSite& s = c.data().sites[v.site];
            const double over = (s.water_min - c.nearest_water(s.castro)).to_double();
            const double turns = std::min(1.0, members * over * p.site_water_turn_pct.to_double() / 100.0) * kDaysPerYear;
            return c.site_level_days(v.site).to_double() + c.site_haul_days(v.site).to_double() + 0.5 * turns;
        };
        r.days.push_back(cost(*worst) - cost(*first));
        r.wood.push_back(static_cast<double>((c.data().sites[first->site].shelter - c.data().sites[worst->site].shelter) * p.site_wood_pct));
    }
    r.states = (states & (states - 1)) != 0;
    return r;
}

// CL7 (P1615): galsim_texto of one seed with every house of the card of the year 1 sent to its worst
// free solar; until the 1st of November, each week, whether each house on a bad solar has a line
// «por el sitio»: «Su cabaña: sitio N, malo · <reason>» (sitios <casa>, the same line as its sheet;
// the lines of «obras» and the wood are not needed to pass: stricter). Houses on a bad solar and
// those with a line.
std::pair<std::int32_t, std::int32_t> colocar_lines(std::uint64_t seed, const std::string& data_dir) {
    text::GameOptions o;
    o.seed = seed;
    o.data_dir = data_dir;
    std::string error;
    std::unique_ptr<text::TextGame> game = text::TextGame::create(o, error);
    if (game == nullptr) {
        std::fprintf(stderr, "%s\n", error.c_str());
        std::exit(2);
    }
    std::ostringstream out;
    game->intro(out);
    struct Bad {
        PersonId house;
        bool line = false;
    };
    std::vector<Bad> bad;
    for (const text::TextGame::SiteCardLine& line : game->site_card()) {
        const ConstructionSystem::SiteValue* worst = nullptr;
        const std::vector<ConstructionSystem::SiteValue> values = game->site_view(line.house);
        for (const ConstructionSystem::SiteValue& v : values) {
            if (v.free == solar_code::kFree && (worst == nullptr || v.value < worst->value)) worst = &v;
        }
        if (worst == nullptr) continue;
        out.str({});
        (void)game->execute("sitio " + std::to_string(line.house) + " " + std::to_string(worst->site + 1), out);
        if (worst->state == solar_code::kBad) bad.push_back(Bad{line.house});
    }
    const World& world = game->world();
    const std::int64_t start = world.days_elapsed();
    while (world.days_elapsed() < start + kDaysPerYear && month_of(world.date().day_of_year) < 10) {
        out.str({});
        if (!game->execute("semana", out)) break;
        for (Bad& b : bad) {
            if (b.line) continue;
            out.str({});
            (void)game->execute("sitios " + std::to_string(b.house), out);
            const std::string sites = out.str();
            b.line = sites.find("Su cabaña: sitio ") != std::string::npos && sites.find(", malo · ") != std::string::npos;
        }
    }
    std::int32_t with = 0;
    for (const Bad& b : bad) with += b.line ? 1 : 0;
    return {static_cast<std::int32_t>(bad.size()), with};
}

struct LongRun {
    double dwelling_years = 0;
    double roofs_restored = 0;
    std::int64_t new_huts = 0;              // huts opened after the first year that became dwellings
    std::vector<double> scratch_hours;      // real hours of huts opened in the game and finished
    std::array<double, 12> repair_hours{};
    std::int64_t house_samples = 0;
    std::int64_t without_long = 0;  // houses without their own dwelling for more than a year
    Fixed hard;
    Fixed hard_able;
    Absurd absurd;
};

LongRun play_long(std::uint64_t seed, const std::string& data_dir, int years) {
    LongRun r;
    FoundingSetup setup = create_founding(seed, from_bce(300), data_dir);
    if (!setup) std::exit(2);
    World& world = *setup.world;
    const ConstructionSystem& c = *setup.construction;
    const AgendaSystem& agenda = *setup.agenda;
    const SettlementId castro = setup.founded;
    std::vector<std::int64_t> last_own;  // per person: last day with their own dwelling (or first seen)
    std::vector<std::int64_t> done_before;
    const std::int64_t end = setup.start_day + std::int64_t{years} * kDaysPerYear;
    while (world.days_elapsed() < end) {
        world.step_days(1);
        const std::int64_t today = world.days_elapsed();
        check_absurd(world, c, agenda, done_before, r.absurd);
        last_own.resize(world.people().size(), -1);
        for (const PersonId id : world.people().living()) {
            const auto* s = c.person(id);
            if (last_own[id - 1] < 0 || (s != nullptr && s->housing >= build_code::kOwnHabitable)) last_own[id - 1] = today;
        }
        if ((today - setup.start_day) % kDaysPerYear == 0 && today - setup.start_day > kDaysPerYear) {
            for (const PersonId id : world.people().living()) {
                if (world.people().find(id)->home != castro || agenda.household_of(id) != id) continue;
                ++r.house_samples;
                r.without_long += today - last_own[id - 1] > kDaysPerYear ? 1 : 0;
            }
        }
    }
    const auto& st = c.stats();
    r.dwelling_years = static_cast<double>(st.dwelling_days) / kDaysPerYear;
    r.roofs_restored = st.roof_restored.to_double();
    for (std::size_t m = 0; m < 12; ++m) r.repair_hours[m] = st.repair_hours[m].to_double();
    for (const auto& w : c.works()) {
        if (c.data().works[w.type].cls != build_code::kHouse || w.opened <= setup.start_day) continue;
        if (w.habitable_day >= 0 && w.opened > setup.start_day + kDaysPerYear) ++r.new_huts;
        if (w.finished_day >= 0 && w.initial == Fixed::zero()) r.scratch_hours.push_back(w.real_hours.to_double());
    }
    r.hard = st.hard_hours;
    r.hard_able = st.hard_hours_able;
    r.absurd.minors = st.minors;
    for (const Event& e : world.events().events()) r.absurd.handed += e.kind == event_kind::kWorkHandedOver ? 1 : 0;
    r.absurd.build_slots = st.build_slots;
    r.absurd.lost_slots = st.lost_slots;
    return r;
}

}  // namespace

namespace galsim::material {
int run(int argc, char** argv);  // material.cpp: --material (P1824, P1825)
}

int main(int argc, char** argv) {
    for (int i = 1; i < argc; ++i) {
        if (std::string_view(argv[i]) == "--material") return galsim::material::run(argc, argv);
    }
    std::string data_dir = GALSIM_DATA_DIR;
    int seeds = 200;
    int long_seeds = 20;
    int years = 50;
    bool check = false;
    bool colocar = false;
    long long detail = -1;
    for (int i = 1; i < argc; ++i) {
        const std::string_view arg = argv[i];
        if (arg == "--semillas" && i + 1 < argc) {
            seeds = std::atoi(argv[++i]);
        } else if (arg == "--largas" && i + 1 < argc) {
            long_seeds = std::atoi(argv[++i]);
        } else if (arg == "--anios" && i + 1 < argc) {
            years = std::atoi(argv[++i]);
        } else if (arg == "--datos" && i + 1 < argc) {
            data_dir = argv[++i];
        } else if (arg == "--comprobar") {
            check = true;
        } else if (arg == "--detalle" && i + 1 < argc) {
            detail = std::atoll(argv[++i]);
        } else if (arg == "--colocar") {
            colocar = true;
        } else {
            std::fprintf(stderr,
                         "uso: galsim_build_criteria [--semillas N] [--largas N] [--anios N] [--datos carpeta] "
                         "[--comprobar] [--detalle SEMILLA] [--colocar]\n");
            return 2;
        }
    }
    seeds = std::max(seeds, 1);
    long_seeds = std::max(long_seeds, 0);
    years = std::max(years, 2);
    if (detail >= 0) {
        play_year_one(static_cast<std::uint64_t>(detail), data_dir, -1, true);
        return 0;
    }

    std::vector<Line> lines;
    // ---- year one: the default norm ("a") and the norm forced to "c".
    std::vector<double> k1;
    std::vector<double> k2;
    std::vector<double> k3_founding;
    double area_a = 0;
    double area_c = 0;
    std::int64_t deaths_a = 0;
    std::int64_t deaths_c = 0;
    std::int64_t moved_a = 0;
    std::int64_t moved_c = 0;
    Absurd absurd;
    Fixed hard;
    Fixed hard_able;
    std::int64_t link_checks = 0;
    std::int64_t link_failures = 0;
    double construction_seconds = 0;
    double day_seconds = 0;
    for (int seed = 1; seed <= seeds; ++seed) {
        const YearOne a = play_year_one(static_cast<std::uint64_t>(seed), data_dir, -1, false);
        const YearOne c = play_year_one(static_cast<std::uint64_t>(seed), data_dir, 0, false);
        k1.push_back(a.under_roof);
        k2.insert(k2.end(), a.own_roof_doy.begin(), a.own_roof_doy.end());
        k3_founding.insert(k3_founding.end(), a.hut_hours.begin(), a.hut_hours.end());
        area_a += static_cast<double>(a.area);
        area_c += static_cast<double>(c.area);
        deaths_a += a.hunger_deaths;
        deaths_c += c.hunger_deaths;
        moved_a += a.moved;
        moved_c += c.moved;
        for (const YearOne* y : {&a, &c}) {
            absurd.opened_second += y->absurd.opened_second;
            absurd.two_huts += y->absurd.two_huts;
            absurd.parked += y->absurd.parked;
            absurd.handed += y->absurd.handed;
            absurd.minors += y->absurd.minors;
            absurd.ghost += y->absurd.ghost;
            absurd.build_slots += y->absurd.build_slots;
            absurd.lost_slots += y->absurd.lost_slots;
            hard += y->hard;
            hard_able += y->hard_able;
            link_checks += y->link_checks;
            link_failures += y->link_failures;
        }
        construction_seconds += a.construction_seconds;
        day_seconds += a.day_seconds;
    }
    double k1_mean = 0;
    for (const double v : k1) k1_mean += v;
    k1_mean /= static_cast<double>(k1.size());
    lines.push_back({"K1", "bajo techo (propio o con parientes) a 31 de octubre del año 1: >= 90 % de las casas",
                     fmt("%.1f %% (media de %.0f partidas; la peor, %.1f %%)", 100 * k1_mean, static_cast<double>(seeds),
                         100 * *std::min_element(k1.begin(), k1.end())),
                     k1_mean >= 0.9});
    const double k2_median = median(k2);
    std::size_t never = 0;
    for (const double v : k2) never += v >= kDaysPerYear ? 1U : 0U;
    lines.push_back({"K2", "día mediano en que una casa duerme bajo su techo: 15 de abril a 30 de junio",
                     date_text(k2_median) + fmt(" (%.0f casas; %.1f %% sin techo propio en el año 1)",
                                                static_cast<double>(k2.size()),
                                                100.0 * static_cast<double>(never) / static_cast<double>(k2.size())),
                     k2_median >= kApr15 && k2_median <= kJun30});

    // ---- decades.
    LongRun total;
    std::vector<double> k3_scratch;
    for (int seed = 1; seed <= long_seeds; ++seed) {
        const LongRun r = play_long(static_cast<std::uint64_t>(seed), data_dir, years);
        total.dwelling_years += r.dwelling_years;
        total.roofs_restored += r.roofs_restored;
        total.new_huts += r.new_huts;
        k3_scratch.insert(k3_scratch.end(), r.scratch_hours.begin(), r.scratch_hours.end());
        for (std::size_t m = 0; m < 12; ++m) total.repair_hours[m] += r.repair_hours[m];
        total.house_samples += r.house_samples;
        total.without_long += r.without_long;
        hard += r.hard;
        hard_able += r.hard_able;
        absurd.opened_second += r.absurd.opened_second;
        absurd.two_huts += r.absurd.two_huts;
        absurd.parked += r.absurd.parked;
        absurd.handed += r.absurd.handed;
        absurd.ghost += r.absurd.ghost;
        absurd.minors += r.absurd.minors;
        absurd.build_slots += r.absurd.build_slots;
        absurd.lost_slots += r.absurd.lost_slots;
    }

    const auto mean = [](const std::vector<double>& v) {
        double s = 0;
        for (const double x : v) s += x;
        return v.empty() ? 0.0 : s / static_cast<double>(v.size());
    };
    const double k3 = k3_scratch.empty() ? mean(k3_founding) : mean(k3_scratch);
    lines.push_back(
        {"K3", "horas reales por cabaña acabada (sin la parte de P37): 600-1100 h",
         fmt("%.0f h en %.0f cabañas empezadas en la partida", mean(k3_scratch), static_cast<double>(k3_scratch.size())) +
             fmt("; las de la fundación, escaladas a cabaña entera: %.0f h (%.0f). Butser: unas 1100-1200 h, tamaño "
                 "desconocido, quizá sin los materiales",
                 mean(k3_founding), static_cast<double>(k3_founding.size())),
         k3 >= 600 && k3 <= 1100});

    const double area_drop = area_c > 0 ? 1.0 - area_a / area_c : 0;
    // Ceiling 21.0 % since P1610 (was 20.5 %): with placement the year-1 houses land on worse sites and level
    // more ground in spring (20.8 % measured). That is the cost placement must show; lowering
    // sitio_allanar_jornadas would hide it. Above 21.0 % it goes back to design.
    lines.push_back({"K4a", "área de primavera un 5-21,0 % menor con la norma «a» que con «c» (P539, P1610)",
                     fmt("%.1f %% menor (%.0f frente a %.0f m2 por partida)", 100 * area_drop, area_a / seeds, area_c / seeds),
                     area_drop >= 0.05 && area_drop <= 0.210});
    const double extra_deaths = 100.0 * static_cast<double>(deaths_a - deaths_c) / seeds;
    lines.push_back({"K4b", "muertes por hambre del año 1 con «a»: no más de +1 por cada 100 partidas",
                     fmt("%+.1f por 100 partidas (%.0f con «a», %.0f con «c»)", extra_deaths, static_cast<double>(deaths_a),
                         static_cast<double>(deaths_c)),
                     extra_deaths <= 1.0});
    const double lost = absurd.build_slots > 0
                            ? static_cast<double>(absurd.lost_slots) / static_cast<double>(absurd.build_slots)
                            : 0;
    lines.push_back({"K5a", "sin absurdos: casa que abre una segunda cabaña, menores en la obra, obra que avanza sin nadie (0 casos)",
                     fmt("%.0f, %.0f, %.0f", static_cast<double>(absurd.opened_second), static_cast<double>(absurd.minors),
                         static_cast<double>(absurd.ghost)),
                     absurd.opened_second == 0 && absurd.minors == 0 && absurd.ghost == 0});
    lines.push_back({"K5b", "casa que trabaja a la vez en dos cabañas tras juntarse con otra (0 casos; P367)",
                     fmt("%.0f casas-día; %.0f cabañas pasadas a parientes", static_cast<double>(absurd.two_huts),
                         static_cast<double>(absurd.handed)) +
                         fmt(", %.0f casas-día con una cabaña parada a la espera", static_cast<double>(absurd.parked)),
                     absurd.two_huts == 0});
    lines.push_back({"K5", "franjas de construir sin obra: < 2 %",
                     fmt("%.2f %% de %.0f franjas", 100 * lost, static_cast<double>(absurd.build_slots)), lost < 0.02});
    if (long_seeds > 0) {
        // A roof redone = a whole roof restored by repairs (a repair of half a
        // roof counts half). New huts replace twisted posts: reported apart.
        const double per_roof = total.roofs_restored > 0 ? total.dwelling_years / total.roofs_restored : 0;
        const double per_hut = total.new_huts > 0 ? total.dwelling_years / static_cast<double>(total.new_huts) : 0;
        lines.push_back({"K6a", "cubierta rehecha cada 8-20 años de media",
                         fmt("%.1f años (%.0f años de vivienda; %.1f cubiertas enteras por reparación)", per_roof,
                             total.dwelling_years, total.roofs_restored) +
                             fmt("; una cabaña nueva cada %.1f años de vivienda (%.0f)", per_hut,
                                 static_cast<double>(total.new_huts)),
                         per_roof >= 8 && per_roof <= 20});
        const double without = total.house_samples > 0
                                   ? static_cast<double>(total.without_long) / static_cast<double>(total.house_samples)
                                   : 0;
        lines.push_back({"K6b", "casas sin vivienda propia más de un año: < 5 %",
                         fmt("%.1f %% de %.0f casas-año", 100 * without, static_cast<double>(total.house_samples)),
                         without < 0.05});
        double repair = 0;
        for (const double h : total.repair_hours) repair += h;
        const double season = total.repair_hours[1] + total.repair_hours[2] + total.repair_hours[3];
        const double share = repair > 0 ? season / repair : 0;
        lines.push_back({"K7", "horas de reparación entre febrero y abril: >= 50 %",
                         fmt("%.1f %% de %.0f h", 100 * share, repair), share >= 0.5});
    }
    const double able = hard > Fixed::zero() ? hard_able.to_double() / hard.to_double() : 1;
    lines.push_back({"K8", "tareas de dificultad >= 5 hechas por quien sabe (nivel >= dificultad - 2), si lo hay en la casa: >= 70 %",
                     fmt("%.1f %% de %.0f h", 100 * able, hard.to_double()), able >= 0.7});

    // ---- K9: determinism, save and load, and the worlds without construction.
    {
        bool same = true;
        for (std::uint64_t seed = 1; seed <= 3; ++seed) {
            FoundingSetup a = create_founding(seed, from_bce(300), data_dir);
            FoundingSetup b = create_founding(seed, from_bce(300), data_dir);
            a.world->step_days(150);
            b.world->step_days(150);
            const std::vector<std::byte> save = b.world->save();
            WorldConfig config;
            config.seed = 999;
            World restored(config);
            const CastroSetup systems = setup_castro(restored, 0, data_dir);
            same = same && systems && restored.load(save) && restored.state_hash() == a.world->state_hash();
            a.world->step_days(250);
            b.world->step_days(250);
            restored.step_days(250);
            same = same && a.world->state_hash() == b.world->state_hash() &&
                   restored.state_hash() == a.world->state_hash();
        }
        FoundingOptions off;
        off.construction = false;
        off.needs = false;  // ADR 0047: the needs add their own state
        off.zones = false;  // P510: and the zones
        FoundingSetup golden = create_founding(20261211, from_bce(300), data_dir, off);
        golden.world->step_days(10 * kDaysPerYear);
        const bool unchanged = golden.world->state_hash() == kGoldenWithout;
        lines.push_back({"K9", "determinismo y guardar-cargar-seguir (3 semillas, 400 días); sin construcción, huella de oro de antes",
                         std::string(same ? "iguales" : "DISTINTAS") + (unchanged ? "; huella sin cambiar" : "; huella CAMBIADA"),
                         same && unchanged});
    }
    // ---- colocar (construccion.md §5.8): CL1-CL3 at the card of the year 1, CL4 with --colocar.
    {
        std::int32_t cl1 = 0;
        std::int32_t cl2 = 0;
        std::int32_t houses = 0;
        std::int32_t with_good = 0;
        std::vector<double> days;
        std::vector<double> wood;
        std::uint32_t reasons = 0;
        std::int32_t cl5_same = 0;
        std::int32_t cl6_distinct = 0;
        std::int32_t cl7_bad = 0;
        std::int32_t cl7_with = 0;
        std::int32_t in_turn = 0;
        std::vector<double> turn_share;
        const int cl_seeds = std::min(seeds, 20);
        for (int seed = 1; seed <= cl_seeds; ++seed) {
            const Colocar r = colocar_at_founding(static_cast<std::uint64_t>(seed), data_dir);
            const bool half = 2 * r.with_good >= r.houses;
            cl1 += r.states && half ? 1 : 0;
            cl2 += (r.reasons & (r.reasons - 1)) != 0 ? 1 : 0;
            houses += r.houses;
            with_good += r.with_good;
            reasons |= r.reasons;
            days.insert(days.end(), r.days.begin(), r.days.end());
            wood.insert(wood.end(), r.wood.begin(), r.wood.end());
            cl5_same += r.same_first ? 1 : 0;
            cl6_distinct += r.distinct_first ? 1 : 0;
            const auto [bad_houses, with_line] = colocar_lines(static_cast<std::uint64_t>(seed), data_dir);
            cl7_bad += bad_houses;
            cl7_with += with_line;
            in_turn += r.good_in_turn;
            if (r.houses > 0) turn_share.push_back(static_cast<double>(r.good_in_turn) / r.houses);
        }
        std::string used;
        for (const auto& [bit, word] : {std::pair<unsigned, const char*>{0, "llano"}, {1, "abrigo"}, {2, "agua"}, {3, "piedra"},
                                        {4, "lo que queda"}}) {
            if ((reasons >> bit) & 1U) used += std::string(used.empty() ? "" : ", ") + word;
        }
        lines.push_back({"CL1", "año 1: los sitios dan 2 estados o más y un sitio bueno a la mitad de las casas, en todas las semillas",
                         fmt("%.0f de %.0f semillas", cl1, cl_seeds) +
                             fmt("; %.0f de %.0f casas con un sitio bueno", with_good, houses),
                         cl1 == cl_seeds});
        lines.push_back({"CL2", "año 1: los iconos de los marcados usan 2 razones o más, en todas las semillas",
                         fmt("%.0f de %.0f semillas", cl2, cl_seeds) + " (" + used + ")", cl2 == cl_seeds});
        const double d = mean(days);
        const double wd = mean(wood);
        lines.push_back({"CL3", "la casa en su peor sitio libre (malo) frente al primero marcado (bueno): >= 5 jornadas o >= 5 % de leña",
                         fmt("%+.1f jornadas y %+.1f %% de leña de invierno de media", d, wd) +
                             fmt(" (%.0f casas con los dos)", static_cast<double>(days.size())),
                         !days.empty() && (d >= 5 || wd >= 5)});
        // CL5 (P1603): with the 13 solars of the year 1 there is something to share out.
        const double turn_median = median(turn_share);
        lines.push_back({"CL5", "año 1: dos casas o más con el mismo primer marcado en >= 14 de 20 semillas; mediana de casas con un "
                                "sitio bueno libre en su turno de la tarjeta, 40-80 %",
                         fmt("%.0f de %.0f semillas con un sitio disputado", cl5_same, cl_seeds) +
                             fmt("; mediana %.0f %% (", 100 * turn_median) +
                             fmt("%.0f de %.0f casas)", in_turn, houses),
                         cl5_same * 20 >= 14 * cl_seeds && turn_median >= 0.4 && turn_median <= 0.8});
        // CL6 (P1614): the share depends on the house.
        lines.push_back({"CL6", "año 1: dos casas con distinto primer marcado en >= 10 de 20 semillas",
                         fmt("%.0f de %.0f semillas", cl6_distinct, cl_seeds), cl6_distinct * 20 >= 10 * cl_seeds});
        // CL7 (P1615): every house of the year 1 on a bad solar is told «por el sitio» before the 1st of November.
        lines.push_back({"CL7", "año 1, cada casa en su peor sitio: toda casa en un sitio malo tiene una línea «por el sitio» antes del 1-XI",
                         fmt("%.0f de %.0f casas en un sitio malo", cl7_with, cl7_bad), cl7_bad > 0 && cl7_with == cl7_bad});
        if (colocar) {
            // CL4: the year 1 with colocar off (the first free solar, nothing weighs) against on.
            std::vector<double> k1_off;
            std::vector<double> k2_off;
            double area_off = 0;
            std::int64_t deaths_off = 0;
            std::int64_t slots_off = 0;
            std::int64_t lost_off = 0;
            for (int seed = 1; seed <= seeds; ++seed) {
                const YearOne off = play_year_one(static_cast<std::uint64_t>(seed), data_dir, -1, false, false);
                k1_off.push_back(off.under_roof);
                k2_off.insert(k2_off.end(), off.own_roof_doy.begin(), off.own_roof_doy.end());
                area_off += static_cast<double>(off.area);
                deaths_off += off.hunger_deaths;
                slots_off += off.absurd.build_slots;
                lost_off += off.absurd.lost_slots;
            }
            const double k1_off_mean = mean(k1_off);
            const double k2_off_median = median(k2_off);
            const double lost_off_share = slots_off > 0 ? static_cast<double>(lost_off) / static_cast<double>(slots_off) : 0;
            const bool still = k1_off_mean >= 0.9 && k1_mean >= 0.9 && k2_median >= kApr15 && k2_median <= kJun30 &&
                               std::abs(k2_median - k2_off_median) <= 14 && std::abs(k1_mean - k1_off_mean) <= 0.03;
            lines.push_back({"CL4", "sin hacer nada, el año 1 como antes de colocar: K1 y K2 en su objetivo, K1 ±3 puntos y K2 ±14 días",
                             fmt("K1 %.1f %% → %.1f %%; ", 100 * k1_off_mean, 100 * k1_mean) + "K2 " + date_text(k2_off_median) +
                                 " → " + date_text(k2_median) +
                                 fmt("; área de primavera %.0f → %.0f m2", area_off / seeds, area_a / seeds) +
                                 fmt("; muertes por hambre %.0f → %.0f", static_cast<double>(deaths_off),
                                     static_cast<double>(deaths_a)) +
                                 fmt("; franjas sin obra %.2f %% → %.2f %% (antes → ahora)", 100 * lost_off_share, 100 * lost),
                             still});
        }
    }
    const double cost = day_seconds > 0 ? construction_seconds / day_seconds : 0;
    lines.push_back({"K10", "coste de la construcción: < 10 % del día del castro del jugador",
                     fmt("%.1f %% (%.2f s de %.2f s, año 1 con la norma por defecto)", 100 * cost, construction_seconds,
                         day_seconds),
                     cost < 0.10});
    lines.push_back({"K11", "sin_techo de la asamblea y houses_without_roof salen de las obras; la norma 100 se ejecuta",
                     fmt("%.0f fallos en %.0f comprobaciones; franjas de campo movidas: %.0f con «a»",
                         static_cast<double>(link_failures), static_cast<double>(link_checks), static_cast<double>(moved_a)) +
                         fmt(", %.0f con «c»", static_cast<double>(moved_c)),
                     link_failures == 0 && moved_a > 0 && moved_c == 0});

    bool all = true;
    std::printf("Criterios de la construcción, etapa 1 (%d semillas el año 1; %d semillas %d años)\n", seeds, long_seeds,
                years);
    for (const Line& l : lines) {
        std::printf("%-4s%s%s: %s\n", l.id.c_str(), l.met ? " OK  " : " NO  ", l.text.c_str(), l.measured.c_str());
        all = all && l.met;
    }
    if (check && !all) {
        std::printf("Hay criterios que no se cumplen.\n");
        return 1;
    }
    return 0;
}
