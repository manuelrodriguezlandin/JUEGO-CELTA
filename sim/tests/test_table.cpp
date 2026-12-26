// E3c of the economy: the table of the barter (economia.md §17.6-§17.8, P1131-P1135; ADR 0083).
// El común's errand 910 and Una vida's offers (912), questions (915), counter-offers (913) and
// the trade of the week offered to her house (914), with the patience read from the log.

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <vector>

#include "doctest.h"
#include "galsim/assembly.hpp"
#include "galsim/calendar.hpp"
#include "galsim/event_kinds.hpp"
#include "galsim/food.hpp"
#include "galsim/life.hpp"
#include "galsim/orders.hpp"
#include "galsim/scenario.hpp"
#include "galsim/trade.hpp"

using namespace galsim;

#ifndef GALSIM_DATA_DIR
#error "GALSIM_DATA_DIR must point to the repository's data/ folder"
#endif

namespace {

const std::string kDataDir = GALSIM_DATA_DIR;

FoundingSetup game(std::uint64_t seed, std::uint8_t mode, bool prestige = false) {
    FoundingOptions o;
    o.mode = mode;
    o.trade = true;
    o.prestige = prestige;
    FoundingSetup s = create_founding(seed, from_bce(300), kDataDir, o);
    REQUIRE_MESSAGE(s, s.error);
    s.world->step_days(1);
    return s;
}

OrderRequest request(const World& w, std::uint32_t kind, PersonId target, std::int64_t p0, std::int64_t p1 = 0, std::int64_t p2 = 0,
                     std::int64_t p3 = 0) {
    OrderRequest r;
    r.day = w.days_elapsed() + 1;
    r.kind = kind;
    r.target = target;
    r.params = {p0, p1, p2, p3};
    return r;
}

const HouseFood* house_of(const std::vector<HouseFood>& hs, PersonId id) {
    for (const HouseFood& h : hs) {
        if (std::find(h.members.begin(), h.members.end(), id) != h.members.end()) return &h;
    }
    return nullptr;
}

std::vector<offer_value::Offer> offers_today(const World& w, PersonId led) {
    std::vector<offer_value::Offer> out;
    for (const Event& e : w.events().between(w.days_elapsed(), w.days_elapsed())) {
        if (e.kind == event_kind::kTradeOffer && e.object == led) out.push_back(offer_value::unpack(e.value));
    }
    return out;
}

std::int64_t today_count(const World& w, std::uint32_t kind) {
    std::int64_t n = 0;
    for (const Event& e : w.events().between(w.days_elapsed(), w.days_elapsed())) n += e.kind == kind ? 1 : 0;
    return n;
}

// A table: the led head of a house with heads, and another house with grain of some crop to
// spare (not close kin), on a day of the first two years; with the world saved that morning.
struct Table {
    std::uint64_t seed = 0;
    PersonId led = kNobody;
    PersonId other = kNobody;  // a member of the other house
    std::uint8_t sheep = trade_good::kNone;
    std::uint8_t grain = trade_good::kNone;
    std::vector<std::byte> eve;
};

Table find_table() {
    for (std::uint64_t seed = 1; seed < 12; ++seed) {
        FoundingSetup s = game(seed, play_mode::kLife);
        const std::vector<HouseFood> hs = s.food->houses(*s.world, s.founded);
        PersonId led = kNobody;
        for (const HouseFood& h : hs) {
            const PersonId head = s.assembly->head_of(*s.world, h.members, s.world->days_elapsed());
            if (led == kNobody && head != kNobody && s.life->can_lead(*s.world, head)) led = head;
        }
        if (led == kNobody) continue;
        OrderRequest r = request(*s.world, order_kind::kPersonLead, led, 0);
        REQUIRE(s.world->submit_order(r) != kNoOrder);
        s.world->step_days(1);
        if (s.life->led() != led) continue;
        for (int week = 0; week < 90; ++week) {
            s.world->step_days(7);
            if (s.life->led() != led) break;
            const std::vector<HouseFood> now = s.food->houses(*s.world, s.founded);
            const HouseFood* mine = house_of(now, led);
            if (mine == nullptr || !s.food->heads_house(*s.world, led, mine->members)) break;
            for (std::uint8_t k = trade_good::kCattle; k <= trade_good::kPig; ++k) {
                if (s.food->table_worth(*s.world, led, k, 1).holds < 1) continue;
                for (const HouseFood& o : now) {
                    if (&o == mine || s.food->house_bond(*s.world, mine->members, o.members) == 1) continue;
                    for (std::uint8_t g = 0; g <= trade_good::kBean; ++g) {
                        if (!s.food->table_worth(*s.world, o.house, g, 40).spare) continue;
                        if (s.food->table_patience(*s.world, led, o.members).left() < 3) continue;
                        return Table{seed, led, o.house, k, g, s.world->save()};
                    }
                }
            }
        }
    }
    return {};
}

FoundingSetup from(const Table& t) {
    FoundingSetup s = game(t.seed, play_mode::kLife);
    REQUIRE(s.world->load(std::span<const std::byte>(t.eve)));
    return s;
}

}  // namespace

