#pragma once

// The command of El común: prestige, ranks and the rival voice (decision 0058
// §4, answer 27a; design modos-de-juego.md §4.10; provisional P444-P446 and
// P650-P655; ADR 0062).
//
// - Prestige: 0-100 per castro (the "voice that guides"), starting at
//   prestigio_inicial. When a season closes (the first day of the next one),
//   +prestigio_casa_bien for every house that is well (no hunger in the
//   season, under a roof, not loaded with more errands than the mean) and
//   -prestigio_casa_mal for every house that is badly off (hunger, without a
//   roof when winter closes, or loaded: >= encargos_casa_cargada errands and above the mean, P657).
// - Spending: whoever carries out the command records a kPrestigeSpent event
//   (subject = settlement, object = the person, order or thing, value =
//   prestige_value(amount, cause)) after checking can_spend(); this system
//   subtracts it in its own on_day the same day (it runs last). So nobody
//   writes in another system: the zones carry out "Mandar" an errand (order
//   750), the assembly "Imponer" a lost vote (751), and the conflicts will
//   carry out "Zanjar" (P597) the same way (cause kSettle).
// - Trust: the houses' trust is the assembly's (0028); this system keeps a
//   per-person offset (written in every member of the house, like the
//   assembly does) that the assembly adds to its own: +confianza_casa_bien /
//   -confianza_casa_mal at each close, -confianza_mandar for the house of
//   whoever is commanded, -confianza_imponer for each house that voted
//   against an imposed norm. Without this system on, every offset is 0 and
//   the assembly and the zones behave bit for bit as before.
// - Ranks: from the weighted mean trust of the houses (as in the vote), at
//   each close: Te oyen, Te escuchan (may command), Te siguen (may settle,
//   P597), Mandas (may impose).
// - Rival voice (P446, P689): after estaciones_voz_rival closes in a row in
//   "Te oyen", the head of the house with most weight in the assembly speaks
//   for the houses (event kRivalVoice); also after as many closes in a row
//   with a resentful house (trust below voz_rival_rencor), the head of the
//   heaviest of them, whatever the rank, with a warning at the first. It fades
//   after as many closes out of "Te oyen" and without resentful houses, or
//   when that person dies or leaves. While it speaks, every close records
//   that it goes on and how many calm closes already count (P702). Its effects in the assembly and the
//   errands wait for Roi's design (P655, P668).
// - The tyrant (P689): a house commanded in the season is not well at the
//   close (neutral; twice or more, badly off), and commanding also takes
//   confianza_mandar_parientes % of the house's loss from each kin house.
// - Every close records kSeasonClose and one kHouseSeason per house (P687).
//
// - Goals of the year (calidad 0082 e, P1304, P1349): on the eve of the
//   spring assembly (and at enabling, the eve of the founding's first) the
//   castro offers metas_ofrecidas goals in the catalogue's order, skipping the
//   one met today and the one the castro met alone last year without choosing
//   it. The player chooses one or none (order 752, until the next assembly).
//   Every goal is judged every year on its day, chosen or not (the bits of
//   what the castro met alone); the chosen one met gives meta_prestigio and
//   meta_confianza to each house, above both passive caps (event kGoal).
// - Passive trust cap (P1348): «casa bien» raises a house's trust (as the
//   assembly sees it) only up to techo_pasivo_confianza; «casa mal» has no floor.
// - Concord (P1350): a reading of the castro's state (concord()), points by
//   cause; its level is looked at once a week and kConcord told when it worsens.
//
// Off and stateless until enabled for a castro (FoundingOptions::prestige,
// on in the text game and in `galsim --agenda`; never in "Una vida"): worlds
// without command keep their hashes and saves without the block still load.
// Determinism: no draws; houses and people in id order; integers only.

#include <array>
#include <climits>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "galsim/event_kinds.hpp"
#include "galsim/fixed.hpp"
#include "galsim/json.hpp"
#include "galsim/people.hpp"
#include "galsim/world.hpp"

