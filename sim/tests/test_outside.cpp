// E4a of the economy: what the castro gives out, the proposal 115 (economia.md
// §18-§19; ADR 0092).

#include <algorithm>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <span>
#include <string>
#include <vector>

#include "doctest.h"
#include "galsim/assembly.hpp"
#include "galsim/calendar.hpp"
#include "galsim/conflicts.hpp"
#include "galsim/event_kinds.hpp"
#include "galsim/food.hpp"
#include "galsim/larder.hpp"
#include "galsim/neighbours.hpp"
#include "galsim/orders.hpp"
#include "galsim/outside.hpp"
#include "galsim/scenario.hpp"
#include "galsim/trade.hpp"
#include "temp_dir.hpp"

using namespace galsim;

#ifndef GALSIM_DATA_DIR
#error "GALSIM_DATA_DIR must point to the repository's data/ folder"
#endif

namespace {

const std::string kDataDir = GALSIM_DATA_DIR;
constexpr std::uint8_t kMeira = 1;  // «los de abajo» (vecinos.json)

FoundingOptions e4_options(bool on) {
    FoundingOptions o;
    o.prestige = true;
    o.neighbours = true;
    o.conflicts = true;
    o.trade = true;
    o.larder = true;
    o.outside = on;
    return o;
}

FoundingSetup founding(std::uint64_t seed, bool on) {
    FoundingSetup s = create_founding(seed, from_bce(300), kDataDir, e4_options(on));
    REQUIRE_MESSAGE(s, s.error);
    return s;
}

// Steps until tomorrow is the assembly of `season` (at most two years).
void to_eve(FoundingSetup& s, Season season) {
    for (int i = 0; i < 2 * kDaysPerYear; ++i) {
        const std::int64_t tomorrow = s.world->days_elapsed() + 1;
        if (s.assembly->is_assembly_day(*s.world, s.founded, tomorrow) &&
            season_of(date_from_days(s.world->config().start_year, tomorrow).day_of_year) == season) {
            return;
        }
        s.world->step_days(1);
    }
    FAIL("no assembly of that season");
}

OrderRequest give_out(const FoundingSetup& s, std::uint8_t cls, std::uint8_t neighbour, std::int64_t basket, bool insist) {
    OrderRequest r;
    r.day = s.world->days_elapsed() + 1;
    r.kind = order_kind::kGiveOut;
    r.target = s.founded;
    r.params = {cls, neighbour, basket, insist ? 1 : 0};
    return r;
}

std::vector<Event> events_of(const World& world, std::uint32_t kind, std::int64_t from, std::int64_t to) {
    std::vector<Event> out;
    for (const Event& e : world.events().between(from, to)) {
        if (e.kind == kind) out.push_back(e);
    }
    return out;
}

// A seed whose autumn assembly of the first year passes a gift of barley to
// Meira (the vote is the houses'): the founding on that eve and the basket.
struct Gift {
    FoundingSetup s;
    std::int64_t basket = 0;
    OrderId order = kNoOrder;
};
// `days` > 0: a basket of that many days of their food (P1701), else 60 kg.
Gift autumn_gift(std::int64_t days = 0) {
    for (std::uint64_t seed = 1; seed <= 40; ++seed) {
        FoundingSetup s = founding(seed, true);
        to_eve(s, Season::Autumn);
        const std::int64_t kg = days > 0 ? days * std::max(1, s.neighbours->state(kMeira).size) * s.food->data().params.gift_kcal_person /
                                               s.food->good_kcal_per_kg(trade_good::kBarley) + 1
                                         : 60;
        const std::int64_t basket = outside_value::basket(trade_good::kBarley, kg);
        const OrderRequest r = give_out(s, outside_code::kGift, kMeira, basket, true);
        const AssemblyProbe probe = s.assembly->probe(*s.world, r);
        const FoodSystem::GiveOutPlan plan = s.food->give_out_plan(*s.world, s.founded, outside_code::kGift, kMeira, basket);
        if (probe.reason != order_reason::kNone || probe.decision.outcome != assembly_outcome::kPassed || plan.put_total <= 0) continue;
        // With `days`, what they put must be worth more than regalo_dias_grande days of their food.
        if (days > 0 && plan.put_total * 10 <= 10LL * s.food->data().params.gift_days_big * std::max(1, s.neighbours->state(kMeira).size) *
                                                   s.food->data().params.gift_kcal_person) {
            continue;
        }
        Gift g;
        g.order = s.world->submit_order(r);
        g.s = std::move(s);
        g.basket = basket;
        return g;
    }
    FAIL("no seed passes the gift");
    return {};
}

}  // namespace

