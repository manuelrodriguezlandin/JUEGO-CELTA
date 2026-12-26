// The two ways of playing and the people who come up to the led person (ADR 0053).
#include <doctest.h>

#include <algorithm>
#include <cstdint>
#include <map>
#include <memory>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#include "galsim/agenda.hpp"
#include "galsim/conflicts.hpp"
#include "galsim/event_kinds.hpp"
#include "galsim/zones.hpp"
#include "galsim/food.hpp"
#include "galsim/larder.hpp"
#include "galsim/life.hpp"
#include "galsim/orders.hpp"
#include "galsim/scenario.hpp"
#include "text_game.hpp"

using namespace galsim;

#ifndef GALSIM_DATA_DIR
#error "GALSIM_DATA_DIR must point to the repository's data/ folder"
#endif

namespace {

FoundingSetup founding(std::uint64_t seed, std::uint8_t mode) {
    FoundingOptions options;
    options.mode = mode;
    FoundingSetup setup = create_founding(seed, from_bce(300), GALSIM_DATA_DIR, options);
    REQUIRE_MESSAGE(setup, setup.error);
    return setup;
}

PersonId first_leadable(const FoundingSetup& setup) {
    for (const PersonId id : setup.world->people().living()) {
        if (setup.life->can_lead(*setup.world, id)) return id;
    }
    return kNobody;
}

OrderRequest order(const World& world, std::uint32_t kind, PersonId target, std::array<std::int64_t, 4> params = {},
                   std::int64_t ahead = 1) {
    OrderRequest r;
    r.day = world.days_elapsed() + ahead;
    r.kind = kind;
    r.target = target;
    r.params = params;
    return r;
}

const Order& last_order(const World& world) { return world.orders().all().back(); }

std::vector<Event> approaches(const World& world, std::int64_t day) {
    std::vector<Event> out;
    for (const Event& e : world.events().between(day, day)) {
        if (e.kind == event_kind::kApproach) out.push_back(e);
    }
    return out;
}

}  // namespace

TEST_CASE("Life: El común has no state, keeps every hash and refuses the orders of Una vida") {
    FoundingSetup common = founding(42, play_mode::kCommon);
    FoundingSetup plain = create_founding(42, from_bce(300), GALSIM_DATA_DIR);
    REQUIRE(plain);
    CHECK_FALSE(common.life->has_state());
    CHECK(common.world->state_hash() == plain.world->state_hash());
    const PersonId someone = first_leadable(common);
    REQUIRE(common.world->submit_order(order(*common.world, order_kind::kPersonLead, someone)) != kNoOrder);
    common.world->step_days(1);
    CHECK(last_order(*common.world).status == OrderStatus::kRejected);
    CHECK(last_order(*common.world).reason == order_reason::kNotInMode);
    CHECK_FALSE(common.life->has_state());
    CHECK(common.life->led() == kNobody);
}

TEST_CASE("Life: the same seed lives the same Una vida, and nobody else's chance moves") {
    FoundingSetup a = founding(42, play_mode::kLife);
    FoundingSetup b = founding(42, play_mode::kLife);
    FoundingSetup common = founding(42, play_mode::kCommon);
    // The chats of M1 (no topics, no promises): the approaches only tell. M2 has its own test.
    a.life->set_talk_enabled(false);
    b.life->set_talk_enabled(false);
    // P594: in Una vida the community marks the help's zones on the first
    // day; El común compares with the same zones marked by the player.
    for (const OrderRequest& r : common.zones->suggested(*common.world, common.founded, common.world->days_elapsed() + 1)) {
        REQUIRE(common.world->submit_order(r) != kNoOrder);
    }
    const PersonId led = first_leadable(a);
    REQUIRE(led != kNobody);
    for (FoundingSetup* s : {&a, &b}) REQUIRE(s->world->submit_order(order(*s->world, order_kind::kPersonLead, led)) != kNoOrder);
    a.world->step_days(150);
    b.world->step_days(150);
    common.world->step_days(150);
    CHECK(a.world->state_hash() == b.world->state_hash());
    CHECK(a.life->led() == led);
    std::size_t count = 0;
    for (const Event& e : a.world->events().events()) count += e.kind == event_kind::kApproach ? 1U : 0U;
    MESSAGE("approaches in 150 days: " << count);
    CHECK(count >= 150);
    // The approaches only tell: the people, the castros and every other system are as in El común.
    CHECK(a.world->people().hash() == common.world->people().hash());
    CHECK(a.world->settlements().hash() == common.world->settlements().hash());
    CHECK(a.agenda->state_hash() == common.agenda->state_hash());
    CHECK(a.food->state_hash() == common.food->state_hash());
    CHECK(a.skills->state_hash() == common.skills->state_hash());
    CHECK(a.construction->state_hash() == common.construction->state_hash());
    CHECK(a.needs->state_hash() == common.needs->state_hash());
    CHECK(a.demography->state_hash() == common.demography->state_hash());
    CHECK(a.zones->state_hash() == common.zones->state_hash());
    CHECK_FALSE(a.zones->zones().empty());
    // The player's own zone orders are still the organiser's: vetoed.
    OrderRequest more;
    more.kind = order_kind::kZoneRemove;
    more.day = a.world->days_elapsed() + 1;
    more.target = a.zones->zones().front().id;
    REQUIRE(a.world->submit_order(more) != kNoOrder);
    a.world->step_days(1);
    CHECK(last_order(*a.world).status == OrderStatus::kRejected);
    CHECK(last_order(*a.world).reason == order_reason::kNotInMode);
}

