// The people from outside (decision 0087 §1, ADR 0091; gente-de-fuera.md).

#include <doctest.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <fstream>
#include <sstream>
#include <span>
#include <string>
#include <vector>

#include "galsim/agenda.hpp"
#include "galsim/arrivals.hpp"
#include "galsim/assembly.hpp"
#include "galsim/calendar.hpp"
#include "galsim/demography.hpp"
#include "galsim/event_kinds.hpp"
#include "galsim/food.hpp"
#include "galsim/json.hpp"
#include "galsim/kinship.hpp"
#include "galsim/larder.hpp"
#include "galsim/scenario.hpp"
#include "galsim/world.hpp"

using namespace galsim;
using namespace galsim::arrival_code;

namespace {

const std::string kDataDir = GALSIM_DATA_DIR;

FoundingOptions with_arrivals() {
    FoundingOptions options;
    options.neighbours = true;
    options.conflicts = true;
    options.prestige = true;
    options.arrivals = true;
    return options;
}

// Steps until the arrival `number` is decided (or `days` pass).
void step_until_decided(World& world, const ArrivalsSystem& arrivals, std::uint32_t number, std::int64_t days = 200) {
    for (std::int64_t d = 0; d < days; ++d) {
        const Arrival* a = arrivals.find(number);
        if (a != nullptr && a->state != kWaiting) return;
        world.step_days(1);
    }
}

}  // namespace

TEST_CASE("llegadas.json loads and broken copies are refused (ADR 0091)") {
    const ArrivalLoadResult data = load_arrivals(kDataDir + "/llegadas.json");
    REQUIRE_MESSAGE(data, data.error);
    const ArrivalParams& p = data.data->params;
    CHECK(p.cap_year == 2);
    CHECK(p.local_years == 3);
    CHECK(data.data->groups[kHunger][kAlone] + data.data->groups[kHunger][kCouple] + data.data->groups[kHunger][kMother] +
              data.data->groups[kHunger][kHouse] ==
          100);
    CHECK(data.data->places[neighbour_code::kMeira].from == "de abajo");
    CHECK(data.data->phrase(kReasonHost, -1, 1) != nullptr);

    // Broken copies: a group that does not sum 100, a parameter out of range, one missing.
    std::string text;
    {
        std::ifstream in(kDataDir + "/llegadas.json");
        std::stringstream ss;
        ss << in.rdbuf();
        text = ss.str();
    }
    const auto refused = [&](const std::string& from, const std::string& to) {
        std::string bad = text;
        const std::size_t at = bad.find(from);
        REQUIRE(at != std::string::npos);
        bad.replace(at, from.size(), to);
        const json::ParseResult doc = json::parse(bad);
        return !doc || !arrivals_from_json(*doc.value);
    };
    CHECK(refused("\"sola\": 35", "\"sola\": 36"));
    CHECK(refused("\"valor\": 0.08", "\"valor\": 2"));
    CHECK(refused("\"id\": \"vuelta_mes\"", "\"id\": \"vuelta_mesx\""));
    CHECK(refused("\"vecino\": \"meira\"", "\"vecino\": \"fuera_costa\""));
}

