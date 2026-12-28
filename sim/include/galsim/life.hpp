#pragma once

// The two ways of playing (decision 0052 of the director, 0054: question 18b;
// design docs/diseno/modos-de-juego.md §7, §11.1; ADR 0053, stage M1):
//
//  - "El común" (play_mode::kCommon, the default): the player organises the
//    castro and may go down to one person and back (the text's llevar/soltar,
//    ADR 0050). The system has no state at all: every common game keeps its
//    hash and its save, bit for bit.
//  - "Una vida" (play_mode::kLife): the player is one person of the castro.
//    The organiser has no voice (the world refuses proposals and build
//    orders), the person is chosen with order 606 and may keep routines of
//    their own ("mis tardes", order 605).
//
// Every day of "Una vida", the people who come up to the led person (P474):
// who, in which slot and why, from what the core already knows (an ill
// housemate, a house short of food, the eve of the assembly, someone who
// works at the same place...). They are drawn from the start-of-day state
// (a summary taken at the end of the day before) and the plans the agenda
// expected before the person's decisions, each with its own stream (tag
// "LIFE"), so no decision of the day changes them and nobody else's
// randomness moves. They are recorded as event_kind::kApproach.
//
// What cuts the time (§7.2, P425; P475): life_cuts() for the day the led
// person lived and common_cuts() for "seguir hasta aviso" in El común. Pure
// functions of a lived day: front-ends (the text, later Unreal) use them to
// stop the compressed time and say why.

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <map>
#include <utility>
#include <vector>

#include "galsim/agenda.hpp"
#include "galsim/fixed.hpp"
#include "galsim/json.hpp"
#include "galsim/needs.hpp"
#include "galsim/talk.hpp"
#include "galsim/world.hpp"