TEST_CASE("Life: saved, loaded into a world that already ran, and going on identical") {
    FoundingSetup a = founding(7, play_mode::kLife);
    const PersonId led = first_leadable(a);
    REQUIRE(a.world->submit_order(order(*a.world, order_kind::kPersonLead, led)) != kNoOrder);
    REQUIRE(a.world->submit_order(order(*a.world, order_kind::kPersonRoutine, led, {2, 0, 0, 0}, 2)) != kNoOrder);
    a.world->step_days(70);
    const std::vector<std::byte> bytes = a.world->save();
    FoundingSetup other = founding(99, play_mode::kCommon);
    other.world->step_days(30);
    REQUIRE(other.world->load(bytes));
    CHECK(other.world->state_hash() == a.world->state_hash());
    CHECK(other.life->mode() == play_mode::kLife);
    CHECK(other.life->led() == led);
    CHECK(other.life->routines()[2].activity == agenda_code::kRest);
    a.world->step_days(60);
    other.world->step_days(60);
    CHECK(other.world->state_hash() == a.world->state_hash());
    // A save of El común loads back into El común.
    FoundingSetup c = founding(7, play_mode::kCommon);
    c.world->step_days(5);
    REQUIRE(other.world->load(c.world->save()));
    CHECK(other.life->mode() == play_mode::kCommon);
    CHECK_FALSE(other.life->has_state());
    CHECK(other.world->state_hash() == c.world->state_hash());
}

TEST_CASE("Life: in Una vida the organiser has no voice and the person orders are only hers") {
    FoundingSetup s = founding(42, play_mode::kLife);
    World& w = *s.world;
    const PersonId led = first_leadable(s);
    PersonId other = kNobody;
    for (const PersonId id : w.people().living()) {
        if (id != led && s.life->can_lead(w, id)) other = id;
    }
    REQUIRE(w.submit_order(order(w, order_kind::kPersonLead, led)) != kNoOrder);
    w.step_days(1);
    REQUIRE(s.life->led() == led);
    const std::uint32_t kinds[] = {order_kind::kRoofOrField, order_kind::kWorkPause, order_kind::kDilemmaSpringGap};
    for (const std::uint32_t kind : kinds) {
        REQUIRE(w.submit_order(order(w, kind, kind == order_kind::kWorkPause ? 1 : s.founded)) != kNoOrder);
        w.step_days(1);
        CHECK(last_order(w).status == OrderStatus::kRejected);
        CHECK(last_order(w).reason == order_reason::kNotInMode);
    }
    REQUIRE(w.submit_order(order(w, order_kind::kPersonSlot, other, {0, 0, 0, 0})) != kNoOrder);
    w.step_days(1);
    CHECK(last_order(w).reason == order_reason::kNotInMode);
    REQUIRE(w.submit_order(order(w, order_kind::kPersonSlot, led, {0, 0, 0, 0})) != kNoOrder);
    w.step_days(1);
    CHECK(last_order(w).status == OrderStatus::kApplied);
    // A child cannot be led.
    for (const PersonId id : w.people().living()) {
        const Person& p = w.people().all()[id - 1];
        if (p.home != s.founded || People::age_years(p, w.days_elapsed()) >= 12) continue;
        CHECK_FALSE(s.life->can_lead(w, id));
        REQUIRE(w.submit_order(order(w, order_kind::kPersonLead, id)) != kNoOrder);
        w.step_days(1);
        CHECK(last_order(w).reason == order_reason::kInvalidTarget);
        break;
    }
}

