#pragma once

// The conflicts of C1, stage 3a: the theft and the claim (ADR 0063 §11;
// design conflictos.md §5 and §8; P709-P721).
//
// A cattle theft (event 62 with heads) opens a conflict the morning after
// (M0): the house robbed claims from the neighbour (scale B or C, the
// neighbour's), or, between two neighbours (P667), the robbed one from the
// thief. Then the moments M1-M3 come due (plazos of conflictos.json) and
// each one draws its outcome with the conflict's own stream: in M1 it fades
// away, they agree or it goes on; in M2 (after a near neighbour may offer to
// mediate, B only) a compensation, an oath or it goes on; in M3 a fight or a
// break. The weights of every outcome are its share of §5.2 for the scale
// (the challenge, not in C1, added to «se apaga», P709) times its "ajuste"
// (calibration) times the factors of §5.3 that hold that day (kinship,
// witnesses = they were heard (P710), hunger of the neighbour, repetition,
// the character of the head of our house, winter and far). A step draws
// among its own outcomes and "goes on" (the weight of the outcomes of the
// later moments), so that with fixed factors the total is one draw with
// those weights.
//
// What an outcome moves (P711, P712, P715, P717, P721): the heads that come
// back (all, all and one small head more, half rounded up, or none), the
// payment of a revenge (venganza_pago_menores small heads, never a cow, P750,
// from the house that went, then its kin houses), the fame before the neighbour, the distrust of the pair
// (each part fading in a straight line until its forgetting, P713), the open
// account after a break (P714), the revenge a fight opens and the theft a
// revenge's fight brings.
//
// Nobody writes in another system: the food reads transfers() the next
// morning (heads and the mediator's gift of food); the neighbours read
// open_with(), pair_open(), extra_hunger(), fame_changes() and
// forced_thefts() of yesterday.
//
// Stage 3b, the causes inside (ADR 0063 §12; P722-P733). Without the
// neighbours there is only scale A: two houses of ours (`house` the one that
// complains, `accused` the one pointed at). Every day the triggers of §12.2
// are read from today's agenda, zones and food (herders, fields, feasts,
// deaths and, at the change of season, the turns of the zones and the wood):
// each one records «lo que ha pasado» (event 67) even if nobody complains;
// with weight >= 2, or with weight 1 and the draw of P725, it opens a
// conflict of scale A (one per pair and cause, P731) or, with the neighbours,
// of scale B (a neighbour complains about a house of ours: the cattle in its
// field, the borders, the hunting or fishing in a shared site). The same
// moments and factors; A adds «apartar» and «se va» (M3). What they move
// (P726): food or a small head between two houses, a boundary (deslinde),
// a house set aside for apartar_dias (P728; read by the agenda, the zones and
// the construction through set_aside()) or a house that leaves to Alto do
// Castro with move_reason::kConflict (P729; the food takes its herd out the
// next morning). The distrust between two houses is kept like the
// neighbours' (P713).
//
// Stage 4a, the theft is chased (ADR 0063 §16.1; P762-P784), only with the
// neighbours on (defence_on()). The theft of the night of day D (event 62 of
// the neighbours, who run before) is read the same day: the party of D+1 is
// prepared (chases(): who goes, who leads, «ya», «juntar» or «dejar», the
// delay and the slots out), which an order 802 of D+1 may change and an
// order 803 completes (what to do if they are caught). The agenda reads it
// the morning of D+1 (perseguir, «En peligro» with the warning) and so do the
// needs (a night out); the chase is resolved at the end of D+1, after the
// theft's conflict opens: whether they are caught (P763), the encounter
// (P765) and the clash (P766), with the conflict's stream. Everything back
// closes the conflict with «recuperado»; talking returns half and marks it
// «hablado»; the rest follows M1-M3. The wounds of the day (wounds(), also
// those of the fights of M3, §16.1.8) go to the needs the next morning; a
// mortal one dies 1-7 days later (or the same day, «de camino», P783) by the
// demography (dying_today(), NeedsSystem::violent_dying()), and every violent
// death opens a conflict of weight 4 (P771; «robaban» for a thief caught at
// night, «robaban_tarde» later, P784). The strength of the parties weighs M1-M3
// (P772).
//
// The leaving announced (ADR 0063 §18.9; P942-P946). On the first day of each
// season, for each pair of houses of ours with a conflict closed within the
// ladder's window and its ladder ripe, the house that would leave (P729)
// talks of leaving with se_va_aviso_prob (event 69); on the first day of the
// next season it leaves with se_va_aviso_marcha if the ladder is still open
// and nothing stops it. A peace of the pair meanwhile cuts it. «Se va» of M3
// stays as the other way.
//
// Off and stateless until enabled (FoundingOptions::conflicts; the
// neighbours are optional since 3b): worlds without conflicts keep their
// hashes. Registered the last, behind the neighbours. Determinism: integers
// and Fixed; one stream per conflict and day, and per trigger (tag CNFL);
// conflicts in id order.

#include <algorithm>
#include <array>
#include <limits>
#include <cstdint>
#include <span>
#include <string_view>
#include <vector>

#include "galsim/conflict_data.hpp"
#include "galsim/food.hpp"
#include "galsim/world.hpp"

