#include <doctest.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "galsim/agenda.hpp"
#include "galsim/calendar.hpp"
#include "galsim/construction.hpp"
#include "galsim/event_kinds.hpp"
#include "galsim/farming.hpp"
#include "galsim/food.hpp"
#include "galsim/needs.hpp"
#include "galsim/scenario.hpp"
#include "galsim/serialization.hpp"
#include "galsim/weather.hpp"

using namespace galsim;

namespace {

const std::string kDataDir = GALSIM_DATA_DIR;

std::string read_text(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    std::ostringstream text;
    text << in.rdbuf();
    std::string s = text.str();
    s.erase(std::remove(s.begin(), s.end(), '\r'), s.end());
    return s;
}

const AgendaData& agenda_data() {
    static const AgendaData data = [] {
        const FarmingLoadResult farming = load_farming(kDataDir);
        REQUIRE(farming);
        const AgendaLoadResult agenda = load_agenda(kDataDir + "/actividades.json", *farming.data);
        REQUIRE(agenda);
        return *agenda.data;
    }();
    return data;
}

NeedsLoadResult load_text(const std::string& text) {
    const json::ParseResult parsed = json::parse(text);
    REQUIRE(parsed);
    return needs_from_json(*parsed.value, agenda_data());
}

void replace_once(std::string& text, const std::string& from, const std::string& to) {
    const std::size_t at = text.find(from);
    REQUIRE(at != std::string::npos);
    text.replace(at, from.size(), to);
}

std::uint64_t get_le(const std::vector<std::byte>& data, std::size_t at, std::size_t width) {
    std::uint64_t v = 0;
    for (std::size_t i = 0; i < width; ++i) v |= static_cast<std::uint64_t>(data[at + i]) << (8 * i);
    return v;
}

void put_le(std::vector<std::byte>& data, std::size_t at, std::uint64_t value, std::size_t width) {
    for (std::size_t i = 0; i < width; ++i) data[at + i] = static_cast<std::byte>((value >> (8 * i)) & 0xFFU);
}

// Version 2 of the block (ADR 0049): the A1 fields, then wet, illness and mood.
constexpr std::size_t kTrackedBytes = 8 + 8 + 8 + 4 + 4 + 4 + 1 + 1 + 4 + 1 + 4 + 4 + 4 + 4 + 4 + 4 + 4 + 1 + 4 + 1 + 4;

// Offset of the rest level of `who` in the needs block of a save, or 0.
std::size_t rest_offset(const std::vector<std::byte>& save, PersonId who) {
    const std::string name = "needs";
    std::vector<std::byte> tag(4 + name.size());
    put_le(tag, 0, name.size(), 4);
    for (std::size_t i = 0; i < name.size(); ++i) tag[4 + i] = static_cast<std::byte>(name[i]);
    const auto found = std::search(save.begin(), save.end(), tag.begin(), tag.end());
    if (found == save.end()) return 0;
    std::size_t at = static_cast<std::size_t>(found - save.begin()) + tag.size() + 8;
    at += 1 + 1 + 8;  // on, block version, fingerprint
    const std::size_t castros = get_le(save, at, 4);
    at += 4 + 4 * castros;
    const std::size_t people = get_le(save, at, 4);
    at += 4;
    for (PersonId id = 1; id <= people; ++id) {
        const auto flags = static_cast<std::uint8_t>(save[at]);
        at += 1;
        if ((flags & needs_code::kTracked) == 0) continue;
        if (id == who) return at;
        at += kTrackedBytes;
    }
    return 0;
}

}  // namespace

