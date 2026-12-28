#pragma once

// The seasonal assembly of the player's castro (ADR 0028; design
// docs/diseno/asamblea-datos.md, P89-P96, on top of un-ano-en-castrolandin.md
// §2.3, §3.2 and §4.1).
//
// The player brings proposals (order kinds 100-112, orders.hpp) to the assembly
// held on the first day of each season (and on the day after the castro is
// founded). Each house with a head of edad_minima_cabeza years or more weighs
// in with its weight (base, age, prestige, kin houses) and its posture (-1..+1:
// need, effort, risk by its character, sharing by its character, trust in the
// player, minus inertia), measured against what the houses would do on their
// own (the default option of the catalogue). The player's voice adds to the
// support; insisting multiplies it and costs trust in the houses against.
// Outcomes: passed, passed with its reduction, postponed (no reduction) or
// declined. An approved proposal is kept as a norm, NOT executed: the systems
// that would carry it out (food, fields, works, relations between castros) do
// not exist yet (P92). Only the trust lost by insisting has an effect.
//
// Houses are the provisional households of the agenda (provisional_households,
// P93). Their head follows ADR 0012 §3 (P102, ADR 0030): the eldest man of the
// eldest generation; else the eldest woman of that generation while the agenda
// counts her as arms; else the eldest member with a partner; else the eldest
// of edad_minima_cabeza or more. A house has a trust in the player (0-100),
// drawn from the stream of its head the first time the house takes part in an
// assembly and written to every member, so it passes to whoever heads the house
// next (a member who joins another house takes that house's trust at its next
// assembly). The character (boldness and generosity, uniform in -1..+1) is the
// head's own: drawn from the same stream the first time a person heads a house
// and kept by that person (P103).
//
// Data: data/asamblea.json ({"esquema": "asamblea"}). Indicator codes and order
// kinds are fixed; the rest is balance.
//
// Determinism: integers and Fixed only; draws from World::stream keyed by
// (purpose, head); houses in household-id order; votes in queue order.

#include <array>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "galsim/agenda.hpp"
#include "galsim/calendar.hpp"
#include "galsim/fixed.hpp"
#include "galsim/json.hpp"
#include "galsim/orders.hpp"
#include "galsim/world.hpp"

