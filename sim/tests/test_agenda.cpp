// The daily agenda (ADR 0026, design P38): data loader, planning rules,
// determinism and save/load.

#include <doctest.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <fstream>
#include <map>
#include <set>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

#include "galsim/agenda.hpp"
#include "galsim/calendar.hpp"
#include "galsim/demography.hpp"
#include "galsim/event_kinds.hpp"
#include "galsim/epochs.hpp"
#include "galsim/names.hpp"
#include "galsim/naming.hpp"
#include "galsim/farming.hpp"
#include "galsim/json.hpp"
#include "galsim/kinship.hpp"
#include "galsim/scenario.hpp"
#include "galsim/world.hpp"

using namespace galsim;
using namespace galsim::agenda_code;

#ifndef GALSIM_DATA_DIR
#error "GALSIM_DATA_DIR must point to the repository's data/ folder"
#endif

namespace {

const std::string kDataDir = GALSIM_DATA_DIR;

const FarmingData& farming() {
    static const FarmingData data = [] {
        FarmingLoadResult r = load_farming(kDataDir);
        REQUIRE_MESSAGE(r, r.error);
        return *r.data;
    }();
    return data;
}

std::string read_text(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    std::ostringstream text;
    text << in.rdbuf();
    return text.str();
}

AgendaData real_data() {
    AgendaLoadResult r = load_agenda(kDataDir + "/actividades.json", farming());
    REQUIRE_MESSAGE(r, r.error);
    return *r.data;
}

// Loads the real file after replacing `from` by `to` (once; must be present).
AgendaLoadResult load_edited(const std::string& from, const std::string& to) {
    std::string text;
    for (const char c : read_text(kDataDir + "/actividades.json")) {
        if (c != '\r') text += c;  // Windows checkouts may use CRLF line ends.
    }
    const std::size_t at = text.find(from);
    REQUIRE_MESSAGE(at != std::string::npos, from);
    text.replace(at, from.size(), to);
    const json::ParseResult parsed = json::parse(text);
    REQUIRE(parsed);
    return agenda_from_json(*parsed.value, farming());
}

FoundingSetup founding(std::uint64_t seed = 20261216) {
    FoundingSetup setup = create_founding(seed, from_bce(300), kDataDir);
    REQUIRE_MESSAGE(setup, setup.error);
    REQUIRE(setup.agenda != nullptr);
    return setup;
}

std::uint8_t code_of(const AgendaData& data, std::string_view id) {
    const Activity* a = data.find_activity(id);
    REQUIRE_MESSAGE(a != nullptr, id);
    return static_cast<std::uint8_t>(a - data.activities.data());
}

}  // namespace

TEST_CASE("The agenda data loads and keeps its fixed codes") {
    const AgendaData data = real_data();
    // Unreal maps these codes to animations and sounds: never renumber them.
    const char* activities[] = {"descansar", "labrar",   "sembrar_escardar", "segar_trillar", "pastorear",
                                "moler",     "hilar_tejer", "acarrear",      "recolectar",    "cazar_pescar",
                                "construir", "cuidar",   "reunirse"};
    REQUIRE(data.activities.size() >= std::size(activities));
    for (std::size_t i = 0; i < std::size(activities); ++i) CHECK(data.activities[i].id == activities[i]);
    const char* places[] = {"casa", "croa", "campos", "pasto_monte", "bosque", "rio_fuente", "fuera"};
    REQUIRE(data.places.size() >= std::size(places));
    for (std::size_t i = 0; i < std::size(places); ++i) CHECK(data.places[i].id == places[i]);
    REQUIRE(data.slots.size() == kSlots);
    CHECK(data.slots[kMorning].id == "manana");
    CHECK(data.slots[kEvening].id == "velada");
    // A December day: 8 h of work and 3 h by the hearth.
    CHECK(data.slots[kMorning].minutes[11] + data.slots[kAfternoon].minutes[11] == 480);
    CHECK(data.slots[kEvening].minutes[11] == 180);
    // Capacity of §8.2: an adult is 1, a child of 8 has 0.4 of dexterity.
    CHECK(data.capacity_for(30, Effort::Strength) == Fixed::one());
    CHECK(data.capacity_for(9, Effort::Dexterity) == Fixed::lit(0.4));
    CHECK(data.capacity_for(3, Effort::Strength) == Fixed::zero());
    CHECK(data.capacity_for(3, Effort::None) == Fixed::one());
    CHECK(data.params.work_age < data.params.adult_age);
    CHECK_FALSE(data.combinations.empty());
    CHECK_FALSE(data.demands.empty());
    CHECK(data.feasts.size() == 5);  // with the first pastures (ADR 0035)
}