namespace galsim {

class AssemblySystem;
class ConflictSystem;
class ConstructionSystem;
class FoodSystem;
class LarderSystem;
class ZonesSystem;

namespace play_mode {
inline constexpr std::uint8_t kCommon = 0;  // "El común"
inline constexpr std::uint8_t kLife = 1;    // "Una vida"
inline constexpr std::uint8_t kModes = 2;
}  // namespace play_mode

// Why someone comes up to the led person (value of kApproach). Fixed codes:
// only append.
namespace approach_code {
inline constexpr std::uint8_t kCareForMe = 1;  // an ill housemate asks her to stay (talk "cuidame")
inline constexpr std::uint8_t kAssembly = 2;   // tomorrow is the assembly
inline constexpr std::uint8_t kHowAreYou = 3;  // she was ill or is worn out: "¿cómo estás?"
inline constexpr std::uint8_t kFood = 4;       // a house short of food asks hers for some
inline constexpr std::uint8_t kHelp = 5;       // a housemate asks for a hand with their task (talk "ayuda")
inline constexpr std::uint8_t kChat = 6;       // someone working at the same place comes to talk
// E2d (§16.6, P1279): a kin house asks hers to lend grain (detail 0) or seed (detail crop + 1); the
// food's request of the day (FoodSystem::life_ask), answered with the order 905.
inline constexpr std::uint8_t kLend = 7;
// E3c (economia.md §17.7, P1133): the trade of the week reaches her house as the one that gives;
// the food's offer of the day (FoodSystem::life_offer), answered with the order 914.
inline constexpr std::uint8_t kTrade = 8;
inline constexpr std::uint8_t kMotives = 9;
// kApproach value: motive | slot << 8 | detail << 16.
constexpr std::int64_t value(std::uint8_t motive, std::size_t slot, std::uint8_t detail = 0) noexcept {
    return motive | (static_cast<std::int64_t>(slot) << 8) | (static_cast<std::int64_t>(detail) << 16);
}
constexpr std::uint8_t motive_of(std::int64_t value) noexcept { return static_cast<std::uint8_t>(value & 0xFF); }
constexpr std::size_t slot_of(std::int64_t value) noexcept { return static_cast<std::size_t>((value >> 8) & 0xFF); }
constexpr std::uint8_t detail_of(std::int64_t value) noexcept { return static_cast<std::uint8_t>((value >> 16) & 0xFF); }
}  // namespace approach_code
// The words of a chat without a topic (detail of kChat, P588), drawn by the
// core so that the conditions hold (both at work, at home, the evening) and the
// same phrase is never read two days in a row (CH10). Fixed codes: only append.
namespace chat_code {
inline constexpr std::uint8_t kComes = 1;    // "Se te acerca N a charlar un rato"
inline constexpr std::uint8_t kWorking = 2;  // "N se pone a tu lado y charláis mientras trabajáis" (both at a task)
inline constexpr std::uint8_t kWeather = 3;  // "N se para contigo a hablar del tiempo"
inline constexpr std::uint8_t kRoad = 4;     // "N te cuenta lo que ha visto por el camino"
inline constexpr std::uint8_t kYours = 5;    // "N te pregunta por los tuyos" (not someone of her house)
inline constexpr std::uint8_t kStays = 6;    // "N se queda un rato contigo"
inline constexpr std::uint8_t kHearth = 7;   // "N se sienta contigo junto al fuego" (her house, at home)
inline constexpr std::uint8_t kPokes = 8;    // "N te habla mientras atiza el fuego" (her house, at home)
inline constexpr std::uint8_t kBedtime = 9;  // "N se queda contigo un rato antes de dormir" (her house, at home, evening)
inline constexpr std::uint8_t kTopic = 10;   // M2: a chat with a topic (the words are those of the kTalk)
inline constexpr std::uint8_t kThanks = 11;  // P952: N thanks her for a promise kept within 7 days (company line)
inline constexpr std::uint8_t kVisitThanks = 12;  // P1049: the visited (or who receives her) thanks her that same evening
inline constexpr std::uint8_t kVisitor = 13;      // P1175: someone of another house comes to her house (arrival and company line)
// E2d (§20 of the bank): a house gives back to hers what it was lent (92 all / not all), or the
// house that lent to hers forgives it (94); a company line at home in the evening, from its head.
inline constexpr std::uint8_t kRepaid = 14;
inline constexpr std::uint8_t kRepaidPart = 15;
inline constexpr std::uint8_t kForgiven = 16;
inline constexpr std::uint8_t kCodes = 17;
}  // namespace chat_code
// Why the house asks "¿cómo estás?" (detail of kHowAreYou, P547), from the
// mildest: a new one comes before como_esta_rearme days only if it is worse.
namespace how_code {
inline constexpr std::uint8_t kWornOut = 1;  // below umbral_muy in the slot: "Se te ve rendida."
inline constexpr std::uint8_t kCatarro = 2;  // a catarro in the last dias_enfermedad_reciente days: "Te hemos visto mal."
inline constexpr std::uint8_t kIll = 3;      // fever or mal de pecho: "Te hemos visto mal."
// P1285: she expects a child (embarazo_se_sabe_dias; from another house,
// embarazo_se_nota_dias). Asked only when none of the above, apart from them
// (como_esta_embarazo_dias); never counted as worse than any of them.
inline constexpr std::uint8_t kExpecting = 4;
}  // namespace how_code

// What cuts the time (§7.2). Fixed codes: only append.
namespace cut_code {
inline constexpr std::uint8_t kApproach = 1;     // someone comes to talk (who)
inline constexpr std::uint8_t kBody = 2;         // detail: cut_body
inline constexpr std::uint8_t kStorm = 3;        // it starts to rain hard
inline constexpr std::uint8_t kHouse = 4;        // detail: cut_house; who
inline constexpr std::uint8_t kAssembly = 5;     // today is the assembly (the horn)
inline constexpr std::uint8_t kTaskDone = 6;     // a task of the house's work is done (who: the work)
inline constexpr std::uint8_t kDeath = 7;        // El común: someone of the castro died (who)
inline constexpr std::uint8_t kChestIll = 8;     // El común: a mal de pecho (who)
inline constexpr std::uint8_t kAssemblyEve = 9;  // El común: tomorrow is the assembly
inline constexpr std::uint8_t kFoodLow = 10;     // El común: a house in «escasez» that does not reach the harvest (P1536; detail 1 first, 2 again, 3 the long hunger of P1861; who: the house)
inline constexpr std::uint8_t kConflict = 11;    // Una vida: her house in a fight or set aside (detail: cut_conflict; P806)
inline constexpr std::uint8_t kPromiseTask = 12; // Una vida: the dawn of a promise whose task of her house changed (P966; who: with whom)
inline constexpr std::uint8_t kFireEscape = 13;  // El común: the fire reached a field, a roof or a neighbour (detail mountain_code::kCutEscape; who: the house that answers) or a patch lost soil (kCutSoil)
inline constexpr std::uint8_t kVisit = 15;       // Una vida: the evening of a visit (P1050; detail: promise_state; who: whom she visits)
inline constexpr std::uint8_t kBurnEve = 14;     // El común: the eve of a common burn (detail kCutWind or kCutLate; who: the event 86's value)
inline constexpr std::uint8_t kSeedLow = 16;     // El común: a house in «escasez» of seed in its asking window, nobody lent it (P1538; detail: crop; who: the house)
}  // namespace cut_code
namespace cut_conflict {
inline constexpr std::uint8_t kFight = 1;     // a conflict of her house ended in a fight (who: the conflict)
inline constexpr std::uint8_t kSetAside = 2;  // the other houses set hers aside (who: the conflict)
inline constexpr std::uint8_t kLeaveWarning = 3;  // a house talks of leaving because of hers (who: that house; the text, P946)
inline constexpr std::uint8_t kTheftCase = 4;     // more is known of the theft against her house (who: the case; the text, P1449)
}  // namespace cut_conflict
namespace cut_body {
inline constexpr std::uint8_t kVeryTired = 1;
inline constexpr std::uint8_t kExhausted = 2;
inline constexpr std::uint8_t kHungry = 3;   // the first day of hunger, and the day it starts to cost work
inline constexpr std::uint8_t kSoaked = 4;   // rained on, with more than the tolerance today
inline constexpr std::uint8_t kIll = 5;      // fever or mal de pecho at dawn
}  // namespace cut_body
namespace cut_house {
inline constexpr std::uint8_t kBirth = 1;
inline constexpr std::uint8_t kDeath = 2;
inline constexpr std::uint8_t kIll = 3;  // fell ill (fever or mal de pecho) yesterday
// P1627: the death of her close kin of another house (parents, children, brothers and
// sisters), as a death of her house; the other deaths of the castro, at night.
inline constexpr std::uint8_t kKinDeath = 4;
}  // namespace cut_house

struct TimeCut {
    std::uint8_t slot = 0;  // 0 morning, 1 afternoon, 2 evening (El común: 0)
    std::uint8_t kind = 0;  // cut_code
    std::uint8_t detail = 0;
    std::uint64_t who = 0;  // person or work, by kind
};

// What the led person brings to her lived day, read at its start by the front-end.
struct DayStart {
    std::array<Fixed, agenda_code::kSlots> levels{};  // rest at the start of each slot (before the needs)
    NeedsSystem::Exposure exposure;                  // her day under its weather
    std::int32_t hunger_days = 0;                    // food hunger counter at dawn
    std::uint8_t health = 0;                         // needs_code health at dawn
    std::vector<PersonId> housemates;                // her house at dawn (without her)
};

struct LifeParams {
    std::int32_t lead_min_age = 12;      // edad_minima_llevar
    std::int32_t approach_min_age = 6;   // edad_minima_abordar
    std::int32_t max_per_day = 3;        // max_abordajes_dia
    std::int32_t recent_ill_days = 3;    // dias_enfermedad_reciente
    std::int32_t chats_that_cut = 1;     // charlas_que_cortan: the rest are said in passing (P501)
    std::int32_t food_warn_last_days = 7;  // aviso_comida_dias_ultimo: the second cut of P1536, with this left (and P972)
    std::int32_t food_warn_rearm_days = 30;  // aviso_comida_rearme: the same warning, not again before this
    std::int32_t help_same_person_days = 7;  // ayuda_dias_misma_persona: the same person asks again from this (P546)
    std::int32_t help_max_week = 2;          // ayuda_max_semana: at most this many in any 7 days in a row (P546)
    std::int32_t help_kinship = 3;           // ayuda_parentesco_max: kin who may ask, generations summed (P546, P531)
    std::int32_t how_rearm_days = 3;         // como_esta_rearme: not again before this unless she got worse (P547)
    std::int32_t chat_same_person_days = 3;  // charla_dias_misma_persona: the same person chats again from this (P585)
    std::int32_t house_chats_day = 1;        // charlas_casa_dia: chats of her own house in a day, at most (P586)
    std::int32_t food_same_house_days = 14;  // comida_dias_misma_casa: the same house asks for food again from this (P972)
    // P1175: the visit that comes to her house (vida.json; equilibrium, not measured).
    Fixed visitor_chance;                     // visita_viene_prob: each day with a fact of her house in force
    std::int32_t visitor_week_max = 2;        // visita_viene_semana_max: at most this many in any 7 days
    std::int32_t visitor_trust = 60;          // visita_viene_confianza: without kin, the trust of their house at least this
    std::int32_t visitor_birth_days = 40;     // visita_viene_dias_nacimiento: a birth brings visits these days (P1207: the puerperium)
    std::int32_t visitor_convalescence_days = 5;  // visita_viene_dias_convalecencia: P1207, the days after getting up from bed
    std::int32_t visitor_birth_trust = 40;    // visita_viene_confianza_nacimiento: P1222, a neighbour woman for a birth
    // P1285 (calidad 0082 §13.2): the pregnancy in sight, in days before the birth.
    std::int32_t expecting_known_days = 190;  // embarazo_se_sabe_dias: she and her house know it
    std::int32_t expecting_seen_days = 120;   // embarazo_se_nota_dias: it shows to everyone
    std::int32_t expecting_moves_days = 140;  // embarazo_se_mueve_dias: «la criatura se mueve»
    std::int32_t expecting_how_days = 14;     // como_esta_embarazo_dias: «¿cómo estás?» for it, not again before
    Fixed short_weeks;                   // semanas_escasez: a house below asks for food
    Fixed spare_weeks;                   // semanas_sobra: ... to one with at least this
    std::array<Fixed, approach_code::kMotives> chance{};  // p_<motive> (chat: per slot)
};

// M2 (conversacion.md §7.3): what a promise is about. Fixed codes: only append.
namespace promise_kind {
inline constexpr std::uint8_t kVisit = 1;  // go to see someone (in the castro that evening)
inline constexpr std::uint8_t kWork = 2;   // a hand in a house's work
inline constexpr std::uint8_t kReap = 3;   // help a house reap
inline constexpr std::uint8_t kWood = 4;   // bring a load of wood
inline constexpr std::uint8_t kLoad = 5;   // bring a load of the pile for a house's work (9c)
inline constexpr std::uint8_t kMind = 6;   // mind a house's child (9a)
inline constexpr std::uint8_t kLast = kMind;  // the highest kind; a new kind moves this (save/load check it)
}  // namespace promise_kind
// QA 2 of M2 (Q2-5, Q2-11): whom a visit is to and how her answer said it. Fixed codes.
namespace visit_words {
inline constexpr std::uint8_t kHouse = 0;    // «Iré a verlos» (topic 3): anyone of the visited house
inline constexpr std::uint8_t kOne = 1;      // «Iré a ver{lo|la}» (topic 2): the person
inline constexpr std::uint8_t kByHouse = 2;  // «Pasaré por su casa» (topic 2, hunger): anyone of that house
inline constexpr std::uint8_t kLast = kByHouse;
}  // namespace visit_words
// P1175, P1207: why a visit comes to her house (Visitor::why, HouseNews::why). Fixed codes.
namespace visitor_why {
inline constexpr std::uint8_t kBed = 1;            // someone of her house (or she) in bed
inline constexpr std::uint8_t kBirth = 2;          // a birth (visita_viene_dias_nacimiento days)
inline constexpr std::uint8_t kDeath = 3;          // a death (the validity of 3c)
inline constexpr std::uint8_t kConvalescence = 4;  // P1207: up from bed, visita_viene_dias_convalecencia days
inline constexpr std::uint8_t kLast = kConvalescence;
}  // namespace visitor_why
// P1168, P1220, P1221 a: why an answer is said as «Cuando pueda, iré.» (LifeSystem::answer_soon).
namespace answer_soon_code {
inline constexpr std::uint8_t kNone = 0;
inline constexpr std::uint8_t kPuerperium = 1;  // P1168
inline constexpr std::uint8_t kTaken = 2;       // P1220: that slot of tomorrow is already promised
inline constexpr std::uint8_t kAssembly = 3;    // P1221 a: tomorrow's evening is the assembly's
}  // namespace answer_soon_code
namespace promise_state {
inline constexpr std::uint8_t kOpen = 1;
inline constexpr std::uint8_t kKept = 2;
inline constexpr std::uint8_t kBroken = 3;
inline constexpr std::uint8_t kVoid = 4;  // she could not (ill, the activity is not possible): no cost
// P966: the dawn of the promise's day, the task of her house in that slot is not the one
// warned of when she accepted; the value carries the new one (agenda_code::kNone: no task
// of her house any more, and no line). Not a closing state: the promise stays open.
inline constexpr std::uint8_t kRewarned = 5;
// P1048, P1051: she went but found nobody to visit (or the work had no task she could do):
// a closing state without cost, reproach nor trust.
inline constexpr std::uint8_t kInVain = 6;
}  // namespace promise_state
// P1164 (§12.16): why a promise went in vain, in bits 24-31 of its kInVain kPromise value
// (0x80 | at dawn 0x40 | reason); without the 0x80 bit, a promise in vain of before P1164 (the
// visit without anybody, the work without a task she could do: bits 24-31 are the warning).
namespace promise_vain {
inline constexpr std::uint8_t kFever = 1;  // the calentura the agenda sends home
inline constexpr std::uint8_t kBed = 2;    // in bed (mal de pecho)
inline constexpr std::uint8_t kWound = 3;  // a wound in bed
inline constexpr std::uint8_t kWork = 4;   // the work of that house has nothing to work on today (calendar, paused)
// QA 4 (Q4-2, P1226): the work's real reason, said with motivo_obra (2 done, 1 no material).
inline constexpr std::uint8_t kWorkDone = 5;      // that house has no open work any more
inline constexpr std::uint8_t kWorkMaterial = 6;  // that house's work is short of a material (work_short_material)
inline constexpr std::uint8_t kAssembly = 7;      // P1221: the evening of a visit is the assembly's
inline constexpr std::uint8_t kNobody = 8;        // P1048: she went and nobody of that house was there
inline constexpr std::uint8_t kMarked = 0x80;
inline constexpr std::uint8_t kAtDawn = 0x40;
}  // namespace promise_vain
constexpr std::uint8_t promise_vain_why(std::int64_t value) noexcept {
    const auto bits = static_cast<std::uint8_t>((value >> 24) & 0xFF);
    // 0xFF: an in vain of before QA 4 without a warning (agenda_code::kNone), not a reason.
    return (bits & promise_vain::kMarked) != 0 && bits != 0xFF ? static_cast<std::uint8_t>(bits & 0x3F) : 0;
}
constexpr bool promise_vain_at_dawn(std::int64_t value) noexcept {
    const auto bits = static_cast<std::uint8_t>((value >> 24) & 0xFF);
    return (bits & promise_vain::kMarked) != 0 && bits != 0xFF && (bits & promise_vain::kAtDawn) != 0;
}
// P971: who told her of the fact a promise answered (bits 32-63 of the kPromise value; 0:
// the same as the promise's `with`, or a promise of before).
constexpr PersonId promise_told_of(std::int64_t value) noexcept {
    return static_cast<PersonId>((static_cast<std::uint64_t>(value) >> 32) & 0xFFFFFFFFU);
}
// P961: the task the warning named, in the kPromise value (bits 24-31; agenda_code::kNone
// if there was no warning).
constexpr std::int64_t promise_warned_of(std::int64_t value) noexcept { return (value >> 24) & 0xFF; }
// M2: the effect of an answer (kTalkAnswer value >> 8). Fixed codes: only append.
namespace talk_effect {
inline constexpr std::uint8_t kNothing = 0;
inline constexpr std::uint8_t kKnows = 1;
inline constexpr std::uint8_t kPromise = 2;
inline constexpr std::uint8_t kTrust = 3;    // a trust change (kTrustChange beside it)
inline constexpr std::uint8_t kPardon = 4;
inline constexpr std::uint8_t kSoftNo = 5;   // a request left without answer: no cost
}  // namespace talk_effect
// P972: the kTalkAnswer of the request for food carries this chat number (bits 16-23).
inline constexpr std::size_t kFoodAnswerChat = 0xFF;
constexpr std::int64_t talk_value(std::uint8_t topic, std::uint8_t tmpl, std::uint8_t text, std::size_t slot) noexcept {
    return topic | (static_cast<std::int64_t>(tmpl) << 8) | (static_cast<std::int64_t>(text) << 16) |
           (static_cast<std::int64_t>(slot) << 24);
}
constexpr std::uint8_t talk_topic_of(std::int64_t v) noexcept { return static_cast<std::uint8_t>(v & 0xFF); }
constexpr std::uint8_t talk_template_of(std::int64_t v) noexcept { return static_cast<std::uint8_t>((v >> 8) & 0xFF); }
constexpr std::uint8_t talk_text_of(std::int64_t v) noexcept { return static_cast<std::uint8_t>((v >> 16) & 0xFF); }
constexpr std::uint8_t talk_slot_of(std::int64_t v) noexcept { return static_cast<std::uint8_t>((v >> 24) & 0xFF); }
// P1244 (CT9b): the kTalk value carries 24 bits of the fact's key (bits 32-55), so the same
// phrase of the same fact is found in the log whoever said it.
constexpr std::int64_t talk_value(std::uint8_t topic, std::uint8_t tmpl, std::uint8_t text, std::size_t slot, std::uint64_t key) noexcept {
    return talk_value(topic, tmpl, text, slot) | static_cast<std::int64_t>((key & 0xFFFFFFU) << 32);
}
constexpr std::uint32_t talk_fact_of(std::int64_t v) noexcept { return static_cast<std::uint32_t>((static_cast<std::uint64_t>(v) >> 32) & 0xFFFFFFU); }
// P1242 (conversacion.md §12.21): the answers of a chat of topic 10 by case, the first that
// holds (LifeSystem::dispute_case: one definition for the answers, the reply and --pruebas).
namespace dispute_case {
inline constexpr std::uint8_t kNone = 0;       // not topic 10, or 10h (its own answers, P1239)
inline constexpr std::uint8_t kClosed = 1;     // A: 10b, 10c
inline constexpr std::uint8_t kOutside = 2;    // B: a neighbour with a house of ours, open
inline constexpr std::uint8_t kParty = 3;      // C: who speaks is of one of the two houses
inline constexpr std::uint8_t kYourHouse = 4;  // D: her house is one of the two, a third speaks
inline constexpr std::uint8_t kThird = 5;      // E: the rest (the three of §13.3)
inline constexpr char kLetter[] = "-ABCDE";
}  // namespace dispute_case

struct LifeData {
    LifeParams params;
    // The chats' topics (charla.json, M2); without it, chats have no topic (M1).
    std::optional<TalkData> talk;
    // ayuda_actividades (P546): by agenda activity code, whether one may ask
    // her for a hand with it. A new activity is never in it by itself.
    std::vector<bool> help_activities;
    std::uint64_t fingerprint = 0;  // of the file, in the save: another vida.json is refused
};

struct LifeLoadResult {
    std::optional<LifeData> data;
    std::string error;
    explicit operator bool() const noexcept { return data.has_value(); }
};

// `agenda` resolves the activities of ayuda_actividades.
LifeLoadResult life_from_json(const json::Value& document, const AgendaData& agenda);
LifeLoadResult load_life(const std::string& path, const AgendaData& agenda);

class LifeSystem final : public System {
public:
    // All owned by the same world; any may be null (then the motives that need it never happen).
    LifeSystem(LifeData data, const AgendaSystem* agenda, const AssemblySystem* assembly, const FoodSystem* food,
               const NeedsSystem* needs, const ConstructionSystem* construction);