namespace galsim {

class AgendaSystem;
class AssemblySystem;
class ConflictSystem;
class ConstructionSystem;
class SkillsSystem;
class ZonesSystem;
class DemographySystem;
class FoodSystem;
class MountainSystem;
class ArrivalsSystem;

namespace prestige_code {
// Ranks (fixed: the text and the interface turn them into words).
inline constexpr std::uint8_t kHeard = 0;      // «Te oyen»
inline constexpr std::uint8_t kListened = 1;   // «Te escuchan»: may command an errand
inline constexpr std::uint8_t kFollowed = 2;   // «Te siguen»: may settle a conflict (P597)
inline constexpr std::uint8_t kCommand = 3;    // «Mandas»: may impose a lost vote
inline constexpr std::uint8_t kRanks = 4;
// Causes of a change of prestige (high half of the value of kPrestigeSpent and
// kPrestigeSeason). Fixed: only append.
inline constexpr std::uint32_t kHousesWell = 1;   // season close: houses well (object = how many)
inline constexpr std::uint32_t kHousesBad = 2;    // season close: houses badly off
inline constexpr std::uint32_t kCommanded = 3;    // an errand commanded (order 750)
inline constexpr std::uint32_t kImposed = 4;      // a lost vote imposed (order 751)
inline constexpr std::uint32_t kSettle = 5;       // a conflict settled ("Zanjar", P597; with C1)
// Causes of C1 + G1 (P662; ADR 0063), reserved: nothing records them yet.
inline constexpr std::uint32_t kMediate = 6;      // mediating: +4 if it works, -3 if it fails
inline constexpr std::uint32_t kDefence = 7;      // a defence won or cattle recovered: +5 to +15
inline constexpr std::uint32_t kFeast = 8;        // a feast to make peace ("convidar"): +4 to +8
inline constexpr std::uint32_t kOrderedDeath = 9; // a death caused by an order of yours: -5
inline constexpr std::uint32_t kEmptyWords = 10;  // empty words, or siding with who was wrong: -5
// The mountain (M1c, ADR 0075): a burn you ordered (720) escaped to what is
// not ours. Recorded by the mountain at the end of the day, after the
// prestige ran: the prestige applies it the next morning (and the trust of the
// house hurt, the event's object, with trust_cause::kFireOnYours).
inline constexpr std::uint32_t kBurnEscaped = 20;
// The economy (E2d, modos-de-juego §4.10.2 bis; ADR 0079). 12: sharing to a
// house in need on your errand (a gain: the event's amount is negative). 21
// and 22 move only the trust of the house in the event's object (amount 0):
// a loan you asked for that did not come back (trust cause 12) and a debt
// forgiven on your errand (trust cause 13). Recorded by the food when it
// applies the order (902, 900) or the debt falls due; the prestige applies
// them the same day.
inline constexpr std::uint32_t kShare = 12;
// E4a (ADR 0092, modos-de-juego §4.10.2 bis): a gift or a feast for a
// neighbour went out (a gain: the amount is negative; +2/+4/+6 by its worth
// against what the castro keeps, half for the second to them in the year,
// prestigio_regalo_tope in 365 days). Recorded by the food the day it goes
// out; applied the same day. 14 (a guest) comes with the E4d. 15 (kHoarding)
// is also recorded by the food, as a loss, when anything goes out while a
// house is in escasez of food.
inline constexpr std::uint32_t kGiftOut = 13;
inline constexpr std::uint32_t kLoanUnpaid = 21;
inline constexpr std::uint32_t kForgiveAsked = 22;
// Opening the castro's reserve to a house (901): a spending like a command.
inline constexpr std::uint32_t kOpenReserve = 23;
// Going to their castro on your errand (804; P1495, ADR 0063 §21.27): the
// trust alone (amount 0). 18: the cattle came home, to the house robbed (the
// event's object; trust cause 17); 19: ours came back wounded, to every other
// house (trust cause 18). Recorded by the conflicts at the end of the raid's
// day, after the prestige ran: applied the next morning.
inline constexpr std::uint32_t kRaidBack = 18;
inline constexpr std::uint32_t kRaidWounded = 19;
// P1598 (ADR 0063 §21.31): your 804 came back with nothing (the clash, and ours
// gave way): the house robbed (the event's object; trust cause 19).
inline constexpr std::uint32_t kRaidFailed = 24;
// E3c (economia.md §17.6, P1131): a house took offence at a trade you put to
// it (910): its trust alone (amount 0; trust cause 14, confianza_ofensa).
// Recorded by the food when it applies the order; applied the same day.
inline constexpr std::uint32_t kTradeOffended = 25;
// The people from outside (ADR 0091, gente-de-fuera.md §4.3-§4.4): the
// assembly gave a place with your word for (a gain: the amount is negative;
// the trust of the host house, the event's object, trust cause 20), or said no
// with your word against and an offence (the amount; and the trust of the kin
// house that brought them, the object if any, trust cause 21). Recorded by the
// arrivals at dawn: the prestige applies them the same day.
inline constexpr std::uint32_t kHosted = 26;
inline constexpr std::uint32_t kTurnedAway = 27;
// The economy at the close of a season (P671, modos-de-juego §4.10.2 bis;
// recorded by the prestige as kPrestigeSeason): 11 the houses that reach the
// winter with their food above lo justo (object = how many); 15 a house that
// spent reservas_acaparar_dias below lo justo while the castro could have
// covered it (one event a house, object = its head). 16, the hunger that
// could be avoided: a death by hunger with food in the castro for four weeks
// of its house (kPrestigeSpent recorded by the food, object = the dead), or
// entering the winter below lo justo without having proposed the reserve
// (106) or the ration (102) in the year (kPrestigeSeason, object 0).
inline constexpr std::uint32_t kWinterStores = 11;
inline constexpr std::uint32_t kHoarding = 15;
inline constexpr std::uint32_t kAvoidableHunger = 16;
// The goal of the year you chose, met (P1349): a gain above techo_pasivo
// (slot 17 of the account, unused before).
inline constexpr std::uint32_t kGoalMet = 17;
// Decision 0105 74 b (P1898): the hooks of what goes well that other systems
// will record as kPrestigeSpent (a gain: the amount is negative; object = a
// member of the house it was offered to). The recorder caps the amount
// (prestigio_mejora_tope, prestigio_copia_tope in 365 days, as kShare does);
// the prestige applies it the same day with confianza_mejora / confianza_copia
// to the object's house (trust causes kImprovement, kCopied). Prosperar does
// not exist yet: nobody records them.
inline constexpr std::uint32_t kImprovement = 28;  // a betterment you offered that worked («Lo que dio» >= 10 %)
inline constexpr std::uint32_t kCopied = 29;       // ...and another house copied it
// Causes with a slot in the first part of the saved account (a block of
// before carries these six only).
inline constexpr std::uint32_t kCauses = 6;
// Causes with a slot in the season's account (saved and hashed): 0 to 23; the
// slots from kCauses on go in the fourth part of the block (E2e).
inline constexpr std::uint32_t kAccountCauses = 24;
// How a house closed a season (kHouseSeason, P687, P689). Fixed.
inline constexpr std::uint32_t kVerdictWell = 0;
inline constexpr std::uint32_t kVerdictNeutral = 1;
inline constexpr std::uint32_t kVerdictBad = 2;
// Why (bits). Badly off: hunger, roofless when winter closes, loaded, commanded twice or more.
inline constexpr std::uint32_t kWhyHungry = 1U << 0;
inline constexpr std::uint32_t kWhyRoofWinter = 1U << 1;
inline constexpr std::uint32_t kWhyLoaded = 1U << 2;
inline constexpr std::uint32_t kWhyCommandedTwice = 1U << 3;
// Neither well nor badly off: still roofless, more errands than the mean, commanded once.
inline constexpr std::uint32_t kWhyRoofless = 1U << 4;
inline constexpr std::uint32_t kWhyAboveMean = 1U << 5;
inline constexpr std::uint32_t kWhyCommanded = 1U << 6;
}  // namespace prestige_code

// The goals of the year (P1304, P1349). Codes fixed, in the order of priority
// in which they are offered; only appended.
namespace goal_code {
inline constexpr std::uint8_t kRoof = 0;     // every house under a roof by meta_mes_techo
inline constexpr std::uint8_t kHarvest = 1;  // no house below lo justo on the 1st of meta_mes_siega
inline constexpr std::uint8_t kWood = 2;     // the woodpile for meta_lena_dias on the 1st of meta_mes_techo
inline constexpr std::uint8_t kPeace = 3;    // no dispute inside nor talk of leaving when the year closes
inline constexpr std::uint8_t kBadYear = 4;  // a reserve for meta_reserva_dias when the autumn closes
inline constexpr std::uint8_t kHerd = 5;     // meta_ganado_pct % more heads a mouth after the slaughter
inline constexpr std::uint8_t kKnow = 6;   // someone of meta_saber_edad_min-max reaches meta_saber_nivel in healing or building
inline constexpr std::uint8_t kGoals = 7;
inline constexpr std::uint8_t kNone = 0xFF;      // «ninguna», or no offer
inline constexpr std::uint8_t kUnchosen = 0xFE;  // offered, not chosen yet
inline constexpr std::size_t kOffered = 3;       // at most (metas_ofrecidas)
// Outcomes of the event kGoal.
inline constexpr std::uint8_t kChosen = 1;
inline constexpr std::uint8_t kMet = 2;
inline constexpr std::uint8_t kExpired = 3;
}  // namespace goal_code

// What the prestige judges by its results (decision 0105 74 b, P1898-P1899;
// event kResultJudged). Fixed: only append.
namespace result_code {
inline constexpr std::uint8_t kProposal = 1;     // a proposal of yours judged on its day (object = its order)
inline constexpr std::uint8_t kReserveSaved = 2; // the harvest after a hard year: the reserve you proposed fed (object = houses)
inline constexpr std::uint8_t kShareHard = 3;    // your 900 kept a house out of hunger in the hard year (object = its head)
// Outcomes.
inline constexpr std::uint8_t kWent = 1;  // it went well
inline constexpr std::uint8_t kFailed = 2;
// What is pending a judgement (PrestigeSystem::Pending::what).
inline constexpr std::uint8_t kPendingProposal = 1;
inline constexpr std::uint8_t kPendingShare = 2;    // a 900 in the hard year: the house it went to
inline constexpr std::uint8_t kPendingReserve = 3;  // a 901 in the hard year: the house it went to
// Pending::state bits.
inline constexpr std::uint8_t kStateSeen = 1;   // a 115: its return or the distrust it took off came
inline constexpr std::uint8_t kStateRight = 2;  // an insisted proposal went well: the «no» houses at the next close
}  // namespace result_code

// kResultJudged value: what | outcome << 8 | insisted << 16 | proposal kind << 24 (32 bits) | prestige change (signed 16) << 40.
namespace result_value {
constexpr std::int64_t pack(std::uint8_t what, std::uint8_t outcome, bool insisted, std::uint32_t kind, std::int32_t prestige) noexcept {
    return static_cast<std::int64_t>(std::uint64_t{what} | (std::uint64_t{outcome} << 8) | (std::uint64_t{insisted ? 1U : 0U} << 16) |
                                     (std::uint64_t{kind & 0xFFFFU} << 24) |
                                     (std::uint64_t{static_cast<std::uint16_t>(static_cast<std::int16_t>(prestige))} << 40));
}
constexpr std::uint8_t what_of(std::int64_t v) noexcept { return static_cast<std::uint8_t>(static_cast<std::uint64_t>(v) & 0xFF); }
constexpr std::uint8_t outcome_of(std::int64_t v) noexcept { return static_cast<std::uint8_t>((static_cast<std::uint64_t>(v) >> 8) & 0xFF); }
constexpr bool insisted_of(std::int64_t v) noexcept { return ((static_cast<std::uint64_t>(v) >> 16) & 1U) != 0; }
constexpr std::uint32_t kind_of(std::int64_t v) noexcept { return static_cast<std::uint32_t>((static_cast<std::uint64_t>(v) >> 24) & 0xFFFFU); }
constexpr std::int32_t prestige_of(std::int64_t v) noexcept {
    return static_cast<std::int16_t>(static_cast<std::uint16_t>((static_cast<std::uint64_t>(v) >> 40) & 0xFFFFU));
}
}  // namespace result_value

namespace goal_value {
// progress and target in the goal's unit (days, houses, % x 10...), each 0..2^24-1.
constexpr std::int64_t pack(std::uint8_t outcome, std::int64_t progress, std::int64_t target) noexcept {
    const auto clip = [](std::int64_t v) { return v < 0 ? 0 : v > 0xFFFFFF ? 0xFFFFFF : v; };
    return static_cast<std::int64_t>(outcome) | (clip(progress) << 8) | (clip(target) << 32);
}
constexpr std::uint8_t outcome_of(std::int64_t v) noexcept { return static_cast<std::uint8_t>(v & 0xFF); }
constexpr std::int64_t progress_of(std::int64_t v) noexcept { return (v >> 8) & 0xFFFFFF; }
constexpr std::int64_t target_of(std::int64_t v) noexcept { return (v >> 32) & 0xFFFFFF; }
}  // namespace goal_value

// The concord of a castro (P1305, P1350): levels and causes. Fixed.
namespace concord_code {
inline constexpr std::uint8_t kGood = 0;
inline constexpr std::uint8_t kTense = 1;
inline constexpr std::uint8_t kBad = 2;
inline constexpr std::uint8_t kDispute = 1;       // a dispute inside: a = the house that complains, b = the accused
inline constexpr std::uint8_t kLeaving = 2;       // talk of leaving: a = the house, b = the other
inline constexpr std::uint8_t kDebt = 3;          // a debt overdue: a = the house that owes, b = the house owed (0: the castro)
inline constexpr std::uint8_t kUnevenHunger = 4;  // a = a house below lo justo, b = a house in «sobra» (P1535: S x (1 + histeresis))
inline constexpr std::uint8_t kLowTrust = 5;      // a = the mean trust
}  // namespace concord_code

struct ConcordCause {
    std::uint8_t kind = 0;
    std::int32_t points = 0;
    PersonId a = kNobody;
    PersonId b = kNobody;
    friend bool operator==(const ConcordCause&, const ConcordCause&) = default;
};

struct Concord {
    std::int32_t points = 0;
    std::uint8_t level = concord_code::kGood;
    std::vector<ConcordCause> causes;  // the most points first (a warning before a dispute)
};

// The goal of the year as it goes (the header's line, P1349).
struct GoalProgress {
    std::uint8_t goal = goal_code::kNone;
    std::int64_t now = 0;       // houses roofless, days of wood, houses below lo justo, points of concord...
    std::int64_t target = 0;
    std::int64_t deadline = -1; // the day it is judged (game day)
    bool met_now = false;       // as it stands today
};

// Named parameters of data/mando.json ("parametro"; kPrestigeParameters in
// prestige.cpp, PRESTIGE_PARAMETERS in tools/validar_datos.py).
struct PrestigeParams {
    std::int32_t initial = 30;
    std::int32_t house_well = 2;
    std::int32_t house_bad = 2;
    std::int32_t command_min = 5;
    std::int32_t command_max = 15;
    std::int32_t command_strong = 3;
    std::int32_t impose_min = 20;
    std::int32_t impose_max = 40;
    std::int32_t rank_listened = 30;
    std::int32_t rank_followed = 55;
    std::int32_t rank_command = 75;
    std::int32_t trust_well = 1;
    std::int32_t trust_bad = 2;
    std::int32_t trust_command = 3;
    std::int32_t trust_impose = 5;
    std::int32_t rival_seasons = 2;
    std::int32_t loaded_errands = 2;
    std::int32_t trust_command_kin = 50;  // % of the commanded house's loss for each kin house (P689)
    std::int32_t passive_cap = 60;        // techo_pasivo: houses well raise it only up to here (P1303)
    std::int32_t rival_resentment = 30;   // a house below this trust is resentful (P689)
    // The economy (P671; E2e): causes 11, 15 and 16.
    std::int32_t stores_house = 1;        // reservas_casa: a house above lo justo when the autumn closes
    std::int32_t stores_margin = 1;       // reservas_margen: one more above its margin
    std::int32_t stores_cap = 12;         // reservas_tope: at most, a year
    std::int32_t hoard = 3;               // acaparar: a house left below lo justo while it could be covered
    std::int32_t hoard_days = 14;         // acaparar_dias: days of the season below lo justo
    std::int32_t hoard_cap = 9;           // acaparar_tope: at most, a season
    std::int32_t avoidable_death = 8;     // hambre_evitable: a death by hunger that could be avoided
    std::int32_t unforeseen_winter = 5;   // invierno_sin_prever: below lo justo, without proposing 106 or 102
    // Calidad 0082 e: the passive trust cap (P1348), the goals (P1349) and the concord (P1350).
    std::int32_t trust_passive_cap = 60;  // techo_pasivo_confianza
    std::int32_t goal_prestige = 6;       // meta_prestigio
    std::int32_t goal_trust = 2;          // meta_confianza (each house)
    std::int32_t goals_offered = 3;       // metas_ofrecidas
    std::int32_t goal_roof_month = 11;    // meta_mes_techo (1-12; the 1st of the month; also the wood's)
    std::int32_t goal_harvest_month = 7;  // meta_mes_siega
    std::int32_t goal_wood_days = 120;    // meta_lena_dias
    std::int32_t goal_reserve_days = 28;  // meta_reserva_dias
    std::int32_t goal_herd_pct = 20;      // meta_ganado_pct
    std::int32_t goal_skill_level = 5;    // meta_saber_nivel
    std::int32_t goal_skill_age_min = 14; // meta_saber_edad_min
    std::int32_t goal_skill_age_max = 25; // meta_saber_edad_max
    std::int32_t concord_dispute = 2;     // concordia_pleito
    std::int32_t concord_leaving = 3;     // concordia_aviso
    std::int32_t concord_debt = 1;        // concordia_deuda
    std::int32_t concord_hunger = 2;      // concordia_hambre
    std::int32_t concord_trust_low = 40;  // concordia_confianza_baja (points concordia_puntos_baja below it)
    std::int32_t concord_trust_low_points = 2;
    std::int32_t concord_trust_very_low = 30;  // concordia_confianza_muy_baja
    std::int32_t concord_trust_very_low_points = 3;
    std::int32_t concord_tense = 2;       // concordia_tensa: from these points
    std::int32_t concord_bad = 4;         // concordia_mala
    // Decision 0105 74 b (P1896-P1899): the trust by results.
    std::int32_t trust_middle = 50;           // confianza_medio
    std::int32_t trust_middle_band = 10;      // confianza_banda_medio
    std::int32_t trust_back = 1;              // confianza_vuelve: each close, towards the middle from outside the band
    std::int32_t trust_reserve_saved = 6;     // confianza_reserva_salva
    std::int32_t prestige_reserve_saved = 8;  // prestigio_reserva_salva
    std::int32_t trust_share_hard = 5;        // confianza_reparto_malo
    std::int32_t prestige_right = 2;          // prestigio_acierto
    std::int32_t prestige_wrong = 2;          // prestigio_fallo
    std::int32_t prestige_right_insisted = 4; // prestigio_razon
    std::int32_t right_extra = 2;             // razon_extra
    std::int32_t wrong_insisted_trust = 2;    // fallo_insistida_confianza
    std::int32_t prestige_wrong_insisted = 4; // prestigio_fallo_insistida
    std::int32_t trust_improvement = 4;       // confianza_mejora (hook)
    std::int32_t prestige_improvement = 3;    // prestigio_mejora (hook)
    std::int32_t prestige_improvement_cap = 9;// prestigio_mejora_tope
    std::int32_t trust_copy = 1;              // confianza_copia (hook)
    std::int32_t prestige_copy = 1;           // prestigio_copia
    std::int32_t prestige_copy_cap = 4;       // prestigio_copia_tope
    std::int32_t trust_mediate = 3;           // confianza_mediar (hook of the pleas)
};

struct PrestigeData {
    PrestigeParams params;
    std::uint64_t fingerprint = 0;  // of the file's values: a save refuses other data
};

struct PrestigeLoadResult {
    std::optional<PrestigeData> data;
    std::string error;
    explicit operator bool() const noexcept { return data.has_value(); }
};

// Builds the data from data/mando.json. Mirrors tools/validar_datos.py: every
// named parameter once, an integer in its range, min <= max for the prices
// and the rank thresholds in increasing order.
PrestigeLoadResult prestige_from_json(const json::Value& document);
PrestigeLoadResult load_prestige(const std::string& path);

// The command of one castro.
struct CastroPrestige {
    SettlementId id = kNoSettlement;
    std::int32_t prestige = 0;
    std::uint8_t rank = prestige_code::kListened;
    std::int32_t mean_trust = 0;      // at the last close (or at enabling)
    std::int32_t season = -1;         // year * 4 + season index of the open season
    std::int32_t heard_closes = 0;    // closes in a row in "Te oyen"
    std::int32_t other_closes = 0;    // closes in a row out of "Te oyen"
    std::int32_t resent_closes = 0;   // closes in a row with a resentful house (P689)
    std::int32_t calm_closes = 0;     // closes in a row out of "Te oyen" and without resentful houses (the rival fades)
    PersonId rival = kNobody;         // the rival voice, if any
    std::uint8_t rival_cause = 0;     // event_kind::rival_code it rose with (kRisesHeard or kRisesResentful; 0 without a rival)
    std::int64_t spent_day = -1;      // last day whose spending was subtracted
    std::int64_t enabled_day = 0;     // the rank does not go up in the first year (P652)
    // The account of the open season and of the last closed one, by cause.
    std::array<std::int32_t, prestige_code::kAccountCauses> account{};
    std::array<std::int32_t, prestige_code::kAccountCauses> last_account{};
    std::int32_t last_well = 0;       // houses well and badly off at the last close
    std::int32_t last_bad = 0;
    std::int64_t commands = 0;        // since enabled: errands commanded, votes imposed, spent in all
    std::int64_t impositions = 0;
    std::int64_t spent = 0;
    // Calidad 0082 e (the block's fifth part). The goals (P1349):
    std::array<std::uint8_t, goal_code::kOffered> offer{goal_code::kNone, goal_code::kNone, goal_code::kNone};
    std::int64_t offer_day = -1;       // the eve it was offered (-1: never)
    std::int64_t choose_until = -1;    // the last day an order 752 can apply
    std::uint8_t goal = goal_code::kNone;  // chosen (kUnchosen while it can be)
    std::uint8_t goal_done = 0;        // the chosen one: 0 open, goal_code::kMet or kExpired
    std::uint8_t met = 0;              // bits: goals met this year, chosen or not
    std::uint8_t last_met = 0;         // last year's
    std::uint8_t last_goal = goal_code::kNone;  // last year's choice
    std::int32_t herd_autumn = -1;     // heads a mouth x 1000 at the last autumn close
    std::int32_t herd_base = -1;       // the same, when offered (the goal «más ganado»)
    std::uint8_t concord = concord_code::kGood;  // the level at the last look (P1350)
    // Decision 0105 (the block's sixth part): the class of the agricultural year
    // seen last (food_code::kNormalYear...) and of the one before, by the year of
    // its 1 October (kNoYear: not seen yet).
    static constexpr std::int32_t kNoYear = INT32_MIN;
    std::int32_t weather_year = kNoYear;
    std::uint8_t year_class = 0;
    std::uint8_t last_class = 0;
    friend bool operator==(const CastroPrestige&, const CastroPrestige&) = default;
};

// How a house stands in a season (P687): what the close counts. trust is the
// house's trust in the player (the vote's, with the command's offset).
struct HouseSeasonView {
    PersonId house = kNobody;
    PersonId head = kNobody;
    std::uint32_t verdict = prestige_code::kVerdictWell;
    std::uint32_t why = 0;  // prestige_code::kWhy... bits
    std::int32_t trust = 0;
    std::int32_t base_trust = 0;
    std::int64_t errands = 0;    // accepted or commanded this season
    std::int32_t commanded = 0;  // commanded this season
    Fixed weight;
};

class PrestigeSystem final : public System {
public:
    PrestigeSystem(PrestigeData data, const AgendaSystem* agenda, const DemographySystem* demography,
                   const AssemblySystem* assembly);