namespace galsim {

class DemographySystem;
class ConstructionSystem;
class FoodSystem;
class NeighbourSystem;
class PrestigeSystem;
class MountainSystem;
class ArrivalsSystem;
class WeddingsSystem;
struct Arrival;

namespace assembly_code {
// Indicators of a house (fixed codes: "indicador" records).
inline constexpr std::size_t kRoofless = 0;   // sin_techo
inline constexpr std::size_t kLowFood = 1;    // poca_comida
inline constexpr std::size_t kFewArms = 2;    // pocos_brazos
inline constexpr std::size_t kChildren = 3;   // ninos
inline constexpr std::size_t kLivestock = 4;  // ganado
inline constexpr std::size_t kIndicators = 5;
// Reasons of a posture (the terms of the formula), in the order of the design.
inline constexpr std::uint8_t kNeed = 0;
inline constexpr std::uint8_t kEffort = 1;
inline constexpr std::uint8_t kRisk = 2;
inline constexpr std::uint8_t kSolidarity = 3;
inline constexpr std::uint8_t kTrust = 4;
inline constexpr std::uint8_t kInertia = 5;
inline constexpr std::uint8_t kReasons = 6;
inline constexpr std::uint8_t kNoReason = 0xFF;
// Poles of the character, for the phrases of risk and solidarity ("cual").
inline constexpr std::int8_t kBold = 0;        // atrevida
inline constexpr std::int8_t kPrudent = 1;     // prudente
inline constexpr std::int8_t kGenerous = 0;    // generosa
inline constexpr std::int8_t kJealous = 1;     // celosa
// Solidarity against, for a house asked for the 115 (P1750, Iria): not its
// character but what is asked of it. kAsked..kAsked + kAskedVariants - 1 are
// the variants (the houses asked in one vote take them in turn); kCarries is
// the house that only carries.
inline constexpr std::int8_t kAsked = 2;       // pedida
inline constexpr std::int8_t kAskedVariants = 3;
inline constexpr std::int8_t kCarries = 5;     // lleva
inline constexpr std::int8_t kPrepares = 6;    // prepara: the house that only helps to prepare a feast (R12, Iria)
inline constexpr std::int8_t kWhichEnd = 7;    // a saved "cual" is below this (indicators 0-4, poles, the above)
inline constexpr std::int8_t kNoWhich = -1;
// Parameters of a proposal: p0..p2; p3 (params[3] of the order) is "insist".
inline constexpr std::size_t kMaxProposalParams = 3;
}  // namespace assembly_code

// Outcome of a vote (kProposalResult events, AssemblyDecision). Never renumber.
namespace assembly_outcome {
inline constexpr std::uint8_t kNone = 0;
inline constexpr std::uint8_t kPassed = 1;     // applied with the option's amounts
inline constexpr std::uint8_t kReduced = 2;    // applied with the option's reduction
inline constexpr std::uint8_t kPostponed = 3;  // rejected: order_reason::kPostponed
inline constexpr std::uint8_t kDeclined = 4;   // rejected: order_reason::kDeclined
}  // namespace assembly_outcome

// Named parameters ("parametro" records; kParameters in assembly.cpp and its
// twin ASSEMBLY_PARAMETERS in tools/validar_datos.py).
struct AssemblyParams {
    std::int32_t proposals_per_assembly = 3;
    Fixed base_weight;
    Fixed age_weight;
    std::int32_t age_weight_age = 45;  // years
    Fixed prestige_max;
    Fixed prestige_initial;
    Fixed weight_per_kin_house;
    std::int32_t kin_generations = 2;  // up_a + up_b in kinship()
    Fixed kin_weight_max;
    Fixed max_weight;
    std::int32_t min_head_age = 16;  // years
    Fixed voice_share;
    Fixed pass_threshold;
    Fixed neutral_band;
    Fixed insist_voice;
    Fixed majority;        // mayoria: share of the weight that decides (P503)
    Fixed undecided_pull;  // arrastre_indecisas: how much the voice pulls the undecided (P503)
    std::int32_t insist_cost_min = 5;
    std::int32_t insist_cost_max = 15;
    std::int32_t trust_initial_min = 40;
    std::int32_t trust_initial_max = 70;
    std::int32_t trust_much = 75;
    std::int32_t trust_enough = 50;
    std::int32_t trust_little = 25;
    std::int32_t trust_success = 5;   // no effect yet (P91)
    std::int32_t trust_failure = -5;  // no effect yet (P91)
    Fixed weight_need;
    Fixed weight_effort;
    Fixed weight_risk;
    Fixed weight_solidarity;
    Fixed weight_trust;
    Fixed weight_share;  // peso_aporte (E4a, P1705, P1770): a house asked for the 115 votes -this x min(1, asked / what it may give)
    Fixed inertia;
    Fixed effort_base;
    Fixed comply_in_favour;
    Fixed comply_slope;
    Fixed comply_trust;
    Fixed comply_min;
    Fixed comply_max;
    Fixed arms_min_strength;
    Fixed few_arms_threshold;
    Fixed few_arms_scale;
    std::int32_t children_age = 6;  // years
    Fixed children_factor;
    Fixed substitute_roofless;
    Fixed substitute_low_food;
    Fixed substitute_livestock;
    // With the real food of ADR 0031 (FoodSystem): poca_comida from the
    // house's weeks of food, ganado from its heads against the castro's mean.
    Fixed low_food_weeks;
    Fixed low_food_scale;
    Fixed livestock_factor;
};

struct ProposalParam {
    std::string name;
    bool neighbour = false;  // "castro": "vecino": the id of another settlement
    // "libre": true (the mountain's 114: the site and the patch): any value of
    // the range, given by the order; the options do not fix it.
    bool free = false;
    std::int64_t min = 0;
    std::int64_t max = 0;
};

struct ProposalOption {
    std::string id;    // the letter the player types
    std::string text;
    bool is_default = false;
    bool has_params = false;  // false: "parametros": null (no order)
    std::array<std::int64_t, assembly_code::kMaxProposalParams> params{};
    bool has_reduction = false;  // false: postponed instead of reduced
    std::array<std::int64_t, assembly_code::kMaxProposalParams> reduction{};
    std::string reduction_text;  // "texto_rebaja": the reduction in words (P100)
    Fixed effort;
    Fixed risk;
    Fixed share;
    std::array<Fixed, assembly_code::kIndicators> need{};
    // "razones" (P1010, optional): the option's own phrases in favour, against
    // and undecided, shown instead of those of the formula's terms (all or none).
    std::array<std::string, 3> own_reasons{};
};

struct Proposal {
    std::string id;
    std::uint32_t kind = order_kind::kNone;
    std::string name;
    std::uint8_t season_mask = 0;  // bit static_cast<int>(Season)
    std::vector<ProposalParam> params;
    std::vector<ProposalOption> options;
    std::size_t default_option = 0;
    std::vector<std::string> refusals;
    std::vector<std::pair<std::int64_t, std::int64_t>> workdays_per_stretch;  // (work type, workdays)

