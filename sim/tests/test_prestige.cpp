#include <doctest.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <optional>
#include <string>
#include <vector>

#include "galsim/assembly.hpp"
#include "galsim/calendar.hpp"
#include "galsim/event_kinds.hpp"
#include "galsim/food.hpp"
#include "galsim/json.hpp"
#include "galsim/prestige.hpp"
#include "galsim/scenario.hpp"
#include "galsim/zones.hpp"

using namespace galsim;

namespace {

const std::string kDataDir = GALSIM_DATA_DIR;

FoundingSetup founding(std::uint64_t seed, bool prestige = true, std::uint8_t mode = play_mode::kCommon) {
    FoundingOptions options;
    options.prestige = prestige;
    options.mode = mode;
    FoundingSetup setup = create_founding(seed, from_bce(300), kDataDir, options);
    REQUIRE_MESSAGE(setup, setup.error);
    REQUIRE(setup.prestige != nullptr);
    return setup;
}

std::vector<PersonId> adults(const World& world, SettlementId castro) {
    std::vector<PersonId> out;
    for (const PersonId id : world.people().living()) {
        const Person& p = world.people().all()[id - 1];
        const std::int64_t age = People::age_years(p, world.days_elapsed());
        if (p.home == castro && age >= 16 && age <= 55) out.push_back(id);
    }
    return out;
}

OrderRequest errand(const World& world, PersonId id, std::uint32_t kind = order_kind::kErrand) {
    OrderRequest r;
    r.day = world.days_elapsed() + 1;
    r.kind = kind;
    r.target = id;
    r.params = {zone_code::kExplore, 4 /* bosque */, 2, 0};
    return r;
}

// The answer events of today.
std::vector<Event> answers_today(const World& world) {
    std::vector<Event> out;
    for (const Event& e : world.events().between(world.days_elapsed(), world.days_elapsed())) {
        if (e.kind == event_kind::kErrandAnswer) out.push_back(e);
    }
    return out;
}

// Asks every adult an errand each day until someone says «No lo veo»; returns them (kNobody if none in 30 days).
PersonId find_refusal(FoundingSetup& s) {
    World& world = *s.world;
    for (int day = 0; day < 30; ++day) {
        for (const PersonId id : adults(world, s.founded)) {
            if (s.zones->foreseen_no(world, id, zone_code::kExplore, 4) == zone_code::kOk) {
                REQUIRE(world.submit_order(errand(world, id)) != kNoOrder);
            }
        }
        world.step_days(1);
        for (const Event& e : answers_today(world)) {
            if ((e.value & 0xFF) == zone_code::kNo && ((e.value >> 8) & 0xFF) == zone_code::kRather) return e.subject;
        }
        world.step_days(3);  // everyone back
    }
    return kNobody;
}

// A game where the player asks errands and commands the refusals.
void play(FoundingSetup& s, std::int64_t days) {
    World& world = *s.world;
    for (std::int64_t d = 0; d < days; ++d) {
        const std::vector<PersonId> pool = adults(world, s.founded);
        if (d % 5 == 0 && !pool.empty()) {
            (void)world.submit_order(errand(world, pool[static_cast<std::size_t>(d / 5) % pool.size()]));
        }
        world.step_days(1);
        for (const Event& e : answers_today(world)) {
            if ((e.value & 0xFF) == zone_code::kNo) (void)world.submit_order(errand(world, e.subject, order_kind::kCommandErrand));
        }
    }
}

}  // namespace

TEST_CASE("Prestige: the data loads and the core mirrors the validator's rules") {
    const PrestigeLoadResult loaded = load_prestige(kDataDir + "/mando.json");
    REQUIRE_MESSAGE(loaded, loaded.error);
    const PrestigeParams& p = loaded.data->params;
    CHECK(p.initial == 30);
    CHECK(p.command_min <= p.command_max);
    CHECK(p.rank_listened < p.rank_followed);
    CHECK(p.rank_followed < p.rank_command);

    const auto parse = [](const std::string& text) {
        const json::ParseResult r = json::parse(text);
        REQUIRE(r);
        return prestige_from_json(*r.value);
    };
    CHECK_FALSE(parse(R"({"esquema": "otro", "registros": []})"));
    CHECK_FALSE(parse(R"({"esquema": "mando", "registros": []})"));  // every parameter is needed
    CHECK_FALSE(parse(R"({"esquema": "mando", "registros": [{"id": "nada", "tipo": "parametro", "unidad": "prestigio", "valor": 1}]})"));
}

TEST_CASE("Prestige: off by default it has no state, and the founding's hash is that of before") {
    FoundingSetup off = founding(42, false);
    off.world->step_days(100);
    CHECK_FALSE(off.prestige->has_state());
    CHECK_FALSE(off.prestige->enabled_for(off.founded));
    // Una vida never has the command.
    FoundingSetup life = founding(42, true, play_mode::kLife);
    CHECK_FALSE(life.prestige->has_state());
    // The same world with and without the system registered: the hash of a
    // founding without command does not see it (its trust offsets are 0).
    FoundingSetup on = founding(42, true);
    CHECK(on.prestige->has_state());
    const CastroPrestige* c = on.prestige->castro(on.founded);
    REQUIRE(c != nullptr);
    CHECK(c->prestige == 30);
    CHECK(c->rank <= prestige_code::kListened);  // nobody starts above «Te escuchan» (P652)
}

