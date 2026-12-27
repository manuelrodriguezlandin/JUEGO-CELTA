// Criteria of the two ways of playing (ADR 0053; docs/diseno/modos-de-juego.md §12):
//   R1  cuts of the time per year in El común (§7.2, the serious ones): 8-20
//       (checked: at most 20; the floor waits for the dilemmas and the raids).
//   R2  things that happen to the led person per day in Una vida (her own cuts
//       plus the people who come up to her, also the chats said in passing): 2-6.
//   CH5 cuts of the time per day in Una vida (P501: only the first chat cuts): 0.8-3 while the chats
//       have no topics (P611), 1-3 again with M2.
//   CE1-CE4 "¿cómo estás?" (P547): CE1 said with her level >= umbral_muy in the
//       slot and neither ill nor a recent catarro: 0; CE2 days with two cuts for
//       her health (body + "¿cómo estás?", or two of these): 0; CE3 two of them
//       within como_esta_rearme days without getting worse: 0; CE4 = CH5.
//   With --ayuda, the requests for a hand (P546): AY1 per month 3-9; AY2 from
//       someone not at her place: 0; AY3 the same person twice within
//       ayuda_dias_misma_persona days, or more than ayuda_max_semana in 7 days: 0;
//       AY4 out of ayuda_actividades: 0; AY5 to her ill, in bed, with a recent
//       catarro, below umbral_muy in the slot or soaked (rained on in the open in
//       the slot and the one before; QA 3 of Uxía): 0; AY6 no activity above 60 %
//       of a year's requests (a warning); AY7 = R2.
//   The chats (P585-P588): CH6 the same person comes up twice the same day: 0;
//       CH7 the same person chats again within charla_dias_misma_persona days: 0 (not the evening, P958);
//       CH8 chats of her own house <= 50 % while the chats have no topics (P611; 40 % with M2); CH9 cuts by a chat of her house: 0;
//       CH10 the same chat phrase on two days in a row: 0.
//   «Quédate hoy conmigo» (P590): CU1 asked to her ill or in bed: 0; CU2 out of the dawn: 0.
//   R2 floor 1.5 while the chats have no topics (P587).
//   With --texto, the text front-end (P589, P591), a day pattern of seguir,
//       esperar noche, dormir by day and hasta-que-acabe: CH11 cuts by a chat
//       while waiting or sleeping: 0; PA1 a task left that was never shown as
//       expected: 0. VM1 and VM2 (P1191): 20 seeds × 3 years of «seguir»
//       only, no command that moves nothing twice in a row, every end of a life
//       told when it happens, and the relay from the first circle of §5.8
//       (children of 12 or more, her house, her blood) with people. D7 and D8b
//       (P1640): the deaths of her own told when known, and «sin nadie de los
//       tuyos» never with her house or a child in her charge (d7_pass);
//       with --duelo, D7 and D8b alone (50 seeds × 3 years).
//   QC7 (ADR 0063 §18.3, P806), the text in Una vida with the conflicts on (as
//       the game): every conflict event of the led person's house (52, 54, 68)
//       that has a line in the parte is told that night: 100 %; the cuts by a
//       conflict (a fight of her house, her house set aside) <= 3 a year.
//   With --vecinos (ADR 0063 §20.8, §20.13), Una vida with the neighbours and
//       the conflicts, led by a man of 25-45 who hunts most: UV1 nobody comes
//       up to her nor talks to her in a slot of perseguir or vigilar_noche: 0;
//       P1100 (P1183): PV1, the same games with an 802 and an 803 for every
//       theft's party: applied always when she leads it, kNotInMode always when
//       someone else does; PV2 nights a year she leads a party (shown); PV3 the
//       hash of the games without those orders (shown, to compare with main:
//       without orders P1100 changes nothing).
// Usage: galsim_life_criteria [--semillas N] [--anios N] [--comprobar] [--ayuda] [--texto] [--vecinos] [--datos DIR]
// Exit code 1 with --comprobar if a criterion fails.

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <memory>
#include <span>
#include <sstream>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "galsim/calendar.hpp"
#include "galsim/conflicts.hpp"
#include "galsim/demography.hpp"
#include "galsim/event_kinds.hpp"
#include "galsim/kinship.hpp"
#include "galsim/life.hpp"
#include "galsim/naming.hpp"
#include "galsim/needs.hpp"
#include "galsim/orders.hpp"
#include "galsim/scenario.hpp"
#include "galsim/skills.hpp"
#include "galsim/agenda.hpp"
#include "galsim/weather.hpp"
#include "text_game.hpp"

#ifndef GALSIM_DATA_DIR
#error "GALSIM_DATA_DIR must point to the repository's data/ folder"
#endif