TEST_CASE("The needs data loads and the loader explains what is wrong (ADR 0047)") {
    const std::string text = read_text(kDataDir + "/necesidades.json");
    const NeedsLoadResult real = load_text(text);
    REQUIRE_MESSAGE(real, real.error);
    const NeedsData& d = *real.data;
    const AgendaData& agenda = agenda_data();
    REQUIRE(d.hardness.size() == agenda.activities.size());
    CHECK(d.hardness[agenda_code::kRest] == Fixed::zero());
    CHECK(d.hardness[static_cast<std::size_t>(agenda.find_activity("labrar") - agenda.activities.data())] == Fixed::one());
    CHECK(d.sites[needs_code::kFinishedHut].quality == Fixed::one());
    CHECK(d.sites[needs_code::kShelter].quality < d.sites[needs_code::kFinishedHut].quality);
    CHECK_FALSE(d.sites[needs_code::kOpenAir].bed);
    CHECK(d.sites[needs_code::kOldCastro].walk_minutes == 30);
    // A January night: 7.7 - 4.5 - 0.2 = 3.0 °C (contract §6.1, with Iria's -0.2).
    CHECK(d.night_c(0) == Fixed::lit(7.7) - Fixed::lit(4.5) + Fixed::lit(-0.2));

    struct Case {
        std::string from;
        std::string to;
    };
    const std::vector<Case> bad = {
        {R"("esquema": "necesidades")", R"("esquema": "otra")"},
        {R"("id": "coste_hora")", R"("id": "coste_horas")"},
        {R"("id": "labrar")", R"("id": "volar")"},
        {R"("id": "al_raso")", R"("id": "en_la_luna")"},
        {R"("mes": 12)", R"("mes": 13)"},
        {R"("valor": 35)", R"("valor": 80)"},  // umbral_muy above umbral_algo
        {R"("valor": 16)", R"("valor": 25)"},  // confort_c out of its range
    };
    for (const Case& c : bad) {
        std::string broken = text;
        replace_once(broken, c.from, c.to);
        const NeedsLoadResult r = load_text(broken);
        INFO("change: " << c.from << " -> " << c.to);
        CHECK_FALSE(r);
        CHECK_FALSE(r.error.empty());
    }
}

TEST_CASE("Without the needs the founding keeps the golden hash of before them (ADR 0047)") {
    FoundingOptions off;
    off.needs = false;
    off.zones = false;  // P510: the zones, on in the founding since, are off as before them
    FoundingSetup setup = create_founding(20261211, from_bce(300), kDataDir, off);
    REQUIRE_MESSAGE(setup, setup.error);
    CHECK_FALSE(setup.needs->has_state());
    setup.world->step_days(10 * kDaysPerYear);
    CHECK_FALSE(setup.needs->has_state());
    // The construction of stage 1 (ADR 0043) with siembra_coste_norma 0.40 (P416;
    // 0x53FEBD2F79C6C133 with 0.45, test_golden.cpp); P505 moved it from
    // 0x871826ED82AE9FD7 (the small children change the agenda).
    // 0xFD923027D353D334 until ADR 0067 (the stationary replacement of the herds).
    // 0x0F18D0AE11323182 until P692-P694 (the herd of the house, ADR 0067 §6).
    // 0xE2B512D1A881634A until P704 (the castro decides, ADR 0067 §6.3).
    // 0x26E09CCDF74F1560 until P708 (rebuilding up to the level, ADR 0067 §6.6).
    // 0xFE8BB42E59B606F8 until the QA 1 of the herd (the usual inheritance told, P742; a child's part goes with its house, P747; the castro's day with the 109 and the heads, P741, P744; ADR 0067 §8).
    // 0x0ACC0D7D1BF839A3 until E2a of the economy (the eight classes of the food, new state; ADR 0079).
    // 0xBD7E60BEB35C393D until E2s of the economy (the seed of each crop, P1089; ADR 0079).
    // 0x7BB35E30EB62F93F until P1198 (the spelt sown at 110 kg/ha of clean grain; ADR 0079).
    // 0x6112F50F51B1053A until P1194 (the noise of each crop in four parts, the looks at the field; ADR 0079).
    // 0xA6B861E0E53E57E5 until P1197 (grain and beans eaten together; only the classes change; ADR 0079).
    // 0x0898CAFCAE034629 until E2c (the seed from its own crop and the milk of the day not rationed, P1196; ADR 0079).
    // 0x95335D3C48951C90 until the help between kin is on (E2c-2, P1258; ADR 0079).
    // 0x4330AA8D4FD29550 until the 18 plots moved to the real terrain (P1274, construccion.json).
    // 0xA2947C2418A91FF5 until calidad 0082 (moler as strength work, the lying-in days; P1286, P1287).
    // 0xABB4B5B5BDA05DD7 until calidad 0082c (a woman of another house stays at a birth; Iria's veto).
    // 0x47176C78E1096680 until calidad 0082 e (event 77: the heads slaughtered, P1302).
    // 0x2B337B0EF7431077 until calidad 0082 f (P1353: the works' last advance enters the hash).
    // 0xB49A746B11CDB13B until the mourning of the house (P854-P856).
    // 0xBD144946DB9C860F until colocar (P1487: each hut to its house's best solar, which weighs).
    // 0x561AB762B729B6A1 until colocar's second round (P1603: the year 1 offers the first enclosure).
    // 0x587DE3719D19D6F2 until colocar's QA 6 (P1614: the water by the house's mouths, counted at the founding; P1618).
    // 0xB1694442683A50C1 until the mourning's second delivery (P1548, P1587).
    // 0x81583BE3F2E12F8F until P1629-P1630 (the day of a death in the agenda).
    // 0xAD358A9C3764E040 until the data of the PC sources (0x9E51B1DF92985375 on their branch, before P1629-P1630; the meat and milk by species, the hardness of carrying and herding, P1632-P1633; the shelter to the SSW, P1635; the lying-in by the women of the house, P1637).
    // 0x457698B31B579437 until P1830 (the castro gathered in the croa the evening of each assembly; dominar-el-castro.md §2.1).
    // 0x67B03FA1B06CE5D3 until the danger of 0016 (economia.md §20, P1853-P1856: the hunger by stretches, the conception and the wedding put off, the «terrible» years, the events 181-182).
    CHECK(setup.world->state_hash() == 0x6FBB32A6E6978D12ULL);
}

