#include <doctest.h>

#include <string>
#include <vector>

#include "galsim/calendar.hpp"
#include "galsim/event_kinds.hpp"
#include "galsim/farming.hpp"
#include "galsim/scenario.hpp"
#include "galsim/skills.hpp"

using namespace galsim;

namespace {

const std::string kDataDir = GALSIM_DATA_DIR;

SkillsData real_skills() {
    const FarmingLoadResult farming = load_farming(kDataDir);
    REQUIRE_MESSAGE(farming, farming.error);
    const AgendaLoadResult agenda = load_agenda(kDataDir + "/actividades.json", *farming.data);
    REQUIRE_MESSAGE(agenda, agenda.error);
    SkillsLoadResult skills = load_skills(kDataDir + "/habilidades.json", *agenda.data);
    REQUIRE_MESSAGE(skills, skills.error);
    return *skills.data;
}

std::uint8_t activity_code(const AgendaData& data, std::string_view id) {
    const Activity* a = data.find_activity(id);
    REQUIRE(a != nullptr);
    return static_cast<std::uint8_t>(a - data.activities.data());
}

std::uint8_t place_code(const AgendaData& data, std::string_view id) {
    const AgendaPlace* p = data.find_place(id);
    REQUIRE(p != nullptr);
    return static_cast<std::uint8_t>(p - data.places.data());
}

}  // namespace

TEST_CASE("The skills load from data/habilidades.json with their fixed codes and derived tables") {
    const SkillsData data = real_skills();
    REQUIRE(data.skills.size() == skill_code::kFixedSkills);
    CHECK(data.skills[skill_code::kHunting].id == "caza");
    CHECK(data.skills[skill_code::kHealing].id == "curar");
    CHECK(data.find("metal") == skill_code::kMetal);
    CHECK(data.find("no_existe") == skill_code::kNone);
    // Each level costs 60 % more than the one before (P126).
    const SkillDef& field = data.skills[skill_code::kField];
    CHECK(field.cost[1] == Fixed::from_int(80));
    CHECK(field.cost[2] == Fixed::from_int(80) * Fixed::lit(1.6));
    CHECK(field.cost[10] > field.cost[9]);
    // P128 by age.
    CHECK(data.age_factor(10) == Fixed::lit(1.5));
    CHECK(data.age_factor(14) == Fixed::lit(1.25));
    CHECK(data.age_factor(30) == Fixed::one());
    CHECK(data.age_factor(60) == Fixed::lit(0.75));
    // P127: a task of difficulty 2 teaches fully up to level 3, half the 4th
    // and 10 % beyond; nothing at level 10.
    const std::vector<TaskShare> easy{{2, Fixed::one()}};
    CHECK(data.routine(easy, 2) == Fixed::one());
    CHECK(data.routine(easy, 3) == data.curve.routine_next);
    CHECK(data.routine(easy, 4) == data.curve.routine_rest);
    CHECK(data.routine(easy, 10) == Fixed::zero());
    // Unpractised crafts (P176) and practised ones.
    CHECK(data.skills[skill_code::kHunting].practised);
    CHECK_FALSE(data.skills[skill_code::kMetal].practised);
    CHECK_FALSE(data.skills[skill_code::kHealing].forgets);
    CHECK(data.skills[skill_code::kHunting].forgets);
    CHECK_FALSE(data.skills[skill_code::kPottery].start_mix.empty());
    CHECK(data.effects.yield[7] == Fixed::one());
}