namespace {

using namespace galsim;

// Reads, just before the needs, the led person's levels at the start of each slot.
class Watch final : public SystemObserver {
public:
    Watch(const World& world, const NeedsSystem& needs, std::size_t index, DayStart& start)
        : world_(world), needs_(needs), index_(index), start_(start) {}
    PersonId led = kNobody;
    void before(std::size_t index) override {
        if (index != index_ || led == kNobody || needs_.person(led) == nullptr) return;
        for (std::size_t s = 0; s < agenda_code::kSlots; ++s) start_.levels[s] = needs_.level_at(world_, led, s);
        start_.exposure = needs_.exposure(world_, led);
    }
    void after(std::size_t /*index*/) override {}

private:
    const World& world_;
    const NeedsSystem& needs_;
    std::size_t index_;
    DayStart& start_;
};

}  // namespace
namespace galsim {
// E3c (economia.md §17.9, E-M27): --trueque plays Una vida with the barter on, as galsim_texto
// (off by default: the other criteria keep their before); read by talk_criteria too.
bool g_life_trade = false;
int talk_criteria(int seeds, int years, const std::string& data_dir, bool check, bool rhythm, bool visitors, bool played,
                  bool m2b_long);
int rhythm_criteria(int seeds, int years, const std::string& data_dir, bool check);  // --ritmo: CT-R1, CT-R2 (calidad-0082 §17.11)
}
namespace {

// D7 and D8b (P1640): Una vida played with «seguir» only (as VM1), each view read as it
// is written. D7: a death of her house (the house of the dead, house_at_death, was hers)
// or of her first degree in her castro is told that same day, at dawn or in a slot (never
// only at night); of her first degree in another castro (P1628), that night, never by day
// nor cutting; and none of them untold. D8b: «sin nadie de los tuyos» with someone of her
// house in the same slot and place (at home, the same house_at) or a child in her charge.
struct D7Count {
    std::int64_t near = 0, near_day = 0, near_night_only = 0, near_untold = 0, near_hunger = 0, near_hunger_day = 0;
    std::int64_t far = 0, far_night = 0, far_by_day = 0, far_cut = 0, far_untold = 0;
    std::int64_t alone = 0, alone_house = 0, alone_child = 0, missed_views = 0, days = 0;
};

// Whether an environment variable is set (std::getenv is C4996 on MSVC: _dupenv_s there).
bool env_set(const char* name) {
#ifdef _MSC_VER
    char* value = nullptr;
    std::size_t length = 0;
    const bool set = _dupenv_s(&value, &length, name) == 0 && value != nullptr;
    std::free(value);
    return set;
#else
    return std::getenv(name) != nullptr;
#endif
}

// DUELO_DETALLE=1 prints the cases of D7 and D8b.
bool mourning_detail() { return env_set("DUELO_DETALLE"); }

bool death_words(std::string_view line) {
    for (const std::string_view w : {"ha muerto", "Muere ", "murió", "ya no despertó", "no salió del parto", "no pasó la noche",
                                     "Ha muerto", "Ha venido alguien de"}) {
        if (line.find(w) != std::string_view::npos) return true;
    }
    return false;
}

// A line of `text` telling the death of `name` (or «tu pequeño/a» for a small child of hers).
bool tells_death(std::string_view text, const std::string& name, bool little) {
    std::size_t at = 0;
    while (at < text.size()) {
        const std::size_t eol = std::min(text.find('\n', at), text.size());
        const std::string_view line = text.substr(at, eol - at);
        const bool who = (!name.empty() && line.find(name) != std::string_view::npos) ||
                         (little && (line.find("tu pequeñ") != std::string_view::npos || line.find("Tu pequeñ") != std::string_view::npos));
        if (who && death_words(line)) return true;
        at = eol + 1;
    }
    return false;
}

D7Count d7_pass(int seeds, int years, const std::string& data_dir, bool played) {
    D7Count n;
    for (int seed = 1; seed <= seeds; ++seed) {
        text::GameOptions o;
        o.seed = static_cast<std::uint64_t>(seed);
        o.data_dir = data_dir;
        o.founding.mode = play_mode::kLife;
        o.founding.neighbours = played;
        std::string error;
        std::unique_ptr<text::TextGame> game = text::TextGame::create(o, error);
        if (game == nullptr) {
            std::fprintf(stderr, "%s\n", error.c_str());
            return n;
        }
        std::ostringstream out;
        game->intro(out);
        (void)game->execute("elegir 1", out);
        const std::int64_t start = game->world().days_elapsed();
        std::string day_text;          // the slots of the day being lived
        std::vector<std::string> cuts;  // the cut words of its slots
        std::int64_t day_of_text = -1;
        PersonId day_led = kNobody;
        PersonId house_before = kNobody;  // her house in the plan of the day before
        std::int64_t house_day = -1;
        std::int32_t still = 0;
        while (game->world().days_elapsed() < start + years * kDaysPerYear) {
            if (game->led() == kNobody) {
                out.str({});
                (void)game->execute("elegir 1", out);
                if (game->led() == kNobody) break;
            }
            const std::uint64_t views = game->views();
            const std::int64_t before_day = game->world().days_elapsed();
            const std::size_t before_slot = game->living_slot();
            const PersonId before_led = game->led();
            out.str({});
            (void)game->execute(game->living_slot() < agenda_code::kSlots ? "seguir" : "dormir", out);
            const bool moved = game->world().days_elapsed() != before_day || game->living_slot() != before_slot || game->led() != before_led;
            still = moved ? 0 : still + 1;
            if (still >= 2) break;
            if (game->views() == views) continue;
            n.missed_views += static_cast<std::int64_t>(game->views() - views - 1);
            const text::TextGame::ViewText& v = game->last_view();
            const World* copy = game->life_copy();
            const AgendaSystem* agenda = game->life_systems().agenda;
            if (copy == nullptr || agenda == nullptr || copy->days_elapsed() != v.day || game->led() == kNobody) continue;
            const PersonId led = game->led();
            if (v.day != day_of_text || led != day_led) {
                day_text.clear();
                cuts.clear();
                day_of_text = v.day;
                day_led = led;
            }
            const std::span<const Person> all = copy->people().all();
            if (v.slot < agenda_code::kSlots) {
                day_text += v.text;
                if (v.cut) cuts.push_back(v.cut_words);
                // D8b
                if (v.text.find("sin nadie de los tuyos") == std::string::npos) continue;
                ++n.alone;
                const SlotPlan* mine = agenda->plan(led, v.slot);
                const PersonId house = agenda->household_of(led);
                bool with_house = false;
                bool with_child = false;
                for (const PersonId id : copy->people().living()) {
                    if (id == led) continue;
                    with_child = with_child || agenda->minder_of(id, v.slot) == led;
                    const SlotPlan* theirs = agenda->plan(id, v.slot);
                    if (mine == nullptr || theirs == nullptr || house == kNobody || agenda->household_of(id) != house || theirs->place != mine->place) continue;
                    with_house = with_house || mine->place != agenda_code::kHome || agenda->house_at(id, v.slot) == agenda->house_at(led, v.slot);
                }
                n.alone_house += with_house ? 1 : 0;
                n.alone_child += with_child ? 1 : 0;
                if ((with_house || with_child) && mourning_detail()) {
                    std::printf("    D8b semilla %d día %lld franja %zu: %s\n", seed, static_cast<long long>(v.day), v.slot,
                                with_house ? "alguien de su casa" : "una criatura a su cargo");
                }
                continue;
            }
            // The night of day v.day: its deaths.
            ++n.days;
            const Person& me = all[led - 1];
            const DemographySystem* demography = game->life_systems().demography;
            const NamingSystem* naming = game->life_systems().naming;
            for (const Event& e : copy->events().between(v.day, v.day)) {
                if (e.kind != event_kind::kDeath || e.subject == led || e.subject < 1 || e.subject > all.size()) continue;
                const auto dead = static_cast<PersonId>(e.subject);
                const Person& d = all[dead - 1];
                const bool first = me.mother == dead || me.father == dead || d.mother == led || d.father == led ||
                                   (d.mother != kNobody && d.mother == me.mother) || (d.father != kNobody && d.father == me.father) ||
                                   (demography != nullptr && demography->partner_of(led) == dead);
                const bool ours = house_day == v.day - 1 && house_before != kNobody && agenda->house_at_death(dead) == house_before;
                const bool same_castro = d.home == me.home;
                if (!(ours || first)) continue;
                const PersonalName* pn = naming != nullptr ? naming->name_of(dead) : nullptr;
                const std::string name = pn != nullptr ? pn->name : std::string();
                const bool little = (d.mother == led || d.father == led) && People::age_years(d, d.death_day) < 7;
                const bool by_day = tells_death(day_text, name, little);
                bool cut = false;
                for (const std::string& c : cuts) cut = cut || tells_death(c, name, little);
                const bool at_night = tells_death(v.text, name, little);
                const char* fail = nullptr;
                if (same_castro) {
                    ++n.near;
                    const bool hunger = e.value == death_cause::kHunger;
                    n.near_hunger += hunger ? 1 : 0;
                    n.near_hunger_day += hunger && (by_day || cut) ? 1 : 0;
                    if (by_day || cut) {
                        ++n.near_day;
                    } else if (at_night) {
                        ++n.near_night_only;
                        fail = "solo de noche";
                    } else {
                        ++n.near_untold;
                        fail = "sin línea";
                    }
                } else {
                    ++n.far;
                    n.far_night += at_night ? 1 : 0;
                    n.far_by_day += by_day ? 1 : 0;
                    n.far_cut += cut ? 1 : 0;
                    n.far_untold += !at_night && !by_day && !cut ? 1 : 0;
                    if (!at_night || by_day || cut) fail = !at_night && !by_day && !cut ? "sin línea" : by_day ? "de día" : cut ? "cortando" : "no de noche";
                }
                if (fail != nullptr && mourning_detail()) {
                    std::printf("    D7 semilla %d día %lld: %s (%u, causa %lld, %s): %s\n", seed, static_cast<long long>(v.day), name.c_str(), dead,
                                static_cast<long long>(e.value), same_castro ? (ours ? "su casa" : "primer grado") : "otro castro", fail);
                }
            }
            house_before = agenda->household_of(led);
            house_day = v.day;
        }
    }
    return n;
}

bool report_d7(const D7Count& d7, int seeds, int years) {
    const bool d7_ok = d7.near_night_only == 0 && d7.near_untold == 0 && d7.far_by_day == 0 && d7.far_cut == 0 && d7.far_untold == 0 &&
                       d7.far_night == d7.far;
    std::printf("D7 (P1640, solo «seguir», %d × %d años, %lld noches): de su casa o de primer grado de su castro %lld, "
                "el mismo día %lld (100 %%), solo de noche %lld, sin línea %lld (de hambre %lld, de día %lld); "
                "de primer grado de otro castro %lld, esa noche %lld (100 %%), de día %lld, cortando %lld, sin línea %lld %s%s\n",
                seeds, years, static_cast<long long>(d7.days), static_cast<long long>(d7.near), static_cast<long long>(d7.near_day),
                static_cast<long long>(d7.near_night_only), static_cast<long long>(d7.near_untold), static_cast<long long>(d7.near_hunger),
                static_cast<long long>(d7.near_hunger_day), static_cast<long long>(d7.far), static_cast<long long>(d7.far_night),
                static_cast<long long>(d7.far_by_day), static_cast<long long>(d7.far_cut), static_cast<long long>(d7.far_untold),
                d7_ok ? "CUMPLE" : "NO CUMPLE", d7.near + d7.far < 20 ? " · AVISO: muestra corta (< 20 muertes; --duelo, 50 × 3)" : "");
    const bool d8b_ok = d7.alone_house == 0 && d7.alone_child == 0;
    const std::string missed = d7.missed_views > 0 ? " · vistas sin leer " + std::to_string(d7.missed_views) : std::string();
    std::printf("D8b «sin nadie de los tuyos» %lld veces: con alguien de su casa en la franja y el lugar %lld, con una criatura a su cargo %lld (0)%s %s\n",
                static_cast<long long>(d7.alone), static_cast<long long>(d7.alone_house), static_cast<long long>(d7.alone_child), missed.c_str(),
                d8b_ok ? "CUMPLE" : "NO CUMPLE");
    return d7_ok && d8b_ok;
}

void lead_someone(World& world, const LifeSystem& life) {
    for (const PersonId id : world.people().living()) {
        if (!life.can_lead(world, id)) continue;
        OrderRequest r;
        r.day = world.days_elapsed() + 1;
        r.kind = order_kind::kPersonLead;
        r.target = id;
        (void)world.submit_order(r);
        return;
    }
}

// UV1 (ADR 0063 §20.8, P1099): Una vida with the neighbours, the person led a
// man of 25-45 with the most hunting (often in the parties). Nobody comes up
// to her (event 32) nor speaks to her (33) in a slot where her plan is
// perseguir or vigilar_noche.
// P1100 (P1183): `orders` gives an 802 and an 803 for the party of every
// theft (PV1, counted in `pv`); without them, the nights she leads (PV2) and
// the hash of the games (PV3).
struct Pv {
    std::int64_t lead_nights = 0;      // PV2
    std::int64_t thefts = 0;           // nights with a party that can go
    std::int64_t lead_sent = 0;        // PV1: orders of hers when she leads
    std::int64_t lead_applied = 0;
    std::int64_t other_sent = 0;       // PV1: when someone else leads
    std::int64_t other_not_mode = 0;
    std::uint64_t hash = 0;            // PV3
};

int run_uv1_pass(int seeds, int years, const std::string& data_dir, bool orders, Pv& pv, std::int64_t& busy_slots,
                 std::int64_t& bad, std::int64_t& approaches) {
    for (int seed = 1; seed <= seeds; ++seed) {
        FoundingOptions o;
        o.mode = play_mode::kLife;
        o.neighbours = true;
        o.conflicts = true;
        FoundingSetup setup = create_founding(static_cast<std::uint64_t>(seed), from_bce(300), data_dir, o);
        if (!setup || setup.life == nullptr || setup.agenda == nullptr || setup.skills == nullptr) {
            std::fprintf(stderr, "semilla %d: %s\n", seed, setup.error.c_str());
            return 1;
        }
        World& world = *setup.world;
        PersonId led = kNobody;
        for (const PersonId id : world.people().living()) {
            const Person& p = world.people().all()[id - 1];
            const std::int64_t age = People::age_years(p, world.days_elapsed());
            if (p.home != setup.founded || p.sex != Sex::Male || age < 25 || age > 45 || !setup.life->can_lead(world, id)) continue;
            if (led == kNobody || setup.skills->level(id, skill_code::kHunting) > setup.skills->level(led, skill_code::kHunting)) led = id;
        }
        if (led == kNobody) continue;
        OrderRequest r;
        r.day = world.days_elapsed() + 1;
        r.kind = order_kind::kPersonLead;
        r.target = led;
        (void)world.submit_order(r);
        const AgendaData& ad = setup.agenda->data();
        const Activity* chase = ad.find_activity("perseguir");
        const Activity* watch = ad.find_activity("vigilar_noche");
        const auto code = [&](const Activity* a) { return a != nullptr ? static_cast<std::uint8_t>(a - ad.activities.data()) : agenda_code::kNone; };
        const std::uint8_t c_chase = code(chase);
        const std::uint8_t c_watch = code(watch);
        std::vector<std::pair<OrderId, bool>> sent;  // PV1: the orders of yesterday and whether she led
        for (std::int64_t d = 0; d < std::int64_t{years} * 365; ++d) {
            world.step_days(1);
            for (const auto& [id, leads] : sent) {
                std::uint32_t answer = 0xFFFF;
                for (const Event& e : world.events().between(world.days_elapsed(), world.days_elapsed())) {
                    if (e.subject != id) continue;
                    if (e.kind == event_kind::kOrderApplied) answer = order_reason::kNone;
                    if (e.kind == event_kind::kOrderRejected) answer = event_kind::order_reason_of(e.value);
                }
                (leads ? pv.lead_sent : pv.other_sent) += 1;
                pv.lead_applied += leads && answer == order_reason::kNone ? 1 : 0;
                pv.other_not_mode += !leads && answer == order_reason::kNotInMode ? 1 : 0;
            }
            sent.clear();
            const PersonId me = setup.life->led();
            if (me == kNobody || world.people().all()[me - 1].is_dead()) break;
            if (setup.conflicts != nullptr) {
                for (const Chase& c : setup.conflicts->chases()) {
                    if (c.theft_day != world.days_elapsed() || !c.can) continue;
                    ++pv.thefts;
                    pv.lead_nights += c.leader == me ? 1 : 0;
                    if (!orders) continue;
                    OrderRequest q;
                    q.day = world.days_elapsed() + 1;
                    q.kind = order_kind::kChase;
                    q.target = c.house;
                    q.params[0] = c.mode == chase_code::kLeave ? chase_code::kNow : c.mode;
                    q.params[1] = c.mode == chase_code::kGather ? c.gather : 0;
                    const OrderId go = world.submit_order(q);
                    q.kind = order_kind::kEncounter;
                    q.params = {chase_code::kFight, 0, 0, 0};
                    const OrderId meet = world.submit_order(q);
                    if (go != kNoOrder) sent.emplace_back(go, c.leader == me);
                    if (meet != kNoOrder) sent.emplace_back(meet, c.leader == me);
                }
            }
            std::array<bool, agenda_code::kSlots> busy{};
            for (std::size_t sl = 0; sl < agenda_code::kSlots; ++sl) {
                const SlotPlan* plan = setup.agenda->plan(me, sl);
                busy[sl] = plan != nullptr && plan->activity != agenda_code::kNone && (plan->activity == c_chase || plan->activity == c_watch);
                busy_slots += busy[sl] ? 1 : 0;
            }
            for (const Event& e : world.events().between(world.days_elapsed(), world.days_elapsed())) {
                std::size_t slot = agenda_code::kSlots;
                if (e.kind == event_kind::kApproach && e.object == me) slot = approach_code::slot_of(e.value);
                if (e.kind == event_kind::kTalk && e.subject != me) slot = talk_slot_of(e.value);
                if (slot >= agenda_code::kSlots) continue;
                ++approaches;
                bad += busy[slot] ? 1 : 0;
            }
        }
        pv.hash = hash_mix(hash_mix(pv.hash, static_cast<std::uint64_t>(seed)), world.state_hash());
    }
    return 0;
}

int run_uv1(int seeds, int years, const std::string& data_dir, bool check) {
    std::int64_t busy_slots = 0;
    std::int64_t bad = 0;
    std::int64_t approaches = 0;
    Pv plain;
    if (run_uv1_pass(seeds, years, data_dir, false, plain, busy_slots, bad, approaches) != 0) return 1;
    std::int64_t busy2 = 0;
    std::int64_t bad2 = 0;
    std::int64_t approaches2 = 0;
    Pv ordered;
    if (run_uv1_pass(seeds, years, data_dir, true, ordered, busy2, bad2, approaches2) != 0) return 1;
    std::printf("UV1 (Una vida con vecinos, %d partidas de %d años, un hombre de 25-45 de los que más cazan): %lld franjas de "
                "perseguir o vigilar; %lld acercamientos o charlas en ellas (0) de %lld\n",
                seeds, years, static_cast<long long>(busy_slots), static_cast<long long>(bad), static_cast<long long>(approaches));
    const bool ok = bad == 0 && busy_slots > 0;
    if (check) std::printf("UV1 nadie se acerca en la persecución ni en la vigía: %s\n", ok ? "cumple" : "NO CUMPLE");
    std::printf("PV1 (P1100, las mismas partidas con una 802 y una 803 por robo): encabeza ella, %lld de %lld aplicadas; "
                "encabeza otro, %lld de %lld con kNotInMode\n",
                static_cast<long long>(ordered.lead_applied), static_cast<long long>(ordered.lead_sent),
                static_cast<long long>(ordered.other_not_mode), static_cast<long long>(ordered.other_sent));
    const bool pv1 = ordered.lead_sent > 0 && ordered.other_sent > 0 && ordered.lead_applied == ordered.lead_sent &&
                     ordered.other_not_mode == ordered.other_sent;
    if (check) std::printf("PV1 la 802 y la 803 solo de quien encabeza: %s\n", pv1 ? "cumple" : "NO CUMPLE");
    std::printf("PV2 (sin juzgar) noches con robo que perseguir: %lld; las encabeza ella %lld (%.2f al año por partida)\n",
                static_cast<long long>(plain.thefts), static_cast<long long>(plain.lead_nights),
                static_cast<double>(plain.lead_nights) / (static_cast<double>(seeds) * years));
    std::printf("PV3 (sin juzgar) huella de las partidas sin esas órdenes: %016llx (debe ser la de main: sin órdenes P1100 no cambia nada)\n",
                static_cast<unsigned long long>(plain.hash));
    return check && !(ok && pv1) ? 1 : 0;
}

}  // namespace

