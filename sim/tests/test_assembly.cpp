#include <algorithm>
#include <cstdint>
#include <fstream>
#include <optional>
#include <span>
#include <sstream>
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
    std::ifstream file(kDataDir + "/asamblea.json", std::ios::binary);
    REQUIRE(file);
    std::ostringstream text;
    text << file.rdbuf();
    return text.str();
}

AssemblyLoadResult parse_text(const std::string& text) {
    const json::ParseResult parsed = json::parse(text);
    REQUIRE(parsed);
    return assembly_from_json(*parsed.value);
}

}  // namespace

TEST_CASE("asamblea.json loads with the catalogue of the design") {
    const AssemblyData data = real_data();
    CHECK(data.proposals.size() == 15);  // 100-112, the mountain's 114 (M1b) and what is given out, 115 (E4a, ADR 0092)
    CHECK(data.phrases.size() == 28);  // with the four of the house asked for the 115 (P1750) and the feast's «prepara» (R12)
    CHECK(data.params.proposals_per_assembly == 3);
    CHECK(data.params.inertia == Fixed::lit(0.0));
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
    refused(replace_once(text, R"({"id": "b", "texto": "Ración prudente", "parametros": [90, 0, 0], "rebaja": [95, 0, 0], "texto_rebaja": "la ración se recorta, pero solo un poco", "esfuerzo": 0, "riesgo": -0.4, "reparto": 0.2, "necesidad": {"poca_comida": 0.6, "ninos": -0.3}})",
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
    // A reduction without its words, or words without a reduction (P100).
    refused(replace_once(text, R"(, "texto_rebaja": "la ración se recorta, pero solo un poco")", ""));
    refused(replace_once(text, R"("parametros": [85, 15, 100], "rebaja": null)",
                         R"("parametros": [85, 15, 100], "rebaja": null, "texto_rebaja": "algo")"));
    refused(replace_once(text, R"("razon": "inercia", "signo": -1)", R"("razon": "inercia", "signo": 1)"));
    // A parameter out of its range, or of another unit.
    refused(replace_once(text, R"("valor": 0, "unidad": "postura")", R"("valor": 2, "unidad": "postura")"));
    refused(replace_once(text, R"("valor": 0, "unidad": "postura")", R"("valor": 0.05, "unidad": "peso")"));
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
        // Roofless the first days: 1 - the progress of the house's hut toward
        // habitable (ADR 0043), which arrives 30-60 % done (P37).
        CHECK(house.indicators[assembly_code::kRoofless] > Fixed::zero());
        CHECK(house.indicators[assembly_code::kRoofless] < Fixed::one());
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
            // Every house not in favour pays (P539); an undecided one, half the minimum, at least 1.
            const AssemblyParams& ap = assembly.data().params;
            const bool not_for = v.posture <= ap.neutral_band;
            const bool undecided = not_for && v.posture >= -ap.neutral_band;
            CHECK((v.trust_lost > 0) == (not_for && v.trust > 0));
            CHECK(v.trust_lost <= 15);
            if (undecided && v.trust > 0) {
                CHECK(v.trust_lost == std::min<std::int32_t>(v.trust, std::max(1, (ap.insist_cost_min + 1) / 2)));
            }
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

TEST_CASE("A save of stage 2 (no list of characters) still loads, with the house's character for everyone") {
    FoundingSetup a = founding(7);
    World& world = *a.world;
    REQUIRE(world.submit_order(proposal(world, *a.assembly, order_kind::kRoofOrField, {50, 0})) != kNoOrder);
    world.step_days(2);
    std::vector<std::byte> save = world.save();
    // The list of characters (u32 count and ids) ends the assembly's blob,
    // found by its name (the food comes after it, ADR 0031).
    std::size_t characters = 0;
    std::size_t known = 0;
    for (const PersonId id : world.people().living()) known += a.assembly->trust_of(id).has_value() ? 1U : 0U;
    REQUIRE(known > 0);
    const std::size_t heads = a.assembly->decisions().back().votes.size();
    // Every head of the vote has a character; nobody else had a chance yet.
    characters = heads;
    const std::size_t trailer = 4 + 4 * characters;
    const std::string name = "assembly";
    const auto at = std::search(save.begin(), save.end(), name.begin(), name.end(),
                                [](std::byte b, char c) { return std::to_integer<char>(b) == c; });
    REQUIRE(at != save.end());
    const std::size_t size_at = static_cast<std::size_t>(at - save.begin()) + name.size();
    std::uint64_t size = 0;
    for (std::size_t i = 0; i < 8; ++i) size |= static_cast<std::uint64_t>(std::to_integer<unsigned>(save[size_at + i])) << (8 * i);
    const std::size_t blob_end = size_at + 8 + static_cast<std::size_t>(size);
    REQUIRE(blob_end <= save.size());
    REQUIRE(size > trailer);
    std::uint32_t count = 0;
    for (std::size_t i = 0; i < 4; ++i) {
        count |= static_cast<std::uint32_t>(std::to_integer<unsigned>(save[blob_end - trailer + i])) << (8 * i);
    }
    REQUIRE(count == characters);
    size -= trailer;
    for (std::size_t i = 0; i < 8; ++i) save[size_at + i] = static_cast<std::byte>((size >> (8 * i)) & 0xFFU);
    save.erase(save.begin() + static_cast<std::ptrdiff_t>(blob_end - trailer),
               save.begin() + static_cast<std::ptrdiff_t>(blob_end));

    World old(world.config());
    const CastroSetup systems = setup_castro(old, 0, kDataDir);
    REQUIRE_MESSAGE(systems, systems.error);
    REQUIRE(old.load(std::span<const std::byte>(save)));
    for (const PersonId id : world.people().living()) CHECK(systems.assembly->trust_of(id) == a.assembly->trust_of(id));
    // An id in the list that is not a known person is refused.
    std::vector<std::byte> bad = world.save();
    bad[blob_end - 1] = static_cast<std::byte>(0x7F);
    World refused(world.config());
    REQUIRE(setup_castro(refused, 0, kDataDir));
    CHECK_FALSE(refused.load(std::span<const std::byte>(bad)));
}

TEST_CASE("The head of a house follows ADR 0012 §3; character is the person's, trust the house's (P102, P103)") {
    std::int64_t houses = 0;
    std::int64_t women = 0;
    std::int64_t changed_heads = 0;
    for (const std::uint64_t seed : {3ULL, 11ULL, 42ULL, 77ULL}) {
        FoundingSetup setup = founding(seed);
        World& world = *setup.world;
        const AssemblySystem& assembly = *setup.assembly;
        const AgendaData& agenda = setup.agenda->data();
        const AssemblyParams& p = assembly.data().params;
        std::vector<std::pair<PersonId, std::pair<Fixed, Fixed>>> character;  // head -> (boldness, generosity)
        std::vector<std::pair<PersonId, PersonId>> head_of_member;            // member -> head at the last vote
        for (int a = 0; a < 16; ++a) {  // four years of assemblies
            const std::int64_t day = assembly.next_assembly_day(world, world.days_elapsed());
            REQUIRE(day > 0);
            world.step_days(day - 1 - world.days_elapsed());
            const std::vector<PersonId> house_of = provisional_households(world, agenda.params, setup.demography, day);
            const std::span<const Person> all = world.people().all();
            for (const AssemblyHouse& h : assembly.houses(world, day)) {
                ++houses;
                const Person& head = all[h.head - 1];
                women += head.sex == Sex::Female ? 1 : 0;
                const auto parent_home = [&](const Person& q) {
                    for (const PersonId parent : {q.mother, q.father}) {
                        if (parent != kNobody && !all[parent - 1].is_dead() && house_of[parent - 1] == h.house) return true;
                    }
                    return false;
                };
                // Rule 1: if the house has a man of the eldest generation, the head is the eldest of them.
                PersonId eldest_man = kNobody;
                for (const PersonId id : world.people().living()) {
                    const Person& q = all[id - 1];
                    if (house_of[id - 1] != h.house || q.sex != Sex::Male || People::age_years(q, day) < p.min_head_age ||
                        parent_home(q)) {
                        continue;
                    }
                    if (eldest_man == kNobody || q.birth_day < all[eldest_man - 1].birth_day) eldest_man = id;
                }
                if (eldest_man != kNobody) {
                    CHECK(all[h.head - 1].birth_day == all[eldest_man - 1].birth_day);
                    CHECK(head.sex == Sex::Male);
                } else if (head.sex == Sex::Female && !parent_home(head) &&
                           (setup.demography == nullptr || setup.demography->partner_of(h.head) == kNobody)) {
                    // Rule 2 (a widow or a woman alone of the eldest generation): she still counts as arms.
                    CHECK(agenda.capacity_for(People::age_years(head, day), Effort::Strength) >= p.arms_min_strength);
                }
                CHECK(People::age_years(head, day) >= p.min_head_age);
                // Character: the same for the same person at every assembly.
                const auto found = std::find_if(character.begin(), character.end(),
                                                [&](const auto& entry) { return entry.first == h.head; });
                if (found == character.end()) {
                    character.emplace_back(h.head, std::make_pair(h.boldness, h.generosity));
                } else {
                    CHECK(found->second.first == h.boldness);
                    CHECK(found->second.second == h.generosity);
                }
                // Trust: a new head who lived in a house that voted brings its
                // trust (the house's memory), not a new draw.
                for (const auto& [member, old_head] : head_of_member) {
                    if (member != h.head || old_head == h.head) continue;
                    REQUIRE(assembly.trust_of(member).has_value());
                    CHECK(h.trust == *assembly.trust_of(member));
                    ++changed_heads;
                }
            }
            // A proposal at every assembly, so that the houses are remembered.
            const Season season = season_of(date_from_days(world.config().start_year, day).day_of_year);
            for (const Proposal& prop : assembly.data().proposals) {
                if (!prop.in_season(season)) continue;
                const ProposalOption* option = nullptr;
                for (const ProposalOption& o : prop.options) {
                    if (!o.is_default && option == nullptr) option = &o;
                }
                std::vector<std::int64_t> params;
                for (std::size_t i = 0; i < prop.params.size(); ++i) {
                    params.push_back(prop.params[i].neighbour ? setup.mother : option->params[i]);
                }
                REQUIRE(world.submit_order(proposal(world, assembly, prop.kind, params)) != kNoOrder);
                break;
            }
            world.step_days(1);
            head_of_member.clear();
            for (const AssemblyDecision& d : assembly.decisions()) {
                if (d.day != day) continue;
                for (const HouseVote& v : d.votes) {
                    for (const PersonId id : world.people().living()) {
                        if (id <= house_of.size() && house_of[id - 1] == v.house) head_of_member.emplace_back(id, v.head);
                    }
                }
            }
        }
    }
    MESSAGE("houses " << houses << ", headed by women " << women << ", head changes seen " << changed_heads);
    CHECK(women > 0);
    CHECK(women * 100 < houses * 40);
}

TEST_CASE("When the head dies, his widow heads the house with its trust and her own character (P102, P103)") {
    FoundingSetup setup = founding(42);
    World& world = *setup.world;
    const AssemblySystem& assembly = *setup.assembly;
    const AgendaData& agenda = setup.agenda->data();
    const AssemblyParams& p = assembly.data().params;
    to_eve(world, assembly);
    REQUIRE(world.submit_order(proposal(world, assembly, order_kind::kRationing, {90, 0, 0})) != kNoOrder);
    world.step_days(1);
    REQUIRE(assembly.decisions().size() == 1);
    // A head whose partner lives in the house, can work and has no parent there.
    const std::int64_t today = world.days_elapsed();
    const std::vector<PersonId> house_of = provisional_households(world, agenda.params, setup.demography, today);
    const std::span<const Person> all = world.people().all();
    PersonId head = kNobody;
    PersonId widow = kNobody;
    for (const HouseVote& v : assembly.decisions().front().votes) {
        const PersonId partner = setup.demography->partner_of(v.head);
        if (head != kNobody || partner == kNobody || house_of[partner - 1] != house_of[v.head - 1]) continue;
        const Person& her = all[partner - 1];
        const bool parent_home = (her.mother != kNobody && !all[her.mother - 1].is_dead() &&
                                  house_of[her.mother - 1] == house_of[partner - 1]) ||
                                 (her.father != kNobody && !all[her.father - 1].is_dead() &&
                                  house_of[her.father - 1] == house_of[partner - 1]);
        bool older_man = false;  // another man of the eldest generation would head instead
        for (const PersonId id : world.people().living()) {
            const Person& q = all[id - 1];
            older_man = older_man || (id != v.head && house_of[id - 1] == house_of[v.head - 1] && q.sex == Sex::Male &&
                                      People::age_years(q, today) >= p.min_head_age && q.mother != partner &&
                                      q.father != v.head);
        }
        if (her.sex != Sex::Female || parent_home || older_man ||
            agenda.capacity_for(People::age_years(her, today + 100), Effort::Strength) < p.arms_min_strength) {
            continue;
        }
        head = v.head;
        widow = partner;
    }
    REQUIRE(head != kNobody);
    const std::int32_t trust = *assembly.trust_of(head);
    Fixed boldness;
    for (const AssemblyHouse& h : assembly.houses(world, today + 1)) {
        if (h.head == head) boldness = h.boldness;
    }
    REQUIRE(world.record_death(head));
    to_eve(world, assembly);
    const std::int64_t day = world.days_elapsed() + 1;
    bool seen = false;
    for (const AssemblyHouse& h : assembly.houses(world, day)) {
        if (h.head != widow) continue;
        seen = true;
        CHECK(h.trust == trust);           // the house remembers
        CHECK(h.boldness != boldness);     // her own character, not her husband's
    }
    CHECK(seen);
}

TEST_CASE("The outcome never goes against the count, and each house's reasons go with its vote (P503, P504)") {
    std::size_t votes = 0;
    std::size_t declined = 0;
    for (std::uint64_t seed = 42; seed < 52; ++seed) {
        FoundingSetup setup = founding(seed);
        World& world = *setup.world;
        const AssemblySystem& assembly = *setup.assembly;
        const AssemblyParams& p = assembly.data().params;
        for (const Proposal& proposal_data : assembly.data().proposals) {
            for (const ProposalOption& option : proposal_data.options) {
                if (option.is_default || !option.has_params) continue;
                for (std::int64_t insist = 0; insist <= 1; ++insist) {
                    std::vector<std::int64_t> params;
                    for (std::size_t i = 0; i < proposal_data.params.size(); ++i) {
                        params.push_back(proposal_data.params[i].neighbour ? std::int64_t{setup.mother} : option.params[i]);
                    }
                    const AssemblyProbe probe =
                        assembly.probe(world, proposal(world, assembly, proposal_data.kind, params, insist));
                    // A vote that does not pass carries its reason (postponed, declined).
                    if (probe.reason != order_reason::kNone && probe.reason != order_reason::kPostponed &&
                        probe.reason != order_reason::kDeclined) {
                        continue;
                    }
                    const AssemblyDecision& d = probe.decision;
                    ++votes;
                    Fixed total;
                    Fixed in_favour;
                    Fixed against;
                    Fixed undecided;
                    Fixed undecided_trust;
                    for (const HouseVote& v : d.votes) {
                        total += v.weight;
                        const int side = v.posture > p.neutral_band ? 1 : v.posture < -p.neutral_band ? -1 : 0;
                        if (side > 0) in_favour += v.weight;
                        if (side < 0) against += v.weight;
                        if (side == 0) {
                            undecided += v.weight;
                            undecided_trust += v.weight * Fixed::ratio(v.trust, 100);
                        }
                        // P504: the reasons a house gives go with its vote.
                        int pros = 0;
                        int cons = 0;
                        for (const ShownReason& r : v.reasons) {
                            if (r.reason == assembly_code::kNoReason) continue;
                            pros += r.sign > 0 ? 1 : 0;
                            cons += r.sign < 0 ? 1 : 0;
                            if (r.reason == assembly_code::kTrust && r.sign > 0) CHECK(side >= 0);  // never "Me fío" against
                        }
                        if (side > 0) CHECK(cons == 0);
                        if (side < 0) CHECK(pros == 0);
                        if (side == 0) CHECK((pros <= 1 && cons <= 1));
                    }
                    Fixed pull;
                    if (undecided > Fixed::zero()) {
                        pull = undecided_trust / undecided * p.undecided_pull;
                        if (d.insisted) pull = pull * p.insist_voice;
                        pull = std::min(pull, Fixed::one());
                    }
                    const Fixed pulled = in_favour + undecided * pull;
                    const Fixed majority = p.majority * total;
                    const bool out = d.outcome == assembly_outcome::kPassed || d.outcome == assembly_outcome::kReduced;
                    if (against >= majority && against > Fixed::zero()) CHECK(d.outcome == assembly_outcome::kDeclined);
                    if (out && against > Fixed::zero()) CHECK(against < pulled);
                    if (d.outcome == assembly_outcome::kPassed) CHECK(pulled >= majority);
                    declined += d.outcome == assembly_outcome::kDeclined ? 1U : 0U;
                }
            }
        }
    }
    MESSAGE("votes: " << votes << ", declined: " << declined);
    CHECK(votes > 50);
    CHECK(declined > 0);
}

// P583 and P584 (QA of Uxía, Roi): a house against never shows a reason in
// favour ("Me fío de tu juicio"), an undecided one at most one of each side;
// and without insisting nor another proposal that day, the vote is the probe
// of the eve house by house, posture and reasons included.
TEST_CASE("Houses against give no reason in favour, and the vote repeats the probe house by house (P583, P584)") {
    std::size_t houses = 0;
    std::size_t against_houses = 0;
    std::size_t compared = 0;
    const auto check_reasons = [&](const AssemblyDecision& d, const AssemblyParams& p) {
        for (const HouseVote& v : d.votes) {
            ++houses;
            const int side = v.posture > p.neutral_band ? 1 : v.posture < -p.neutral_band ? -1 : 0;
            against_houses += side < 0 ? 1U : 0U;
            int pros = 0;
            int cons = 0;
            for (const ShownReason& r : v.reasons) {
                if (r.reason == assembly_code::kNoReason) continue;
                pros += r.sign > 0 ? 1 : 0;
                cons += r.sign < 0 ? 1 : 0;
            }
            if (side < 0) CHECK(pros == 0);
            if (side > 0) CHECK(cons == 0);
            if (side == 0) CHECK((pros <= 1 && cons <= 1));
        }
    };
    for (std::uint64_t seed = 100; seed < 130; ++seed) {
        FoundingSetup setup = founding(seed);
        World& world = *setup.world;
        const AssemblySystem& assembly = *setup.assembly;
        const AssemblyParams& p = assembly.data().params;
        // Every option of every proposal, probed (P583 on the probe).
        std::vector<OrderRequest> votable;
        for (const Proposal& proposal_data : assembly.data().proposals) {
            for (const ProposalOption& option : proposal_data.options) {
                if (option.is_default || !option.has_params) continue;
                std::vector<std::int64_t> params;
                for (std::size_t i = 0; i < proposal_data.params.size(); ++i) {
                    params.push_back(proposal_data.params[i].neighbour ? std::int64_t{setup.mother} : option.params[i]);
                }
                const OrderRequest r = proposal(world, assembly, proposal_data.kind, params);
                const AssemblyProbe probe = assembly.probe(world, r);
                if (probe.reason != order_reason::kNone && probe.reason != order_reason::kPostponed &&
                    probe.reason != order_reason::kDeclined) {
                    continue;
                }
                check_reasons(probe.decision, p);
                votable.push_back(r);
            }
        }
        REQUIRE_FALSE(votable.empty());
        // One of them, voted alone without insisting (P584 and P583 on the real vote).
        const OrderRequest chosen = votable[seed % votable.size()];
        const AssemblyProbe probe = assembly.probe(world, chosen);
        const OrderId id = world.submit_order(chosen);
        REQUIRE(id != kNoOrder);
        world.step_days(chosen.day - world.days_elapsed());
        REQUIRE_FALSE(assembly.decisions().empty());
        const AssemblyDecision& voted = assembly.decisions().back();
        REQUIRE(voted.order == id);
        check_reasons(voted, p);
        REQUIRE(voted.votes.size() == probe.decision.votes.size());
        for (std::size_t i = 0; i < voted.votes.size(); ++i) {
            const HouseVote& a = voted.votes[i];
            const HouseVote& b = probe.decision.votes[i];
            CHECK(a.house == b.house);
            CHECK(a.posture == b.posture);
            CHECK(a.reasons == b.reasons);
            ++compared;
        }
    }
    MESSAGE("houses checked: " << houses << " (" << against_houses << " against); voted house by house against the probe: "
                               << compared);
    CHECK(against_houses > 0);
    CHECK(compared > 0);
}