TEST_CASE("Prestige: a refused errand commanded costs its price and the house's trust; without a refusal it is not") {
    FoundingSetup s = founding(42);
    World& world = *s.world;
    // Without a "no" before, order 750 is not possible.
    const std::vector<PersonId> pool = adults(world, s.founded);
    REQUIRE(!pool.empty());
    const OrderId bare = world.submit_order(errand(world, pool[0], order_kind::kCommandErrand));
    world.step_days(1);
    REQUIRE(world.orders().find(bare) != nullptr);
    CHECK(world.orders().find(bare)->status == OrderStatus::kRejected);
    CHECK(world.orders().find(bare)->reason == order_reason::kNotPossible);
    world.step_days(3);

    const PersonId who = find_refusal(s);
    REQUIRE(who != kNobody);
    const std::int32_t before = s.prestige->castro(s.founded)->prestige;
    const std::int32_t price = s.prestige->command_price(world, who, zone_code::kRather);
    CHECK(price >= s.prestige->data().params.command_min);
    CHECK(price <= s.prestige->data().params.command_max);
    CHECK(s.prestige->available(world, s.founded) == before);
    const OrderId order = world.submit_order(errand(world, who, order_kind::kCommandErrand));
    world.step_days(1);
    const Order* o = world.orders().find(order);
    REQUIRE(o != nullptr);
    if (o->status == OrderStatus::kApplied) {
        CHECK(s.prestige->castro(s.founded)->prestige == before - price);
        CHECK(s.prestige->castro(s.founded)->commands == 1);
        bool commanded = false;
        bool spent = false;
        bool trust = false;
        for (const Event& e : world.events().between(world.days_elapsed(), world.days_elapsed())) {
            commanded = commanded || (e.kind == event_kind::kErrandAnswer && e.subject == who && (e.value & 0xFF) == zone_code::kCommanded);
            spent = spent || (e.kind == event_kind::kPrestigeSpent && e.object == who &&
                              event_kind::prestige_amount(e.value) == price &&
                              event_kind::prestige_cause(e.value) == prestige_code::kCommanded);
            trust = trust || (e.kind == event_kind::kTrustChange &&
                              event_kind::trust_cause_of(e.value) == event_kind::trust_cause::kCommanded &&
                              event_kind::trust_delta(e.value) < 0);
        }
        CHECK(commanded);
        CHECK(spent);
        CHECK(trust);
        CHECK(s.zones->errand_today(who, world.days_elapsed()) != nullptr);
    } else {
        // Only something that cannot be commanded stops it (in bed, a baby...).
        CHECK(o->reason == order_reason::kDeclined);
    }
    // Never below 0: commanding without enough prestige is refused.
    CHECK(s.prestige->castro(s.founded)->prestige >= 0);
    CHECK(s.prestige->can_spend(world, s.founded, 101, prestige_code::kListened) == order_reason::kNotPossible);
}

TEST_CASE("Prestige: seasons close with the houses' account, and the rank moves one step at most") {
    FoundingSetup s = founding(42);
    World& world = *s.world;
    std::int32_t closes = 0;
    std::uint8_t rank = s.prestige->castro(s.founded)->rank;
    const std::int64_t start = world.days_elapsed();
    std::size_t next = world.events().events().size();
    for (int d = 0; d < 3 * kDaysPerYear; ++d) {
        world.step_days(1);
        const CastroPrestige* c = s.prestige->castro(s.founded);
        REQUIRE(c != nullptr);
        CHECK(c->prestige >= 0);
        CHECK(c->prestige <= 100);
        CHECK(c->prestige <= std::max(s.prestige->data().params.passive_cap, s.prestige->data().params.initial));  // P1303: nobody acts here
        CHECK(c->mean_trust >= 0);
        CHECK(c->mean_trust <= 100);
        CHECK(std::abs(static_cast<int>(c->rank) - static_cast<int>(rank)) <= 1);
        if (c->rank > rank) CHECK(world.days_elapsed() - start >= kDaysPerYear);  // not up in the first year (P652)
        rank = c->rank;
        for (; next < world.events().events().size(); ++next) {
            const Event& e = world.events().events()[next];
            if (e.kind == event_kind::kPrestigeSeason) {
                CHECK(e.subject == s.founded);
                ++closes;
            }
        }
    }
    // Twelve closes; P1303 (calidad 0082): once at techo_pasivo, the houses well add nothing.
    CHECK(closes >= 3);
}

TEST_CASE("Prestige: same seed and orders give the same world; save, load and continue is identical") {
    FoundingSetup a = founding(7);
    FoundingSetup b = founding(7);
    play(a, 200);
    play(b, 200);
    CHECK(a.world->state_hash() == b.world->state_hash());
    CHECK(a.prestige->state_hash() == b.prestige->state_hash());
    CHECK(a.prestige->castro(a.founded)->commands > 0);

    const std::vector<std::byte> save = a.world->save();
    WorldConfig config;
    config.seed = 999;
    config.start_year = from_bce(250);
    World loaded(config);
    const CastroSetup systems = setup_castro(loaded, 0, kDataDir);
    REQUIRE_MESSAGE(systems, systems.error);
    loaded.step_days(3);  // a world that already ran
    REQUIRE(loaded.load(save));
    CHECK(loaded.state_hash() == a.world->state_hash());
    a.world->step_days(200);
    loaded.step_days(200);
    CHECK(loaded.state_hash() == a.world->state_hash());
    CHECK(systems.prestige->state_hash() == a.prestige->state_hash());
    CHECK(*systems.prestige->castro(a.founded) == *a.prestige->castro(a.founded));
}