TEST_CASE("E4a: the pure rules (the basket, the words of a share)") {
    const std::int64_t b = outside_value::basket(trade_good::kSheep, 3);
    CHECK(outside_value::basket_good(b) == trade_good::kSheep);
    CHECK(outside_value::basket_qty(b) == 3);
    const Fixed some = Fixed::lit(0.15);
    const Fixed much = Fixed::lit(0.4);
    CHECK(outside_rules::word(0, 100, some, much) == outside_code::kNothing);
    CHECK(outside_rules::word(10, 100, some, much) == outside_code::kLittle);
    CHECK(outside_rules::word(15, 100, some, much) == outside_code::kSome);
    CHECK(outside_rules::word(40, 100, some, much) == outside_code::kMuch);
    const std::int64_t share = outside_value::share(trade_good::kBarley, outside_code::kSome, true, 2, 123456, 200000, larder_code::kSpare);
    CHECK(outside_value::share_state(share) == larder_code::kSpare);
    CHECK(outside_value::share_good(share) == trade_good::kBarley);
    CHECK(outside_value::share_word(share) == outside_code::kSome);
    CHECK(outside_value::share_leader(share));
    CHECK(outside_value::share_arms(share) == 2);
    CHECK(outside_value::share_put(share) == 123456);
    CHECK(outside_value::share_asked(share) == 200000);
    outside_value::Delivery d;
    d.cls = outside_code::kFeast;
    d.neighbour = 4;
    d.outcome = outside_code::kArrived;
    d.days_x10 = 37;
    d.distrust = 15;
    d.fame = 7;
    d.kinship = 5;
    d.halves = 1;
    const outside_value::Delivery back = outside_value::delivery_of(outside_value::delivery(d));
    CHECK(back.cls == d.cls);
    CHECK(back.neighbour == d.neighbour);
    CHECK(back.days_x10 == 37);
    CHECK(back.distrust == 15);
    CHECK(back.fame == 7);
    CHECK(back.kinship == 5);
    CHECK(back.halves == 1);
}

TEST_CASE("E4a: without it, or unused, nothing changes (E-M36)") {
    FoundingSetup off = founding(7, false);
    FoundingSetup on = founding(7, true);
    for (int i = 0; i < 8; ++i) {
        off.world->step_days(50);
        on.world->step_days(50);
        REQUIRE(off.world->state_hash() == on.world->state_hash());
    }
    // Off, the 115 is refused at its assembly (no system yet).
    to_eve(off, Season::Autumn);
    const OrderId id = off.world->submit_order(give_out(off, outside_code::kGift, kMeira, outside_value::basket(trade_good::kBarley, 20), false));
    REQUIRE(id != kNoOrder);
    off.world->step_days(1);
    const Order* o = off.world->orders().find(id);
    REQUIRE(o != nullptr);
    CHECK(o->status == OrderStatus::kRejected);
    CHECK(o->reason == order_reason::kNoSystemYet);
}

