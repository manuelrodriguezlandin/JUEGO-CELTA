#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <optional>
#include <span>
#include <string>
#include <vector>

#include "doctest.h"
#include "galsim/assembly.hpp"
#include "galsim/calendar.hpp"
#include "galsim/event_kinds.hpp"
#include "galsim/json.hpp"
#include "galsim/scenario.hpp"

using namespace galsim;

#ifndef GALSIM_DATA_DIR
#error "GALSIM_DATA_DIR must point to the repository's data/ folder"
#endif

namespace {

const std::string kDataDir = GALSIM_DATA_DIR;

AssemblyData real_data() {
    AssemblyLoadResult r = load_assembly(kDataDir + "/asamblea.json");
    REQUIRE_MESSAGE(r, r.error);
    return *r.data;
}

// The founding of Castrolandín for `seed`, with its assembly.
FoundingSetup founding(std::uint64_t seed = 42) {
    FoundingSetup setup = create_founding(seed, from_bce(300), kDataDir);
    REQUIRE_MESSAGE(setup, setup.error);
    REQUIRE(setup.assembly != nullptr);
    return setup;
}

// Order for the next assembly of the player's castro.
OrderRequest proposal(const World& world, const AssemblySystem& assembly, std::uint32_t kind,
                      std::vector<std::int64_t> params, std::int64_t insist = 0) {
    OrderRequest r;
    r.day = assembly.next_assembly_day(world, world.days_elapsed());
    r.kind = kind;
    r.target = assembly.player_settlement();
    for (std::size_t i = 0; i < params.size() && i < 3; ++i) r.params[i] = params[i];
    r.params[3] = insist;
    return r;
}

// Steps to the eve of the next assembly.
void to_eve(World& world, const AssemblySystem& assembly) {
    const std::int64_t day = assembly.next_assembly_day(world, world.days_elapsed());
    REQUIRE(day > world.days_elapsed());
    world.step_days(day - 1 - world.days_elapsed());
}

std::string replace_once(std::string text, const std::string& from, const std::string& to) {
    const std::size_t at = text.find(from);
    REQUIRE(at != std::string::npos);
    return text.replace(at, from.size(), to);
}

std::string read_data() {
    const json::ParseResult parsed = json::parse_file(kDataDir + "/asamblea.json");
    REQUIRE(parsed);
    // Re-read as text to edit it.
    std::string text;
    {
        std::FILE* f = std::fopen((kDataDir + "/asamblea.json").c_str(), "rb");
        REQUIRE(f != nullptr);
        char buffer[4096];
        std::size_t n = 0;
        while ((n = std::fread(buffer, 1, sizeof buffer, f)) > 0) text.append(buffer, n);
        std::fclose(f);
    }
    return text;
}

AssemblyLoadResult parse_text(const std::string& text) {
    const json::ParseResult parsed = json::parse(text);
    REQUIRE(parsed);
    return assembly_from_json(*parsed.value);
}

}  // namespace

TEST_CASE("asamblea.json loads with the catalogue of the design") {
    const AssemblyData data = real_data();
    CHECK(data.proposals.size() == 13);
    CHECK(data.phrases.size() == 23);
    CHECK(data.params.proposals_per_assembly == 3);
    CHECK(data.params.inertia == Fixed::lit(0.05));
    CHECK(data.params.min_head_age == 16);
    CHECK(data.indicators[assembly_code::kFewArms] == "pocos_brazos");
    const Proposal* roof = data.find(order_kind::kRoofOrField);
    REQUIRE(roof != nullptr);
    CHECK(roof->id == "techo");
    CHECK(roof->in_season(Season::Spring));
    CHECK_FALSE(roof->in_season(Season::Summer));
    CHECK(roof->options[roof->default_option].id == "a");
    CHECK(roof->options[1].has_reduction);
    CHECK(roof->options[1].reduction[0] == 75);
    const Proposal* oxen = data.find("yunta");
    REQUIRE(oxen != nullptr);
    CHECK(oxen->params[0].neighbour);
    CHECK_FALSE(oxen->options[oxen->default_option].has_params);
    const Proposal* work = data.find(order_kind::kCommonWork);
    REQUIRE(work != nullptr);
    CHECK(work->workdays_per_stretch.size() == 3);
    CHECK(data.phrase(assembly_code::kInertia, assembly_code::kNoWhich, -1) != nullptr);
    CHECK(std::string(data.trust_word(80)) == "mucho");
    CHECK(std::string(data.trust_word(24)) == "nada");
    // Compliance (§3): in favour 0.92; strongly against with no trust, the floor.
    CHECK(data.compliance(Fixed::lit(0.2), 10) == Fixed::lit(0.92));
    CHECK(data.compliance(-Fixed::one(), 0) == data.params.comply_min);
}