TEST_CASE("The agenda loader refuses broken data") {
    CHECK_FALSE(load_edited("\"id\": \"manana\"", "\"id\": \"alba\""));
    CHECK_FALSE(load_edited("\"id\": \"descansar\"", "\"id\": \"dormir\""));
    CHECK_FALSE(load_edited("\"codigo\": 3,\n      \"nombre\": \"Pasto", "\"codigo\": 4,\n      \"nombre\": \"Pasto"));
    CHECK_FALSE(load_edited("\"tarea\": \"desbroce_y_quema\"", "\"tarea\": \"no_existe\""));
    CHECK_FALSE(load_edited("{\"nina\": 0.2, \"nino\": 0.4", "{\"nina\": 0, \"nino\": 0.4"));
    CHECK_FALSE(load_edited("\"meses\": [9]", "\"meses\": [13]"));
    CHECK_FALSE(load_edited("\"secundaria\": \"hilar_tejer\"", "\"secundaria\": \"descansar\""));
    CHECK_FALSE(load_edited("\"actividad\": \"acarrear\",\n      \"ambito\": \"casa\",\n      \"franjas\": [\"tarde\"]",
                            "\"actividad\": \"acarrear\",\n      \"ambito\": \"casa\",\n      \"franjas\": [\"velada\"]"));
    CHECK_FALSE(load_edited("\"mes\": 12,\n      \"dia\": 21", "\"mes\": 2,\n      \"dia\": 30"));
    CHECK_FALSE(load_edited("\"edad_desde\": 6,", "\"edad_desde\": 0,"));
    CHECK_FALSE(load_edited("\"id\": \"umbral_combinar\"", "\"id\": \"umbral_otro\""));
    CHECK_FALSE(load_edited("\"tipo\": \"fiesta\"", "\"tipo\": \"verbena\""));
    // Turns, feasts that keep a task, new-settlement variants and the fixed-task weights.
    CHECK_FALSE(load_edited("\"personas_por_turno\": 5,", "\"personas_por_turno\": 0,"));
    CHECK_FALSE(load_edited("\"casas_por_persona\": 6,", "\"casas_por_persona\": 6, \"personas_por_turno\": 5,"));
    CHECK_FALSE(load_edited("\"mantiene\": [\"turno_de_pastoreo\"]", "\"mantiene\": [\"turno_de_ordeno\"]"));
    CHECK_FALSE(load_edited("\"condicion\": \"obra_casa\"", "\"condicion\": \"castro_viejo\""));
    CHECK_FALSE(load_edited("\"fin_de_tarea\": \"siega_invierno\"", "\"fin_de_tarea\": \"siega_de_nada\""));
    CHECK_FALSE(load_edited("\"fin_de_tarea\": \"siega_invierno\"", "\"fin_de_tarea\": \"siega_invierno\", \"mes\": 7"));
    CHECK_FALSE(load_edited("\"valor\": 2,\n      \"unidad\": \"exponente\"", "\"valor\": 3,\n      \"unidad\": \"exponente\""));
    CHECK_FALSE(load_edited("\"hogar\": true", "\"hogar\": 1"));
    CHECK_FALSE(load_edited("\"casas_por_persona\": 6,", "\"casas_por_persona\": 6, \"brazos\": true,"));
    // An evening activity must have somewhere near home to do it.
    CHECK_FALSE(load_edited("[{\"lugar\": \"casa\", \"peso\": 0}]", "[{\"lugar\": \"bosque\", \"peso\": 0}]"));
    // And the error says why.
    const AgendaLoadResult r = load_edited("\"ruido\": \"suave\"", "\"ruido\": \"fuerte\"");
    CHECK_FALSE(r);
    CHECK(r.error.find("ruido") != std::string::npos);
}