namespace galsim {

class AgendaSystem;
class AssemblySystem;
class ConstructionSystem;
class DemographySystem;
class LifeSystem;
class NeedsSystem;
class NeighbourSystem;
class PrestigeSystem;
class SkillsSystem;
class WeddingsSystem;
class ZonesSystem;

// Stage 4a (ADR 0063 §16.1): the chase, the encounter and the clash.
namespace chase_code {
// What the party does (order 802 p0).
inline constexpr std::uint8_t kNow = 0;     // «ya»
inline constexpr std::uint8_t kGather = 1;  // «juntar» (p1: how many; 0 = juntar_defecto)
inline constexpr std::uint8_t kLeave = 2;   // «dejar»: the house claims (M1-M3)
// What to do when they are caught (order 803 p0).
inline constexpr std::uint8_t kFight = 0;
inline constexpr std::uint8_t kTalk = 1;
inline constexpr std::uint8_t kScare = 2;
inline constexpr std::uint8_t kLetGo = 3;
inline constexpr std::uint8_t kUnsaid = 4;  // what the leader decides (§16.1.6)
// 0085 §3 (conflictos.md §17.3.2, P1410): when the thieves drop the cattle
// and run, what the party does (order 803 p0 too; a second 803 of the same
// day sets the other answer).
inline constexpr std::uint8_t kLetRun = 5;   // «Dejarlos ir» (by default)
inline constexpr std::uint8_t kGoAfter = 6;  // «Ir tras ellos»
// What the thieves caught choose (event 120).
inline constexpr std::uint8_t kTheyDrop = 0;        // drop the cattle and run
inline constexpr std::uint8_t kTheyStand = 1;       // stand: the 803 of always
inline constexpr std::uint8_t kTheyRecognise = 2;   // they know each other: they talk
// What came of going after them (event 120).
inline constexpr std::uint8_t kAfterNone = 0;       // nobody went after them
inline constexpr std::uint8_t kAfterCaught = 1;     // caught: known who it was
inline constexpr std::uint8_t kAfterAway = 2;       // they got away (the clash)
inline constexpr std::uint8_t kAfterNotReached = 3; // not reached: no clash, no wounded (ir_tras_alcance, P1430)
// The enclosure at night (P1411, event 126).
inline constexpr std::uint8_t kPenFled = 0;   // they ran without the cattle
inline constexpr std::uint8_t kPenPart = 1;   // they ran with half (rounded down): the chase of always
inline constexpr std::uint8_t kPenFight = 2;  // one round in the dark (the clash, 64, follows)
// Event 126 value: the outcome (bits 0-3), a lookout that night (4), the
// people who came (8-15), the heads they took away (32-63, a byte a species;
// in a fight, the heads at stake: the clash that follows says who gave way).
constexpr std::int64_t pen_value(std::uint8_t outcome, bool lookout, std::int32_t defenders,
                                 const std::array<std::int32_t, 4>& carried) noexcept {
    std::uint64_t v = std::uint64_t{outcome & 0xFU} | std::uint64_t{lookout ? 1U : 0U} << 4 |
                      std::uint64_t{static_cast<std::uint32_t>(defenders < 0 ? 0 : defenders > 255 ? 255 : defenders)} << 8;
    for (std::size_t k = 0; k < carried.size(); ++k) {
        const std::int32_t n = carried[k] < 0 ? 0 : carried[k] > 255 ? 255 : carried[k];
        v |= std::uint64_t{static_cast<std::uint32_t>(n)} << (32 + 8 * k);
    }
    return static_cast<std::int64_t>(v);
}
constexpr std::uint8_t pen_outcome_of(std::int64_t v) noexcept { return static_cast<std::uint8_t>(v & 0xF); }
constexpr bool pen_lookout_of(std::int64_t v) noexcept { return ((v >> 4) & 1) != 0; }
constexpr std::int32_t pen_defenders_of(std::int64_t v) noexcept { return static_cast<std::int32_t>((v >> 8) & 0xFF); }
constexpr std::int32_t pen_carried_of(std::int64_t v, std::size_t species) noexcept {
    return static_cast<std::int32_t>((static_cast<std::uint64_t>(v) >> (32 + 8 * species)) & 0xFF);
}
// Event 120 value: their choice (bits 0-3), our answer (4-7: kLetRun or
// kGoAfter when they drop, else the encounter of the 803), the going after
// (8-11), the chance to drop in thousandths (16-31), the conflict id (32-63).
// Subject the leader, object the neighbour.
constexpr std::int64_t choice_value(std::uint8_t choice, std::uint8_t answer, std::uint8_t after, std::int32_t permille,
                                    std::uint32_t conflict) noexcept {
    const std::uint64_t p = permille < 0 ? 0 : permille > 1000 ? 1000 : static_cast<std::uint64_t>(permille);
    return static_cast<std::int64_t>(std::uint64_t{choice & 0xFU} | std::uint64_t{answer & 0xFU} << 4 |
                                     std::uint64_t{after & 0xFU} << 8 | p << 16 | std::uint64_t{conflict} << 32);
}
constexpr std::uint8_t choice_of(std::int64_t v) noexcept { return static_cast<std::uint8_t>(v & 0xF); }
constexpr std::uint8_t choice_answer_of(std::int64_t v) noexcept { return static_cast<std::uint8_t>((v >> 4) & 0xF); }
constexpr std::uint8_t choice_after_of(std::int64_t v) noexcept { return static_cast<std::uint8_t>((v >> 8) & 0xF); }
constexpr std::int32_t choice_permille_of(std::int64_t v) noexcept { return static_cast<std::int32_t>((v >> 16) & 0xFFFF); }
constexpr std::uint32_t choice_conflict_of(std::int64_t v) noexcept {
    return static_cast<std::uint32_t>(static_cast<std::uint64_t>(v) >> 32);
}
// Who gave way in a clash.
inline constexpr std::uint8_t kOursYield = 1;
inline constexpr std::uint8_t kTheirsYield = 2;
// Phases of a wound (event 57).
inline constexpr std::uint8_t kPhaseWound = 0;
inline constexpr std::uint8_t kPhaseInfected = 1;
inline constexpr std::uint8_t kPhaseCured = 2;
inline constexpr std::uint8_t kPhaseSequel = 3;  // 4b
inline constexpr std::uint8_t kPhaseMortal = 4;
inline constexpr std::uint8_t kPhaseDead = 5;    // died of it (recorded with the death)
// Event 57 value: wound type (bits 0-7), phase (8-15), sequel (16-23; 4b),
// on the way (24), conflict id (32-63).
// The sequel byte is the mask of the sequels the wound left when it healed
// (war_code::kLame...; phase kPhaseSequel if any but the scar, else kPhaseCured).
constexpr std::int64_t wound_value(std::uint8_t type, std::uint8_t phase, std::uint32_t conflict,
                                   bool on_way = false, std::uint8_t sequels = 0) noexcept {
    return static_cast<std::int64_t>(std::uint64_t{type} | std::uint64_t{phase} << 8 |
                                     std::uint64_t{sequels} << 16 | std::uint64_t{on_way ? 1U : 0U} << 24 |
                                     std::uint64_t{conflict} << 32);
}
constexpr std::uint8_t wound_sequels_of(std::int64_t v) noexcept {
    return static_cast<std::uint8_t>((static_cast<std::uint64_t>(v) >> 16) & 0xFF);
}
constexpr bool wound_on_way_of(std::int64_t v) noexcept { return ((static_cast<std::uint64_t>(v) >> 24) & 1U) != 0; }
constexpr std::uint8_t wound_type_of(std::int64_t v) noexcept { return static_cast<std::uint8_t>(v & 0xFF); }
constexpr std::uint8_t wound_phase_of(std::int64_t v) noexcept {
    return static_cast<std::uint8_t>((static_cast<std::uint64_t>(v) >> 8) & 0xFF);
}
constexpr std::uint32_t wound_conflict_of(std::int64_t v) noexcept {
    return static_cast<std::uint32_t>(static_cast<std::uint64_t>(v) >> 32);
}
// Event 63 value: what the party did (bits 0-7), delay (8-15), how many went
// (16-23), caught (24), heard (25), ordered (26), encounter (28-31), conflict
// id (32-63). Subject the leader (0 if nobody went), object the neighbour.
constexpr std::int64_t chase_value(std::uint8_t mode, std::uint8_t delay, std::uint8_t went, bool caught, bool heard,
                                   bool ordered, std::uint8_t encounter, std::uint32_t conflict) noexcept {
    return static_cast<std::int64_t>(std::uint64_t{mode} | std::uint64_t{delay} << 8 | std::uint64_t{went} << 16 |
                                     std::uint64_t{caught ? 1U : 0U} << 24 | std::uint64_t{heard ? 1U : 0U} << 25 |
                                     std::uint64_t{ordered ? 1U : 0U} << 26 | std::uint64_t{encounter & 0xFU} << 28 |
                                     std::uint64_t{conflict} << 32);
}
constexpr std::uint8_t chase_mode_of(std::int64_t v) noexcept { return static_cast<std::uint8_t>(v & 0xFF); }
constexpr std::uint8_t chase_delay_of(std::int64_t v) noexcept {
    return static_cast<std::uint8_t>((static_cast<std::uint64_t>(v) >> 8) & 0xFF);
}
constexpr std::uint8_t chase_went_of(std::int64_t v) noexcept {
    return static_cast<std::uint8_t>((static_cast<std::uint64_t>(v) >> 16) & 0xFF);
}
constexpr bool chase_caught_of(std::int64_t v) noexcept { return ((static_cast<std::uint64_t>(v) >> 24) & 1U) != 0; }
constexpr bool chase_heard_of(std::int64_t v) noexcept { return ((static_cast<std::uint64_t>(v) >> 25) & 1U) != 0; }
constexpr bool chase_ordered_of(std::int64_t v) noexcept { return ((static_cast<std::uint64_t>(v) >> 26) & 1U) != 0; }
constexpr std::uint8_t chase_encounter_of(std::int64_t v) noexcept {
    return static_cast<std::uint8_t>((static_cast<std::uint64_t>(v) >> 28) & 0xF);
}
// Event 64 value: rounds (bits 0-3), who gave way (4-5), our wounded (8-15),
// theirs (16-23), heads back (24-31), our strength x10 (32-47), theirs x10
// (48-63). Subject the leader, object the neighbour.
constexpr std::int64_t clash_value(std::int32_t rounds, std::uint8_t yielded, std::int32_t ours, std::int32_t theirs,
                                   std::int32_t back, std::int32_t our_strength10, std::int32_t their_strength10) noexcept {
    const auto c = [](std::int32_t v, std::int32_t hi) { return static_cast<std::uint64_t>(v < 0 ? 0 : v > hi ? hi : v); };
    return static_cast<std::int64_t>(c(rounds, 15) | c(yielded, 3) << 4 | c(ours, 255) << 8 | c(theirs, 255) << 16 |
                                     c(back, 255) << 24 | c(our_strength10, 0xFFFF) << 32 |
                                     c(their_strength10, 0xFFFF) << 48);
}
constexpr std::int32_t clash_rounds_of(std::int64_t v) noexcept { return static_cast<std::int32_t>(v & 0xF); }
constexpr std::uint8_t clash_yielded_of(std::int64_t v) noexcept { return static_cast<std::uint8_t>((v >> 4) & 0x3); }
constexpr std::int32_t clash_ours_of(std::int64_t v) noexcept { return static_cast<std::int32_t>((v >> 8) & 0xFF); }
constexpr std::int32_t clash_theirs_of(std::int64_t v) noexcept { return static_cast<std::int32_t>((v >> 16) & 0xFF); }
constexpr std::int32_t clash_back_of(std::int64_t v) noexcept { return static_cast<std::int32_t>((v >> 24) & 0xFF); }
// Stage 4b (§16.2.3, P775): asking to go with the party (event 66). Who asks:
inline constexpr std::uint8_t kAskWoman = 0;  // a woman of 16-45
inline constexpr std::uint8_t kAskBoy = 1;    // a boy of 14-15
inline constexpr std::uint8_t kAskGirl = 2;   // a girl of 14-15
// The answer of the leader (guerra.md §4.2.1): yes, or the reason of the no.
inline constexpr std::uint8_t kAskYes = 0;
inline constexpr std::uint8_t kAskNotForYou = 1;   // «Esto no es para ti»
inline constexpr std::uint8_t kAskTooYoung = 2;    // «Eres muy joven»
inline constexpr std::uint8_t kAskHouseNeeds = 3;  // «Tu casa te necesita aquí»
inline constexpr std::uint8_t kAskEnough = 4;      // «Ya vamos bastantes»
// Event 66 value: answer (bits 0-7), who asks (8-15), the chance of yes in
// thousandths (16-31), the index of the theft's event 62 (32-63). Subject who
// asks, object the leader.
constexpr std::int64_t ask_value(std::uint8_t answer, std::uint8_t who, std::int32_t permille,
                                 std::int64_t theft_event) noexcept {
    const std::uint64_t p = permille < 0 ? 0 : permille > 1000 ? 1000 : static_cast<std::uint64_t>(permille);
    const std::uint64_t e = theft_event < 0 ? 0 : static_cast<std::uint64_t>(theft_event) & 0xFFFFFFFFULL;
    return static_cast<std::int64_t>(std::uint64_t{answer} | std::uint64_t{who} << 8 | p << 16 | e << 32);
}
constexpr std::uint8_t ask_answer_of(std::int64_t v) noexcept { return static_cast<std::uint8_t>(v & 0xFF); }
constexpr std::uint8_t ask_who_of(std::int64_t v) noexcept { return static_cast<std::uint8_t>((v >> 8) & 0xFF); }
constexpr std::int32_t ask_permille_of(std::int64_t v) noexcept { return static_cast<std::int32_t>((v >> 16) & 0xFFFF); }
// The answer of a house to an order 801 (P774, P445): yes, or the reason of
// its no (the text says it).
inline constexpr std::uint8_t kRoleYes = 0;
inline constexpr std::uint8_t kRoleIll = 1;       // in bed
inline constexpr std::uint8_t kRoleBaby = 2;      // late pregnancy or a baby at the breast
inline constexpr std::uint8_t kRoleNoArms = 3;    // small children and nobody else of age at home
inline constexpr std::uint8_t kRoleRather = 4;    // the draw of the house's trust
// P1093: the night watch never to a mother of a late pregnancy, just after
// giving birth or with a baby at the breast (the text says which, Q13).
inline constexpr std::uint8_t kRoleExpecting = 5;  // late pregnancy
inline constexpr std::uint8_t kRoleBirth = 6;      // postpartum
// Why someone cannot go with a party today (ConflictSystem::go_block; P1091).
inline constexpr std::uint8_t kGoes = 0;
inline constexpr std::uint8_t kGoWounded = 1;
inline constexpr std::uint8_t kGoBed = 2;
inline constexpr std::uint8_t kGoTired = 3;
inline constexpr std::uint8_t kGoNotParty = 4;     // not a man of 16-45 of the castro, or a limp
}  // namespace chase_code

namespace conflict_value {
inline constexpr std::uint8_t kNoNeighbour = 0xFF;
// Moments (event 53 object).
inline constexpr std::uint8_t kM1 = 1;
inline constexpr std::uint8_t kM2 = 2;
inline constexpr std::uint8_t kM3 = 3;
inline constexpr std::uint8_t kClosed = 4;
// What an event 55 is.
inline constexpr std::uint8_t kReturned = 1;    // heads back to the house robbed
inline constexpr std::uint8_t kOffence = 2;     // the small head more of a compensation (P711)
inline constexpr std::uint8_t kPaid = 3;        // what a house of ours paid for a revenge (P715)
inline constexpr std::uint8_t kInside = 4;      // heads between two houses of ours (scale A, P726)
inline constexpr std::uint8_t kNoSite = 0xFF;
// The «site» of a cause-2 conflict that comes from an overdue debt (E2c, P1073),
// or from a common work shirked (dilema 202; no trigger yet).
inline constexpr std::uint8_t kSiteDebt = 0xFE;
inline constexpr std::uint8_t kSiteBuild = 0xFD;
// The origin of a cause-2 conflict «trabajo» (P1268): one definition for the
// texts, the talks and the criteria, read from the site the conflict keeps.
inline constexpr std::uint8_t kWorkTurns = 0;
inline constexpr std::uint8_t kWorkBuild = 1;
inline constexpr std::uint8_t kWorkDebt = 2;
constexpr std::uint8_t work_origin(std::uint8_t site) noexcept {
    return site == kSiteDebt ? kWorkDebt : site == kSiteBuild ? kWorkBuild : kWorkTurns;
}

// Event 67 value (ADR 0063 §12.1.2): cause (bits 0-7), site of zonas.json or
// feast index (8-15; kNoSite), complained (16), neighbour + 1 (24-31; 0 = a
// house of ours is offended), who did it (32-63; the herder, the man who
// offended, the dead of an inheritance, or 0).
constexpr std::int64_t grievance(std::uint8_t cause, std::uint8_t site, bool complained, std::uint8_t neighbour_plus_one,
                                 std::uint32_t who) noexcept {
    return static_cast<std::int64_t>(std::uint64_t{cause} | std::uint64_t{site} << 8 |
                                     std::uint64_t{complained ? 1U : 0U} << 16 | std::uint64_t{neighbour_plus_one} << 24 |
                                     std::uint64_t{who} << 32);
}
constexpr std::uint8_t grievance_cause(std::int64_t v) noexcept { return static_cast<std::uint8_t>(v & 0xFF); }
constexpr std::uint8_t grievance_site(std::int64_t v) noexcept {
    return static_cast<std::uint8_t>((static_cast<std::uint64_t>(v) >> 8) & 0xFF);
}
constexpr bool grievance_complained(std::int64_t v) noexcept { return ((static_cast<std::uint64_t>(v) >> 16) & 1U) != 0; }
constexpr std::uint8_t grievance_neighbour_plus_one(std::int64_t v) noexcept {
    return static_cast<std::uint8_t>((static_cast<std::uint64_t>(v) >> 24) & 0xFF);
}
constexpr std::uint32_t grievance_who(std::int64_t v) noexcept {
    return static_cast<std::uint32_t>(static_cast<std::uint64_t>(v) >> 32);
}

// Event 52 / 54 value: id (bits 0-31), cause (32-39), weight (40-43), scale
// (44-47), complainant neighbour + 1 (48-55; 0 = a house of ours), outcome
// (56-63; 54 only).
constexpr std::int64_t pack(std::uint32_t id, std::uint8_t cause, std::uint8_t weight, std::uint8_t scale,
                            std::uint8_t complainant_plus_one, std::uint8_t outcome) noexcept {
    return static_cast<std::int64_t>(std::uint64_t{id} | std::uint64_t{cause} << 32 |
                                     std::uint64_t{static_cast<std::uint8_t>(weight & 0xF)} << 40 |
                                     std::uint64_t{static_cast<std::uint8_t>(scale & 0xF)} << 44 |
                                     std::uint64_t{complainant_plus_one} << 48 | std::uint64_t{outcome} << 56);
}
constexpr std::uint32_t id_of(std::int64_t v) noexcept { return static_cast<std::uint32_t>(v & 0xFFFFFFFF); }
constexpr std::uint8_t outcome_of(std::int64_t v) noexcept {
    return static_cast<std::uint8_t>((static_cast<std::uint64_t>(v) >> 56) & 0xFF);
}
// Event 55 value: heads per species (8 bits each, bits 0-31), what (32-39),
// heads missing (40-47), conflict id low 16 bits (48-63).
constexpr std::int64_t pack_heads(const std::array<std::int32_t, food_code::kSpecies>& heads, std::uint8_t what,
                                  std::int32_t missing, std::uint32_t id) noexcept {
    std::uint64_t v = 0;
    for (std::size_t k = 0; k < food_code::kSpecies; ++k) {
        const std::int32_t n = heads[k] < 0 ? 0 : heads[k] > 255 ? 255 : heads[k];
        v |= static_cast<std::uint64_t>(n) << (8 * k);
    }
    const std::int32_t m = missing < 0 ? 0 : missing > 255 ? 255 : missing;
    return static_cast<std::int64_t>(v | std::uint64_t{what} << 32 | static_cast<std::uint64_t>(m) << 40 |
                                     std::uint64_t{id & 0xFFFF} << 48);
}
// Event 69 (ADR 0063 §18.9): what happened to a warning (bits 0-7), the
// ladder's kind (8-15; when warned, or when it ended), the warning's number
// (16-31, low 16 bits) and the days from the ladder's last step (32-63; to
// the warning or to the leaving).
inline constexpr std::uint8_t kWarned = 0;   // the house talks of leaving
inline constexpr std::uint8_t kWarnLeft = 1;  // and leaves (the second way of «se va», P943)
inline constexpr std::uint8_t kWarnDropped = 2;  // the next season it stays: the draw, the ladder gone or an exclusion
inline constexpr std::uint8_t kWarnPeace = 3;    // a peace between the two houses cut it (P944)
inline constexpr std::uint8_t kWarnGone = 4;     // one of the two houses is no longer in the castro
constexpr std::int64_t warning(std::uint8_t phase, std::uint8_t kind, std::uint32_t number, std::int64_t days) noexcept {
    const std::uint64_t d = days < 0 ? 0 : days > 0x7FFFFFFF ? 0x7FFFFFFFULL : static_cast<std::uint64_t>(days);
    return static_cast<std::int64_t>(std::uint64_t{phase} | std::uint64_t{kind} << 8 | std::uint64_t{number & 0xFFFFU} << 16 |
                                     d << 32);
}
constexpr std::uint8_t warning_phase(std::int64_t v) noexcept { return static_cast<std::uint8_t>(v & 0xFF); }
constexpr std::uint8_t warning_kind(std::int64_t v) noexcept {
    return static_cast<std::uint8_t>((static_cast<std::uint64_t>(v) >> 8) & 0xFF);
}
constexpr std::uint32_t warning_number(std::int64_t v) noexcept {
    return static_cast<std::uint32_t>((static_cast<std::uint64_t>(v) >> 16) & 0xFFFF);
}
constexpr std::int64_t warning_days(std::int64_t v) noexcept { return static_cast<std::int64_t>(static_cast<std::uint64_t>(v) >> 32); }
}  // namespace conflict_value

// 0085 §3 (conflictos.md §17.4-§17.5, P1413-P1417): what the castro knows
// of a theft against us, apart from the truth the core keeps.
namespace theft_code {
// What the castro knows (event 121).
inline constexpr std::uint8_t kKnown = 0;      // «sabido»
inline constexpr std::uint8_t kSuspected = 1;  // «sospecha»
inline constexpr std::uint8_t kUnknown = 2;    // «no se sabe»
// How it got there (event 121).
inline constexpr std::uint8_t kHowTrail = 0;     // the trail goes to one neighbour only
inline constexpr std::uint8_t kHowCaught = 1;    // the party faced them
inline constexpr std::uint8_t kHowProof = 2;     // the beast seen in their castro, or their herd shown with it
inline constexpr std::uint8_t kHowNarrowed = 3;  // the clues leave one neighbour
inline constexpr std::uint8_t kHowRain = 4;      // the rain wiped the trail
inline constexpr std::uint8_t kHowRiver = 5;     // the trail is lost in the river
inline constexpr std::uint8_t kHowNoTrail = 6;   // nobody followed it
inline constexpr std::uint8_t kHowSeveral = 7;   // the trail goes towards several
inline constexpr std::uint8_t kHowClue = 8;      // a clue
inline constexpr std::uint8_t kHowCleared = 9;   // a neighbour cleared
inline constexpr std::uint8_t kHowUnread = 0xFF; // TheftCase::dawn of a game saved before the eighth part
// The clues (event 122).
inline constexpr std::uint8_t kClueTrail = 0;   // a direction
inline constexpr std::uint8_t kClueNight = 1;   // «no hablaban como los de aquí»
inline constexpr std::uint8_t kClueDay = 2;     // someone saw the cattle pass (a direction, or a name)
inline constexpr std::uint8_t kClueHerd = 3;    // the beast seen: the proof
inline constexpr std::uint8_t kClueRumour = 4;  // what is said
// P1432: «hablaban como los de aquí», the contrary of kClueNight. Both are
// weak (weight 1 to the side they point at, nobody struck off the list) and
// wrong in the dark with testigo_noche_falla, in both directions.
inline constexpr std::uint8_t kClueNightLocal = 5;
// The phase of a case.
inline constexpr std::uint8_t kOpen = 0;
inline constexpr std::uint8_t kLetBe = 1;   // «lo damos por perdido»: only the beast seen can still come
inline constexpr std::uint8_t kClosed = 2;
// Why a case closed (event 125).
inline constexpr std::uint8_t kEndKnown = 0;      // known: the claim goes on
inline constexpr std::uint8_t kEndBack = 1;       // nothing more to claim (all back, or the claim closed)
inline constexpr std::uint8_t kEndCeded = 2;      // accused without proof, they gave something back
inline constexpr std::uint8_t kEndExpired = 3;    // investigacion_dias: the beast is no longer known
inline constexpr std::uint8_t kEndLetBe = 4;      // dropped (the case stays as kLetBe until it expires)
// An accusation (event 123).
inline constexpr std::uint8_t kDenied = 0;   // they deny and swear (it was them, or not)
inline constexpr std::uint8_t kCeded = 1;    // it was them: «tomad esto, y que no se hable más»
inline constexpr std::uint8_t kFalse = 2;    // it was not them: an offence of ours (only the core knows)
// Asking to see their herd (event 124).
inline constexpr std::uint8_t kRefused = 0;  // «nadie viene a mirar lo nuestro»
inline constexpr std::uint8_t kFound = 1;    // the beast is there: proof
inline constexpr std::uint8_t kClean = 2;    // not there: cleared
// Order 826 p0 and 827 p0 for a theft (0 is the El común stage 5, not yet).
inline constexpr std::int64_t kAskShowHerd = 1;
inline constexpr std::int64_t kLetBeCase = 1;
// What the one who went to ask brings back (event 130, P1443).
inline constexpr std::uint8_t kAskSeen = 0;     // the beast seen in their herd: the proof
inline constexpr std::uint8_t kAskNoNew = 1;    // «allí dicen que no ha entrado ganado nuevo» (weak, for them)
inline constexpr std::uint8_t kAskNothing = 2;  // «allí nadie sabe nada»
// Event 121 value: state (bits 0-3), how (4-11), suspects mask (16-31), the
// case number (32-63). Subject the house robbed, object the neighbour known
// (kNoNeighbour if not known: the truth is never in it otherwise).
constexpr std::int64_t knowledge_value(std::uint8_t state, std::uint8_t how, std::uint16_t suspects,
                                       std::uint32_t number) noexcept {
    return static_cast<std::int64_t>(std::uint64_t{state & 0xFU} | std::uint64_t{how} << 4 |
                                     std::uint64_t{suspects} << 16 | std::uint64_t{number} << 32);
}
constexpr std::uint8_t state_of(std::int64_t v) noexcept { return static_cast<std::uint8_t>(v & 0xF); }
constexpr std::uint8_t how_of(std::int64_t v) noexcept { return static_cast<std::uint8_t>((v >> 4) & 0xFF); }
constexpr std::uint16_t suspects_of(std::int64_t v) noexcept { return static_cast<std::uint16_t>((v >> 16) & 0xFFFF); }
constexpr std::uint32_t number_of(std::int64_t v) noexcept {
    return static_cast<std::uint32_t>(static_cast<std::uint64_t>(v) >> 32);
}
// Event 122 value: the clue (0-3), its weight (4-7), it cuts the time (8),
// the suspects mask after it (16-31), the case number (32-63). Subject the
// house robbed, object the neighbour it names (kNoNeighbour: a direction).
// Events 123-125 value: what (0-7), before a mediator (8), the case (32-63).
constexpr std::int64_t clue_value(std::uint8_t clue, std::uint8_t weight, bool cuts, std::uint16_t suspects,
                                  std::uint32_t number) noexcept {
    return static_cast<std::int64_t>(std::uint64_t{clue & 0xFU} | std::uint64_t{weight & 0xFU} << 4 |
                                     std::uint64_t{cuts ? 1U : 0U} << 8 | std::uint64_t{suspects} << 16 |
                                     std::uint64_t{number} << 32);
}
constexpr std::uint8_t clue_of(std::int64_t v) noexcept { return static_cast<std::uint8_t>(v & 0xF); }
constexpr std::uint8_t clue_weight_of(std::int64_t v) noexcept { return static_cast<std::uint8_t>((v >> 4) & 0xF); }
constexpr bool clue_cuts_of(std::int64_t v) noexcept { return ((v >> 8) & 1) != 0; }
constexpr std::int64_t act_value(std::uint8_t what, std::uint32_t number) noexcept {
    return static_cast<std::int64_t>(std::uint64_t{what} | std::uint64_t{number} << 32);
}
constexpr std::uint8_t act_of(std::int64_t v) noexcept { return static_cast<std::uint8_t>(v & 0xFF); }
// Going to their castro (conflictos.md §17.3.3, P1412; order 804). The answer
// of the house robbed (event 127):
inline constexpr std::uint8_t kRaidYes = 0;
inline constexpr std::uint8_t kRaidRather = 1;    // the draw: «no quieren»
inline constexpr std::uint8_t kRaidWeak = 2;      // the draw, and their castro is stronger than the party
inline constexpr std::uint8_t kRaidCautious = 3;  // the draw, with a cautious head
// What happened (event 128).
inline constexpr std::uint8_t kRaidGaveBack = 0;  // they gave it back on seeing them come in earnest
inline constexpr std::uint8_t kRaidClash = 1;     // their castro defended it: the clash (64) follows
inline constexpr std::uint8_t kRaidNobody = 2;    // fewer than two could still go that day
inline constexpr std::uint8_t kRaidNothing = 3;   // nothing left to claim that day
// Why an order 804 cannot be given (ConflictSystem::raid_block; one
// definition for the core and the text).
inline constexpr std::uint8_t kRaidCan = 0;
inline constexpr std::uint8_t kRaidNoCase = 1;       // the house robbed is not of the castro any more
inline constexpr std::uint8_t kRaidNotKnown = 2;     // not known who it was (with a suspicion, accuse: P1433)
inline constexpr std::uint8_t kRaidFar = 3;          // outsiders, or a castro of scale C: days away
inline constexpr std::uint8_t kRaidLate = 4;         // past ir_su_castro_dias
inline constexpr std::uint8_t kRaidNothingLeft = 5;  // nothing to claim (all back, or the claim closed)
inline constexpr std::uint8_t kRaidDone = 6;         // asked or gone already (once a case)
// TheftCase::raid.
inline constexpr std::uint8_t kRaidNone = 0;
inline constexpr std::uint8_t kRaidStayed = 1;   // the house alone did not go (P1412): an 804 may still ask
inline constexpr std::uint8_t kRaidRefused = 2;  // the house said no to the 804
inline constexpr std::uint8_t kRaidPlanned = 3;  // going (its Raid in raids())
inline constexpr std::uint8_t kRaidWent = 4;     // gone (its event 128 says how)
// Event 127 value: the answer (bits 0-3), ordered (4), the chance of yes in
// thousandths (16-31), the case number (32-63).
constexpr std::int64_t raid_answer_value(std::uint8_t answer, bool ordered, std::int32_t permille, std::uint32_t number) noexcept {
    const std::uint64_t p = permille < 0 ? 0 : permille > 1000 ? 1000 : static_cast<std::uint64_t>(permille);
    return static_cast<std::int64_t>(std::uint64_t{answer & 0xFU} | std::uint64_t{ordered ? 1U : 0U} << 4 | p << 16 |
                                     std::uint64_t{number} << 32);
}
// Event 128 value: what happened (bits 0-3), ordered (4), how many went
// (8-15), the case number (32-63).
constexpr std::int64_t raid_value(std::uint8_t outcome, bool ordered, std::int32_t went, std::uint32_t number) noexcept {
    const std::uint64_t n = went < 0 ? 0 : went > 255 ? 255 : static_cast<std::uint64_t>(went);
    return static_cast<std::int64_t>(std::uint64_t{outcome & 0xFU} | std::uint64_t{ordered ? 1U : 0U} << 4 | n << 8 |
                                     std::uint64_t{number} << 32);
}
constexpr std::uint8_t raid_what_of(std::int64_t v) noexcept { return static_cast<std::uint8_t>(v & 0xF); }  // the answer, or what happened
constexpr bool raid_ordered_of(std::int64_t v) noexcept { return ((v >> 4) & 1) != 0; }
constexpr std::int32_t raid_permille_of(std::int64_t v) noexcept { return static_cast<std::int32_t>((v >> 16) & 0xFFFF); }
constexpr std::int32_t raid_went_of(std::int64_t v) noexcept { return static_cast<std::int32_t>((v >> 8) & 0xFF); }
// TheftCase::rain.
inline constexpr std::uint8_t kRainNight = 1;    // it rained the night of the theft
inline constexpr std::uint8_t kRainMorning = 2;  // it rained the morning after
}  // namespace theft_code

// A theft against us as the castro knows it (0085; the block's seventh part).
struct TheftCase {
    std::uint32_t number = 0;           // 1, 2, ... in the game (never reused)
    std::int64_t origin = -1;           // index of the event 62
    std::int64_t day = 0;               // the night of the theft
    PersonId house = kNobody;           // the house robbed (as the conflicts name it)
    std::uint8_t thief = 0;             // the truth (never shown unless known)
    std::uint32_t conflict = 0;         // the claim (0: none, or it joined another)
    std::uint8_t state = theft_code::kUnknown;
    std::uint8_t phase = theft_code::kOpen;
    bool night_rain = false;            // rain the night of the theft (read that day) or the next morning (at dawn)
    bool proof = false;                 // known with proof (P1415: «prueba»)
    bool lied = false;                  // accused, denied and then proof («mintieron»)
    bool ordered = false;               // the player gave an order on it (no P1417 then)
    std::uint16_t suspects = 0;         // neighbours still suspected (bit = code)
    std::uint16_t accused = 0;          // neighbours accused (828)
    std::uint16_t shown = 0;            // neighbours asked to show their herd (826)
    std::array<std::uint8_t, neighbour_code::kCount> weight{};  // the suspicion of each
    std::uint8_t asked = conflict_value::kNoNeighbour;  // 829: where it was asked
    std::int64_t asked_until = -1;
    std::int64_t closed = -1;
    std::uint8_t dawn = theft_code::kHowUnread;  // the trail at dawn (P1447; the eighth part)
    // The ninth part (P1412 and the C interface of U3c): the rain of the night
    // and of the morning after apart (theft_code::kRain...; night_rain is
    // either), and going to their castro (theft_code::kRaidNone...).
    std::uint8_t rain = 0;
    std::uint8_t raid = theft_code::kRaidNone;
    friend bool operator==(const TheftCase&, const TheftCase&) = default;
};

// Going to their castro (P1412; the block's ninth part): the party out on
// `day` (morning and afternoon), resolved at the end of that day.
struct Raid {
    std::int64_t day = 0;
    std::uint32_t number = 0;          // the case
    PersonId leader = kNobody;
    std::vector<PersonId> members;     // in the order they were chosen
    bool ordered = false;              // an order 804 (else the house alone)
    friend bool operator==(const Raid&, const Raid&) = default;
};

// An order 829 (0085, P1414): who goes to ask, and on what day (the agenda
// sends them out that day).
struct AskAround {
    PersonId person = kNobody;
    std::int64_t day = 0;
    std::uint32_t number = 0;                              // the case (P1443; the eighth part)
    std::uint8_t neighbour = conflict_value::kNoNeighbour;  // where they ask
    friend bool operator==(const AskAround&, const AskAround&) = default;
};

// A house of ours and the heads at stake that belong to it (P467).
struct ConflictClaim {
    PersonId house = kNobody;
    std::array<std::int32_t, food_code::kSpecies> heads{};
    friend bool operator==(const ConflictClaim&, const ConflictClaim&) = default;
};

struct Conflict {
    std::uint32_t id = 0;
    std::uint8_t cause = conflict_code::kCauseTheft;
    std::uint8_t scale = conflict_scale::kB;
    std::uint8_t weight = 2;
    std::uint8_t moment = conflict_value::kM1;     // the next one due, or kClosed
    std::uint8_t outcome = conflict_code::kOutcomes;  // when closed
    // The parties: a house of ours (`house`, kNobody between neighbours) and
    // a neighbour (`neighbour`), or two neighbours (`neighbour` the accused,
    // `complainant` the one who complains). `ours_complain`: the house of ours
    // complains (a theft), else the neighbour does (a revenge, or a cause
    // inside of scale B). Scale A (3b): `house` complains about `accused`,
    // two houses of ours (`neighbour` unused, 0).
    PersonId house = kNobody;
    PersonId accused = kNobody;
    PersonId who = kNobody;    // 3b: who did it (the herder, the man who offended, the dead of an inheritance)
    PersonId whom = kNobody;   // 3b: the man offended (insults)
    std::uint8_t site = conflict_value::kNoSite;  // 3b: the site of zonas.json, or the feast index (insults)
    std::uint8_t neighbour = 0;
    std::uint8_t complainant = conflict_value::kNoNeighbour;
    bool ours_complain = true;
    bool witnesses = false;
    std::uint8_t repeat = 0;      // earlier conflicts between the same parties within reincidencia_anios (capped 2)
    std::uint8_t mediator = conflict_value::kNoNeighbour;
    std::uint8_t chain = 1;       // links of its revenge chain (CF8)
    std::uint32_t root = 0;       // the first conflict of the chain
    std::uint32_t parent = 0;     // the conflict whose fight opened it (0: none)
    std::int64_t origin = -1;     // index in the event log of its origin (62, or the 54 of a fight)
    std::int64_t opened = 0;
    std::int64_t due = 0;
    std::int64_t closed = -1;
    std::vector<ConflictClaim> claims;  // thefts from us: heads stolen by house
    std::array<std::int32_t, food_code::kSpecies> returned{};  // heads back (the offence's head apart)
    std::array<std::int32_t, food_code::kSpecies> offence{};   // the small head of a compensation
    std::array<std::int32_t, food_code::kSpecies> paid{};      // a revenge's payment
    std::int32_t missing = 0;     // heads of the payment nobody could pay (P721)
    // Stage 4a (the block's third part).
    std::array<std::int32_t, food_code::kSpecies> chased{};  // heads back with the chase (out of the claims)
    bool talked = false;          // factor «hablado» (P765)
    std::uint8_t thieves = 0;     // a thief's death: 1 caught at night («robaban»), 2 later («robaban_tarde», P784)
    bool life = false;            // the account of a life (weight 4, P771)
    // QA 1 of 3b (the block's fourth part): it faded away by the weight of a
    // fight the pair could not have (P802), not by its own.
    bool quelled = false;
    // Heads stolen: those still claimed and those the chase brought back.
    std::array<std::int32_t, food_code::kSpecies> stolen() const noexcept {
        std::array<std::int32_t, food_code::kSpecies> out = chased;
        for (const ConflictClaim& c : claims) {
            for (std::size_t k = 0; k < out.size(); ++k) out[k] += c.heads[k];
        }
        return out;
    }
    bool open() const noexcept { return moment != conflict_value::kClosed; }
    bool inside() const noexcept { return scale == conflict_scale::kA; }
    friend bool operator==(const Conflict&, const Conflict&) = default;
};

// A part of the distrust between two parties (P713): `amount` that falls in
// a straight line from `from` to 0 at `until`.
struct Grudge {
    std::uint8_t a = conflict_value::kNoNeighbour;  // kNoNeighbour = our castro
    std::uint8_t b = 0;
    std::int32_t amount = 0;
    std::int64_t from = 0;
    std::int64_t until = 0;
    std::uint32_t conflict = 0;
    friend bool operator==(const Grudge&, const Grudge&) = default;
};

// The distrust between two houses of ours (P713, 3b): like Grudge, by the
// houses that give them their name (`a` < `b`).
struct HouseGrudge {
    PersonId a = kNobody;
    PersonId b = kNobody;
    std::int32_t amount = 0;
    std::int64_t from = 0;
    std::int64_t until = 0;
    std::uint32_t conflict = 0;
    friend bool operator==(const HouseGrudge&, const HouseGrudge&) = default;
};

// A house set aside (P728) until `until`; its members of the last day.
struct SetAside {
    PersonId house = kNobody;
    std::int64_t until = 0;
    std::uint32_t conflict = 0;
    std::vector<PersonId> members;  // ascending
    friend bool operator==(const SetAside&, const SetAside&) = default;
};

// A boundary marked again (deslinde, P726): the pair does not quarrel over
// the borders of `site` until `until`. `b` = kNobody with a neighbour.
struct Boundary {
    PersonId a = kNobody;
    PersonId b = kNobody;
    std::uint8_t neighbour = conflict_value::kNoNeighbour;
    std::uint8_t site = 0;
    std::int64_t until = 0;
    friend bool operator==(const Boundary&, const Boundary&) = default;
};

// An account left open by a break (P714), until `until`.
struct OpenAccount {
    std::uint8_t a = conflict_value::kNoNeighbour;
    std::uint8_t b = 0;
    std::int64_t until = 0;
    friend bool operator==(const OpenAccount&, const OpenAccount&) = default;
};

// QA 1 of 3b (ADR 0063 §18.1): the last fight between two houses of ours
// (P802), by the houses that give them their name (`a` < `b`).
struct PairFight {
    PersonId a = kNobody;
    PersonId b = kNobody;
    std::int64_t day = 0;
    friend bool operator==(const PairFight&, const PairFight&) = default;
};

// The ladder of «se va» between two houses of ours (ADR 0063 §18.6,
// P934-P936): a fact of what passed between them, not today's distrust.
namespace ladder_kind {
inline constexpr std::uint8_t kNone = 0;
inline constexpr std::uint8_t kBreak = 1;     // a break of another conflict between them
inline constexpr std::uint8_t kTwoSteps = 2;  // two fights or set-asides of different conflicts
}  // namespace ladder_kind
struct Ladder {
    std::uint8_t kind = ladder_kind::kNone;
    std::int64_t last_step = -1;  // the day the last step that counts was closed
    bool open() const noexcept { return kind != ladder_kind::kNone; }
};

// The leaving announced (ADR 0063 §18.9, P942-P946): the house `house`
// talks of leaving because of `other` (both as the conflicts name them),
// since `day`, with the ladder's `last_step` (ripe) of that day. `members`
// and `others`, the two houses that day (ascending), find them if the people
// who name them die or move. At most one a house; the block's fifth part.
struct LeaveWarning {
    std::uint32_t number = 0;          // 1, 2, ... in the game (never reused)
    PersonId house = kNobody;
    PersonId other = kNobody;
    std::int64_t day = 0;
    std::int64_t last_step = 0;
    std::uint8_t kind = ladder_kind::kNone;
    std::vector<PersonId> members;
    std::vector<PersonId> others;
    friend bool operator==(const LeaveWarning&, const LeaveWarning&) = default;
};

// QA 1 of 3b: someone (or a house) marked until a day: the man who offended
// at a feast (P803), the house whose herder was seen in a field (P804).
struct DayMark {
    PersonId who = kNobody;
    std::int64_t until = 0;
    friend bool operator==(const DayMark&, const DayMark&) = default;
};

// Mediar y zanjar (ADR 0104; dominar-el-castro.md §3.3-§3.4, P1837-P1839):
// the player's word in a dispute inside (scale A).
namespace plea_code {
// What (event 56, PleaAct::what).
inline constexpr std::uint8_t kMediate = 0;  // order 820
inline constexpr std::uint8_t kSettle = 1;   // order 824
// The side of a mediation (820 p0).
inline constexpr std::uint8_t kSideNone = 0;
inline constexpr std::uint8_t kSideComplainant = 1;  // the house that complains (`house`)
inline constexpr std::uint8_t kSideAccused = 2;      // the house pointed at (`accused`)
// The arrangement of a settlement (824 p0).
inline constexpr std::uint8_t kArrangeCompensate = 0;  // the usual compensation of the weight, paid by the accused
inline constexpr std::uint8_t kArrangeBoundary = 1;    // the boundary marked again (borders only)
inline constexpr std::uint8_t kArrangePardon = 2;      // forgiven without payment (weight 1-2)
// The result (event 56).
inline constexpr std::uint8_t kPending = 0;    // applied today, resolved this evening
inline constexpr std::uint8_t kPeace = 1;      // mediated: closed in peace (fade, agreement, compensation, oath)
inline constexpr std::uint8_t kFailed = 2;     // mediated: it went on, or ended in a fight, a break, shunning, leaving
inline constexpr std::uint8_t kSettled = 3;    // both houses accepted: closed «zanjado»
inline constexpr std::uint8_t kRefusedA = 4;   // the house that complains refused: the next moment
inline constexpr std::uint8_t kRefusedB = 5;   // the house pointed at refused
// Why an order cannot be given (plea_block; one definition for the core and the text).
inline constexpr std::uint8_t kCan = 0;
inline constexpr std::uint8_t kNoDispute = 1;    // not a dispute inside, or already closed
inline constexpr std::uint8_t kMoment = 2;       // mediating only in M1 or M2
inline constexpr std::uint8_t kDone = 3;         // mediated in this moment, or settled once already
inline constexpr std::uint8_t kNoCommand = 4;    // no command in this game (prestige off)
inline constexpr std::uint8_t kRank = 5;         // giving the reason needs «Te escuchan»; settling, «Te siguen»
inline constexpr std::uint8_t kPrestige = 6;     // not enough prestige to settle
inline constexpr std::uint8_t kMourning = 7;     // one of the houses in its first day of mourning: tomorrow
inline constexpr std::uint8_t kArrangement = 8;  // that arrangement does not fit (boundary without borders, pardon over weight 2)
// Event 56 value: what (bits 0-3), side or arrangement (4-7), result (8-15),
// the moment it was given in (16-23), the prestige change + 128 (24-31; 128
// none), the trust change of the house that loses it + 128 (32-39).
constexpr std::int64_t intervention_value(std::uint8_t what, std::uint8_t how, std::uint8_t result, std::uint8_t moment,
                                          std::int32_t prestige, std::int32_t trust) noexcept {
    const auto b = [](std::int32_t v) { return static_cast<std::uint64_t>(std::clamp(v + 128, 0, 255)); };
    return static_cast<std::int64_t>(std::uint64_t{what & 0xFU} | std::uint64_t{how & 0xFU} << 4 | std::uint64_t{result} << 8 |
                                     std::uint64_t{moment} << 16 | b(prestige) << 24 | b(trust) << 32);
}
constexpr std::uint8_t what_of(std::int64_t v) noexcept { return static_cast<std::uint8_t>(v & 0xF); }
constexpr std::uint8_t how_of(std::int64_t v) noexcept { return static_cast<std::uint8_t>((v >> 4) & 0xF); }
constexpr std::uint8_t result_of(std::int64_t v) noexcept { return static_cast<std::uint8_t>((v >> 8) & 0xFF); }
constexpr std::uint8_t moment_of(std::int64_t v) noexcept { return static_cast<std::uint8_t>((v >> 16) & 0xFF); }
constexpr std::int32_t prestige_of(std::int64_t v) noexcept { return static_cast<std::int32_t>((v >> 24) & 0xFF) - 128; }
constexpr std::int32_t trust_of(std::int64_t v) noexcept { return static_cast<std::int32_t>((v >> 32) & 0xFF) - 128; }
}  // namespace plea_code

// An order 820 or 824 applied (the block's tenth part; kept, they say what was
// done in each moment). The day is the one it applied on: its evening is the meeting.
struct PleaAct {
    std::uint32_t conflict = 0;
    std::int64_t day = 0;
    std::uint8_t what = plea_code::kMediate;
    std::uint8_t how = 0;          // the side, or the arrangement
    std::uint8_t moment = 0;       // the conflict's moment due when given (conflict_value::kM1...)
    std::uint8_t result = plea_code::kPending;
    std::uint8_t rank = 0;         // prestige_code rank that day (the mediation's factor)
    PersonId host = kNobody;       // who mediates in the scene (P1840; kNobody: the croa)
    std::int32_t prestige = 0;     // what it moved (+ gain, - loss)
    std::int32_t trust = 0;        // the trust the other house lost (side), or the one that refused
    PersonId lost = kNobody;       // that house (a member)
    friend bool operator==(const PleaAct&, const PleaAct&) = default;
};

// A party prepared for the day after a theft against us (stage 4a, §16.1.3).
struct Chase {
    std::int64_t theft_day = 0;       // the night of the theft (D); the party is out on D+1
    std::int64_t origin = -1;         // index of the event 62
    PersonId house = kNobody;         // the house robbed
    std::uint8_t neighbour = 0;
    std::array<std::int32_t, food_code::kSpecies> heads{};
    std::uint8_t thieves = 2;
    bool heard = false;
    std::uint8_t mode = chase_code::kLeave;
    std::uint8_t encounter = chase_code::kUnsaid;  // the order 803, or kUnsaid
    std::uint8_t dropped = chase_code::kUnsaid;    // 0085: the 803 kLetRun / kGoAfter, or kUnsaid (the seventh part)
    std::uint8_t gather = 0;          // the N of an order 802 (0: juntar_defecto)
    bool ordered = false;             // the mode came from an order 802
    bool can = false;                 // at least two could go
    PersonId leader = kNobody;
    std::vector<PersonId> members;    // who goes, in the order they were chosen
    std::uint8_t delay = 0;           // slots of advantage (0 at night)
    std::uint8_t slots = 0;           // slots of D+1 out (bit 0 morning, 1 afternoon)
    friend bool operator==(const Chase&, const Chase&) = default;
};

// A wound of today (stage 4a): the needs take it the next morning.
struct WoundOut {
    PersonId person = kNobody;
    std::uint8_t type = 0;            // war_code::kBlow...
    std::int32_t days = 0;            // until healed (or until death)
    std::int32_t bed_days = 0;        // in bed the first days
    bool infected = false;
    std::int64_t die_day = -1;        // the morning the demography records the death; -1 none
    std::uint32_t conflict = 0;
    friend bool operator==(const WoundOut&, const WoundOut&) = default;
};

// A mortal wound still waiting for its death (stage 4a): who opens the account.
struct MortalWound {
    PersonId person = kNobody;
    std::uint8_t neighbour = conflict_value::kNoNeighbour;  // who wounded them (kNoNeighbour: a house of ours)
    PersonId other = kNobody;         // the house of ours on the other side (scale A)
    std::int64_t die_day = 0;
    std::uint32_t conflict = 0;       // where it happened
    friend bool operator==(const MortalWound&, const MortalWound&) = default;
};

class ConflictSystem final : public System {
public:
    ConflictSystem(ConflictData data, const FoodSystem* food, const NeighbourSystem* neighbours,
                   const AssemblySystem* assembly, const DemographySystem* demography);