    std::string_view name() const noexcept override { return "life"; }
    // P1226 (QA 4, Q4-1): what is known at dawn closes today's promises in vain before the
    // agenda plans the day, so the agenda never puts a closed promise on her plan.
    void on_dawn(World& world) override;
    void on_day(World& world) override;
    OrderResult on_order(World& world, const Order& order) override;
    std::uint32_t veto(const World& world, const Order& order) const override;
    bool has_state() const noexcept override { return mode_ != play_mode::kCommon; }
    std::uint64_t state_hash() const noexcept override;
    void save(Writer& out) const override;
    bool load(Reader& in) override;

    // Sets the mode of a game that starts now (create_founding); `castro` is
    // the player's. False if the mode is unknown or a mode was already set.
    bool start(World& world, std::uint8_t mode, SettlementId castro);
    // P594: in "Una vida" the community marks the help's zones on the first
    // day (create_founding). Zone orders with an id up to `last` are the
    // community's and are not vetoed; the player's later ones still are.
    void allow_community_orders(OrderId last) noexcept { community_last_ = last; }
    // The orders of the community (ids up to this one), not the player's (P594).
    bool by_community(OrderId id) const noexcept { return community_last_ != kNoOrder && id <= community_last_; }
    std::uint8_t mode() const noexcept { return mode_; }
    SettlementId castro() const noexcept { return castro_; }
    // The person led in "Una vida" (kNobody until order 606, or after her death).
    PersonId led() const noexcept { return led_; }
    // Whether `id` may be led: alive, of the castro and old enough.
    bool can_lead(const World& world, PersonId id) const;