TEST_CASE("Life: a routine applies from the next day, counts as leaving the task, and goes when removed") {
    FoundingSetup s = founding(42, play_mode::kLife);
    World& w = *s.world;
    const PersonId led = first_leadable(s);
    REQUIRE(w.submit_order(order(w, order_kind::kPersonLead, led)) != kNoOrder);
    w.step_days(1);
    // Every evening, resting at home: never refused, and against the evening's task when there is one.
    REQUIRE(w.submit_order(order(w, order_kind::kPersonRoutine, led, {1, 0, 0, 0})) != kNoOrder);
    const SlotPlan before_plan = *s.agenda->plan(led, 1);
    w.step_days(1);
    CHECK(last_order(w).status == OrderStatus::kApplied);
    // The day of the order: still the house's plan (a lived slot never changes).
    CHECK(s.agenda->plan(led, 1)->activity == s.agenda->expected(led, 1)->activity);
    (void)before_plan;
    std::int64_t rested = 0;
    std::int64_t neglected = 0;
    for (int d = 0; d < 20; ++d) {
        w.step_days(1);
        rested += s.agenda->plan(led, 1)->activity == agenda_code::kRest ? 1 : 0;
        for (const Event& e : w.events().between(w.days_elapsed(), w.days_elapsed())) {
            neglected += e.kind == event_kind::kSlotNeglected && e.subject == led ? 1 : 0;
        }
    }
    CHECK(rested == 20);
    MESSAGE("afternoons left to rest: " << neglected << " of 20");
    CHECK(neglected > 0);
    REQUIRE(w.submit_order(order(w, order_kind::kPersonRoutine, led, {1, 0, 0, 1})) != kNoOrder);
    w.step_days(1);
    CHECK(s.life->routines()[1].activity == agenda_code::kNone);
    // A routine for another person, or with a task never done there, is refused.
    REQUIRE(w.submit_order(order(w, order_kind::kPersonRoutine, led, {0, 2, 0, 0})) != kNoOrder);
    w.step_days(1);
    CHECK(last_order(w).status == OrderStatus::kRejected);
}

TEST_CASE("Life: who comes up to her is where she is, and a decision never changes a slot already lived") {
    FoundingSetup s = founding(13, play_mode::kLife);
    World& w = *s.world;
    const PersonId led = first_leadable(s);
    REQUIRE(w.submit_order(order(w, order_kind::kPersonLead, led)) != kNoOrder);
    w.step_days(1);
    World copy{WorldConfig{}};
    const CastroSetup systems = setup_castro(copy, 0, GALSIM_DATA_DIR);
    REQUIRE(systems);
    Rng rng(5);
    std::size_t seen = 0;
    std::size_t elsewhere = 0;
    const auto before = [](const std::vector<Event>& all, std::size_t slot) {
        std::vector<Event> out;
        for (const Event& e : all) {
            if (approach_code::slot_of(e.value) < slot) out.push_back(e);
        }
        return out;
    };
    for (int d = 0; d < 60; ++d) {
        const std::vector<std::byte> bytes = w.save();
        REQUIRE(copy.load(bytes));
        copy.step_days(1);
        const std::vector<Event> plain = approaches(copy, copy.days_elapsed());
        REQUIRE(copy.load(bytes));
        // Some decisions of the day: another task (to the river), a skipped meal, a night at the open.
        const auto slot = static_cast<std::size_t>(rng.uniform_int(0, 2));
        const AgendaData& data = systems.agenda->data();
        const std::int64_t carry = data.find_activity("acarrear") - data.activities.data();
        const std::int64_t river = data.find_place("rio_fuente") - data.places.data();
        const bool to_river = rng.uniform_int(0, 1) == 1;
        (void)copy.submit_order(order(copy, order_kind::kPersonSlot, led,
                                      {static_cast<std::int64_t>(slot), to_river ? carry : 0, to_river ? river : 0, 0}));
        (void)copy.submit_order(order(copy, order_kind::kPersonMeal, led, {rng.uniform_int(0, 1), 0, 0, 0}));
        (void)copy.submit_order(order(copy, order_kind::kPersonNight, led, {1, 0, 0, 0}));
        copy.step_days(1);
        const std::vector<Event> decided = approaches(copy, copy.days_elapsed());
        // The slots before the decision were lived as they were.
        CHECK(before(plain, slot) == before(decided, slot));
        // Whoever comes is where she really is (QA of M1: "ir río" and a chat from home).
        const AgendaSystem& agenda = *systems.agenda;
        for (const Event& e : decided) {
            const std::size_t at = approach_code::slot_of(e.value);
            if (at == 0) continue;  // P546: a hand too, only from whoever is with her
            const SlotPlan* mine = agenda.plan(led, at);
            const SlotPlan* theirs = agenda.plan(static_cast<PersonId>(e.subject), at);
            REQUIRE(mine != nullptr);
            REQUIRE(theirs != nullptr);
            CHECK(mine->place == theirs->place);
            elsewhere += mine->place != agenda_code::kHome ? 1U : 0U;
        }
        seen += plain.size();
        w.step_days(1);
    }
    MESSAGE("approaches compared: " << seen << ", away from home: " << elsewhere);
    CHECK(seen > 0);
}