TEST_CASE("The needs are deterministic and survive save, load and continue (N11)") {
    FoundingSetup a = create_founding(11, from_bce(300), kDataDir);
    FoundingSetup b = create_founding(11, from_bce(300), kDataDir);
    REQUIRE(a);
    REQUIRE(b);
    REQUIRE(a.needs->has_state());
    // Everyone in Castrolandín starts at nivel_inicial; nobody in Alto do Castro has needs.
    for (const PersonId id : a.world->people().living()) {
        const bool here = a.world->people().all()[id - 1].home == a.founded;
        CHECK((a.needs->person(id) != nullptr) == here);
        if (here) CHECK(a.needs->morning_level(id) == a.needs->data().params.initial_level);
    }
    a.world->step_days(200);
    b.world->step_days(200);
    CHECK(a.world->state_hash() == b.world->state_hash());
    CHECK(a.needs->state_hash() == b.needs->state_hash());

    const std::vector<std::byte> save = b.world->save();
    WorldConfig config;
    config.seed = 4242;
    World restored(config);
    const CastroSetup systems = setup_castro(restored, 0, kDataDir);
    REQUIRE(systems);
    restored.step_days(3);  // a world that already ran
    REQUIRE(restored.load(save));
    CHECK(restored.state_hash() == a.world->state_hash());
    a.world->step_days(200);
    restored.step_days(200);
    CHECK(restored.state_hash() == a.world->state_hash());
    CHECK(systems.needs->state_hash() == a.needs->state_hash());
}

TEST_CASE("Tomorrow's weather is the weather of the next day, across the agricultural year (P593)") {
    FoundingSetup a = create_founding(5, from_bce(300), kDataDir);
    REQUIRE(a);
    int storms = 0;
    for (int d = 0; d < 400; ++d) {
        const DayWeather tomorrow = a.needs->weather_tomorrow(*a.world);
        a.world->step_days(1);
        const DayWeather& today = a.needs->weather_today(*a.world);
        // The modifiers of the year are drawn on 1 October: the day before, tomorrow has none.
        if (a.world->date().day_of_year != a.food->data().climate.year_start_day) CHECK(tomorrow == today);
        if (today.rain[agenda_code::kAfternoon] == weather_code::kStorm) ++storms;
    }
    CHECK(storms > 0);
}