TEST_CASE("Prestige: imposing needs «Mandas» and a lost vote of this season") {
    FoundingSetup s = founding(42);
    World& world = *s.world;
    // An order 751 aimed at nothing.
    OrderRequest impose;
    impose.day = world.days_elapsed() + 1;
    impose.kind = order_kind::kImpose;
    impose.target = 12345;
    const OrderId bad = world.submit_order(impose);
    world.step_days(1);
    CHECK(world.orders().find(bad)->status == OrderStatus::kRejected);
    CHECK(world.orders().find(bad)->reason == order_reason::kInvalidTarget);
    // The price grows with the weight against.
    CHECK(s.prestige->impose_price(Fixed::zero()) == s.prestige->data().params.impose_min);
    CHECK(s.prestige->impose_price(Fixed::one()) == s.prestige->data().params.impose_max);
    // Without «Mandas», even a lost vote is not imposed: find one by proposing.
    const std::int64_t next = s.assembly->next_assembly_day(world, world.days_elapsed());
    REQUIRE(next > world.days_elapsed());
    world.step_days(next - world.days_elapsed() - 1);
    std::vector<OrderId> proposed;
    const Season season = season_of(date_from_days(world.config().start_year, next).day_of_year);
    for (const Proposal& p : s.assembly->data().proposals) {
        if (!p.in_season(season)) continue;
        bool neighbour = false;
        for (const ProposalParam& q : p.params) neighbour = neighbour || q.neighbour;
        if (neighbour) continue;
        for (const ProposalOption& opt : p.options) {
            if (opt.is_default || !opt.has_params) continue;
            OrderRequest r;
            r.day = next;
            r.kind = p.kind;
            r.target = s.founded;
            for (std::size_t i = 0; i < p.params.size(); ++i) r.params[i] = opt.params[i];
            const OrderId id = world.submit_order(r);
            if (id != kNoOrder) proposed.push_back(id);
            break;
        }
    }
    world.step_days(1);
    for (const OrderId id : proposed) {
        const Order* o = world.orders().find(id);
        if (o->status != OrderStatus::kRejected) continue;
        if (o->reason != order_reason::kPostponed && o->reason != order_reason::kDeclined) continue;
        REQUIRE(s.assembly->imposable(world, id) != nullptr);
        impose.day = world.days_elapsed() + 1;
        impose.target = id;
        const OrderId tried = world.submit_order(impose);
        world.step_days(1);
        CHECK(world.orders().find(tried)->status == OrderStatus::kRejected);
        CHECK(world.orders().find(tried)->reason == order_reason::kNotPossible);  // «Te escuchan» at most in year 1
        break;
    }
}

TEST_CASE("Prestige: with «Mandas», imposing a lost vote costs 20-40 by the weight against, -5 trust to each house against, and the food carries it out") {
    FoundingSetup s = founding(42);
    World& world = *s.world;
    REQUIRE(s.food != nullptr);
    const Fixed band = s.assembly->data().params.neutral_band;
    const PrestigeParams& pp = s.prestige->data().params;
    std::int32_t imposed = 0;
    // Food proposals at the next assemblies until one is lost and imposed.
    for (int round = 0; round < 8 && imposed == 0; ++round) {
        const std::int64_t next = s.assembly->next_assembly_day(world, world.days_elapsed());
        REQUIRE(next > world.days_elapsed());
        world.step_days(next - world.days_elapsed() - 1);
        std::vector<OrderId> proposed;
        const Season season = season_of(date_from_days(world.config().start_year, next).day_of_year);
        for (const Proposal& p : s.assembly->data().proposals) {
            if (!p.in_season(season) || !FoodSystem::executes(p.kind)) continue;
            bool neighbour = false;
            for (const ProposalParam& q : p.params) neighbour = neighbour || q.neighbour;
            if (neighbour) continue;
            for (const ProposalOption& opt : p.options) {
                if (opt.is_default || !opt.has_params) continue;
                OrderRequest r;
                r.day = next;
                r.kind = p.kind;
                r.target = s.founded;
                for (std::size_t i = 0; i < p.params.size(); ++i) r.params[i] = opt.params[i];
                const OrderId id = world.submit_order(r);
                if (id != kNoOrder) proposed.push_back(id);
                break;
            }
        }
        world.step_days(1);  // the vote, then the season's close
        // The hook: «Mandas» with full prestige for the rest of this season.
        REQUIRE(s.prestige->set_test_rank(s.founded, prestige_code::kCommand, 100));
        for (const OrderId id : proposed) {
            const Order* o = world.orders().find(id);
            if (o->status != OrderStatus::kRejected) continue;
            if (o->reason != order_reason::kPostponed && o->reason != order_reason::kDeclined) continue;
            const AssemblyDecision* lost = s.assembly->imposable(world, id);
            REQUIRE(lost != nullptr);
            const AssemblyDecision copy = *lost;  // decisions_ grows when imposing
            const Fixed against = AssemblySystem::against_share(copy, band);
            const std::int32_t price = s.prestige->impose_price(against);
            CHECK(price >= pp.impose_min);
            CHECK(price <= pp.impose_max);
            // Linear in the weight against: min + share x (max - min).
            CHECK(price == pp.impose_min + (against * Fixed::from_int(pp.impose_max - pp.impose_min)).round_int());
            std::vector<PersonId> heads_against;
            for (const HouseVote& v : copy.votes) {
                if (v.posture < -band) heads_against.push_back(v.head);
            }
            CHECK(!heads_against.empty());  // a lost vote has someone against
            const Proposal* proposal = s.assembly->data().find(copy.kind);
            REQUIRE(proposal != nullptr);
            const std::array<std::int64_t, assembly_code::kMaxProposalParams> wanted = proposal->options[copy.option].params;
            const std::int32_t before = s.prestige->castro(s.founded)->prestige;
            OrderRequest impose;
            impose.day = world.days_elapsed() + 1;
            impose.kind = order_kind::kImpose;
            impose.target = id;
            const OrderId tried = world.submit_order(impose);
            world.step_days(1);
            REQUIRE(world.orders().find(tried)->status == OrderStatus::kApplied);
            ++imposed;
            CHECK(s.prestige->castro(s.founded)->prestige == before - price);
            CHECK(s.prestige->castro(s.founded)->impositions == 1);
            // Every house against loses confianza_imponer (none here is near 0).
            std::int32_t trust_events = 0;
            for (const Event& e : world.events().between(world.days_elapsed(), world.days_elapsed())) {
                if (e.kind != event_kind::kTrustChange || event_kind::trust_cause_of(e.value) != event_kind::trust_cause::kImposed) continue;
                ++trust_events;
                CHECK(std::find(heads_against.begin(), heads_against.end(), e.subject) != heads_against.end());
                CHECK(event_kind::trust_delta(e.value) == -pp.trust_impose);
            }
            CHECK(trust_events == static_cast<std::int32_t>(heads_against.size()));
            // The food carries out what was imposed, from today.
            const std::optional<std::array<std::int64_t, 3>> norm =
                s.food->norm_in_force(copy.kind, s.founded, world.days_elapsed());
            REQUIRE(norm.has_value());
            for (std::size_t i = 0; i < 3 && i < proposal->params.size(); ++i) CHECK((*norm)[i] == wanted[i]);
            // The same vote cannot be imposed twice.
            CHECK(s.assembly->imposable(world, id) == nullptr);
            break;
        }
    }
    CHECK(imposed == 1);
}