    std::string_view name() const noexcept override { return "prestige"; }
    void on_day(World& world) override;
    bool has_state() const noexcept override { return !castros_.empty(); }

    void set_food(const FoodSystem* food) noexcept { food_ = food; }
    // The mountain (owned by the same world, may be null; M1c, ADR 0075): the
    // burns you ordered that escaped (event 48 with kBurnEscaped, recorded at
    // the end of the day, after the prestige) are applied the next morning,
    // with confianza_escape of monte.json to each house hurt.
    void set_mountain(const MountainSystem* mountain) noexcept { mountain_ = mountain; }
    // The people from outside (ADR 0091, may be null): the trust of causes 25 and 26.
    void set_arrivals(const ArrivalsSystem* arrivals) noexcept { arrivals_ = arrivals; }
    // What the goals and the concord read (calidad 0082 e; any may be null).
    void set_readers(const ConflictSystem* conflicts, const ConstructionSystem* construction, const SkillsSystem* skills,
                     const ZonesSystem* zones) noexcept {
        conflicts_ = conflicts;
        construction_ = construction;
        skills_ = skills;
        zones_ = zones;
    }
    OrderResult on_order(World& world, const Order& order) override;

    // ---- calidad 0082 e: concord and goals (read only; the text, the criteria)
    // The concord of the castro today (P1350): one definition for the header,
    // the assembly, the event and the goal «paz».
    Concord concord(const World& world, SettlementId settlement) const;
    // How goal `goal` stands today (P1349): one definition for the offer, the
    // judging and the header.
    GoalProgress goal_progress(const World& world, SettlementId settlement, std::uint8_t goal) const;
    // Whether an order 752 with `goal` could apply on `day` (kNone if so).
    std::uint32_t goal_reason(SettlementId settlement, std::uint8_t goal, std::int64_t day) const noexcept;