TEST_CASE("asamblea.json: broken catalogues are refused with a reason") {
    const std::string text = read_data();
    const auto refused = [](const std::string& bad) {
        const AssemblyLoadResult r = parse_text(bad);
        CHECK_FALSE(r);
        CHECK_FALSE(r.error.empty());
        return r.error;
    };
    // Two defaults.
    refused(replace_once(text, R"({"id": "b", "texto": "Ración prudente", "parametros": [90, 0, 0], "rebaja": [95, 0, 0], "esfuerzo": 0, "riesgo": -0.4, "reparto": 0.2, "necesidad": {"poca_comida": 0.6, "ninos": -0.3}})",
                         R"({"id": "b", "texto": "Ración prudente", "parametros": [90, 0, 0], "por_defecto": true})"));
    // An option equal to the default.
    refused(replace_once(text, R"("parametros": [90, 0, 0], "rebaja": [95, 0, 0])",
                         R"("parametros": [100, 0, 0], "rebaja": [95, 0, 0])"));
    // A reduction equal to its option.
    refused(replace_once(text, R"("parametros": [90, 0, 0], "rebaja": [95, 0, 0])",
                         R"("parametros": [90, 0, 0], "rebaja": [90, 0, 0])"));
    // Out of range.
    refused(replace_once(text, R"("parametros": [90, 0, 0], "rebaja": [95, 0, 0])",
                         R"("parametros": [70, 0, 0], "rebaja": [95, 0, 0])"));
    // A phrase the vote needs is missing.
    refused(replace_once(text, R"("razon": "inercia", "signo": -1)", R"("razon": "inercia", "signo": 1)"));
    // A parameter out of its range, or of another unit.
    refused(replace_once(text, R"("valor": 0.05, "unidad": "postura")", R"("valor": 2, "unidad": "postura")"));
    refused(replace_once(text, R"("valor": 0.05, "unidad": "postura")", R"("valor": 0.05, "unidad": "peso")"));
    // An unknown indicator in a need.
    refused(replace_once(text, R"("necesidad": {"pocos_brazos": 0.5, "poca_comida": 0.2})",
                         R"("necesidad": {"brazos": 0.5})"));
    // A season that does not exist.
    refused(replace_once(text, R"("estaciones": ["otono"])", R"("estaciones": ["otoño"])"));
    // The file as it is loads.
    CHECK(parse_text(text));
}

TEST_CASE("Assemblies meet the day after the founding and on the first day of each season") {
    FoundingSetup setup = founding();
    World& world = *setup.world;
    const AssemblySystem& assembly = *setup.assembly;
    CHECK(assembly.player_settlement() == setup.founded);
    const std::int64_t start = setup.start_day;
    CHECK_FALSE(assembly.is_assembly_day(world, setup.founded, start));
    CHECK(assembly.is_assembly_day(world, setup.founded, start + 1));
    CHECK_FALSE(assembly.is_assembly_day(world, setup.founded, start + 2));
    CHECK(assembly.next_assembly_day(world, start) == start + 1);
    const std::int64_t summer = assembly.next_assembly_day(world, start + 1);
    const std::int32_t year = world.config().start_year;
    CHECK(season_of(date_from_days(year, summer).day_of_year) == Season::Summer);
    CHECK(season_of(date_from_days(year, summer - 1).day_of_year) == Season::Spring);
    // No assemblies of the player's castro anywhere else.
    CHECK_FALSE(assembly.is_assembly_day(world, kNoSettlement, summer));
    // Without proposals the assembly has no state (the golden hashes hold).
    world.step_days(100);
    CHECK_FALSE(assembly.has_state());
    CHECK(assembly.decisions().empty());
}