    struct Routine {
        std::uint8_t activity = agenda_code::kNone;  // kNone: no routine in this slot
        std::uint8_t place = agenda_code::kHome;
        std::int64_t since = 0;  // first day it applies: the day after the order (a lived slot never changes)
    };
    // The led person's routines (order 605), by slot: the agenda puts them on
    // top of her plan every day they fit (P427), like an order 600.
    const std::array<Routine, agenda_code::kSlots>& routines() const noexcept { return routines_; }

    struct Approach {
        PersonId who = kNobody;
        std::uint8_t motive = 0;
        std::uint8_t slot = 0;
        // Whether it stops the time: a chat after the first charlas_que_cortan
        // of the day is said in passing (P501), a chat of her own house never
        // cuts (P586), and a "¿cómo estás?" on a day her body already cut is
        // said in passing too (P547). Derived from the others.
        bool cuts = true;
        std::uint8_t detail = 0;  // kHowAreYou: how_code; kHelp: the activity asked (agenda code); kChat: chat_code
    };
    // ---- M2: the topics of the chats (conversacion.md §3-§7, §12).
    // A fact that may become a topic (from the log of the day before, or of
    // the state of today), copied the day it happened.
    struct TalkFact {
        std::int64_t day = 0;    // of the fact (validity counts from it)
        std::int64_t until = 0;  // last day it may be told
        std::uint8_t source = 0; // talk_source
        std::uint8_t tmpl = 0xFF;  // fixed template, or 0xFF: chosen by who tells it
        bool with_you = false;     // topic 7 "contigo"
        PersonId about = kNobody;  // the person it is about (or the reference of the house)
        PersonId house = kNobody;  // a member of the house concerned (kNobody: none)
        PersonId other = kNobody;  // a second person (the partner, the one infected, who asks...)
        std::int64_t value = 0;    // by source: crop, cause, task, zone kind, line...
        std::uint64_t key = 0;     // the matter (no repeating, what she knows)
    };
    struct TalkLine {
        PersonId who = kNobody;
        std::uint8_t slot = 0;
        std::uint8_t topic = 0;
        std::uint8_t tmpl = 0;
        std::uint8_t text = 0;
        bool cuts = false;
        bool grave = false;        // cuts after the first (§6)
        std::uint8_t grade = 0;    // 1 she saw it ("lo vio"), 2 she was told ("se dice")
        bool second = false;       // second voice of a fact (P925)
        bool evening = false;      // P949: the evening of an empty day (someone of her house tells news of others)
        bool house_cut = false;    // P948: the unexpected of her house (topics 2 and 3) that cuts, once a day
        bool helped = false;       // P957: who tells the work is not of the house and worked on it that day («lo vio»)
        std::uint8_t answer = 0;   // 1-3 given (0: the default at night)
        TalkFact fact;
    };
    struct Known {
        std::int64_t day = 0;
        std::uint64_t key = 0;
        std::uint8_t topic = 0;
        std::uint8_t tmpl = 0;
        std::uint8_t grade = 0;  // 1 she was told by who saw it, 2 "se dice"
        PersonId teller = kNobody;
        PersonId about = kNobody;
    };
    struct Promise {
        std::int64_t day = 0;   // the day it is due
        std::uint8_t slot = 0;
        std::uint8_t kind = 0;  // promise_kind
        std::uint8_t activity = agenda_code::kNone;  // what the routine does then (kNone: just be in the castro)
        std::uint8_t place = agenda_code::kHome;
        PersonId with = kNobody;  // who asked (a member of the house)
        std::uint64_t key = 0;
        // P961: the task of her house the warning named when she accepted («(dejarás
        // {tarea})», promise_leaves then); agenda_code::kNone: no warning. Her house
        // reproaches the slot (7e) only for that task. P966: corrected the dawn of the
        // promise's day if the task changed (promise_state::kRewarned).
        std::uint8_t warned = agenda_code::kNone;
        // QA 2 of M2 (Q2-5 b, Q2-11): a visit is kept only with the visited person (kOne) or
        // someone of her house (kHouse, kByHouse) in the same place, never in her own house.
        // Who: the fact's person, or for a death someone close of the dead (see visit_target).
        // kNobody (a save of before): the house of `with`. For a promise to mind a child
        // (kMind, QA 0082), the child: the agenda puts it with her (kNobody: a save of before).
        PersonId visit = kNobody;
        std::uint8_t visit_words = visit_words::kHouse;
        // P971: who told her the fact (kNobody: the same as `with`). The promise is with the
        // house of the fact (`with`), the words of «Has cumplido» name who she told.
        PersonId told = kNobody;
    };
    // P1046-P1050: the visit of today's evening (derived, not saved: recomputed every day the
    // led person lives; the front-end and the criteria read it after the day).
    struct VisitDay {
        std::int64_t day = -1;
        PersonId target = kNobody;  // whom she goes to see (kOne) or a member of that house
        std::uint8_t words = visit_words::kHouse;
        // promise_state: kKept, kInVain, kBroken, kVoid; 0 if no visit was due today.
        std::uint8_t state = 0;
        bool went = false;          // her evening was the visit (reunirse at home, applied)
        PersonId host = kNobody;    // who receives her (the visited, or someone of that house); kNobody: nobody
        std::uint64_t key = 0;      // the fact the visit answered (not told again in that house that evening)
        std::vector<PersonId> there;  // that house at home in the evening, old enough to talk (not in bed)
    };
    const VisitDay& visit_today() const noexcept { return visit_; }
    // P1175: the visit that comes to her house this evening (derived, not saved; recomputed every
    // day she lives). Why: 1 someone of her house in bed, 2 a birth, 3 a death.
    struct Visitor {
        std::int64_t day = -1;
        PersonId who = kNobody;    // of another house
        std::uint8_t why = 0;      // visitor_why
        PersonId about = kNobody;  // the one in bed (or up from it), the baby, the dead
        bool neighbour = false;    // P1222: a neighbour woman without kin who comes for a birth (VV1)
    };
    const Visitor& visitor_today() const noexcept { return visitor_; }
    // P1175: whether facts of her house that bring a visit are kept (the last section of the block).
    bool has_house_news() const noexcept { return !news_.empty(); }
    // P1051: the work of another house a promise of `day` and `slot` asks her to work on
    // (the construction puts her first on a task of it): the member of that house
    // (`with`), or kNobody if none.
    PersonId promised_work_house(std::int64_t day, std::size_t slot) const noexcept;
    // The chats of the last day lived (derived), in slot order.
    std::span<const TalkLine> talks() const noexcept { return talks_; }
    std::span<const Known> known() const noexcept { return known_; }
    std::span<const TalkFact> facts() const noexcept { return facts_; }  // live topics (saved)
    std::span<const Promise> promises() const noexcept { return promises_; }
    // P957: how many (fact, person) witnesses of the works are kept (tests).
    std::size_t witness_count() const noexcept { return witnesses_.size(); }
    // The promise due in `slot` of `day`, if any (the agenda puts it on her plan like a routine).
    const Promise* promise_in(std::int64_t day, std::size_t slot) const noexcept;
    // The promise answer `answer` (1-3) to a chat of today would make, if any (§7.3,
    // P951: with her own house only for a request). One definition for the core, the
    // front-end and the criteria.
    std::optional<Promise> promise_for(const World& world, const TalkLine& line, std::uint8_t answer) const;
    // P1354: the answer (1-3) of a topic 1 chat whose words offer a hand in the harvest (0: none).
    std::uint8_t harvest_help_answer(const TalkLine& line) const;
    // P950: the task of her house a promise would leave (agenda activity), read from
    // what the agenda expects of her in that slot today; agenda_code::kNone if none.
    std::uint8_t promise_leaves(const World& world, const Promise& promise) const;
    // QA 2 of M2 (Q2-3): whether answer `answer` (1-3) of a chat of today can be given. Topic
    // 1 with someone of her house: the 1 («¿Y la vuestra…?») only with a text of the bank under
    // `de_tu_casa` (Iria's «¿Llegaremos?»). An answer not open is not taken (the default).
    // P1165: «Mañana iré a echarles una mano» only if that house has a work tomorrow that can be
    // worked by the calendar (and is not done); P1168: in the puerperium, an answer that would
    // promise going out is shown with other words and leaves the default's effect (still open).
    bool answer_open(const World& world, const TalkLine& line, std::uint8_t answer) const;
    // P1164, P1165: whether the house of `member` has, on `day`, an open work with a task the
    // calendar allows (its month, not paused) and «construir» is done that month. Read only.
    bool work_possible(const World& world, PersonId member, std::int64_t day) const;
    // P1164: why a promise due today can no longer be kept, known at dawn (promise_vain; 0: it can).
    // One definition for the core (the dawn closes it in vain) and the criteria.
    std::uint8_t dawn_vain(const World& world, const Promise& promise) const;
    // P1226: her body at the start of today's slots (the dawn: the needs only change it at
    // night), as a promise_vain reason (0: nothing keeps her). Read by the dawn and the night.
    std::uint8_t body_vain(const World& world) const;
    // P1219 b: whether slot `slot` of `led` went on a promise in vain on the day of `day` (that
    // day's events): then the slot it left is neither «dejado sin hacer», nor a reproach, nor trust.
    static bool slot_in_vain(std::span<const Event> day, PersonId led, std::uint64_t slot) noexcept;
    // P1225: `who` is the mother or father (1) or a sibling, half too (2) of `dead`, a child under 14
    // (the 3d of the bank); 0 otherwise. One definition for the core, the text and the criteria.
    static std::uint8_t child_death_kin(const World& world, PersonId dead, PersonId who);
    // Q4-2: the material the work of the house of `member` is short of (the pile short today,
    // or the fact «se han quedado sin …» still told), or nullopt. One definition for the core
    // (the reason of a work in vain) and the text («no hay {material}»).
    std::optional<std::uint8_t> work_short_material(const World& world, PersonId member) const;
    // P1168: the led person is a mother within dias_puerperio of a birth (actividades.json, the
    // agenda's postpartum_days), so an answer promising to go out (a visit, another house's work)
    // is not offered: «Cuando pueda, iré.», with the default's effect.
    bool puerperium(const World& world) const;
    bool outing_answer(const World& world, const TalkLine& line, std::uint8_t answer) const;
    // P1168, P1220, P1221 a: why an answer that would promise going out is said as «Cuando pueda,
    // iré.» (no promise, the default's effect; answer_soon_code), 0 if it is not. One definition
    // for the core (settle_talks), the front-end (the words and the hint) and the criteria.
    std::uint8_t answer_soon(const World& world, const TalkLine& line, std::uint8_t answer) const;
    // P1220: the promise already made for the slot of `day` (nullptr: none). `except`: the key of
    // the fact of the answer being asked about (its own promise is not «already»).
    const Promise* promise_taken(std::int64_t day, std::size_t slot, std::uint64_t except) const noexcept;
    // P1168: her own baby (alive, under the agenda's nursing days) she has with her in `slot`
    // today (the agenda's minder), or kNobody.
    PersonId baby_with_her(const World& world, std::size_t slot) const;
    // P1147, P1173: «descansar» and «reunirse» are no task anybody counts on her for; nor «duelo»
    // (P856: in Una vida going back to work the day after a death is her decision).
    // P1591: whether the talk keeps quiet for her in `slot` today (her house in mourning, or at
    // the door of another house in mourning in the evening): one definition for the core and D6.
    bool mourning_quiet(const World& world, std::size_t slot) const;
    bool counts_as_task(std::uint8_t activity) const noexcept {
        return activity != agenda_code::kNone && activity != agenda_code::kRest && activity != act_meet_ && activity != act_mourn_;
    }
    // P949 on/off (tools only, to measure the before): the evening of an empty day.
    void set_evening_news(bool on) noexcept { evening_on_ = on; }
    // P948 on/off (tools only).
    void set_house_cuts(bool on) noexcept { house_cuts_on_ = on; }
    // P1175 on/off (tools only, to measure the before of VV3).
    void set_visitors(bool on) noexcept { visitors_on_ = on; }
    // P972: whether the house of `asker` may ask her for food today (no request of that house
    // in comida_dias_misma_casa days, or below aviso_comida_dias_ultimo days of food once), and
    // the detail of the request (1: the one below that mark). One definition for the core and
    // the criteria.
    std::optional<std::uint8_t> food_request(const World& world, PersonId asker) const;
    // Whether a condition of the closed list holds for a chat of today (also
    // for the front-end: the words of the answers and the replies).
    bool talk_holds(const World& world, std::uint8_t condition, const TalkLine& line) const;
    // The trust her chats added to a house (by person, written in all members).
    std::int32_t talk_trust(PersonId id) const noexcept {
        return id != kNobody && id <= trust_.size() ? trust_[id - 1] : 0;
    }
    void set_zones(const ZonesSystem* zones) noexcept { zones_ = zones; }
    // M2b (§13.5): the conflicts of the castro (may be null): who is in a dispute, the herder's age.
    void set_conflicts(const ConflictSystem* conflicts) noexcept { conflicts_ = conflicts; }
    // P1156: what she knows of the side of a house in a dispute (the answer 1 of topic 10).
    struct Side {
        std::int64_t day = 0;
        std::uint32_t conflict = 0;   // the conflict id
        PersonId house = kNobody;     // the house of who told her (a member, its reference)
        PersonId side = kNobody;      // the house it is with (a member); that same house if it is a party; kNobody: none
    };
    std::span<const Side> sides() const noexcept { return sides_; }
    // P851: the house `speaker`'s house is with in the dispute of `fact` (topic 10): the house
    // itself if it is one of the two, the closest by kinship (<= 4) or kNobody (sin_lado).
    PersonId side_of(const World& world, PersonId speaker, const TalkFact& fact) const;
    // The members of the provisional household of `ref` today; whether `speaker` is kin (<= 4) of one.
    std::vector<PersonId> house_members(const World& world, PersonId ref) const;
    bool house_kin(const World& world, PersonId ref, PersonId speaker) const;
    // M2b: the two houses of a topic 10 fact (a member each, kNobody when one is a neighbour).
    static bool is_dispute_source(std::uint8_t source) noexcept {
        return source >= talk_source::kDisputeOpen && source <= talk_source::kLeaveTalk;
    }
    // P1242-P1243: the case (dispute_case) of a chat of topic 10; one definition for the answers
    // offered, their effect, the reply and --pruebas. kNone out of topic 10 and for 10h.
    std::uint8_t dispute_case(const World& world, const TalkLine& line) const;
    // The key of the fact of a dispute (52, 54, 68: by the conflict id), as collect_facts makes it
    // (QA of M2b, M5: `sabes` finds the conflict of what she knows).
    static std::uint64_t dispute_key(std::uint8_t source, std::uint32_t conflict) noexcept;
    // The answers of a case (2 or 3; the last is the default) and its default (1-3).
    static std::uint8_t dispute_answers(std::uint8_t c) noexcept {
        return c == dispute_case::kClosed || c == dispute_case::kOutside || c == dispute_case::kYourHouse ? 2 : 3;
    }
    // P1255: a rumour (topic 10, 10h and 7h-7l) of others starts to be told rumor_dias_min to
    // rumor_dias_max days after its day (uniform, TALK, a pure function of the seed and the fact;
    // derived, not saved), its validity moved whole. 0 for any other fact.
    std::int64_t rumor_delay(const World& world, const TalkFact& fact) const;
    // ... and the delay that holds for `speaker`: 0 if one of the two houses is hers or (10h) the
    // speaker went out of the castro today (P1159).
    std::int64_t rumor_wait(const World& world, const TalkFact& fact, PersonId speaker) const;
    // P1159: `speaker` went out of the castro today (pasture, errand, party).
    bool went_out_today(PersonId speaker) const;
    // P1163: the food light of the house of `who` as the larder shows it (yesterday's, with its
    // hysteresis; larder_code::kNoColour without a larder or a light). Only the replies read it.
    std::uint8_t food_light(PersonId who) const;
    void set_larder(const LarderSystem* larder) noexcept { larder_ = larder; }
    void set_talk_enabled(bool on) noexcept { talk_on_ = on; }  // tools only: M1 chats (no topics)
    // The funnel of each source (§12.7, criteria tool only; derived, not saved nor hashed):
    // facts created, facts someone at her place could have told in some slot, facts told.
    struct TalkFunnel {
        std::array<std::int64_t, talk_source::kSources> created{};
        std::array<std::int64_t, talk_source::kSources> tellable{};
        std::array<std::int64_t, talk_source::kSources> told{};
    };
    void set_talk_funnel(bool on) noexcept { funnel_on_ = on; }
    const TalkFunnel& talk_funnel() const noexcept { return funnel_; }
    bool talk_enabled() const noexcept { return talk_on_ && data_.talk.has_value(); }

