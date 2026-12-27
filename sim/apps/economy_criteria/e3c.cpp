// Criteria of the economy, E3c «la mesa» (economia.md §17.9, P1136; ADR 0083):
// E-M5, no gain in a circle.
//
//   galsim_economy_criteria --e3c [--semillas N] [--comprobar]
//
// In Una vida (the barter on, as galsim_texto), the led person heads her house;
// an automatic player sells a head of hers to the next house of a circle with
// «¿Qué nos daríais por …?» (915) and takes the counter-offer (913), and the
// next day buys a head of the same species back from the next house with the
// grain she got (912, taking the counter-offer). 100 rounds, one a day, from
// the first spring. What her house gains (use value: the kcal of its food and
// the use value of its heads, §17.2) against the same seed without the player
// (the twin), from round 10 to round 100, over the twin's at round 100: <= 5 %.
// The E-M27 (the offers to her house) is in galsim_life_criteria --trueque.
//
// TM1 and TM2 (P1680, economia.md §17.19): a test player in Una vida who heads
// her house; every week one 912 and one 915 to a house at random, of random
// things her house holds, for random things (100 games of 2 years). TM1: the
// counter-offers and questions without the phrase of their cap in which what
// her house gets is worth to it, by its own reckoning (demand 1,00), less than
// what it gives: 0. TM2, not judged: the share of the counter-offers in which
// what she gets, at what is usually given (the larder's table), is worth less
// than 0,4 times what she gives: judged without the cap only, with Wilson
// (P1742: meets at <= 5 %; AVISO if only the 95 % interval reaches it).
//
// TM3 (P1760, economia.md §17.21): a sensible test player, 100 games of 6
// years: one 912 a week, only when the other house is heard to have spare what
// she asks and to lack what she gives, and her house to have it spare, at what
// is usually given (the larder's table) ± 20 %. With Wilson: TM3a, «Hecho.» or
// a counter-offer >= 50 % of the answers; TM3b, «… tenemos» or «no nos sobra»
// <= 10 %, and «… tenemos» to a grain whose seed is heard lacking <= 5 %
// (P1761). Shown, not judged: «Hecho.» at once, the caps and the occasions.
//
// MP1 (QA of Roi, 27-12): whatever «mesa» proposes, pasted as it is, the text reads: in Una
// vida as galsim_texto plays it, every week «mesa» (the houses), «mesa <casa>» for each, and
// its foot «ofrecer <casa> …» and «tantear <casa> …» filled in; a rejection is «No encuentro
// esa casa» or «Escribe «…»». Objective 0, and the houses with a compound name, counted.
// Output in Spanish; logic integers and Fixed, doubles only for the report.

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

#include "galsim/calendar.hpp"
#include "galsim/event_kinds.hpp"
#include "galsim/food.hpp"
#include "galsim/larder.hpp"
#include "galsim/life.hpp"
#include "galsim/random.hpp"
#include "galsim/scenario.hpp"
#include "galsim/trade.hpp"
#include "text_game.hpp"

using namespace galsim;