    bool in_season(Season season) const noexcept {
        return ((static_cast<unsigned>(season_mask) >> static_cast<unsigned>(season)) & 1U) != 0;
    }
};

struct AssemblyPhrase {
    std::uint8_t reason = assembly_code::kNoReason;
    std::int8_t which = assembly_code::kNoWhich;  // indicator code or pole, if any
    std::int8_t sign = 0;                         // +1 in favour, -1 against
    std::string text;
};

// P1819 (dominar-el-castro.md §2): whether a proposal of `kind` is offered to the
// player (the assembly's menu and cards of the text, the interface's catalogue).
// The single flag of each proposal: true when a system carries it out
// (FoodSystem::executes, ConstructionSystem::executes, the mountain's 114, the
// E4's 115), so 103, 105, 110 and 111 come back on their own the day their
// system claims them. The core still votes one sent by hand (old replays, tools).
bool proposal_offered(std::uint32_t kind) noexcept;

class AssemblyData {
public:
    AssemblyParams params;
    std::array<std::string, assembly_code::kIndicators> indicators;  // ids by code
    std::vector<AssemblyPhrase> phrases;
    std::vector<Proposal> proposals;  // one per proposal kind, in file order

    const Proposal* find(std::uint32_t kind) const noexcept;
    const Proposal* find(std::string_view id) const noexcept;
    // The phrase of a reason; nullptr if none.
    const AssemblyPhrase* phrase(std::uint8_t reason, std::int8_t which, std::int8_t sign) const noexcept;
    // Trust in words: "mucho", "bastante", "poco" or "nada".
    const char* trust_word(std::int32_t trust) const noexcept;
    // Chance that a house complies with a norm (asamblea-datos.md §3), from its
    // posture and trust on the day of the vote. Not used yet: no norm is
    // carried out (P91).
    Fixed compliance(Fixed posture, std::int32_t trust) const noexcept;
};

struct AssemblyLoadResult {
    std::optional<AssemblyData> data;
    std::string error;
    explicit operator bool() const noexcept { return data.has_value(); }
};

// Builds the data from data/asamblea.json. Mirrors the structural rules of
// tools/validar_datos.py: every named parameter once, in its range; exactly the
// five indicators with their codes; one phrase for every (reason, which, sign)
// the vote can show; one proposal for each kind 100-112, with known seasons,
// one to three parameters (a range or a neighbouring castro), unique option
// ids, exactly one default option, and amounts (options and reductions) of the
// right length inside the ranges, different from each other and from the
// default; effort, risk, sharing and needs within -1..+1.
AssemblyLoadResult assembly_from_json(const json::Value& document);

// Reads `path` (normally data_dir + "/asamblea.json").
AssemblyLoadResult load_assembly(const std::string& path);

// One reason shown for a house's posture.
struct ShownReason {
    std::uint8_t reason = assembly_code::kNoReason;
    std::int8_t which = assembly_code::kNoWhich;
    std::int8_t sign = 0;
    friend bool operator==(const ShownReason&, const ShownReason&) = default;
};

// How a house voted.
struct HouseVote {
    PersonId house = kNobody;  // household id (its lowest member) on the day
    PersonId head = kNobody;
    Fixed weight;
    Fixed posture;
    std::int32_t trust = 0;       // before the vote
    std::int32_t trust_lost = 0;  // by insisting
    std::array<ShownReason, 2> reasons{};
    // A 115 (QA regalo R4): what the plan the house voted with said it puts
    // (kcal of a food good; whole heads) and how many of it carry.
    std::int64_t gives = 0;
    std::int32_t carries = 0;
    friend bool operator==(const HouseVote&, const HouseVote&) = default;
};

// One proposal voted at an assembly (also what a probe returns).
struct AssemblyDecision {
    std::int64_t day = 0;
    OrderId order = kNoOrder;  // kNoOrder for a probe
    std::uint32_t kind = order_kind::kNone;
    SettlementId settlement = kNoSettlement;
    std::uint8_t option = 0;  // index in the proposal's options
    bool insisted = false;
    std::uint8_t outcome = assembly_outcome::kNone;
    std::array<std::int64_t, assembly_code::kMaxProposalParams> approved{};  // passed or reduced
    Fixed support;    // sum of weight x posture, plus the voice
    Fixed threshold;  // umbral_sale x sum of weights
    Fixed voice;
    std::vector<HouseVote> votes;  // in household-id order
    bool give_plan = false;        // a 115 voted with its plan (gives, carries of each vote)
    friend bool operator==(const AssemblyDecision&, const AssemblyDecision&) = default;
};

// What a probe (sondeo) answers: the rejection reason the order would get
// (order_reason::kNone if it would be voted) and, if voted, the vote.
struct AssemblyProbe {
    std::uint32_t reason = order_reason::kNone;
    AssemblyDecision decision;
};

// A house as the assembly sees it on a day.
struct AssemblyHouse {
    PersonId house = kNobody;
    PersonId head = kNobody;
    std::int32_t members = 0;
    std::int32_t arms = 0;
    std::int32_t small_children = 0;
    std::array<Fixed, assembly_code::kIndicators> indicators{};
    Fixed boldness;
    Fixed generosity;
    std::int32_t trust = 0;       // what the vote uses: base_trust + the command's offset (ADR 0062), 0-100
    std::int32_t base_trust = 0;  // the assembly's own trust
    std::int32_t kin_houses = 0;
    Fixed weight;
};

class AssemblySystem final : public System {
public:
    // `agenda` gives the household rules and capacities, `demography` the
    // partners; both owned by the same world (demography may be null).
    AssemblySystem(AssemblyData data, const AgendaSystem* agenda, const DemographySystem* demography);

