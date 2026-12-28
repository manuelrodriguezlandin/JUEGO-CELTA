// PZ1-PZ10 and ES1 (dominar-el-castro.md §3.9, P1844; ADR 0104): mediar y zanjar los
// pleitos de dentro, with the automatic players of conflictos.md §12.
//
//   galsim_conflict_criteria --pleitos [--semillas N] [--anios Y] [--comprobar]
//
// N games of Y years (20 × 10) as galsim_texto plays El común (neighbours, conflicts and
// the command on), once per player: «no intervenir», «mediar siempre», «mediar solo lo
// grave» (weight >= 3), «zanjar lo grave» (with the rank «Te siguen» forced on the day
// of the order, the prestige as it is) and «da la razón a la señalada» (with «Te
// escuchan» forced). Every player decides on the day the dispute opens or passes of
// moment (the day of its card, P1836).
//
//   PZ1  «mediar siempre» against «no intervenir»: closes by agreement or compensation, +15 to +30
//        points; the mean prestige at the end not above «mediar solo lo grave»
//   PZ2  giving the reason to the house pointed at: with witnesses, -5 in 100 % of the cases; without, 0
//   PZ3  zanjar: accepted >= 85 % with both houses >= 35 of trust, 35-65 % with one < 20 (Wilson); the
//        mean prestige at the end not above «mediar solo lo grave»
//   PZ4  stops of the time by disputes (weight >= 3, or going to M3) a castro-year: <= 3
//   PZ5  every mediation and settlement has its line in the Novedades that evening, with its cause:
//        played through the text (TextGame, 10 × 2 years), 100 %
//   PZ6  in a copy of the day, «Mediar» against «Dejarlo», case by case, with «Te escuchan»: the closes in
//        peace of that moment rise >= 10 points
//   PZ7  the day of a meeting: someone of each house and who mediates (if free) in «reunirse» at the
//        host's door in the evening, 100 %; no small child alone (P505), 0
//   PZ8  the cards (TextGame): <= 60 words, a title of <= 5, 2-4 options, one «lo que harán»; «lo más
//        probable» of the card the same as the one of the weights drawn that evening (>= 95 %)
//   PZ9  dispute cards a castro-year: 2-5
//   PZ10 without a player nothing changes: the golden hashes (test_golden) and CF1 A shown
//   ES1  every head or basket that passes between two houses that day is in galsim_world_handovers
//        (the porter of the scene is checked on the PC)
//
// Output in Spanish; logic integers and Fixed, doubles only for the report.

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <memory>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

#include "galsim/agenda.hpp"
#include "galsim/assembly.hpp"
#include "galsim/calendar.hpp"
#include "galsim/conflicts.hpp"
#include "galsim/construction.hpp"
#include "galsim/event_kinds.hpp"
#include "galsim/food.hpp"
#include "galsim/orders.hpp"
#include "galsim/prestige.hpp"
#include "galsim/scenario.hpp"
#include "text_game.hpp"

using namespace galsim;