TEST_CASE("Prestige after QA 1: the open «no» (P685), a failed command is no new answer, kin pay half (P689)") {
    FoundingSetup s = founding(42);
    World& world = *s.world;
    const PersonId who = find_refusal(s);
    REQUIRE(who != kNobody);
    const std::int64_t today = world.days_elapsed();
    const std::optional<ZonesSystem::OpenRefusal> open = s.zones->open_refusal(world, who, today);
    REQUIRE(open.has_value());
    CHECK(open->reason == zone_code::kRather);
    CHECK(open->day == today);
    // Two commands to the same person the same day: the second finds them out
    // on the first one's errand and fails without a new "no".
    const OrderId first = world.submit_order(errand(world, who, order_kind::kCommandErrand));
    const OrderId second = world.submit_order(errand(world, who, order_kind::kCommandErrand));
    const std::vector<AssemblyHouse> houses = s.assembly->houses(world, world.days_elapsed());
    world.step_days(1);
    const Order* a = world.orders().find(first);
    const Order* b = world.orders().find(second);
    REQUIRE(a != nullptr);
    REQUIRE(b != nullptr);
    CHECK(b->status == OrderStatus::kRejected);
    std::int32_t answers = 0;
    bool failed = false;
    bool kin_paid = false;
    for (const Event& e : world.events().between(world.days_elapsed(), world.days_elapsed())) {
        if (e.kind == event_kind::kErrandAnswer && e.subject == who) ++answers;
        if (e.kind == event_kind::kCommandFailed && e.subject == who && e.object == second) {
            failed = true;
            if (a->status == OrderStatus::kApplied) CHECK(e.value == zone_code::kAlreadyOut);
        }
        if (e.kind == event_kind::kTrustChange && event_kind::trust_cause_of(e.value) == event_kind::trust_cause::kCommandedKin) {
            kin_paid = true;
            CHECK(event_kind::trust_delta(e.value) >= -2);  // half of 3, rounded
            CHECK(event_kind::trust_delta(e.value) < 0);
        }
    }
    CHECK(failed);
    CHECK(answers == (a->status == OrderStatus::kApplied ? 1 : 0));
    if (a->status == OrderStatus::kApplied) {
        // Commanded: no open "no" any more; its kin houses paid if it has any.
        CHECK_FALSE(s.zones->open_refusal(world, who, world.days_elapsed()).has_value());
        PersonId head = kNobody;
        for (const AssemblyHouse& h : houses) {
            if (s.agenda->household_of(who) == h.house) head = h.head;
        }
        bool has_kin = false;
        for (const AssemblyHouse& h : houses) {
            if (h.head != head && head != kNobody && s.assembly->related_houses(world, head, h.head)) has_kin = true;
        }
        CHECK(kin_paid == has_kin);
        // At the close the commanded house is not well (neutral, or bad for another reason).
        std::size_t next = world.events().events().size();
        bool closed = false;
        for (int d = 0; d < 100 && !closed; ++d) {
            world.step_days(1);
            std::int32_t house_lines = 0;
            for (; next < world.events().events().size(); ++next) {
                const Event& e = world.events().events()[next];
                if (e.kind == event_kind::kSeasonClose) closed = true;
                if (e.kind != event_kind::kHouseSeason) continue;
                ++house_lines;
                const auto verdict = static_cast<std::uint32_t>(e.value & 0xFF);
                const auto why = static_cast<std::uint32_t>((e.value >> 8) & 0xFF);
                CHECK((verdict == prestige_code::kVerdictWell) == (why == 0));
                if (e.subject == head) CHECK(verdict != prestige_code::kVerdictWell);
            }
            if (closed) CHECK(house_lines > 0);
        }
        CHECK(closed);
    }
}

