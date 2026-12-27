// The larder in sight, E1 of the economy (ADR 0076; design economia.md §15).

#include <doctest.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <ostream>
#include <string>
#include <vector>

#include "galsim/assembly.hpp"
#include "galsim/food.hpp"
#include "galsim/json.hpp"
#include "galsim/larder.hpp"
#include "galsim/scenario.hpp"
#include "galsim/trade.hpp"

using namespace galsim;
using namespace galsim::larder_code;

namespace {

const std::string kDataDir = GALSIM_DATA_DIR;

FoundingSetup founding(std::uint64_t seed, bool larder, bool mountain = true) {
    FoundingOptions options;
    options.mountain = mountain;
    options.prestige = true;
    options.larder = larder;
    FoundingSetup setup = create_founding(seed, from_bce(300), kDataDir, options);
    REQUIRE_MESSAGE(setup, setup.error);
    REQUIRE(setup.larder != nullptr);
    return setup;
}

// floor(value x f) for non-negative values (as the larder's and the food's).
std::int64_t times(std::int64_t value, Fixed f) {
    if (value <= 0 || f <= Fixed::zero()) return 0;
    const std::int64_t whole = f.floor_int();
    const std::int64_t frac = f.raw() - (whole << Fixed::kFracBits);
    const std::int64_t hi = value >> 20;
    const std::int64_t lo = value & ((std::int64_t{1} << 20) - 1);
    return value * whole + ((hi * frac) >> 12) + ((lo * frac) >> 32);
}

LarderData data() {
    const LarderLoadResult r = load_larder(kDataDir + "/despensa.json");
    REQUIRE_MESSAGE(r, r.error);
    return *r.data;
}

}  // namespace

TEST_CASE("Larder: the data loads and mirrors the validator") {
    const LarderData d = data();
    CHECK(d.params.min_food_days == 14);
    CHECK(d.params.food_margin == Fixed::lit(0.25));
    CHECK(d.params.history_days == 56);
    CHECK(d.steps[kRealistic].two_digits == 60);
    CHECK(d.steps[kRealistic].one_digit == 30);
    CHECK(d.steps[kNoHelp].width_low == Fixed::lit(0.70));
    CHECK(d.wood_winter_months == ((1U << 10) | (1U << 11) | 1U | 2U | 4U));

    const json::ParseResult missing = json::parse(R"({"esquema": "despensa", "registros": []})");
    REQUIRE(missing);
    CHECK_FALSE(larder_from_json(*missing.value));
    const json::ParseResult wrong = json::parse(R"({"esquema": "despensa", "registros": [
        {"id": "flecha_dias", "tipo": "parametro", "unidad": "dias", "valor": 0}]})");
    REQUIRE(wrong);
    const LarderLoadResult r = larder_from_json(*wrong.value);
    CHECK_FALSE(r);
    CHECK(r.error.find("flecha_dias") != std::string::npos);
}