TEST_CASE("E3c: the table of Una vida answers by the rule, keeps its patience in the log and is deterministic") {
    const Table t = find_table();
    REQUIRE(t.led != kNobody);
    CAPTURE(t.seed);
    // 1. A head for a kilo: they take it (unless they have that species to spare), and the trade is done.
    {
        FoundingSetup s = from(t);
        const std::int64_t before = s.food->table_worth(*s.world, t.led, t.sheep, 1).holds;
        REQUIRE(s.world->submit_order(request(*s.world, order_kind::kLifeOffer, t.other, t.sheep, 1, t.grain, 1)) != kNoOrder);
        s.world->step_days(1);
        const std::vector<offer_value::Offer> o = offers_today(*s.world, t.led);
        REQUIRE(o.size() == 1);
        CHECK(o[0].how == trade_how::kOffer);
        if (o[0].reply == trade_reply::kAccept) {
            CHECK(today_count(*s.world, event_kind::kTrade) >= 1);
            CHECK(s.food->table_worth(*s.world, t.led, t.sheep, 1).holds <= before);  // the head left (the day's births aside)
        } else {
            CHECK(o[0].reply == trade_reply::kHaveIt);
        }
    }
    // 2. A head for all they have to spare and much more: they take offence (trust cause 14, two rounds).
    {
        FoundingSetup s = from(t);
        REQUIRE(s.world->submit_order(request(*s.world, order_kind::kLifeOffer, t.other, t.sheep, 1, t.grain, 60000)) != kNoOrder);
        s.world->step_days(1);
        const std::vector<offer_value::Offer> o = offers_today(*s.world, t.led);
        REQUIRE(o.size() == 1);
        CHECK(o[0].reply == trade_reply::kOffended);
        bool trust = false;
        for (const Event& e : s.world->events().between(s.world->days_elapsed(), s.world->days_elapsed())) {
            trust = trust || (e.kind == event_kind::kTrustChange && e.object == t.led &&
                              event_kind::trust_cause_of(e.value) == event_kind::trust_cause::kTradeOffended &&
                              event_kind::trust_delta(e.value) < 0);
        }
        CHECK(trust);
        const std::vector<HouseFood> hs = s.food->houses(*s.world, s.founded);
        const FoodSystem::TablePatience p = s.food->table_patience(*s.world, t.led, house_of(hs, t.other)->members);
        CHECK(p.used == 2);
    }
    // 3. «¿Qué nos daríais?» (915), then their counter-offer taken (913) the same day: the trade.
    FoundingSetup a = from(t);
    FoundingSetup b = from(t);
    for (FoundingSetup* s : {&a, &b}) {
        REQUIRE(s->world->submit_order(request(*s->world, order_kind::kLifeAskOffer, t.other, t.sheep, 1, t.grain)) != kNoOrder);
        REQUIRE(s->world->submit_order(request(*s->world, order_kind::kLifeCounterAnswer, t.other, 1)) != kNoOrder);
        s->world->step_days(1);
    }
    const std::vector<offer_value::Offer> o = offers_today(*a.world, t.led);
    REQUIRE(o.size() == 2);
    CHECK(o[0].how == trade_how::kAsk);
    if (o[0].reply == trade_reply::kCounter) {
        CHECK(o[0].gets == t.grain);
        CHECK(o[0].gets_qty >= 1);
        CHECK(o[1].how == trade_how::kCounter);
        CHECK(o[1].reply == trade_reply::kTaken);
        CHECK(today_count(*a.world, event_kind::kTrade) >= 1);
    } else {
        CHECK((o[0].reply == trade_reply::kHaveIt || o[0].reply == trade_reply::kNothing));
    }
    CHECK(a.world->state_hash() == b.world->state_hash());
    // 4. The rounds run out within the week: «Lo dejamos aquí», and then no more (kEnough).
    const std::vector<HouseFood> hs = a.food->houses(*a.world, a.founded);
    const FoodSystem::TablePatience p = a.food->table_patience(*a.world, t.led, house_of(hs, t.other)->members);
    const bool same_week = a.world->days_elapsed() % 7 != 6;  // the next day still in this week
    for (int i = 0; i < p.full + 1; ++i) {
        REQUIRE(a.world->submit_order(request(*a.world, order_kind::kLifeAskOffer, t.other, t.sheep, 1, t.grain)) != kNoOrder);
    }
    // Save mid-week (the patience is in the log), load and go on: the same.
    const std::vector<std::byte> mid = a.world->save();
    FoundingSetup c = game(t.seed + 1, play_mode::kLife);
    REQUIRE(c.world->load(std::span<const std::byte>(mid)));
    CHECK(c.world->state_hash() == a.world->state_hash());
    a.world->step_days(1);
    c.world->step_days(1);
    CHECK(c.world->state_hash() == a.world->state_hash());
    if (same_week) {
        const std::vector<offer_value::Offer> rest = offers_today(*a.world, t.led);
        REQUIRE(!rest.empty());
        CHECK(rest.back().reply == trade_reply::kEnough);
        bool said = false;
        for (const offer_value::Offer& r : rest) said = said || r.enough || r.reply == trade_reply::kEnough;
        CHECK(said);
    }
    a.world->step_days(30);
    c.world->step_days(30);
    CHECK(c.world->state_hash() == a.world->state_hash());
}