    std::string_view name() const noexcept override { return "assembly"; }
    // The winter assembly with the mountain on (M1b, P860): the custom's 114
    // of each shared mountain in our turn, voted by the houses alone (no
    // voice, no trust in the player, no inertia: it is the custom) unless the
    // player brought a 114 for that site; it passes unless declined.
    void on_day(World& world) override;
    OrderResult on_order(World& world, const Order& order) override;

    // No state until the first vote: worlds without proposals keep their hashes.
    bool has_state() const noexcept override { return !decisions_.empty(); }

    // The castro whose assembly the player attends (orders must target it).
    void set_player_settlement(SettlementId id) noexcept { player_ = id; }
    // The food of the same world (ADR 0031): where it is on, poca_comida and
    // ganado come from each house's food and herd instead of the substitutes.
    void set_food(const FoodSystem* food) noexcept { food_ = food; }

    // Head of a provisional household (ADR 0012 §3, P102, ADR 0030), the one
    // rule for the assembly and the text: `members` are the living members of
    // one house. kNobody if no one is of edad_minima_cabeza or more.
    PersonId head_of(const World& world, std::span<const PersonId> members, std::int64_t day) const;
    // 0012 §3 alone (head_of before P1795).
    PersonId head_by_rule(const World& world, std::span<const PersonId> members, std::int64_t day) const;
    SettlementId player_settlement() const noexcept { return player_; }