TEST_CASE("A proposal is voted by the houses as the probe of the eve says") {
    FoundingSetup setup = founding();
    World& world = *setup.world;
    const AssemblySystem& assembly = *setup.assembly;
    const OrderRequest techo = proposal(world, assembly, order_kind::kRoofOrField, {50, 0});
    const AssemblyProbe probe = assembly.probe(world, techo);
    CHECK(probe.decision.outcome != assembly_outcome::kNone);
    const std::uint64_t before = world.state_hash();
    (void)assembly.probe(world, techo);
    CHECK(world.state_hash() == before);  // read-only

    const std::vector<AssemblyHouse> houses = assembly.houses(world, techo.day);
    REQUIRE_FALSE(houses.empty());
    CHECK(probe.decision.votes.size() == houses.size());
    for (const AssemblyHouse& house : houses) {
        const Person& head = world.people().all()[house.head - 1];
        CHECK(People::age_years(head, techo.day) >= 16);
        CHECK(house.weight >= Fixed::one());
        CHECK(house.weight <= Fixed::lit(2.5));
        CHECK(house.trust >= 40);
        CHECK(house.trust <= 70);
        CHECK(house.arms <= house.members);
        // Roofless the first year (P91 substitute).
        CHECK(house.indicators[assembly_code::kRoofless] == Fixed::one());
        // The head is the eldest man of the house, if there is one of age.
        for (const PersonId id : world.people().living()) {
            const Person& p = world.people().all()[id - 1];
            if (p.home != setup.founded || setup.agenda->household_of(id) != house.house) continue;
            if (p.sex == Sex::Male && People::age_years(p, techo.day) >= 16) {
                CHECK(head.sex == Sex::Male);
                CHECK(head.birth_day <= p.birth_day);
            }
        }
    }
    for (const HouseVote& v : probe.decision.votes) {
        CHECK(v.posture >= -Fixed::one());
        CHECK(v.posture <= Fixed::one());
        CHECK(v.reasons[0].reason != assembly_code::kNoReason);
        CHECK(assembly.data().phrase(v.reasons[0].reason, v.reasons[0].which, v.reasons[0].sign) != nullptr);
        CHECK(v.trust_lost == 0);  // nobody insisted
    }

    const OrderId id = world.submit_order(techo);
    REQUIRE(id != kNoOrder);
    world.step_days(1);
    REQUIRE(assembly.decisions().size() == 1);
    AssemblyDecision voted = assembly.decisions()[0];
    CHECK(voted.order == id);
    voted.order = kNoOrder;
    CHECK(voted == probe.decision);
    const Order* order = world.orders().find(id);
    REQUIRE(order != nullptr);
    const bool approved =
        voted.outcome == assembly_outcome::kPassed || voted.outcome == assembly_outcome::kReduced;
    CHECK((order->status == OrderStatus::kApplied) == approved);
    if (voted.outcome == assembly_outcome::kPassed) CHECK(voted.approved[0] == 50);
    if (voted.outcome == assembly_outcome::kReduced) CHECK(voted.approved[0] == 75);
    CHECK(assembly.norms().size() == (approved ? 1U : 0U));
    bool logged = false;
    for (const Event& e : world.events().events()) {
        if (e.kind == event_kind::kProposalResult && e.subject == id) {
            logged = true;
            CHECK(event_kind::proposal_kind_of(e.value) == order_kind::kRoofOrField);
            CHECK(event_kind::proposal_outcome_of(e.value) == voted.outcome);
        }
    }
    CHECK(logged);
    CHECK(setup.assembly->has_state());
}