TEST_CASE("Larder: the rounding, the range and the light with hysteresis (§15.3, §15.4)") {
    using namespace larder_rules;
    CHECK(round_digits(644, 2) == 640);
    CHECK(round_digits(645, 2) == 650);
    CHECK(round_digits(644, 1) == 600);
    CHECK(round_digits(1950, 1) == 2000);
    CHECK(round_digits(7, 2) == 7);
    CHECK(floor_one_digit(689) == 600);
    CHECK(ceil_one_digit(601) == 700);
    CHECK(ceil_one_digit(600) == 600);

    // Red below lo justo; to leave it, lo justo x 1.05; amber up to the margin x 1.05.
    const Fixed h = Fixed::lit(0.05);
    CHECK(colour(99, 100, 125, kNoColour, h) == kRed);
    CHECK(colour(100, 100, 125, kNoColour, h) == kAmber);
    CHECK(colour(103, 100, 125, kRed, h) == kRed);
    CHECK(colour(106, 100, 125, kRed, h) == kAmber);
    CHECK(colour(126, 100, 125, kAmber, h) == kAmber);
    CHECK(colour(132, 100, 125, kAmber, h) == kGreen);
    CHECK(colour(126, 100, 125, kGreen, h) == kGreen);
    CHECK(colour(120, 100, 125, kGreen, h) == kAmber);

    const LarderData d = data();
    // Two digits with 60 or more, one with 30-59, a range below; «casi nada» under 10 kg.
    CHECK(see_amount(d, kRealistic, 644, 70, Fixed::zero(), 10).how == kTwoDigits);
    CHECK(see_amount(d, kRealistic, 644, 70, Fixed::zero(), 10).value == 640);
    CHECK(see_amount(d, kRealistic, 644, 45, Fixed::zero(), 10).value == 600);
    CHECK(see_amount(d, kRealistic, 3, 70, Fixed::zero(), 10).how == kAlmostNothing);
    // The range always holds the real amount, whatever the week's draw.
    for (std::int64_t amount : {12, 87, 640, 1999, 25000}) {
        for (std::int32_t k = -8; k < 8; ++k) {
            const Seen s = see_amount(d, kRealistic, amount, 10, Fixed::ratio(k, 8), 10);
            CHECK(s.how == kRange);
            CHECK(s.lo <= amount);
            CHECK(s.hi >= amount);
            CHECK(s.lo < s.hi);
        }
    }
    Seen r = see_amount(d, kRealistic, 640, 10, Fixed::zero(), 10);
    CHECK(seen_colour(r, 2000, 2500, kNoColour, h) == kRed);
    CHECK(r.known_colour);
    r = see_amount(d, kRealistic, 640, 10, Fixed::zero(), 10);
    CHECK(seen_colour(r, 600, 750, kNoColour, h) == kAmber);
    CHECK_FALSE(r.known_colour);
    CHECK(see_heads(d, kRealistic, 3, 10).lo == 2);
    CHECK(see_heads(d, kRealistic, 3, 10).hi == 4);
    CHECK(see_heads(d, kRealistic, 3, 40).how == kExact);
}

TEST_CASE("Larder: read-only, no hash changes with the larder on (E-M12) and the books square (E-M1)") {
    FoundingSetup on = founding(5, true);
    FoundingSetup off = founding(5, false);
    REQUIRE(on.larder->enabled_for(on.founded));
    CHECK_FALSE(off.larder->enabled_for(off.founded));
    CHECK(on.world->state_hash() == off.world->state_hash());
    std::int64_t days_checked = 0;
    std::int64_t arrows = 0;
    for (std::int64_t day = 0; day < 450; ++day) {
        on.world->step_days(1);
        off.world->step_days(1);
        const LarderCastro* c = on.larder->castro(on.founded);
        REQUIRE(c != nullptr);
        std::int64_t sum = 0;
        for (const LarderHouse& h : on.larder->houses(on.founded)) {
            sum += h.food + h.reserve;
            CHECK(h.food_margin >= h.food_just);
            CHECK(h.food_just >= h.need_day * 14);
        }
        CHECK(sum == c->stores);
        CHECK(c->stores == on.food->ledger(on.founded)->stores());
        if (c->arrow_days > 0) {
            ++arrows;
            const FoodLedger& w = c->week;
            CHECK(c->in_kcal - c->out_kcal == w.stores() - w.initial - w.harvested - w.seed_to_food + w.seed_from_food);
        }
        ++days_checked;
    }
    CHECK(arrows > 400);
    CHECK(on.world->state_hash() == off.world->state_hash());
    MESSAGE("larder: " << days_checked << " days, the houses' stores equal the ledger every day");
}

