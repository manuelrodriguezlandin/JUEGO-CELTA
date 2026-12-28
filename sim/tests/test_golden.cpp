// Cross-platform "golden" test (docs/decisiones/0005-determinismo-estricto.md).
//
// A fixed scenario is simulated and its state hash compared with a stored value.
// CI runs this on Linux (GCC, Clang) and Windows (MSVC): if any platform produces
// a different hash, the simulation is no longer bit-identical across platforms.
// Only update kExpected deliberately, when the scenario itself changes.

#include <doctest.h>

#include <cstdint>
#include <memory>
#include <vector>

#include "galsim/event_kinds.hpp"
#include "galsim/fixed.hpp"
#include "galsim/scenario.hpp"
#include "galsim/world.hpp"
#include "test_systems.hpp"

using namespace galsim;

namespace {

// Exercises every logic-safe primitive: Fixed arithmetic, chance, normal_fixed,
// uniform_int, per-entity streams, the event log and the people registry.
class GoldenSystem final : public System {
public:
    explicit GoldenSystem(const World& world) {
        for (std::uint64_t i = 0; i < kEntities; ++i) {
            rngs_.push_back(world.stream(100 + i));
            values_.push_back(Fixed::from_int(static_cast<std::int32_t>(i)));
        }
    }
    std::string_view name() const noexcept override { return "golden"; }
    void on_day(World& world) override {
        const Fixed seasonal = Fixed::ratio(world.date().day_of_year, kDaysPerYear);
        for (std::size_t i = 0; i < kEntities; ++i) {
            Rng& rng = rngs_[i];
            Fixed v = values_[i];
            v += rng.normal_fixed(Fixed::zero(), Fixed::lit(0.1));
            if (rng.chance(Fixed::lit(0.01) + seasonal * Fixed::lit(0.02))) {
                v = v * Fixed::lit(0.9) / Fixed::lit(1.1);
                world.record_event(event_kind::kTestFirst + 10, static_cast<std::uint32_t>(i + 1), 0,
                                   v.raw());
            }
            v -= Fixed::ratio(rng.uniform_int(0, 3), 1000);
            values_[i] = v;
        }
        // People: rare births to adult women and rare deaths, in id order.
        const auto living = world.people().living();
        const std::vector<PersonId> snapshot(living.begin(), living.end());
        Rng& rng = rngs_.front();
        for (const PersonId id : snapshot) {
            const Person& person = *world.people().find(id);
            if (rng.chance(Fixed::lit(0.0001))) {
                world.record_death(id, 1);
            } else if (person.sex == Sex::Female && People::age_years(person, world.days_elapsed()) >= 16 &&
                       rng.chance(Fixed::lit(0.0008))) {
                world.record_birth(rng.chance(Fixed::lit(0.5)) ? Sex::Female : Sex::Male, id);
            }
        }
    }
    std::uint64_t state_hash() const noexcept override {
        std::uint64_t h = kHashSeed;
        for (Fixed v : values_) {
            h = hash_mix(h, static_cast<std::uint64_t>(v.raw()));
        }
        return h;
    }

private:
    static constexpr std::size_t kEntities = 64;
    std::vector<Rng> rngs_;
    std::vector<Fixed> values_;
};

}  // namespace

TEST_CASE("Golden scenario has the same hash on every platform") {
    WorldConfig config;
    config.seed = 20261208;
    config.start_year = from_bce(300);
    World world(config);
    world.add_system(std::make_unique<testing::RandomWalkSystem>(world));
    world.add_system(std::make_unique<GoldenSystem>(world));
    for (std::int32_t i = 0; i < 20; ++i) {
        REQUIRE(world.add_founder(-(10 + 2 * i) * kDaysPerYear - i, i % 2 == 0 ? Sex::Female : Sex::Male) != kNobody);
    }
    world.step_days(20 * kDaysPerYear);
    INFO("people = " << world.people().size() << ", living = " << world.people().living().size());
    CHECK(world.people().size() > 20);

    constexpr std::uint64_t kExpected = 0xD256B426E47B2C7EULL;
    INFO("golden hash = " << world.state_hash());
    CHECK(world.state_hash() == kExpected);
}