    // Switches the command on for a castro (the rank from today's trust, the
    // prestige at prestigio_inicial). False if already on or unknown.
    bool enable(World& world, SettlementId settlement);
    bool enabled_for(SettlementId settlement) const noexcept { return castro(settlement) != nullptr; }
    const CastroPrestige* castro(SettlementId id) const noexcept;
    // Test hook (unit tests only, P658): puts an enabled castro in `rank` with
    // `prestige` (clamped 0-100) until the next close moves the rank again.
    // It changes saved state like any order would; never used by a game.
    bool set_test_rank(SettlementId settlement, std::uint8_t rank, std::int32_t prestige) noexcept;

    // ---- read by whoever spends (zones, assembly; the conflicts with C1)
    // Prestige that can still be spent today: what there is minus what was
    // already recorded today and not yet subtracted. 0 without command.
    std::int32_t available(const World& world, SettlementId settlement) const noexcept;
    std::uint8_t rank(SettlementId settlement) const noexcept;
    // Whether `amount` can be spent today with at least `min_rank`:
    // order_reason::kNone, or kNotPossible (rank too low, not enough prestige,
    // no command in the castro).
    std::uint32_t can_spend(const World& world, SettlementId settlement, std::int32_t amount,
                            std::uint8_t min_rank) const noexcept;
    // The price of commanding an errand that `person` refused with `reason`
    // (zone_code): mandar_min + (100 - trust) x (mandar_max - mandar_min) / 100,
    // plus mandar_razon_fuerte for a strong reason (enough given, the
    // harvest), up to mandar_max. -1 if that "no" cannot be commanded (in bed,
    // a baby, too young or old, already out...: P651).
    std::int32_t command_price(const World& world, PersonId person, std::uint8_t reason) const;
    static bool commandable(std::uint8_t reason) noexcept;
    // The price of imposing a lost vote with `against` (0-1) of the weight
    // against: imponer_min + against x (imponer_max - imponer_min).
    std::int32_t impose_price(Fixed against) const noexcept;

