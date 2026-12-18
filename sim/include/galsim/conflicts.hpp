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
// Off and stateless until enabled (FoundingOptions::conflicts, which needs
// the neighbours): worlds without conflicts keep their hashes. Registered the
// last, behind the neighbours. Determinism: integers and Fixed; one stream
// per conflict and day (tag CNFL); conflicts in id order.

#include <array>
#include <cstdint>
#include <span>
#include <string_view>
#include <vector>

#include "galsim/conflict_data.hpp"
#include "galsim/food.hpp"
#include "galsim/world.hpp"

namespace galsim {

class AssemblySystem;
class DemographySystem;
class NeighbourSystem;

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
    // complains (a theft), else the neighbour does (a revenge).
    PersonId house = kNobody;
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

    // Switches the conflicts of `settlement` on (the castro of the neighbours,
    // which must be on). False if already on or the neighbours are off.
    bool enable(World& world, SettlementId settlement);
    bool enabled() const noexcept { return enabled_; }

    // Test hook (ADR 0063 §11.3), like set_test_stance until the orders of
    // stage 5: opens a conflict today without an origin event. `house` of
    // ours (kNobody: between `complainant` and `neighbour`), `ours_complain`
    // as in Conflict; a theft takes `heads` (of `house`). Returns its id (0
    // if it cannot).
    std::uint32_t open_test_conflict(World& world, std::uint8_t cause, PersonId house, std::uint8_t neighbour,
                                     std::uint8_t complainant, bool ours_complain, std::uint8_t weight,
                                     const std::array<std::int32_t, food_code::kSpecies>& heads, bool witnesses);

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
    std::span<const OpenAccount> accounts() const noexcept { return accounts_; }

    // What changed on `outputs_day()`, read the next morning.
    struct Transfer {
        PersonId house = kNobody;  // a house of ours (its lowest member that day)
        std::array<std::int32_t, food_code::kSpecies> heads{};  // + in, - out
        std::int64_t kcal = 0;     // - out (the mediator's gift)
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
    bool enabled_ = false;
    SettlementId settlement_ = kNoSettlement;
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