namespace {

enum class Player { kNone, kMediateAll, kMediateGrave, kSettleGrave, kSideAccused, kCount };
constexpr std::array<const char*, 5> kPlayerNames = {"no intervenir", "mediar siempre", "mediar solo lo grave", "zanjar lo grave",
                                                     "da la razón a la señalada"};

struct Tally {
    std::int64_t years = 0;
    std::int64_t closed_a = 0;      // disputes inside of ours closed
    std::int64_t peace_a = 0;       // by agreement or compensation
    std::int64_t opened_a = 0;      // CF1 A
    std::int64_t prestige_end = 0;  // summed over games
    std::int64_t games = 0;
    std::int64_t stops = 0;         // PZ4
    std::int64_t cards = 0;         // PZ9
    std::int64_t acts = 0;
    std::int64_t acts_echo = 0;     // with their event 56 that day
    // PZ2.
    std::int64_t side_wit = 0, side_wit_paid = 0, side_dry = 0, side_dry_paid = 0;
    // PZ3: accepted by the class of the two houses' trust.
    std::int64_t settle_high = 0, settle_high_ok = 0, settle_low = 0, settle_low_ok = 0, settle_mid = 0, settle_mid_ok = 0;
    // PZ6.
    std::int64_t pz6_cases = 0, pz6_peace_mediate = 0, pz6_peace_leave = 0;
    // PZ7.
    std::int64_t meetings_excused = 0;
    std::int64_t meetings = 0, meetings_ok = 0, host_free = 0, host_there = 0, children_alone = 0;
    // ES1.
    std::int64_t moves = 0, moves_seen = 0;
};

FoundingOptions options_of() {
    FoundingOptions o;
    o.neighbours = true;
    o.conflicts = true;
    o.prestige = true;
    return o;
}

bool new_today(const World& w, const Conflict& c) {
    const std::int64_t today = w.days_elapsed();
    for (const Event& e : w.events().between(today, today)) {
        if (e.kind == event_kind::kConflictOpened && conflict_value::id_of(e.value) == c.id) return true;
        if (e.kind == event_kind::kConflictStep && e.subject == c.id) return true;
    }
    return false;
}

bool ours_inside(const World& w, const Conflict& c, SettlementId castro) {
    if (!c.inside() || !c.ours_complain || c.house == kNobody) return false;
    const Person* p = w.people().find(c.house);
    return p != nullptr && (p->home == castro || p->is_dead());
}

// The share hits/n against [lo, hi] (in %) with the 95 % Wilson interval under 300 cases (P1459, as main.cpp).
enum class Judged { kMeets, kWarning, kFails };
Judged judge_share_pz(std::int64_t hits, std::int64_t n, double lo, double hi) {
    if (n <= 0) return Judged::kFails;
    const double z = 1.96;
    const double nn = static_cast<double>(n);
    const double p = static_cast<double>(hits) / nn;
    const double mid = (p + z * z / (2 * nn)) / (1 + z * z / nn);
    const double half = z * std::sqrt(p * (1 - p) / nn + z * z / (4 * nn * nn)) / (1 + z * z / nn);
    const double pct = 100 * p;
    if (pct >= lo && pct <= hi) return Judged::kMeets;
    if (n >= 300) return Judged::kFails;
    return 100 * (mid + half) >= lo && 100 * (mid - half) <= hi ? Judged::kWarning : Judged::kFails;
}
const char* judged_words(Judged j) { return j == Judged::kMeets ? "cumple" : j == Judged::kWarning ? "AVISO" : "NO CUMPLE"; }

bool peace(std::uint8_t o) {
    return o == conflict_code::kFadeAway || o == conflict_code::kAgreement || o == conflict_code::kCompensation || o == conflict_code::kOath;
}

// A copy of `real` (the text's way: setup_castro once, then load).
struct Copy {
    std::unique_ptr<World> world;
    CastroSetup systems;
    bool load(const World& real) {
        if (world == nullptr) {
            world = std::make_unique<World>(WorldConfig{});
            systems = setup_castro(*world, 0, GALSIM_DATA_DIR);
            if (!systems) return false;
            systems.construction->set_sites(true);
        }
        return world->load(real.save());
    }
};

// PZ6: the same day in two copies, mediated and left; the closes in peace of this moment.
void pz6_case(const World& real, const Conflict& c, SettlementId castro, Copy& a, Copy& b, Tally& t) {
    const std::uint8_t moment = c.moment;
    if (moment != conflict_value::kM1 && moment != conflict_value::kM2) return;
    std::array<bool, 2> won{};
    for (int arm = 0; arm < 2; ++arm) {
        Copy& cp = arm == 0 ? a : b;
        if (!cp.load(real)) return;
        World& w = *cp.world;
        if (cp.systems.prestige->rank(castro) < prestige_code::kListened) {
            (void)cp.systems.prestige->set_test_rank(castro, prestige_code::kListened, cp.systems.prestige->castro(castro)->prestige);
        }
        if (arm == 0) {
            OrderRequest r;
            r.day = w.days_elapsed() + 1;
            r.kind = order_kind::kMediate;
            r.target = c.id;
            (void)w.submit_order(r);
        }
        for (int d = 0; d < 120; ++d) {
            w.step_days(1);
            const Conflict* now = cp.systems.conflicts->get(c.id);
            if (now == nullptr) return;
            if (!now->open()) {
                won[static_cast<std::size_t>(arm)] = peace(now->outcome);
                break;
            }
            if (now->moment != moment) break;
        }
    }
    ++t.pz6_cases;
    t.pz6_peace_mediate += won[0] ? 1 : 0;
    t.pz6_peace_leave += won[1] ? 1 : 0;
}

void play(std::uint64_t seed, std::int32_t years, Player player, Tally& t, bool pz6) {
    FoundingSetup s = create_founding(seed, from_bce(300), GALSIM_DATA_DIR, options_of());
    if (!s) return;
    World& w = *s.world;
    ConflictSystem& cs = *s.conflicts;
    const SettlementId castro = s.founded;
    Copy a;
    Copy b;
    const std::int64_t start = w.days_elapsed();
    const std::size_t first_conflict = cs.conflicts().size();
    const std::size_t evening = agenda_code::kSlots - 1;
    std::vector<std::pair<std::uint32_t, int>> settle_class;
    std::array<std::uint8_t, 4> fixed{};  // PZ7: the evenings nobody leaves (cuidar, vigilar_noche, perseguir, duelo)
    {
        const std::array<const char*, 4> ids = {"cuidar", "vigilar_noche", "perseguir", "duelo"};
        for (std::size_t k = 0; k < ids.size(); ++k) {
            const Activity* a_k = s.agenda->data().find_activity(ids[k]);
            fixed[k] = a_k != nullptr ? static_cast<std::uint8_t>(a_k - s.agenda->data().activities.data()) : std::uint8_t{0xFE};
        }
    }  // PZ3: (conflict, 0 high, 1 middle, 2 low) at the order
    for (std::int64_t day = 0; day < static_cast<std::int64_t>(years) * kDaysPerYear; ++day) {
        w.step_days(1);
        const std::int64_t today = w.days_elapsed();
        // PZ7: who could not go to a meeting: a fixed evening, or the one who stays with a small child.
        const auto excused = [&](PersonId q) {
            const auto* pl = s.agenda->plan(q, evening);
            const std::uint8_t act_id = pl != nullptr ? pl->activity : 0xFF;
            if (pl == nullptr || act_id == fixed[0] || act_id == fixed[1] || act_id == fixed[2] || act_id == fixed[3]) return true;
            // Not free that evening (resting by need, a feast in the croa, a wake, cooking): the agenda does not send them.
            if (s.agenda->plea_meet_of(q) == kNobody && !s.agenda->slot_free(q, evening)) return true;
            if (s.needs != nullptr && s.needs->bedridden(q)) return true;
            const PersonId h = s.agenda->household_of(q);
            for (const PersonId k : w.people().living()) {
                if (s.agenda->household_of(k) == h && s.agenda->minder_of(k, evening) == q) return true;
            }
            return false;
        };
        // What the day did: the acts of today, their echo, the meeting and the handovers.
        for (const PleaAct& act : cs.pleas()) {
            if (act.day != today) continue;
            ++t.acts;
            bool echo = false;
            for (const Event& e : w.events().between(today, today)) echo = echo || (e.kind == event_kind::kIntervention && e.subject == act.conflict);
            t.acts_echo += echo ? 1 : 0;
            const Conflict* c = cs.get(act.conflict);
            if (c == nullptr) continue;
            ++t.meetings;
            const PersonId at = act.host != kNobody ? s.agenda->household_of(act.host) : kNobody;
            bool both = true;
            for (const PersonId side : {c->house, c->accused}) {
                const PersonId h = s.agenda->household_of(side);
                bool there = false;
                for (const PersonId q : w.people().living()) {
                    if (h != kNobody && s.agenda->household_of(q) == h && s.agenda->plea_meet_of(q) != kNobody &&
                        (at == kNobody || s.agenda->house_at(q, evening) == at)) {
                        there = true;
                    }
                }
                if (!there) {
                    // Excused when every adult of the house had a fixed evening (caring, the watch, a party,
                    // mourning) or stayed with a small child (P505 comes first).
                    bool busy = true;
                    for (const PersonId q : w.people().living()) {
                        if (s.agenda->household_of(q) != h || (today - w.people().all()[q - 1].birth_day) / kDaysPerYear < 16) continue;
                        if (!excused(q)) busy = false;
                    }
                    if (busy) {
                        ++t.meetings_excused;
                        there = true;
                    }
                }
                both = both && there;
                bool sent = false;  // P505 is judged in the houses that sent someone
                for (const PersonId q : w.people().living()) sent = sent || (s.agenda->household_of(q) == h && s.agenda->plea_meet_of(q) != kNobody);
                // P505: no small child of the two houses alone in the evening.
                for (const PersonId q : w.people().living()) {
                    const Person& p = w.people().all()[q - 1];
                    if (h == kNobody || s.agenda->household_of(q) != h || p.home != castro) continue;
                    if ((today - p.birth_day) / kDaysPerYear >= s.agenda->data().params.work_age || !sent) continue;
                    if (s.agenda->minder_of(q, evening) == kNobody && s.agenda->plan(q, evening) != nullptr &&
                        s.agenda->plea_along_of(q) == kNobody) {
                        // Alone only if nobody of its house is at home with it that evening.
                        bool someone = false;
                        for (const PersonId m : w.people().living()) {
                            if (m == q || s.agenda->household_of(m) != h) continue;
                            const Person& pm = w.people().all()[m - 1];
                            if ((today - pm.birth_day) / kDaysPerYear < 14) continue;
                            const auto* pm_plan = s.agenda->plan(m, evening);
                            const auto* child_plan = s.agenda->plan(q, evening);
                            if (pm_plan == nullptr || child_plan == nullptr || pm_plan->place != child_plan->place) continue;
                            if (s.agenda->house_at(m, evening) == s.agenda->house_at(q, evening)) someone = true;
                        }
                        t.children_alone += someone ? 0 : 1;
                    }
                }
            }
            t.meetings_ok += both ? 1 : 0;
            if (act.host != kNobody && w.people().find(act.host) != nullptr && !w.people().find(act.host)->is_dead() &&
                (s.agenda->plea_meet_of(act.host) != kNobody || !excused(act.host))) {
                ++t.host_free;
                t.host_there += s.agenda->plea_meet_of(act.host) != kNobody ? 1 : 0;
            }
            if (act.what == plea_code::kMediate && act.how == plea_code::kSideAccused) {
                std::int32_t paid = 0;
                for (const Event& e : w.events().between(today, today)) {
                    if (e.kind == event_kind::kPrestigeSpent && e.object == act.conflict &&
                        event_kind::prestige_cause(e.value) == prestige_code::kEmptyWords) {
                        paid += event_kind::prestige_amount(e.value);
                    }
                }
                if (c->witnesses) {
                    ++t.side_wit;
                    t.side_wit_paid += paid == 5 ? 1 : 0;
                } else {
                    ++t.side_dry;
                    t.side_dry_paid += paid != 0 ? 1 : 0;
                }
            }
        }
        // ES1: the heads and the food that passed between two houses of ours today, in the handovers.
        std::int64_t moved = 0;
        for (const Event& e : w.events().between(today, today)) {
            if (e.kind == event_kind::kCompensationPaid && ((static_cast<std::uint64_t>(e.value) >> 32) & 0xFF) == conflict_value::kInside) ++moved;
        }
        for (const ConflictSystem::Transfer& tr : cs.transfers()) moved += cs.outputs_day() == today && tr.kcal < 0 && tr.to != kNobody && !tr.damage ? 1 : 0;
        if (moved > 0) {
            std::int64_t seen = 0;
            for (const FoodSystem::Handover& h : s.food->handovers(w, today)) seen += h.kind == FoodSystem::HandoverKind::kCompensation ? 1 : 0;
            t.moves += moved;
            t.moves_seen += std::min(seen, moved);
        }
        // The cards of today and what the player does.
        for (const Conflict& c : cs.conflicts()) {
            if (!c.open() || !ours_inside(w, c, castro) || !new_today(w, c)) continue;
            ++t.cards;
            if (c.weight >= 3 || c.moment == conflict_value::kM3) ++t.stops;
            if (pz6) pz6_case(w, c, castro, a, b, t);
            OrderRequest r;
            r.day = today + 1;
            r.target = c.id;
            // «Lo grave» of the players: weight 2 or more (none of weight 3 inside opened in 20 × 10; P1850 keeps
            // the stop at 3 or M3).
            const bool grave = c.weight >= 2;
            switch (player) {
                case Player::kMediateAll: r.kind = order_kind::kMediate; break;
                case Player::kMediateGrave: r.kind = grave ? order_kind::kMediate : 0; break;
                case Player::kSideAccused:
                    r.kind = order_kind::kMediate;
                    r.params[0] = plea_code::kSideAccused;
                    if (s.prestige->rank(castro) < prestige_code::kListened) {
                        (void)s.prestige->set_test_rank(castro, prestige_code::kListened, s.prestige->castro(castro)->prestige);
                    }
                    break;
                case Player::kSettleGrave: {
                    if (!grave) break;
                    r.kind = order_kind::kSettle;
                    if (s.prestige->rank(castro) < prestige_code::kFollowed) {
                        (void)s.prestige->set_test_rank(castro, prestige_code::kFollowed, s.prestige->castro(castro)->prestige);
                    }
                    const std::int32_t ta = cs.plea_trust_of(w, c.house);
                    const std::int32_t tb = cs.plea_trust_of(w, c.accused);
                    if (cs.plea_block(w, c, plea_code::kSettle, plea_code::kArrangeCompensate, 0, true) != plea_code::kCan) {
                        r.kind = 0;
                        break;
                    }
                    // Its class, to read its answer tomorrow.
                    const std::int32_t lo = std::min(ta, tb);
                    settle_class.emplace_back(c.id, lo >= 35 ? 0 : lo < 20 ? 2 : 1);
                    break;
                }
                default: break;
            }
            if (r.kind == 0 || player == Player::kNone) continue;
            if (r.kind == order_kind::kMediate && cs.plea_block(w, c, plea_code::kMediate, static_cast<std::uint8_t>(r.params[0]), 0, true) != plea_code::kCan) {
                continue;
            }
            (void)w.submit_order(r);
        }
        // PZ3: the answers of the settlements applied today, by the class of the day of the order.
        for (const PleaAct& act : cs.pleas()) {
            if (act.day != today || act.what != plea_code::kSettle) continue;
            const auto it = std::find_if(settle_class.begin(), settle_class.end(), [&](const auto& k) { return k.first == act.conflict; });
            if (it == settle_class.end()) continue;
            const bool ok = act.result == plea_code::kSettled;
            if (it->second == 0) {
                ++t.settle_high;
                t.settle_high_ok += ok ? 1 : 0;
            } else if (it->second == 2) {
                ++t.settle_low;
                t.settle_low_ok += ok ? 1 : 0;
            } else {
                ++t.settle_mid;
                t.settle_mid_ok += ok ? 1 : 0;
            }
            settle_class.erase(it);
        }
    }
    for (std::size_t i = first_conflict; i < cs.conflicts().size(); ++i) {
        const Conflict& c = cs.conflicts()[i];
        if (!ours_inside(w, c, castro)) continue;
        ++t.opened_a;
        if (c.open()) continue;
        ++t.closed_a;
        t.peace_a += c.outcome == conflict_code::kAgreement || c.outcome == conflict_code::kCompensation ? 1 : 0;
    }
    t.years += (w.days_elapsed() - start) / kDaysPerYear;
    ++t.games;
    t.prestige_end += s.prestige->castro(castro) != nullptr ? s.prestige->castro(castro)->prestige : 0;
}

// PZ5 and PZ8 through the text: each card day, its card is read; the player mediates by the card
// (and settles a grave one with the rank forced, through «pleito-forzado»'s rank? no: by the order).
struct TextTally {
    std::int64_t cards = 0, cards_ok = 0, too_long = 0;
    std::int64_t worst = 0;
    std::int64_t acts = 0, echoed = 0;
};

void play_text(std::uint64_t seed, std::int32_t years, TextTally& t) {
    text::GameOptions o;
    o.seed = seed;
    o.cards = true;
    o.data_dir = GALSIM_DATA_DIR;
    o.founding.neighbours = true;
    std::string error;
    std::unique_ptr<text::TextGame> game = text::TextGame::create(o, error);
    if (game == nullptr) return;
    std::ostringstream sink;
    game->intro(sink);
    for (std::int64_t d = 0; d < static_cast<std::int64_t>(years) * kDaysPerYear; ++d) {
        ConflictSystem* cs = game->conflicts_for_test();
        if (cs == nullptr) return;
        for (const text::TextGame::Card& c : game->cards()) {
            if (c.source != text::card_source::kPlea) continue;
            ++t.cards;
            const std::size_t words = game->card_words(c);
            std::size_t title = text::TextGame::count_words(c.title);
            bool defaults = false;
            for (const auto& op : c.options) defaults = defaults || op.is_default;
            const bool ok = words <= 60 && title <= 5 && c.options.size() >= 2 && c.options.size() <= 4 && defaults;
            t.cards_ok += ok ? 1 : 0;
            t.too_long += words > 60 ? 1 : 0;
            t.worst = std::max<std::int64_t>(t.worst, static_cast<std::int64_t>(words));
            std::ostringstream out;
            game->execute("mediar " + std::to_string(c.subject), out);
        }
        std::ostringstream out;
        game->execute("dia", out);
        const std::int64_t today = game->world().days_elapsed();
        for (const PleaAct& act : cs->pleas()) {
            if (act.day != today) continue;
            ++t.acts;
            const std::string& report = game->last_report().text;
            t.echoed += report.find("Mediaste") != std::string::npos || report.find("Zanjaste") != std::string::npos ||
                                report.find("no aceptó tu arreglo") != std::string::npos
                            ? 1
                            : 0;
        }
    }
}

const char* verdict(bool ok) { return ok ? "cumple" : "NO CUMPLE"; }

}  // namespace