TEST_CASE("E3c: each mode vetoes the other's orders of the table") {
    FoundingSetup common = game(3, play_mode::kCommon);
    const std::vector<HouseFood> hs = common.food->houses(*common.world, common.founded);
    REQUIRE(hs.size() >= 2);
    REQUIRE(common.world->submit_order(request(*common.world, order_kind::kLifeOffer, hs[1].house, trade_good::kSheep, 1, trade_good::kBarley, 10)) != kNoOrder);
    common.world->step_days(1);
    bool rejected = false;
    for (const Order& o : common.world->orders().all()) {
        rejected = rejected || (o.kind == order_kind::kLifeOffer && o.status == OrderStatus::kRejected && o.reason == order_reason::kNotInMode);
    }
    CHECK(rejected);
    FoundingSetup life = game(3, play_mode::kLife);
    const std::vector<HouseFood> ls = life.food->houses(*life.world, life.founded);
    REQUIRE(life.world->submit_order(request(*life.world, order_kind::kAskTrade, ls[0].house, ls[1].house, trade_good::kSheep, trade_good::kBarley, 10)) != kNoOrder);
    life.world->step_days(1);
    rejected = false;
    for (const Order& o : life.world->orders().all()) {
        rejected = rejected || (o.kind == order_kind::kAskTrade && o.status == OrderStatus::kRejected && o.reason == order_reason::kNotInMode);
    }
    CHECK(rejected);
}

TEST_CASE("E3c: your errand 910 puts two houses together, once a pair and week, and offends with too little") {
    // A pair that may trade, with sheep on one side and grain to spare on the other.
    for (std::uint64_t seed = 1; seed < 10; ++seed) {
        FoundingSetup s = game(seed, play_mode::kCommon, true);
        s.world->step_days(150);
        const std::vector<HouseFood> hs = s.food->houses(*s.world, s.founded);
        for (const HouseFood& a : hs) {
            for (const HouseFood& b : hs) {
                if (&a == &b) continue;
                for (std::uint8_t g = 0; g <= trade_good::kBean; ++g) {
                    if (s.food->errand_trade_block(*s.world, a.house, b.house, trade_good::kSheep, g, 5) != 0xFF) continue;
                    CAPTURE(seed);
                    const std::vector<std::byte> eve = s.world->save();
                    // Too much asked for what A may give: one of the two takes offence (cause 25 of the prestige, trust 14).
                    FoundingSetup x = game(seed, play_mode::kCommon, true);
                    REQUIRE(x.world->load(std::span<const std::byte>(eve)));
                    const std::int64_t huge = x.food->table_worth(*x.world, b.house, g, 1).holds;
                    REQUIRE(x.world->submit_order(request(*x.world, order_kind::kAskTrade, a.house, b.house, trade_good::kSheep, g, std::max<std::int64_t>(5, huge))) != kNoOrder);
                    x.world->step_days(1);
                    std::int64_t refused = 0, traded = 0;
                    for (const Event& e : x.world->events().between(x.world->days_elapsed(), x.world->days_elapsed())) {
                        refused += e.kind == event_kind::kTradeRefused && trade_value::refused_origin(e.value) == trade_origin::kErrand ? 1 : 0;
                        traded += e.kind == event_kind::kTrade && trade_value::origin_of(e.value) == trade_origin::kErrand ? 1 : 0;
                    }
                    CHECK(refused + traded <= 1);
                    // A small ask: a trade or a «no» (not heard, not interested), recorded with the errand's origin;
                    // a second 910 for the same pair in the week is refused before it goes.
                    FoundingSetup y = game(seed, play_mode::kCommon, true);
                    REQUIRE(y.world->load(std::span<const std::byte>(eve)));
                    REQUIRE(y.world->submit_order(request(*y.world, order_kind::kAskTrade, a.house, b.house, trade_good::kSheep, g, 5)) != kNoOrder);
                    y.world->step_days(1);
                    std::int64_t outcome = 0;
                    for (const Event& e : y.world->events().between(y.world->days_elapsed(), y.world->days_elapsed())) {
                        outcome += (e.kind == event_kind::kTradeRefused && trade_value::refused_origin(e.value) == trade_origin::kErrand) ||
                                           (e.kind == event_kind::kTrade && trade_value::origin_of(e.value) == trade_origin::kErrand)
                                       ? 1
                                       : 0;
                    }
                    CHECK(outcome == 1);
                    if (y.world->days_elapsed() % 7 != 6) {
                        CHECK(y.food->errand_trade_block(*y.world, a.house, b.house, trade_good::kSheep, g, 5) == trade_reason::kTradedWeek);
                    }
                    // Deterministic.
                    FoundingSetup z = game(seed, play_mode::kCommon, true);
                    REQUIRE(z.world->load(std::span<const std::byte>(eve)));
                    REQUIRE(z.world->submit_order(request(*z.world, order_kind::kAskTrade, a.house, b.house, trade_good::kSheep, g, 5)) != kNoOrder);
                    z.world->step_days(1);
                    CHECK(z.world->state_hash() == y.world->state_hash());
                    return;
                }
            }
        }
    }
    FAIL("no pair of houses that may trade");
}