TEST_CASE("Prestige after QA 1: a resentful house warns at the first close and speaks against you at the second (P689)") {
    std::int32_t warnings = 0;
    std::int32_t rivals = 0;
    for (std::uint64_t seed = 1; seed <= 4; ++seed) {
        FoundingSetup s = founding(seed);
        World& world = *s.world;
        std::size_t next = world.events().events().size();
        const std::int32_t resentment = s.prestige->data().params.rival_resentment;
        std::vector<PersonId> warned;
        for (int d = 0; d < 2 * kDaysPerYear; ++d) {
            play(s, 1);
            std::vector<PersonId> resentful;
            std::vector<Event> fresh;
            for (; next < world.events().events().size(); ++next) fresh.push_back(world.events().events()[next]);
            for (const Event& e : fresh) {
                if (e.kind == event_kind::kHouseSeason && ((e.value >> 16) & 0xFF) < resentment) resentful.push_back(e.subject);
            }
            for (const Event& e : fresh) {
                if (e.kind != event_kind::kRivalVoice) continue;
                const std::uint32_t code = event_kind::rival_code_of(e.value);
                if (code == event_kind::rival_code::kFades || code == event_kind::rival_code::kGoesOn) continue;
                if (code == event_kind::rival_code::kWarning) {
                    ++warnings;
                    CHECK(std::find(resentful.begin(), resentful.end(), e.subject) != resentful.end());
                    warned.push_back(e.subject);
                } else if (s.prestige->castro(s.founded)->rank != prestige_code::kHeard) {
                    // Out of «Te oyen» a rival comes only from resentment, after a warning.
                    ++rivals;
                    CHECK(code == event_kind::rival_code::kRisesResentful);
                    CHECK(std::find(resentful.begin(), resentful.end(), e.subject) != resentful.end());
                    CHECK_FALSE(warned.empty());
                }
            }
        }
    }
    CHECK(warnings > 0);
    MESSAGE("warnings " << warnings << ", rivals out of «Te oyen» " << rivals);
}

TEST_CASE("Prestige after QA 2: the rival says why it speaks, goes on at every close and survives a save (N1, P702)") {
    std::int32_t rivals = 0;
    std::int32_t goes_on = 0;
    bool saved = false;
    for (std::uint64_t seed = 1; seed <= 4; ++seed) {
        FoundingSetup s = founding(seed);
        World& world = *s.world;
        std::size_t next = world.events().events().size();
        PersonId rival_before = kNobody;
        for (int d = 0; d < 3 * kDaysPerYear; ++d) {
            play(s, 1);
            const CastroPrestige& c = *s.prestige->castro(s.founded);
            CHECK((c.rival == kNobody) == (c.rival_cause == 0));
            bool closed = false;
            std::int32_t rival_events = 0;
            for (; next < world.events().events().size(); ++next) {
                const Event& e = world.events().events()[next];
                if (e.kind == event_kind::kSeasonClose && e.subject == s.founded) closed = true;
                if (e.kind != event_kind::kRivalVoice || e.object != s.founded) continue;
                const std::uint32_t code = event_kind::rival_code_of(e.value);
                if (code == event_kind::rival_code::kWarning) continue;
                ++rival_events;
                if (code == event_kind::rival_code::kRisesHeard || code == event_kind::rival_code::kRisesResentful) {
                    ++rivals;
                    CHECK(e.subject == c.rival);
                    CHECK(code == c.rival_cause);
                    // A rival of the rank comes only in «Te oyen»; out of it, it is a resentful house's (N1).
                    if (code == event_kind::rival_code::kRisesHeard) CHECK(c.rank == prestige_code::kHeard);
                } else if (code == event_kind::rival_code::kGoesOn) {
                    ++goes_on;
                    CHECK(e.subject == c.rival);
                    CHECK(e.subject == rival_before);
                    CHECK(event_kind::rival_rose_with(e.value) == c.rival_cause);
                    CHECK(event_kind::rival_calm_of(e.value) == c.calm_closes);
                    CHECK(event_kind::rival_calm_of(e.value) < s.prestige->data().params.rival_seasons);
                } else {
                    CHECK(code == event_kind::rival_code::kFades);
                    CHECK(e.subject == rival_before);
                }
            }
            // Every close with a rival before or after says something of it (P702).
            if (closed && (rival_before != kNobody || c.rival != kNobody)) CHECK(rival_events >= 1);
            if (!closed) CHECK(rival_events == 0);
            rival_before = c.rival;
            if (!saved && c.rival != kNobody) {
                saved = true;
                const std::vector<std::byte> save = world.save();
                WorldConfig config;
                config.seed = 999;
                config.start_year = from_bce(250);
                World loaded(config);
                const CastroSetup systems = setup_castro(loaded, 0, kDataDir);
                REQUIRE_MESSAGE(systems, systems.error);
                REQUIRE(loaded.load(save));
                CHECK(*systems.prestige->castro(s.founded) == c);
                CHECK(loaded.state_hash() == world.state_hash());
                world.step_days(100);
                loaded.step_days(100);
                CHECK(loaded.state_hash() == world.state_hash());
                next = world.events().events().size();
                rival_before = s.prestige->castro(s.founded)->rival;
            }
        }
    }
    CHECK(rivals > 0);
    CHECK(goes_on > 0);
    CHECK(saved);
    MESSAGE("rivals " << rivals << ", closes where a rival goes on " << goes_on);
}