#ifndef GALSIM_DATA_DIR
#error "GALSIM_DATA_DIR must point to the repository's data/ folder"
#endif

// The background demography with the real data: catches platform differences in
// the data parser, Fixed arithmetic, the demography rules and the names drawn.
// Update kExpected deliberately when data/demografia.json, data/nombres.json,
// data/epocas.json or the demography or naming rules change.
// Last update: a newborn never gets the name of the parent of its sex while
// the list has another (ADR 0030; before, ADR 0018 and ADR 0015).
TEST_CASE("Golden castro with the background demography has the same hash on every platform") {
    WorldConfig config;
    config.seed = 20261209;
    config.start_year = from_bce(300);
    World world(config);
    const CastroSetup setup = setup_castro(world, 150, GALSIM_DATA_DIR);
    REQUIRE_MESSAGE(setup, setup.error);
    world.step_days(30 * kDaysPerYear);
    INFO("people = " << world.people().size() << ", living = " << world.people().living().size());
    CHECK(world.people().size() > 150);

    constexpr std::uint64_t kExpected = 0x723A8AF20AD760A9ULL;
    INFO("golden hash = " << world.state_hash());
    CHECK(world.state_hash() == kExpected);
}

// Two settlements with the real demography data: partners from the other castro,
// moves and the settlement registry must also match on every platform. Update
// kExpected deliberately when data/demografia.json or the demography or
// settlement rules change. Last update: pairing rules of ADR 0018.
TEST_CASE("Golden pair of settlements has the same hash on every platform") {
    WorldConfig config;
    config.seed = 20261211;
    config.start_year = from_bce(300);
    World world(config);
    const DemographyLoadResult params = load_demography(GALSIM_DATA_DIR "/demografia.json");
    REQUIRE_MESSAGE(params, params.error);
    auto* demography =
        static_cast<DemographySystem*>(world.add_system(std::make_unique<DemographySystem>(*params.params)));
    const SettlementId alto = world.add_settlement("Alto do Castro", -150 * kDaysPerYear);
    const SettlementId landin = world.add_settlement("Castrolandín", 0, alto);
    demography->add_population(world, 42, alto);
    demography->add_population(world, 28, landin);
    world.step_days(30 * kDaysPerYear);
    std::size_t moves = 0;
    for (const Event& e : world.events().events()) moves += e.kind == event_kind::kMove ? 1U : 0U;
    INFO("people = " << world.people().size() << ", living = " << world.people().living().size()
                     << ", moves = " << moves);
    CHECK(moves > 0);

    constexpr std::uint64_t kExpected = 0xDDC7DE8936E4EE36ULL;
    INFO("golden hash = " << world.state_hash());
    CHECK(world.state_hash() == kExpected);
}