TEST_CASE("Rest goes down with work and up with the night, and the readers see the morning (P375, P379)") {
    FoundingSetup setup = create_founding(12, from_bce(300), kDataDir);
    REQUIRE(setup);
    World& world = *setup.world;
    world.step_days(60);
    const NeedsSystem& needs = *setup.needs;
    const Fixed hundred = Fixed::from_int(100);
    int tracked = 0;
    for (const PersonId id : world.people().living()) {
        const NeedsSystem::PersonNeeds* n = needs.person(id);
        if (n == nullptr) continue;
        ++tracked;
        CHECK(n->rest >= Fixed::zero());
        CHECK(n->rest <= hundred);
        CHECK(n->rest >= n->evening_level);  // the night never takes rest away
        CHECK(n->sleep_quality <= Fixed::one());
        CHECK(n->sleep_quality >= needs.data().params.cold_quality_min);
        // The readers of today: the level at the morning slot is the morning's.
        CHECK(needs.level_at(world, id, agenda_code::kMorning) == n->rest);
        CHECK(needs.level_at(world, id, agenda_code::kAfternoon) <= n->rest + hundred);
        const Fixed f = needs.work_factor(world, id, agenda_code::kMorning);
        CHECK(f > Fixed::zero());
        CHECK(f <= Fixed::one());
    }
    CHECK(tracked > 0);
}

TEST_CASE("Someone exhausted works at half, builds worse and only does fixed tasks (P379, P380)") {
    FoundingSetup setup = create_founding(13, from_bce(300), kDataDir);
    REQUIRE(setup);
    World& world = *setup.world;
    world.step_days(30);
    // An adult of Castrolandín.
    PersonId who = kNobody;
    for (const PersonId id : world.people().living()) {
        const Person& p = world.people().all()[id - 1];
        if (p.home == setup.founded && People::age_years(p, world.days_elapsed()) >= 20) {
            who = id;
            break;
        }
    }
    REQUIRE(who != kNobody);
    std::vector<std::byte> save = world.save();
    const std::size_t at = rest_offset(save, who);
    REQUIRE(at > 0);
    put_le(save, at, static_cast<std::uint64_t>(Fixed::from_int(10).raw()), 8);

    WorldConfig config;
    config.seed = 1;
    World tired(config);
    const CastroSetup systems = setup_castro(tired, 0, kDataDir);
    REQUIRE(systems);
    REQUIRE(tired.load(save));
    CHECK(systems.needs->morning_level(who) == Fixed::from_int(10));
    CHECK(systems.needs->work_factor(tired, who, agenda_code::kMorning) == systems.needs->data().params.factor_exhausted);
    CHECK(systems.needs->quality_penalty(tired, who, agenda_code::kMorning) ==
          systems.needs->data().params.grades_exhausted);
    CHECK(systems.needs->accident_risk(tired, who, agenda_code::kMorning) >= systems.needs->data().params.risk_exhausted);

    // The next day the agenda gives them only fixed tasks or rest.
    tired.step_days(1);
    std::vector<std::uint8_t> fixed;
    for (const AgendaDemand& d : systems.agenda->data().demands) fixed.push_back(d.activity);
    for (std::size_t s = agenda_code::kMorning; s < agenda_code::kEvening; ++s) {
        const SlotPlan* plan = systems.agenda->plan(who, s);
        REQUIRE(plan != nullptr);
        const bool ok = plan->activity == agenda_code::kRest ||
                        std::find(fixed.begin(), fixed.end(), plan->activity) != fixed.end();
        CHECK(ok);
    }
    // And the night brings them back up.
    CHECK(*systems.needs->morning_level(who) > Fixed::from_int(10));
}

