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
// TM3 (P1742, economia.md §17.20): a sensible test player, the same 100 games:
// every week one 912 to a house of which it is heard that it lacks something
// her house is heard to have spare, giving it for what the other house is heard
// to have spare (or the reference grain), at what is usually given (the
// larder's table) ± 20 %. Of her counter-offers, the share with the phrase of
// the cap <= 60 %; of her offers, the share taken at once 20-60 % (Wilson).
// Output in Spanish; logic integers and Fixed, doubles only for the report.

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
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

struct Tm3Totals {
    std::int64_t games = 0;
    std::int64_t offers = 0;    // 912 sent
    std::int64_t answered = 0;  // ... with an answer (event 102 of her 912)
    std::int64_t taken = 0;     // ... «Hecho.» at once
    std::int64_t counters = 0;  // ... a counter-offer
    std::int64_t capped = 0;    // ... of them, the cap
    std::int64_t other = 0;     // ... another answer (no nos sobra, ofensa, lo dejamos…)
    std::array<std::int64_t, 16> replies{};  // ... by reply code (trade_reply)
    std::int64_t asked_ref = 0;              // offers to a house of which nothing is heard spare
};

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
    const std::int64_t end = w.days_elapsed() + years * kDaysPerYear;
    const std::int64_t qkg = p.larder->data().params.quote_kg;
    while (w.days_elapsed() < end) {
        if (p.life->led() != led || w.people().all()[led - 1].is_dead()) return;
        const std::vector<HouseFood> hs = p.food->houses(w, p.founded);
        const HouseFood* mine = house_of(hs, led);
        if (mine == nullptr) return;
        const LarderTradeTable* table = p.larder->trade_table(p.founded);
        if (w.days_elapsed() % 7 == 3 && table != nullptr && table->day >= 0) {
            const auto known = [&](std::uint8_t g) { return g < trade_good::kGoods && table->quotes[g].known && table->quotes[g].rate_kcal > 0; };
            const LarderSystem::Heard own = p.larder->heard(p.founded, mine->house);
            // The pairs (house, what she gives, what she asks) that a sensible player would offer.
            struct Pick {
                PersonId house;
                std::uint8_t give;
                std::uint8_t get;
                bool ref;
            };
            std::vector<Pick> picks;
            for (const HouseFood& h : hs) {
                if (&h == mine || p.food->house_bond(w, mine->members, h.members) == 1) continue;
                const LarderSystem::Heard other = p.larder->heard(p.founded, h.house);
                for (const LarderSystem::HeardThing& mine_spare : own.spare) {
                    const std::uint8_t g1 = mine_spare.good;
                    if (!known(g1)) continue;
                    // «grano» (kGrain) is a lack of food: any grain or the beans meet it.
                    const auto lacked = [&](std::uint8_t g) {
                        for (const LarderSystem::HeardThing& l : other.lack) {
                            if (l.good == g || (l.good == trade_good::kGrain && trade_good::is_food(g) && g != trade_good::kMeat)) return true;
                        }
                        return false;
                    };
                    if (!lacked(g1)) continue;
                    // What she asks: what is heard spare of theirs; else the reference grain, or another
                    // thing, that they are not heard to lack.
                    std::uint8_t g2 = trade_good::kNone;
                    for (const LarderSystem::HeardThing& sp : other.spare) {
                        if (g2 == trade_good::kNone && sp.good != g1 && known(sp.good)) g2 = sp.good;
                    }
                    if (g2 == trade_good::kNone) {
                        std::vector<std::uint8_t> order{table->ref};
                        for (std::uint8_t g = trade_good::kSpelt; g <= trade_good::kBean; ++g) order.push_back(g);
                        for (std::uint8_t g = trade_good::kCattle; g <= trade_good::kPig; ++g) order.push_back(g);
                        for (const std::uint8_t g : order) {
                            if (g2 == trade_good::kNone && g != g1 && known(g) && !lacked(g)) g2 = g;
                        }
                    }
                    if (g2 != trade_good::kNone) picks.push_back(Pick{h.house, g1, g2, other.spare.empty()});
                }
            }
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
                    PersonId target = kNobody;
                    for (const HouseFood& h : hs) {
                        if (h.house == k.house) target = h.house;
                    }
                    if (q2 >= 1 && target != kNobody) {
                        submit(w, order_kind::kLifeOffer, target, k.give, q1, k.get, q2);
                        ++t.offers;
                        t.asked_ref += k.ref ? 1 : 0;
                    }
                }
            }
        }
        w.step_days(1);
        const std::int64_t today = w.days_elapsed();
        for (const Event& e : w.events().between(today, today)) {
            if (e.kind != event_kind::kTradeOffer || e.object != led) continue;
            const offer_value::Offer o = offer_value::unpack(e.value);
            if (o.how != trade_how::kOffer) continue;
            ++t.answered;
            ++t.replies[o.reply & 0xFU];
            if (o.reply == trade_reply::kAccept) {
                ++t.taken;
            } else if (o.reply == trade_reply::kCounter) {
                ++t.counters;
                t.capped += o.cap ? 1 : 0;
            } else {
                ++t.other;
            }
        }
    }
}

}  // namespace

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
    // P1742: TM3, a sensible player.
    Tm3Totals t3;
    for (std::int64_t seed = 1; seed <= seeds; ++seed) play_tm3(static_cast<std::uint64_t>(seed), years, t3);
    const Share wc = wilson(t3.capped, t3.counters);
    const Share wa = wilson(t3.taken, t3.answered);
    const char* cap_word = t3.counters > 0 ? judge_share(wc, 0, 60, fails) : "sin casos";
    const char* taken_word = t3.answered > 0 ? judge_share(wa, 20, 60, fails) : "sin casos";
    if (t3.counters == 0 || t3.answered == 0) fails = true;
    std::printf("TM3 jugador sensato (P1742; %lld partidas de %lld años, una 912 por semana de lo que se dice que le sobra a su casa y le falta a la otra,"
                " a lo que se suele dar ± 20 %%): %lld ofertas, %lld respondidas; aceptadas a la primera %lld = %.1f %% (20-60 %%; Wilson %.1f-%.1f %%) — %s;"
                " contraofertas %lld, con el tope %lld = %.1f %% (≤ 60 %%; Wilson %.1f-%.1f %%) — %s; otras respuestas %lld\n",
                static_cast<long long>(t3.games), static_cast<long long>(years), static_cast<long long>(t3.offers),
                static_cast<long long>(t3.answered), static_cast<long long>(t3.taken), wa.pct, wa.lo, wa.hi, taken_word,
                static_cast<long long>(t3.counters), static_cast<long long>(t3.capped), wc.pct, wc.lo, wc.hi, cap_word,
                static_cast<long long>(t3.other));
    std::printf("    respuestas por código (trade_reply):");
    for (std::size_t r = 0; r < t3.replies.size(); ++r) {
        if (t3.replies[r] > 0) std::printf(" %zu: %lld", r, static_cast<long long>(t3.replies[r]));
    }
    std::printf("; ofertas a una casa de la que no se dice que le sobre nada: %lld\n", static_cast<long long>(t3.asked_ref));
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