TEST_CASE("E3c: the trade of the week offered to her house waits for her answer (914, P1133)") {
    // The first led head (seeds from 1) whose house is offered a trade of the week within two years.
    for (std::uint64_t seed = 1; seed < 8; ++seed) {
        FoundingSetup base = game(seed, play_mode::kLife);
        const std::vector<HouseFood> hs = base.food->houses(*base.world, base.founded);
        for (const HouseFood& h : hs) {
            FoundingSetup s = game(seed, play_mode::kLife);
            const PersonId head = s.assembly->head_of(*s.world, h.members, s.world->days_elapsed());
            if (head == kNobody || !s.life->can_lead(*s.world, head)) continue;
            REQUIRE(s.world->submit_order(request(*s.world, order_kind::kPersonLead, head, 0)) != kNoOrder);
            s.world->step_days(1);
            if (s.life->led() != head) continue;
            std::vector<std::byte> eve = s.world->save();
            for (int d = 0; d < 2 * kDaysPerYear && s.life->led() == head; ++d) {
                eve = s.world->save();
                s.world->step_days(1);
                const FoodSystem::LifeOffer* offer = s.food->life_offer(s.world->days_elapsed());
                if (offer == nullptr || !offer->decides) continue;
                CAPTURE(seed);
                CAPTURE(head);
                // Without an answer, no trade with her house: the offer waits (102 kUnanswered), and it reaches her as a chat that cuts.
                CHECK_FALSE(offer->done);
                bool shown = false;
                for (const LifeSystem::Approach& ap : s.life->today()) shown = shown || (ap.motive == approach_code::kTrade && ap.who == offer->asker && ap.cuts);
                CHECK(shown);
                bool waited = false;
                for (const offer_value::Offer& o : offers_today(*s.world, head)) waited = waited || (o.how == trade_how::kToYou && o.reply == trade_reply::kUnanswered);
                CHECK(waited);
                // «Trato hecho.» (914 yes): the trade is done, by her answer.
                const PersonId asker = offer->asker;
                FoundingSetup y = game(seed, play_mode::kLife);
                REQUIRE(y.world->load(std::span<const std::byte>(eve)));
                REQUIRE(y.world->submit_order(request(*y.world, order_kind::kLifeTradeAnswer, asker, 1)) != kNoOrder);
                y.world->step_days(1);
                const FoodSystem::LifeOffer* yes = y.food->life_offer(y.world->days_elapsed());
                REQUIRE(yes != nullptr);
                CHECK(yes->done);
                bool by_her = false;
                for (const Event& e : y.world->events().between(y.world->days_elapsed(), y.world->days_elapsed())) {
                    by_her = by_her || (e.kind == event_kind::kTrade && trade_value::origin_of(e.value) == trade_origin::kAnswer);
                }
                CHECK(by_her);
                return;
            }
        }
    }
    MESSAGE("no offer of the week to a led head's house in the seeds tried (E-M27 counts how often)");
}