TEST_CASE("Life: a hand is asked by whoever is with her, at a task of the list, and not too often (P546, P547)") {
    for (const std::uint64_t seed : {42ULL, 7ULL}) {
        FoundingSetup s = founding(seed, play_mode::kLife);
        World& w = *s.world;
        const PersonId led = first_leadable(s);
        REQUIRE(w.submit_order(order(w, order_kind::kPersonLead, led)) != kNoOrder);
        w.step_days(1);
        REQUIRE(s.life->led() == led);
        const LifeData& data = s.life->data();
        const LifeParams& p = data.params;
        std::vector<std::pair<std::int64_t, PersonId>> helps;
        std::int64_t last_how = -1000;
        std::uint8_t last_detail = 0;
        for (int d = 0; d < 365 && s.life->led() != kNobody; ++d) {
            const bool ill_at_dawn = s.needs->bedridden(led);
            w.step_days(1);
            const std::int64_t today = w.days_elapsed();
            for (const LifeSystem::Approach& a : s.life->today()) {
                if (a.motive == approach_code::kHowAreYou) {
                    // Not again within como_esta_rearme days unless worse.
                    CHECK((today - last_how >= p.how_rearm_days || a.detail > last_detail));
                    CHECK(a.detail >= how_code::kWornOut);
                    CHECK(a.detail <= how_code::kIll);
                    last_how = today;
                    last_detail = a.detail;
                }
                if (a.motive != approach_code::kHelp) continue;
                CHECK_FALSE(ill_at_dawn);
                const SlotPlan* mine = s.agenda->plan(led, a.slot);
                const SlotPlan* theirs = s.agenda->plan(a.who, a.slot);
                REQUIRE(mine != nullptr);
                REQUIRE(theirs != nullptr);
                CHECK(mine->place == theirs->place);
                CHECK(theirs->activity == a.detail);
                REQUIRE(a.detail < data.help_activities.size());
                CHECK(data.help_activities[a.detail]);
                std::int32_t week = 1;
                for (const auto& [day, who] : helps) {
                    if (who == a.who) CHECK(today - day >= p.help_same_person_days);
                    week += today - day < 7 ? 1 : 0;
                }
                CHECK(week <= p.help_max_week);
                helps.emplace_back(today, a.who);
            }
        }
        MESSAGE("seed " << seed << ": " << helps.size() << " requests for a hand in a year");
        CHECK(!helps.empty());
    }
}

TEST_CASE("Life: the cuts of a day: who came, and the eve of the assembly in El común") {
    FoundingSetup s = founding(42, play_mode::kLife);
    s.life->set_talk_enabled(false);  // the cuts of M1 (M2: test_talk.cpp)
    World& w = *s.world;
    const PersonId led = first_leadable(s);
    REQUIRE(w.submit_order(order(w, order_kind::kPersonLead, led)) != kNoOrder);
    std::size_t matched = 0;
    std::size_t passing = 0;
    for (int d = 0; d < 40; ++d) {
        w.step_days(1);
        DayStart start;
        const std::vector<TimeCut> cuts = s.life->life_cuts(w, start);
        for (const LifeSystem::Approach& a : s.life->today()) {
            const bool found = std::any_of(cuts.begin(), cuts.end(), [&](const TimeCut& c) {
                return c.kind == cut_code::kApproach && c.who == a.who && c.slot == a.slot;
            });
            CHECK(found == a.cuts);
            matched += found ? 1U : 0U;
        }
        // Only the first charlas_que_cortan chats from outside her house cut (P501, P929); those of her house never (P586).
        std::size_t chat_cuts = 0;
        std::size_t chats = 0;
        std::size_t outside = 0;
        const PersonId house = s.agenda->household_of(led);
        for (const LifeSystem::Approach& a : s.life->today()) {
            if (a.motive != approach_code::kChat) continue;
            ++chats;
            outside += s.agenda->household_of(a.who) != house ? 1U : 0U;
        }
        for (const TimeCut& c : cuts) chat_cuts += c.kind == cut_code::kApproach && c.detail == approach_code::kChat ? 1U : 0U;
        CHECK(chat_cuts == std::min<std::size_t>(outside, static_cast<std::size_t>(s.life->data().params.chats_that_cut)));
        passing += chats - chat_cuts;
        CHECK(std::is_sorted(cuts.begin(), cuts.end(), [](const TimeCut& x, const TimeCut& y) { return x.slot < y.slot; }));
    }
    CHECK(matched > 0);
    MESSAGE("chats said in passing: " << passing);
    // El común: the eve of the next assembly cuts.
    FoundingSetup c = founding(42, play_mode::kCommon);
    const std::int64_t next = c.assembly->next_assembly_day(*c.world, c.world->days_elapsed() + 1);
    REQUIRE(next > c.world->days_elapsed() + 1);
    c.world->step_days(next - 1 - c.world->days_elapsed());
    const std::vector<TimeCut> cuts = c.life->common_cuts(*c.world, c.founded);
    CHECK(std::any_of(cuts.begin(), cuts.end(), [](const TimeCut& t) { return t.kind == cut_code::kAssemblyEve; }));
}