TEST_CASE("A forced arrival waits as a guest, the assembly votes it, and it stays or goes (ADR 0091)") {
    FoundingSetup setup = create_founding(11, from_bce(300), kDataDir, with_arrivals());
    REQUIRE_MESSAGE(setup, setup.error);
    REQUIRE(setup.arrivals != nullptr);
    REQUIRE(setup.arrivals->enabled());
    World& world = *setup.world;
    ArrivalsSystem& arrivals = *setup.arrivals;
    arrivals.force_arrival_for_test(neighbour_code::kMeira, kHunger, kCouple);
    world.step_days(1);
    REQUIRE(arrivals.arrivals().size() == 1);
    const Arrival a = arrivals.arrivals().front();
    CHECK(a.origin == neighbour_code::kMeira);
    CHECK(a.group == kCouple);
    CHECK(a.state == kWaiting);
    CHECK(a.vote_day > world.days_elapsed());
    REQUIRE(a.members.size() >= 2);
    REQUIRE(a.host != kNobody);
    const std::span<const Person> all = world.people().all();
    for (const PersonId m : a.members) {
        CHECK(all[m - 1].home == setup.founded);
        // A guest: in the house of the host.
        CHECK(setup.agenda->household_of(m) == setup.agenda->household_of(a.host));
        CHECK(arrivals.foreign(m, world.days_elapsed()));
    }
    // The couple came as one (the demography paired them).
    CHECK(setup.demography->partner_of(a.woman) == a.man);
    // Nobody of them heads the host's house in their first year.
    std::vector<PersonId> house;
    for (const PersonId id : world.people().living()) {
        if (setup.agenda->household_of(id) == setup.agenda->household_of(a.host)) house.push_back(id);
    }
    const PersonId head = setup.assembly->head_of(world, house, world.days_elapsed());
    CHECK(std::find(a.members.begin(), a.members.end(), head) == a.members.end());
    // The event of the arrival.
    bool told = false;
    for (const Event& e : world.events().between(world.days_elapsed(), world.days_elapsed())) {
        if (e.kind == event_kind::kArrival && arrival_value::number_of(e.value) == a.number) told = true;
    }
    CHECK(told);

    // The eve: what the text shows (the probe) is the vote of the next dawn.
    while (world.days_elapsed() + 1 < a.vote_day) world.step_days(1);
    const std::optional<AssemblyDecision> probe = setup.assembly->vote_take_in(world, a.vote_day, arrivals, arrivals.arrivals().front());
    REQUIRE(probe.has_value());
    step_until_decided(world, arrivals, a.number);
    const Arrival& b = arrivals.arrivals().front();
    REQUIRE(b.decision.has_value());
    CHECK(*probe == *b.decision);
    REQUIRE(b.state != kWaiting);
    REQUIRE(b.decision.has_value());
    CHECK(b.decision->kind == order_kind::kTakeIn);
    CHECK_FALSE(b.decision->votes.empty());
    for (const HouseVote& v : b.decision->votes) {
        for (const ShownReason& r : v.reasons) {
            if (r.reason == assembly_code::kNoReason) continue;
            CHECK(r.reason >= kFirstReason);
            CHECK(r.reason < kFirstReason + kReasons);
        }
    }
    world.step_days(2);
    const Arrival& c = arrivals.arrivals().front();
    if (c.state == kStays) {
        // A couple given a place is its own house.
        CHECK(setup.agenda->household_of(c.woman) != setup.agenda->household_of(c.host));
        CHECK(all.size() >= c.members.size());
        CHECK(world.people().all()[c.woman - 1].home == setup.founded);
    } else {
        CHECK(c.state == kGone);
        for (const PersonId m : c.members) {
            CHECK(world.people().all()[m - 1].home == kNoSettlement);
            CHECK(arrivals.away(m));
        }
    }
}

TEST_CASE("Arrivals are deterministic and survive save, load and continue (ADR 0091)") {
    const auto play = [](World& world, ArrivalsSystem& arrivals) {
        arrivals.force_arrival_for_test(neighbour_code::kAltoDoCastro, kNone, kAlone);
        world.step_days(20);
        arrivals.force_arrival_for_test(neighbour_code::kXinzo, kDispute, kAlone);
        world.step_days(10);
    };
    FoundingSetup a = create_founding(5, from_bce(300), kDataDir, with_arrivals());
    FoundingSetup b = create_founding(5, from_bce(300), kDataDir, with_arrivals());
    REQUIRE(a);
    REQUIRE(b);
    play(*a.world, *a.arrivals);
    play(*b.world, *b.arrivals);
    CHECK(a.world->state_hash() == b.world->state_hash());
    CHECK(a.arrivals->arrivals().size() >= 1);

    // Saved while somebody waits; loaded into a world with another seed.
    const std::vector<std::byte> save = a.world->save();
    WorldConfig config;
    config.seed = 999;
    World loaded(config);
    REQUIRE(setup_castro(loaded, 0, kDataDir));
    REQUIRE(loaded.load(std::span<const std::byte>(save)));
    CHECK(loaded.state_hash() == a.world->state_hash());
    a.world->step_days(400);
    loaded.step_days(400);
    CHECK(loaded.state_hash() == a.world->state_hash());
}

