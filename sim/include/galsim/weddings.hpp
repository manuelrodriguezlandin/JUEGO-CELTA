#pragma once

// The weddings with the neighbours of records, CF18-a (design
// docs/diseno/conflictos.md §18 with Iria's §18.12 and Roi's §18.13;
// P1720-P1738; ADR 0094).
//
// On the first day of each month (at dawn, as the arrivals: the demography,
// the naming, the food and the agenda see whoever comes the same day), every
// person of the player's castro who may (single or widowed, of the age, still
// seeking for the demography, with no ordinary partner in the two simulated
// castros: DemographySystem::no_candidates; not «de fuera» nor ever an
// arrival; not in bed, wounded or in mourning; no one of their house gone by
// a wedding in the last year; never the person led in Una vida) draws with
// its own stream; of those who hit, one marries (at most one a month) with
// someone of a neighbour of records drawn by peso_boda x (1 + kinship / 100),
// x banquete_boda after a feast with it (P1706), without the neighbours of
// distrust >= boda_recelo_max or with an account of a life open with us.
//
// Who moves: the rule of 0012 (residencia_con_la_mujer), except that whoever
// heads a house, has children under edad_dependencia or is the only adult
// child in the house of a widowed parent does not leave: the other comes.
// Whoever comes is new (World::add_founder and a move from nowhere with
// move_reason::kUnion): the food gives them a newcomer's weeks and the dowry
// of the mean house (no heads if their castro is hungry: it reads the event
// of the day); the demography pairs them with a union (wedding_partner). They
// are «de aquí» from the first day and not an arrival. Whoever goes leaves the
// simulated world (World::leave_world with kUnion): the food takes their dowry
// out as with anyone who leaves with a partner; the demography lets them be
// (away()).
//
// Between two neighbours of records, a wedding now and then is only news
// (boda_entre_vecinos_anio per pair, without distrust >= boda_recelo_max).
//
// Event 60 kNeighbourMarriage (wedding_value), recorded at dawn: the
// neighbours read it the same day (kinship, size, the pair's kinship) and the
// conflicts too (the greatest living grudge of weight <= 3 with that
// neighbour is closed; never an account of a life, C2 of Iria).
//
// Off and stateless until enabled (FoundingOptions::neighbour_weddings, with
// the neighbours on): worlds without it keep their hashes. Registered the very
// last (saves are positional). Determinism: integers and Fixed; draws from
// World::stream keyed by (purpose, person or pair, day); people in id order.

#include <array>
#include <cstdint>
#include <span>
#include <string_view>
#include <vector>

#include "galsim/conflict_data.hpp"
#include "galsim/fixed.hpp"
#include "galsim/world.hpp"