TEST_CASE("E4a: what each house puts (A1-A3) and the gift to a neighbour (§18.3, §19.2, §19.4)") {
    Gift g = autumn_gift();
    World& world = *g.s.world;
    FoodSystem& food = *g.s.food;
    const NeighbourState before = g.s.neighbours->state(kMeira);
    world.step_days(1);  // the assembly
    const std::int64_t voted = world.days_elapsed();
    const FoodSystem::GiveOutPlan plan = food.give_out_plan(world, g.s.founded, outside_code::kGift, kMeira, g.basket);
    // A1: a house below its margin of the thing puts nothing; never above aporte_tope of what it may give.
    std::int64_t sum = 0;
    for (const FoodSystem::GiveOutHouse& h : plan.houses) {
        CHECK(h.puts <= h.cap);
        CHECK(h.cap <= h.can);
        if (h.state < larder_code::kBadYear) CHECK(h.puts == 0);
        sum += h.puts;
    }
    CHECK(sum == plan.put_total);
    CHECK(plan.put_total <= plan.target);
    const std::int64_t feasts = food.ledger(g.s.founded)->feasts;
    world.step_days(food.data().params.give_departure_days);
    const std::int64_t out_day = world.days_elapsed();
    CHECK(out_day == food.give_out_day(voted));
    const std::vector<Event> shares = events_of(world, event_kind::kGiveOutShare, out_day, out_day);
    const std::vector<Event> deliveries = events_of(world, event_kind::kDelivery, out_day, out_day);
    REQUIRE(deliveries.size() == 1);
    CHECK(deliveries[0].object == g.order);
    CHECK(!shares.empty());
    std::int64_t put = 0;
    for (const Event& e : shares) {
        CHECK(e.object == g.order);
        put += outside_value::share_put(e.value);
        CHECK(outside_value::share_put(e.value) <= outside_value::share_asked(e.value) * 2 + 1);
    }
    CHECK(put > 0);
    CHECK(food.ledger(g.s.founded)->feasts - feasts >= put);  // it left the castro with the feasts' line
    // The neighbour (the neighbours apply the delivery the same day).
    const outside_value::Delivery d = outside_value::delivery_of(deliveries[0].value);
    CHECK(d.neighbour == kMeira);
    CHECK(d.distrust > 0);
    const NeighbourState after = g.s.neighbours->state(kMeira);
    CHECK(after.distrust <= before.distrust);
    CHECK(after.fame >= std::min(100, before.fame) - 2);  // the monthly return towards 50 may take one
    CHECK(food.give_outs() == 1);
    // The ledger still adds up to the houses (E-M18 of the E2).
    std::int64_t stores = 0;
    for (const HouseFood& h : food.houses(world, g.s.founded)) stores += h.food + h.acorns + h.reserve;
    CHECK(food.ledger(g.s.founded)->stores() == stores);
}

TEST_CASE("E4a: deterministic, and saved and loaded it goes on the same; the gift comes back or a year passes (E-M31)") {
    Gift a = autumn_gift();
    Gift b = autumn_gift();
    a.s.world->step_days(3);
    b.s.world->step_days(3);
    REQUIRE(a.s.world->state_hash() == b.s.world->state_hash());
    const std::vector<std::byte> bytes = a.s.world->save();
    FoundingSetup other = founding(999, true);
    REQUIRE(other.world->load(std::span<const std::byte>(bytes)));
    CHECK(other.world->state_hash() == a.s.world->state_hash());
    CHECK(other.food->outside());
    for (int i = 0; i < 5; ++i) {
        a.s.world->step_days(100);
        other.world->step_days(100);
        REQUIRE(a.s.world->state_hash() == other.world->state_hash());
    }
    // 500 days after the gift: one answer, and never more than was given.
    const std::vector<Event> back = events_of(*a.s.world, event_kind::kNeighbourGives, 0, a.s.world->days_elapsed());
    std::int64_t given = 0;
    std::uint8_t good = trade_good::kNone;
    for (const Event& e : events_of(*a.s.world, event_kind::kGiveOutShare, 0, a.s.world->days_elapsed())) {
        given += outside_value::share_put(e.value);
        good = outside_value::share_good(e.value);
    }
    REQUIRE(back.size() == 1);
    CHECK(back[0].object == a.order);
    if (outside_value::gives_what(back[0].value) == outside_code::kReturned) {
        CHECK(outside_value::gives_good(back[0].value) == good);
        CHECK(outside_value::gives_qty(back[0].value) <= given);
        CHECK(outside_value::gives_qty(back[0].value) * 2 >= given - 2);  // regalo_vuelta_min 0,5
    }
}