TEST_CASE("Prestige E2e: the economy at the close (causes 11, 15 and 16) is counted, capped and survives a save") {
    // With the reserve of the norm 106 the houses set aside after the harvest,
    // so a house below lo justo can be covered by the others (15), and the
    // autumn close counts the stores for the winter (11) in a year the player
    // proposed the reserve (P1329): seed 42 proposes it every summer, the
    // others only have it forced (no proposal: no cause 11).
    std::int32_t stores_closes = 0;
    std::int32_t stores_unforeseen = 0;
    std::int32_t hoarding = 0;
    for (const std::uint64_t seed : {3ULL, 7ULL, 42ULL}) {
        FoundingSetup s = founding(seed);
        World& world = *s.world;
        OrderRequest norm;
        norm.day = world.days_elapsed() + 1;
        norm.kind = kTestFoodNorm;
        norm.target = s.founded;
        norm.params = {106, 4, 0, 0};
        REQUIRE(world.submit_test_order(norm) != kNoOrder);
        const PrestigeParams& p = s.prestige->data().params;
        std::array<std::int32_t, prestige_code::kAccountCauses> from_events{};
        std::size_t next = world.events().events().size();
        std::int32_t open_season = s.prestige->open_season(s.founded);
        for (int d = 0; d < 2 * kDaysPerYear; ++d) {
            const std::int64_t tomorrow = world.days_elapsed() + 1;
            if (seed == 42 && s.assembly->is_assembly_day(world, s.founded, tomorrow) &&
                season_of(date_from_days(world.config().start_year, tomorrow).day_of_year) == Season::Summer) {
                const Proposal* store = s.assembly->data().find(order_kind::kHarvestStore);
                REQUIRE(store != nullptr);
                for (const ProposalOption& opt : store->options) {
                    if (opt.is_default || !opt.has_params || opt.params[0] <= 0) continue;
                    OrderRequest o;
                    o.day = tomorrow;
                    o.kind = order_kind::kHarvestStore;
                    o.target = s.founded;
                    for (std::size_t i = 0; i < assembly_code::kMaxProposalParams && i < kOrderParams - 1; ++i) o.params[i] = opt.params[i];
                    CHECK(world.submit_order(o) != kNoOrder);
                    break;
                }
            }
            const std::int32_t prestige_before_close = s.prestige->castro(s.founded) != nullptr ? s.prestige->castro(s.founded)->prestige : 0;
            world.step_days(1);
            std::int32_t season_hoard = 0;
            for (; next < world.events().events().size(); ++next) {
                const Event& e = world.events().events()[next];
                const bool ours = e.subject == s.founded;
                if (!ours || (e.kind != event_kind::kPrestigeSeason && e.kind != event_kind::kPrestigeSpent)) continue;
                const std::uint32_t cause = event_kind::prestige_cause(e.value);
                const std::int32_t amount = event_kind::prestige_amount(e.value);
                if (cause >= prestige_code::kAccountCauses) continue;
                from_events[cause] += e.kind == event_kind::kPrestigeSeason ? amount : -amount;
                if (e.kind != event_kind::kPrestigeSeason) continue;
                if (cause == prestige_code::kWinterStores) {
                    ++stores_closes;
                    if (seed != 42) ++stores_unforeseen;
                    CHECK(season_of(world.date().day_of_year) == Season::Winter);
                    CHECK(season_of(world.date().day_of_year - 1) == Season::Autumn);
                    // P1303 (calidad 0082 d, A2): the stores come alone and stop at techo_pasivo; cut
                    // to 0, the event still says why (the text: «lo que llega solo…»).
                    CHECK(amount >= 0);
                    CHECK(amount <= p.stores_cap);
                    CHECK(s.prestige->castro(s.founded)->prestige <= std::max(p.passive_cap, prestige_before_close));
                }
                if (cause == prestige_code::kHoarding) {
                    ++hoarding;
                    CHECK(amount <= 0);
                    season_hoard += amount;
                }
            }
            CHECK(season_hoard >= -p.hoard_cap);
            const CastroPrestige* c = s.prestige->castro(s.founded);
            REQUIRE(c != nullptr);
            if (c->season != open_season) {
                // A close: the account of the closed season is that of its events.
                for (const std::uint32_t cause : {prestige_code::kWinterStores, prestige_code::kHoarding, prestige_code::kAvoidableHunger,
                                                  prestige_code::kOpenReserve}) {
                    CHECK(c->last_account[cause] == from_events[cause]);
                }
                from_events = {};
                open_season = c->season;
            }
        }
        // Save in the middle of a season with the weekly look running, load and go on.
        const std::vector<std::byte> save = world.save();
        WorldConfig config;
        config.seed = 999;
        config.start_year = from_bce(250);
        World loaded(config);
        const CastroSetup systems = setup_castro(loaded, 0, kDataDir);
        REQUIRE_MESSAGE(systems, systems.error);
        REQUIRE(loaded.load(save));
        CHECK(loaded.state_hash() == world.state_hash());
        world.step_days(120);
        loaded.step_days(120);
        CHECK(loaded.state_hash() == world.state_hash());
        CHECK(*systems.prestige->castro(s.founded) == *s.prestige->castro(s.founded));
    }
    CHECK(stores_closes >= 1);    // seed 42: two autumn closes, most above lo justo
    CHECK(stores_unforeseen == 0);  // P1329: never without a proposal of the 106 or the 102
    MESSAGE("houses hoarding at a close: " << hoarding);
}

