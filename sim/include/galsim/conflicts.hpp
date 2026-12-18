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
// Off and stateless until enabled (FoundingOptions::conflicts; the
// neighbours are optional since 3b): worlds without conflicts keep their
// hashes. Registered the last, behind the neighbours. Determinism: integers
// and Fixed; one stream per conflict and day, and per trigger (tag CNFL);
// conflicts in id order.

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
class DemographySystem;
class LifeSystem;
class NeedsSystem;
class NeighbourSystem;
class ZonesSystem;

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
}  // namespace conflict_value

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
    std::array<std::int32_t, food_code::kSpecies> stolen() const noexcept {
        std::array<std::int32_t, food_code::kSpecies> out{};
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
    bool enabled() const noexcept { return enabled_; }

    // Test hook (ADR 0063 §11.3), like set_test_stance until the orders of
    // stage 5: opens a conflict today without an origin event. `house` of
    // ours (kNobody: between `complainant` and `neighbour`), `ours_complain`
    // as in Conflict; a theft takes `heads` (of `house`). Returns its id (0
    // if it cannot).
    std::uint32_t open_test_conflict(World& world, std::uint8_t cause, PersonId house, std::uint8_t neighbour,
                                     std::uint8_t complainant, bool ours_complain, std::uint8_t weight,
                                     const std::array<std::int32_t, food_code::kSpecies>& heads, bool witnesses);
    // The same between two houses of ours (scale A, 3b): `house` complains
    // about `accused` for a cause inside (not theft, revenge or fire).
    std::uint32_t open_test_house_conflict(World& world, std::uint8_t cause, PersonId house, PersonId accused,
                                           std::uint8_t weight, bool witnesses);
    // Test hook: closes an open conflict today with `outcome` (as if drawn;
    // «se va» that cannot happen breaks). False if it is not open.
    bool close_test_conflict(World& world, std::uint32_t id, std::uint8_t outcome);

    // All conflicts, by id - 1 (ids dense, never reused; the closed kept).
    std::span<const Conflict> conflicts() const noexcept { return conflicts_; }
    const Conflict* get(std::uint32_t id) const noexcept {
        return id >= 1 && id <= conflicts_.size() ? &conflicts_[id - 1] : nullptr;
    }
    // The weights of every outcome for `c` in its next moment, as it would be
    // drawn today (0 for the outcomes of other moments). Read-only.
    std::array<Fixed, conflict_code::kOutcomes> step_weights(const World& world, const Conflict& c) const;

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
    // 3b: the distrust between two houses of ours today (0-100), the parts.
    std::int32_t distrust_houses(PersonId a, PersonId b, std::int64_t today) const noexcept;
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
        friend bool operator==(const Transfer&, const Transfer&) = default;
    };
    struct ForcedTheft {
        std::uint8_t thief = 0;
        std::uint8_t victim = conflict_value::kNoNeighbour;  // kNoNeighbour = our castro
        friend bool operator==(const ForcedTheft&, const ForcedTheft&) = default;
    };
    std::int64_t outputs_day() const noexcept { return outputs_day_; }
    std::span<const Transfer> transfers() const noexcept { return transfers_; }
    std::span<const std::int32_t> fame_changes() const noexcept { return fame_; }
    std::span<const ForcedTheft> forced_thefts() const noexcept { return forced_; }

    const ConflictData& data() const noexcept { return data_; }

    std::uint64_t state_hash() const noexcept override;
    void save(Writer& out) const override;
    bool load(Reader& in) override;

private:
    struct Link {  // a forced theft that, if it happens, continues a chain
        std::uint8_t thief = 0;
        std::uint8_t victim = conflict_value::kNoNeighbour;
        std::int64_t day = 0;  // the night of the theft
        std::uint32_t parent = 0;
        friend bool operator==(const Link&, const Link&) = default;
    };

    void read_thefts(World& world);
    // 3b.
    void inside_triggers(World& world);
    void grievance(World& world, Conflict c, Rng& rng, std::int64_t damage_kcal);
    void settle_inside(World& world, Conflict& c, std::uint8_t outcome);
    std::uint8_t can_leave(const World& world, const Conflict& c, PersonId& leaver) const;
    void leave(World& world, const Conflict& c, PersonId leaver);
    void refresh_aside(World& world);
    void add_house_grudge(PersonId a, PersonId b, std::int32_t amount, std::int64_t today, std::int32_t years,
                          std::uint32_t conflict);
    std::vector<PersonId> members_of(const World& world, PersonId house) const;
    bool house_hungry(const World& world, PersonId house) const;
    std::int64_t need_day(const World& world, PersonId house) const;
    bool give_small_head(World& world, Conflict& c, PersonId from, PersonId to);
    std::uint32_t open_conflict(World& world, Conflict c);
    void step(World& world, Conflict& c);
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
    bool enabled_ = false;
    SettlementId settlement_ = kNoSettlement;
    SettlementId old_castro_ = kNoSettlement;
    // 3b (the block's second part).
    std::vector<HouseGrudge> house_grudges_;
    std::vector<SetAside> aside_;
    std::vector<Boundary> boundaries_;
    std::int32_t season_ = -1;                  // season of the counters below
    std::vector<std::uint16_t> zone_slots_;     // by person: slots in a direct zone this season
    std::vector<std::uint16_t> wood_slots_;     // by person: slots bringing wood this season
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