    // The approaches of the last day lived (derived: also in the event log).
    std::span<const Approach> today() const noexcept { return today_; }
    std::int64_t today_day() const noexcept { return today_day_; }

    // The cuts of the day the led person just lived (call after step_days, on
    // the same world), in slot order.
    std::vector<TimeCut> life_cuts(const World& world, const DayStart& start) const;
    // P1627: a parent, child, brother or sister of the led person (of any house of her castro).
    bool close_kin(const World& world, PersonId id) const noexcept;
    // The serious cuts of El común for the day just lived in `castro`.
    std::vector<TimeCut> common_cuts(const World& world, SettlementId castro) const;
    // The food and seed cuts of common_cuts (P1536, P1538; read from the larder).
    void food_cuts(const World& world, SettlementId castro, std::vector<TimeCut>& cuts) const;

    const LifeData& data() const noexcept { return data_; }

private:
    // The start-of-day summary for tomorrow (taken at the end of every day,
    // and when the led person changes).
    void take_outlook(const World& world, std::int64_t for_day);
    void draw_approaches(World& world);
    // M2.
    void collect_facts(World& world);
    void add_fact(const TalkFact& fact);
    void draw_talk(World& world, std::size_t slot, std::span<const PersonId> who, Rng& rng, bool& chosen_topic,
                   PersonId& chosen);
    void settle_talks(World& world);
    void remember_side(const World& world, const TalkLine& line);  // P1156
    void settle_promises(World& world);
    // P972: the answer to today's request for food (order 607 with p2 = 1, or none: a soft no).
    void settle_food(World& world);
    // P1046-P1048: the visit of a promise due today, from the plans of today; `start`, her
    // plan at the start of the evening (Q15; nullptr: the real one).
    VisitDay visit_for(const World& world, const Promise& promise, const SlotPlan* start) const;
    std::uint8_t work_state(const World& world, const Promise& promise) const;  // P1051
    bool open_work_of(const World& world, PersonId member) const;               // Q4-2
    std::uint8_t work_vain_reason(const World& world, PersonId member) const;   // Q4-2: promise_vain
    // P966: the dawn of the promise's day, with today's real plan, the warning of each
    // promise due today is set to the task of her house it leaves now (kRewarned).
    void rewarn_promises(World& world);
    void change_trust(World& world, PersonId who, std::int32_t delta, std::uint32_t cause, PersonId object);
    void settle_repaid(World& world);  // E2d: 904 given back in time, trust +1 (cause 8)
    std::uint8_t template_for(const World& world, const TalkFact& fact, PersonId speaker) const;
    Fixed speaker_factor(const World& world, PersonId speaker) const;
    static constexpr std::uint8_t kNoVoice = 0, kFirstVoice = 1, kSecondVoice = 2;
    std::uint8_t second_voice(const TalkFact& fact, PersonId speaker, std::uint8_t topic) const;
    // `delay`: the fact's rumor_delay (P1255), computed once per fact and draw.
    Fixed speaker_weight(const World& world, const TalkFact& fact, PersonId speaker, std::uint8_t tmpl, Fixed factor,
                         std::int64_t delay) const;
    bool rumor_exempt(const TalkFact& fact, PersonId speaker) const;  // P1255: no delay for this speaker
    std::vector<std::pair<PersonId, std::uint32_t>> complaints_told(const World& world) const;  // P1261
    bool same_house(PersonId a, PersonId b) const noexcept;
    // The text of a chat (the conditions that hold, not said lately, P925): false if none.
    bool pick_text(const World& world, TalkLine& line, Rng& rng) const;
    // P949: whether the day planned so far brings something to decide (CH12), and the evening.
    bool day_has_something(const World& world, bool body_cut) const;
    void draw_evening(World& world, const SlotPlan& evening, std::span<const PersonId> housemates);
    // P953: a gossip of the same person and trade within dias_chisme_persona days.
    bool gossip_said(std::int64_t today, PersonId about, std::int64_t value) const noexcept;
    bool grave_talk(const World& world, const TalkLine& line) const;
    std::uint8_t tmpl_code(std::string_view id) const noexcept;