namespace {

const std::string kE3cDataDir = GALSIM_DATA_DIR;

FoundingOptions e3c_options() {
    FoundingOptions o;
    o.mode = play_mode::kLife;
    o.neighbours = true;
    o.conflicts = true;
    o.mountain = true;
    o.larder = true;
    o.trade = true;
    return o;
}

const HouseFood* house_of(const std::vector<HouseFood>& hs, PersonId id) {
    for (const HouseFood& h : hs) {
        if (std::find(h.members.begin(), h.members.end(), id) != h.members.end()) return &h;
    }
    return nullptr;
}

// Use value of a house (§17.2): its food (kcal) and its heads at their use value.
std::int64_t use_value(const FoodSystem& food, const HouseFood& h) {
    std::int64_t v = h.food;
    for (std::size_t k = 0; k < food_code::kSpecies; ++k) {
        v += trade_rules::mul_q32(std::max<std::int64_t>(0, h.heads[k].raw()), food.head_kcal(k));
    }
    return v;
}

void submit(World& w, std::uint32_t kind, PersonId target, std::int64_t p0, std::int64_t p1, std::int64_t p2, std::int64_t p3) {
    OrderRequest r;
    r.day = w.days_elapsed() + 1;
    r.kind = kind;
    r.target = target;
    r.params = {p0, p1, p2, p3};
    (void)w.submit_order(r);
}

struct Run {
    bool ok = false;
    double gain10 = 0;   // (player - twin) / twin at round 10
    double gain100 = 0;  // ... at round 100
    std::int64_t sold = 0;
    std::int64_t bought = 0;
    std::int64_t rounds = 0;
    std::int64_t enough = 0;
};

Run play(std::uint64_t seed) {
    Run out;
    FoundingSetup p = create_founding(seed, from_bce(300), kE3cDataDir, e3c_options());
    FoundingSetup t = create_founding(seed, from_bce(300), kE3cDataDir, e3c_options());
    if (!p || !t) return out;
    p.world->step_days(1);
    t.world->step_days(1);
    // The led: the head of the house with most heads (she has something to sell).
    PersonId led = kNobody;
    std::int64_t most = -1;
    for (const HouseFood& h : p.food->houses(*p.world, p.founded)) {
        const PersonId head = p.assembly->head_of(*p.world, h.members, p.world->days_elapsed());
        std::int64_t heads = 0;
        for (const Fixed f : h.heads) heads += f.raw();
        if (head != kNobody && p.life->can_lead(*p.world, head) && heads > most) {
            most = heads;
            led = head;
        }
    }
    if (led == kNobody) return out;
    for (FoundingSetup* s : {&p, &t}) {
        submit(*s->world, order_kind::kPersonLead, led, 0, 0, 0, 0);
        s->world->step_days(1);
    }
    if (p.life->led() != led) return out;
    std::int64_t grain_kg = 0;  // what the last sale brought
    std::uint8_t grain = trade_good::kNone;
    std::uint8_t species = trade_good::kNone;
    std::size_t next = 0;
    std::int64_t v10_p = 0, v10_t = 0;
    for (int round = 1; round <= 100; ++round) {
        World& w = *p.world;
        const std::vector<HouseFood> hs = p.food->houses(w, p.founded);
        const HouseFood* mine = house_of(hs, led);
        if (mine == nullptr || p.life->led() != led) return out;
        // The circle: the other houses not of close kin, in id order.
        std::vector<const HouseFood*> circle;
        for (const HouseFood& h : hs) {
            if (&h != mine && p.food->house_bond(w, mine->members, h.members) != 1) circle.push_back(&h);
        }
        if (circle.empty()) return out;
        // The next house of the circle that has something for this round (grain to spare when she
        // sells, that species to spare when she buys back); the circle goes on from it.
        const HouseFood* other = circle[next % circle.size()];
        for (std::size_t k = 0; k < circle.size(); ++k) {
            const HouseFood* c = circle[(next + k) % circle.size()];
            bool fits = false;
            if (round % 2 == 1) {
                for (std::uint8_t g = 0; g <= trade_good::kBean; ++g) fits = fits || p.food->table_worth(w, c->house, g, 10).spare;
            } else {
                fits = species != trade_good::kNone && p.food->table_worth(w, c->house, species, 1).spare;
            }
            if (fits) {
                other = c;
                next += k;
                break;
            }
        }
        ++next;
        if (round % 2 == 1) {
            // Sell a head (the species hers has most of) for the grain they have most to spare.
            species = trade_good::kNone;
            for (std::size_t k = 0; k < food_code::kSpecies; ++k) {
                const std::uint8_t g = trade_good::of_species(k);
                if (p.food->table_worth(w, led, g, 1).holds >= 1 &&
                    (species == trade_good::kNone ||
                     p.food->table_worth(w, led, g, 1).holds > p.food->table_worth(w, led, species, 1).holds)) {
                    species = g;
                }
            }
            grain = trade_good::kNone;
            for (std::uint8_t g = 0; g <= trade_good::kBean; ++g) {
                if (grain == trade_good::kNone && p.food->table_worth(w, other->house, g, 10).spare) grain = g;
            }
            if (species != trade_good::kNone && grain != trade_good::kNone) {
                submit(w, order_kind::kLifeAskOffer, other->house, species, 1, grain, 0);
                submit(w, order_kind::kLifeCounterAnswer, other->house, 1, 0, 0, 0);
            }
        } else if (grain_kg > 0 && species != trade_good::kNone) {
            // Buy one back with that grain, taking what they ask.
            submit(w, order_kind::kLifeOffer, other->house, grain, grain_kg, species, 1);
            submit(w, order_kind::kLifeCounterAnswer, other->house, 1, 0, 0, 0);
        }
        p.world->step_days(1);
        t.world->step_days(1);
        ++out.rounds;
        grain_kg = round % 2 == 1 ? 0 : grain_kg;
        for (const Event& e : p.world->events().between(p.world->days_elapsed(), p.world->days_elapsed())) {
            if (e.kind != event_kind::kTradeOffer || e.object != led) continue;
            const offer_value::Offer o = offer_value::unpack(e.value);
            out.enough += o.reply == trade_reply::kEnough ? 1 : 0;
            if (!offer_value::done(o.reply)) continue;
            if (trade_good::is_head(o.gives)) {
                ++out.sold;
                grain_kg = o.gets_qty;
            } else {
                ++out.bought;
                grain_kg = 0;
            }
        }
        if (round == 10 || round == 100) {
            const std::vector<HouseFood> hsp = p.food->houses(*p.world, p.founded);
            const std::vector<HouseFood> hst = t.food->houses(*t.world, t.founded);
            const HouseFood* hp = house_of(hsp, led);
            const HouseFood* ht = house_of(hst, led);
            if (hp == nullptr || ht == nullptr) return out;
            const std::int64_t vp = use_value(*p.food, *hp);
            const std::int64_t vt = use_value(*t.food, *ht);
            if (round == 10) {
                v10_p = vp;
                v10_t = vt;
            } else if (vt > 0) {
                out.gain10 = v10_t > 0 ? static_cast<double>(v10_p - v10_t) / static_cast<double>(v10_t) : 0;
                out.gain100 = static_cast<double>(vp - vt) / static_cast<double>(vt);
                out.ok = true;
            }
        }
    }
    return out;
}

struct TmTotals {
    std::int64_t games = 0;
    std::int64_t offers = 0;     // 912 and 915 sent
    std::int64_t counters = 0;   // counter-offers (kCounter) logged
    std::int64_t capped = 0;     // ... with the phrase of their cap (P1680)
    std::int64_t capped_extra = 0;  // ... of them with a second thing of theirs
    std::int64_t tm1 = 0;        // without the cap, worth less to her house than what it gives
    std::int64_t priced = 0;     // counter-offers with both sides in the table
    std::int64_t tm2 = 0;        // ... got < 0,4 x given at what is usually given
    std::int64_t tm2_plain = 0;  // ... of them without the cap
    std::int64_t priced_plain = 0;
    std::int64_t worst_seed = 0;
};

void play_tm(std::uint64_t seed, std::int64_t years, TmTotals& t) {
    FoundingSetup p = create_founding(seed, from_bce(300), kE3cDataDir, e3c_options());
    if (!p) return;
    World& w = *p.world;
    w.step_days(1);
    // The led: the head of the house with most heads (she has something to give).
    PersonId led = kNobody;
    std::int64_t most = -1;
    for (const HouseFood& h : p.food->houses(w, p.founded)) {
        const PersonId head = p.assembly->head_of(w, h.members, w.days_elapsed());
        std::int64_t heads = 0;
        for (const Fixed f : h.heads) heads += f.raw();
        if (head != kNobody && p.life->can_lead(w, head) && heads > most) {
            most = heads;
            led = head;
        }
    }
    if (led == kNobody) return;
    submit(w, order_kind::kPersonLead, led, 0, 0, 0, 0);
    w.step_days(1);
    if (p.life->led() != led) return;
    ++t.games;
    Rng rng(seed * 7919 + 17);
    const std::int64_t end = w.days_elapsed() + years * kDaysPerYear;
    const std::int64_t qkg = p.larder != nullptr ? p.larder->data().params.quote_kg : 10;
    const auto all_goods = [] {
        std::vector<std::uint8_t> g;
        for (std::uint8_t k = 0; k <= trade_good::kBean; ++k) g.push_back(k);
        for (std::size_t k = 0; k < food_code::kSpecies; ++k) g.push_back(trade_good::of_species(k));
        return g;
    }();
    while (w.days_elapsed() < end) {
        if (p.life->led() != led || w.people().all()[led - 1].is_dead()) return;
        const std::vector<HouseFood> hs = p.food->houses(w, p.founded);
        const HouseFood* mine = house_of(hs, led);
        if (mine == nullptr) return;
        if (w.days_elapsed() % 7 == 3) {
            std::vector<const HouseFood*> others;
            for (const HouseFood& h : hs) {
                if (&h != mine && p.food->house_bond(w, mine->members, h.members) != 1) others.push_back(&h);
            }
            std::vector<std::uint8_t> held;
            for (const std::uint8_t g : all_goods) {
                if (p.food->table_worth(w, led, g, trade_good::is_head(g) ? 1 : 10).holds >= (trade_good::is_head(g) ? 1 : 10)) held.push_back(g);
            }
            if (!others.empty() && !held.empty()) {
                for (int k = 0; k < 2; ++k) {
                    const HouseFood* o = others[static_cast<std::size_t>(rng.uniform_int(0, static_cast<std::int64_t>(others.size()) - 1))];
                    const std::uint8_t g1 = held[static_cast<std::size_t>(rng.uniform_int(0, static_cast<std::int64_t>(held.size()) - 1))];
                    std::uint8_t g2 = g1;
                    while (g2 == g1) g2 = all_goods[static_cast<std::size_t>(rng.uniform_int(0, static_cast<std::int64_t>(all_goods.size()) - 1))];
                    const std::int64_t has = p.food->table_worth(w, led, g1, 1).holds;
                    const std::int64_t q1 = trade_good::is_head(g1) ? rng.uniform_int(1, std::min<std::int64_t>(2, has))
                                                                    : rng.uniform_int(10, std::max<std::int64_t>(10, std::min<std::int64_t>(100, has)));
                    const std::int64_t q2 = trade_good::is_head(g2) ? rng.uniform_int(1, 3) : rng.uniform_int(10, 100);
                    if (k == 0) submit(w, order_kind::kLifeOffer, o->house, g1, q1, g2, q2);
                    else submit(w, order_kind::kLifeAskOffer, o->house, g1, q1, g2, 0);
                    ++t.offers;
                }
            }
        }
        w.step_days(1);
        const LarderTradeTable* table = p.larder != nullptr ? p.larder->trade_table(p.founded) : nullptr;
        const auto usual = [&](std::uint8_t g, std::int64_t qty) -> std::int64_t {  // kcal of the reference grain
            if (table == nullptr || g >= trade_good::kGoods || !table->quotes[g].known) return -1;
            const std::int64_t per = table->quotes[g].rate_kcal;
            return trade_good::is_head(g) ? qty * per : qty * per / std::max<std::int64_t>(1, qkg);
        };
        for (const FoodSystem::TableLog& l : p.food->table_log(w.days_elapsed())) {
            const offer_value::Offer& o = l.offer;
            ++t.counters;
            if (o.cap) {
                ++t.capped;
                t.capped_extra += o.extra != trade_good::kNone ? 1 : 0;
            } else if (l.her_get < l.her_give) {
                ++t.tm1;
                if (t.worst_seed == 0) t.worst_seed = static_cast<std::int64_t>(seed);
            }
            const bool extra = o.extra != trade_good::kNone && o.extra_qty > 0;
            std::int64_t got = usual(o.gets, o.gets_qty);
            std::int64_t gave = usual(o.gives, o.gives_qty);
            if (extra) {
                const std::int64_t e = usual(o.extra, o.extra_qty);
                if (e < 0) got = gave = -1;
                else if (o.cap) got += e;
                else gave += e;
            }
            if (got < 0 || gave <= 0) continue;
            ++t.priced;
            if (!o.cap) ++t.priced_plain;
            if (got * 10 < gave * 4) {
                ++t.tm2;
                if (!o.cap) ++t.tm2_plain;
            }
        }
    }
}

// Wilson's 95 % interval of a share (percent), as judge_share of the conflicts.
struct Share {
    double pct = 0, lo = 0, hi = 0;
};
Share wilson(std::int64_t hits, std::int64_t n) {
    Share s;
    if (n <= 0) return s;
    const double z = 1.959964;
    const double p = static_cast<double>(hits) / static_cast<double>(n);
    const double nn = static_cast<double>(n);
    const double d = 1 + z * z / nn;
    const double c = (p + z * z / (2 * nn)) / d;
    const double h = z * std::sqrt(p * (1 - p) / nn + z * z / (4 * nn * nn)) / d;
    s.pct = 100 * p;
    s.lo = 100 * std::max(0.0, c - h);
    s.hi = 100 * std::min(1.0, c + h);
    return s;
}
// Meets inside [lo, hi]; AVISO if only the interval touches it; NO CUMPLE if the whole interval is outside.
const char* judge_share(const Share& s, double lo, double hi, bool& fails) {
    if (s.pct >= lo && s.pct <= hi) return "CUMPLE";
    if (s.hi >= lo && s.lo <= hi) return "AVISO";
    fails = true;
    return "NO CUMPLE";
}

// TM3_DETALLE=1 prints the offers of a grain whose seed is heard lacking (std::getenv is C4996 on
// MSVC: _dupenv_s there).
bool tm3_detail() {
#ifdef _MSC_VER
    char* value = nullptr;
    std::size_t length = 0;
    const bool set = _dupenv_s(&value, &length, "TM3_DETALLE") == 0 && value != nullptr;
    std::free(value);
    return set;
#else
    return std::getenv("TM3_DETALLE") != nullptr;
#endif
}

struct Tm3Totals {
    std::int64_t games = 0;
    std::int64_t weeks = 0;      // weeks played (the day she may offer)
    std::int64_t occasions = 0;  // ... with some pair to offer
    std::int64_t offers = 0;     // 912 sent
    std::int64_t answered = 0;   // ... with an answer (event 102 of her 912)
    std::int64_t taken = 0;      // ... «Hecho.» at once
    std::int64_t counters = 0;   // ... a counter-offer
    std::int64_t capped = 0;     // ... of them, the cap
    std::int64_t against = 0;    // ... «… tenemos» or «no nos sobra»: against what is heard (TM3b)
    std::int64_t seed_answered = 0;  // answers to an offer of a grain whose seed is heard lacking
    std::int64_t seed_have = 0;      // ... «… tenemos»
    std::int64_t seed_heard = 0;     // (house, week) heard to lack the seed of a crop
    std::int64_t seed_heard_have = 0;  // ... in which, offered that grain that morning, they would answer «… tenemos» (P1761)
    std::array<std::int64_t, 16> replies{};  // by reply code (trade_reply)
};

// P1760: the sensible player offers only when what is heard covers both sides: the other house is
// heard to have spare what she asks and to lack what she gives (a lack of seed of a crop met only
// by that grain; «grano», by any grain or the beans), and her house is heard to have it spare.
void play_tm3(std::uint64_t seed, std::int64_t years, Tm3Totals& t) {
    FoundingSetup p = create_founding(seed, from_bce(300), kE3cDataDir, e3c_options());
    if (!p || p.larder == nullptr) return;
    World& w = *p.world;
    w.step_days(1);
    PersonId led = kNobody;
    std::int64_t most = -1;
    for (const HouseFood& h : p.food->houses(w, p.founded)) {
        const PersonId head = p.assembly->head_of(w, h.members, w.days_elapsed());
        std::int64_t heads = 0;
        for (const Fixed f : h.heads) heads += f.raw();
        if (head != kNobody && p.life->can_lead(w, head) && heads > most) {
            most = heads;
            led = head;
        }
    }
    if (led == kNobody) return;
    submit(w, order_kind::kPersonLead, led, 0, 0, 0, 0);
    w.step_days(1);
    if (p.life->led() != led) return;
    ++t.games;
    Rng rng(seed * 104729 + 31);
    const std::int64_t start = w.days_elapsed();  // the day after `elegir` (for TM3_DETALLE)
    const std::int64_t end = start + years * kDaysPerYear;
    const std::int64_t qkg = p.larder->data().params.quote_kg;
    while (w.days_elapsed() < end) {
        if (p.life->led() != led || w.people().all()[led - 1].is_dead()) return;
        const std::vector<HouseFood> hs = p.food->houses(w, p.founded);
        const HouseFood* mine = house_of(hs, led);
        if (mine == nullptr) return;
        const LarderTradeTable* table = p.larder->trade_table(p.founded);
        bool sent = false;
        bool seed_offer = false;
        std::uint8_t offered = trade_good::kNone;
        if (w.days_elapsed() % 7 == 3 && table != nullptr && table->day >= 0) {
            ++t.weeks;
            const auto known = [&](std::uint8_t g) { return g < trade_good::kGoods && table->quotes[g].known && table->quotes[g].rate_kcal > 0; };
            const LarderSystem::Heard own = p.larder->heard(w, p.founded, mine->house);
            struct Pick {
                PersonId house;
                std::uint8_t give;
                std::uint8_t get;
                bool seed;  // what she gives meets a lack of its seed
            };
            std::vector<Pick> picks;
            for (const HouseFood& h : hs) {
                if (&h == mine || p.food->house_bond(w, mine->members, h.members) == 1) continue;
                const LarderSystem::Heard other = p.larder->heard(w, p.founded, h.house);
                for (const LarderSystem::HeardThing& l : other.lack) {
                    if (!l.seed) continue;
                    ++t.seed_heard;
                    // P1761: offered that grain this morning, would they answer «… tenemos»? (pure)
                    const bool have = p.food->table_worth(w, h.house, l.good, 1).has_it;
                    t.seed_heard_have += have ? 1 : 0;
                    if (tm3_detail()) {
                        std::printf("    [falta de simiente] semilla %llu, día %lld tras elegir (se dice del día %lld), casa de %u, cultivo %u%s\n", static_cast<unsigned long long>(seed),
                                    static_cast<long long>(w.days_elapsed() - start), static_cast<long long>(other.day - start), static_cast<unsigned>(h.house), static_cast<unsigned>(l.good),
                                    have ? ": «… tenemos»" : "");
                    }
                }
                for (const LarderSystem::HeardThing& mine_spare : own.spare) {
                    const std::uint8_t g1 = mine_spare.good;
                    if (!known(g1)) continue;
                    bool lacked = false;
                    bool by_seed = false;
                    for (const LarderSystem::HeardThing& l : other.lack) {
                        if (l.seed && l.good == g1) by_seed = lacked = true;
                        if (!l.seed && (l.good == g1 || (l.good == trade_good::kGrain && trade_good::is_food(g1) && g1 != trade_good::kMeat))) lacked = true;
                    }
                    if (!lacked) continue;
                    for (const LarderSystem::HeardThing& sp : other.spare) {
                        if (sp.good != g1 && known(sp.good)) picks.push_back(Pick{h.house, g1, sp.good, by_seed});
                    }
                }
            }
            t.occasions += picks.empty() ? 0 : 1;
            if (!picks.empty()) {
                const Pick k = picks[static_cast<std::size_t>(rng.uniform_int(0, static_cast<std::int64_t>(picks.size()) - 1))];
                const bool head1 = trade_good::is_head(k.give);
                const std::int64_t has = p.food->table_worth(w, led, k.give, 1).holds;
                const std::int64_t q1 = head1 ? 1 : rng.uniform_int(10, std::max<std::int64_t>(10, std::min<std::int64_t>(100, has)));
                if (has >= q1) {
                    // At what is usually given, ± 20 %: the kcal of the reference grain of each side.
                    const std::int64_t value = head1 ? q1 * table->quotes[k.give].rate_kcal : q1 * table->quotes[k.give].rate_kcal / std::max<std::int64_t>(1, qkg);
                    const std::int64_t f = rng.uniform_int(80, 120);
                    const std::int64_t per2 = table->quotes[k.get].rate_kcal;
                    const std::int64_t q2 = trade_good::is_head(k.get) ? (value * f / 100 + per2 / 2) / per2 : value * f * qkg / (100 * per2);
                    if (q2 >= 1) {
                        submit(w, order_kind::kLifeOffer, k.house, k.give, q1, k.get, q2);
                        ++t.offers;
                        sent = true;
                        seed_offer = k.seed;
                        offered = k.give;
                    }
                }
            }
        }
        w.step_days(1);
        if (!sent) continue;
        const std::int64_t today = w.days_elapsed();
        for (const Event& e : w.events().between(today, today)) {
            if (e.kind != event_kind::kTradeOffer || e.object != led) continue;
            const offer_value::Offer o = offer_value::unpack(e.value);
            if (o.how != trade_how::kOffer) continue;
            ++t.answered;
            ++t.replies[o.reply & 0xFU];
            const bool against = o.reply == trade_reply::kHaveIt || o.reply == trade_reply::kNoSpare;
            t.against += against ? 1 : 0;
            t.seed_answered += seed_offer ? 1 : 0;
            t.seed_have += seed_offer && o.reply == trade_reply::kHaveIt ? 1 : 0;
            if (seed_offer && tm3_detail()) {
                std::printf("    [simiente] semilla %llu, día %lld, %u ofrece la cosa %u a %u: respuesta %u\n",
                            static_cast<unsigned long long>(seed), static_cast<long long>(today), static_cast<unsigned>(led),
                            static_cast<unsigned>(offered), static_cast<unsigned>(e.subject), static_cast<unsigned>(o.reply));
            }
            if (o.reply == trade_reply::kAccept) {
                ++t.taken;
            } else if (o.reply == trade_reply::kCounter) {
                ++t.counters;
                t.capped += o.cap ? 1 : 0;
            }
        }
    }
}

// MP1: «mesa» and its foot, pasted (see the head of the file).
struct PasteTotals {
    std::int64_t games = 0;
    std::int64_t pasted = 0;    // commands pasted from what the text proposed
    std::int64_t rejected = 0;  // ... the text did not read
    std::int64_t compound = 0;  // of them, with a house of a compound name
    std::string first;          // the first rejection
};

bool rejected(const std::string& said) {
    return said.find("No encuentro esa casa") != std::string::npos || said.find("Escribe «") != std::string::npos;
}

void play_paste(std::uint64_t seed, std::int64_t years, PasteTotals& t) {
    text::GameOptions o;
    o.seed = seed;
    o.data_dir = kE3cDataDir;
    o.founding.mode = play_mode::kLife;
    std::string error;
    std::unique_ptr<text::TextGame> game = text::TextGame::create(o, error);
    if (game == nullptr) {
        std::fprintf(stderr, "%s\n", error.c_str());
        return;
    }
    ++t.games;
    std::ostringstream out;
    game->intro(out);
    (void)game->execute("elegir 1", out);
    const std::int64_t end = game->world().days_elapsed() + years * kDaysPerYear;
    const auto paste = [&](const std::string& command, bool compound) {
        out.str({});
        (void)game->execute(command, out);
        ++t.pasted;
        t.compound += compound ? 1 : 0;
        if (!rejected(out.str())) return;
        ++t.rejected;
        if (t.first.empty()) t.first = "semilla " + std::to_string(seed) + ": «" + command + "» → " + out.str().substr(0, 160);
    };
    while (game->world().days_elapsed() < end) {
        if (game->led() == kNobody) {
            out.str({});
            (void)game->execute("elegir 1", out);
            if (game->led() == kNobody) break;
        }
        const std::int64_t before = game->world().days_elapsed();
        out.str({});
        (void)game->execute("dias 7", out);
        if (game->world().days_elapsed() == before) break;
        out.str({});
        (void)game->execute("mesa", out);
        std::vector<std::string> names;
        {
            std::istringstream lines(out.str());
            std::string line;
            bool list = false;
            while (std::getline(lines, line)) {
                if (line.starts_with("Las casas del castro")) {
                    list = true;
                    continue;
                }
                if (!list || !line.starts_with("  ")) continue;
                std::string name = line.substr(2);
                if (const std::size_t at = name.find("  ("); at != std::string::npos) name.resize(at);
                names.push_back(name);
            }
        }
        for (const std::string& name : names) {
            const bool compound = name.find(' ') != std::string::npos;
            out.str({});
            (void)game->execute("mesa " + name, out);
            const std::string table = out.str();
            ++t.pasted;
            t.compound += compound ? 1 : 0;
            if (rejected(table)) {
                ++t.rejected;
                if (t.first.empty()) t.first = "semilla " + std::to_string(seed) + ": «mesa " + name + "» → " + table.substr(0, 160);
                continue;
            }
            // The foot: «ofrecer <casa> <cuánto> <cosa> por <cuánto> <cosa>», filled in as a player would.
            const std::size_t at = table.find("«ofrecer ");
            if (at == std::string::npos) continue;
            const std::size_t from = at + std::string("«ofrecer ").size();
            const std::size_t to = table.find(" <cuánto>", from);
            if (to == std::string::npos) continue;
            const std::string house = table.substr(from, to - from);
            paste("ofrecer " + house + " 10 escanda por 1 oveja", compound);
            paste("tantear " + house + " 10 cebada por escanda", compound);
        }
    }
}

}  // namespace