TEST_CASE("Every living person of the founding has a plan in every slot, within the rules") {
    FoundingSetup setup = founding();
    World& world = *setup.world;
    AgendaSystem& agenda = *setup.agenda;
    const AgendaData& data = agenda.data();
    CHECK(agenda.enabled());
    CHECK(agenda.planned_day() == world.days_elapsed());

    const std::uint8_t rest = code_of(data, "descansar");
    std::map<std::uint8_t, std::array<int, kSlots>> totals;
    int checked_days = 0;
    for (int day = 0; day < 2 * kDaysPerYear; day += 7) {
        if (day > 0) world.step_days(7);
        ++checked_days;
        const std::int64_t today = world.days_elapsed();
        for (const PersonId id : world.people().living()) {
            const Person& p = world.people().all()[id - 1];
            const std::int64_t age = People::age_years(p, today);
            for (std::size_t s = 0; s < kSlots; ++s) {
                const SlotPlan* plan = agenda.plan(id, s);
                REQUIRE(plan != nullptr);
                REQUIRE(plan->activity < data.activities.size());
                REQUIRE(plan->place < data.places.size());
                const Activity& a = data.activities[plan->activity];
                INFO("person " << id << " age " << age << " slot " << s << " activity " << a.id);
                CHECK(a.allowed_in(s));
                if (s == kEvening) CHECK(data.places[plan->place].near_home);
                if (age < data.params.work_age) CHECK(plan->activity == rest);
                if (plan->activity != rest) CHECK(age >= a.min_age);
                if (plan->secondary != kRest) {
                    bool combinable = false;
                    for (const ActivityCombination& c : data.combinations) {
                        combinable = combinable || (c.primary == plan->activity && c.secondary == plan->secondary &&
                                                    has_slot(c.slot_mask, s));
                    }
                    CHECK(combinable);
                }
                // A mother with a baby under the nursing age stays near home.
                bool nursing = false;
                for (const PersonId child : p.sex == Sex::Female ? world.people().children_of(id) : std::vector<PersonId>{}) {
                    const Person& c = world.people().all()[child - 1];
                    nursing = nursing || (!c.is_dead() && c.home == p.home && today - c.birth_day < data.params.nursing_days);
                }
                if (nursing) CHECK(data.places[plan->place].near_home);
                ++totals[plan->activity][s];
            }
        }
        CHECK(agenda.plan(kNobody, 0) == nullptr);
        CHECK(agenda.plan(1, kSlots) == nullptr);
    }
    // Over two years nearly every activity of the year-1 list shows up.
    for (const char* id : {"labrar", "sembrar_escardar", "segar_trillar", "pastorear", "moler", "hilar_tejer",
                           "acarrear", "cuidar", "reunirse"}) {
        INFO(id);
        CHECK(totals.count(code_of(data, id)) == 1);
    }
    CHECK(checked_days > 100);
}