TEST_CASE("E4a: the feast only after the harvest; it moves the kinship (§19.5)") {
    FoundingSetup s = founding(3, true);
    to_eve(s, Season::Summer);
    CHECK(s.food->give_out_reason(*s.world, s.founded, s.world->days_elapsed() + 1, outside_code::kFeast, kMeira, 0) ==
          order_reason::kNotPossible);
    to_eve(s, Season::Autumn);
    CHECK(s.food->give_out_reason(*s.world, s.founded, s.world->days_elapsed() + 1, outside_code::kFeast, kMeira, 0) == order_reason::kNone);
    // Not a castro (los de fuera), or a basket in a feast: refused.
    CHECK(s.food->give_out_reason(*s.world, s.founded, s.world->days_elapsed() + 1, outside_code::kFeast, 7, 0) == order_reason::kInvalidTarget);
    CHECK(s.food->give_out_reason(*s.world, s.founded, s.world->days_elapsed() + 1, outside_code::kFeast, kMeira, 5) == order_reason::kInvalidParams);
    CHECK(s.food->give_out_reason(*s.world, s.founded, s.world->days_elapsed() + 1, outside_code::kDeal, kMeira, 0) == order_reason::kNoSystemYet);
    const outside_value::Delivery feast = s.food->delivery_effect(*s.world, s.founded, outside_code::kFeast, kMeira, 25);
    const outside_value::Delivery gift = s.food->delivery_effect(*s.world, s.founded, outside_code::kGift, kMeira, 25);
    CHECK(feast.distrust == gift.distrust * 3 / 2);
    CHECK(feast.kinship == s.food->data().params.feast_kinship);
    CHECK(gift.kinship == 0);
    const FoodSystem::GiveOutPlan plan = s.food->give_out_plan(*s.world, s.founded, outside_code::kFeast, kMeira, 0);
    REQUIRE(plan.reason == order_reason::kNone);
    CHECK(plan.good == trade_good::kGrain);
    CHECK(plan.guests >= 1);
    CHECK(plan.target > 0);
}

TEST_CASE("E4a, second round: the bond of the gift lowers their thefts a year and is rebuilt after loading (P1700)") {
    Gift g = autumn_gift();
    World& world = *g.s.world;
    const NeighbourSystem& n = *g.s.neighbours;
    const NeighbourParams& np = n.neighbours().params;
    const std::int64_t eve = world.days_elapsed();
    CHECK(n.bond_factor(kMeira, eve) == Fixed::one());
    world.step_days(1 + g.s.food->data().params.give_departure_days);
    const std::int64_t out_day = world.days_elapsed();
    REQUIRE(events_of(world, event_kind::kDelivery, out_day, out_day).size() == 1);
    CHECK(n.bond_factor(kMeira, out_day) == np.theft_gift);
    CHECK(n.bond_factor(2, out_day) == Fixed::one());  // only the one that received it
    const std::int64_t span = g.s.food->data().params.gift_back_days;  // the same term (Iria, 26-12)
    CHECK(n.bond_factor(kMeira, out_day + span - 1) == np.theft_gift);
    CHECK(n.bond_factor(kMeira, out_day + span) == Fixed::one());
    // Saved and loaded, the bond is the same (it is read from the log).
    const std::vector<std::byte> bytes = world.save();
    FoundingSetup other = founding(999, true);
    REQUIRE(other.world->load(std::span<const std::byte>(bytes)));
    CHECK(other.neighbours->bond_factor(kMeira, out_day + 10) == np.theft_gift);
    for (int i = 0; i < 3; ++i) {
        world.step_days(40);
        other.world->step_days(40);
        REQUIRE(world.state_hash() == other.world->state_hash());
    }
    // A 107 «no lo han devuelto» cuts it (read from the log, as after loading).
    world.record_event(event_kind::kNeighbourGives, g.s.founded, g.order,
                       outside_value::gives(outside_code::kNoReturn, kMeira, trade_good::kNone, 0, 5));
    g.s.neighbours->after_load(world);
    CHECK(n.bond_factor(kMeira, world.days_elapsed()) == Fixed::one());
}