namespace galsim {

class AgendaSystem;
class ArrivalsSystem;
class AssemblySystem;
class ConflictSystem;
class DemographySystem;
class LifeSystem;
class NeedsSystem;
class NeighbourSystem;

// Fixed codes (events, saves, the test view). Only append.
namespace wedding_code {
// The practical reason that kept our person here (§18.3, P1722, P1735).
inline constexpr std::uint8_t kReasonNone = 0;
inline constexpr std::uint8_t kReasonHead = 1;      // heads a house
inline constexpr std::uint8_t kReasonChildren = 2;  // children under edad_dependencia
inline constexpr std::uint8_t kReasonParents = 3;   // the only adult child in the house of a widowed parent
// Whom they care for (kReasonParents).
inline constexpr std::uint8_t kCaresNone = 0;
inline constexpr std::uint8_t kCaresMother = 1;
inline constexpr std::uint8_t kCaresFather = 2;
inline constexpr std::uint8_t kCaresBoth = 3;
// Why a person of the castro may not marry out this month (why_not; the
// test view and the criteria). kMay: they may.
inline constexpr std::uint8_t kMay = 0;
inline constexpr std::uint8_t kWhyAge = 1;         // out of the ages (or under 18)
inline constexpr std::uint8_t kWhyPaired = 2;      // has a partner
inline constexpr std::uint8_t kWhyNotSeeking = 3;  // the demography does not have her seeking (sterile, a widow's wait, no remarriage)
inline constexpr std::uint8_t kWhyCandidate = 4;   // an ordinary partner in the simulated castros
inline constexpr std::uint8_t kWhyForeign = 5;     // came asking to stay (ADR 0091)
inline constexpr std::uint8_t kWhyBed = 6;         // in bed or wounded
inline constexpr std::uint8_t kWhyMourning = 7;    // in mourning (P854)
inline constexpr std::uint8_t kWhyHouseLost = 8;   // someone of their house left by a wedding in the last year
inline constexpr std::uint8_t kWhyLed = 9;         // the person led in Una vida (CF18-d)
inline constexpr std::uint8_t kWhyNoFood = 10;     // P1855: their house does not reach the harvest and it is put off
inline constexpr std::uint8_t kWhyCount = 11;
}  // namespace wedding_code

// Packs of the event 60 value.
namespace wedding_value {
// One of ours (subject = our person, object = who came or 0): bits 0-3 the
// neighbour, 4 comes (1) or goes (0), 5-6 the practical reason that changed
// the rule (wedding_code::kReason…), 7-8 whom they care for, 9-16 the kinship
// with that neighbour after, 17 a feast in the last banquete_boda_dias, 18
// their castro hungry (no heads come), 19 = 0.
constexpr std::int64_t ours(std::uint8_t neighbour, bool comes, std::uint8_t reason, std::uint8_t cares,
                            std::int32_t kinship_after, bool feast, bool hungry, bool overrode) noexcept {
    const auto k = static_cast<std::uint64_t>(kinship_after < 0 ? 0 : kinship_after > 255 ? 255 : kinship_after);
    return static_cast<std::int64_t>(std::uint64_t{neighbour & 0xFU} | std::uint64_t{comes ? 1U : 0U} << 4 |
                                     std::uint64_t{reason & 0x3U} << 5 | std::uint64_t{cares & 0x3U} << 7 | k << 9 |
                                     std::uint64_t{feast ? 1U : 0U} << 17 | std::uint64_t{hungry ? 1U : 0U} << 18 |
                                     std::uint64_t{overrode ? 1U : 0U} << 20);
}
// Between two neighbours (subject 0, object 0): bits 0-3 the castro of the
// bride, 4-7 the castro of the groom, 9-16 the pair's kinship after, 19 = 1.
constexpr std::int64_t between(std::uint8_t hers, std::uint8_t his, std::int32_t kinship_after) noexcept {
    const auto k = static_cast<std::uint64_t>(kinship_after < 0 ? 0 : kinship_after > 255 ? 255 : kinship_after);
    return static_cast<std::int64_t>(std::uint64_t{hers & 0xFU} | std::uint64_t{his & 0xFU} << 4 | k << 9 | std::uint64_t{1} << 19);
}
constexpr bool between_of(std::int64_t v) noexcept { return ((v >> 19) & 1) != 0; }
constexpr std::uint8_t neighbour_of(std::int64_t v) noexcept { return static_cast<std::uint8_t>(v & 0xF); }
constexpr bool comes_of(std::int64_t v) noexcept { return ((v >> 4) & 1) != 0; }
constexpr std::uint8_t reason_of(std::int64_t v) noexcept { return static_cast<std::uint8_t>((v >> 5) & 0x3); }
constexpr std::uint8_t cares_of(std::int64_t v) noexcept { return static_cast<std::uint8_t>((v >> 7) & 0x3); }
constexpr std::int32_t kinship_of(std::int64_t v) noexcept { return static_cast<std::int32_t>((v >> 9) & 0xFF); }
constexpr bool feast_of(std::int64_t v) noexcept { return ((v >> 17) & 1) != 0; }
constexpr bool hungry_of(std::int64_t v) noexcept { return ((v >> 18) & 1) != 0; }
constexpr bool overrode_of(std::int64_t v) noexcept { return ((v >> 20) & 1) != 0; }
constexpr std::uint8_t groom_of(std::int64_t v) noexcept { return static_cast<std::uint8_t>((v >> 4) & 0xF); }
}  // namespace wedding_value

// One wedding of a person of the castro with someone of a neighbour.
struct Wedding {
    std::int64_t day = 0;
    PersonId person = kNobody;   // ours
    PersonId partner = kNobody;  // who came (kNobody: ours went)
    PersonId house = kNobody;    // the provisional house of ours that day (its lowest member)
    std::uint8_t neighbour = 0;
    bool comes = false;
    std::uint8_t reason = wedding_code::kReasonNone;  // the practical reason of ours to stay (P1722, P1735)
    std::uint8_t cares = wedding_code::kCaresNone;
    bool overrode = false;  // the reason changed the rule of 0012: ours would have gone
    bool feast = false;
    bool hungry = false;
    friend bool operator==(const Wedding&, const Wedding&) = default;
};

class WeddingsSystem final : public System {
public:
    WeddingsSystem(const AgendaSystem* agenda, const DemographySystem* demography, const AssemblySystem* assembly,
                   const NeighbourSystem* neighbours);

    std::string_view name() const noexcept override { return "weddings"; }
    void on_dawn(World& world) override;
    void on_day(World& /*world*/) override {}
    bool has_state() const noexcept override { return enabled_; }

    // Switches the weddings on for `settlement` (the player's castro; `mother`
    // is Alto do Castro). Needs the neighbours on. False if already on.
    bool enable(World& world, SettlementId settlement, SettlementId mother);
    bool enabled() const noexcept { return enabled_; }
    SettlementId settlement() const noexcept { return settlement_; }
    void set_conflicts(const ConflictSystem* conflicts) noexcept { conflicts_ = conflicts; }
    void set_needs(const NeedsSystem* needs) noexcept { needs_ = needs; }
    void set_arrivals(const ArrivalsSystem* arrivals) noexcept { arrivals_ = arrivals; }
    void set_life(const LifeSystem* life) noexcept { life_ = life; }