TEST_CASE("The agenda follows the calendar, the houses and the feasts") {
    FoundingSetup setup = founding(77);
    World& world = *setup.world;
    AgendaSystem& agenda = *setup.agenda;
    const AgendaData& data = agenda.data();
    const std::uint8_t reap = code_of(data, "segar_trillar");
    const std::uint8_t grind = code_of(data, "moler");
    const std::uint8_t gather = code_of(data, "reunirse");
    const std::uint8_t herd = code_of(data, "pastorear");

    // Count adults' daytime activities by month over a year.
    std::array<std::map<std::uint8_t, int>, 12> by_month;
    int feast_days = 0;
    for (int d = 0; d < kDaysPerYear; ++d) {
        // The ill in bed stay home whatever the day (ADR 0049): as the agenda sees them.
        std::set<PersonId> in_bed;
        for (const PersonId id : world.people().living()) {
            if (setup.needs != nullptr && setup.needs->bedridden(id)) in_bed.insert(id);
        }
        world.step_days(1);
        const Date date = world.date();
        const std::int32_t month = month_of(date.day_of_year);
        const auto found = std::find_if(data.feasts.begin(), data.feasts.end(), [&](const Feast& f) {
            return f.month == month && f.day == day_of_month(date.day_of_year);
        });
        const bool feast = found != data.feasts.end();
        // The first pastures: the cattle go out in the morning with whoever may go (ADR 0035).
        const bool herding_morning = feast && has_slot(found->slot_mask, kMorning);
        const std::int64_t today = world.days_elapsed();
        int grinders = 0;
        int feast_herders = 0;
        std::set<PersonId> minders;
        for (const PersonId id : world.people().living()) minders.insert(agenda.minder_of(id, kMorning));
        for (const PersonId id : world.people().living()) {
            const Person& p = world.people().all()[id - 1];
            const std::int64_t age = People::age_years(p, today);
            if (age < data.params.work_age) continue;
            const SlotPlan* morning = agenda.plan(id, kMorning);
            REQUIRE(morning != nullptr);
            if (in_bed.count(id) != 0) {
                CHECK(morning->activity == kRest);
                continue;
            }
            if (feast) {
                // Everyone gathers, but the herding turn goes on (P78); nobody
                // does a secondary activity.
                if (morning->activity == herd) {
                    ++feast_herders;
                    CHECK(agenda.plan(id, kAfternoon)->activity == (herding_morning ? gather : herd));
                } else {
                    // ... or stays home to mind a small child of the house (P505).
                    CHECK((morning->activity == gather || (morning->place == kHome && minders.count(id) != 0)));
                }
                CHECK(agenda.plan(id, kEvening)->activity == gather);
                for (std::size_t s = 0; s < kSlots; ++s) CHECK(agenda.plan(id, s)->secondary == kRest);
                continue;
            }
            if (morning->activity == grind) ++grinders;
            if (age >= data.params.adult_age) {
                ++by_month[static_cast<std::size_t>(month)][morning->activity];
                ++by_month[static_cast<std::size_t>(month)][agenda.plan(id, kAfternoon)->activity];
            }
        }
        if (feast) {
            ++feast_days;
            CHECK(feast_herders >= 1);
        } else {
            // Every house grinds in the morning: at least one person per two settlements.
            CHECK(grinders >= 2);
        }
    }
    CHECK(feast_days == 5);
    // The end of the reaping feast comes from the calendar (the last day of
    // the last month of siega_invierno).
    const Feast* reaping = nullptr;
    for (const Feast& f : data.feasts) {
        if (f.id == "fin_de_la_siega") reaping = &f;
    }
    REQUIRE(reaping != nullptr);
    CHECK(reaping->month == 6);
    CHECK(reaping->day == 31);
    // July: reaping and threshing is the main seasonal work of adults (the daily
    // tasks of the houses take most of the rest: §3.8 of the design counts
    // about 60 % of the year's hours in grinding, water, firewood, cooking and
    // herding); December and March: none.
    const auto& july = by_month[6];
    int july_total = 0;
    for (const auto& [code, n] : july) july_total += n;
    REQUIRE(july.count(reap) == 1);
    CHECK(july.at(reap) * 5 > july_total);  // more than a fifth of the adult daytime slots
    for (const auto& [code, n] : july) {
        const bool daily_task = code == grind || code == code_of(data, "acarrear") ||
                                code == code_of(data, "pastorear") || code == code_of(data, "cuidar");
        if (code != reap && !daily_task) CHECK(n < july.at(reap));
    }
    CHECK(by_month[11].count(reap) == 0);
    CHECK(by_month[2].count(reap) == 0);
}

TEST_CASE("The agenda is deterministic") {
    FoundingSetup a = founding(5);
    FoundingSetup b = founding(5);
    a.world->step_days(400);
    b.world->step_days(400);
    CHECK(a.world->state_hash() == b.world->state_hash());
    CHECK(a.agenda->state_hash() == b.agenda->state_hash());
    for (const PersonId id : a.world->people().living()) {
        for (std::size_t s = 0; s < kSlots; ++s) CHECK(*a.agenda->plan(id, s) == *b.agenda->plan(id, s));
        CHECK(a.agenda->household_of(id) == b.agenda->household_of(id));
        CHECK(a.agenda->host_of(id) == b.agenda->host_of(id));
    }
    // Another seed plans other days.
    FoundingSetup c = founding(6);
    c.world->step_days(400);
    CHECK(c.agenda->state_hash() != a.agenda->state_hash());
}