TEST_CASE("Prestige 0082 e: goals offered, chosen once and judged; the passive trust cap; save, load and continue (P1348, P1349)") {
    FoundingSetup a = founding(2);
    World& world = *a.world;
    const SettlementId castro = a.founded;
    const CastroPrestige* c = a.prestige->castro(castro);
    REQUIRE(c != nullptr);
    // The founding's assembly is tomorrow: the goals are offered, the roof first.
    CHECK(c->offer_day == world.days_elapsed());
    CHECK(c->goal == goal_code::kUnchosen);
    CHECK(c->offer[0] == goal_code::kRoof);
    const std::int64_t tomorrow = world.days_elapsed() + 1;
    CHECK(a.prestige->goal_reason(castro, goal_code::kRoof, tomorrow) == order_reason::kNone);
    CHECK(a.prestige->goal_reason(castro, goal_code::kNone, tomorrow) == order_reason::kNone);
    CHECK(a.prestige->goal_reason(castro, goal_code::kPeace, tomorrow) == order_reason::kInvalidParams);  // not offered
    for (const OrderRequest& o : a.zones->suggested(world, castro, tomorrow)) world.submit_order(o);
    OrderRequest choose;
    choose.day = tomorrow;
    choose.kind = order_kind::kChooseGoal;
    choose.target = castro;
    choose.params[0] = goal_code::kRoof;
    const OrderId first = world.submit_order(choose);
    const OrderId second = world.submit_order(choose);
    world.step_days(1);
    CHECK(world.orders().find(first)->status == OrderStatus::kApplied);
    CHECK(world.orders().find(second)->status == OrderStatus::kRejected);  // chosen once
    CHECK(a.prestige->castro(castro)->goal == goal_code::kRoof);

    // Halfway: save, load in a world that already ran, and both go on alike.
    world.step_days(100);
    const std::vector<std::byte> save = world.save();
    WorldConfig config;
    config.seed = 999;
    config.start_year = from_bce(250);
    World loaded(config);
    const CastroSetup systems = setup_castro(loaded, 0, kDataDir);
    REQUIRE_MESSAGE(systems, systems.error);
    loaded.step_days(3);
    REQUIRE(loaded.load(save));
    CHECK(loaded.state_hash() == world.state_hash());

    // To the 1st of November of 300 and past it: the roof is met (seed 2), +6 above techo_pasivo, +2 to each house.
    const PrestigeParams& p = a.prestige->data().params;
    bool met = false;
    std::int32_t raised_above = 0;
    for (int d = 0; d < 400; ++d) {
        const std::int32_t before = a.prestige->castro(castro)->prestige;
        world.step_days(1);
        loaded.step_days(1);
        std::vector<PersonId> well;  // heads raised today by «casa bien»
        for (const Event& e : world.events().between(world.days_elapsed(), world.days_elapsed())) {
            if (e.kind == event_kind::kGoal && goal_value::outcome_of(e.value) == goal_code::kMet) {
                met = true;
                CHECK(e.object == goal_code::kRoof);
                CHECK(a.prestige->castro(castro)->prestige == std::min(100, before + p.goal_prestige));
            }
            if (e.kind == event_kind::kTrustChange && event_kind::trust_cause_of(e.value) == event_kind::trust_cause::kHouseWell) {
                well.push_back(e.subject);
            }
            if (e.kind == event_kind::kHouseSeason && std::find(well.begin(), well.end(), e.subject) != well.end() &&
                static_cast<std::int32_t>((e.value >> 16) & 0xFF) > p.trust_passive_cap) {
                ++raised_above;  // P1348: «casa bien» never takes a house above the cap
            }
        }
    }
    CHECK(met);
    CHECK(raised_above == 0);
    CHECK(loaded.state_hash() == world.state_hash());
    CHECK(*systems.prestige->castro(castro) == *a.prestige->castro(castro));
    // A year later the spring offers again, and the roof met is not offered while every house has one.
    CHECK(a.prestige->castro(castro)->offer_day > 300);
}

TEST_CASE("Prestige 0082 e: the concord adds its causes and its level follows the thresholds (P1350)") {
    FoundingSetup a = founding(42);
    a.world->step_days(200);
    const Concord k = a.prestige->concord(*a.world, a.founded);
    const PrestigeParams& p = a.prestige->data().params;
    std::int32_t sum = 0;
    for (std::size_t i = 0; i < k.causes.size(); ++i) {
        sum += k.causes[i].points;
        if (i > 0) CHECK(k.causes[i - 1].points >= k.causes[i].points);
    }
    CHECK(sum == k.points);
    CHECK(k.level == (k.points >= p.concord_bad ? concord_code::kBad : k.points >= p.concord_tense ? concord_code::kTense : concord_code::kGood));
    // The goal «paz» reads the same concord.
    std::int64_t inside = 0;
    for (const ConcordCause& x : k.causes) inside += x.kind == concord_code::kDispute || x.kind == concord_code::kLeaving ? 1 : 0;
    CHECK(a.prestige->goal_progress(*a.world, a.founded, goal_code::kPeace).now == inside);
}