    std::string_view name() const noexcept override { return "conflicts"; }
    void on_day(World& world) override;
    bool has_state() const noexcept override { return enabled_; }

    // Switches the conflicts of `settlement` on (the food must be on there;
    // with the neighbours on, their castro). `old_castro` is where a house
    // goes when it leaves (P729; kNoSettlement: nobody leaves). False if
    // already on.
    bool enable(World& world, SettlementId settlement, SettlementId old_castro = kNoSettlement);
    // What 3b reads (owned by the same world, may be null): today's plan and
    // houses, the zones' sites, who is led in Una vida, who is in bed.
    void set_agenda(const AgendaSystem* agenda) noexcept { agenda_ = agenda; }
    void set_zones(const ZonesSystem* zones) noexcept { zones_ = zones; }
    void set_life(const LifeSystem* life) noexcept { life_ = life; }
    void set_needs(const NeedsSystem* needs) noexcept { needs_ = needs; }
    // CF18 (ADR 0094; may be null): a wedding of one of ours with a neighbour
    // (event 60 of the dawn) closes the greatest living grudge of weight <= 3
    // between our castro and it (never an account of a life: C2 of Iria).
    void set_weddings(const WeddingsSystem* weddings) noexcept { weddings_ = weddings; }
    // The conflict weight of a grudge (its conflict's; 1 without one): the one rule.
    std::uint8_t grudge_weight(const Grudge& g) const noexcept;
    void set_skills(const SkillsSystem* skills) noexcept { skills_ = skills; }
    // QA 1 of 3b (P805): the own hut counts as days given.
    void set_construction(const ConstructionSystem* construction) noexcept { construction_ = construction; }
    bool enabled() const noexcept { return enabled_; }
    SettlementId settlement() const noexcept { return settlement_; }
    // Where a house goes when it leaves (P729; kNoSettlement: nobody leaves).
    SettlementId old_castro() const noexcept { return old_castro_; }