TEST_CASE("Una vida in the text: three cards, no organiser, and the person chosen by order 606") {
    text::GameOptions o;
    o.seed = 7;
    o.data_dir = GALSIM_DATA_DIR;
    o.founding.mode = play_mode::kLife;
    std::string error;
    std::unique_ptr<text::TextGame> game = text::TextGame::create(o, error);
    REQUIRE_MESSAGE(game != nullptr, error);
    std::ostringstream intro;
    game->intro(intro);
    CHECK(intro.str().find("¿QUIÉN ERES?") != std::string::npos);
    CHECK(intro.str().find("  3. ") != std::string::npos);
    std::ostringstream out;
    REQUIRE(game->execute("proponer techo a", out));
    CHECK(out.str().find("Primero elige quién eres") != std::string::npos);
    REQUIRE(game->execute("elegir 2", out));
    REQUIRE(game->led() != kNobody);
    std::ostringstream refused;
    REQUIRE(game->execute("proponer techo a", refused));
    CHECK(refused.str().find("no hay organizador") != std::string::npos);
    std::ostringstream followed;
    REQUIRE(game->execute("seguir", followed));
    CHECK((followed.str().find("Se corta el tiempo") != std::string::npos ||
           followed.str().find("Anochece") != std::string::npos));
    // In the day, «dormir» runs to the night and stops for what cuts the time (QA 2 of Uxía): a few times closes the day.
    for (int i = 0; i < 4; ++i) REQUIRE(game->execute("dormir", out));
    bool led = false;
    for (const Order& ord : game->world().orders().all()) {
        led = led || (ord.kind == order_kind::kPersonLead && ord.status == OrderStatus::kApplied);
    }
    CHECK(led);
}

TEST_CASE("Life: El común stops for the food only when a house in escasez does not reach the harvest, with an order (P1536, P1538)") {
    std::int64_t warned = 0;
    std::int64_t seeds_cut = 0;
    for (std::uint64_t run = 1; run <= 12; ++run) {
        const std::uint64_t seed = (run - 1) % 6 + 1;
        FoundingOptions options;
        options.larder = true;
        options.prestige = true;
        FoundingSetup c = create_founding(seed, from_bce(300), GALSIM_DATA_DIR, options);
        REQUIRE_MESSAGE(c, c.error);
        if (run > 6) c.food->force_next_year(food_code::kBadYear);  // the second half: a bad year
        World& w = *c.world;
        const LifeParams& p = c.life->data().params;
        std::map<std::uint64_t, std::int64_t> first;
        std::map<std::pair<std::uint64_t, std::uint8_t>, std::int64_t> seed_cut;
        bool any = false;
        for (int d = 0; d < (run > 6 ? 2 : 1) * kDaysPerYear; ++d) {
            w.step_days(1);
            const std::int64_t today = w.days_elapsed();
            const std::vector<TimeCut> cuts = c.life->common_cuts(w, c.founded);
            // Asked twice the same day, the same cuts (the text and Unreal may both ask).
            CHECK(cuts.size() == c.life->common_cuts(w, c.founded).size());
            for (const TimeCut& t : cuts) {
                if (t.kind != cut_code::kFoodLow && t.kind != cut_code::kSeedLow) continue;
                ++warned;
                any = true;
                const LarderHouse* h = c.larder->house(c.founded, static_cast<PersonId>(t.who));
                REQUIRE(h != nullptr);
                const std::vector<HouseFood> hs = c.food->houses(w, c.founded);
                if (t.kind == cut_code::kFoodLow) {
                    CHECK(h->state[larder_code::kFood] == larder_code::kScarce);
                    CHECK_FALSE(h->reaches_harvest());
                    CHECK((t.detail == 1 || t.detail == 2));
                    CHECK((c.food->lend_suggestion(w, c.founded, hs, h->house) != kNobody || c.food->reserve_possible(w, c.founded, hs, h->house)));
                    if (t.detail == 1) {
                        const auto [it, fresh] = first.try_emplace(t.who, today);
                        if (!fresh) CHECK(today - it->second >= p.food_warn_rearm_days);
                        it->second = today;
                    } else {
                        CHECK(first.count(t.who) == 1);
                        CHECK(h->days_left() < p.food_warn_last_days);
                    }
                } else {
                    REQUIRE(t.detail < food_code::kCrops);
                    CHECK(h->state[larder_code::kSeedFirst + t.detail] == larder_code::kScarce);
                    CHECK(c.food->in_seed_ask_window(w, t.detail));
                    CHECK(today % 7 == 0);
                    CHECK(c.food->lend_suggestion(w, c.founded, hs, h->house, t.detail) != kNobody);
                    const auto [it, fresh] = seed_cut.try_emplace({t.who, t.detail}, today);
                    if (!fresh) CHECK(today - it->second >= kDaysPerYear / 2);
                    it->second = today;
                }
            }
        }
        seeds_cut += any ? 1 : 0;
    }
    MESSAGE("food and seed cuts: " << warned << " in " << seeds_cut << " of 12 games (6 with a bad year)");
    CHECK(warned > 0);
}

