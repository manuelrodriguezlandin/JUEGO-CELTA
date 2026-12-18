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
#include "galsim/world.hpp"

namespace galsim {

class AssemblySystem;
class ConstructionSystem;
class FoodSystem;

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
inline constexpr std::uint8_t kMotives = 7;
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
inline constexpr std::uint8_t kCodes = 10;
}  // namespace chat_code
// Why the house asks "¿cómo estás?" (detail of kHowAreYou, P547), from the
// mildest: a new one comes before como_esta_rearme days only if it is worse.
namespace how_code {
inline constexpr std::uint8_t kWornOut = 1;  // below umbral_muy in the slot: "Se te ve rendida."
inline constexpr std::uint8_t kCatarro = 2;  // a catarro in the last dias_enfermedad_reciente days: "Te hemos visto mal."
inline constexpr std::uint8_t kIll = 3;      // fever or mal de pecho: "Te hemos visto mal."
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
inline constexpr std::uint8_t kFoodLow = 10;     // El común: a house is left with food for detail days (who: the house)
inline constexpr std::uint8_t kConflict = 11;    // Una vida: her house in a fight or set aside (detail: cut_conflict; P806)
}  // namespace cut_code
namespace cut_conflict {
inline constexpr std::uint8_t kFight = 1;     // a conflict of her house ended in a fight (who: the conflict)
inline constexpr std::uint8_t kSetAside = 2;  // the other houses set hers aside (who: the conflict)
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
    std::int32_t food_warn_days = 14;      // aviso_comida_dias: El común stops when a house is left with this (P522)
    std::int32_t food_warn_last_days = 7;  // aviso_comida_dias_ultimo: and again with this
    std::int32_t food_warn_rearm_days = 30;  // aviso_comida_rearme: the same warning, not again before this
    std::int32_t help_same_person_days = 7;  // ayuda_dias_misma_persona: the same person asks again from this (P546)
    std::int32_t help_max_week = 2;          // ayuda_max_semana: at most this many in any 7 days in a row (P546)
    std::int32_t help_kinship = 3;           // ayuda_parentesco_max: kin who may ask, generations summed (P546, P531)
    std::int32_t how_rearm_days = 3;         // como_esta_rearme: not again before this unless she got worse (P547)
    std::int32_t chat_same_person_days = 3;  // charla_dias_misma_persona: the same person chats again from this (P585)
    std::int32_t house_chats_day = 1;        // charlas_casa_dia: chats of her own house in a day, at most (P586)
    Fixed short_weeks;                   // semanas_escasez: a house below asks for food
    Fixed spare_weeks;                   // semanas_sobra: ... to one with at least this
    std::array<Fixed, approach_code::kMotives> chance{};  // p_<motive> (chat: per slot)
};

struct LifeData {
    LifeParams params;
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
    // The approaches of the last day lived (derived: also in the event log).
    std::span<const Approach> today() const noexcept { return today_; }
    std::int64_t today_day() const noexcept { return today_day_; }

    // The cuts of the day the led person just lived (call after step_days, on
    // the same world), in slot order.
    std::vector<TimeCut> life_cuts(const World& world, const DayStart& start) const;
    // The serious cuts of El común for the day just lived in `castro`.
    std::vector<TimeCut> common_cuts(const World& world, SettlementId castro) const;

    const LifeData& data() const noexcept { return data_; }

private:
    // The start-of-day summary for tomorrow (taken at the end of every day,
    // and when the led person changes).
    void take_outlook(const World& world, std::int64_t for_day);
    void draw_approaches(World& world);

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
        PersonId house = kNobody; // her provisional household
        std::vector<PersonId> bedridden;  // housemates in bed (ids)
        PersonId food_asker = kNobody;    // head of the house shortest of food, if hers has to spare
    };
    Outlook outlook_;

    // Derived.
    std::vector<Approach> today_;
    OrderId community_last_ = kNoOrder;  // P594 (saved at the end of the block in Una vida)
    std::int64_t today_day_ = -1;
};

}  // namespace galsim