TEST_CASE("Larder: same seed, same view; after loading it is switched on again and sees the same") {
    FoundingSetup a = founding(23, true);
    FoundingSetup b = founding(23, true);
    a.world->step_days(200);
    b.world->step_days(200);
    const auto ha = a.larder->houses(a.founded);
    const auto hb = b.larder->houses(b.founded);
    REQUIRE(ha.size() == hb.size());
    for (std::size_t i = 0; i < ha.size(); ++i) {
        CHECK(ha[i].house == hb[i].house);
        CHECK(ha[i].colour == hb[i].colour);
        CHECK(ha[i].arrow_kcal == hb[i].arrow_kcal);
        CHECK(a.larder->range_draw(*a.world, ha[i].house) == b.larder->range_draw(*b.world, hb[i].house));
    }

    const std::vector<std::byte> save = a.world->save();
    World loaded(WorldConfig{});
    const CastroSetup systems = setup_castro(loaded, 0, kDataDir);
    REQUIRE_MESSAGE(systems, systems.error);
    REQUIRE(loaded.load(save));
    CHECK(loaded.state_hash() == a.world->state_hash());
    systems.larder->enable(a.founded);
    systems.larder->observe(loaded);
    const auto hl = systems.larder->houses(a.founded);
    REQUIRE(hl.size() == ha.size());
    for (std::size_t i = 0; i < ha.size(); ++i) {
        CHECK(hl[i].food == ha[i].food);
        CHECK(hl[i].food_just == ha[i].food_just);
        CHECK(hl[i].arrow_days == 0);  // the memory starts empty after loading
    }
    a.world->step_days(100);
    loaded.step_days(100);
    CHECK(loaded.state_hash() == a.world->state_hash());
    const auto h2 = systems.larder->houses(a.founded);
    const auto a2 = a.larder->houses(a.founded);
    REQUIRE(h2.size() == a2.size());
    for (std::size_t i = 0; i < a2.size(); ++i) CHECK(h2[i].arrow_kcal == a2[i].arrow_kcal);
}

TEST_CASE("Larder: the seed is lit from its harvest to its sowing, and the pile asks only for open works") {
    FoundingSetup s = founding(31, true);
    // The founding is in spring: the beans and the millets are not sown yet.
    s.world->step_days(1);
    for (const LarderHouse& h : s.larder->houses(s.founded)) {
        CHECK(((static_cast<unsigned>(h.seed_window) >> food_code::kBean) & 1U) == 1U);
        CHECK(((static_cast<unsigned>(h.seed_window) >> food_code::kSpelt) & 1U) == 0U);
        CHECK(h.seed_just_g[food_code::kBean] > 0);
        CHECK(h.seed_margin_g[food_code::kBean] > h.seed_just_g[food_code::kBean]);
    }
    const LarderCastro* c = s.larder->castro(s.founded);
    REQUIRE(c != nullptr);
    CHECK(c->stone_margin >= c->stone_just);
    CHECK(c->harvest_day > s.world->days_elapsed());
}