TEST_CASE("Life: chats once a person and day, not again within 3 days, one of the house, with varied words (P585-P588)") {
    std::size_t chats = 0;
    std::size_t house_chats = 0;
    for (const std::uint64_t seed : {42ULL, 7ULL}) {
        FoundingSetup s = founding(seed, play_mode::kLife);
        s.life->set_talk_enabled(false);  // the chats without topic of M1 (P585-P588)
        World& w = *s.world;
        const PersonId led = first_leadable(s);
        REQUIRE(w.submit_order(order(w, order_kind::kPersonLead, led)) != kNoOrder);
        const LifeParams& p = s.life->data().params;
        std::map<PersonId, std::int64_t> last_chat;
        std::vector<std::uint8_t> yesterday;
        for (int d = 0; d < 200 && (d == 0 || s.life->led() == led); ++d) {
            const PersonId house = s.agenda->household_of(led);
            const bool ill_at_dawn = s.needs->bedridden(led);
            w.step_days(1);
            const std::int64_t today = w.days_elapsed();
            std::vector<PersonId> came;
            std::vector<std::uint8_t> phrases;
            std::int32_t ours = 0;
            for (const LifeSystem::Approach& a : s.life->today()) {
                CHECK(std::find(came.begin(), came.end(), a.who) == came.end());  // CH6
                came.push_back(a.who);
                if (a.motive == approach_code::kCareForMe) {
                    CHECK(a.slot == 0);         // CU2
                    CHECK_FALSE(ill_at_dawn);   // CU1
                }
                if (a.motive != approach_code::kChat) continue;
                ++chats;
                const bool mine = s.agenda->household_of(a.who) == house;
                ours += mine ? 1 : 0;
                house_chats += mine ? 1U : 0U;
                if (mine) CHECK_FALSE(a.cuts);  // CH9
                CHECK(a.detail >= chat_code::kComes);
                CHECK(a.detail < chat_code::kCodes);
                if (a.detail == chat_code::kBedtime) CHECK(a.slot == agenda_code::kEvening);
                if (a.detail >= chat_code::kHearth) {
                    CHECK(mine);
                    CHECK(s.agenda->plan(led, a.slot)->place == agenda_code::kHome);
                }
                if (a.detail == chat_code::kWorking) {
                    CHECK(s.agenda->plan(led, a.slot)->activity != agenda_code::kRest);
                    CHECK(s.agenda->plan(a.who, a.slot)->activity != agenda_code::kRest);
                }
                if (a.detail == chat_code::kYours) CHECK_FALSE(mine);
                CHECK(std::find(yesterday.begin(), yesterday.end(), a.detail) == yesterday.end());  // CH10
                const auto [it, fresh] = last_chat.try_emplace(a.who, today);
                if (!fresh) CHECK(today - it->second >= p.chat_same_person_days);  // CH7
                it->second = today;
                phrases.push_back(a.detail);
            }
            CHECK(ours <= p.house_chats_day);
            yesterday = phrases;
        }
    }
    MESSAGE(chats << " chats, " << house_chats << " of her house");
    CHECK(chats > 0);
    CHECK(house_chats * 10 <= chats * 4);  // CH8
}

TEST_CASE("Una vida in the text: QA 3 of Uxía (dormir and esperar by day, hablar, births, the ration, yo)") {
    text::GameOptions o;
    o.seed = 7;
    o.data_dir = GALSIM_DATA_DIR;
    o.founding.mode = play_mode::kLife;
    std::string error;
    std::unique_ptr<text::TextGame> game = text::TextGame::create(o, error);
    REQUIRE_MESSAGE(game != nullptr, error);
    std::ostringstream intro;
    game->intro(intro);
    const auto run = [&](std::string_view command) {
        std::ostringstream out;
        REQUIRE(game->execute(command, out));
        return out.str();
    };
    run("llevar 74");
    // «yo»: one header, in the second person (8).
    const std::string me = run("yo");
    CHECK(me.find("Deocena [74], mujer") == std::string::npos);
    CHECK(me.find("Tus oficios") != std::string::npos);
    CHECK(me.find("Tiene mano") == std::string::npos);
    // hablar: the name as the screen says it, and nobody who is not with her (2).
    CHECK(run("hablar Albura [7] como-esta").find("No sé con quién") == std::string::npos);
    CHECK(run("hablar Albura[7] como-esta").find("No sé con quién") == std::string::npos);
    CHECK(run("hablar 7 como-esta").find("no está contigo") != std::string::npos);
    // «esperar noche» keeps her tasks (1, P589): the morning task is still hers.
    const std::string waited = run("esperar noche");
    CHECK(waited.find("Descansar | Descansar") == std::string::npos);
    CHECK(waited.find("(dejas") == std::string::npos);
    run("dormir");
    // «dormir» by day warns first, the second time lies down (P589).
    const std::string warned = run("dormir");
    if (warned.find("Si te echas ahora, dejas:") != std::string::npos) {
        CHECK(game->living_slot() == 0);
        const std::string slept = run("dormir");
        CHECK(slept.find("Te echas a descansar") != std::string::npos);
        CHECK(game->living_slot() == agenda_code::kSlots);
        CHECK(slept.find("Hoy has dejado sin hacer") != std::string::npos);
    }
    run("dormir");
    // Eleven days into April, the house rations itself to reach the harvest (4): said, not hidden.
    std::string nights;
    for (int d = 0; d < 14; ++d) {
        nights += run("esperar noche");
        run("dormir");
    }
    CHECK(nights.find("Has comido a ración") != std::string::npos);
    CHECK(nights.find("Has comido poco.") == std::string::npos);
    CHECK(run("casa").find("se come a ración") != std::string::npos);
    CHECK(game->stats().chat_cuts_waiting == 0);  // CH11
    CHECK(game->stats().left_unshown == 0);       // PA1
}