TEST_CASE("With nobody led, the meals of each person change nothing in the food (N7)") {
    // The same world with the needs on, the food reading them or not: the
    // construction and the agenda see the same rest in both, so any difference
    // could only come from the meals of §4 or the reaping under rain.
    FoundingSetup with = create_founding(14, from_bce(300), kDataDir);
    FoundingSetup blind = create_founding(14, from_bce(300), kDataDir);
    REQUIRE(with);
    REQUIRE(blind);
    blind.food->set_needs(nullptr);
    for (int i = 0; i < 4; ++i) {
        with.world->step_days(kDaysPerYear / 2);
        blind.world->step_days(kDaysPerYear / 2);
        CHECK(with.food->state_hash() == blind.food->state_hash());
    }
    for (const PersonId id : with.world->people().living()) {
        if (with.world->people().all()[id - 1].home != with.founded) continue;
        CHECK_FALSE(with.needs->slept_away(id));
        CHECK(with.food->ate_pct(id) == blind.food->ate_pct(id));
    }
}

TEST_CASE("Whoever ended yesterday exhausted does not do the extra hours of the norm 104 (P409)") {
    FoundingSetup setup = create_founding(13, from_bce(300), kDataDir);
    REQUIRE(setup);
    World& world = *setup.world;
    OrderRequest req;
    req.day = world.days_elapsed() + 1;
    req.kind = kTestFoodNorm;
    req.target = setup.founded;
    req.params = {order_kind::kHarvestEffort, 12, 0, 0};
    REQUIRE(world.submit_test_order(req) != kNoOrder);
    while (world.date().day_of_year < 205) world.step_days(1);
    const std::vector<std::byte> save = world.save();
    std::vector<PersonId> adults;
    for (const PersonId id : world.people().living()) {
        const Person& p = world.people().all()[id - 1];
        if (p.home == setup.founded && People::age_years(p, world.days_elapsed()) >= 16) adults.push_back(id);
    }
    REQUIRE_FALSE(adults.empty());
    // Two copies: everyone wakes at 70; in one they ended yesterday at 10, in the other at 20.
    const auto copy = [&](std::int64_t evening) {
        std::vector<std::byte> bytes = save;
        for (const PersonId id : adults) {
            const std::size_t at = rest_offset(bytes, id);
            REQUIRE(at > 0);
            put_le(bytes, at, static_cast<std::uint64_t>(Fixed::from_int(70).raw()), 8);
            put_le(bytes, at + 8, static_cast<std::uint64_t>(Fixed::from_int(static_cast<std::int32_t>(evening)).raw()), 8);
        }
        return bytes;
    };
    WorldConfig config;
    World tired(config);
    World fine(config);
    const CastroSetup a = setup_castro(tired, 0, kDataDir);
    const CastroSetup b = setup_castro(fine, 0, kDataDir);
    REQUIRE(tired.load(copy(10)));
    REQUIRE(fine.load(copy(20)));
    tired.step_days(1);
    fine.step_days(1);
    const NeedsParams& p = a.needs->data().params;
    const std::int32_t day_minutes = a.agenda->slot_minutes(0, month_of(tired.date().day_of_year)) +
                                     a.agenda->slot_minutes(1, month_of(tired.date().day_of_year));
    const Fixed extra = Fixed::ratio(12 * 60 - day_minutes, 60) * p.cost_per_hour;
    int reapers = 0;
    for (const PersonId id : adults) {
        bool reaps = false;
        for (std::size_t s = 0; s < agenda_code::kEvening; ++s) {
            const SlotPlan* plan = a.agenda->plan(id, s);
            REQUIRE(plan != nullptr);
            CHECK(*plan == *b.agenda->plan(id, s));
            reaps = reaps || a.agenda->data().activities[plan->activity].id == "segar_trillar";
        }
        const Fixed ta = a.needs->person(id)->evening_level;
        const Fixed tb = b.needs->person(id)->evening_level;
        if (!reaps) {
            CHECK(ta == tb);
            continue;
        }
        ++reapers;
        // Unless the day already hit 0, the rested one paid the extra hours and the exhausted one did not.
        if (tb > Fixed::zero()) CHECK(ta - tb == extra);
    }
    CHECK(reapers > 0);
}