TEST_CASE("Saving and loading the agenda continues identically") {
    FoundingSetup setup = founding(9);
    World& original = *setup.world;
    original.step_days(200);
    const std::vector<std::byte> save = original.save();

    World resumed(WorldConfig{});
    const CastroSetup systems = setup_castro(resumed, 0, kDataDir);
    REQUIRE_MESSAGE(systems, systems.error);
    CHECK_FALSE(systems.agenda->enabled());
    REQUIRE(resumed.load(save));
    CHECK(systems.agenda->enabled());
    CHECK(resumed.state_hash() == original.state_hash());
    for (const PersonId id : original.people().living()) {
        for (std::size_t s = 0; s < kSlots; ++s) CHECK(*systems.agenda->plan(id, s) == *setup.agenda->plan(id, s));
    }
    original.step_days(300);
    resumed.step_days(300);
    CHECK(resumed.state_hash() == original.state_hash());
    // Households and hosts (P83) are derived each day: the same after a load.
    for (const PersonId id : original.people().living()) {
        CHECK(systems.agenda->household_of(id) == setup.agenda->household_of(id));
        CHECK(systems.agenda->host_of(id) == setup.agenda->host_of(id));
    }
}

TEST_CASE("The agenda only adds its own state: the rest of the simulation is unchanged") {
    // The founding golden of before the agenda (test_golden.cpp): with the
    // agenda switched off at the start, ten years give exactly that hash.
    FoundingOptions off;
    off.agenda = false;
    off.food = false;  // the food (ADR 0031) changes lives: off, as before it existed
    off.skills = false;  // the skills (ADR 0037) change who does what: off, as before they existed
    off.needs = false;   // the needs (ADR 0047) add their state: off, as before they existed
    FoundingSetup setup = create_founding(20261211, from_bce(300), kDataDir, off);
    REQUIRE_MESSAGE(setup, setup.error);
    CHECK_FALSE(setup.agenda->has_state());
    setup.world->step_days(10 * kDaysPerYear);
    CHECK(setup.world->state_hash() == 0x679AD7EC666082AAULL);
    CHECK(setup.agenda->plan(1, 0) == nullptr);

    // A castro with the agenda on lives the same lives as one without it.
    WorldConfig config;
    config.seed = 31;
    config.start_year = from_bce(300);
    World plain(config);
    World planned(config);
    REQUIRE(setup_castro(plain, 60, kDataDir));
    CastroOptions options;
    options.agenda = true;
    const CastroSetup with = setup_castro(planned, 60, kDataDir, "Castro", options);
    REQUIRE(with);
    CHECK(with.agenda->enabled());
    REQUIRE(with.agenda->plan(1, kMorning) != nullptr);
    plain.step_days(3 * kDaysPerYear);
    planned.step_days(3 * kDaysPerYear);
    CHECK(plain.people().hash() == planned.people().hash());
    // The same events but the agenda's own: the first day of a house's mourning (P854, event 150).
    std::vector<Event> mine;
    std::size_t mourning = 0;
    for (const Event& e : planned.events().events()) {
        if (e.kind == event_kind::kMourning) {
            ++mourning;
        } else {
            mine.push_back(e);
        }
    }
    CHECK(mourning > 0);
    CHECK(std::equal(mine.begin(), mine.end(), plain.events().events().begin(), plain.events().events().end()));
    CHECK(plain.state_hash() != planned.state_hash());
}

TEST_CASE("Pregnancy is visible to the agenda") {
    FoundingSetup setup = founding(12);
    World& world = *setup.world;
    int pregnant_days = 0;
    for (int d = 0; d < kDaysPerYear; ++d) {
        world.step_days(1);
        for (const PersonId id : world.people().living()) {
            const std::int64_t due = setup.demography->days_to_birth(id, world.days_elapsed());
            if (due < 0) continue;
            CHECK(world.people().all()[id - 1].sex == Sex::Female);
            CHECK(due <= 270);
            if (due <= setup.agenda->data().params.late_pregnancy_days) {
                ++pregnant_days;
                for (std::size_t s = 0; s < kSlots; ++s) {
                    const SlotPlan* plan = setup.agenda->plan(id, s);
                    REQUIRE(plan != nullptr);
                    CHECK(setup.agenda->data().places[plan->place].near_home);
                    CHECK(setup.agenda->data().activities[plan->activity].effort != Effort::Strength);
                }
            }
        }
    }
    CHECK(pregnant_days > 0);
    CHECK(setup.demography->days_to_birth(kNobody, 0) == -1);
}