    // ---- stage 4a (ADR 0063 §16.1), only with the neighbours on.
    bool defence_on() const noexcept;
    // The war data of the neighbours (nullptr without them): the needs read the wounds' work.
    const WarData* war() const noexcept;
    // Orders 802 (target the house robbed or 0; p0 chase_code::kNow, kGather or
    // kLeave, p1 how many for kGather) and 803 (target the house or 0; p0
    // kFight, kTalk, kScare or kLetGo if they stand; kLetRun or kGoAfter if
    // they drop the cattle and run, 0085), of the day after the theft.
    OrderResult on_order(World& world, const Order& order) override;
    // The parties prepared: those with theft_day == today - 1 are out today.
    std::span<const Chase> chases() const noexcept { return chases_; }
    // The slots of `day` the castro is «En peligro» (bit 0 morning, 1
    // afternoon): the stance, or the party out after a warning at night.
    std::uint8_t danger_mask(std::int64_t day) const noexcept;
    // Whether the agenda puts a night watch today («Atentos», P778).
    bool lookout() const noexcept;
    // The slots of `day` `id` is out with a party (0 none).
    std::uint8_t party_slots(PersonId id, std::int64_t day) const noexcept;
    // Whether `id` went out at night with a party out on `day` (the needs).
    bool night_out(PersonId id, std::int64_t day) const noexcept;
    // The wounds of outputs_day() (the needs take them the next morning).
    std::span<const WoundOut> wounds() const noexcept { return wounds_; }
    // Whom the demography records dead of a wound this morning: those of
    // yesterday's clash who died on the way or the next day.
    void dying_today(std::int64_t today, std::vector<PersonId>& out) const;
    // Theirs dead of a wound on outputs_day(), by neighbour (their size, §16.1.8).
    std::span<const std::int32_t> neighbour_deaths() const noexcept { return neighbour_deaths_; }
    // P767: an open revenge against us or an open account of a break with us.
    bool motive_open() const noexcept { return motive_open_; }
    // P768: a revenge against us opened on `day` (read from its events 52).
    bool revenge_against_us_on(const World& world, std::int64_t day) const;
    std::span<const MortalWound> mortal() const noexcept { return mortal_; }
    // The strength of each party of `c` as M1-M3 weigh it (P772): the one that
    // complains first. Read-only.
    std::pair<Fixed, Fixed> strengths(const World& world, const Conflict& c) const;