// ---- stage A2a (ADR 0049; contract §23-§29)

TEST_CASE("The weather of each day is a pure function of the seed and the year, with the rain of the table") {
    const FoodLoadResult food = load_food(kDataDir);
    REQUIRE(food);
    WorldConfig config;
    config.seed = 99;
    const World world(config);
    // The same year twice, and the first day (1 October) without and with modifiers.
    YearWeather wet;
    wet.year = 5;
    wet.wet = true;
    wet.events = (1U << food_code::kAutumnRain) | (1U << food_code::kHarvestRain);
    const std::vector<DayWeather> plain = weather_year(world, *food.data, 5, nullptr);
    const std::vector<DayWeather> again = weather_year(world, *food.data, 5, nullptr);
    const std::vector<DayWeather> modified = weather_year(world, *food.data, 5, &wet);
    CHECK(plain == again);
    REQUIRE(plain.size() == static_cast<std::size_t>(kDaysPerYear));
    CHECK(plain.front() == modified.front());
    // Over many years without modifiers, the rain days of each month follow the table (+-1.5 days).
    std::array<double, 12> rain{};
    std::array<double, 12> frost{};
    const int years = 120;
    int storms = 0;
    for (int y = 0; y < years; ++y) {
        const std::vector<DayWeather> days = weather_year(world, *food.data, y, nullptr);
        for (std::size_t i = 0; i < days.size(); ++i) {
            const std::int32_t doy = (food.data->climate.year_start_day + static_cast<std::int32_t>(i)) % kDaysPerYear;
            const auto m = static_cast<std::size_t>(month_of(doy));
            rain[m] += days[i].rains() ? 1 : 0;
            frost[m] += days[i].frost ? 1 : 0;
            storms += days[i].rain[0] == weather_code::kStorm ? 1 : 0;
            if (days[i].rains()) {
                CHECK(days[i].streak >= 1);
            } else {
                CHECK(days[i].streak == 0);
            }
        }
    }
    for (std::size_t m = 0; m < 12; ++m) {
        CHECK(std::abs(rain[m] / years - food.data->day_climate[m].rain_days.to_double()) < 1.5);
        CHECK(std::abs(frost[m] / years - food.data->day_climate[m].frost_days.to_double()) < 1.0);
    }
    CHECK(storms > 0);
}

TEST_CASE("The daily weather moves no harvest: the year of the food is the same with and without needs") {
    FoundingOptions off;
    off.needs = false;
    FoundingSetup with = create_founding(21, from_bce(300), kDataDir);
    FoundingSetup without = create_founding(21, from_bce(300), kDataDir, off);
    REQUIRE(with);
    REQUIRE(without);
    std::vector<YearWeather> a;
    std::vector<YearWeather> b;
    for (int i = 0; i < 4; ++i) {
        with.world->step_days(kDaysPerYear);
        without.world->step_days(kDaysPerYear);
        a.push_back(with.food->weather());
        b.push_back(without.food->weather());
    }
    CHECK(a == b);
    const auto weather_events = [](const World& world) {
        std::vector<Event> out;
        for (const Event& e : world.events().events()) {
            if (e.kind == event_kind::kWeather) out.push_back(e);
        }
        return out;
    };
    CHECK(weather_events(*with.world) == weather_events(*without.world));
}