TEST_CASE("Castro saves from before the agenda still load") {
    // A world with the systems of a castro before the agenda existed.
    const DemographyLoadResult demography = load_demography(kDataDir + "/demografia.json");
    const NameLoadResult names = load_names(kDataDir + "/nombres.json");
    const EpochLoadResult epochs = load_epochs(kDataDir + "/epocas.json");
    REQUIRE(demography);
    REQUIRE(names);
    REQUIRE(epochs);
    WorldConfig config;
    config.seed = 44;
    config.start_year = from_bce(300);
    World old(config);
    auto* old_demography = static_cast<DemographySystem*>(old.add_system(std::make_unique<DemographySystem>(*demography.params)));
    auto* old_naming = static_cast<NamingSystem*>(old.add_system(std::make_unique<NamingSystem>(*names.table, *epochs.table)));
    old_demography->add_population(old, 50, old.add_settlement("Castro", 0));
    old_naming->name_newcomers(old);
    old.step_days(2 * kDaysPerYear);
    const std::vector<std::byte> save = old.save();

    World current(WorldConfig{});
    const CastroSetup setup = setup_castro(current, 0, kDataDir);
    REQUIRE(setup);
    REQUIRE(current.load(save));
    CHECK(current.state_hash() == old.state_hash());
    old.step_days(kDaysPerYear);
    current.step_days(kDaysPerYear);
    CHECK(current.state_hash() == old.state_hash());

    // With the agenda on, the world has state the save does not carry: refused.
    World planned(WorldConfig{});
    CastroOptions options;
    options.agenda = true;
    REQUIRE(setup_castro(planned, 0, kDataDir, "Castro", options));
    const std::uint64_t before = planned.state_hash();
    CHECK_FALSE(planned.load(save));
    CHECK(planned.state_hash() == before);
}

namespace {

bool living_here(const World& world, PersonId id, SettlementId home) {
    if (id == kNobody) return false;
    const Person& p = world.people().all()[id - 1];
    return !p.is_dead() && p.home == home;
}

}  // namespace

// P83: unmarried brothers left without a woman or girl at home (their mother dies;
// their father, a widower under 60, stays with them) eat at the hearth of
// their married sister: her house hosts theirs and they do not cook.
TEST_CASE("Brothers without a hearth eat at their married sister's") {
    // Unmarried adult sons at home next to a married sister are rare in the
    // founding (none in 20 seeds); from 10 years they already work.
    constexpr std::int64_t kBrotherAge = 10;
    bool tested = false;
    for (std::uint64_t seed = 1; seed <= 20 && !tested; ++seed) {
      FoundingSetup setup = founding(seed);
      World& world = *setup.world;
      const DemographySystem& demography = *setup.demography;
      const AgendaSystem& agenda = *setup.agenda;
      const AgendaParams& params = agenda.data().params;
      for (int month = 0; month < 12 && !tested; ++month) {
        world.step_days(30);
        const auto all = world.people().all();
        const std::int64_t today = world.days_elapsed();
        for (const PersonId sister : world.people().living()) {
            const Person& her = all[sister - 1];
            if (her.sex != Sex::Female || !living_here(world, demography.partner_of(sister), her.home) ||
                !living_here(world, her.mother, her.home) || !living_here(world, her.father, her.home) ||
                demography.partner_of(her.father) != her.mother ||
                People::age_years(all[her.father - 1], today) >= params.elder_with_children_age) {
                continue;
            }
            const PersonId house = agenda.household_of(her.father);
            if (house == agenda.household_of(sister)) continue;
            std::vector<PersonId> brothers;
            for (const PersonId id : world.people().living()) {
                const Person& p = all[id - 1];
                if (p.sex == Sex::Male && p.mother == her.mother && agenda.household_of(id) == house &&
                    People::age_years(p, today) >= kBrotherAge && demography.partners_of(id).empty()) {
                    brothers.push_back(id);
                }
            }
            if (brothers.size() < 2) continue;
            // Their mother and every woman or girl of their house die today.
            for (const PersonId id : world.people().living()) {
                if (agenda.household_of(id) == house && all[id - 1].sex == Sex::Female) {
                    REQUIRE(world.record_death(id));
                }
            }
            const std::uint8_t care = code_of(agenda.data(), "cuidar");
            int evenings = 0;
            int cooking = 0;
            int hosted_by_sister = 0;
            for (int day = 0; day < 60; ++day) {
                world.step_days(1);
                if (world.people().all()[sister - 1].is_dead()) break;
                for (const PersonId brother : brothers) {
                    if (world.people().all()[brother - 1].is_dead()) continue;
                    // The nearest kinswoman with a hearth is the sister (up 1
                    // from the father, up 1 and 1 from them); on a tie with
                    // another one as near, the lowest id.
                    const PersonId host = agenda.host_of(brother);
                    REQUIRE(host != kNobody);
                    if (host == agenda.household_of(sister)) ++hosted_by_sister;
                    bool kin_there = false;
                    for (const PersonId other : world.people().living()) {
                        if (agenda.household_of(other) != host || world.people().all()[other - 1].sex != Sex::Female) continue;
                        const std::optional<Kinship> link = kinship(world.people(), her.father, other, Ancestry::kMaxDepth);
                        kin_there = kin_there || (link && link->up_a + link->up_b <= 1);
                    }
                    CHECK(kin_there);
                    ++evenings;
                    if (agenda.plan(brother, kEvening)->activity == care) ++cooking;
                }
            }
            // The cooking is done at her hearth: theirs is only the rare free
            // choice of tending the fire (about 4 % of a man's evenings).
            MESSAGE("seed " << seed << ": " << evenings << " evenings, " << hosted_by_sister
                            << " hosted by the sister, cooking " << cooking);
            CHECK(evenings > 0);
            CHECK(cooking * 100 <= evenings * 15);
            tested = true;
            break;
        }
      }
    }
    CHECK(tested);
}