TEST_CASE("Una vida in the text: QA 4 of Uxía (where she sleeps, the ration once, lying down, help when soaked)") {
    for (const auto& [seed, who] : {std::pair<std::uint64_t, const char*>{42, "llevar 51"}, {7, "llevar 74"}}) {
        text::GameOptions o;
        o.seed = seed;
        o.data_dir = GALSIM_DATA_DIR;
        o.founding.mode = play_mode::kLife;
        std::string error;
        std::unique_ptr<text::TextGame> game = text::TextGame::create(o, error);
        REQUIRE_MESSAGE(game != nullptr, error);
        std::ostringstream intro;
        game->intro(intro);
        const auto run = [&](std::string_view command) {
            std::ostringstream out;
            REQUIRE(game->execute(command, out));
            return out.str();
        };
        run(who);
        // The night's parte and «casa» say the same place (1).
        static const std::pair<const char*, const char*> kSame[] = {{"Duermes bajo tu techo", "bajo su techo"},
                                                                    {"Duermes bajo techo, en la cabaña sin acabar", "bajo techo, sin acabar"},
                                                                    {"Duermes en el abrigo", "en un abrigo"},
                                                                    {"Duermes en el castro viejo", "en Alto do Castro"},
                                                                    {"Duermes en casa de parientes", "con la casa de"}};
        int compared = 0;
        int rations = 0;
        for (int d = 0; d < 75 && game->led() != kNobody; ++d) {
            std::string day;
            if (d % 6 == 5) {
                day += run("dormir");
                if (game->living_slot() < agenda_code::kSlots) {
                    const std::string lying = run("dormir");
                    CHECK(lying.find("antes de dormir") == std::string::npos);  // 3
                    day += lying;
                }
            } else {
                for (int k = 0; k < 6 && game->living_slot() < agenda_code::kSlots; ++k) day += run("seguir");
            }
            const std::string home = run("casa");
            CHECK(home.find("bajo su techo; sin cabaña") == std::string::npos);
            for (const auto& [night, said] : kSame) {
                if (day.find(night) == std::string::npos) continue;
                CHECK_MESSAGE(home.find(std::string("Duerme esta noche ") + said) != std::string::npos, day, home);
                ++compared;
            }
            // The ration, once a day: in the parte, not again in the morning (2).
            const std::string morning = run("dormir");
            CHECK(morning.find("comiste a ración") == std::string::npos);
            rations += day.find("Has comido a ración") != std::string::npos ? 1 : 0;
        }
        CHECK(compared > 60);
        MESSAGE("seed " << seed << ": " << compared << " nights compared, " << rations << " with the ration told");
    }
}

TEST_CASE("Life: no hand asked in the morning when the morning and the afternoon expected are wet (QA 4 of Uxía, 4)") {
    std::size_t helps = 0;
    for (const std::uint64_t seed : {7ULL, 42ULL}) {
        FoundingSetup s = founding(seed, play_mode::kLife);
        World& w = *s.world;
        const PersonId led = first_leadable(s);
        REQUIRE(w.submit_order(order(w, order_kind::kPersonLead, led)) != kNoOrder);
        for (int d = 0; d < 365 && (d == 0 || s.life->led() == led); ++d) {
            w.step_days(1);
            const DayWeather& weather = s.needs->weather_today(w);
            const auto wet = [&](std::size_t slot, const SlotPlan* p) {
                return weather.rain[slot] == weather_code::kStorm ||
                       (weather.rain[slot] >= weather_code::kRain && p != nullptr && p->place != agenda_code::kHome);
            };
            for (const LifeSystem::Approach& a : s.life->today()) {
                if (a.motive != approach_code::kHelp) continue;
                ++helps;
                if (a.slot == 0) {
                    CHECK_FALSE((weather.rain[0] == weather_code::kStorm && wet(1, s.agenda->expected(led, 1))));
                } else {
                    CHECK_FALSE((wet(a.slot, s.agenda->plan(led, a.slot)) && wet(a.slot - 1, s.agenda->plan(led, a.slot - 1))));
                }
            }
        }
    }
    CHECK(helps > 0);
}

