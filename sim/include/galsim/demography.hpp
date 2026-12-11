#pragma once

// Background demography (no crises): when each person dies of "ordinary" causes,
// who forms a couple with whom, and when children are born. The parameters come
// from data/demografia.json, which mirrors the consistency check of
// docs/historia/04-hierro-castreno/sociedad-y-demografia.md.
//
// PROVISIONAL (see docs/decisiones/0007-demografia-de-fondo.md): this is the
// statistical background that the life-cycle design (milestone H1.1) will build
// on. Pairing uses the simplest rule compatible with the history bible:
// monogamous couples, no unions between parents and children or between
// (half-)siblings, the woman's union age and the man's preferred age from the
// data. With several settlements, a partner from the woman's own settlement is
// preferred (a man from elsewhere must be closer to the preferred age by
// `other_settlement_penalty` years) and the couple lives with one of the two,
// drawn with `residence_with_woman`; dependent children move with their parent
// (ADR 0010). Households, crises and the residence tendency come with the
// design decisions of H1.1 and are deliberately absent here.
//
// Every random draw comes from a stream keyed by (purpose, person, day), so the
// result does not depend on processing order and the system needs no RNG state
// in the save game.

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "galsim/fixed.hpp"
#include "galsim/json.hpp"
#include "galsim/people.hpp"
#include "galsim/world.hpp"

namespace galsim {

// Project content rule (CLAUDE.md): couples and reproduction only between
// adults. Data files cannot lower the minimum union ages below this.
inline constexpr std::int32_t kAdultAge = 18;

struct DemographyParams {
    struct MortalityBand {
        std::int32_t first_age;  // completed years, inclusive
        std::int32_t end_age;    // exclusive
        Fixed annual_q;          // probability of dying within one year of age
    };
    struct SterilityPoint {
        std::int32_t age;
        Fixed share;  // cumulative share of women already sterile at this age
    };

    std::vector<MortalityBand> mortality;  // contiguous from age 0
    std::vector<SterilityPoint> sterility;  // increasing, last share == 1
    Fixed women_union_age;            // years
    Fixed women_union_spread;         // +- years (uniform)
    Fixed women_min_union_age;        // years; never below kAdultAge (content rule)
    Fixed men_union_age;              // years; the man's preferred age
    Fixed men_min_union_age;          // years; never below kAdultAge (content rule)
    Fixed first_birth_wait;           // months from union to first birth
    Fixed birth_interval;             // months, if the previous infant survives
    Fixed birth_interval_infant_died; // months from the birth of an infant who died
    Fixed interval_spread;            // +- months (uniform)
    Fixed maternal_death;             // probability per birth
    Fixed remarriage;                 // probability that a widow seeks a new union
    Fixed remarriage_wait;            // months
    Fixed boys_per_100_girls;
    Fixed other_settlement_penalty;   // years added to the age gap of a man from elsewhere
    Fixed residence_with_woman;       // probability that a couple from two settlements lives in hers
    Fixed dependent_age;              // years; younger children move with a parent who moves

    // Annual probability of death at a given age; 1 beyond the end of the table.
    Fixed annual_q(std::int64_t age_years) const noexcept;
    // First age not covered by the table (nobody lives that long).
    std::int32_t max_age() const noexcept;
    // Probability that a newborn is a girl.
    Fixed girl_share() const noexcept;
};

struct DemographyLoadResult {
    std::optional<DemographyParams> params;
    std::string error;
    explicit operator bool() const noexcept { return params.has_value(); }
};

DemographyLoadResult demography_from_json(const json::Value& document);
DemographyLoadResult load_demography(const std::string& path);

// Cause codes stored as the value of event_kind::kDeath events.
namespace death_cause {
inline constexpr std::int64_t kBackground = 1;  // life-table mortality
inline constexpr std::int64_t kChildbirth = 2;  // the mother dies giving birth
}  // namespace death_cause

class DemographySystem final : public System {
public:
    explicit DemographySystem(DemographyParams params);

    std::string_view name() const noexcept override { return "demography"; }
    void on_day(World& world) override;
    std::uint64_t state_hash() const noexcept override;
    void save(Writer& out) const override;
    bool load(Reader& in) override;

    // Adds `count` founders living in `home` whose ages follow the stationary
    // population of the life table and whose sexes follow the sex ratio at
    // birth. Adult women are treated as already living in a couple when they
    // find a partner.
    void add_population(World& world, std::size_t count, SettlementId home = kNoSettlement);

    // Current partner, or kNobody.
    PersonId partner_of(PersonId id) const noexcept;
    const DemographyParams& params() const noexcept { return params_; }

    static constexpr std::int64_t kNever = INT64_MAX;

private:
    struct Track {
        std::int64_t death_day = kNever;       // scheduled background death
        std::int64_t union_day = kNever;       // women: day to look for a partner
        std::int64_t sterile_day = kNever;     // women
        std::int64_t next_birth_day = kNever;  // women
        PersonId partner = kNobody;
        PersonId expected_father = kNobody;    // father of the pending birth
        std::uint8_t flags = 0;
        friend bool operator==(const Track&, const Track&) = default;
    };
    static constexpr std::uint8_t kSettled = 1;  // founder already in a couple

    void track_new_people(World& world);
    void start_tracking(World& world, PersonId id);
    void on_death(World& world, PersonId id);
    void give_birth(World& world, PersonId mother);
    void seek_partner(World& world, PersonId woman);
    void move_with_dependents(World& world, PersonId person, SettlementId to);
    std::int64_t months_to_days(Fixed months) const noexcept;
    std::int64_t spread_days(World& world, std::uint64_t tag, PersonId id, Fixed months) const;

    DemographyParams params_;
    std::vector<Track> tracks_;  // index = PersonId - 1
};

}  // namespace galsim