    // ---- stage 4b (ADR 0063 §16.2.2-3; P774, P775), only with the neighbours on.
    // The command (may be null): «Te siguen» gives a role without an errand.
    void set_prestige(const PrestigeSystem* prestige) noexcept { prestige_ = prestige; }
    // A role given with an order 801 (target the person, p0 war_code::kRole...,
    // or war_code::kRoles to go back to the default). Kept until the person
    // dies or leaves the castro.
    struct RoleSet {
        PersonId person = kNobody;
        std::uint8_t role = 0;
        friend bool operator==(const RoleSet&, const RoleSet&) = default;
    };
    std::span<const RoleSet> roles_given() const noexcept { return roles_; }
    // The role given to a person, or war_code::kRoles if none.
    std::uint8_t role_given(PersonId id) const noexcept;
    // Whether a person is of a role by default, by the ages of guerra.json
    // (G1, P774): los que salen, men of 16-45 who can go (a limp cannot);
    // vigías, by lookout_age. The other roles are of one person each
    // (plan()) or wait for G3.
    bool default_role(const World& world, PersonId id, std::uint8_t role) const;
    // The ages of the vigías by default (guerra.md §4.2, P1316): from the
    // edad_min of «vigias» to pedir_joven_max, or vigias_mayores_edad and
    // over. One definition for the plan and the night watch of the agenda.
    bool lookout_age(std::int64_t age) const noexcept;
    // The plan as `plan` shows it: the people of each role, each person in
    // one role (the given one; else encabeza, cura and aviso of one person
    // each, los que salen, vigías). Read-only.
    std::array<std::vector<PersonId>, war_code::kRoles> plan(const World& world) const;
    // What the house of `id` answers today to an order 801 putting them in
    // `role` (chase_code::kRoleYes...): the sure no's and the draw of its
    // trust (the zones' yes chance). One definition for the core and the text.
    std::uint8_t role_answer(const World& world, PersonId id, std::uint8_t role) const;
    // Whether an order 801 can put `id` in `role` at all (order_reason::kNone,
    // kInvalidTarget or kNotPossible: a woman or someone of 14-15 in los que
    // salen only by asking to go, stage 6; a limp never goes).
    std::uint32_t role_fits(const World& world, PersonId id, std::uint8_t role) const;
    // P1091-P1092 (§20.2): one definition for plan() and the party. Whether
    // `id` can go with a party today (chase_code::kGoes, or why not: the
    // conditions of §16.1.3); the given leader who can go; the leader by
    // default (of those who can go, a man of 25-45 with the most hunting and
    // no role other than los que salen, never `exclude`; on a tie, of the
    // house `robbed` (a household of the agenda; kNobody for the plan), then
    // the lowest id); and quien cura (given, else by default), who does not
    // go while two others can.
    std::uint8_t go_block(const World& world, PersonId id) const;
    // P1095 (§20.4): what the stop of a theft tells, read-only. The party an
    // order 802 would form today (as on_order does), the chance to catch the
    // thieves (the same function as the chase: delay, distance), the strength
    // ours / theirs without the draw (their hunting at its mean, no tiredness)
    // and the character of a leader (1 bold, 2 cautious, 0 neither; thirds
    // of the assembly's boldness, as the chase decides).
    Chase preview(const World& world, const Chase& base, std::uint8_t mode, std::uint8_t gather) const;
    // P1533: every party of base's night as that order would leave them (one
    // person, one party: who moves from one theft to the other).
    std::vector<Chase> preview_night(const World& world, const Chase& base, std::uint8_t mode, std::uint8_t gather) const;
    Fixed reach_of(const Chase& chase) const;
    Fixed strength_of(const Chase& chase) const;
    // 0085 (P1410): the chance the thieves caught drop the cattle and run,
    // with the strengths of each side.
    Fixed drop_chance(const Chase& chase, Fixed ours, Fixed theirs) const;
    std::uint8_t character(const World& world, PersonId id) const;
    PersonId given_leader(const World& world) const;
    // `among` (P1533): only of those (the party of one of two thefts tonight).
    PersonId default_leader(const World& world, PersonId robbed, PersonId exclude,
                            const std::vector<PersonId>* among = nullptr) const;
    PersonId healer(const World& world) const;
    // W12 (P775): who asked to go with a party and was told yes; they go with it.
    struct PartyAsk {
        std::int64_t theft_day = 0;
        std::int64_t origin = -1;
        PersonId who = kNobody;
        friend bool operator==(const PartyAsk&, const PartyAsk&) = default;
    };
    std::span<const PartyAsk> party_asks() const noexcept { return asks_; }