int run_paste(std::int64_t seeds, std::int64_t years, bool check) {
    PasteTotals t;
    for (std::int64_t seed = 1; seed <= seeds; ++seed) play_paste(static_cast<std::uint64_t>(seed), years, t);
    const bool ok = t.pasted > 0 && t.rejected == 0;
    std::printf("MP1 lo que propone «mesa», pegado tal cual (Una vida, %lld partidas de %lld años, cada semana «mesa», «mesa <casa>» y su pie «ofrecer» y «tantear»):\n",
                static_cast<long long>(t.games), static_cast<long long>(years));
    std::printf("    órdenes que el texto no entiende: %lld de %lld (0); con una casa de nombre compuesto, %lld%s%s — %s\n",
                static_cast<long long>(t.rejected), static_cast<long long>(t.pasted), static_cast<long long>(t.compound),
                t.first.empty() ? "" : "; la primera: ", t.first.c_str(), ok ? "CUMPLE" : "NO CUMPLE");
    return check && !ok ? 1 : 0;
}

int run_tm(std::int64_t seeds, std::int64_t years, bool check) {
    TmTotals t;
    for (std::int64_t seed = 1; seed <= seeds; ++seed) play_tm(static_cast<std::uint64_t>(seed), years, t);
    const auto pct = [](std::int64_t a, std::int64_t b) { return b > 0 ? 100.0 * static_cast<double>(a) / static_cast<double>(b) : 0.0; };
    const bool ok = t.games > 0 && t.tm1 == 0;
    std::printf("TM1 la contraoferta nunca por debajo de lo que tu casa pediría (P1680; jugador de prueba, %lld partidas de %lld años,"
                " una 912 y una 915 por semana): %lld ofertas, %lld contraofertas, %lld con la frase del tope (%lld con segunda cosa suya);"
                " sin el tope y peor para tu casa por su cuenta: %lld (0)%s — %s\n",
                static_cast<long long>(t.games), static_cast<long long>(years), static_cast<long long>(t.offers),
                static_cast<long long>(t.counters), static_cast<long long>(t.capped), static_cast<long long>(t.capped_extra),
                static_cast<long long>(t.tm1), t.worst_seed != 0 ? (" (la primera en la semilla " + std::to_string(t.worst_seed) + ")").c_str() : "",
                ok ? "CUMPLE" : "NO CUMPLE");
    // P1742: TM2 judged without the cap only, with Wilson (<= 5 %).
    bool fails = !ok;
    const Share w2 = wilson(t.tm2_plain, t.priced_plain);
    const char* tm2 = t.priced_plain > 0 ? judge_share(w2, 0, 5, fails) : "sin casos";
    std::printf("TM2 contraofertas sin la frase del tope en que lo recibido, a lo que se suele dar, vale menos de 0,4 veces lo dado:"
                " %lld de %lld = %.1f %% (≤ 5 %%; Wilson 95 %% %.1f-%.1f %%) — %s; con el tope, sin juzgar: %lld de %lld (%.1f %%)\n",
                static_cast<long long>(t.tm2_plain), static_cast<long long>(t.priced_plain), w2.pct, w2.lo, w2.hi, tm2,
                static_cast<long long>(t.tm2), static_cast<long long>(t.priced), pct(t.tm2, t.priced));
    // P1760: TM3, a sensible player (100 games of 6 years), judged with Wilson.
    constexpr std::int64_t kTm3Years = 6;
    Tm3Totals t3;
    for (std::int64_t seed = 1; seed <= seeds; ++seed) play_tm3(static_cast<std::uint64_t>(seed), kTm3Years, t3);
    const Share wa = wilson(t3.taken + t3.counters, t3.answered);
    const Share wb = wilson(t3.against, t3.answered);
    const Share ws = wilson(t3.seed_heard_have, t3.seed_heard);
    const char* a_word = t3.answered > 0 ? judge_share(wa, 50, 100, fails) : "sin casos";
    const char* b_word = t3.answered > 0 ? judge_share(wb, 0, 10, fails) : "sin casos";
    const char* s_word = t3.seed_heard > 0 ? judge_share(ws, 0, 5, fails) : "sin casos";
    if (t3.answered == 0) fails = true;
    const double years_played = static_cast<double>(t3.weeks) * 7.0 / static_cast<double>(kDaysPerYear);
    std::printf("TM3 jugador sensato (P1760; %lld partidas de %lld años, una 912 solo si se dice que a la otra casa le sobra lo que pide y le falta lo que da,"
                " y a su casa le sobra lo que da; a lo que se suele dar ± 20 %%): %lld ofertas, %lld respondidas\n",
                static_cast<long long>(t3.games), static_cast<long long>(kTm3Years), static_cast<long long>(t3.offers),
                static_cast<long long>(t3.answered));
    std::printf("    TM3a un trato que se puede cerrar («Hecho.» o una contraoferta): %lld de %lld = %.1f %% (≥ 50 %%; Wilson %.1f-%.1f %%) — %s\n",
                static_cast<long long>(t3.taken + t3.counters), static_cast<long long>(t3.answered), wa.pct, wa.lo, wa.hi, a_word);
    std::printf("    TM3b un «no» que contradice lo que se dice («… tenemos» o «no nos sobra»): %lld de %lld = %.1f %% (≤ 10 %%; Wilson %.1f-%.1f %%) — %s\n",
                static_cast<long long>(t3.against), static_cast<long long>(t3.answered), wb.pct, wb.lo, wb.hi, b_word);
    std::printf("    TM3b de la simiente (P1761): de cada casa y semana de la que se dice que le falta simiente de un grano, «… tenemos» si se le"
                " ofreciera ese grano esa mañana (la cuenta de la 912, sin ofrecer): %lld de %lld = %.1f %% (≤ 5 %%; Wilson %.1f-%.1f %%) — %s;"
                " ofertas del jugador de ese grano: %lld, con «… tenemos» %lld\n",
                static_cast<long long>(t3.seed_heard_have), static_cast<long long>(t3.seed_heard), ws.pct, ws.lo, ws.hi, s_word,
                static_cast<long long>(t3.seed_answered), static_cast<long long>(t3.seed_have));
    std::printf("    sin juzgar: «Hecho.» a la primera %lld (%.1f %%); contraofertas %lld, con el tope %lld (%.1f %%); ocasiones (semanas con algún par)"
                " %lld de %lld semanas, %.2f por jugador y año\n",
                static_cast<long long>(t3.taken), pct(t3.taken, t3.answered), static_cast<long long>(t3.counters),
                static_cast<long long>(t3.capped), pct(t3.capped, t3.counters), static_cast<long long>(t3.occasions),
                static_cast<long long>(t3.weeks), years_played > 0 ? static_cast<double>(t3.occasions) / years_played : 0.0);
    std::printf("    respuestas por código (trade_reply):");
    for (std::size_t r = 0; r < t3.replies.size(); ++r) {
        if (t3.replies[r] > 0) std::printf(" %zu: %lld", r, static_cast<long long>(t3.replies[r]));
    }
    std::printf("\n");
    return check && fails ? 1 : 0;
}