TEST_CASE("Each activity of the agenda is weighed by its main skill (P136)") {
    const FarmingLoadResult farming = load_farming(kDataDir);
    REQUIRE(farming);
    const AgendaLoadResult agenda = load_agenda(kDataDir + "/actividades.json", *farming.data);
    REQUIRE(agenda);
    const SkillsData data = real_skills();
    const AgendaData& a = *agenda.data;
    const std::uint8_t hunt = activity_code(a, "cazar_pescar");
    CHECK(data.main_skill(0, hunt, place_code(a, "bosque")) == skill_code::kHunting);
    CHECK(data.main_skill(1, hunt, place_code(a, "rio_fuente")) == skill_code::kFishing);
    // Minding children teaches healing only a quarter of the time: no main skill.
    CHECK(data.main_skill(0, activity_code(a, "cuidar"), place_code(a, "casa")) == skill_code::kNone);
    // In the evening, caring is cooking.
    CHECK(data.main_skill(2, activity_code(a, "cuidar"), place_code(a, "casa")) == skill_code::kCooking);
    CHECK(data.main_skill(0, activity_code(a, "construir"), place_code(a, "croa")) == skill_code::kBuilding);
    CHECK(data.main_skill(0, activity_code(a, "descansar"), place_code(a, "casa")) == skill_code::kNone);
    CHECK(data.main_skill(0, activity_code(a, "acarrear"), place_code(a, "rio_fuente")) == skill_code::kNone);
    CHECK(data.main_skill(0, activity_code(a, "acarrear"), place_code(a, "bosque")) == skill_code::kWood);
}

TEST_CASE("The founders arrive with the levels of their life and someone who heals (P139)") {
    FoundingSetup setup = create_founding(42, from_bce(300), kDataDir);
    REQUIRE_MESSAGE(setup, setup.error);
    REQUIRE(setup.skills != nullptr);
    CHECK(setup.skills->has_state());
    CHECK(setup.skills->enabled_for(setup.founded));
    CHECK_FALSE(setup.skills->enabled_for(setup.mother));
    const World& world = *setup.world;
    const std::int64_t today = world.days_elapsed();
    bool heals = false;
    int adult_men = 0;
    int men_who_hunt = 0;
    for (const PersonId id : world.people().living()) {
        const Person& p = world.people().all()[id - 1];
        if (p.home != setup.founded) {
            CHECK_FALSE(setup.skills->tracked(id));
            continue;
        }
        REQUIRE(setup.skills->tracked(id));
        const std::int64_t age = People::age_years(p, today);
        heals = heals || setup.skills->level(id, skill_code::kHealing) >= 4;
        for (std::size_t k = 0; k < skill_code::kFixedSkills; ++k) {
            const std::int32_t level = setup.skills->level(id, k);
            CHECK(level >= 0);
            CHECK(level <= skill_code::kMaxLevel);
            CHECK(setup.skills->best_level(id, k) == level);
            // Nothing before the starting age of the skill.
            if (age <= setup.skills->data().skills[k].start_age) CHECK(level == 0);
        }
        for (std::size_t a = 0; a < skill_code::kAptitudes; ++a) {
            CHECK(setup.skills->talent(id, a) >= setup.skills->data().curve.talent_min);
            CHECK(setup.skills->talent(id, a) <= setup.skills->data().curve.talent_max);
        }
        if (p.sex == Sex::Male && age >= 20) {
            ++adult_men;
            if (setup.skills->level(id, skill_code::kHunting) >= 3) ++men_who_hunt;
        }
    }
    CHECK(heals);
    CHECK(adult_men > 0);
    CHECK(men_who_hunt * 2 >= adult_men);
    // The agenda weighs who knows (P136): factor of the level of the main skill.
    const AgendaData& a = setup.agenda->data();
    for (const PersonId id : world.people().living()) {
        if (!setup.skills->tracked(id)) continue;
        const std::int32_t level = setup.skills->level(id, skill_code::kHunting);
        const Fixed expected = setup.skills->data().curve.agenda_base +
                               setup.skills->data().curve.agenda_per_level * Fixed::from_int(level);
        CHECK(setup.skills->agenda_factor(id, 0, activity_code(a, "cazar_pescar"), place_code(a, "bosque")) == expected);
        CHECK(setup.skills->agenda_factor(id, 0, activity_code(a, "descansar"), place_code(a, "casa")) == Fixed::one());
        break;
    }
}