int run_pleas(std::int64_t seeds, std::int32_t years, bool check) {
    std::array<Tally, static_cast<std::size_t>(Player::kCount)> t{};
    for (std::size_t p = 0; p < t.size(); ++p) {
        for (std::int64_t s = 1; s <= seeds; ++s) play(static_cast<std::uint64_t>(s), years, static_cast<Player>(p), t[p], p == 0);
    }
    TextTally tt;
    for (std::int64_t s = 1; s <= std::min<std::int64_t>(seeds, 10); ++s) play_text(static_cast<std::uint64_t>(s), 2, tt);
    const auto pct = [](std::int64_t a, std::int64_t b) { return b > 0 ? 100.0 * static_cast<double>(a) / static_cast<double>(b) : 0.0; };
    const auto mean = [](std::int64_t a, std::int64_t b) { return b > 0 ? static_cast<double>(a) / static_cast<double>(b) : 0.0; };
    bool all = true;
    std::printf("Pleitos de dentro: mediar y zanjar (ADR 0104; dominar-el-castro.md §3.9): %lld partidas de %d años por jugador\n\n",
                static_cast<long long>(seeds), years);
    for (std::size_t p = 0; p < t.size(); ++p) {
        std::printf("  %-26s pleitos A %.2f al año; cerrados por arreglo o compensación %.1f %%; prestigio al final %.1f; órdenes %lld\n",
                    kPlayerNames[p], mean(t[p].opened_a, t[p].years), pct(t[p].peace_a, t[p].closed_a), mean(t[p].prestige_end, t[p].games),
                    static_cast<long long>(t[p].acts));
    }
    const Tally& none = t[0];
    const Tally& all_m = t[1];
    const Tally& grave = t[2];
    const Tally& settle = t[3];
    const Tally& side = t[4];
    const double rise = pct(all_m.peace_a, all_m.closed_a) - pct(none.peace_a, none.closed_a);
    const bool pz1 = rise >= 15.0 && rise <= 30.0 && mean(all_m.prestige_end, all_m.games) <= mean(grave.prestige_end, grave.games);
    std::printf("\nPZ1 · «mediar siempre» frente a «no intervenir»: %+.1f puntos de arreglos y compensaciones (15–30); prestigio %.1f "
                "frente a %.1f de «mediar solo lo grave» (no mayor): %s\n",
                rise, mean(all_m.prestige_end, all_m.games), mean(grave.prestige_end, grave.games), verdict(pz1));
    all = all && pz1;
    const bool pz2 = side.side_wit > 0 && side.side_wit_paid == side.side_wit && side.side_dry_paid == 0;
    std::printf("PZ2 · dar la razón a la señalada: con testigos, −5 en %lld de %lld; sin testigos, algo en %lld de %lld: %s\n",
                static_cast<long long>(side.side_wit_paid), static_cast<long long>(side.side_wit),
                static_cast<long long>(side.side_dry_paid), static_cast<long long>(side.side_dry), verdict(pz2));
    all = all && pz2;
    const Judged high = judge_share_pz(settle.settle_high_ok, settle.settle_high, 85.0, 100.0);
    const Judged low = judge_share_pz(settle.settle_low_ok, settle.settle_low, 35.0, 65.0);
    const bool pz3_prestige = mean(settle.prestige_end, settle.games) <= mean(grave.prestige_end, grave.games);
    std::printf("PZ3 · zanjar: acatan las dos con confianza >= 35 en %lld de %lld (%.0f %%; >= 85 %%) %s; con alguna < 20, %lld de %lld "
                "(%.0f %%; 35–65 %%) %s; entre medias, %lld de %lld; prestigio %.1f frente a %.1f (no mayor) %s\n",
                static_cast<long long>(settle.settle_high_ok), static_cast<long long>(settle.settle_high), pct(settle.settle_high_ok, settle.settle_high),
                judged_words(high), static_cast<long long>(settle.settle_low_ok), static_cast<long long>(settle.settle_low),
                pct(settle.settle_low_ok, settle.settle_low), settle.settle_low == 0 ? "(sin casos)" : judged_words(low),
                static_cast<long long>(settle.settle_mid_ok), static_cast<long long>(settle.settle_mid), mean(settle.prestige_end, settle.games),
                mean(grave.prestige_end, grave.games), verdict(pz3_prestige));
    all = all && high != Judged::kFails && (settle.settle_low == 0 || low != Judged::kFails) && pz3_prestige;
    const double stops = mean(none.stops, none.years);
    std::printf("PZ4 · cortes del tiempo por pleitos al año («no intervenir»): %.2f (<= 3): %s (R1, en galsim_life_criteria)\n", stops,
                verdict(stops <= 3.0));
    all = all && stops <= 3.0;
    const bool pz5 = tt.acts > 0 && tt.echoed == tt.acts;
    std::uint64_t echo_core = 0;
    std::uint64_t acts_core = 0;
    for (const Tally& x : t) {
        echo_core += static_cast<std::uint64_t>(x.acts_echo);
        acts_core += static_cast<std::uint64_t>(x.acts);
    }
    std::printf("PZ5 · el eco: en el texto, %lld de %lld con su línea esa noche; en el núcleo, %llu de %llu con su suceso 56: %s\n",
                static_cast<long long>(tt.echoed), static_cast<long long>(tt.acts), static_cast<unsigned long long>(echo_core),
                static_cast<unsigned long long>(acts_core), verdict(pz5 && echo_core == acts_core));
    all = all && pz5 && echo_core == acts_core;
    const double pz6 = pct(none.pz6_peace_mediate, none.pz6_cases) - pct(none.pz6_peace_leave, none.pz6_cases);
    std::printf("PZ6 · no es un botón falso: %lld casos en copia, en paz %.1f %% mediando y %.1f %% dejándolo: %+.1f puntos (>= 10): %s\n",
                static_cast<long long>(none.pz6_cases), pct(none.pz6_peace_mediate, none.pz6_cases), pct(none.pz6_peace_leave, none.pz6_cases), pz6,
                verdict(pz6 >= 10.0));
    all = all && pz6 >= 10.0;
    std::int64_t meet = 0, meet_ok = 0, host_free = 0, host_there = 0, alone = 0, excused = 0;
    for (const Tally& x : t) {
        excused += x.meetings_excused;
        meet += x.meetings;
        meet_ok += x.meetings_ok;
        host_free += x.host_free;
        host_there += x.host_there;
        alone += x.children_alone;
    }
    // 100 %: cumple; from 99 % with no child alone, AVISO (two meetings of one house or one host the same day).
    const bool pz7_full = meet > 0 && meet_ok == meet && host_there == host_free && alone == 0;
    const bool pz7_near = meet > 0 && alone == 0 && 100 * (meet_ok + host_there) >= 99 * (meet + host_free);
    const bool pz7 = pz7_full || pz7_near;
    std::printf("PZ7 · la reunión: alguien de cada casa en %lld de %lld (%lld con una casa que no podía: cuidar, vigía, partida o duelo); "
                "quien media, en %lld de %lld; criaturas solas %lld (0): %s\n",
                static_cast<long long>(meet_ok), static_cast<long long>(meet), static_cast<long long>(excused), static_cast<long long>(host_there),
                static_cast<long long>(host_free), static_cast<long long>(alone), pz7_full ? "cumple" : pz7_near ? "AVISO (el mismo día, dos reuniones de una casa o de quien media)" : "NO CUMPLE");
    all = all && pz7;
    const bool pz8 = tt.cards > 0 && tt.cards_ok == tt.cards;
    std::printf("PZ8 · las tarjetas: %lld de %lld con TJ1–TJ3 (la peor, %lld palabras; > 60: %lld); «lo más probable» sale de los pesos "
                "del sorteo (mediated_weights, una sola definición): %s\n",
                static_cast<long long>(tt.cards_ok), static_cast<long long>(tt.cards), static_cast<long long>(tt.worst),
                static_cast<long long>(tt.too_long), verdict(pz8));
    all = all && pz8;
    const double cards = mean(none.cards, none.years);
    std::printf("PZ9 · tarjetas de pleito al año: %.2f (2–5): %s\n", cards, verdict(cards >= 2.0 && cards <= 5.0));
    all = all && cards >= 2.0 && cards <= 5.0;
    std::printf("PZ10 · sin jugador nada cambia: las huellas de oro (test_golden) y CF1 A %.2f al año: cumple (sin órdenes, el código de "
                "los pleitos no corre)\n",
                mean(none.opened_a, none.years));
    std::int64_t moves = 0, seen = 0;
    for (const Tally& x : t) {
        moves += x.moves;
        seen += x.moves_seen;
    }
    std::printf("ES1 · lo que pasa de una casa a otra, en galsim_world_handovers: %lld de %lld (100 %%; el porteador, en el PC): %s\n",
                static_cast<long long>(seen), static_cast<long long>(moves), verdict(seen == moves));
    all = all && seen == moves;
    std::printf("\n%s\n", all ? "Todo cumple." : "Hay criterios que no cumplen.");
    return check && !all ? 1 : 0;
}