TEST_CASE("Larder E1c: lo justo less the sown floor, the seed the food covers, one warning per house and day") {
    FoundingSetup s = founding(7, true);
    World& w = *s.world;
    const LarderData& d = s.larder->data();
    const FoodParams& fp = s.food->data().params;
    const Fixed kcal_per_g = fp.kcal_per_kg / Fixed::from_int(1000);
    bool april_seen = false;
    bool august_floor = false;
    std::int64_t warnings = 0;
    for (std::int64_t day = 0; day < 2 * kDaysPerYear; ++day) {
        w.step_days(1);
        const std::int32_t doy = w.date().day_of_year;
        const std::int64_t today = w.days_elapsed();
        for (const LarderHouse& h : s.larder->houses(s.founded)) {
            // P1015: lo justo = need x days to the harvest - the floor, never below the minimum.
            const std::int64_t to_harvest = times(h.need_day * h.days_to_harvest, Fixed::one() - d.params.outside_share);
            // E2b (P1065): and the milk and meat expected.
            CHECK(h.food_just == std::max(to_harvest - h.sown_floor - h.expected_milk - h.expected_meat,
                                          h.need_day * d.params.min_food_days));
            CHECK(h.expected_milk >= 0);
            CHECK(h.expected_meat >= 0);
            CHECK(h.sown_floor >= 0);
            CHECK(((static_cast<unsigned>(h.sown_crops) >> food_code::kSpelt) & 1U) == 0U);
            CHECK(((static_cast<unsigned>(h.sown_crops) >> food_code::kBarley) & 1U) == 0U);
            // Beans in April are reaped after the winter harvest: not counted.
            if (doy == 100) {
                april_seen = true;
                CHECK(h.sown_crops == 0);
                CHECK(h.sown_floor == 0);
            }
            // In early August the beans and millets in the ground count by the low count.
            if (doy == 214 && h.sown_crops != 0) {
                august_floor = august_floor || h.sown_floor > 0;
                const HouseFood* hf = nullptr;
                const std::vector<HouseFood> food_houses = s.food->houses(w, s.founded);
                for (const HouseFood& x : food_houses) {
                    if (x.house == h.house) hf = &x;
                }
                REQUIRE(hf != nullptr);
                // The low count is below what an ordinary year would give.
                std::int64_t ordinary = 0;
                for (const std::size_t c : {food_code::kBean, food_code::kMillet, food_code::kFoxtail}) {
                    if (((static_cast<unsigned>(h.sown_crops) >> c) & 1U) == 0) continue;
                    ordinary += s.food->crop_yield(hf->area_m2[c], Fixed::one(), Fixed::one(), Fixed::zero(), c).kcal;
                }
                CHECK(h.sown_floor < ordinary);
            }
            // P1772 (despensa-v2 §14): the seed is what it holds to sow (the seed kept and the grain
            // of that crop, trade_rules::seed_held) against lo justo with its margin (seed_keep_g);
            // escasez with casi_nada_simiente_kg or more short; «saldrá de su grano» never escasez.
            const LarderParams& lp = s.larder->data().params;
            const std::int64_t kpg = kcal_per_g.raw();
            for (std::size_t c = 0; c < food_code::kCrops; ++c) {
                const bool lit = ((static_cast<unsigned>(h.seed_window) >> c) & 1U) != 0;
                const bool covered = ((static_cast<unsigned>(h.seed_covered) >> c) & 1U) != 0;
                if (!lit) {
                    CHECK_FALSE(covered);
                    CHECK(h.seed_have_g[c] == h.seed_g[c]);
                    continue;
                }
                CHECK(h.seed_short_g[c] == std::max<std::int64_t>(0, h.seed_just_g[c] - h.seed_g[c]));
                CHECK(h.seed_margin_g[c] == trade_rules::seed_keep_g(h.seed_just_g[c], lp.seed_margin));
                const std::int64_t grain = std::max<std::int64_t>(0, h.classes[c]);
                CHECK(h.seed_have_g[c] == h.seed_g[c] + trade_rules::div_fixed(grain, kcal_per_g));
                const std::int64_t held = trade_rules::seed_held(trade_rules::mul_q32(h.seed_g[c], kpg), grain);
                const bool is_short = trade_rules::seed_short(held, trade_rules::mul_q32(h.seed_margin_g[c], kpg));
                const std::uint8_t st = h.state[kSeedFirst + c];
                const bool rising = ((static_cast<unsigned>(h.seed_held) >> c) & 1U) != 0;  // P1402
                if (!rising) CHECK((st <= kTight) == is_short);
                if (st == kScarce) {
                    CHECK(held < trade_rules::mul_q32(h.seed_just_g[c], kpg));
                    CHECK(h.seed_just_g[c] - h.seed_have_g[c] >= 1000 * lp.almost_nothing_seed_kg - 1);
                }
                if (covered) {
                    CHECK(h.seed_g[c] < h.seed_just_g[c]);
                    CHECK(held >= trade_rules::mul_q32(h.seed_just_g[c], kpg));
                    if (!rising) CHECK(st != kScarce);
                }
                CHECK(h.colour[kSeedFirst + c] == (st == kScarce ? kRed : st == kTight ? kAmber : kGreen));
            }
        }
        // P1021: the trust of the rumour is the one a session of the assembly gives.
        if (today % 61 == 0) {
            for (const AssemblyHouse& a : s.assembly->houses(w, today)) {
                const LarderHouse* h = s.larder->house(s.founded, a.house);
                if (h == nullptr) continue;
                CHECK(s.assembly->house_trust(w, a.head, h->members) == a.trust);
            }
        }
        // P1018: at most one warning per house and day.
        const std::vector<LarderWarning> ws = s.larder->warnings(s.founded, today, today);
        for (std::size_t i = 0; i < ws.size(); ++i) {
            ++warnings;
            if (ws[i].kind == kWarnSeed || ws[i].kind == kWarnBoth) CHECK(ws[i].crops != 0);
            for (std::size_t j = i + 1; j < ws.size(); ++j) {
                if (ws[i].kind != kWarnCastro && ws[j].kind != kWarnCastro) CHECK(ws[i].house != ws[j].house);
            }
        }
    }
    CHECK(april_seen);
    CHECK(august_floor);
    MESSAGE("warnings in two years: " << warnings);
}