// P83: a lone old woman without kin and without the strength to fetch water
// gets it from another house of her settlement (the one with the fewest mouths).
TEST_CASE("A lone old woman without kin gets her water from another house") {
    int checked = 0;
    int carrying = 0;
    for (std::uint64_t seed = 1; seed <= 12 && checked == 0; ++seed) {
        FoundingSetup setup = founding(seed);
        World& world = *setup.world;
        const AgendaSystem& agenda = *setup.agenda;
        const AgendaParams& params = agenda.data().params;
        for (int day = 0; day < 30; ++day) {
            world.step_days(1);
            const auto all = world.people().all();
            const std::int64_t today = world.days_elapsed();
            std::map<PersonId, int> size;
            for (const PersonId id : world.people().living()) ++size[agenda.household_of(id)];
            for (const PersonId id : world.people().living()) {
                const Person& her = all[id - 1];
                const std::int64_t age = People::age_years(her, today);
                if (her.sex != Sex::Female || size[agenda.household_of(id)] != 1 ||
                    agenda.data().capacity_for(age, Effort::Strength) >= params.min_fixed_capacity) {
                    continue;
                }
                bool kin = false;
                for (const PersonId other : world.people().living()) {
                    const Person& p = all[other - 1];
                    if (other == id || p.sex != Sex::Female || p.home != her.home || People::age_years(p, today) < params.adult_age) {
                        continue;
                    }
                    const std::optional<Kinship> link = kinship(world.people(), id, other, Ancestry::kMaxDepth);
                    kin = kin || (link && link->up_a + link->up_b <= params.max_host_kinship);
                }
                if (kin) continue;
                const PersonId host = agenda.host_of(id);
                REQUIRE(host != kNobody);
                CHECK(host != agenda.household_of(id));
                CHECK(all[host - 1].home == her.home);
                if (agenda.plan(id, kAfternoon)->activity == code_of(agenda.data(), "acarrear")) ++carrying;
                ++checked;
            }
        }
    }
    // Her own afternoon carrying is only the rare free choice of firewood.
    MESSAGE("lone old women without kin: " << checked << " afternoons, carrying " << carrying);
    CHECK(checked > 0);
    CHECK(carrying * 100 <= checked * 10);
}