    // ---- 0085 §3, the theft by situation (conflictos.md §17.4-§17.5), only
    // with the neighbours on. The cases of the thefts against us, by number.
    std::span<const TheftCase> theft_cases() const noexcept { return cases_; }
    const TheftCase* theft_case(std::uint32_t number) const noexcept {
        return number >= 1 && number <= cases_.size() ? &cases_[number - 1] : nullptr;
    }
    // The open case of a house (the newest; nullptr if none). One definition
    // for the orders 826-829 with case 0 and the text.
    const TheftCase* open_case_of(PersonId house) const noexcept;
    // P1461: they were asked to show their herd in case `k` and refused (asked,
    // still suspected, the case not known through it). One definition for the
    // accusation and the text.
    static bool refused_to_show(const TheftCase& k, std::uint8_t neighbour) noexcept {
        return neighbour < 16 && (k.shown & (1U << neighbour)) != 0 && (k.suspects & (1U << neighbour)) != 0 &&
               !(k.state == theft_code::kKnown && k.proof && k.thief == neighbour);
    }
    // P1477: the house still investigates or claims case `k`: open and not known,
    // or known with its claim open; a case given up (kLetBe) is not. One
    // definition for 10g («arreglado» is the house, not the case) and CT32c.
    bool case_open(const TheftCase& k) const noexcept;
    // P1447: the theft of `chase` was not heard and its trail is lost (rain or river).
    bool trail_lost(const Chase& chase) const noexcept;
    // P1465: known by the beast seen (kHowProof), not caught with it in the chase.
    bool beast_seen(const World& world, const TheftCase& k) const;
    // P1446: the open insults of those who denied the accusation of case `k` (by the 123 that opened them).
    std::vector<std::uint32_t> sworn_insults(const World& world, const TheftCase& k) const;
    // P1456: an accusation of case `k` that lands on `day` is early (the
    // cattle still whole): cede_pronto instead of cede_sin_prueba. One
    // definition for the accusation and the text's lines.
    bool early_accusation(const TheftCase& k, std::int64_t day) const noexcept {
        return day - k.day <= data_.params.cede_early_days;
    }
    // Whether the claim `conflict` waits for its case (not known yet).
    bool claim_waits(std::uint32_t conflict) const noexcept;
    // The neighbours that could have robbed us this year (bit = code).
    std::uint16_t could_rob(const World& world) const;
    // The sector of 45 degrees of a neighbour's bearing (0 north ... 7
    // north-west), or 8 without a bearing.
    std::uint8_t sector_of(std::uint8_t neighbour) const noexcept;
    // Who goes to ask in another castro today (order 829; the agenda sends them out).
    std::span<const AskAround> asking() const noexcept { return asking_; }
    bool asking_today(PersonId id, std::int64_t day) const noexcept;
    // Test hook: a clue of `clue` for case `number` today (as if drawn):
    // kClueHerd is the proof, kClueRumour points at `neighbour`.
    bool clue_for_test(World& world, std::uint32_t number, std::uint8_t clue, std::uint8_t neighbour);
    // What a case is of (P1460): the heads that left the enclosure (part of
    // them if they ran with part), from the theft's events. One definition for
    // the text and the C interface.
    static std::array<std::int32_t, food_code::kSpecies> case_heads(const World& world, const TheftCase& k);

    // ---- going to their castro (conflictos.md §17.3.3, P1412; order 804).
    std::span<const Raid> raids() const noexcept { return raids_; }
    // Whether an 804 can be given for case `k` to go on `day`
    // (theft_code::kRaidCan, or why not), without the party: known, a castro
    // of scale B, within ir_su_castro_dias, something still claimed, once.
    std::uint8_t raid_block(const World& world, const TheftCase& k, std::int64_t day) const;
    // The party that would go today (as the chase picks it, up to
    // partida_max; `can` false with fewer than two), and the heads still
    // claimed by the house robbed. Read-only.
    Chase raid_party(const World& world, const TheftCase& k) const;
    std::array<std::int32_t, food_code::kSpecies> raid_heads(const World& world, const TheftCase& k) const;
    // The strength of that party against their castro defending itself (ours
    // / theirs, without the draw: their hunting at its mean) and the chance
    // the house says yes to the errand (the zones' yes of its head ×
    // su_castro_si_audaz / _prudente × su_castro_si_debil if weaker).
    Fixed raid_strength(const World& world, const TheftCase& k, const Chase& party) const;
    Fixed raid_yes(const World& world, const TheftCase& k, const Chase& party) const;
    // The criteria's «siempre reclamar» (RP3): the house robbed never goes
    // alone. Not state (like FoodSystem::set_lending).
    void set_raids_alone(bool on) noexcept { raids_alone_ = on; }
    // P1495: a party sent with an 804 resolved on `day` (its trust events are
    // that day's; the prestige reads them the next morning).
    bool raid_on(std::int64_t day) const noexcept {
        return std::any_of(raids_.begin(), raids_.end(), [day](const Raid& r) { return r.day == day && r.ordered; });
    }
    // The trust of P1495 (su_castro_confianza_vuelve, _heridos).
    std::int32_t raid_trust_back() const noexcept;
    std::int32_t raid_trust_wounded() const noexcept;
    std::int32_t raid_trust_failed() const noexcept;  // P1598

    // ---- mediar y zanjar (ADR 0104; dominar-el-castro.md §3.3-§3.6), El común only.
    // The orders 820 and 824 applied (by day, then conflict); the act of `conflict` given
    // in its moment `moment` (nullptr: none), and whether it was settled once already.
    std::span<const PleaAct> pleas() const noexcept { return pleas_; }
    const PleaAct* plea_in(std::uint32_t conflict, std::uint8_t moment) const noexcept;
    bool settled_once(std::uint32_t conflict) const noexcept;
    // Why an order 820 (what kMediate, how the side) or 824 (kSettle, how the arrangement)
    // cannot be given today for `c` (plea_code::kCan, or why). One definition for the core
    // and the text (P686). `spent`: prestige already spent by tomorrow's other orders.
    // `for_tomorrow`: the text checks it the day before (the first day of mourning is tomorrow's).
    std::uint8_t plea_block(const World& world, const Conflict& c, std::uint8_t what, std::uint8_t how,
                            std::int32_t spent = 0, bool for_tomorrow = false) const;
    // The price of settling `c` (zanjar_precio_* by its weight, P597).
    std::int32_t settle_price(const Conflict& c) const noexcept;
    // The weights of `c`'s next step if mediated today with `side` and the castro's rank
    // (the draw of the mediation: step_weights times mediar_*, razon_*). Read-only.
    std::array<Fixed, conflict_code::kOutcomes> mediated_weights(const World& world, const Conflict& c, std::uint8_t side) const;
    // The chance each house of `c` refuses a settlement today (zanjar_negativa_* by its
    // trust in you); index 0 the house that complains, 1 the one pointed at.
    std::array<Fixed, 2> settle_refusal(const World& world, const Conflict& c) const;
    // The trust in you of the house of `member` today, as the vote sees it (-1 if unknown).
    std::int32_t plea_trust_of(const World& world, PersonId member) const;
    // Who mediates in the scene (P1840): the eldest head of a house outside the dispute
    // (on a tie, the one that trusts you most); kNobody if every house is in it (the croa).
    PersonId plea_host(const World& world, const Conflict& c) const;
    // The meetings of `day`'s evening (P1840): an act applied that day and still standing.
    struct PleaMeeting {
        std::uint32_t conflict = 0;
        PersonId host = kNobody;   // the head who mediates (kNobody: in the croa)
        PersonId house = kNobody;  // the two houses (members, as the conflict names them)
        PersonId accused = kNobody;
    };
    std::vector<PleaMeeting> meetings(std::int64_t day) const;
    // P1837: a mediation resolved on `day` (its prestige event is that evening's; the
    // prestige applies it the next morning).
    bool plea_on(std::int64_t day) const noexcept;
    // The trust the orders of today move (dar la razón, a house that refuses to settle):
    // the prestige applies it the same day, after the orders (derived, not saved).
    struct PleaTrust {
        PersonId member = kNobody;
        std::int32_t delta = 0;
        std::uint32_t cause = 0;  // event_kind::trust_cause
    };
    std::int64_t plea_trust_day() const noexcept { return plea_trust_day_; }
    std::span<const PleaTrust> plea_trust() const noexcept { return plea_trust_; }