int main(int argc, char** argv) {
    int seeds = 20;
    int years = 2;
    bool check = false;
    bool help = false;
    bool text = false;
    bool talk = false;
    bool rhythm = true;
    bool visitors = true;
    bool neighbours = false;  // --vecinos: UV1 (ADR 0063 §20.8)
    // P1162 (§13.5 paso 0): Una vida as galsim_texto plays it (neighbours, conflicts, mountain and
    // larder on; never the command); --sin-mundo, as before (all of them off).
    bool played = true;
    bool m2b_long = false;
    bool common_rhythm = false;  // --ritmo: CT-R1 and CT-R2 (QA 4, calidad-0082 §17.11)
    bool mourning = false;       // --duelo: D7 and D8b only (P1640), 50 × 3 unless said otherwise
    bool seeds_given = false, years_given = false;
    std::string data_dir = GALSIM_DATA_DIR;
    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], "--comprobar") == 0) {
            check = true;
        } else if (std::strcmp(argv[i], "--ayuda") == 0) {
            help = true;
        } else if (std::strcmp(argv[i], "--texto") == 0) {
            text = true;
        } else if (std::strcmp(argv[i], "--charla") == 0) {
            talk = true;
        } else if (std::strcmp(argv[i], "--m2b-largo") == 0) {
            talk = true;  // CB1 with the rare templates (P1161): 20 × 6 unless said otherwise
            m2b_long = true;
        } else if (std::strcmp(argv[i], "--vecinos") == 0) {
            neighbours = true;
        } else if (std::strcmp(argv[i], "--ritmo") == 0) {
            common_rhythm = true;
        } else if (std::strcmp(argv[i], "--duelo") == 0) {
            mourning = true;
        } else if (std::strcmp(argv[i], "--sin-ritmo") == 0) {
            rhythm = false;  // --charla without P948 and P949 (the before of §12.9)
        } else if (std::strcmp(argv[i], "--sin-mundo") == 0) {
            played = false;  // Una vida without neighbours, conflicts, mountain nor larder (the before of P1162)
        } else if (std::strcmp(argv[i], "--trueque") == 0) {
            galsim::g_life_trade = true;  // E3c: the barter on, as galsim_texto (E-M27)
        } else if (std::strcmp(argv[i], "--sin-visitas") == 0) {
            visitors = false;  // --charla without P1175 (the before of VV3)
        } else if (std::strcmp(argv[i], "--semillas") == 0 && i + 1 < argc) {
            seeds = std::atoi(argv[++i]);
            seeds_given = true;
        } else if (std::strcmp(argv[i], "--anios") == 0 && i + 1 < argc) {
            years = std::atoi(argv[++i]);
            years_given = true;
        } else if (std::strcmp(argv[i], "--datos") == 0 && i + 1 < argc) {
            data_dir = argv[++i];
        } else {
            std::fprintf(stderr, "Uso: galsim_life_criteria [--semillas N] [--anios N] [--comprobar] [--ayuda] [--texto] [--charla [--sin-ritmo] [--sin-visitas]] [--m2b-largo] [--sin-mundo] [--vecinos] [--ritmo] [--duelo] [--trueque] [--datos DIR]\n");
            return 2;
        }
    }
    if (seeds < 1 || years < 1) return 2;
    if (m2b_long) {
        if (!seeds_given) seeds = 20;
        if (!years_given) years = 6;
    }
    if (common_rhythm) return galsim::rhythm_criteria(seeds, years_given ? years : 3, data_dir, check);
    if (talk) return galsim::talk_criteria(seeds, years, data_dir, check, rhythm, visitors, played, m2b_long);  // M2 (conversacion.md §12.5)
    if (neighbours) return run_uv1(seeds, years, data_dir, check);
    if (mourning) {
        const int n = seeds_given ? seeds : 50;
        const int y = years_given ? years : 3;
        const bool ok = report_d7(d7_pass(n, y, data_dir, played), n, y);
        return check && !ok ? 1 : 0;
    }

    // ---- R1: El común.
    std::int64_t cut_days = 0;
    std::array<std::int64_t, 32> by_kind{};
    double r1_min = 1e9;
    double r1_max = 0;
    // P1217: El común as galsim_texto plays it (neighbours, conflicts, mountain, larder and the
    // command); --sin-mundo, as before. With the world, the night of a theft with a party to
    // prepare also stops the text (W15, theft_stop): counted as kind 0 here.
    FoundingOptions common;
    if (played) {
        common.neighbours = true;
        common.conflicts = true;
        common.mountain = true;
        common.larder = true;
        common.prestige = true;
    }
    for (int seed = 1; seed <= seeds; ++seed) {
        FoundingSetup s = create_founding(static_cast<std::uint64_t>(seed), from_bce(300), data_dir, common);
        if (!s) {
            std::fprintf(stderr, "%s\n", s.error.c_str());
            return 1;
        }
        std::int64_t mine = 0;
        for (std::int64_t d = 0; d < years * kDaysPerYear; ++d) {
            s.world->step_days(1);
            const std::vector<TimeCut> cuts = s.life->common_cuts(*s.world, s.founded);
            bool theft = false;
            if (s.conflicts != nullptr) {
                for (const Chase& c : s.conflicts->chases()) theft = theft || c.theft_day == s.world->days_elapsed();
            }
            mine += cuts.empty() && !theft ? 0 : 1;
            for (const TimeCut& c : cuts) ++by_kind[c.kind];
            by_kind[0] += theft ? 1 : 0;
        }
        cut_days += mine;
        const double per_year = static_cast<double>(mine) / years;
        r1_min = per_year < r1_min ? per_year : r1_min;
        r1_max = per_year > r1_max ? per_year : r1_max;
    }
    const double r1 = static_cast<double>(cut_days) / (static_cast<double>(seeds) * years);
    std::printf("R1  El común%s, días con corte por año: media %.1f (de %.1f a %.1f; objetivo 8-20) %s\n", played ? " con el mundo (P1217)" : " sin el mundo",
                r1, r1_min, r1_max, r1 >= 8 && r1 <= 20 ? "CUMPLE" : "FUERA DE RANGO (desglose abajo, a Roi)");
    std::printf("    muertes %lld · males de pecho %lld · vísperas de asamblea %lld · casas en escasez que no llegan a la siega %lld (P1536)"
                " · sin simiente %lld (P1538) · robos con partida %lld · fuego que se escapa %lld · vísperas de quema %lld (en %d partidas de %d años)\n",
                static_cast<long long>(by_kind[cut_code::kDeath]), static_cast<long long>(by_kind[cut_code::kChestIll]),
                static_cast<long long>(by_kind[cut_code::kAssemblyEve]), static_cast<long long>(by_kind[cut_code::kFoodLow]),
                static_cast<long long>(by_kind[cut_code::kSeedLow]),
                static_cast<long long>(by_kind[0]), static_cast<long long>(by_kind[cut_code::kFireEscape]),
                static_cast<long long>(by_kind[cut_code::kBurnEve]), seeds, years);

    // ---- R2: Una vida, the led person following her house.
    std::int64_t days = 0;
    std::int64_t things = 0;
    std::int64_t cut_count = 0;
    std::int64_t passing = 0;
    std::int64_t approaches = 0;
    std::int64_t quiet_days = 0;
    std::int64_t max_day = 0;
    std::array<std::int64_t, 32> kinds{};
    std::array<std::int64_t, approach_code::kMotives> motives{};
    // P546 and P547.
    std::int64_t helps = 0;
    double ay1_min = 1e9;
    double ay1_max = 0;
    std::int64_t ay2 = 0;
    std::int64_t ay3 = 0;
    std::int64_t ay4 = 0;
    std::int64_t ay5 = 0;
    std::int64_t ay6 = 0;
    std::int64_t ay6_years = 0;
    double ay6_top = 0;
    std::int64_t ce1 = 0;
    std::int64_t hows_expecting = 0;
    std::int64_t ce2 = 0;
    std::int64_t ce3 = 0;
    std::int64_t hows = 0;
    std::int64_t hows_cut = 0;
    std::array<std::int64_t, 4> how_kinds{};
    int same_days = 0;
    int max_week = 0;
    // P585-P590.
    std::int64_t ch6 = 0;
    std::int64_t ch7 = 0;
    std::int64_t chats = 0;
    std::int64_t house_chats = 0;
    std::int64_t ch9 = 0;
    std::int64_t ch10 = 0;
    std::int64_t cares = 0;
    std::int64_t cu1 = 0;
    std::int64_t cu2 = 0;
    std::int64_t soaked_helps = 0;
    // E-M21 (economia.md §16.8, P1258): the requests of kin houses to hers (E2d, approach kLend), by year.
    std::vector<std::int64_t> lend_years;
    std::int64_t lend_year = 0;
    std::int64_t lend_asked = 0;  // days the food took her house's answer (shown or not)
    std::int64_t lend_shown = 0;
    std::int64_t lend_decides = 0;
    // E-M27 (economia.md §17.9): the trades of the week offered to her house (E3c, approach kTrade), by year.
    std::vector<std::int64_t> trade_years;
    std::int64_t trade_year = 0;
    std::int64_t trade_decides = 0;
    std::int64_t trade_done = 0;
    int chat_days = 3;
    FoundingOptions options;
    options.mode = play_mode::kLife;
    if (played) {
        options.neighbours = true;
        options.conflicts = true;
        options.mountain = true;
        options.larder = true;
    }
    options.trade = galsim::g_life_trade;  // E3c (E-M27)
    for (int seed = 1; seed <= seeds; ++seed) {
        FoundingSetup s = create_founding(static_cast<std::uint64_t>(seed), from_bce(300), data_dir, options);
        if (!s) {
            std::fprintf(stderr, "%s\n", s.error.c_str());
            return 1;
        }
        World& w = *s.world;
        std::size_t needs_index = w.system_count();
        for (std::size_t i = 0; i < w.system_count(); ++i) {
            if (w.system_name(i) == "needs") needs_index = i;
        }
        DayStart start;
        Watch watch(w, *s.needs, needs_index, start);
        w.set_observer(&watch);
        lead_someone(w, *s.life);
        const LifeParams& lp = s.life->data().params;
        same_days = lp.help_same_person_days;
        max_week = lp.help_max_week;
        const Fixed very = s.needs->data().params.level_very;
        struct Asked {
            std::int64_t day;
            PersonId who;
            PersonId led;
        };
        std::vector<Asked> asked;  // this game's requests for a hand
        chat_days = lp.chat_same_person_days;
        std::map<std::pair<PersonId, PersonId>, std::int64_t> last_chat;  // (led, who) -> day
        std::vector<std::uint8_t> phrases_yesterday;
        std::int64_t phrases_day = -1;
        PersonId phrases_led = kNobody;
        std::int64_t last_how_day = -1000;
        std::uint8_t last_how = 0;
        PersonId last_how_led = kNobody;
        std::int64_t seed_helps = 0;
        std::int64_t seed_days = 0;
        std::vector<std::int64_t> by_activity;
        std::int64_t year_end = w.days_elapsed() + kDaysPerYear;
        const auto close_year = [&]() {
            std::int64_t total = 0;
            std::int64_t top = 0;
            for (const std::int64_t n : by_activity) {
                total += n;
                top = n > top ? n : top;
            }
            if (total > 0) {
                ++ay6_years;
                const double share = static_cast<double>(top) / static_cast<double>(total);
                ay6_top = share > ay6_top ? share : ay6_top;
                ay6 += share > 0.6 ? 1 : 0;
            }
            by_activity.assign(by_activity.size(), 0);
        };
        by_activity.assign(s.agenda->data().activities.size(), 0);
        for (std::int64_t d = 0; d < years * kDaysPerYear; ++d) {
            const PersonId led = s.life->led() != kNobody ? s.life->led() : w.orders().all().back().target;
            watch.led = led;
            start = DayStart{};
            start.hunger_days = s.food->hunger_of(led);
            const NeedsSystem::PersonNeeds* n = s.needs->person(led);
            start.health = n != nullptr ? n->health : needs_code::kHealthy;
            const PersonId house = s.agenda->household_of(led);
            for (const PersonId id : w.people().living()) {
                if (id != led && house != kNobody && s.agenda->household_of(id) == house) start.housemates.push_back(id);
            }
            const bool in_bed_at_dawn = s.needs->bedridden(led);
            w.step_days(1);
            if (s.life->led() == kNobody) {  // she died or left: someone else (P439)
                lead_someone(w, *s.life);
                continue;
            }
            const std::vector<TimeCut> cuts = s.life->life_cuts(w, start);
            ++days;
            ++seed_days;
            const std::int64_t today = w.days_elapsed();
            if (today >= year_end) {
                close_year();
                year_end += kDaysPerYear;
                lend_years.push_back(lend_year);  // E-M21: whole years only
                trade_years.push_back(trade_year);  // E-M27: whole years only
                trade_year = 0;
                if (lend_year > 6) std::printf("    (E-M21: semilla %d, %lld peticiones en un año)\n", seed, static_cast<long long>(lend_year));
                lend_year = 0;
            }
            if (const FoodSystem::LifeAsk* ask = s.food->life_ask(today); ask != nullptr) {
                ++lend_asked;
                lend_decides += ask->decides ? 1 : 0;
            }
            // Her state for P546 and P547, from the day start and the event log.
            const bool ill = start.health == needs_code::kFever || start.health == needs_code::kChest;
            bool recent = false;
            for (const Event& e : w.events().between(today - lp.recent_ill_days, today - 1)) {
                recent = recent || (e.kind == event_kind::kCatarro && e.subject == led);
            }
            std::int64_t health_cuts = 0;
            bool body = false;
            for (const TimeCut& c : cuts) {
                if (c.kind == cut_code::kBody &&
                    (c.detail == cut_body::kIll || c.detail == cut_body::kVeryTired || c.detail == cut_body::kExhausted)) {
                    body = true;
                }
            }
            health_cuts += body ? 1 : 0;
            std::int64_t said = 0;
            const DayWeather& weather = s.needs->weather_today(w);
            std::vector<PersonId> came;
            std::vector<std::uint8_t> phrases;
            for (const LifeSystem::Approach& a : s.life->today()) {
                // P1049: the thanks of a visit are the visit itself, not someone who comes up to her (CH6, CH7, CH10).
                // P1175: nor the arrival of who comes to her house (CH6, CH7, CH10).
                if (a.motive == approach_code::kChat &&
                    (a.detail == chat_code::kVisitThanks || a.detail == chat_code::kVisitor || a.detail >= chat_code::kRepaid)) {
                    continue;  // E2d: what is given back or forgiven, a company line
                }
                ch6 += std::find(came.begin(), came.end(), a.who) != came.end() ? 1 : 0;
                came.push_back(a.who);
                if (a.motive == approach_code::kChat) {
                    const bool ours = std::find(start.housemates.begin(), start.housemates.end(), a.who) != start.housemates.end();
                    // P926: the company lines (no topic) are not chats for CH8; nor the evening of an
                    // empty day (P949), which is always of her house. P948: the unexpected of her
                    // house cuts on purpose (once a day), so CH9 leaves it out, and the evening too.
                    const LifeSystem::TalkLine* line = nullptr;
                    for (const LifeSystem::TalkLine& l : s.life->talks()) {
                        if (l.slot == a.slot) line = &l;
                    }
                    const bool evening = line != nullptr && line->evening;
                    // P1290: a line that asks for nothing is heard like a company line (not a chat for CH8).
                    const bool silent = line != nullptr && s.life->data().talk && s.life->data().talk->no_answer(line->tmpl, line->text);
                    if (a.detail == chat_code::kTopic && !evening && !silent) {
                        ++chats;
                        house_chats += ours ? 1 : 0;
                    }
                    ch9 += ours && a.cuts && !evening && (line == nullptr || !line->house_cut) ? 1 : 0;
                    // P958: the evening of an empty day does not count in CH7 (her house sleeps with her).
                    if (!evening) {
                        const auto [it, fresh] = last_chat.try_emplace({led, a.who}, today);
                        if (!fresh && today - it->second < lp.chat_same_person_days) ++ch7;
                        it->second = today;
                    }
                    // A chat with a topic (M2) has its own words; CT9 (--charla) measures those.
                    if (a.detail != chat_code::kTopic && led == phrases_led && phrases_day == today - 1 &&
                        std::find(phrases_yesterday.begin(), phrases_yesterday.end(), a.detail) != phrases_yesterday.end()) {
                        ++ch10;
                    }
                    phrases.push_back(a.detail);
                }
                if (a.motive == approach_code::kCareForMe) {
                    ++cares;
                    cu1 += ill || in_bed_at_dawn ? 1 : 0;
                    cu2 += a.slot != 0 ? 1 : 0;
                }
                ++approaches;
                ++motives[a.motive];
                if (a.motive == approach_code::kLend) {
                    ++lend_year;
                    ++lend_shown;
                }
                if (a.motive == approach_code::kTrade) {
                    ++trade_year;
                    const FoodSystem::LifeOffer* offer = s.food->life_offer(today);
                    trade_decides += offer != nullptr && offer->decides ? 1 : 0;
                    trade_done += offer != nullptr && offer->done ? 1 : 0;
                }
                said += a.cuts ? 0 : 1;
                if (a.motive == approach_code::kHowAreYou && a.detail == how_code::kExpecting) {
                    ++hows_expecting;  // P1285: her pregnancy, a motive of its own (out of CE1-CE3)
                } else if (a.motive == approach_code::kHowAreYou) {
                    ++hows;
                    hows_cut += a.cuts ? 1 : 0;
                    ++how_kinds[a.detail < 4 ? a.detail : 0];
                    health_cuts += a.cuts ? 1 : 0;
                    if (!ill && !recent && start.levels[a.slot] >= very) ++ce1;
                    const std::uint8_t now = ill ? how_code::kIll : recent ? how_code::kCatarro : how_code::kWornOut;
                    if (led == last_how_led && today - last_how_day < lp.how_rearm_days && now <= last_how) ++ce3;
                    last_how_day = today;
                    last_how = now;
                    last_how_led = led;
                }
                if (a.motive == approach_code::kHelp) {
                    ++helps;
                    ++seed_helps;
                    const SlotPlan* mine = s.agenda->plan(led, a.slot);
                    const SlotPlan* theirs = s.agenda->plan(a.who, a.slot);
                    if (mine == nullptr || theirs == nullptr || mine->place != theirs->place) ++ay2;
                    std::int64_t week = 1;
                    for (const Asked& q : asked) {
                        if (q.led != led) continue;
                        if (q.who == a.who && today - q.day < lp.help_same_person_days) ++ay3;
                        if (today - q.day < 7) ++week;
                    }
                    if (week > lp.help_max_week) ++ay3;
                    asked.push_back(Asked{today, a.who, led});
                    const auto& list = s.life->data().help_activities;
                    if (theirs == nullptr || theirs->activity != a.detail || a.detail >= list.size() || !list[a.detail]) ++ay4;
                    if (ill || recent || start.levels[a.slot] < very) ++ay5;
                    // Soaked (QA 3 and 4 of Uxía): rained on in the open in the slot and the one before (the morning: and the afternoon expected).
                    const auto wet = [&](std::size_t slot) {
                        const SlotPlan* p = s.agenda->plan(led, slot);
                        return weather.rain[slot] == weather_code::kStorm ||
                               (weather.rain[slot] >= weather_code::kRain && p != nullptr && p->place != agenda_code::kHome);
                    };
                    const auto wet_expected = [&](std::size_t slot) {
                        const SlotPlan* p = s.agenda->expected(led, slot);
                        return weather.rain[slot] == weather_code::kStorm ||
                               (weather.rain[slot] >= weather_code::kRain && p != nullptr && p->place != agenda_code::kHome);
                    };
                    if ((a.slot > 0 && wet(a.slot) && wet(a.slot - 1)) || (a.slot == 0 && weather.rain[0] == weather_code::kStorm && wet_expected(1))) ++soaked_helps;
                    if (a.detail < by_activity.size()) ++by_activity[a.detail];
                }
            }
            phrases_yesterday = phrases;
            phrases_day = today;
            phrases_led = led;
            ce2 += health_cuts > 1 ? 1 : 0;
            const std::int64_t lived = static_cast<std::int64_t>(cuts.size()) + said;
            things += lived;
            cut_count += static_cast<std::int64_t>(cuts.size());
            passing += said;
            quiet_days += lived == 0 ? 1 : 0;
            max_day = lived > max_day ? lived : max_day;
            for (const TimeCut& c : cuts) ++kinds[c.kind];
        }
        w.set_observer(nullptr);
        close_year();
        const double per_month = static_cast<double>(seed_helps) * 30.4 / static_cast<double>(seed_days > 0 ? seed_days : 1);
        ay1_min = per_month < ay1_min ? per_month : ay1_min;
        ay1_max = per_month > ay1_max ? per_month : ay1_max;
    }
    const double r2 = static_cast<double>(things) / static_cast<double>(days);
    const auto per_day = [&](std::int64_t n) { return static_cast<double>(n) / static_cast<double>(days); };
    std::printf("R2  Una vida, cosas que le pasan al día: media %.2f (objetivo 2-6; suelo 1,5 hasta M2b, P587, P928); días sin nada %.1f %%; como mucho %lld en un día\n",
                r2, 100.0 * per_day(quiet_days), static_cast<long long>(max_day));
    std::printf("    gente que se acerca %.2f/día (cuídame %.3f · asamblea %.3f · cómo estás %.3f · comida %.3f · ayuda %.3f · charla %.3f)\n",
                per_day(approaches), per_day(motives[approach_code::kCareForMe]), per_day(motives[approach_code::kAssembly]),
                per_day(motives[approach_code::kHowAreYou]), per_day(motives[approach_code::kFood]),
                per_day(motives[approach_code::kHelp]), per_day(motives[approach_code::kChat]));
    std::printf("    lo propio %.2f/día (cuerpo %.3f · temporal %.3f · su casa %.3f · asamblea %.3f · tarea acabada %.3f)\n",
                per_day(things - kinds[cut_code::kApproach] - passing), per_day(kinds[cut_code::kBody]), per_day(kinds[cut_code::kStorm]),
                per_day(kinds[cut_code::kHouse]), per_day(kinds[cut_code::kAssembly]), per_day(kinds[cut_code::kTaskDone]));
    // E-M21 (§16.8): requests to her house <= 3 a year on average and <= 6 in the worst year (P1258).
    std::int64_t lend_total = 0;
    std::int64_t lend_worst = 0;
    for (const std::int64_t n : lend_years) {
        lend_total += n;
        lend_worst = n > lend_worst ? n : lend_worst;
    }
    const double lend_mean = lend_years.empty() ? 0 : static_cast<double>(lend_total) / static_cast<double>(lend_years.size());
    const bool em21_ok = lend_mean <= 3 && lend_worst <= 6;
    std::printf("E-M21 peticiones de casas parientes a la suya (E2d): media %.2f al año (≤ 3), peor año %lld (≤ 6), en %zu años;"
                " el núcleo le dejó decidir %lld días y llegaron %lld (decide ella %lld) — %s\n",
                lend_mean, static_cast<long long>(lend_worst), lend_years.size(), static_cast<long long>(lend_asked),
                static_cast<long long>(lend_shown), static_cast<long long>(lend_decides), em21_ok ? "CUMPLE" : "NO CUMPLE");
    // E-M27 (§17.9): the trades of the week offered to her house <= 2 a year on average and <= 4 in the worst year.
    bool em27 = true;
    if (galsim::g_life_trade) {
        std::int64_t trade_total = 0;
        std::int64_t trade_worst = 0;
        for (const std::int64_t n : trade_years) {
            trade_total += n;
            trade_worst = n > trade_worst ? n : trade_worst;
        }
        const double trade_mean = trade_years.empty() ? 0 : static_cast<double>(trade_total) / static_cast<double>(trade_years.size());
        const bool em27_ok = trade_mean <= 2 && trade_worst <= 4;
        std::printf("E-M27 tratos de la semana ofrecidos a su casa (E3c, sin respuesta del jugador): media %.2f al año (≤ 2), peor año %lld (≤ 4), en %zu años;"
                    " decide ella %lld, hechos por la regla de quien encabeza %lld — %s\n",
                    trade_mean, static_cast<long long>(trade_worst), trade_years.size(), static_cast<long long>(trade_decides),
                    static_cast<long long>(trade_done), em27_ok ? "CUMPLE" : "NO CUMPLE");
        em27 = em27_ok;
        // P1647: how the offers fall over the years (0, 1, 2, 3, 4 and 5 or more), not judged.
        std::array<std::int64_t, 6> spread{};
        for (const std::int64_t n : trade_years) ++spread[static_cast<std::size_t>(n < 5 ? n : 5)];
        std::printf("E-M27 años por ofertas (P1647, sin juzgar): 0: %lld · 1: %lld · 2: %lld · 3: %lld · 4: %lld · 5 o más: %lld\n",
                    static_cast<long long>(spread[0]), static_cast<long long>(spread[1]), static_cast<long long>(spread[2]),
                    static_cast<long long>(spread[3]), static_cast<long long>(spread[4]), static_cast<long long>(spread[5]));
    }
    const double ch5 = per_day(cut_count);
    std::printf("CH5 Una vida, cortes del tiempo al día: media %.2f (objetivo 0,7-3 hasta M2b, luego 0,8-3; P611, P928, P931); charlas al pasar, sin corte, %.3f/día\n", ch5,
                per_day(passing));
    // R1: with what the core has today (assemblies, deaths, males de pecho) the
    // floor of 8 cannot be reached: the dilemmas (P34) and the cattle raids
    // (M5) are missing. Checked: never more than 20 (do not stop for
    // everything, §7.2); the floor is reported, pending those systems (ADR 0053).
    const bool r1_ok = r1 <= 20;
    const bool r2_ok = r2 >= 1.5 && r2 <= 6;  // P587, P928: 2-6, with 1.5 as the floor until M2b and the monte
    const bool ch5_ok = ch5 >= 0.7 && ch5 <= 3;  // P611, P928; 0.7 until M2b (P931), then 0.8
    std::printf("CE  «¿Cómo estás?» %.3f/día (rendida %lld · catarro %lld · enferma %lld; cortan %lld de %lld)\n", per_day(hows),
                static_cast<long long>(how_kinds[how_code::kWornOut]), static_cast<long long>(how_kinds[how_code::kCatarro]),
                static_cast<long long>(how_kinds[how_code::kIll]), static_cast<long long>(hows_cut), static_cast<long long>(hows));
    std::printf("    CE1 sin motivo %lld · CE2 días con dos cortes por tu salud %lld · CE3 repetido sin empeorar %lld · CE4 = CH5 %.2f\n",
                static_cast<long long>(ce1), static_cast<long long>(ce2), static_cast<long long>(ce3), ch5);
    std::printf("    «¿cómo estás?» por el embarazo (P1285, fuera de CE1-CE3): %lld\n", static_cast<long long>(hows_expecting));
    const bool ce_ok = ce1 == 0 && ce2 == 0 && ce3 == 0 && ch5_ok;
    const double house_share = chats > 0 ? static_cast<double>(house_chats) / static_cast<double>(chats) : 0;
    std::printf("CH6 la misma persona dos veces el mismo día %lld · CH7 la misma charla en %d días %lld\n", static_cast<long long>(ch6),
                chat_days, static_cast<long long>(ch7));
    std::printf("CH8 charlas de su casa %.0f %% de %lld (tope 40 %%, P611; sin las líneas de compañía, P926) · CH9 cortes por charla de su casa %lld · CH10 la misma frase dos días seguidos %lld\n",
                100.0 * house_share, static_cast<long long>(chats), static_cast<long long>(ch9), static_cast<long long>(ch10));
    std::printf("CU1 «quédate conmigo» a quien está enferma o en cama %lld · CU2 fuera del alba %lld (de %lld)\n",
                static_cast<long long>(cu1), static_cast<long long>(cu2), static_cast<long long>(cares));
    const bool ch_ok = ch6 == 0 && ch7 == 0 && house_share <= 0.4 &&  // P611, P928
                        ch9 == 0 && ch10 == 0;
    const bool cu_ok = cu1 == 0 && cu2 == 0;
    bool ay_ok = true;
    if (help) {
        const double ay1 = static_cast<double>(helps) * 30.4 / static_cast<double>(days);
        std::printf("AY1 peticiones de ayuda al mes: media %.1f (de %.1f a %.1f; objetivo 2,8-9 sin temas, P612)\n", ay1, ay1_min, ay1_max);
        std::printf("AY2 de quien no está contigo %lld · AY3 la misma en %d días o más de %d en 7 %lld · AY4 fuera de la lista %lld"
                    " · AY5 a quien está mal %lld (empapada %lld)\n",
                    static_cast<long long>(ay2), same_days, max_week, static_cast<long long>(ay3), static_cast<long long>(ay4),
                    static_cast<long long>(ay5 + soaked_helps), static_cast<long long>(soaked_helps));
        std::printf("AY6 años con una tarea > 60 %% de las peticiones: %lld de %lld (la mayor, %.0f %%; aviso, no bloquea)\n",
                    static_cast<long long>(ay6), static_cast<long long>(ay6_years), 100.0 * ay6_top);
        std::printf("AY7 = R2 %.2f\n", r2);
        ay_ok = ay1 >= 2.8 && ay1 <= 9 &&  // P612: 3 again with M2
                 ay2 == 0 && ay3 == 0 && ay4 == 0 && ay5 == 0 && soaked_helps == 0 && r2_ok;
        std::printf("%s AY1-AY5, AY7\n", ay_ok ? "CUMPLE" : "NO CUMPLE");
    }
    bool text_ok = true;
    if (text) {
        // The text front-end, played by a fixed pattern of commands (P589, P591).
        std::int64_t ch11 = 0;
        std::int64_t pa1 = 0;
        std::int64_t tp1 = 0;  // Iria (QA 4)
        std::int64_t waits = 0;
        std::int64_t text_days = 0;
        static constexpr const char* kPattern[] = {"esperar noche", "seguir", "dormir", "hasta-que-acabe", "seguir"};
        // NV2 (P1300): the night of a day with nothing (no line of what happened): its lines, with the
        // evening's summary of «seguir», <= 3.
        std::int64_t nv2_days = 0;
        std::int64_t nv2_over = 0;
        std::size_t nv2_max = 0;
        const auto count_lines = [](std::string_view t) { return static_cast<std::size_t>(std::count(t.begin(), t.end(), '\n')); };
        for (int seed = 1; seed <= seeds; ++seed) {
            text::GameOptions o;
            o.seed = static_cast<std::uint64_t>(seed);
            o.data_dir = data_dir;
            o.founding.mode = play_mode::kLife;
            o.founding.neighbours = played;  // P1162: as galsim_texto (GameOptions has the rest on)
            std::string error;
            std::unique_ptr<text::TextGame> game = text::TextGame::create(o, error);
            if (game == nullptr) {
                std::fprintf(stderr, "%s\n", error.c_str());
                return 1;
            }
            std::ostringstream out;
            game->intro(out);
            (void)game->execute("elegir 2", out);
            for (std::int64_t d = 0; d < years * kDaysPerYear / 4; ++d) {
                if (game->led() == kNobody) (void)game->execute("elegir 1", out);
                const char* first = kPattern[static_cast<std::size_t>(d) % std::size(kPattern)];
                for (int k = 0; k < 8 && game->led() != kNobody && game->living_slot() < agenda_code::kSlots; ++k) {
                    (void)game->execute(k == 0 ? first : (std::strcmp(first, "dormir") == 0 ? "dormir" : "seguir"), out);
                }
                if (const text::TextGame::ViewText& v = game->last_view(); game->led() != kNobody && v.slot >= agenda_code::kSlots) {
                    using Part = text::TextGame::ViewPart;
                    const auto end = [&](Part p) { return std::min(v.ends[static_cast<std::size_t>(p)], v.text.size()); };
                    const std::string_view view = v.text;
                    const std::string_view people = view.substr(end(Part::kState), end(Part::kPeople) - std::min(end(Part::kState), end(Part::kPeople)));
                    const std::string_view scene = view.substr(end(Part::kHeader), end(Part::kScene) - std::min(end(Part::kHeader), end(Part::kScene)));
                    bool nothing_evening = true;
                    // A day with nothing: no line of what happened at night, nor anything in the evening (a
                    // chat in passing, a task left); a summary «Velada: …, sin novedad.» counts as a line.
                    const std::string said = out.str();
                    std::size_t evening = 0;
                    for (std::size_t at = said.find("\n  Velada: "); at != std::string::npos; at = said.find("\n  Velada: ", at + 1)) {
                        const std::size_t eol = std::min(said.find('\n', at + 1), said.size());
                        const std::string_view line = std::string_view(said).substr(at, eol - at);
                        const bool plain = line.ends_with(", sin novedad.") || (line.find(';') == std::string_view::npos && line.find("(dejas") == std::string_view::npos);
                        evening += 1;
                        nothing_evening = nothing_evening && plain;
                    }
                    if (count_lines(people) == 0 && nothing_evening) {
                        const std::size_t n = count_lines(scene) + evening;
                        ++nv2_days;
                        nv2_over += n > 3 ? 1 : 0;
                        nv2_max = std::max(nv2_max, n);
                    }
                }
                (void)game->execute("dormir", out);
                out.str({});
                ++text_days;
            }
            ch11 += game->stats().chat_cuts_waiting;
            pa1 += game->stats().left_unshown;
            tp1 += game->stats().third_person;
            waits += game->stats().waits;
        }
        std::printf("CH11 cortes por charla mientras esperas o duermes %lld (en %lld esperas) · PA1 tareas dejadas sin enseñar %lld (%lld días de texto)\n",
                    static_cast<long long>(ch11), static_cast<long long>(waits), static_cast<long long>(pa1),
                    static_cast<long long>(text_days));
        std::printf("TP1 charlas que hablan de quien las lee, de quien las dice o de su casa como ajena %lld (0; Iria, QA 4) %s\n",
                    static_cast<long long>(tp1), tp1 == 0 ? "CUMPLE" : "NO CUMPLE");
        std::printf("NV2 noches de un día sin nada con más de 3 líneas %lld de %lld (0; la que más, %zu; P1300) %s\n",
                    static_cast<long long>(nv2_over), static_cast<long long>(nv2_days), nv2_max, nv2_over == 0 ? "CUMPLE" : "NO CUMPLE");
        text_ok = ch11 == 0 && pa1 == 0 && tp1 == 0 && nv2_over == 0;
        // VM1, VM2 (P1191, ADR 0063 §20.17): 20 seeds × 3 years of «seguir» only.
        std::int64_t stuck = 0;
        std::int64_t relays = 0;
        std::int64_t untold = 0;
        std::int64_t ends = 0;
        std::int64_t wrong_circle = 0;
        std::int64_t vm_days = 0;
        for (int seed = 1; seed <= seeds; ++seed) {
            text::GameOptions o;
            o.seed = static_cast<std::uint64_t>(seed);
            o.data_dir = data_dir;
            o.founding.mode = play_mode::kLife;
            o.founding.neighbours = played;  // P1162: as galsim_texto (GameOptions has the rest on)
            std::string error;
            std::unique_ptr<text::TextGame> game = text::TextGame::create(o, error);
            if (game == nullptr) {
                std::fprintf(stderr, "%s\n", error.c_str());
                return 1;
            }
            std::ostringstream out;
            game->intro(out);
            (void)game->execute("elegir 1", out);
            const std::int64_t start = game->world().days_elapsed();
            std::int32_t still = 0;
            while (game->world().days_elapsed() < start + 3 * kDaysPerYear) {
                if (game->led() == kNobody) {
                    out.str({});
                    (void)game->execute("elegir 1", out);
                    if (game->led() == kNobody) break;
                }
                const PersonId before_led = game->led();
                const std::int64_t before_day = game->world().days_elapsed();
                const std::size_t before_slot = game->living_slot();
                const std::int64_t before_relays = game->stats().relays;
                out.str({});
                (void)game->execute(game->living_slot() < agenda_code::kSlots ? "seguir" : "dormir", out);
                if (game->stats().relays > before_relays) {
                    ++relays;
                    const std::string said = out.str();
                    // VM1: told at the dawn it happens (the day closed, its line).
                    untold += said.find("Ha muerto ") == std::string::npos && said.find("ya no vive en") == std::string::npos &&
                                      said.find(" se fue ") == std::string::npos
                                  ? 1
                                  : 0;
                    // VM2: the first circle of §5.8 with people (children of 12 or more first; nobody only if no kin at all).
                    const World& w = game->world();
                    const std::span<const Person> all = w.people().all();
                    const std::uint8_t circle = game->relay_circle();
                    bool child = false;
                    bool kin = false;
                    const SettlementId home = all[before_led - 1].home;
                    for (const PersonId id : w.people().living()) {
                        const Person& p = all[id - 1];
                        if (id == before_led || p.home != home || People::age_years(p, w.days_elapsed()) < 12) continue;
                        child = child || p.mother == before_led || p.father == before_led;
                        kin = kin || kinship(w.people(), before_led, id, Ancestry::kMaxDepth).has_value();
                    }
                    wrong_circle += (child && circle != 0) || (!child && circle == 0) || (circle == 3 && kin) ? 1 : 0;
                    ends += circle == 3 ? 1 : 0;
                }
                const bool moved = game->world().days_elapsed() != before_day || game->living_slot() != before_slot ||
                                   game->led() != before_led;
                still = moved ? 0 : still + 1;
                if (still >= 2) {
                    ++stuck;  // two commands in a row that move nothing
                    break;
                }
            }
            vm_days += game->world().days_elapsed() - start;
        }
        const double years_played = static_cast<double>(vm_days) / kDaysPerYear;
        std::printf("VM1 (P1191, solo «seguir», %d partidas × 3 años): atascos %lld (0); vidas que acaban %lld (%.2f por año jugado), "
                    "sin contar al alba %lld (0)\n",
                    seeds, static_cast<long long>(stuck), static_cast<long long>(relays),
                    years_played > 0 ? static_cast<double>(relays) / years_played : 0.0, static_cast<long long>(untold));
        std::printf("VM2 relevo fuera del primer círculo de §5.8 con gente: %lld de %lld (0); sin nadie de su casa ni de su sangre: %lld\n",
                    static_cast<long long>(wrong_circle), static_cast<long long>(relays), static_cast<long long>(ends));
        const bool vm = stuck == 0 && untold == 0 && wrong_circle == 0;
        std::printf("%s VM1, VM2\n", vm ? "CUMPLE" : "NO CUMPLE");
        text_ok = text_ok && vm;
        // D7 and D8b (P1640): the deaths of her own told when they are known, and «sin nadie de los tuyos».
        text_ok = report_d7(d7_pass(seeds, years, data_dir, played), seeds, years) && text_ok;
        // EP1 (calidad 0082 §1, P1285-P1287): a woman of 16-35 years (the one expecting soonest,
        // else one with a partner) lived 2 years with «seguir»: in every life with a birth, a line
        // of the pregnancy in «yo» before it, a cut the day of the birth and no slot of work in the
        // dias_parida days (the birth's included). Objective: 100 %.
        std::int64_t ep_lives = 0;
        std::int64_t ep_births = 0;
        std::int64_t ep_yo = 0;
        std::int64_t ep_cut = 0;
        std::int64_t ep_rest = 0;
        std::int64_t ep_deaths = 0;
        std::map<std::int32_t, std::int64_t> ep_lying_in;  // P1637: births by the days of parida of the mother
        for (int seed = 1; seed <= seeds; ++seed) {
            text::GameOptions o;
            o.seed = static_cast<std::uint64_t>(seed);
            o.data_dir = data_dir;
            o.founding.mode = play_mode::kLife;
            o.founding.neighbours = played;
            std::string error;
            std::unique_ptr<text::TextGame> game = text::TextGame::create(o, error);
            if (game == nullptr) {
                std::fprintf(stderr, "%s\n", error.c_str());
                return 1;
            }
            std::ostringstream out;
            game->intro(out);
            const World& w = game->world();
            const DemographySystem* demo = game->agenda()->demography();
            PersonId woman = kNobody;
            std::int64_t best = 0;
            for (const PersonId id : w.people().living()) {
                const Person& p = w.people().all()[id - 1];
                const std::int64_t age = People::age_years(p, w.days_elapsed() + 1);
                if (p.sex != Sex::Female || p.home != game->castro() || age < 16 || age > 35) continue;
                const std::int64_t left = demo != nullptr ? demo->days_to_birth(id, w.days_elapsed() + 1) : -1;
                const std::int64_t rank = left >= 0 ? left : demo != nullptr && demo->partner_of(id) != kNobody ? 1000 : 2000;
                if (woman == kNobody || rank < best) {
                    woman = id;
                    best = rank;
                }
            }
            if (woman == kNobody) continue;
            (void)game->execute("llevar " + std::to_string(woman), out);
            if (game->led() != woman) continue;
            ++ep_lives;
            std::int32_t lying_in = 0;  // P1637: by the other adult women of her house, read on the birth day
            bool saw_yo = false;
            std::int64_t birth_day = -1;
            bool rested = true;
            const std::int64_t start = w.days_elapsed();
            while (w.days_elapsed() < start + 2 * kDaysPerYear && game->led() == woman) {
                const std::int64_t day = w.days_elapsed() + 1;  // the day lived
                out.str({});
                (void)game->execute("yo", out);
                saw_yo = saw_yo || out.str().find("Esperas una criatura") != std::string::npos;
                std::string lived;
                for (int k = 0; k < 12 && game->led() == woman && game->living_slot() < agenda_code::kSlots; ++k) {
                    out.str({});
                    (void)game->execute("seguir", out);
                    lived += out.str();
                }
                if (game->led() != woman) {
                    ++ep_deaths;
                    break;
                }
                out.str({});
                (void)game->execute("dormir", out);
                lived += out.str();
                if (birth_day < 0) {
                    for (const Event& e : w.events().between(day, day)) {
                        if (e.kind != event_kind::kBirth || w.people().all()[e.subject - 1].mother != woman) continue;
                        birth_day = day;
                        lying_in = game->agenda()->lying_in_days_of(w, woman);
                        ++ep_lying_in[lying_in];
                        ++ep_births;
                        ep_yo += saw_yo ? 1 : 0;
                        ep_cut += lived.find("te vienen los dolores") != std::string::npos ? 1 : 0;
                    }
                }
                if (birth_day >= 0 && day < birth_day + lying_in) {
                    const std::size_t at = lived.find("Hoy has hecho: ");
                    const std::size_t end = at == std::string::npos ? at : lived.find(".\n", at);
                    if (at != std::string::npos && end != std::string::npos) {
                        std::string done = lived.substr(at + 15, end - at - 15);
                        for (const char* ok : {"descansar", "cuidar", " · "}) {
                            for (std::size_t q = done.find(ok); q != std::string::npos; q = done.find(ok)) done.erase(q, std::strlen(ok));
                        }
                        rested = rested && done.empty();
                    }
                    if (day == birth_day + lying_in - 1) ep_rest += rested ? 1 : 0;
                }
            }
        }
        std::string ep_days;
        for (const auto& [parida_days, n] : ep_lying_in) {
            ep_days += (ep_days.empty() ? "" : ", ") + std::to_string(n) + " de " + std::to_string(parida_days);
        }
        std::printf("EP1 (calidad 0082, %lld vidas de mujer de 16 a 35 años, 2 años): partos %lld; con el embarazo en «yo» antes %lld, "
                    "con corte el día del parto %lld, sin franja de trabajo en sus días de parida (%s días) %lld; vidas que acaban antes %lld\n",
                    static_cast<long long>(ep_lives), static_cast<long long>(ep_births), static_cast<long long>(ep_yo),
                    static_cast<long long>(ep_cut), ep_days.c_str(), static_cast<long long>(ep_rest), static_cast<long long>(ep_deaths));
        const bool ep = ep_births > 0 && ep_yo == ep_births && ep_cut == ep_births && ep_rest == ep_births;
        std::printf("%s EP1 (100 %%)\n", ep ? "CUMPLE" : "NO CUMPLE");
        text_ok = text_ok && ep;
        // P1662: the days of parida of every birth of the castro (6, 10 or 14 by the other adult women
        // of her house, P1637), in the year 1 and from the year 3, the core alone (15 years: the houses grow, P1662). Shown only.
        {
            constexpr int kEpYears = 15;
            std::array<std::map<std::int32_t, std::int64_t>, 3> by_year;  // year 1, year 2, from the 3rd
            for (int seed = 1; seed <= seeds; ++seed) {
                FoundingOptions fo;
                fo.neighbours = played;
                fo.conflicts = played;
                FoundingSetup setup = create_founding(static_cast<std::uint64_t>(seed), from_bce(300), data_dir, fo);
                if (!setup || setup.agenda == nullptr) {
                    std::fprintf(stderr, "semilla %d: %s\n", seed, setup.error.c_str());
                    return 1;
                }
                World& world = *setup.world;
                const std::int64_t start = world.days_elapsed();
                for (std::int64_t d = 0; d < kEpYears * kDaysPerYear; ++d) {
                    world.step_days(1);
                    const std::int64_t today = world.days_elapsed();
                    for (const Event& e : world.events().between(today, today)) {
                        if (e.kind != event_kind::kBirth || e.subject < 1) continue;
                        const Person& baby = world.people().all()[e.subject - 1];
                        if (baby.home != setup.founded || baby.mother == kNobody) continue;
                        const std::int64_t year = (today - start) / kDaysPerYear;
                        ++by_year[static_cast<std::size_t>(std::min<std::int64_t>(year, 2))][setup.agenda->lying_in_days_of(world, baby.mother)];
                    }
                }
            }
            std::printf("EP1 días de parida de cada parto del castro (P1662, %d partidas de %d años, sin juzgar):", seeds, kEpYears);
            const char* names[3] = {"año 1", "año 2", "desde el año 3"};
            for (std::size_t y = 0; y < 3; ++y) {
                std::int64_t total = 0;
                for (const auto& [days_n, n] : by_year[y]) total += n;
                std::printf("%s %s: %lld partos", y == 0 ? "" : ";", names[y], static_cast<long long>(total));
                for (const auto& [days_n, n] : by_year[y]) {
                    std::printf(", %d días %lld (%.0f %%)", days_n, static_cast<long long>(n),
                                total > 0 ? 100.0 * static_cast<double>(n) / static_cast<double>(total) : 0.0);
                }
            }
            std::printf("\n");
        }
        // NV1 (P1297-P1298): El común as galsim_texto plays it, 10 seeds x 2 years, the report of each
        // season («dia 100» stops at each eve) and of each week: the news lines out of block 1 (shown and
        // before the cut), percentile 90 <= 15 by season; none of block 1 cut.
        std::vector<std::size_t> nv1_season;
        std::vector<std::size_t> nv1_season_all;
        std::vector<std::size_t> nv1_week;
        std::int64_t nv1_grave_cut = 0;
        std::int64_t nv1_joined = 0;
        std::int64_t nv1_with_who = 0;
        std::int64_t nv1_lines = 0;
        const bool nv1_detail = env_set("NV1_DETALLE");
        for (const char* step : {"dia 100", "semana"}) {
            for (int seed = 1; seed <= std::min(seeds, 10); ++seed) {
                text::GameOptions o;
                o.seed = static_cast<std::uint64_t>(seed);
                o.data_dir = data_dir;
                o.founding.neighbours = played;
                std::string error;
                std::unique_ptr<text::TextGame> game = text::TextGame::create(o, error);
                if (game == nullptr) {
                    std::fprintf(stderr, "%s\n", error.c_str());
                    return 1;
                }
                std::ostringstream out;
                game->intro(out);
                const std::int64_t start = game->world().days_elapsed();
                std::uint64_t seen = game->reports();
                while (game->world().days_elapsed() < start + 2 * kDaysPerYear) {
                    out.str({});
                    if (!game->execute(step, out)) break;
                    if (game->reports() == seen) continue;
                    seen = game->reports();
                    std::size_t shown = 0;
                    std::size_t all = 0;
                    for (const text::TextGame::NewsLine& n : game->last_report().news) {
                        ++nv1_lines;
                        nv1_with_who += n.who != kNobody ? 1 : 0;
                        nv1_joined += n.joined >= 3 ? 1 : 0;
                        if (n.block == 1) {
                            nv1_grave_cut += n.shown ? 0 : 1;
                            continue;
                        }
                        ++all;
                        shown += n.shown ? 1 : 0;
                    }
                    (std::strcmp(step, "semana") == 0 ? nv1_week : nv1_season).push_back(shown);
                    // NV1_DETALLE=1 (P1643): the seasons over 15, each line with its block.
                    if (nv1_detail && std::strcmp(step, "semana") != 0 && shown > 15) {
                        std::printf("NV1 semilla %d, día %lld: %zu líneas fuera del bloque 1\n", seed,
                                    static_cast<long long>(game->world().days_elapsed() - start), shown);
                        for (const text::TextGame::NewsLine& n : game->last_report().news) {
                            if (n.block != 1) std::printf("  [%u%s] %s\n", static_cast<unsigned>(n.block), n.shown ? "" : " oculta", n.text.c_str());
                        }
                    }
                    if (std::strcmp(step, "semana") != 0) nv1_season_all.push_back(all);
                }
            }
        }
        const auto p90 = [](std::vector<std::size_t> v) {
            if (v.empty()) return std::size_t{0};
            std::sort(v.begin(), v.end());
            return v[(v.size() * 9) / 10 < v.size() ? (v.size() * 9) / 10 : v.size() - 1];
        };
        const bool nv1 = p90(nv1_season) <= 15 && nv1_grave_cut == 0;
        std::printf("NV1 líneas de Novedades sin el bloque 1, percentil 90: por estación %zu (antes de recortar lo de siempre, %zu), "
                    "por semana %zu (<= 15); del bloque 1 recortadas %lld (0); juntadas %lld; con sujeto %.0f %% de %lld (P1297, P1298) %s\n",
                    p90(nv1_season), p90(nv1_season_all), p90(nv1_week), static_cast<long long>(nv1_grave_cut),
                    static_cast<long long>(nv1_joined), nv1_lines > 0 ? 100.0 * static_cast<double>(nv1_with_who) / static_cast<double>(nv1_lines) : 0.0,
                    static_cast<long long>(nv1_lines), nv1 ? "CUMPLE" : "NO CUMPLE");
        text_ok = text_ok && nv1;
    }
    // ---- QC7 (ADR 0063 §18.3): the conflicts of her house in the night, in the text.
    std::int64_t qc7_events = 0;
    std::int64_t qc7_told = 0;
    std::int64_t qc7_cuts = 0;
    std::int64_t qc7_days = 0;
    std::int64_t qc7_self = 0;                // P1666: night lines with «tu casa» on both sides
    std::vector<std::string> qc7_self_lines;  // the first ones, with seed and day
    std::vector<std::string> qc7_missed;      // the first events not told
    for (int seed = 1; seed <= seeds; ++seed) {
        text::GameOptions o;
        o.seed = static_cast<std::uint64_t>(seed);
        o.data_dir = data_dir;
        o.founding.mode = play_mode::kLife;
        o.founding.neighbours = played;  // P1162: as galsim_texto (GameOptions has the rest on)
        std::string error;
        std::unique_ptr<text::TextGame> game = text::TextGame::create(o, error);
        if (game == nullptr) {
            std::fprintf(stderr, "%s\n", error.c_str());
            return 1;
        }
        std::ostringstream out;
        game->intro(out);
        (void)game->execute("elegir 1", out);
        for (std::int64_t d = 0; d < years * kDaysPerYear; ++d) {
            if (game->led() == kNobody) (void)game->execute("elegir 1", out);
            if (game->led() == kNobody) break;
            out.str({});
            const std::size_t from = game->world().events().size();
            for (int k = 0; k < 8 && game->led() != kNobody && game->living_slot() < agenda_code::kSlots; ++k) {
                (void)game->execute("seguir", out);
            }
            const std::string night = out.str();
            (void)game->execute("dormir", out);
            ++qc7_days;
            for (const char* cut : {"(Se corta el tiempo: tu casa ha acabado a golpes con otra.)",
                                    "(Se corta el tiempo: las demás casas dejan aparte a tu casa.)"}) {
                for (std::size_t at = night.find(cut); at != std::string::npos; at = night.find(cut, at + 1)) ++qc7_cuts;
            }
            // The day just lived is in the real world now: its conflicts with her house.
            const std::span<const Event> log = game->world().events().events();
            const AgendaSystem* agenda = game->agenda();
            const PersonId mine = agenda != nullptr && game->led() != kNobody ? agenda->household_of(game->led()) : kNobody;
            const auto ours = [&](std::uint64_t q) {
                return mine != kNobody && q >= 1 && q <= game->world().people().size() &&
                       agenda->household_of(static_cast<PersonId>(q)) == mine;
            };
            for (std::size_t i = from; i < log.size(); ++i) {
                const Event& e = log[i];
                if (e.kind != event_kind::kConflictOpened && e.kind != event_kind::kConflictClosed && e.kind != event_kind::kSetAside) {
                    continue;
                }
                // The object is a house of ours in scale A, or when a neighbour complains.
                const auto v = static_cast<std::uint64_t>(e.value);
                const bool object_house = e.kind != event_kind::kSetAside &&
                                          (((v >> 44) & 0xF) == conflict_scale::kA || ((v >> 48) & 0xFF) != 0);
                if (!ours(e.subject) && !(object_house && ours(e.object))) continue;
                std::string line = game->conflict_line_for_test(e);
                if (line.empty()) continue;
                ++qc7_events;
                // A line in two parts («…\n…», Q16) is said in one at night: its parts with a space.
                for (char& c : line) c = c == '\n' ? ' ' : c;
                // P1666: the night tells it in Una vida's form, «cuando fuisteis» if the led person went
                // with the party; the line here is read after the day, without the copy («fueron»).
                std::string ours_form = line;
                if (const std::size_t at = ours_form.find("cuando fueron "); at != std::string::npos) {
                    ours_form.replace(at, 14, "cuando fuisteis ");
                }
                const auto told = [&](const std::string& l) {
                    return night.find(l) != std::string::npos || out.str().find(l) != std::string::npos;
                };
                const bool said = told(line) || (ours_form != line && told(ours_form));
                qc7_told += said ? 1 : 0;
                if (!said && qc7_missed.size() < 10) {
                    qc7_missed.push_back("semilla " + std::to_string(seed) + ", día " + std::to_string(d) + ": " + line);
                }
            }
            // P1666: no conflict line of the night with «tu casa» on both sides (a house never claims to itself).
            for (std::size_t at = 0; at < night.size();) {
                std::size_t end = night.find('\n', at);
                if (end == std::string::npos) end = night.size();
                const std::string l = night.substr(at, end - at);
                at = end + 1;
                int mine_said = 0;
                for (std::size_t k = l.find("u casa"); k != std::string::npos; k = l.find("u casa", k + 1)) {
                    mine_said += k > 0 && (l[k - 1] == 't' || l[k - 1] == 'T') && (k == 1 || l[k - 2] == ' ' || l[k - 2] == '\xAB') ? 1 : 0;
                }
                // «La casa de X y tu casa lo arreglaron…; tu casa le dio…» has another house on the other side.
                if (mine_said < 2 || l.find("casa de ") != std::string::npos || l.find("los de ") != std::string::npos) continue;
                ++qc7_self;
                if (qc7_self_lines.size() < 10) {
                    qc7_self_lines.push_back("semilla " + std::to_string(seed) + ", día " + std::to_string(d) + ": " + l);
                }
            }
        }
    }
    const double qc7_year = qc7_days > 0 ? static_cast<double>(qc7_cuts) * kDaysPerYear / static_cast<double>(qc7_days) : 0;
    const bool qc7_ok = qc7_told == qc7_events && qc7_year <= 3.0 && qc7_self == 0;
    std::printf("QC7 Una vida, sucesos de conflicto de su casa contados esa noche: %lld de %lld · cortes por conflicto %.2f al año "
                "(<= 3; %lld días) · %s\n",
                static_cast<long long>(qc7_told), static_cast<long long>(qc7_events), qc7_year, static_cast<long long>(qc7_days),
                qc7_ok ? "CUMPLE" : "NO CUMPLE");
    std::printf("QC7b líneas de la noche con «tu casa» en los dos lados (P1666): %lld (0) %s\n", static_cast<long long>(qc7_self),
                qc7_self == 0 ? "CUMPLE" : "NO CUMPLE");
    for (const std::string& l : qc7_self_lines) std::printf("  %s\n", l.c_str());
    for (const std::string& l : qc7_missed) std::printf("  QC7 sin contar: %s\n", l.c_str());
    std::printf("%s R1 (tope de 20; el suelo de 8 espera a los dilemas y los robos: hoy %s) · %s R2 · %s CH5 · %s CE1-CE4 · %s CH6-CH10 · %s CU1-CU2%s\n",
                r1_ok ? "CUMPLE" : "NO CUMPLE", r1 >= 8 ? "ya llega" : "no llega", r2_ok ? "CUMPLE" : "NO CUMPLE",
                ch5_ok ? "CUMPLE" : "NO CUMPLE", ce_ok ? "CUMPLE" : "NO CUMPLE", ch_ok ? "CUMPLE" : "NO CUMPLE",
                cu_ok ? "CUMPLE" : "NO CUMPLE", text ? (text_ok ? " · CUMPLE CH11, PA1, TP1, D7, D8b" : " · NO CUMPLE CH11, PA1, TP1, D7, D8b") : "");
    return check && !(r1_ok && r2_ok && ch5_ok && ce_ok && ay_ok && ch_ok && cu_ok && text_ok && qc7_ok && em21_ok && em27) ? 1 : 0;
}