TEST_CASE("Small children are never alone by day; a baby goes with its mother (P505, Q1)") {
    FoundingSetup setup = create_founding(7, from_bce(300), GALSIM_DATA_DIR);
    REQUIRE_MESSAGE(setup, setup.error);
    World& world = *setup.world;
    const AgendaSystem& agenda = *setup.agenda;
    const AgendaParams& params = agenda.data().params;
    const std::uint8_t care = static_cast<std::uint8_t>(agenda.data().find_activity("cuidar") - agenda.data().activities.data());
    std::size_t slots = 0;
    std::size_t babies = 0;
    std::size_t put_to_care = 0;
    for (int d = 0; d < 200; ++d) {
        world.step_days(1);
        const std::int64_t today = world.days_elapsed();
        const std::span<const Person> all = world.people().all();
        for (const PersonId id : world.people().living()) {
            const Person& c = all[id - 1];
            if (c.home != setup.founded || People::age_years(c, today) >= params.work_age) continue;
            for (std::size_t s = 0; s < kEvening; ++s) {
                ++slots;
                const PersonId m = agenda.minder_of(id, s);
                REQUIRE(m != kNobody);
                CHECK(People::age_years(all[m - 1], today) >= params.minding_age);
                REQUIRE(agenda.plan(m, s) != nullptr);
                CHECK(agenda.plan(m, s)->place == agenda.plan(id, s)->place);
                if (today - c.birth_day < params.nursing_days && c.mother != kNobody && !all[c.mother - 1].is_dead() &&
                    all[c.mother - 1].home == c.home && agenda.plan(c.mother, s) != nullptr && agenda.plan(id, s)->activity == kRest &&
                    m == c.mother) {
                    ++babies;
                    CHECK(agenda.near_home_only(c.mother));
                }
                put_to_care += agenda.plan(m, s)->activity == care ? 1U : 0U;
            }
        }
    }
    MESSAGE("child slots " << slots << ", babies with their mother " << babies << ", minded by someone put to cuidar "
                           << put_to_care);
    CHECK(slots > 1000);
    CHECK(babies > 0);
}

// Iria's veto (22-12, calidad-0082.md §14): nobody gives birth alone. Without a woman of her house,
// her mother nor an elder sister, the nearest adult kinswoman of another house of the castro, or a
// neighbour, stays with her the afternoon of the birth, in the agenda («cuidar» at home).
TEST_CASE("A birth with no woman of her house: a kinswoman or a neighbour of another house stays with her") {
    FoundingSetup setup = create_founding(40, from_bce(300), GALSIM_DATA_DIR);
    REQUIRE_MESSAGE(setup, setup.error);
    World& world = *setup.world;
    const AgendaSystem& agenda = *setup.agenda;
    const std::uint8_t care = [&]() {
        for (std::size_t a = 0; a < agenda.data().activities.size(); ++a) {
            if (agenda.data().activities[a].id == "cuidar") return static_cast<std::uint8_t>(a);
        }
        return agenda_code::kNone;
    }();
    REQUIRE(care != agenda_code::kNone);
    std::size_t births = 0;
    std::size_t from_other_house = 0;
    for (int d = 0; d < 300 && from_other_house == 0; ++d) {
        world.step_days(1);
        const std::int64_t today = world.days_elapsed();
        for (const Event& e : world.events().between(today, today)) {
            if (e.kind != event_kind::kBirth) continue;
            const Person& child = world.people().all()[e.subject - 1];
            if (child.home != setup.founded) continue;
            ++births;
            const PersonId q = agenda.birth_attendant(child.mother);
            REQUIRE(q != kNobody);  // never alone
            const Person& her = world.people().all()[q - 1];
            CHECK(her.sex == Sex::Female);
            CHECK(People::age_years(her, today) >= agenda.data().params.adult_age);
            CHECK(her.home == setup.founded);
            const SlotPlan* p = agenda.plan(q, agenda_code::kAfternoon);
            REQUIRE(p != nullptr);
            CHECK(p->activity == care);
            // Calidad 0082 (A2): «cuidar» at home is in the mother's house, not in hers.
            CHECK(agenda.house_at(q, agenda_code::kAfternoon) == agenda.household_of(child.mother));
            CHECK(agenda.house_at(child.mother, agenda_code::kAfternoon) == agenda.household_of(child.mother));
            if (agenda.household_of(q) != agenda.household_of(child.mother)) {
                ++from_other_house;
                const SlotPlan* m = agenda.plan(q, agenda_code::kMorning);
                if (m != nullptr && m->place == agenda_code::kHome) CHECK(agenda.house_at(q, agenda_code::kMorning) == agenda.household_of(q));
            }
        }
    }
    MESSAGE("births " << births << ", with a woman of another house " << from_other_house);
    CHECK(from_other_house > 0);
}