TEST_CASE("Practice raises the skills and is deterministic") {
    FoundingSetup a = create_founding(7, from_bce(300), kDataDir);
    FoundingSetup b = create_founding(7, from_bce(300), kDataDir);
    REQUIRE(a);
    REQUIRE(b);
    a.world->step_days(2 * kDaysPerYear);
    b.world->step_days(2 * kDaysPerYear);
    CHECK(a.world->state_hash() == b.world->state_hash());
    CHECK(a.skills->state_hash() == b.skills->state_hash());
    CHECK(a.skills->practised_day() == a.world->days_elapsed());
    CHECK_FALSE(a.skills->today().empty());
    // Some level went up with practice, logged with its cause.
    int ups = 0;
    for (const Event& e : a.world->events().between(0, a.world->days_elapsed())) {
        if (e.kind != event_kind::kSkillLevel) continue;
        CHECK(a.skills->tracked(e.subject));
        CHECK(e.object < skill_code::kFixedSkills);
        if ((static_cast<std::uint64_t>(e.value) >> 32) == event_kind::skill_cause::kPractice) ++ups;
    }
    CHECK(ups > 0);
    // Every practice of today comes with hours and a sensible teacher.
    for (const SkillsSystem::Practice& p : a.skills->today()) {
        CHECK(p.hours > Fixed::zero());
        CHECK(p.effective >= Fixed::zero());
        if (p.teacher != kNobody) {
            CHECK(p.teacher != p.person);
            CHECK(a.skills->level(p.teacher, p.skill) >= a.skills->data().curve.master_min_level);
        }
    }
    // Another seed lives another life.
    FoundingSetup c = create_founding(8, from_bce(300), kDataDir);
    REQUIRE(c);
    c.world->step_days(2 * kDaysPerYear);
    CHECK(c.skills->state_hash() != a.skills->state_hash());
}

TEST_CASE("Save, load and continue: the skills go on identically") {
    FoundingSetup setup = create_founding(11, from_bce(300), kDataDir);
    REQUIRE(setup);
    World& original = *setup.world;
    original.step_days(400);
    const std::vector<std::byte> save = original.save();

    WorldConfig config;
    config.seed = 999;  // another seed: the load must overwrite everything
    World restored(config);
    const CastroSetup systems = setup_castro(restored, 0, kDataDir);
    REQUIRE(systems);
    restored.step_days(30);  // a world that already ran
    REQUIRE(restored.load(save));
    CHECK(restored.state_hash() == original.state_hash());
    CHECK(systems.skills->enabled_for(setup.founded));
    original.step_days(2 * kDaysPerYear);
    restored.step_days(2 * kDaysPerYear);
    CHECK(restored.state_hash() == original.state_hash());
    for (const PersonId id : original.people().living()) {
        for (std::size_t k = 0; k < skill_code::kFixedSkills; ++k) {
            CHECK(systems.skills->level(id, k) == setup.skills->level(id, k));
            CHECK(systems.skills->hours(id, k) == setup.skills->hours(id, k));
        }
    }
}