TEST_CASE("E4a, second round: the gift lowers the distrust `postura` shows (P1701)") {
    Gift g = autumn_gift(4);  // more than three days of their food: regalo_recelo_grande
    World& world = *g.s.world;
    ConflictSystem& conflicts = *g.s.conflicts;
    world.step_days(1);  // the assembly; tomorrow it goes out
    REQUIRE(conflicts.distrust_us(kMeira) == 0);
    // A grudge that reads 20 tomorrow (21 over a year, 21 x 364 / 365 = 20).
    conflicts.add_grudge_for_test(kMeira, 21, world.days_elapsed(), 1);
    world.step_days(g.s.food->data().params.give_departure_days);
    const std::int64_t out_day = world.days_elapsed();
    const std::vector<Event> deliveries = events_of(world, event_kind::kDelivery, out_day, out_day);
    REQUIRE(deliveries.size() == 1);
    const outside_value::Delivery d = outside_value::delivery_of(deliveries[0].value);
    INFO("days x10 ", d.days_x10, ", halves ", d.halves);
    REQUIRE(d.distrust == g.s.food->data().params.gift_distrust_big);
    CHECK(conflicts.distrust_us(kMeira) == 20 - d.distrust);  // 5
    // A gift never takes off more than there is, and does not pay for what comes later.
    conflicts.add_grudge_for_test(kMeira, 8, out_day, 1);
    CHECK(conflicts.distrust_us(kMeira) == 20 - d.distrust + 8);
}

TEST_CASE("E4a, second round: the other castros distrust one that does not return a gift (P1704)") {
    FoundingSetup s = founding(5, true);
    s.world->step_days(30);
    ConflictSystem& conflicts = *s.conflicts;
    const NeighbourSystem& n = *s.neighbours;
    const std::int32_t year = s.world->date().year;
    std::array<std::int32_t, neighbour_code::kCount> before{};
    for (std::uint8_t c = 0; c < neighbour_code::kCount; ++c) before[c] = conflicts.distrust_pair(c, kMeira);
    s.world->record_event(event_kind::kNeighbourGives, s.founded, 1,
                          outside_value::gives(outside_code::kNoReturn, kMeira, trade_good::kNone, 0, s.food->data().params.gift_unreturned_distrust));
    conflicts.read_outside(*s.world);
    std::int32_t raised = 0;
    for (std::uint8_t c = 0; c < neighbour_code::kCount; ++c) {
        const bool castro = c != kMeira && n.neighbours().neighbours[c].kind == neighbour_code::kCastro && n.exists(*s.world, c, year);
        const std::int32_t want = castro ? std::min(100, before[c] + s.food->data().params.gift_unreturned_distrust) : before[c];
        CHECK(conflicts.distrust_pair(c, kMeira) == want);
        raised += castro ? 1 : 0;
    }
    CHECK(raised >= 1);
}

TEST_CASE("E4a, second round: a house votes by what the 115 asks of it (P1705)") {
    std::int32_t lower = 0;
    for (std::uint64_t seed = 1; seed <= 10 && lower == 0; ++seed) {
        FoundingSetup s = founding(seed, true);
        to_eve(s, Season::Autumn);
        const auto probe = [&](std::int64_t kg) {
            const OrderRequest r = give_out(s, outside_code::kGift, kMeira, outside_value::basket(trade_good::kBarley, kg), true);
            return std::make_pair(s.assembly->probe(*s.world, r),
                                  s.food->give_out_plan(*s.world, s.founded, outside_code::kGift, kMeira, r.params[2]));
        };
        const AssemblyProbe small = probe(5).first;
        const auto [big, big_plan] = probe(400);
        if (small.reason != order_reason::kNone || big.reason != order_reason::kNone) continue;
        for (const FoodSystem::GiveOutHouse& h : big_plan.houses) {
            if (h.asked <= 0) continue;
            const auto vote_of = [&](const AssemblyProbe& p) {
                for (const HouseVote& v : p.decision.votes) {
                    if (v.house == h.house) return v.posture;
                }
                return Fixed::zero();
            };
            CHECK(vote_of(big) <= vote_of(small));
            lower += vote_of(big) < vote_of(small) ? 1 : 0;
        }
    }
    CHECK(lower >= 1);
}