    LifeData data_;
    const AgendaSystem* agenda_;
    const AssemblySystem* assembly_;
    const FoodSystem* food_;
    // P522: last day each (house, mark) was warned in El común. Presentation only:
    // not saved, not hashed (after loading, a warning may come once more).
    mutable std::map<std::pair<PersonId, std::int32_t>, std::int64_t> food_warned_;
    const NeedsSystem* needs_;
    const ConstructionSystem* construction_;
    std::uint8_t build_activity_ = agenda_code::kNone;

    // State (only in "Una vida").
    std::uint8_t mode_ = play_mode::kCommon;
    SettlementId castro_ = kNoSettlement;
    PersonId led_ = kNobody;
    std::array<Routine, agenda_code::kSlots> routines_{};
    struct Outlook {
        bool ill = false;         // fever or mal de pecho
        bool recent = false;      // a catarro in the last recent_ill_days days
        bool worn_out = false;    // rest below umbral_muy last evening (kept in the save; P547 reads the slot level)
        bool chest = false;       // P1164: the illness is a mal de pecho (else, with `ill`, the calentura)
        bool in_bed = false;      // P1207: she is in bed (calentura, mal de pecho or a wound), as `bedridden` for the others
        PersonId house = kNobody; // her provisional household
        std::vector<PersonId> bedridden;  // housemates in bed (ids)
        PersonId food_asker = kNobody;    // head of the house shortest of food, if hers has to spare
    };
    Outlook outlook_;

