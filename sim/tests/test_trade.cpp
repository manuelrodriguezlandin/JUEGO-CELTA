// E3 of the economy: the barter inside the castro (economia.md §17; ADR 0080).

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <vector>

#include "doctest.h"
#include "galsim/calendar.hpp"
#include "galsim/event_kinds.hpp"
#include "galsim/food.hpp"
#include "galsim/larder.hpp"
#include "galsim/scenario.hpp"
#include "galsim/trade.hpp"

using namespace galsim;

#ifndef GALSIM_DATA_DIR
#error "GALSIM_DATA_DIR must point to the repository's data/ folder"
#endif

namespace {

const std::string kDataDir = GALSIM_DATA_DIR;

FoundingSetup founding(std::uint64_t seed, bool trade, std::uint8_t year_class = food_code::kBadYear) {
    FoundingOptions options;
    options.forced_first_year = year_class;
    options.trade = trade;
    FoundingSetup setup = create_founding(seed, from_bce(300), kDataDir, options);
    REQUIRE_MESSAGE(setup, setup.error);
    REQUIRE(setup.food != nullptr);
    return setup;
}

std::int64_t count(const World& world, std::uint32_t kind) {
    std::int64_t n = 0;
    for (const Event& e : world.events().between(0, world.days_elapsed())) n += e.kind == kind ? 1 : 0;
    return n;
}

std::int64_t stores_of(const std::vector<HouseFood>& houses) {
    std::int64_t s = 0;
    for (const HouseFood& h : houses) s += h.food + h.acorns + h.reserve;
    return s;
}

trade_rules::Tiers tiers(std::int64_t just, std::int64_t margin) {
    trade_rules::Tiers t;
    t.breaks = {just, margin, 2 * margin};
    t.need = {Fixed::from_int(3), Fixed::lit(1.5), Fixed::one(), Fixed::lit(0.5)};
    return t;
}

}  // namespace