TEST_CASE("Catarros come and go, the ill stay home and someone cares; save and load mid-illness") {
    FoundingSetup a = create_founding(22, from_bce(300), kDataDir);
    FoundingSetup b = create_founding(22, from_bce(300), kDataDir);
    REQUIRE(a);
    REQUIRE(b);
    const NeedsParams& p = a.needs->data().params;
    int colds = 0;
    int bed_days = 0;
    int cared = 0;
    for (int d = 0; d < 2 * kDaysPerYear; ++d) {
        // What the agenda will see: yesterday's state.
        std::vector<PersonId> in_bed;
        for (const PersonId id : a.world->people().living()) {
            if (a.needs->bedridden(id)) in_bed.push_back(id);
        }
        a.world->step_days(1);
        for (const PersonId id : in_bed) {
            if (a.world->people().all()[id - 1].is_dead()) continue;
            ++bed_days;
            for (std::size_t s = 0; s < agenda_code::kSlots; ++s) {
                const SlotPlan* plan = a.agenda->plan(id, s);
                REQUIRE(plan != nullptr);
                CHECK(plan->place == agenda_code::kHome);
            }
            cared += a.agenda->carer_of(id) != kNobody ? 1 : 0;
        }
        for (const PersonId id : a.world->people().living()) {
            const NeedsSystem::PersonNeeds* n = a.needs->person(id);
            if (n == nullptr) continue;
            CHECK(n->wet_min <= p.wet_tolerance_min);
            CHECK(n->wet_excess_min <= p.excess_max_h * 60);
            CHECK(n->weather_mood >= -10);
            CHECK(n->weather_mood <= 5);
            if (n->health == needs_code::kHealthy) CHECK(n->fever_days == 0);
        }
    }
    for (const Event& e : a.world->events().events()) colds += e.kind == event_kind::kCatarro ? 1 : 0;
    CHECK(colds > 10);
    CHECK(bed_days > 0);
    CHECK(cared * 2 >= bed_days);  // most of the ill have someone at home

    // Save on a day with someone ill, load elsewhere, go on: identical.
    b.world->step_days(2 * kDaysPerYear);
    REQUIRE(b.world->state_hash() == a.world->state_hash());
    int extra = 0;
    while (extra < 400) {
        bool ill = false;
        for (const PersonId id : b.world->people().living()) {
            const NeedsSystem::PersonNeeds* n = b.needs->person(id);
            ill = ill || (n != nullptr && n->health != needs_code::kHealthy);
        }
        if (ill) break;
        a.world->step_days(1);
        b.world->step_days(1);
        ++extra;
    }
    REQUIRE(extra < 400);
    const std::vector<std::byte> save = b.world->save();
    WorldConfig config;
    config.seed = 77;
    World restored(config);
    const CastroSetup systems = setup_castro(restored, 0, kDataDir);
    REQUIRE(systems);
    REQUIRE(restored.load(save));
    a.world->step_days(120);
    restored.step_days(120);
    CHECK(restored.state_hash() == a.world->state_hash());
}

TEST_CASE("A version 1 needs block still loads, with everyone dry and healthy") {
    FoundingSetup setup = create_founding(23, from_bce(300), kDataDir);
    REQUIRE(setup);
    setup.world->step_days(3);
    Writer out;
    setup.needs->save(out);
    const std::vector<std::byte> v2 = out.bytes();
    // Rebuild the block as version 1: the same header, then per person the A1 fields only.
    std::vector<std::byte> v1(v2.begin(), v2.begin() + 2);
    v1[1] = std::byte{1};
    Reader in(v2);
    (void)in.u8();
    (void)in.u8();
    Writer head;
    head.u64(in.u64());
    const std::uint32_t count = in.u32();
    head.u32(count);
    for (std::uint32_t i = 0; i < count; ++i) head.u32(in.u32());
    const std::uint32_t people = in.u32();
    head.u32(people);
    std::size_t last_health = 0;
    for (std::uint32_t i = 0; i < people; ++i) {
        const std::uint8_t flags = in.u8();
        head.u8(flags);
        if ((flags & needs_code::kTracked) == 0) continue;
        for (int k = 0; k < 3; ++k) head.i64(in.i64());
        for (int k = 0; k < 3; ++k) head.i32(in.i32());
        head.u8(in.u8());
        head.u8(in.u8());
        (void)in.i32();  // wet_min, 0 in version 1
        (void)in.u8();   // health
        (void)in.i32();  // health_days
        head.i32(0);
        last_health = 2 + head.bytes().size();
        head.u8(0);
        head.i32(0);
        for (int k = 0; k < 6; ++k) (void)in.i32();
        (void)in.u8();
        (void)in.u32();
        (void)in.u8();
        (void)in.i32();
    }
    REQUIRE(in.ok());
    v1.insert(v1.end(), head.bytes().begin(), head.bytes().end());
    WorldConfig config;
    World other(config);
    const CastroSetup systems = setup_castro(other, 0, kDataDir);
    REQUIRE(systems);
    Reader reader(v1);
    REQUIRE(systems.needs->load(reader));
    for (const PersonId id : setup.world->people().living()) {
        const NeedsSystem::PersonNeeds* n = systems.needs->person(id);
        if (n == nullptr) continue;
        CHECK(n->health == needs_code::kHealthy);
        CHECK(n->wet_min == 0);
        CHECK(n->rest == setup.needs->person(id)->rest);
    }
    // A version 1 block with a reserved field set is not version 1.
    std::vector<std::byte> bad = v1;
    REQUIRE(last_health > 0);
    bad[last_health] = std::byte{1};  // health of the last tracked person
    Reader bad_reader(bad);
    CHECK_FALSE(systems.needs->load(bad_reader));
}