TEST_CASE("An orphan of Alto do Castro with kin heading a house here comes without a vote (0018 §9, ADR 0091)") {
    bool came = false;
    for (std::uint64_t seed = 1; seed <= 12 && !came; ++seed) {
        FoundingSetup setup = create_founding(seed, from_bce(300), kDataDir, with_arrivals());
        REQUIRE(setup);
        World& world = *setup.world;
        const std::int32_t work_age = setup.agenda->data().params.work_age;
        const std::int64_t today = world.days_elapsed();
        const std::span<const Person> all = world.people().all();
        // The heads of the houses of both castros (the households of today).
        std::vector<PersonId> heads;
        for (const SettlementId s : {setup.mother, setup.founded}) {
            std::vector<PersonId> done;
            for (const PersonId id : world.people().living()) {
                if (all[id - 1].home != s) continue;
                const PersonId h = setup.agenda->household_of(id);
                if (h == kNobody || std::find(done.begin(), done.end(), h) != done.end()) continue;
                done.push_back(h);
                std::vector<PersonId> members;
                for (const PersonId m : world.people().living()) {
                    if (setup.agenda->household_of(m) == h) members.push_back(m);
                }
                const PersonId head = setup.assembly->head_of(world, members, today);
                if (head != kNobody) heads.push_back(head);
            }
        }
        // A child of Alto do Castro whose nearest kin heading a house (not its parents) lives here.
        PersonId child = kNobody;
        for (const PersonId id : world.people().living()) {
            const Person& p = all[id - 1];
            if (p.home != setup.mother || People::age_years(p, today) >= work_age || p.mother == kNobody || p.father == kNobody) continue;
            if (all[p.mother - 1].is_dead() || all[p.father - 1].is_dead()) continue;
            int here = 99;
            int there = 99;
            for (const PersonId head : heads) {
                if (head == p.mother || head == p.father) continue;
                const std::optional<Kinship> k = kinship(world.people(), id, head, Ancestry::kMaxDepth);
                if (!k) continue;
                int& best = all[head - 1].home == setup.founded ? here : there;
                best = std::min(best, k->up_a + k->up_b);
            }
            if (here < there) {
                child = id;
                break;
            }
        }
        if (child == kNobody) continue;
        const Person p = all[child - 1];
        REQUIRE(setup.demography->kill(world, p.mother, death_cause::kBackground));
        REQUIRE(setup.demography->kill(world, p.father, death_cause::kBackground));
        world.step_days(1);
        for (const Arrival& a : setup.arrivals->arrivals()) {
            if (a.cause != kOrphan) continue;
            came = true;
            CHECK(a.state == kStays);
            CHECK(world.people().all()[a.host - 1].home == setup.founded);
            CHECK(std::find(a.members.begin(), a.members.end(), child) != a.members.end());
            for (const PersonId m : a.members) CHECK(world.people().all()[m - 1].home == setup.founded);
            // Never voted.
            CHECK_FALSE(a.decision.has_value());
        }
        CHECK(came);
    }
    CHECK(came);
}

TEST_CASE("The month's draw: no push from our bonanza, a share from it (GF6, ADR 0091)") {
    FoundingSetup setup = create_founding(7, from_bce(300), kDataDir, with_arrivals());
    REQUIRE(setup);
    World& world = *setup.world;
    ArrivalsSystem& arrivals = *setup.arrivals;
    arrivals.set_food_state_for_test(larder_code::kSpare);
    const ArrivalDraw rich = arrivals.draw_of(world, neighbour_code::kMeira);
    arrivals.set_food_state_for_test(larder_code::kScarce);
    const ArrivalDraw poor = arrivals.draw_of(world, neighbour_code::kMeira);
    CHECK(rich.exists);
    CHECK(rich.push == poor.push);
    CHECK(rich.share > poor.share);
    CHECK_FALSE(arrivals.draw_of(world, neighbour_code::kOutsideCoast).exists);  // «los de fuera» never ask
}

