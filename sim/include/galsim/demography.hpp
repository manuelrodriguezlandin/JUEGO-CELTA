#pragma once

// Background demography (no crises): when each person dies of "ordinary" causes,
// who forms a couple with whom, and when children are born. The parameters come
// from data/demografia.json, which mirrors the consistency check of
// docs/historia/04-hierro-castreno/sociedad-y-demografia.md.
//
// PROVISIONAL (see docs/decisiones/0007-demografia-de-fondo.md): this is the
// statistical background that the life-cycle design (milestone H1.1) will build
// on. Pairing: monogamous couples; the woman's union age and the man's preferred
// age from the data. With several settlements, a partner from the woman's own
// settlement is preferred (a man from elsewhere must be closer to the preferred
// age by `other_settlement_penalty` years) and the couple lives with one of the
// two, drawn with `residence_with_woman`; dependent children move with their
// parent (ADR 0010). Households, crises and the residence tendency come with the
// design decisions of H1.1 and are deliberately absent here.
//
// Who may pair with whom (director's decision, docs/decisiones/0018; research in
// docs/historia/04-hierro-castreno/parentesco-y-parejas.md):
//  - blood kin (kin_pairing): never a lineal ancestor or descendant, a
//    (half-)sibling or an aunt or uncle with a niece or nephew; first cousins
//    and great-aunts or great-uncles only as a last resort, when that year she
//    has no other valid candidate anywhere;
//  - relatives by marriage (Gaius I 63): never a man who has ever been the
//    partner of her mother or of a daughter of hers, nor a man whose father or
//    son has ever been her partner, alive or dead; step-siblings (a parent of
//    each has ever been a couple) may pair, but `step_sibling_penalty` years
//    are added to the age gap, like a man from another settlement;
//  - age (a soft limit): a man whose age differs from hers by more than
//    `age_gap_limit` years is not a candidate (`age_gap_limit_widowed` when she
//    or he has had a partner before); with nobody valid she tries again a year
//    later, when the pool has changed.
// Every union is kept in a history (saved with the game), so "ever been the
// partner" survives deaths and save games.
//
// Every random draw comes from a stream keyed by (purpose, person, day), so the
// result does not depend on processing order and the system needs no RNG state
// in the save game.

#include <cstddef>
#include <cstdint>
#include <functional>
#include <optional>
#include <queue>
#include <set>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "galsim/fixed.hpp"
#include "galsim/json.hpp"
#include "galsim/kinship.hpp"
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
    Fixed age_gap_limit;              // years; larger age differences wait (first unions)
    Fixed age_gap_limit_widowed;      // years; the same when she or he has had a partner before
    Fixed step_sibling_penalty;       // years added to the age gap of a step-sibling
    // P1854 (0016 §3): on the day she would conceive, with her hunger counter at hambre_baja_dias
    // (comida.json), it fails with this chance and she tries again `conception_hunger_wait` days later.
    Fixed conception_hunger_fail;     // probability
    Fixed conception_hunger_wait;     // days
    // P1855: on the day of a union, if the house of either does not reach the harvest
    // (FoodSystem::house_short), it is put off with this chance `wedding_hunger_wait` days.
    Fixed wedding_hunger_delay;       // probability
    Fixed wedding_hunger_wait;        // days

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

// How the background demography treats a pair of blood relatives (see the
// header comment): `link` is their nearest kinship (kinship.hpp), or nothing.
// The rule depends only on the generations to the nearest common ancestor:
// lineal kin or up_a + up_b <= 3 (siblings, aunts and uncles, also half kin)
// are forbidden; up_a + up_b == 4 (first cousins, great-aunts and
// great-uncles: the same share of blood) is a last resort.
enum class KinPairing : std::uint8_t { kAllowed, kLastResort, kForbidden };
KinPairing kin_pairing(const std::optional<Kinship>& link) noexcept;

// Cause codes stored as the value of event_kind::kDeath events.
namespace death_cause {
inline constexpr std::int64_t kBackground = 1;  // life-table mortality
inline constexpr std::int64_t kChildbirth = 2;  // the mother dies giving birth
inline constexpr std::int64_t kHunger = 3;      // long hunger (food.hpp, ADR 0031)
inline constexpr std::int64_t kRespiratory = 4; // mal de pecho (needs.hpp, ADR 0049)
inline constexpr std::int64_t kViolence = 5;    // reserved: a wound or a fight (C1 + G1, ADR 0063, P599)
}  // namespace death_cause