    // M2 state (saved at the end of the block; one of before loads without it).
    std::vector<TalkFact> facts_;       // live topics from the log
    std::vector<Known> known_;          // what she knows (§7.2)
    std::vector<Promise> promises_;     // open promises (§7.3)
    // Talked about within dias_sin_repetir (P925: by fact, with the house and grade of each voice).
    struct Said {
        std::int64_t day = 0;
        std::uint64_t key = 0;
        PersonId house = kNobody;  // household of who said it
        std::uint8_t grade = 0;
    };
    std::vector<Said> said_;
    std::vector<std::int32_t> trust_;   // trust added by her chats, by person (§7.1)
    // P953: gossips of a trade told to her (day, person, skill), kept dias_chisme_persona
    // days (saved after the M2 section, only if any: a block of before loads).
    struct Gossip {
        std::int64_t day = 0;
        PersonId about = kNobody;
        std::int64_t value = 0;
    };
    std::vector<Gossip> gossip_;
    // P957: who worked on a work of the castro on the day of a fact of it (obra_tarea_hecha,
    // obra_sin_material), not of its house: they saw it. By the fact's key; kept while the
    // fact may be told (saved after the gossip, only if any; a block of before loads).
    struct Witness {
        std::int64_t day = 0;
        std::uint64_t key = 0;
        PersonId person = kNobody;
    };
    std::vector<Witness> witnesses_;
    bool worked_on(PersonId speaker, const TalkFact& fact) const noexcept;
    // QA 2 of M2 (Q2-5 b): whom a visit is to (a living person; kNobody if none), and
    // whether she spent the promise's slot with that person or her house.
    PersonId visit_target(const World& world, const TalkFact& fact) const;
    // P971: the member of the house of the fact a promise is with (the visited, or the
    // reference of the work's house); kNobody if none alive in the castro.
    PersonId fact_house_member(const World& world, const TalkLine& line) const;
    // M2 derived.
    const ZonesSystem* zones_ = nullptr;
    const ConflictSystem* conflicts_ = nullptr;
    const LarderSystem* larder_ = nullptr;  // P1163 (may be null): only the replies read it
    std::vector<Side> sides_;  // P1156 (saved after the news, only if any)
    bool talk_on_ = true;
    bool evening_on_ = true;
    bool house_cuts_on_ = true;
    bool visitors_on_ = true;
    bool funnel_on_ = false;
    TalkFunnel funnel_;
    std::array<std::vector<std::uint64_t>, 3> funnel_keys_;  // created, tellable, told
    void funnel(std::size_t stage, const TalkFact& f);
    std::vector<TalkFact> day_facts_;   // today's facts of the state (weather, chores): not saved
    std::vector<TalkLine> talks_;
    std::vector<std::pair<std::size_t, std::uint8_t>> answers_;  // order 607 of today: (chat number, answer)
    std::uint8_t food_answer_ = 0;  // P972: order 607 with p2 = 1 of today (answers_day_), 0: none
    VisitDay visit_;                // P1046: derived, not saved
    Visitor visitor_;               // P1175: derived, not saved
    // P1175: the facts of her house that bring a visit (in bed, a birth, a death), with the
    // houses that already came for each (saved after the witnesses, only if any).
    struct HouseNews {
        std::int64_t day = 0;
        std::int64_t until = 0;
        std::uint8_t why = 0;      // Visitor::why
        PersonId about = kNobody;
        std::vector<PersonId> came;  // a member of each house that came (household reference)
    };
    std::vector<HouseNews> news_;
    void update_news(World& world, std::span<const Event> yesterday);
    bool has_baby(const World& world, std::int64_t day, std::int32_t days) const;
    void draw_visitor(World& world, const SlotPlan* evening, std::int32_t visitors_week);
    std::int64_t answers_day_ = -1;
    std::uint8_t act_reap_ = agenda_code::kNone, act_sow_ = agenda_code::kNone, act_build_ = agenda_code::kNone,
                 act_carry_ = agenda_code::kNone, act_care_ = agenda_code::kNone, act_meet_ = agenda_code::kNone,
                 act_mourn_ = agenda_code::kNone;
    // perseguir and vigilar_noche: nobody comes in those slots (P1099).
    std::uint8_t act_chase_ = agenda_code::kNone, act_watch_ = agenda_code::kNone;
    std::uint8_t place_fields_ = agenda_code::kHome, place_wood_ = agenda_code::kHome,
                 place_out_ = agenda_code::kHome;

    // Derived.
    std::vector<Approach> today_;
    OrderId community_last_ = kNoOrder;  // P594 (saved at the end of the block in Una vida)
    std::int64_t today_day_ = -1;
};

}  // namespace galsim