TEST_CASE("H-F1: who goes back takes their children, born here or «de aquí», unless the other parent stays (ADR 0091)") {
    FoundingSetup setup = create_founding(11, from_bce(300), kDataDir, with_arrivals());
    REQUIRE(setup);
    World& world = *setup.world;
    ArrivalsSystem& arrivals = *setup.arrivals;
    arrivals.force_arrival_for_test(neighbour_code::kMeira, kHunger, kMother);
    world.step_days(1);
    REQUIRE(arrivals.arrivals().size() == 1);
    const Arrival a = arrivals.arrivals().front();
    REQUIRE(a.members.size() >= 2);
    const PersonId mother = a.members.front();
    const std::span<const Person> all = world.people().all();
    REQUIRE(all[mother - 1].sex == Sex::Female);
    // Her children that came with her under de_aqui_edad are «de aquí» from the first day.
    bool any_local = false;
    for (std::size_t i = 1; i < a.members.size(); ++i) any_local = any_local || !arrivals.foreign(a.members[i], world.days_elapsed());
    // A baby born here: never a member.
    const PersonId baby = world.record_birth(Sex::Female, mother);
    REQUIRE(baby != kNobody);
    CHECK(world.people().all()[baby - 1].home == setup.founded);
    // A man of here who is the father of a second baby: that one stays with him.
    PersonId local_man = kNobody;
    for (const PersonId id : world.people().living()) {
        const Person& p = world.people().all()[id - 1];
        if (p.home == setup.founded && p.sex == Sex::Male && People::age_years(p, world.days_elapsed()) >= 20 &&
            std::find(a.members.begin(), a.members.end(), id) == a.members.end()) {
            local_man = id;
            break;
        }
    }
    REQUIRE(local_man != kNobody);
    const PersonId his = world.record_birth(Sex::Male, mother, local_man);
    REQUIRE(his != kNobody);
    const std::vector<PersonId> going = arrivals.who_leaves(world, arrivals.arrivals().front(), kLeftBack);
    for (const PersonId m : a.members) CHECK(std::binary_search(going.begin(), going.end(), m));
    CHECK(std::binary_search(going.begin(), going.end(), baby));
    CHECK_FALSE(std::binary_search(going.begin(), going.end(), his));
    arrivals.send_back_for_test(a.number);
    world.step_days(1);
    const Arrival& b = arrivals.arrivals().front();
    CHECK(b.state == kBack);
    for (const PersonId m : a.members) {
        CHECK(world.people().all()[m - 1].home == kNoSettlement);
        CHECK(arrivals.away(m));
    }
    CHECK(world.people().all()[baby - 1].home == kNoSettlement);
    CHECK(arrivals.away(baby));
    CHECK(std::find(b.taken.begin(), b.taken.end(), baby) != b.taken.end());
    CHECK(world.people().all()[his - 1].home == setup.founded);
    CHECK_FALSE(arrivals.away(his));
    // The news: everyone who left, counted (members and the baby).
    bool told = false;
    for (const Event& e : world.events().between(world.days_elapsed(), world.days_elapsed())) {
        if (e.kind != event_kind::kArrivalLeft || arrival_value::number_of(e.value) != a.number) continue;
        told = true;
        CHECK(arrival_value::left_people_of(e.value) == a.members.size() + 1);
    }
    CHECK(told);
    (void)any_local;
    // Saved and loaded with the children taken.
    const std::vector<std::byte> save = world.save();
    WorldConfig config;
    config.seed = 3;
    World loaded(config);
    REQUIRE(setup_castro(loaded, 0, kDataDir));
    REQUIRE(loaded.load(std::span<const std::byte>(save)));
    CHECK(loaded.state_hash() == world.state_hash());
}