TEST_CASE("The assembly rejects what it cannot vote, with the reason of the contract") {
    FoundingSetup setup = founding();
    World& world = *setup.world;
    const AssemblySystem& assembly = *setup.assembly;
    const auto reason_of = [&](const OrderRequest& r) { return assembly.probe(world, r).reason; };
    using namespace order_reason;
    // Out of season: the summer harvest effort in spring.
    CHECK(reason_of(proposal(world, assembly, order_kind::kHarvestEffort, {12, 0})) == kNotPossible);
    // The default option ("lo que harían sin ti") and amounts off the catalogue.
    CHECK(reason_of(proposal(world, assembly, order_kind::kRoofOrField, {100, 0})) == kInvalidParams);
    CHECK(reason_of(proposal(world, assembly, order_kind::kRoofOrField, {60, 0})) == kInvalidParams);
    CHECK(reason_of(proposal(world, assembly, order_kind::kRoofOrField, {50, 0, 1})) == kInvalidParams);
    CHECK(reason_of(proposal(world, assembly, order_kind::kRoofOrField, {50, 0}, 2)) == kInvalidParams);
    // Not the player's castro.
    OrderRequest other = proposal(world, assembly, order_kind::kRoofOrField, {50, 0});
    other.target = setup.mother;
    CHECK(reason_of(other) == kInvalidTarget);
    // Not an assembly day.
    OrderRequest later = proposal(world, assembly, order_kind::kRoofOrField, {50, 0});
    later.day += 1;
    CHECK(reason_of(later) == kNotPossible);
    // The oxen: asked to a neighbouring castro, not to oneself.
    CHECK(reason_of(proposal(world, assembly, order_kind::kBorrowOxen, {setup.founded, 21, 10})) == kInvalidTarget);
    CHECK(reason_of(proposal(world, assembly, order_kind::kBorrowOxen, {99, 21, 10})) == kInvalidTarget);
    const std::uint32_t oxen = reason_of(proposal(world, assembly, order_kind::kBorrowOxen, {setup.mother, 21, 10}));
    CHECK((oxen == kNone || oxen == kPostponed || oxen == kDeclined));
    // Room: one of each kind, three at most.
    REQUIRE(world.submit_order(proposal(world, assembly, order_kind::kRoofOrField, {50, 0})) != kNoOrder);
    CHECK(reason_of(proposal(world, assembly, order_kind::kRoofOrField, {0, 0})) == kNoRoom);
    REQUIRE(world.submit_order(proposal(world, assembly, order_kind::kRationing, {90, 0, 0})) != kNoOrder);
    REQUIRE(world.submit_order(proposal(world, assembly, order_kind::kSpringSowing, {85, 15, 100})) != kNoOrder);
    CHECK(reason_of(proposal(world, assembly, order_kind::kBorrowOxen, {setup.mother, 21, 10})) == kNoRoom);
    const OrderId fourth = world.submit_order(proposal(world, assembly, order_kind::kBorrowOxen, {setup.mother, 21, 10}));
    world.step_days(1);
    CHECK(assembly.decisions().size() == 3);
    const Order* rejected = world.orders().find(fourth);
    REQUIRE(rejected != nullptr);
    CHECK(rejected->status == OrderStatus::kRejected);
    CHECK(rejected->reason == kNoRoom);
    // The assembly is over: dilemmas still have no system.
    OrderRequest dilemma;
    dilemma.day = world.days_elapsed() + 1;
    dilemma.kind = order_kind::kDilemmaSpringGap;
    const OrderId d = world.submit_order(dilemma);
    world.step_days(1);
    CHECK(world.orders().find(d)->reason == kNoSystemYet);
}