    // Test hook (ADR 0063 §11.3), like set_test_stance until the orders of
    // stage 5: opens a conflict today without an origin event. `house` of
    // ours (kNobody: between `complainant` and `neighbour`), `ours_complain`
    // as in Conflict; a theft takes `heads` (of `house`). Returns its id (0
    // if it cannot).
    std::uint32_t open_test_conflict(World& world, std::uint8_t cause, PersonId house, std::uint8_t neighbour,
                                     std::uint8_t complainant, bool ours_complain, std::uint8_t weight,
                                     const std::array<std::int32_t, food_code::kSpecies>& heads, bool witnesses);
    // The same between two houses of ours (scale A, 3b): `house` complains
    // about `accused` for a cause inside (not theft, revenge or fire);
    // `who` and `whom` as in Conflict (the insult at a feast: who offended whom).
    std::uint32_t open_test_house_conflict(World& world, std::uint8_t cause, PersonId house, PersonId accused,
                                           std::uint8_t weight, bool witnesses, PersonId who = kNobody,
                                           PersonId whom = kNobody, std::uint8_t site = conflict_value::kNoSite);
    // Test hook: closes an open conflict today with `outcome` (as if drawn;
    // «se va» that cannot happen breaks). False if it is not open. `quelled`:
    // a «se apaga» inside drawn from a fight's weight (P802).
    bool close_test_conflict(World& world, std::uint32_t id, std::uint8_t outcome, bool quelled = false);

    // All conflicts, by id - 1 (ids dense, never reused; the closed kept).
    std::span<const Conflict> conflicts() const noexcept { return conflicts_; }
    const Conflict* get(std::uint32_t id) const noexcept {
        return id >= 1 && id <= conflicts_.size() ? &conflicts_[id - 1] : nullptr;
    }
    // The weights of every outcome for `c` in its next moment, as it would be
    // drawn today (0 for the outcomes of other moments). Read-only.
    std::array<Fixed, conflict_code::kOutcomes> step_weights(const World& world, const Conflict& c) const;
    // QA 1 of 3b (P800, P934): whether «se va» can be drawn for `c` today:
    // the castro is older than se_va_desde_dias and the pair has its ladder.
    bool leave_ladder(const World& world, const Conflict& c) const;
    // The ladder between houses `a` and `b` as of `today` (P934-P936; one
    // definition for the draw, `gente` and the line of the leaving): the
    // closed conflicts between them other than `except`, each step closed at
    // most se_va_escalera_anios ago and, if `ripe`, at least
    // se_va_escalera_dias_min ago; a peace (agreement, compensation, oath or
    // settled) wipes the steps closed before it or on its day. Read-only.
    Ladder ladder_of(PersonId a, PersonId b, std::int64_t today, bool ripe, std::uint32_t except = 0) const noexcept;
    // The leaving announced (ADR 0063 §18.9, P942-P946). The live warnings,
    // by number; and the one of the house of `person` (any member, as of
    // today's houses; nullptr if none): one definition for `gente`, the
    // assembly's eve and the news (P685). Read-only.
    std::span<const LeaveWarning> leave_warnings() const noexcept { return warnings_; }
    const LeaveWarning* leave_warning_of(const World& world, PersonId person) const;
    // Test hooks: a warning of the pair today without the draw (the ladder
    // open, not ripe; the exclusions of P942 still hold), and the end of the
    // warning of `house` today, leaving or not, without the draw (it leaves
    // only if the ladder is still open and nothing stops it). True if done.
    bool warn_test(World& world, PersonId a, PersonId b);
    bool end_warning_test(World& world, PersonId house, bool leave);

    // What the neighbours read (yesterday's, computed when this system ran).
    // Open conflicts with our castro plus open accounts after a break.
    std::int32_t open_with(std::uint8_t neighbour) const noexcept {
        return neighbour < neighbour_code::kCount ? open_us_[neighbour] : 0;
    }
    bool pair_open(std::uint8_t a, std::uint8_t b) const noexcept {
        return a < neighbour_code::kCount && b < neighbour_code::kCount && open_pair_[a][b];
    }
    // hambre_robado while a robbed neighbour waits for the harvest (P717).
    std::int32_t extra_hunger(std::uint8_t neighbour, std::int64_t day) const noexcept;
    std::int32_t distrust_us(std::uint8_t neighbour) const noexcept {
        return neighbour < neighbour_code::kCount ? distrust_us_[neighbour] : 0;
    }
    std::int32_t distrust_pair(std::uint8_t a, std::uint8_t b) const noexcept {
        return a < neighbour_code::kCount && b < neighbour_code::kCount ? distrust_pair_[a][b] : 0;
    }
    std::span<const Grudge> grudges() const noexcept { return grudges_; }
    // E4a, second round (ADR 0092): today's gifts and feasts (events 106 of
    // our castro) lower the distrust of the receiver towards us, the one that
    // `postura` shows (P1701), and a gift not returned (107) gives each other
    // castro a grudge of regalo_sin_vuelta_recelo towards the one that kept it
    // (P1704). Called from on_day; public for the tests (it only reads today's log).
    void read_outside(const World& world);
    // Only for the tests: a grudge of `neighbour` towards us from today,
    // lasting `years` (the distrust is recomputed).
    void add_grudge_for_test(std::uint8_t neighbour, std::int32_t amount, std::int64_t today, std::int32_t years) {
        add_grudge(conflict_value::kNoNeighbour, neighbour, amount, today, years, 0);
        recompute_distrust(today);
    }
    // 3b: the distrust between two houses of ours today (0-100), the parts.
    std::int32_t distrust_houses(PersonId a, PersonId b, std::int64_t today) const noexcept;
    // QA 1 of 3b (ADR 0063 §18.1): the last fight of each pair of houses
    // (P802), the men who offended at a feast (P803) and the houses careful
    // with their herders (P804).
    std::span<const PairFight> pair_fights() const noexcept { return pair_fights_; }
    std::span<const DayMark> feast_offenders() const noexcept { return offenders_; }
    std::span<const DayMark> careful_houses() const noexcept { return rearm_; }
    // Whether the two houses had a fight within pelea_par_dias before `today` (P802).
    bool pair_fought(PersonId a, PersonId b, std::int64_t today) const noexcept;
    std::span<const HouseGrudge> house_grudges() const noexcept { return house_grudges_; }
    // 3b (P728): whether a person belongs to a house set aside (as of the end
    // of yesterday for the systems that run before this one), and the houses.
    bool set_aside(PersonId person) const noexcept;
    std::span<const SetAside> set_aside_houses() const noexcept { return aside_; }
    std::span<const Boundary> boundaries() const noexcept { return boundaries_; }
    std::span<const OpenAccount> accounts() const noexcept { return accounts_; }

    // What changed on `outputs_day()`, read the next morning.
    struct Transfer {
        PersonId house = kNobody;  // a house of ours (its lowest member that day)
        std::array<std::int32_t, food_code::kSpecies> heads{};  // + in, - out
        std::int64_t kcal = 0;     // - out (the mediator's gift)
        PersonId to = kNobody;     // 3b: the kcal go to this house of ours (a compensation inside)
        bool damage = false;       // 3b: the kcal are a field trampled by cattle (a loss)
        // P1267: a debt conflict closed: with kcal 0, `house` (who owes) pays
        // `to` its overdue debts (damage false) or they are forgiven (damage
        // true). The food does it (settle_debt_claim).
        bool debt_paid() const noexcept { return kcal == 0 && to != kNobody && !damage && heads == decltype(heads){}; }
        bool debt_forgiven() const noexcept { return kcal == 0 && to != kNobody && damage && heads == decltype(heads){}; }
        friend bool operator==(const Transfer&, const Transfer&) = default;
    };
    struct ForcedTheft {
        std::uint8_t thief = 0;
        std::uint8_t victim = conflict_value::kNoNeighbour;  // kNoNeighbour = our castro
        friend bool operator==(const ForcedTheft&, const ForcedTheft&) = default;
    };
    std::int64_t outputs_day() const noexcept { return outputs_day_; }
    std::span<const Transfer> transfers() const noexcept { return transfers_; }
    // P1266 (derived, not state): the seasons where a house fell below
    // trabajo_parte_min of its turns, how many passed the draw and how many
    // opened a conflict; the common works shirked (no trigger yet: 0).
    struct WorkStats {
        std::int64_t occasions = 0;
        std::int64_t drawn = 0;
        std::int64_t opened = 0;
        std::int64_t build_occasions = 0;
    };
    const WorkStats& work_stats() const noexcept { return work_stats_; }
    std::span<const std::int32_t> fame_changes() const noexcept { return fame_; }
    std::span<const ForcedTheft> forced_thefts() const noexcept { return forced_; }

    const ConflictData& data() const noexcept { return data_; }

    std::uint64_t state_hash() const noexcept override;
    void save(Writer& out) const override;
    bool load(Reader& in) override;

private:
    // Stage 4a.
    void plan_chases(World& world);
    // The party of a theft (§16.1.3). With other thefts the same night
    // (P1533, §21.25.1) the parties are formed together (assign_night): one
    // person, one party; pick_one is the party of a theft alone (and of the
    // 804 and the fights, which are not of a night).
    void pick_party(const World& world, Chase& chase) const;
    void pick_one(const World& world, Chase& chase) const;
    void assign_night(const World& world, std::vector<Chase>& night) const;
    // Forms again every party of the night `theft_day` (after an order 802).
    void refresh_night(const World& world, std::int64_t theft_day);
    void resolve_chases(World& world);
    void resolve(World& world, Chase& chase);
    // `after`: going after the thieves who dropped the cattle (0085, P1410):
    // one round, their morale ir_tras_animo, no heads at stake.
    // `rounds_cap` (> 0): at most that many rounds (the enclosure, one, P1411).
    // `their_morale`: their morale at the start (1; ir_tras_animo going after
    // them; cercado_animo in the enclosure, P1435).
    std::uint8_t clash(World& world, Chase& chase, Conflict* c, Fixed ours, Fixed theirs,
                       const std::vector<PersonId>& fighters, Rng& rng, std::int32_t& back, bool after,
                       Fixed their_morale, std::int32_t rounds_cap = 0);
    // P1411: the enclosure at night, for a theft heard (plan_chases): who
    // comes, and what the thieves do; `chase.heads` ends as what they took.
    void pen(World& world, Chase& chase);
    std::vector<PersonId> pen_defenders(const World& world, const Chase& chase, PersonId watcher) const;
    // The event 126 of a chase's night, or nullptr.
    const Event* pen_event(const World& world, const Chase& chase) const;
    // The conflict side of return_heads (the heads are home already).
    void credit_heads(Conflict& c, PersonId house, const std::array<std::int32_t, food_code::kSpecies>& heads);
    void wound_person(World& world, PersonId id, std::uint8_t scale, std::uint8_t neighbour, PersonId other,
                      std::uint32_t conflict, Rng& rng);
    void wound_theirs(World& world, std::uint8_t scale, std::uint8_t neighbour, PersonId house, std::uint32_t conflict,
                      std::uint8_t thieves, std::int64_t origin, Rng& rng);
    void fight_wounds(World& world, Conflict& c, Rng& rng);
    void read_deaths(World& world);
    void open_life(World& world, Conflict c);
    void flush_life(World& world);
    void settle_life(World& world, Conflict& c, std::uint8_t outcome);
    void return_heads(World& world, Conflict* c, PersonId house, std::uint8_t neighbour,
                      const std::array<std::int32_t, food_code::kSpecies>& heads);
    bool healer_in_castro(const World& world) const;
    bool defence_state() const noexcept;
    bool wounded(PersonId id) const noexcept;
    Fixed hunting_strength(PersonId id) const noexcept;
    std::int32_t men_of(const World& world, const std::vector<PersonId>& houses) const;
    // Stage 4b.
    OrderResult on_role(World& world, const Order& order);
    void ask_to_go(World& world, Chase& chase, const std::vector<Chase>& night);  // `night`: the other parties (P1533)
    void prune_plan(const World& world);
    bool plan_state() const noexcept { return !roles_.empty() || !asks_.empty(); }
    // 0085: whether the block's seventh part says something.
    bool theft_state() const noexcept;
    // 0085 (conflicts_theft.cpp).
    void open_case(World& world, const Chase& chase);
    void dawn_cases(World& world);
    void chase_knows(World& world, const Chase& chase, bool faced);
    void daily_cases(World& world);
    void set_state(World& world, TheftCase& k, std::uint8_t how);
    void known(World& world, TheftCase& k, std::uint8_t how, bool proof);
    void close_case(World& world, TheftCase& k, std::uint8_t why);
    void close_sworn(World& world, const TheftCase& k);
    // `keep` strikes off the others; with `narrow` false it only says whom
    // the weight goes to (the weak clue that can be wrong, P1432).
    void add_clue(World& world, TheftCase& k, std::uint8_t clue, std::uint8_t neighbour, std::uint8_t weight,
                  std::uint16_t keep, bool narrow = true);
    void accuse(World& world, TheftCase& k, std::uint8_t neighbour);
    void show_herd(World& world, TheftCase& k, std::uint8_t neighbour);
    void let_be(World& world, TheftCase& k);
    OrderResult on_theft_order(World& world, const Order& order);
    // P1412 (conflicts_theft.cpp).
    OrderResult on_raid(World& world, const Order& order);
    void start_raid(World& world, TheftCase& k, std::int64_t day, const Chase& party, bool ordered);
    void raids_alone(World& world);
    void resolve_raids(World& world);
    std::int32_t raid_defenders(std::uint8_t neighbour) const;
    void raid_trust(World& world, const TheftCase& k, bool ordered, bool back, bool hurt, bool failed);
    bool raid_state() const noexcept;
    // ADR 0104 (conflicts_pleas.cpp).
    OrderResult on_plea(World& world, const Order& order);
    void resolve_pleas(World& world);
    void next_moment(World& world, Conflict& c);
    std::array<Fixed, conflict_code::kOutcomes> mediated(const World& world, const Conflict& c, std::uint8_t side, Fixed* quelled) const;
    std::uint8_t settling_ = plea_code::kArrangeCompensate;  // scratch: the arrangement of a close «zanjado»
    TheftCase* case_for(PersonId house, std::int64_t number);
    std::int32_t contacts(std::uint8_t neighbour) const;