    // Whether `day` is an assembly day of `settlement`: the first day of a
    // season, or the day after its founding (the group meets on its first
    // evening on the hill), but never the founding day itself.
    bool is_assembly_day(const World& world, SettlementId settlement, std::int64_t day) const;
    // The next assembly day of the player's settlement after `day` (-1 if none
    // within a year, e.g. no player settlement).
    std::int64_t next_assembly_day(const World& world, std::int64_t day) const;

    // Read-only: what would happen to `request` (a proposal for the day after
    // today or later) if it were voted on its day, after the proposals already
    // queued for that day (their trust losses and the room they take count).
    // Changes nothing.
    AssemblyProbe probe(const World& world, const OrderRequest& request) const;
    // The count of P503 of a decision: the weight of the houses for, against
    // and undecided, and for + the undecided your voice pulls. One definition
    // for the vote and the words of the result (QA regalo R3).
    struct Tally {
        Fixed for_weight;
        Fixed against;
        Fixed undecided;
        Fixed pulled;  // for_weight + undecided x pull
        Fixed majority;
    };
    Tally tally(const AssemblyDecision& d) const;
    // The outcome of a vote that is not the custom's (P1828): the support against the threshold,
    // capped by the count of P503 (tally). The one rule of the vote and of the text's outlook.
    std::uint8_t outcome_of(const AssemblyDecision& d, bool reducible) const;
    // The houses of the player's settlement as the assembly of `day` would see
    // them (with today's state). Read-only.
    std::vector<AssemblyHouse> houses(const World& world, std::int64_t day) const;

    std::span<const AssemblyDecision> decisions() const noexcept { return decisions_; }
    // P1830 (dominar-el-castro.md §2.1): the gesture each head makes at the end
    // of the gathering of an assembly day, from its votes of that day (HouseVote):
    // the sum of +1 for each posture above the neutral band and -1 below it; > 0
    // agrees, < 0 refuses, 0 doubts. Only houses that voted; in household order.
    // Derived and read-only (the scene; no state).
    struct HeadGesture {
        PersonId house = kNobody;
        PersonId head = kNobody;
        std::uint8_t gesture = 0;  // kGestureAgree...
    };
    static constexpr std::uint8_t kGestureAgree = 1;
    static constexpr std::uint8_t kGestureDoubt = 2;
    static constexpr std::uint8_t kGestureRefuse = 3;
    std::vector<HeadGesture> head_gestures(std::int64_t day, SettlementId settlement) const;
    // The approved norms (passed or reduced), in voting order.
    std::vector<const AssemblyDecision*> norms() const;
    // Trust of the house of a person in the player, if the house already took
    // part in an assembly.
    std::optional<std::int32_t> trust_of(PersonId id) const noexcept;
    // The trust in the player of the house of `members` headed by `head`, as
    // a session of the assembly would give it today (the head's, else a
    // member's in id order, else the first draw of the head's stream, with
    // the command's offset), without opening one. The larder reads it for its
    // rumours (E1c, P1021).
    std::int32_t house_trust(const World& world, PersonId head, std::span<const PersonId> members) const;
    // Whether two houses are kin, as the vote's weight counts them (P659):
    // their heads (or their partners) related up to parentesco_casa_pariente
    // generations. The command uses it for the kin of a commanded house (P689).
    bool related_houses(const World& world, PersonId head_a, PersonId head_b) const;
    // Boldness of the character of a head of house (P103): their own if they
    // already headed a house in an assembly, else the draw the assembly will
    // give them (same stream), so other systems read the same character.
    Fixed boldness_of(const World& world, PersonId head) const;
    // Generosity of the character of a head of house (P103), the same way
    // (E2c-2 of the economy: whether a house says yes to a loan, §16.4).
    Fixed generosity_of(const World& world, PersonId head) const;
    // The construction (owned by the same world, may be null): where it is on,
    // sin_techo comes from the house's hut (contract §5.2; ADR 0043) instead of
    // the substitute.
    void set_construction(const ConstructionSystem* construction) noexcept { construction_ = construction; }
    // The command (ADR 0062, may be null): its trust offset is added to the
    // houses' trust (vote, trust_of) and it allows imposing a lost vote (751).
    void set_prestige(const PrestigeSystem* prestige) noexcept { prestige_ = prestige; }
    // Stage 4a of C1 (may be null): «Atentos» set by the player costs trust
    // after its idle days without a motive (P767, AT2).
    void set_neighbours(const NeighbourSystem* neighbours) noexcept { neighbours_ = neighbours; }
    // The mountain (M1b, may be null): whether a 114 can be voted (its site,
    // its patch, our turn) and the custom's vote at the winter assembly.
    void set_mountain(const MountainSystem* mountain) noexcept { mountain_ = mountain; }
    // The people from outside (ADR 0091, may be null): head_of never takes
    // whoever is «de fuera» in their first year (ArrivalsSystem::no_vote).
    void set_arrivals(const ArrivalsSystem* arrivals) noexcept { arrivals_ = arrivals; }
    // P1795 (conflictos.md §18.15): the man who came by a wedding with a
    // neighbour never heads the house of his wife while an adult of its blood
    // would head it by 0012 §3 (head_of without him first).
    void set_weddings(const WeddingsSystem* weddings) noexcept { weddings_ = weddings; }
    // The 116, «darle sitio» (gente-de-fuera.md §4.2): how the houses of the
    // player's castro would vote `arrival` on `day` (an assembly day), with
    // its reasons (ArrivalsSystem::take_in_points), their weights and trust,
    // and the player's word if they spoke (order 940: the voice for or
    // against); passed (kPassed) or declined (kDeclined) by the count of P503.
    // Read-only: the arrivals vote it at the dawn of that day and the text
    // probes it on the eve. Empty if `day` is not an assembly day.
    std::optional<AssemblyDecision> vote_take_in(const World& world, std::int64_t day, const ArrivalsSystem& arrivals,
                                                 const Arrival& arrival) const;
    // A lost proposal (postponed or declined) of `settlement` that can still be
    // imposed today: voted this season, not imposed yet. Null if none.
    const AssemblyDecision* imposable(const World& world, OrderId order) const noexcept;
    // Share (0-1) of the weight of the houses against in a decision.
    static Fixed against_share(const AssemblyDecision& decision, Fixed neutral_band) noexcept;
    const AssemblyData& data() const noexcept { return data_; }