    std::span<const Wedding> weddings() const noexcept { return weddings_; }
    // The wedding of a person (ours, or who came), nullptr if none.
    const Wedding* wedding_of(PersonId person) const noexcept;
    // Who came by a wedding: our person they marry (the demography pairs
    // them when it first tracks them). kNobody if not.
    PersonId wedding_partner(PersonId newcomer) const noexcept;
    // People who left by a wedding: out of the simulated world; the
    // demography lets them be. Sorted.
    bool away(PersonId person) const noexcept;
    bool any_away() const noexcept { return !away_.empty(); }
    bool any_came() const noexcept { return !came_.empty(); }
    // The day of the last event 60 recorded (derived, not saved): the readers
    // of the event look at the log only then.
    std::int64_t recorded_day() const noexcept { return recorded_day_; }

    // Why `id` may not marry out today (wedding_code::kWhy…, kMay if they
    // may): the one rule for the draw, the test view and the criteria.
    // `houses` are the provisional households of today (index id - 1); empty:
    // without the check of the house that lost someone (the draw's first pass).
    std::uint8_t why_not(const World& world, PersonId id, std::span<const PersonId> houses) const;
    // The practical reason of `id` to stay (§18.3; wedding_code::kReason…)
    // and whom they care for: the one rule.
    std::uint8_t reason_to_stay(const World& world, PersonId id, std::span<const PersonId> houses, std::uint8_t& cares) const;
    // The weight of a neighbour for a wedding today (0: none with it): its
    // peso_boda x (1 + kinship / 100) x banquete_boda after a feast; 0 with
    // distrust >= boda_recelo_max, an account of a life open with us, not
    // existing this year or not a castro of records. `feast_day`: the day of
    // the last feast with it (-1 none).
    Fixed weight_of(const World& world, std::uint8_t code, std::int64_t feast_day) const;
    // The day of the last feast (E4a, event 106 of class kFeast) with each
    // neighbour in the last banquete_boda_dias (-1 none).
    std::array<std::int64_t, neighbour_code::kCount> feast_days(const World& world) const;
    // The distrust that counts (the one `postura` shows: the conflicts'
    // grudges; without the conflicts, the neighbour's record).
    std::int32_t distrust_of(std::uint8_t code) const noexcept;
    // An account of a life (weight 4) open between our castro and `code`.
    bool life_open(std::uint8_t code) const noexcept;

    // Test hook (the criteria and the tests): on the next dawn, `person` marries
    // someone of `neighbour`, out of the draw, if they may (why_not) and the
    // neighbour has a weight; `comes` forces the residence (0: whoever the rule
    // says, 1: the other comes, 2: ours goes). Not saved, not hashed.
    void force_wedding_for_test(PersonId person, std::uint8_t neighbour, std::uint8_t comes = 0) noexcept {
        forced_ = Forced{person, neighbour, comes};
    }
    // Counters for the criteria (derived, not saved).
    struct Stats {
        std::int64_t months = 0;                            // monthly draws made
        std::int64_t may = 0;                               // people who might, summed over the months
        std::array<std::int64_t, wedding_code::kWhyCount> why{};  // singles of the ages by why_not, summed
        std::int64_t hits = 0;                              // draws that hit
        std::int64_t no_neighbour = 0;                      // hits without any neighbour with a weight
        std::int64_t both_reasons = 0;                      // never with a neighbour of records (ADR 0094)
        std::int64_t between = 0;                           // weddings between two neighbours
    };
    const Stats& stats() const noexcept { return stats_; }

    std::uint64_t state_hash() const noexcept override;
    void save(Writer& out) const override;
    bool load(Reader& in) override;
    void after_load(const World& world) override;

private:
    struct Forced {
        PersonId person = kNobody;
        std::uint8_t neighbour = 0;
        std::uint8_t comes = 0;
    };
    void rebuild_derived();
    bool house_lost(const World& world, PersonId id, std::span<const PersonId> houses) const;
    void monthly(World& world);
    void between(World& world);
    bool marry(World& world, PersonId id, std::uint8_t neighbour, std::span<const PersonId> houses,
               const std::array<std::int64_t, neighbour_code::kCount>& feasts, std::uint8_t force_comes);

    const AgendaSystem* agenda_ = nullptr;
    const DemographySystem* demography_ = nullptr;
    const AssemblySystem* assembly_ = nullptr;
    const NeighbourSystem* neighbours_ = nullptr;
    const ConflictSystem* conflicts_ = nullptr;
    const NeedsSystem* needs_ = nullptr;
    const ArrivalsSystem* arrivals_ = nullptr;
    const LifeSystem* life_ = nullptr;
    bool enabled_ = false;
    SettlementId settlement_ = kNoSettlement;
    SettlementId mother_ = kNoSettlement;
    std::int64_t enabled_day_ = 0;
    std::vector<Wedding> weddings_;  // in order
    // Derived (rebuilt after loading): not saved, not hashed.
    std::vector<PersonId> away_;
    std::vector<std::pair<PersonId, PersonId>> came_;  // (who came, our person), sorted
    std::int64_t recorded_day_ = -1;
    Forced forced_;
    Stats stats_;
};

}  // namespace galsim