    // ---- read by the assembly (its trust is base + this offset, clamped 0-100)
    std::int32_t trust_offset(PersonId id) const noexcept {
        return id >= 1 && id <= offsets_.size() ? offsets_[id - 1] : 0;
    }

    // The houses of the player's castro as the close of `season` (a Season
    // index) would count them today: well, neutral or badly off and why (the
    // close of the open season and the text's test view use it). Read only.
    std::vector<HouseSeasonView> season_houses(const World& world, SettlementId settlement, std::int32_t season) const;
    // The open season's index of a castro (-1 without command).
    std::int32_t open_season(SettlementId settlement) const noexcept {
        const CastroPrestige* c = castro(settlement);
        return c != nullptr ? c->season : -1;
    }

    // Decision 0105 74 b: what is judged by its results, pending (sixth part
    // of the block). A proposal of yours (passed or reduced, of a kind that can
    // be judged: 106 at the harvest, 114 the afternoon it burns, 115 at 365
    // days; P1898), or a house you lent to (900) or opened the reserve to (901)
    // in a hard year, judged at the next harvest (the 1st of meta_mes_siega).
    struct Pending {
        OrderId order = kNoOrder;   // the proposal's order (0 for a share)
        std::uint8_t what = 0;      // result_code::kPending...
        std::uint8_t state = 0;     // result_code::kState... bits
        std::int64_t day = 0;       // decided or lent
        std::int64_t judge = -1;    // the day it is judged (-1: by its event, the 114)
        PersonId house = kNobody;   // a share: a member of the house it went to (its lowest that day)
        friend bool operator==(const Pending&, const Pending&) = default;
    };
    std::span<const Pending> pending() const noexcept { return pending_; }
    // Whether the harvest that feeds `day` (the agricultural year whose
    // harvest last passed the 1st of meta_mes_siega) was a year of scarcity or
    // a bad one (P1898): the food doubles the prestige of cause 12 then, with
    // the same cap. False without command or before the year was seen.
    bool hard_year(const World& world, SettlementId settlement, std::int64_t day) const noexcept;
    // The hook of the pleas (P1898, «mediar en paz»): the trust each of the two
    // houses of a dispute mediated in peace gains that evening, given through
    // ConflictSystem::plea_trust() with trust_cause::kMediatedPeace.
    std::int32_t mediate_trust() const noexcept { return data_.params.trust_mediate; }