    struct Link {  // a forced theft that, if it happens, continues a chain
        std::uint8_t thief = 0;
        std::uint8_t victim = conflict_value::kNoNeighbour;
        std::int64_t day = 0;  // the night of the theft
        std::uint32_t parent = 0;
        friend bool operator==(const Link&, const Link&) = default;
    };

    void read_thefts(World& world);
    // M1c (ADR 0075): yesterday's fire that escaped (event 81), cause 7.
    void read_fires(World& world);
    // E2c (ADR 0079, P1073, E-M20): yesterday's overdue debt (event 93), a
    // conflict of cause 2 «trabajo» between the two houses.
    void read_debts(World& world);
    void ease_grudges(std::uint8_t neighbour, std::int32_t amount, std::int64_t today);
    void read_weddings(World& world);
    // The weights of step_weights; `quelled`, the part of «se apaga» that is
    // the weight of a fight the pair cannot have (P802).
    std::array<Fixed, conflict_code::kOutcomes> weights(const World& world, const Conflict& c, Fixed* quelled) const;
    bool qa_state() const noexcept;
    // 3b.
    void inside_triggers(World& world);
    void grievance(World& world, Conflict c, Rng& rng, std::int64_t damage_kcal);
    void settle_inside(World& world, Conflict& c, std::uint8_t outcome);
    std::uint8_t can_leave(const World& world, const Conflict& c, PersonId& leaver) const;
    // P729's exclusions for the house `goes` (the led one, someone in bed).
    bool leave_blocked(const std::vector<PersonId>& goes) const;
    bool old_castro_alive(const World& world) const;
    // The leaving announced (§18.9): the season's draws and endings, a peace
    // that cuts one, and today's members of a house named by `id` or, if it
    // is gone, by someone of `members` still in the castro.
    void season_warnings(World& world);
    bool start_warning(World& world, PersonId a, PersonId b, bool draw);
    void end_warning(World& world, std::size_t index, std::uint8_t phase, std::uint8_t kind, std::int64_t days);
    void resolve_warning(World& world, std::size_t index, const std::uint8_t* forced);
    void peace_cuts_warning(World& world, const Conflict& c);
    std::vector<PersonId> house_here(const World& world, PersonId id, const std::vector<PersonId>& members) const;
    void leave(World& world, const Conflict& c, PersonId leaver);
    void refresh_aside(World& world);
    void add_house_grudge(PersonId a, PersonId b, std::int32_t amount, std::int64_t today, std::int32_t years,
                          std::uint32_t conflict);
    std::vector<PersonId> members_of(const World& world, PersonId house) const;
    bool house_hungry(const World& world, PersonId house) const;
    std::int64_t need_day(const World& world, PersonId house) const;
    bool give_small_head(World& world, Conflict& c, PersonId from, PersonId to);
    std::uint32_t open_conflict(World& world, Conflict c);
    // `side` (ADR 0104): drawn with the weights of mediating, with that side.
    void step(World& world, Conflict& c, const std::uint8_t* side = nullptr);
    void close(World& world, Conflict& c, std::uint8_t outcome);
    void settle_theft(World& world, Conflict& c, std::uint8_t outcome, Rng& rng);
    void pay_revenge(World& world, Conflict& c);
    void offer_mediation(World& world, Conflict& c, Rng& rng);
    void add_grudge(std::uint8_t a, std::uint8_t b, std::int32_t amount, std::int64_t today, std::int32_t years,
                    std::uint32_t conflict);
    void recompute_distrust(std::int64_t today);
    void refresh_open(std::int64_t today);
    std::int32_t open_between(const Conflict& like) const noexcept;
    std::uint8_t house_character(const World& world, PersonId house) const;
    PersonId current_house(const World& world, PersonId house) const;

    ConflictData data_;
    const FoodSystem* food_ = nullptr;
    const NeighbourSystem* neighbours_ = nullptr;
    const AssemblySystem* assembly_ = nullptr;
    const DemographySystem* demography_ = nullptr;
    const AgendaSystem* agenda_ = nullptr;
    const ZonesSystem* zones_ = nullptr;
    const LifeSystem* life_ = nullptr;
    const NeedsSystem* needs_ = nullptr;
    const WeddingsSystem* weddings_ = nullptr;
    const SkillsSystem* skills_ = nullptr;
    const ConstructionSystem* construction_ = nullptr;
    const PrestigeSystem* prestige_ = nullptr;
    bool enabled_ = false;
    // Stage 4b (the block's sixth part, only when there is something).
    std::vector<RoleSet> roles_;   // ascending persons
    std::vector<PartyAsk> asks_;   // of the parties in chases_
    // 0085 (the block's seventh part, only when there is something).
    std::vector<TheftCase> cases_;   // by number
    std::vector<AskAround> asking_;  // orders 829 of today and later
    std::vector<Raid> raids_;        // P1412 (the ninth part): out today or tomorrow, and today's resolved
    std::vector<PleaAct> pleas_;     // ADR 0104 (the tenth part): the orders 820 and 824 applied
    std::vector<PleaTrust> plea_trust_;  // derived: the trust of today's orders (the prestige reads it)
    std::int64_t plea_trust_day_ = -1;
    bool raids_alone_ = true;        // not state: RP3's «siempre reclamar» switches it off
    bool raid_clash_ = false;        // scratch: clash() of a raid (their dead are defenders, not thieves)
    // Stage 4a (the block's third part).
    std::vector<Chase> chases_;          // prepared for tomorrow, and those out today until resolved
    std::vector<WoundOut> wounds_;       // of outputs_day_
    std::array<std::int32_t, neighbour_code::kCount> neighbour_deaths_{};  // of outputs_day_
    std::vector<MortalWound> mortal_;
    bool motive_open_ = false;           // derived (refresh_open)
    bool after_clash_ = false;           // scratch: close() after a clash (the distrust of a fight)
    bool offence_open_ = false;          // scratch: an accusation in false opens past abiertos_castro_max (0085)
    bool ceded_close_ = false;           // scratch: close() of a claim ceded without proof (0085: half back already)
    std::vector<Conflict> life_spawn_;   // scratch: accounts of a life opened at the end of the day (never saved)
    SettlementId settlement_ = kNoSettlement;
    SettlementId old_castro_ = kNoSettlement;
    // 3b (the block's second part).
    std::vector<HouseGrudge> house_grudges_;
    std::vector<SetAside> aside_;
    std::vector<Boundary> boundaries_;
    std::int32_t season_ = -1;                  // season of the counters below
    std::vector<std::uint16_t> zone_slots_;     // by person: slots in a direct zone this season
    std::vector<std::uint16_t> wood_slots_;     // by person: slots bringing wood this season
    // QA 1 of 3b (the block's fourth part, only when it says something).
    std::vector<std::uint16_t> build_slots_;    // by person: slots on the own house's work this season (P805)
    std::vector<PairFight> pair_fights_;        // ascending (a, b)
    std::vector<DayMark> offenders_;            // ascending who
    std::vector<DayMark> rearm_;                // ascending who (the house)
    // The leaving announced (the block's fifth part, only when there is one).
    std::vector<LeaveWarning> warnings_;        // ascending number
    std::uint32_t warning_count_ = 0;           // warnings given in the game
    // Scratch of inside_triggers (not saved): the house index, and the codes
    // of the agenda's places and activities it reads (looked up once).
    std::vector<std::int32_t> house_index_;
    std::array<std::uint8_t, 5> codes_{};
    bool codes_ready_ = false;
    std::int32_t alive_year_ = std::numeric_limits<std::int32_t>::min();
    std::uint16_t alive_ = 0;
    struct Herder {
        PersonId id = kNobody;
        PersonId house = kNobody;
        std::uint8_t site = conflict_value::kNoSite;
        std::uint8_t slot = 0;
    };
    struct Worker {  // a house in its field today
        PersonId house = kNobody;
        std::uint8_t site = conflict_value::kNoSite;
        std::uint8_t slot = 0;
    };
    struct Visitor {  // someone of ours in a site shared with a castro (B)
        PersonId id = kNobody;
        PersonId house = kNobody;
        std::uint8_t site = conflict_value::kNoSite;
        bool over = false;
    };
    struct HouseDay {
        PersonId house = kNobody;
        std::int32_t members = 0;
        std::int32_t adults = 0;
        std::int64_t zone = 0;
        std::int64_t wood = 0;
        std::int64_t build = 0;  // P805: slots on its own work
        std::uint8_t field_site = conflict_value::kNoSite;
    };
    std::vector<Herder> scratch_herders_;
    std::vector<Worker> scratch_workers_;
    std::vector<Worker> scratch_border_work_;
    std::vector<Visitor> scratch_visitors_;
    std::vector<HouseDay> scratch_houses_;
    std::int64_t enabled_day_ = 0;
    std::vector<Conflict> conflicts_;
    std::vector<std::uint32_t> open_;  // ids of the open ones, ascending
    std::vector<Grudge> grudges_;
    std::vector<OpenAccount> accounts_;
    std::vector<Link> links_;
    std::array<std::int64_t, neighbour_code::kCount> robbed_until_{};  // -1: none
    std::int64_t outputs_day_ = -1;
    std::vector<Transfer> transfers_;
    WorkStats work_stats_;
    std::array<std::int32_t, neighbour_code::kCount> fame_{};
    std::vector<ForcedTheft> forced_;
    std::vector<Conflict> spawn_;  // opened by today's closings, after the loop (not saved: empty between days)
    // Derived (recomputed after loading).
    std::array<std::int32_t, neighbour_code::kCount> open_us_{};
    std::array<std::array<bool, neighbour_code::kCount>, neighbour_code::kCount> open_pair_{};
    std::array<std::int32_t, neighbour_code::kCount> distrust_us_{};
    std::array<std::array<std::int32_t, neighbour_code::kCount>, neighbour_code::kCount> distrust_pair_{};
    std::int64_t distrust_day_ = -1;
};

}  // namespace galsim