TEST_CASE("Prestige 0105: a reserve you proposed is judged at the harvest, the trust goes back to the middle; saved pending") {
    // Decision 0105 74 b (P1896-P1899): seed 2, the 106 at the first summer assembly, insisting.
    FoundingSetup a = founding(2);
    World& world = *a.world;
    const SettlementId castro = a.founded;
    for (const OrderRequest& o : a.zones->suggested(world, castro, world.days_elapsed() + 1)) world.submit_order(o);
    const AssemblyParams& ap = a.assembly->data().params;
    const PrestigeParams& p = a.prestige->data().params;
    // To the eve of the summer assembly.
    for (int guard = 0; guard < 400; ++guard) {
        const std::int64_t next = a.assembly->next_assembly_day(world, world.days_elapsed());
        REQUIRE(next > world.days_elapsed());
        if (season_of(date_from_days(world.config().start_year, next).day_of_year) == Season::Summer) {
            world.step_days(next - world.days_elapsed() - 1);
            break;
        }
        world.step_days(next - world.days_elapsed());
    }
    const Proposal* store = a.assembly->data().find(order_kind::kHarvestStore);
    REQUIRE(store != nullptr);
    OrderRequest o;
    o.day = world.days_elapsed() + 1;
    o.kind = order_kind::kHarvestStore;
    o.target = castro;
    for (const ProposalOption& opt : store->options) {
        if (opt.is_default || !opt.has_params || opt.params[0] <= 0) continue;
        for (std::size_t i = 0; i < assembly_code::kMaxProposalParams && i < kOrderParams - 1; ++i) o.params[i] = opt.params[i];
        break;
    }
    o.params[kOrderParams - 1] = 1;  // insisting
    const OrderId order = world.submit_order(o);
    REQUIRE(order != kNoOrder);
    world.step_days(1);
    const Order* voted = world.orders().find(order);
    REQUIRE(voted != nullptr);
    if (voted->status != OrderStatus::kApplied) {
        MESSAGE("the 106 did not pass with seed 2: nothing to judge");
        return;
    }
    REQUIRE(a.prestige->pending().size() == 1);
    CHECK(a.prestige->pending()[0].order == order);
    CHECK(a.prestige->pending()[0].what == result_code::kPendingProposal);
    const std::int64_t judge = a.prestige->pending()[0].judge;
    CHECK(judge > world.days_elapsed() + 180);
    CHECK(date_from_days(world.config().start_year, judge).day_of_year == 181);  // the 1st of July (meta_mes_siega 7)

    // Saved with it pending, loaded in a world that already ran: the same, and it goes on alike.
    const std::vector<std::byte> save = world.save();
    WorldConfig config;
    config.seed = 999;
    config.start_year = from_bce(250);
    World loaded(config);
    const CastroSetup systems = setup_castro(loaded, 0, kDataDir);
    REQUIRE_MESSAGE(systems, systems.error);
    loaded.step_days(3);
    REQUIRE(loaded.load(save));
    CHECK(loaded.state_hash() == world.state_hash());
    REQUIRE(systems.prestige->pending().size() == 1);
    CHECK(systems.prestige->pending()[0] == a.prestige->pending()[0]);

    bool judged = false;
    std::int32_t middle = 0;
    while (world.days_elapsed() <= judge) {
        const std::int32_t before = a.prestige->castro(castro)->prestige;
        world.step_days(1);
        loaded.step_days(1);
        for (const Event& e : world.events().between(world.days_elapsed(), world.days_elapsed())) {
            if (e.kind == event_kind::kResultJudged && result_value::what_of(e.value) == result_code::kProposal) {
                judged = true;
                CHECK(e.object == order);
                CHECK(result_value::kind_of(e.value) == order_kind::kHarvestStore);
                CHECK(result_value::insisted_of(e.value));
                const bool went = result_value::outcome_of(e.value) == result_code::kWent;
                CHECK(result_value::prestige_of(e.value) == (went ? p.prestige_right_insisted : -p.prestige_wrong_insisted));
                (void)before;
            }
            if (e.kind != event_kind::kTrustChange) continue;
            const std::uint32_t cause = event_kind::trust_cause_of(e.value);
            const std::int32_t delta = event_kind::trust_delta(e.value);
            if (cause == event_kind::trust_cause::kRight) CHECK(delta <= ap.trust_success);
            if (cause == event_kind::trust_cause::kWrong) CHECK(delta >= ap.trust_failure);
            if (cause == event_kind::trust_cause::kHouseWell) CHECK(false);  // P1896: «casa bien» no longer raises it
            if (cause == event_kind::trust_cause::kTowardMiddle) {
                ++middle;
                CHECK(std::abs(delta) <= p.trust_back);
            }
        }
    }
    CHECK(judged);
    CHECK(middle > 0);  // some house outside 40-60 in a year
    CHECK(loaded.state_hash() == world.state_hash());
    CHECK(*systems.prestige->castro(castro) == *a.prestige->castro(castro));
}

TEST_CASE("Prestige 0105: a hard year is the harvest that feeds the day, by the 1st of meta_mes_siega") {
    FoundingSetup a = founding(5);
    World& world = *a.world;
    const CastroPrestige* c = a.prestige->castro(a.founded);
    REQUIRE(c != nullptr);
    CHECK(c->weather_year == a.food->weather().year);
    // The class seen is the food's; before the year has been seen, nothing is hard.
    world.step_days(2 * kDaysPerYear);
    c = a.prestige->castro(a.founded);
    CHECK(c->weather_year == a.food->weather().year);
    CHECK(c->year_class == a.food->weather().year_class);
    // From 1 January to 30 June the harvest that feeds is that of last summer, whose agricultural year began
    // two Octobers ago: the class of the year before the current one (the current began last October).
    const std::int32_t doy = world.date().day_of_year;
    if (doy < 181) {
        const bool hard = c->last_class == food_code::kScarceYear || c->last_class == food_code::kBadYear;
        CHECK(a.prestige->hard_year(world, a.founded, world.days_elapsed()) == hard);
    } else if (doy < 273) {
        // From 1 July to 30 September, this summer's: the current year.
        const bool hard = c->year_class == food_code::kScarceYear || c->year_class == food_code::kBadYear;
        CHECK(a.prestige->hard_year(world, a.founded, world.days_elapsed()) == hard);
    }
}