    // The rank of a mean trust (the thresholds of data).
    std::uint8_t rank_of(std::int32_t mean_trust) const noexcept;
    const PrestigeData& data() const noexcept { return data_; }

    std::uint64_t state_hash() const noexcept override;
    void save(Writer& out) const override;
    bool load(Reader& in) override;

private:
    struct PersonSeason {
        std::uint8_t hungry = 0;   // went hungry this season (weekly sample)
        std::uint16_t errands = 0; // errands accepted or commanded this season
        std::uint8_t commanded = 0; // errands commanded this season
        // E2e (cause 15): days of this season the house was below lo justo
        // while the castro could have covered it (weekly look, 7 a look).
        std::uint8_t short_days = 0;
        bool old_part_empty() const noexcept { return hungry == 0 && errands == 0 && commanded == 0; }
        friend bool operator==(const PersonSeason&, const PersonSeason&) = default;
    };
    CastroPrestige* castro_mut(SettlementId id) noexcept;
    void apply_today(World& world);
    void close_season(World& world, CastroPrestige& c, std::int32_t closed_season);
    // E2e: the economy at the close (causes 11, 15 and 16), recorded as
    // kPrestigeSeason; returns the prestige it changes. `base` is the
    // prestige after the houses of the close: the stores (11) come alone and
    // raise it only up to techo_pasivo, as the houses well (P1303).
    std::int32_t close_economy(World& world, CastroPrestige& c, std::int32_t closed_season,
                               const std::vector<HouseSeasonView>& closes, const std::vector<PersonId>& houses,
                               std::int32_t base);
    void change_house_trust(World& world, std::span<const PersonId> houses, PersonId house, PersonId head,
                            std::int32_t base, std::int32_t delta, std::uint32_t cause);
    std::int32_t mean_trust(const World& world, SettlementId settlement) const;
    PersonSeason& person(PersonId id);
    // Calidad 0082 e.
    void make_offer(World& world, CastroPrestige& c);
    void judge_goal_at(World& world, CastroPrestige& c, std::uint8_t goal, bool final);
    void look_concord(World& world, CastroPrestige& c);
    std::int32_t herd_per_mouth(const World& world, SettlementId settlement) const;  // x 1000, -1 unknown
    // Decision 0105.
    void see_year(CastroPrestige& c);
    std::uint8_t feeding_class(const World& world, const CastroPrestige& c, std::int64_t day) const noexcept;
    void read_results(World& world, std::span<const Event> todays);
    void judge_results(World& world, CastroPrestige& c);
    void judge_proposal(World& world, CastroPrestige& c, Pending& pending, bool went);
    void toward_middle(World& world, const std::vector<HouseSeasonView>& closes, const std::vector<PersonId>& houses);
    void right_after_all(World& world, CastroPrestige& c, const std::vector<PersonId>& houses);
    // Whether a member of the house of `member` (today's households) was in
    // hunger media at a weekly look from `since` on.
    bool house_hungry_since(const World& world, std::span<const PersonId> houses, PersonId member, std::int64_t since) const;

    PrestigeData data_;
    const AgendaSystem* agenda_ = nullptr;
    const DemographySystem* demography_ = nullptr;
    const AssemblySystem* assembly_ = nullptr;
    const FoodSystem* food_ = nullptr;
    const MountainSystem* mountain_ = nullptr;
    const ArrivalsSystem* arrivals_ = nullptr;
    const ConflictSystem* conflicts_ = nullptr;
    const ConstructionSystem* construction_ = nullptr;
    const SkillsSystem* skills_ = nullptr;
    const ZonesSystem* zones_ = nullptr;
    std::vector<CastroPrestige> castros_;  // sorted by id
    std::vector<std::int32_t> offsets_;    // index = PersonId - 1 (trust offset)
    std::vector<PersonSeason> season_;     // index = PersonId - 1
    std::vector<Pending> pending_;         // in the order they came
    std::vector<std::int32_t> mid_hunger_; // index = PersonId - 1: the last weekly look in hunger media, day + 1 (0: never)
};

}  // namespace galsim