TEST_CASE("P403: the mal de pecho comes out of the background mortality, band by band") {
    FoundingSetup setup = create_founding(24, from_bce(300), kDataDir);
    REQUIRE(setup);
    const NeedsSystem& needs = *setup.needs;
    const NeedsParams& p = needs.data().params;
    CHECK(needs.respiratory_share(setup.founded, 0) == p.resp_share_infant);
    CHECK(needs.respiratory_share(setup.founded, 3) == p.resp_share_child);
    CHECK(needs.respiratory_share(setup.founded, 30) == p.resp_share_adult);
    CHECK(needs.respiratory_share(setup.founded, 55) == p.resp_share_mature);
    CHECK(needs.respiratory_share(setup.founded, 80) == p.resp_share_elder);
    // Not where there is no health (Alto do Castro), nor under the test option "sin salud".
    SettlementId other = kNoSettlement;
    for (const Settlement& s : setup.world->settlements().all()) {
        if (s.id != setup.founded) other = s.id;
    }
    CHECK(needs.respiratory_share(other, 30) == Fixed::zero());
    NeedsSystem::TestOptions off;
    off.no_health = true;
    setup.needs->set_test(off);
    CHECK(needs.respiratory_share(setup.founded, 30) == Fixed::zero());
}

TEST_CASE("Hunger of days tires slowly: the night recovers x0.85 from day 7 and x0.7 from day 21 (P502)") {
    NeedsParams params;
    const auto night_gain = [&params](std::int32_t hunger_days) {
        FoundingSetup setup = create_founding(12, from_bce(300), kDataDir);
        REQUIRE(setup);
        World& world = *setup.world;
        world.step_days(30);
        NeedsSystem::TestOptions test;
        test.no_health = true;
        test.hunger_days = hunger_days;
        setup.needs->set_test(test);
        params = setup.needs->data().params;
        world.step_days(1);
        Fixed gain;
        for (const PersonId id : world.people().living()) {
            const NeedsSystem::PersonNeeds* n = setup.needs->person(id);
            if (n == nullptr) continue;
            CHECK(n->rest >= n->evening_level);
            gain += n->rest - n->evening_level;
        }
        return gain;
    };
    const Fixed fed = night_gain(0);
    const Fixed week = night_gain(6);
    const Fixed low = night_gain(7);
    const Fixed mid = night_gain(21);
    REQUIRE(fed > Fixed::from_int(100));
    CHECK(week == fed);  // the first days of hunger are said, but do not tire
    // Within a point of rounding: the fed night x recuperacion_hambre_baja and _media.
    const auto near = [](Fixed a, Fixed b) { return abs(a - b) < Fixed::from_int(1); };
    CHECK(low < fed);
    CHECK(mid <= low);
    CHECK(near(low, fed * params.hunger_low_recovery));
    CHECK(near(mid, fed * params.hunger_mid_recovery));
}
