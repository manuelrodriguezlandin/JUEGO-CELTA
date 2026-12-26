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
// Output in Spanish; logic integers and Fixed, doubles only for the report.

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

#include "galsim/calendar.hpp"
#include "galsim/event_kinds.hpp"
#include "galsim/food.hpp"
#include "galsim/life.hpp"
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

}  // namespace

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