// The starting situation of the game (ADR 0009/0010): decades of history of Alto
// do Castro, the departure of whole families and ten years of both castros.
// Update kExpected deliberately when the data, the demography, the naming or the
// founding rules, the daily agenda, the food, the skills, the construction or
// the needs or the zones change. Last update: P592 (ADR 0059): a house whose
// acorn store is full stops going to the oak zone and eats the overflow the
// next day as wild food (before: 0xD53FC38867F79335). Before: P510-P512: the zones
// count from the founding (the woodpile burns every night; short of wood,
// people go for it in the afternoon and some houses burn poor fire, which the
// needs feel; the works take clay from the pile; the oak zones bring acorns),
// and wood is gathered at 0.4-0.8 loads an hour. Without the zones the hash is
// the one before, 0x1A26C940B4E182EF (checked below). Before: P505 (small children never alone by day:
// someone of the house at home, near home, a kinswoman or someone put to
// "cuidar", morning and afternoon, which moves the slots of a few people
// every day; its draws use purpose 7 of the agenda stream, after the zones;
// without the needs 0xFD923027D353D334, without the construction
// 0x8ADDEF38970DEB08, without the skills 0xD2B3D2C9BEA646CC). P502 (hunger
// that tires) does not move it: nobody is hungry 7 days in these ten years.
// Before: 0xD7B73226686939C3, P415-P419 (ADR 0049, 0050): the parts of
// P403 as measured, siembra_coste_norma 0.40 (without the needs:
// 0x871826ED82AE9FD7), a night awake costs, the mal de pecho drawn on each
// day of fever, and orphan siblings under age live with their nearest adult
// kin (K11). Before: 0x55A69332AFCCB040, P411-P412 (ADR 0049): less mal de pecho from
// 50 years on and "construir" goes back home with rain (postponed only with a
// storm). Before: 0x02ECFAAEDFBF57A6, ADR 0049, the needs of stage A2a (the weather
// of each slot, getting wet and drying, catarros with contagion in the house,
// the chest illness taken out of the background mortality, P403): rain moves
// slots of the agenda, the sick stay in bed and the demography draws again
// the deaths it lets off. The weather of the food year is unchanged
// (test_needs.cpp). Before: 0xA92DBCF74804E1A1, ADR 0047, the needs of stage A1 (rest and the
// cold of the night of everyone in Castrolandín, data/necesidades.json): a new
// system with state, and the rest at the start of each slot lowers the hours
// and quality of the huts, which moves the agenda of a few days after. Before:
// 0x53FEBD2F79C6C133 (ADR 0043), which the founding without the needs still
// gives (test_needs.cpp). Before that: ADR 0043, the construction of stage 1 in Castrolandín
// (huts, shelters, repairs, where each house sleeps and the norm 100, which
// moves field slots to the hut and sows less; data/construccion.json and the
// "obra" conditions of actividades.json), with siembra_coste_norma 0.45 (P368;
// 0xFA444688D7078B11 with 0.5). Before: 0x5B26BCECD43FA54E (ADR 0037,
// calibration of the skills), which the founding without the construction
// still gives (test_construction.cpp). With the skills off too the hash is
// that of ADR 0035, 0x8D44877F655D023D (test_skills.cpp); with the agenda and
// the food off too, 0x679AD7EC666082AA (test_agenda.cpp).
// ADR 0067 (H1.5): the births make up exactly for the default selection
// (stationary replacement, P123), so the herds no longer lose 1 - (1 - s^2)
// a year; every founding with food changes. Before: 0x5CB7326155FAAA33.
// P692-P694 (ADR 0067 §6): the herd of the house (the castro's level, who
// inherits without the usual heirs, the dowries and the rebuilding below the
// level) is new state of the food, and the rebuilding changes the meat and the
// herds; every founding with food changes. Before: 0x241475C8A87710B4.
// P704 (ADR 0067 §6.3): the castro, not the house, decides who rebuilds, it
// slaughters its surplus above 120 % and the report is one line per castro;
// every founding with food changes. Before: 0x1A5620B325932EBB.
// QA 1 of the herd (ADR 0067 §8): the usual inheritance is told (event 73,
// P742), a child's part goes with its house and is never told (P747), and
// the castro's events of a slaughter day carry the norm 109 and the heads
// left (P741, P744). Before: 0xB93807FB362F36D5.
// E2a of the economy (ADR 0079, economia.md §16.2): the food of each share is
// split into eight classes, new state of the food; the ledger, the deaths and
// every event are the same as before, bit for bit (E-M18, 200 seeds). Before:
// 0x76CE1B238171D744 (without the zones, 0x0CAF4C0C4B15555C).
// E2s (ADR 0079, P1089): the seed of each crop (cultivos.json, Columela II
// 9-10): the millets keep 8 kg/ha instead of 140, which goes to the food;
// everything after the first spring sowing changes. Before:
// 0x8D094B20DE556435 (without the zones, 0xFDB1C2926DD59932).
// P1198 (Iria, ADR 0079): the seed of the spelt in clean grain, 110 kg/ha
// instead of 150; 40 kg/ha more go to the food from the first winter sowing.
// Before: 0xBBBF106FB800CC59 (without the zones, 0x6703EB596C805012).
// P1194 (ADR 0079): the looks at the field: the house's noise of each crop is
// drawn in four parts from the same stream (the same spread, other draws).
// Before: 0xC3ABF7FFB2F33DA7 (without the zones, 0x28B28EC781BA1362).
// The QA of the E2 (ADR 0079, P1197): grain and beans eaten together, in
// proportion, and the beans with their whole part in the founding mix; only
// the classes change (the ledger, the deaths and the events are the same).
// Before: 0xA5D6A2FF294B6A78 (without the zones, 0x55B1C0666F2D3F9C).
// E2c (ADR 0079, §16.2, P1196): the seed of a crop only from the grain of that
// crop (or the house sows less), and the milk of the day eaten before
// rationing, what is left of it spoiling. Before: 0x06E98E1A2402F031
// (without the zones, 0x0498901072E4C0F4).
// P1274 (Xoán, construccion.json): 18 building plots moved to the real
// terrain of Castrolandín. Before: 0xF4F8F7BA6B3748DE (without the zones,
// 0x07DA954CE1B5FFC6).
// P1301 (calidad 0082 §4, necesidades.json): getting soaked counts half in the
// temperate and warm months (mojado_templada 0,6 -> 0,3, mojado_calida 0,3 ->
// 0,15): fewer catarros out of winter. Before: 0x97B32EF4577E7C21 (without
// the zones, 0x315453F39FAD052B).
// Colocar (construccion.md §5.8, P1480-P1489): each hut goes to its house's first marked solar
// instead of the first free one (P1487), and the solar weighs: the workdays of levelling and
// hauling of the hut, the wood of the high-use months and a turn of water now and then. Every
// founding with construction changes; with FoundingOptions::sites off it is the hash of before,
// bit for bit (checked below). Before, with the mourning: 0xC1812A82A9CE1411 (without the zones,
// 0xD76AF4ECD73E22A5); colocar alone (without the mourning) gave 0xD4D5287ADA625FFE.
// Colocar, second round (P1603-P1604): in the year 1 only the 13 solars of the first enclosure are
// offered (the houses alone take worse ones; the shelters go first to the solars not offered yet),
// and a begun hut moved by order 404 starts again (no order here). Before: 0xC3BE5873CF6F502D
// (without the zones, 0x0B8D274F4996A319).
TEST_CASE("Golden founding of Castrolandín has the same hash on every platform") {
    FoundingSetup setup = create_founding(20261211, from_bce(300), GALSIM_DATA_DIR);
    REQUIRE_MESSAGE(setup, setup.error);
    World& world = *setup.world;
    world.step_days(10 * kDaysPerYear);
    INFO("attempts = " << setup.attempts << ", people = " << world.people().size()
                       << ", living = " << world.people().living().size());
    CHECK(setup.sizes_met);

    // 0xEF83919EE5A3EC34 until calidad 0082 (moler as strength work, the lying-in days and the
    // woman who stays at a birth, the wounded who do not grind; P1286, P1287).
    // 0xB1ACDE253EFE12EE until calidad 0082c (Iria's veto: with no woman of her house, a kinswoman
    // or a neighbour of another house stays with the mother the afternoon of the birth).
    // 0xD65F978DAEA3671C until calidad 0082 e (event 77: the heads slaughtered every slaughter day, P1302).
    // 0xE63C4F24D2AF1B4A until calidad 0082 f (P1353: each work's last day of advance enters the hash;
    // nothing of the simulation changes, only what the hash reads).
    // 0x105530E0FE80C2D5 until the mourning of the house (P854-P856, P1546: the agenda stops the
    // dead's house three days and gathers the castro at its door; with dias_duelo 0 it is still
    // that one, test_mourning.cpp). 0xC1812A82A9CE1411 until colocar (P1487: the hut to the
    // house's best solar, and its weight). 0xC3BE5873CF6F502D until colocar's second round (P1603:
    // the year 1 offers the first enclosure only). 0x56D433B61DB67FE4 until colocar's QA 6 (P1614: the water
    // weighs by the house's mouths, counted at the founding with the construction's houses; P1618: a
    // rotten hut raised where it stood).
    // 0x909268C4138C215D until the mourning's second delivery (the whole house at the rite, P1587;
    // nothing done «meanwhile», P1588; the kin after a birth, P1548; the doors shared, P1584).
    // 0xC6F96E7C6FEFBA34 until P1629-P1630 (Roi, QA of the mourning D2: the day of a death the house
    // does nothing «meanwhile» and «cuidar» stays only with a living child in its charge).
    // 0x410DD642370512D5 until the data of the PC sources (0x6C6CD8CD995EDB1C on their branch, before P1629-P1630; the meat and milk by species, the hardness of carrying and herding, P1632-P1633; the shelter to the SSW, P1635; the lying-in by the women of the house, P1637).
    // 0xEE2D489BF08AB8BF until P1830 (the castro gathered in the croa the evening of each assembly; dominar-el-castro.md §2.1).
    // 0xD336B1B783AF367D until the danger of 0016, economia.md §20: the hunger kills by stretches, the conception and the wedding put off with hunger, the «terrible» years and the events 181-182 of a poor year and a hungry house; P1853-P1856.
    constexpr std::uint64_t kExpected = 0x2A60082B5A185458ULL;
    INFO("golden hash = " << world.state_hash());
    CHECK(world.state_hash() == kExpected);

    // Without the zones, the founding of before P510.
    FoundingOptions no_zones;
    no_zones.zones = false;
    FoundingSetup before = create_founding(20261211, from_bce(300), GALSIM_DATA_DIR, no_zones);
    REQUIRE_MESSAGE(before, before.error);
    before.world->step_days(10 * kDaysPerYear);
    CHECK(before.world->state_hash() == 0x8C70AE1B68F8C115ULL);  // 0x9EC0D0BF4F3732B7 until the danger of 0016 (P1853-P1856), 0x3192147367F0229C until P1830 (the castro gathered in the croa the evening of each assembly; dominar-el-castro.md §2.1), 0x1847A78796B99F09 until the data of the PC sources (P1632-P1637), 0xDCC6A2341F741B08 until P1629-P1630, 0x6EB5533A2002C96A until the mourning's second delivery (P1548, P1587), 0x53D6B133EF5229E0 until colocar's QA 6 (P1614, P1618), 0x0B8D274F4996A319 until colocar's second round (P1603), 0xD76AF4ECD73E22A5 until colocar (P1487), 0x34A5F017ACCA6D73 until the mourning (P854-P856), 0x2C1792CE875B3ED3 until calidad 0082 f (P1353, the works' last advance in the hash), 0x656ACEF681CD273D until calidad 0082 e (event 77, P1302), 0xEC59D1771CF02B31 until calidad 0082c (the birth never alone), 0x6D7E481DF299A152 until calidad 0082 (P1286, P1287), 0x315453F39FAD052B until P1301, 0x07DA954CE1B5FFC6 until P1274, 0x0498901072E4C0F4 until E2c, 0x55B1C0666F2D3F9C until P1197, 0x28B28EC781BA1362 until P1194, 0x6703EB596C805012 until P1198, 0xFDB1C2926DD59932 until E2s, 0x0CAF4C0C4B15555C until E2a (ADR 0079), 0x058583772C68FBE4 until the QA 1 of the herd (ADR 0067 §8), 0xD7E0A0E22FCC5C82 until P704, 0xBEED1CE678C399A8 until P692-P694, 0x1A26C940B4E182EF until ADR 0067

    // Without colocar (FoundingOptions::sites off: the first free solar, no solar weighs), the
    // founding of before, bit for bit: colocar adds no draw nor state of its own.
    FoundingOptions no_sites;
    no_sites.sites = false;
    FoundingSetup first_free = create_founding(20261211, from_bce(300), GALSIM_DATA_DIR, no_sites);
    REQUIRE_MESSAGE(first_free, first_free.error);
    first_free.world->step_days(10 * kDaysPerYear);
    CHECK(first_free.world->state_hash() == 0x6AD8E7FD91554814ULL);  // 0x4D482AC2335B9CC0 until the danger of 0016 (P1853-P1856), 0xB8E1007E224A9CFB until P1830 (the castro gathered in the croa the evening of each assembly; dominar-el-castro.md §2.1), 0x952471892424F032 until the data of the PC sources (P1632-P1637: the meat, the hardness, the lying-in; colocar's shelter does not weigh here), 0xEE65E63087F36B83 until P1629-P1630, 0xC1812A82A9CE1411 until the mourning's second delivery
}