TEST_CASE("Without the skills nothing changes and the system stays out of the hash") {
    FoundingOptions off;
    off.skills = false;
    off.construction = false;  // ADR 0043: the construction off keeps the hashes too
    off.needs = false;         // ADR 0047: and the needs
    off.zones = false;         // P510: and the zones
    FoundingSetup setup = create_founding(5, from_bce(300), kDataDir, off);
    REQUIRE(setup);
    CHECK_FALSE(setup.skills->has_state());
    setup.world->step_days(100);
    CHECK_FALSE(setup.skills->has_state());
    CHECK(setup.skills->today().empty());
    for (const PersonId id : setup.world->people().living()) {
        CHECK_FALSE(setup.skills->tracked(id));
        CHECK(setup.skills->yield_factor(id, skill_code::kField) == Fixed::one());
    }
    // The golden founding without the skills keeps the hash it had before them (ADR 0035).
    FoundingSetup golden = create_founding(20261211, from_bce(300), kDataDir, off);
    REQUIRE(golden);
    golden.world->step_days(10 * kDaysPerYear);
    // 0x8D44877F655D023D until P505 (the small children change the agenda).
    // 0xD2B3D2C9BEA646CC until ADR 0067 (the stationary replacement of the herds).
    // 0x7BA6DEBE57506372 until P692-P694 (the herd of the house, ADR 0067 §6).
    // 0x7F3950D0F2DE2CFE until P704 (the castro decides, ADR 0067 §6.3).
    // 0xB2438BF7F90B26AB until P708 (rebuilding up to the level, ADR 0067 §6.6).
    // 0xD0C9F38F8AB02E5C until the QA 1 of the herd (the usual inheritance told, P742; a child's part goes with its house, P747; the castro's day with the 109 and the heads, P741, P744; ADR 0067 §8).
    // 0xE595384D8CAB2ACF until E2a of the economy (the eight classes of the food, new state; ADR 0079).
    // 0x347378628EC96C69 until E2s of the economy (the seed of each crop, P1089; ADR 0079).
    // 0xEC00682197B68DC6 until P1198 (the spelt sown at 110 kg/ha of clean grain; ADR 0079).
    // 0x63B7A74A2DBCDA8E until P1194 (the noise of each crop in four parts, the looks at the field; ADR 0079).
    // 0xDF1BBD5D9CFC85F3 until P1197 (grain and beans eaten together; only the classes change; ADR 0079).
    // 0xA8A1EB4139CF6202 until E2c (the seed from its own crop and the milk of the day not rationed, P1196; ADR 0079).
    CHECK(golden.world->state_hash() == 0xAB91DB392AFCF98AULL);  // 0x87D3B1873992B1EA until decision 0105 75 a (lending to any house, P1902), 0x670D3A8C4294D725 until the data of the PC sources (P1632-P1637), 0xC1E75DFF80C3652E until the mourning of the house (P854-P856), 0x154FDECADC4F486C until calidad 0082 e (event 77, P1302)
}

TEST_CASE("Forgetting: a year of grace, then a level every three years, never more than two (P131)") {
    // A castro with the skills but no agenda: nobody practises anything.
    WorldConfig config;
    config.seed = 3;
    config.start_year = from_bce(300);
    World world(config);
    CastroOptions options;
    options.skills = true;
    const CastroSetup setup = setup_castro(world, 40, kDataDir, "Castro", options);
    REQUIRE_MESSAGE(setup, setup.error);
    const SkillsData& data = setup.skills->data();
    std::vector<std::vector<std::int32_t>> start;
    const std::vector<PersonId> living(world.people().living().begin(), world.people().living().end());
    for (const PersonId id : living) {
        std::vector<std::int32_t> levels;
        for (std::size_t k = 0; k < data.skills.size(); ++k) levels.push_back(setup.skills->level(id, k));
        start.push_back(levels);
    }
    const std::int64_t grace = data.curve.grace_days;
    const std::int64_t period = data.curve.days_per_level;
    world.step_days(grace + period - 1);  // nothing lost yet
    const auto check_all = [&](std::int32_t lost) {
        for (std::size_t i = 0; i < living.size(); ++i) {
            if (world.people().all()[living[i] - 1].is_dead()) continue;
            for (std::size_t k = 0; k < data.skills.size(); ++k) {
                const std::int32_t expected =
                    data.skills[k].practised && data.skills[k].forgets
                        ? std::max(0, start[i][k] - std::min(lost, data.curve.max_forgotten))
                        : start[i][k];
                CHECK(setup.skills->level(living[i], k) == expected);
                CHECK(setup.skills->best_level(living[i], k) == start[i][k]);
            }
        }
    };
    check_all(0);
    world.step_days(1);
    check_all(1);
    world.step_days(period);
    check_all(2);
    world.step_days(3 * period);
    check_all(2);
}

TEST_CASE("Family for teaching: household, parents, grandparents, siblings, uncles and aunts (P129)") {
    FoundingSetup setup = create_founding(42, from_bce(300), kDataDir);
    REQUIRE(setup);
    const People& people = setup.world->people();
    int checked = 0;
    for (const Person& p : people.all()) {
        if (p.mother == kNobody) continue;
        CHECK(setup.skills->is_family(people, p.id, p.mother));
        const Person& mother = people.all()[p.mother - 1];
        if (mother.mother != kNobody) CHECK(setup.skills->is_family(people, p.id, mother.mother));
        CHECK_FALSE(setup.skills->is_family(people, p.id, p.id));
        ++checked;
    }
    CHECK(checked > 0);
}