int run_e3c(std::int64_t seeds, bool check) {
    std::int64_t played = 0, sold = 0, bought = 0, rounds = 0, enough = 0;
    double sum = 0, worst = -1e9, least = 1e9, at10 = 0;
    std::int64_t worst_seed = 0;
    for (std::int64_t seed = 1; seed <= seeds; ++seed) {
        const Run r = play(static_cast<std::uint64_t>(seed));
        if (!r.ok) continue;
        ++played;
        sold += r.sold;
        bought += r.bought;
        rounds += r.rounds;
        enough += r.enough;
        const double from10 = r.gain100 - r.gain10;
        sum += from10;
        least = std::min(least, from10);
        at10 += r.gain10;
        if (from10 > worst) {
            worst = from10;
            worst_seed = seed;
        }
    }
    const double mean = played > 0 ? sum / static_cast<double>(played) : 0;
    const bool ok = played > 0 && mean <= 0.05;
    std::printf("E-M5 sin ganancia en círculo (Una vida, vende una cabeza y la recompra con lo que le dieron, aceptando cada contraoferta, 100 vueltas):\n");
    std::printf("    lo que gana su casa desde la vuelta 10 frente a la misma semilla sin jugador: media %+.2f %% (≤ 5 %%), la que más %+.2f %% (semilla %lld),"
                " la que menos %+.2f %%; hasta la vuelta 10, %+.2f %% de media; en %lld partidas; %lld ventas y %lld compras de %lld vueltas, %lld «Lo dejamos aquí» — %s\n",
                100 * mean, 100 * worst, static_cast<long long>(worst_seed), 100 * least, played > 0 ? 100 * at10 / static_cast<double>(played) : 0.0,
                static_cast<long long>(played), static_cast<long long>(sold),
                static_cast<long long>(bought), static_cast<long long>(rounds), static_cast<long long>(enough), ok ? "CUMPLE" : "NO CUMPLE");
    return check && !ok ? 1 : 0;
}