TEST_CASE("Insisting costs trust in the houses against, and it counts for the next proposals") {
    // Look for a seed where some house is against the roof-or-field "c" option.
    for (std::uint64_t seed = 42; seed < 52; ++seed) {
        FoundingSetup setup = founding(seed);
        World& world = *setup.world;
        const AssemblySystem& assembly = *setup.assembly;
        const OrderRequest insisted = proposal(world, assembly, order_kind::kRoofOrField, {0, 0}, 1);
        const AssemblyProbe probe = assembly.probe(world, insisted);
        const AssemblyProbe quiet = assembly.probe(world, proposal(world, assembly, order_kind::kRoofOrField, {0, 0}));
        CHECK(probe.decision.voice > quiet.decision.voice);
        std::int32_t lost = 0;
        for (const HouseVote& v : probe.decision.votes) {
            const bool against = v.posture < -assembly.data().params.neutral_band;
            CHECK((v.trust_lost > 0) == (against && v.trust > 0));
            CHECK(v.trust_lost <= 15);
            lost += v.trust_lost;
        }
        if (lost == 0) continue;

        // The rationing probe after the insisted proposal sees the lower trust.
        const OrderRequest next = proposal(world, assembly, order_kind::kRationing, {90, 0, 0});
        const AssemblyProbe alone = assembly.probe(world, next);
        REQUIRE(world.submit_order(insisted) != kNoOrder);
        const AssemblyProbe after = assembly.probe(world, next);
        Fixed trust_alone;
        Fixed trust_after;
        for (const HouseVote& v : alone.decision.votes) trust_alone += Fixed::from_int(v.trust);
        for (const HouseVote& v : after.decision.votes) trust_after += Fixed::from_int(v.trust);
        CHECK(trust_after == trust_alone - Fixed::from_int(lost));

        world.step_days(1);
        REQUIRE(assembly.decisions().size() == 1);
        std::size_t changes = 0;
        for (const Event& e : world.events().events()) {
            if (e.kind != event_kind::kTrustChange) continue;
            ++changes;
            CHECK(event_kind::trust_delta(e.value) < 0);
            CHECK(event_kind::trust_cause_of(e.value) == event_kind::trust_cause::kInsisted);
            const std::optional<std::int32_t> now = assembly.trust_of(e.subject);
            REQUIRE(now.has_value());
        }
        CHECK(changes > 0);
        // Every member of a house carries its trust.
        for (const HouseVote& v : assembly.decisions()[0].votes) {
            CHECK(assembly.trust_of(v.head) == v.trust - v.trust_lost);
            CHECK(assembly.trust_of(v.house) == v.trust - v.trust_lost);
        }
        return;
    }
    FAIL("no seed with a house against option c");
}

TEST_CASE("Assembly: deterministic, and save -> load -> continue is identical") {
    const auto play = [](World& world, const AssemblySystem& assembly, SettlementId mother) {
        REQUIRE(world.submit_order(proposal(world, assembly, order_kind::kRoofOrField, {0, 0}, 1)) != kNoOrder);
        REQUIRE(world.submit_order(proposal(world, assembly, order_kind::kBorrowOxen, {mother, 21, 10})) != kNoOrder);
        world.step_days(2);
        to_eve(world, assembly);
        REQUIRE(world.submit_order(proposal(world, assembly, order_kind::kHarvestStore, {8, 0, 1}, 1)) != kNoOrder);
    };
    FoundingSetup a = founding(7);
    FoundingSetup b = founding(7);
    play(*a.world, *a.assembly, a.mother);
    play(*b.world, *b.assembly, b.mother);
    CHECK(a.world->state_hash() == b.world->state_hash());

    // Saved on the eve, with a proposal pending, and loaded into a fresh world.
    const std::vector<std::byte> save = a.world->save();
    World copy(a.world->config());
    const CastroSetup systems = setup_castro(copy, 0, kDataDir);
    REQUIRE_MESSAGE(systems, systems.error);
    REQUIRE(copy.load(std::span<const std::byte>(save)));
    CHECK(copy.state_hash() == a.world->state_hash());
    CHECK(systems.assembly->player_settlement() == a.founded);
    a.world->step_days(200);
    copy.step_days(200);
    CHECK(a.assembly->decisions().size() == 3);
    CHECK(copy.state_hash() == a.world->state_hash());
    CHECK(systems.assembly->decisions().size() == 3);
    CHECK(systems.assembly->decisions().back() == a.assembly->decisions().back());
}