TEST_CASE("E4a, third round: what is asked in days of its own food, and the phrase of the house asked (P1750)") {
    // A copy of data/ with aporte_dias_tope 4 against the data as they are (0: the rule of P1705).
    const std::filesystem::path dir = galsim::test::unique_temp_dir("galsim_outside_days");
    std::filesystem::create_directories(dir);
    for (const auto& entry : std::filesystem::directory_iterator(kDataDir)) {
        if (entry.path().extension() == ".json") std::filesystem::copy_file(entry.path(), dir / entry.path().filename());
    }
    {
        std::ifstream in(dir / "asamblea.json", std::ios::binary);
        std::stringstream text;
        text << in.rdbuf();
        std::string assembly = text.str();
        const std::string from = "\"id\": \"aporte_dias_tope\", \"tipo\": \"parametro\", \"valor\": 0,";
        const std::size_t at = assembly.find(from);
        REQUIRE(at != std::string::npos);
        assembly.replace(at, from.size(), "\"id\": \"aporte_dias_tope\", \"tipo\": \"parametro\", \"valor\": 4,");
        in.close();
        std::ofstream(dir / "asamblea.json", std::ios::binary) << assembly;
    }
    std::int32_t checked = 0;
    std::int32_t phrases = 0;
    for (std::uint64_t seed = 1; seed <= 10 && (checked == 0 || phrases == 0); ++seed) {
        FoundingSetup a = founding(seed, true);
        FoundingSetup b = create_founding(seed, from_bce(300), dir.string(), e4_options(true));
        REQUIRE_MESSAGE(b, b.error);
        to_eve(a, Season::Autumn);
        to_eve(b, Season::Autumn);
        REQUIRE(a.world->state_hash() == b.world->state_hash());
        const OrderRequest r = give_out(a, outside_code::kGift, kMeira, outside_value::basket(trade_good::kBarley, 20), true);
        const AssemblyProbe pa = a.assembly->probe(*a.world, r);
        const AssemblyProbe pb = b.assembly->probe(*b.world, r);
        if (pa.reason != order_reason::kNone || pb.reason != order_reason::kNone) continue;
        const FoodSystem::GiveOutPlan plan = a.food->give_out_plan(*a.world, a.founded, outside_code::kGift, kMeira, r.params[2]);
        const Fixed weight = a.assembly->data().params.weight_share;
        std::int8_t next_variant = assembly_code::kAsked;
        for (std::size_t h = 0; h < pa.decision.votes.size(); ++h) {
            const HouseVote& va = pa.decision.votes[h];
            const HouseVote& vb = pb.decision.votes[h];
            REQUIRE(va.house == vb.house);
            for (const ShownReason& s : vb.reasons) {
                if (s.reason != assembly_code::kSolidarity || s.sign >= 0) continue;
                if (s.which == assembly_code::kGenerous || s.which == assembly_code::kJealous) continue;
                ++phrases;
                CHECK(b.assembly->data().phrase(s.reason, s.which, s.sign) != nullptr);
                if (s.which != assembly_code::kCarries) {
                    CHECK(s.which == next_variant);  // the houses asked take the variants in turn
                    next_variant = static_cast<std::int8_t>(assembly_code::kAsked + (next_variant - assembly_code::kAsked + 1) % assembly_code::kAskedVariants);
                }
            }
            for (const FoodSystem::GiveOutHouse& gh : plan.houses) {
                if (gh.house != va.house || gh.asked <= 0 || gh.can <= 0 || gh.need_day <= 0) continue;
                if (abs(va.posture) == Fixed::one() || abs(vb.posture) == Fixed::one()) continue;  // clamped
                const Fixed part0 = Fixed::ratio(std::min(gh.asked, gh.can), gh.can);
                const Fixed part4 = std::min(Fixed::one(), Fixed::ratio(gh.asked_kcal, gh.need_day) / Fixed::lit(4.0));
                CHECK(vb.posture - va.posture == weight * part0 - weight * part4);
                ++checked;
            }
        }
    }
    CHECK(checked >= 1);
    CHECK(phrases >= 1);
    std::filesystem::remove_all(dir);
}