TEST_CASE("P1658: a couple given a place takes what it brought and food from above the host's margin, no cattle (ADR 0091)") {
    bool seen = false;
    for (std::uint64_t seed = 11; seed <= 40 && !seen; ++seed) {
        FoundingSetup setup = create_founding(seed, from_bce(300), kDataDir, with_arrivals());
        REQUIRE(setup);
        World& world = *setup.world;
        ArrivalsSystem& arrivals = *setup.arrivals;
        arrivals.force_arrival_for_test(neighbour_code::kMeira, kNone, kCouple);
        world.step_days(1);
        if (arrivals.arrivals().size() != 1) continue;
        step_until_decided(world, arrivals, 1);
        const Arrival& a = arrivals.arrivals().front();
        if (a.state != kStays) continue;
        seen = true;
        // The day of the vote the food told what it gave.
        std::int64_t value = -1;
        for (const Event& e : world.events().between(a.end_day, a.end_day)) {
            if (e.kind == event_kind::kArrivalProvision && arrival_value::number_of(e.value) == a.number) value = e.value;
        }
        REQUIRE(value >= 0);
        CHECK(arrival_value::provision_days_of(value) <= arrivals.data().params.place_food_days + 1);
        // The new house has no cattle of its host; the host's house is never left short by it.
        for (const HouseFood& h : setup.food->houses(world, setup.founded)) {
            if (std::find(h.members.begin(), h.members.end(), a.woman) == h.members.end()) continue;
            for (const Fixed heads : h.heads) CHECK(heads == Fixed::zero());
        }
        std::vector<PersonId> host_house;
        for (const PersonId id : world.people().living()) {
            if (setup.agenda->household_of(id) == setup.agenda->household_of(a.host)) host_house.push_back(id);
        }
        if (arrival_value::provision_gift_of(value) > 0) CHECK(arrivals.food_state(world, host_house) > larder_code::kScarce);
    }
    CHECK(seen);
}

TEST_CASE("P1741: who comes from a castro of records tells a motive that fits, drawn once and the same every time") {
    std::int32_t told = 0;
    std::int32_t seek = 0;
    for (std::uint64_t seed = 1; seed <= 24; ++seed) {
        std::array<std::uint8_t, 2> seen{};
        for (int twin = 0; twin < 2; ++twin) {
            FoundingSetup setup = create_founding(seed, from_bce(300), kDataDir, with_arrivals());
            REQUIRE(setup);
            World& world = *setup.world;
            ArrivalsSystem& arrivals = *setup.arrivals;
            arrivals.force_arrival_for_test(neighbour_code::kXinzo, kNone, seed % 2 == 0 ? kAlone : kMother);
            world.step_days(1);
            if (arrivals.arrivals().empty()) break;
            const Arrival a = arrivals.arrivals().back();  // a copy: more may come in 30 days
            const std::uint8_t m = arrivals.motive(world, a);
            REQUIRE(m < kMotives);
            CHECK(((static_cast<unsigned>(arrivals.record_motives_fit(world, a)) >> m) & 1U) != 0);
            CHECK((arrivals.record_motives_fit(world, a) & (1U << kMotiveNone)) != 0);
            world.step_days(30);  // the motive does not change with what happens after
            CHECK(arrivals.motive(world, a) == m);
            seen[static_cast<std::size_t>(twin)] = m;
            if (twin == 0) (m == kMotiveNone ? seek : told) += 1;
        }
        CHECK(seen[0] == seen[1]);  // a pure function of the seed and the arrival
    }
    CHECK(told > 0);
    CHECK(seek > 0);
}

TEST_CASE("P1762: a couple from a castro of records may tell «no hay tierra para una casa más», never someone alone") {
    std::int32_t pair = 0;
    std::int32_t seek = 0;
    for (std::uint64_t seed = 1; seed <= 24; ++seed) {
        FoundingSetup setup = create_founding(seed, from_bce(300), kDataDir, with_arrivals());
        REQUIRE(setup);
        World& world = *setup.world;
        ArrivalsSystem& arrivals = *setup.arrivals;
        arrivals.force_arrival_for_test(neighbour_code::kXinzo, kNone, seed % 3 == 0 ? kAlone : kCouple);
        world.step_days(1);
        if (arrivals.arrivals().empty()) continue;
        const Arrival a = arrivals.arrivals().back();
        const std::uint8_t fit = arrivals.record_motives_fit(world, a);
        CHECK(((fit >> kMotivePair) & 1U) == (a.group == kCouple ? 1U : 0U));
        const std::uint8_t m = arrivals.motive(world, a);
        if (a.group != kCouple) {
            CHECK(m != kMotivePair);
            continue;
        }
        pair += m == kMotivePair ? 1 : 0;
        seek += m == kMotiveNone ? 1 : 0;
        world.step_days(30);
        CHECK(arrivals.motive(world, a) == m);
    }
    CHECK(pair > 0);
    CHECK(seek > 0);
}