TEST_CASE("E3: the rules of what a thing is worth are exact and never turn round (§17.2, E-M5)") {
    using namespace trade_rules;
    const Tiers t = tiers(100'000, 125'000);
    // By tiers: 10 000 below lo justo x 3, 25 000 in amber x 1,5, 15 000 above el margen x 1.
    CHECK(stretch(t, 90'000, 140'000) == 30'000 + 37'500 + 15'000);
    CHECK(stretch(t, 140'000, 90'000) == 0);
    CHECK(stretch(t, 300'000, 310'000) == 5'000);  // «le sobra»: x 0,5
    for (const std::int64_t x : {-5'000LL, 0LL, 50'000LL, 99'999LL, 100'000LL, 124'000LL, 200'000LL, 260'000LL}) {
        for (const std::int64_t v : {1LL, 7LL, 1'000LL, 33'333LL, 100'000LL, 777'777LL}) {
            const std::int64_t up = fill_for(t, x, v);
            CHECK(stretch(t, x, x + up) >= v);
            CHECK(stretch(t, x, x + up - 1) < v);
            const std::int64_t down = empty_for(t, x, v);
            CHECK(stretch(t, x - down, x) <= v);
            CHECK(stretch(t, x - down - 1, x) > v);
        }
        // Receiving a stretch is never worth more than giving the one below it.
        for (const std::int64_t q : {1LL, 500LL, 40'000LL}) CHECK(stretch(t, x, x + q) <= stretch(t, x - q, x));
    }
    CHECK(midpoint(16, 64, Fixed::zero()) == 32);
    CHECK(midpoint(8'000, 62'000, Fixed::zero()) == 22'271);  // §17.3: about 23 kg
    CHECK(midpoint(100, 400, Fixed::lit(0.10)) == 219);  // lit(0.10) is a hair under 0.1: floored
    CHECK(midpoint(100, 400, Fixed::lit(-0.10)) == 181);
    CHECK(midpoint(100, 101, Fixed::lit(0.10)) == 101);  // inside [lo, hi]
    CHECK(speech_shift(3, Fixed::lit(0.02), Fixed::lit(0.10)) == Fixed::lit(0.02) * Fixed::from_int(3));
    CHECK(speech_shift(9, Fixed::lit(0.02), Fixed::lit(0.10)) == Fixed::lit(0.10));
    CHECK(speech_shift(-9, Fixed::lit(0.02), Fixed::lit(0.10)) == -Fixed::lit(0.10));
    // The fast products are the general ones of the food.
    for (const std::int64_t x : {1LL, 77LL, 123'456LL, 1LL << 31, (1LL << 40) + 12'345, (1LL << 50) + 7}) {
        for (const std::int64_t r : {1LL, 3LL << 31, (1LL << 32) + 1, 5LL << 32, (1LL << 39) - 3}) {
            CHECK(mul_q32(x, r) == food_classes::mul_div(x, r, std::int64_t{1} << 32));
            if (x / r < (1LL << 30)) CHECK(div_q32(x, r) == food_classes::mul_div(x, std::int64_t{1} << 32, r));
        }
    }
    CHECK(isqrt(0) == 0);
    CHECK(isqrt(99) == 9);
    CHECK(isqrt(std::uint64_t{1} << 62) == std::uint64_t{1} << 31);
    // The events.
    const std::int64_t v = trade_value::pack(trade_good::kSheep, 2, trade_good::kBarley, 106'200, trade_origin::kRule, trade_lack::kHunger);
    CHECK(trade_value::gave_good(v) == trade_good::kSheep);
    CHECK(trade_value::gave_qty(v) == 2);
    CHECK(trade_value::got_good(v) == trade_good::kBarley);
    CHECK(trade_value::got_qty(v) == 106'200);
    CHECK(trade_value::origin_of(v) == trade_origin::kRule);
    CHECK(trade_value::lack_of(v) == trade_lack::kHunger);
    const std::int64_t r = trade_value::refused(trade_reason::kNotWorth, trade_lack::kSeed, trade_good::kMillet, 9'000, trade_good::kBean);
    CHECK(trade_value::reason_of(r) == trade_reason::kNotWorth);
    CHECK(trade_value::refused_lack(r) == trade_lack::kSeed);
    CHECK(trade_value::asked_of(r) == trade_good::kMillet);
    CHECK(trade_value::asked_qty(r) == 9'000);
    CHECK(trade_value::offered_of(r) == trade_good::kBean);
}

TEST_CASE("E3: the barter is deterministic, keeps its floors and survives save and load") {
    // The first seed from 1 with trades in its first two years (one of them forced bad).
    std::uint64_t seed = 1;
    for (; seed < 40; ++seed) {
        FoundingSetup probe = founding(seed, true);
        probe.world->step_days(2 * kDaysPerYear);
        if (count(*probe.world, event_kind::kTrade) >= 2) break;
    }
    REQUIRE(seed < 40);
    FoundingSetup a = founding(seed, true);
    FoundingSetup b = founding(seed, true);
    CHECK(a.food->trade());
    std::int64_t trades = 0;
    for (int day = 0; day < 2 * kDaysPerYear; ++day) {
        a.world->step_days(1);
        b.world->step_days(1);
        const std::int64_t today = a.world->days_elapsed();
        for (const FoodSystem::TradeDone& t : a.food->trades(today)) {
            ++trades;
            CAPTURE(today);
            // Each house values what it gets above what it gives, by its demand (§17.3).
            CHECK(t.asker_got_value >= trade_rules::mul_fixed(t.asker_lost_value, t.asker_demand));
            CHECK(t.giver_got_value >= trade_rules::mul_fixed(t.giver_lost_value, t.giver_demand));
            CHECK(t.lo <= t.mid);
            CHECK(t.mid <= t.hi);
            CHECK(t.asker != t.giver);
            // Never between close kin (§17.4).
            std::vector<PersonId> ma, mb;
            for (const HouseFood& h : a.food->houses(*a.world, a.founded)) {
                for (const PersonId id : h.members) {
                    if (id == t.asker) ma = h.members;
                    if (id == t.giver) mb = h.members;
                }
            }
            if (!ma.empty() && !mb.empty()) CHECK(a.food->house_bond(*a.world, ma, mb) != 1);
            // The last head only with hunger (E-M25).
            if (t.asker_no_heads) CHECK(t.asker_hungry);
        }
        // The ledger never changes with a trade; heads never below zero.
        if (today % 7 == 5) {
            const std::vector<HouseFood> hs = a.food->houses(*a.world, a.founded);
            CHECK(a.food->ledger(a.founded)->stores() == stores_of(hs));
            for (const HouseFood& h : hs) {
                for (const Fixed v : h.heads) CHECK(v >= Fixed::zero());
                std::int64_t sum = 0;
                for (const std::int64_t c : h.classes) sum += c;
                CHECK(sum == h.food);
            }
        }
    }
    CHECK(a.world->state_hash() == b.world->state_hash());
    MESSAGE("seed " << seed << ": " << trades << " trades, " << count(*a.world, event_kind::kTradeRefused) << " refusals");
    CHECK(trades == count(*a.world, event_kind::kTrade));
    for (const Event& e : a.world->events().between(0, a.world->days_elapsed())) {
        if (e.kind != event_kind::kTrade) continue;
        CHECK(e.subject != e.object);
        CHECK(trade_value::gave_qty(e.value) > 0);
        CHECK(trade_value::got_qty(e.value) > 0);
        CHECK(trade_value::lack_of(e.value) >= trade_lack::kHunger);
        CHECK(trade_value::lack_of(e.value) <= trade_lack::kHerd);
    }

    // Save, load into another world and go on: the same, with the barter still on.
    const std::vector<std::byte> save = a.world->save();
    FoundingSetup c = founding(seed + 1, false);
    REQUIRE(c.world->load(std::span<const std::byte>(save)));
    CHECK(c.food->trade());
    CHECK(c.world->state_hash() == a.world->state_hash());
    a.world->step_days(400);
    c.world->step_days(400);
    CHECK(c.world->state_hash() == a.world->state_hash());
    CHECK(count(*c.world, event_kind::kTrade) == count(*a.world, event_kind::kTrade));
}

TEST_CASE("E3: without the barter nothing changes (E-M29)") {
    FoundingSetup off = founding(7, false);
    FoundingSetup plain = [] {
        FoundingOptions options;
        options.forced_first_year = food_code::kBadYear;
        FoundingSetup s = create_founding(7, from_bce(300), kDataDir, options);
        REQUIRE_MESSAGE(s, s.error);
        return s;
    }();
    CHECK(!off.food->trade());
    off.world->step_days(500);
    plain.world->step_days(500);
    CHECK(off.world->state_hash() == plain.world->state_hash());
    CHECK(count(*off.world, event_kind::kTrade) == 0);
    CHECK(count(*off.world, event_kind::kTradeRefused) == 0);
    // A game saved without the barter loads without it.
    FoundingSetup on = founding(8, true);
    REQUIRE(on.world->load(std::span<const std::byte>(off.world->save())));
    CHECK(!on.food->trade());
    CHECK(on.world->state_hash() == off.world->state_hash());
}

TEST_CASE("E3b: the pure rules of what is usually given (§17.6, P1129)") {
    using namespace trade_rules;
    CHECK(rate_x1000(3, 2) == 1500);
    CHECK(rate_x1000(0, 5) == 0);
    CHECK(rate_x1000(5, 0) == 0);
    std::vector<std::int64_t> v = {9, 1, 5, 7};
    CHECK(median(v) == 5);  // the lower middle one of an even count
    std::vector<std::int64_t> none;
    CHECK(median(none) == 0);
    // The midpoint of the two medians (geometric mean); a side missing, the median of all.
    CHECK(usual_rate(4000, 9000, 1) == 6000);
    CHECK(usual_rate(0, 9000, 7000) == 7000);
    CHECK(usual_rate(4000, 0, 7000) == 7000);
    CHECK(arrow(111, 100, Fixed::lit(0.10)) == 1);
    CHECK(arrow(109, 100, Fixed::lit(0.10)) == 0);
    CHECK(arrow(91, 100, Fixed::lit(0.10)) == 0);
    CHECK(arrow(89, 100, Fixed::lit(0.10)) == -1);
    CHECK(arrow(50, 0, Fixed::lit(0.10)) == 0);
}

TEST_CASE("E3b: the larder says what is usually given, read only (§17.6, P1129)") {
    const auto make = [](bool larder) {
        FoundingOptions options;
        options.forced_first_year = food_code::kBadYear;
        options.trade = true;
        options.larder = larder;
        FoundingSetup setup = create_founding(3, from_bce(300), kDataDir, options);
        REQUIRE_MESSAGE(setup, setup.error);
        return setup;
    };
    FoundingSetup a = make(true);
    FoundingSetup b = make(false);
    REQUIRE(a.larder != nullptr);
    std::int64_t tables = 0;
    for (int day = 0; day < 120; ++day) {
        a.world->step_days(1);
        b.world->step_days(1);
        // The larder changes nothing (it has no state).
        REQUIRE(a.world->state_hash() == b.world->state_hash());
        const LarderTradeTable* table = a.larder->trade_table(a.founded);
        if (table == nullptr || table->day != a.world->days_elapsed()) continue;
        ++tables;
        // The houses' appraisals: the same houses as the food, with a unit of each good.
        std::array<std::int64_t, food_code::kClasses> unit{};
        for (std::uint8_t g = 0; g <= trade_good::kBean; ++g) unit[g] = a.larder->quote_unit_kcal(g);
        const std::vector<TradeAppraisal> houses = a.food->trade_appraisals(*a.world, a.founded, unit);
        CHECK(houses.size() == a.food->houses_processed(*a.world, a.founded).size());
        for (const TradeAppraisal& h : houses) {
            for (std::uint8_t g = 0; g < trade_good::kGoods; ++g) {
                // A head: giving one never costs less than getting one is worth (by tiers, E-M5).
                if (trade_good::is_head(g) && h.give[g] > 0) CHECK(h.give[g] >= h.get[g]);
                if (((h.spare >> g) & 1U) != 0) CHECK(h.amount[g] > 0);
            }
        }
        for (const LarderQuote& q : table->quotes) {
            if (!q.known) continue;
            CHECK(q.holders >= 2);
            CHECK(q.rate > 0);
            CHECK(q.ref != q.good);
            CHECK(q.ref <= trade_good::kFoxtail);
            CHECK(q.rate_kcal == food_classes::mul_div(q.rate, a.larder->quote_unit_kcal(q.ref), 1000));
        }
    }
    CHECK(tables >= 17);  // every trade day, and the first day
    // Without the barter, no table.
    FoundingOptions off;
    off.larder = true;
    FoundingSetup c = create_founding(3, from_bce(300), kDataDir, off);
    REQUIRE_MESSAGE(c, c.error);
    c.world->step_days(30);
    CHECK(c.larder->trade_table(c.founded) == nullptr);
}
