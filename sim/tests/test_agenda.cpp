// The daily agenda (ADR 0026, design P38): data loader, planning rules,
// determinism and save/load.

#include <doctest.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <fstream>
#include <map>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

#include "galsim/agenda.hpp"
#include "galsim/calendar.hpp"
#include "galsim/demography.hpp"
#include "galsim/epochs.hpp"
#include "galsim/names.hpp"
#include "galsim/naming.hpp"
#include "galsim/farming.hpp"
#include "galsim/json.hpp"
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
    CHECK(data.feasts.size() == 4);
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
    CHECK_FALSE(load_edited("\"condicion\": \"castro_nuevo\"", "\"condicion\": \"castro_viejo\""));
    CHECK_FALSE(load_edited("\"fin_de_tarea\": \"siega_invierno\"", "\"fin_de_tarea\": \"siega_de_nada\""));
    CHECK_FALSE(load_edited("\"fin_de_tarea\": \"siega_invierno\"", "\"fin_de_tarea\": \"siega_invierno\", \"mes\": 7"));
    CHECK_FALSE(load_edited("\"valor\": 2,\n      \"unidad\": \"exponente\"", "\"valor\": 3,\n      \"unidad\": \"exponente\""));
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
        world.step_days(1);
        const Date date = world.date();
        const std::int32_t month = month_of(date.day_of_year);
        const bool feast = std::any_of(data.feasts.begin(), data.feasts.end(), [&](const Feast& f) {
            return f.month == month && f.day == day_of_month(date.day_of_year);
        });
        const std::int64_t today = world.days_elapsed();
        int grinders = 0;
        int feast_herders = 0;
        for (const PersonId id : world.people().living()) {
            const Person& p = world.people().all()[id - 1];
            const std::int64_t age = People::age_years(p, today);
            if (age < data.params.work_age) continue;
            const SlotPlan* morning = agenda.plan(id, kMorning);
            REQUIRE(morning != nullptr);
            if (feast) {
                // Everyone gathers, but the herding turn goes on (P78); nobody
                // does a secondary activity.
                if (morning->activity == herd) {
                    ++feast_herders;
                    CHECK(agenda.plan(id, kAfternoon)->activity == herd);
                } else {
                    CHECK(morning->activity == gather);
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
    CHECK(feast_days == 4);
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
}

TEST_CASE("The agenda only adds its own state: the rest of the simulation is unchanged") {
    // The founding golden of before the agenda (test_golden.cpp): with the
    // agenda switched off at the start, ten years give exactly that hash.
    FoundingOptions off;
    off.agenda = false;
    FoundingSetup setup = create_founding(20261211, from_bce(300), kDataDir, off);
    REQUIRE_MESSAGE(setup, setup.error);
    CHECK_FALSE(setup.agenda->has_state());
    setup.world->step_days(10 * kDaysPerYear);
    CHECK(setup.world->state_hash() == 0x7AD18DF97C56129CULL);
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
    CHECK(plain.events().hash() == planned.events().hash());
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