    std::uint64_t state_hash() const noexcept override;
    void save(Writer& out) const override;
    // Rejects values out of range (trust, character, outcomes, kinds, options,
    // reasons) and unsorted or repeated ids.
    bool load(Reader& in) override;

    // Per person: the trust of their house in the player (`known` once the
    // house took part) and, for those who ever headed a house, their own
    // character (P103).
    struct Traits {
        bool known = false;
        Fixed boldness;
        Fixed generosity;
        std::int32_t trust = 0;
        bool has_character = false;
        friend bool operator==(const Traits&, const Traits&) = default;
    };

private:
    struct Session;
    Session open_session(const World& world, std::int64_t day, SettlementId settlement) const;
    // `custom`: the custom's 114 (on_day): no voice, trust or inertia; passed unless declined.
    std::uint32_t vote(const World& world, const Order& order, Session& session, AssemblyDecision& out,
                       bool custom = false) const;
    void commit(const Session& session);

    AssemblyData data_;
    const AgendaSystem* agenda_ = nullptr;
    const DemographySystem* demography_ = nullptr;
    const FoodSystem* food_ = nullptr;
    const ConstructionSystem* construction_ = nullptr;
    const PrestigeSystem* prestige_ = nullptr;
    const NeighbourSystem* neighbours_ = nullptr;
    const MountainSystem* mountain_ = nullptr;
    const ArrivalsSystem* arrivals_ = nullptr;
    const WeddingsSystem* weddings_ = nullptr;
    std::int32_t effective_trust(std::int32_t base, PersonId head) const noexcept;
    SettlementId player_ = kNoSettlement;
    std::vector<std::pair<PersonId, Traits>> known_;  // houses that took part, per member; sorted by id
    std::vector<AssemblyDecision> decisions_;
};

}  // namespace galsim