class ConflictSystem;
class ArrivalsSystem;
class NeedsSystem;
class WeddingsSystem;
class FoodSystem;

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
    // Everyone this person has formed a union with, in order (the current
    // partner, if any, is the last one). Empty for unknown ids.
    std::span<const PersonId> partners_of(PersonId id) const noexcept;
    // Days from `today` until a pregnant woman gives birth, or -1 if she is not
    // expecting (a birth scheduled within the length of a pregnancy, with a
    // father, that sterility will not cancel; the age limit at 50 is not checked).
    // Read-only: for the agenda.
    std::int64_t days_to_birth(PersonId id, std::int64_t today) const noexcept;
    const DemographyParams& params() const noexcept { return params_; }
    // A death caused by another system (hunger): records it with `cause` and
    // updates partners, pregnancies and the agenda as a background death would.
    bool kill(World& world, PersonId id, std::int64_t cause);
    // The needs (owned by the same world, may be null; P403, ADR 0049): in a
    // castro with health the mal de pecho already kills, so a background
    // death of age band b is let off with chance parte_respiratoria of b and
    // the person gets a new day from the life table, conditional on being
    // alive today. The background mortality of each band is then x (1 - share).
    void set_needs(const NeedsSystem* needs) noexcept { needs_ = needs; }
    // Stage 4a of C1 (may be null): the mortal wounds die on their day, and
    // their expected share is let off the background (P770).
    void set_conflicts(const ConflictSystem* conflicts) noexcept { conflicts_ = conflicts; }
    // The people from outside (ADR 0091, may be null): a couple created by
    // the arrivals is paired when first tracked (arriving_partner), and those
    // who went back to a castro of records (away) are let be: no birth,
    // union or death. The provisional households read its lodgers through here.
    void set_arrivals(const ArrivalsSystem* arrivals) noexcept { arrivals_ = arrivals; }
    const ArrivalsSystem* arrivals() const noexcept { return arrivals_; }
    // The weddings with the neighbours of records (CF18, ADR 0094; may be
    // null): who came by a wedding is paired with a union event when first
    // tracked (WeddingsSystem::wedding_partner); who left by one is let be.
    void set_weddings(const WeddingsSystem* weddings) noexcept { weddings_ = weddings; }
    // The food (may be null; P1854, P1855, economia.md §20.2): a conception fails with hunger and a
    // union is put off when a house does not reach the harvest. Read only, the state of yesterday.
    void set_food(const FoodSystem* food) noexcept { food_ = food; }
    // P1855: the union of `a` and `b` would be put off today (a house that does not reach the
    // harvest and the draw of boda_hambre_aplaza; flujo of the woman and the day). `house` gets
    // the house that has nothing. For the weddings with the neighbours too (CF18, P1728).
    bool wedding_put_off(const World& world, PersonId a, PersonId b, PersonId* house = nullptr) const;

    // CF18 (conflictos.md §18.2, P1720): `id` has no ordinary partner in the
    // simulated castros (read only, the filters of seek_partner). For her:
    // no single man she could choose today (inside the age limit of 0018, not
    // a relative by marriage, kin_pairing kAllowed: a first cousin does not
    // count). For him: no single woman who seeks (or will within a year, and
    // not sterile) would have him so. One pass over the living.
    bool no_candidates(const World& world, PersonId id) const;
    // A woman still seeking a partner for the demography: single, not
    // sterile nor past the fertile limit, with a union day (a widow: past
    // espera_segundas_nupcias and with the yes to marry again).
    bool seeks_partner(const World& world, PersonId id) const;
    // A woman who seeks a partner now or will within a year (the candidates of
    // a man in no_candidates): single, with a union day no later than a year
    // from today, not sterile nor past the fertile limit.
    bool seeks_soon(const World& world, PersonId id) const;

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
    bool forbidden_in_law(const People& people, PersonId woman, PersonId man) const;
    bool step_siblings(const People& people, PersonId woman, PersonId man) const;
    void move_with_dependents(World& world, PersonId person, SettlementId to);
    std::int64_t months_to_days(Fixed months) const noexcept;
    std::int64_t spread_days(World& world, std::uint64_t tag, PersonId id, Fixed months) const;
    void redraw_death(World& world, PersonId id);
    const NeedsSystem* needs_ = nullptr;
    const ConflictSystem* conflicts_ = nullptr;
    const ArrivalsSystem* arrivals_ = nullptr;
    void pair_arrived(World& world, PersonId woman, PersonId man);
    // CF18: a couple made by a wedding with a neighbour (a new union).
    void pair_wedding(World& world, PersonId a, PersonId b);
    // Out of the simulated world (ADR 0091, CF18): neither seek, nor die, nor give birth.
    bool gone(PersonId id) const noexcept;
    const WeddingsSystem* weddings_ = nullptr;
    const FoodSystem* food_ = nullptr;
    void conceive(World& world, PersonId woman);

    struct Union {
        PersonId woman = kNobody;
        PersonId man = kNobody;
        friend bool operator==(const Union&, const Union&) = default;
    };
    void add_union(PersonId woman, PersonId man);

    DemographyParams params_;
    std::vector<Track> tracks_;                    // index = PersonId - 1
    std::vector<Union> unions_;                    // every union formed, in order (saved)
    std::vector<std::vector<PersonId>> partners_;  // rebuilt from unions_; index = PersonId - 1

    // Agenda of due days (ADR 0029), derived from tracks_: not saved nor hashed,
    // rebuilt after a load. Invariant: every living person whose day of a kind is
    // not kNever has an entry (day, id) of that kind; stale entries are allowed and
    // filtered when popped, so on_day() finds exactly the people a full scan of
    // the living would find, in the same (ascending id) order.
    // kDueConception (P1854): the day next_birth_day - the pregnancy, exactly (a day already past
    // when the birth was set is a pregnancy under way: no check).
    enum Due : std::size_t { kDueDeath, kDueBirth, kDueUnion, kDueConception, kDueKinds };
    struct DueEntry {
        std::int64_t day;
        PersonId id;
        friend bool operator>(const DueEntry& a, const DueEntry& b) noexcept {
            return a.day != b.day ? a.day > b.day : a.id > b.id;
        }
    };
    using DueQueue = std::priority_queue<DueEntry, std::vector<DueEntry>, std::greater<DueEntry>>;
    static std::int64_t due_day(const Track& track, Due kind) noexcept;
    void schedule(PersonId id, Due kind);
    std::vector<PersonId> take_due(const World& world, Due kind);
    DueQueue due_[kDueKinds];
    // Living men without a partner, by (birth day, id): the pool of seek_partner,
    // derived and rebuilt after a load like the agenda above.
    std::set<std::pair<std::int64_t, PersonId>> single_men_;
    void set_single(const Person& person, bool single);
    bool rebuild_due_ = false;
};

}  // namespace galsim