TEST_CASE("Life: a fight of her house, or her house set aside, cuts the evening (P806, QA 1 of 3b)") {
    FoundingOptions options;
    options.mode = play_mode::kLife;
    options.conflicts = true;
    FoundingSetup s = create_founding(31, from_bce(300), GALSIM_DATA_DIR, options);
    REQUIRE_MESSAGE(s, s.error);
    World& w = *s.world;
    const PersonId led = first_leadable(s);
    REQUIRE(w.submit_order(order(w, order_kind::kPersonLead, led)) != kNoOrder);
    w.step_days(1);
    REQUIRE(s.life->led() == led);
    DayStart start;
    const PersonId mine = s.agenda->household_of(led);
    PersonId other = kNobody;
    PersonId third = kNobody;
    for (const PersonId id : w.people().living()) {
        const PersonId h = s.agenda->household_of(id);
        if (h == mine && id != led) start.housemates.push_back(id);
        if (h != kNobody && h != mine && other == kNobody) other = h;
        if (h != kNobody && h != mine && h != other && third == kNobody) third = h;
    }
    REQUIRE(other != kNobody);
    REQUIRE(third != kNobody);
    const auto conflict_cuts = [&](std::uint8_t detail) {
        std::size_t n = 0;
        for (const TimeCut& c : s.life->life_cuts(w, start)) n += c.kind == cut_code::kConflict && c.detail == detail ? 1U : 0U;
        return n;
    };
    CHECK(conflict_cuts(cut_conflict::kFight) == 0);
    // Two other houses fight: nothing cuts her day.
    const std::uint32_t theirs = s.conflicts->open_test_house_conflict(w, conflict_code::kCauseWork, other, third, 2, true);
    REQUIRE(s.conflicts->close_test_conflict(w, theirs, conflict_code::kFight));
    CHECK(conflict_cuts(cut_conflict::kFight) == 0);
    // Hers does, in the evening; and so does her house set aside.
    const std::uint32_t ours = s.conflicts->open_test_house_conflict(w, conflict_code::kCauseBorders, other, mine, 2, true);
    REQUIRE(s.conflicts->close_test_conflict(w, ours, conflict_code::kFight));
    CHECK(conflict_cuts(cut_conflict::kFight) == 1);
    const std::uint32_t shun = s.conflicts->open_test_house_conflict(w, conflict_code::kCauseTrespass, third, mine, 2, true);
    REQUIRE(s.conflicts->close_test_conflict(w, shun, conflict_code::kShunning));
    CHECK(conflict_cuts(cut_conflict::kSetAside) == 1);
    for (const TimeCut& c : s.life->life_cuts(w, start)) {
        if (c.kind == cut_code::kConflict) CHECK(c.slot == agenda_code::kSlots - 1);
    }
}

TEST_CASE("Life: the death of her close kin of another house cuts the dawn, other deaths do not (P1627)") {
    FoundingSetup s = founding(42, play_mode::kLife);
    World& w = *s.world;
    const std::span<const Person> all = w.people().all();
    const auto close = [&](PersonId a, PersonId b) {
        const Person& x = all[a - 1];
        const Person& y = all[b - 1];
        return x.mother == b || x.father == b || y.mother == a || y.father == a ||
               (x.mother != kNobody && x.mother == y.mother) || (x.father != kNobody && x.father == y.father);
    };
    // Someone she can lead with a parent, child, brother or sister in another house.
    PersonId led = kNobody;
    PersonId kin = kNobody;
    for (const PersonId id : w.people().living()) {
        if (!s.life->can_lead(w, id)) continue;
        for (const PersonId k : w.people().living()) {
            if (k != id && all[k - 1].home == all[id - 1].home && s.agenda->household_of(k) != s.agenda->household_of(id) && close(id, k)) {
                led = id;
                kin = k;
                break;
            }
        }
        if (led != kNobody) break;
    }
    REQUIRE(led != kNobody);
    REQUIRE(w.submit_order(order(w, order_kind::kPersonLead, led)) != kNoOrder);
    w.step_days(1);
    REQUIRE(s.life->led() == led);
    DayStart start;
    PersonId stranger = kNobody;
    for (const PersonId id : w.people().living()) {
        if (id == led) continue;
        if (s.agenda->household_of(id) == s.agenda->household_of(led)) {
            start.housemates.push_back(id);
        } else if (stranger == kNobody && id != kin && all[id - 1].home == all[led - 1].home && !close(led, id) &&
                   all[id - 1].birth_day < w.days_elapsed() - 400) {
            stranger = id;
        }
    }
    REQUIRE(stranger != kNobody);
    CHECK(s.life->close_kin(w, kin));
    CHECK_FALSE(s.life->close_kin(w, stranger));
    REQUIRE(s.demography->kill(w, stranger, death_cause::kBackground));
    const auto death_cuts = [&](PersonId who) {
        std::size_t n = 0;
        for (const TimeCut& c : s.life->life_cuts(w, start)) {
            n += c.kind == cut_code::kHouse && (c.detail == cut_house::kDeath || c.detail == cut_house::kKinDeath) && c.who == who ? 1U : 0U;
        }
        return n;
    };
    CHECK(death_cuts(stranger) == 0);
    REQUIRE(s.demography->kill(w, kin, death_cause::kBackground));
    CHECK(death_cuts(kin) == 1);
    for (const TimeCut& c : s.life->life_cuts(w, start)) {
        if (c.who == kin && c.kind == cut_code::kHouse) {
            CHECK(c.detail == cut_house::kKinDeath);
            CHECK(c.slot == 0);
        }
    }
}
