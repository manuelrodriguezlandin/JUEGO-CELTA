#pragma once

// The simplified neighbours of C1 + G1 (ADR 0063 stage 2; design
// conflictos.md §8.1-§8.2, guerra.md §3.6 and §9.1.1; P601, P660, P664).
//
// Each neighbour of the player's castro (Alto do Castro, the four near
// castros, Castrovite and the four groups of «los de fuera»,
// data/vecinos.json) is ONE aggregated record that changes once a day: size,
// hunger (from the district's agricultural year plus its own offset, drawn
// every 1 October), kinship, our fame before them and distrust. Nobody is
// simulated person by person here; Alto do Castro reads its size from the
// simulated population once a month.
//
// Every day, in code order, each neighbour that exists that year may try to
// steal cattle from us that night: a probability per day from its theft class
// (kin, district with a cap shared by the near ones, outside shared by all of
// them) times hunger, open grievances, season, kinship, fame and our stance
// («Atentos» x0.7). The house robbed is drawn with the neighbour's own stream
// weighted by its heads (cattle x3, sheep and goats x1; P660): a house without
// cattle, sheep or goats is never robbed. Whether they are heard (detection
// base + the stance's points) halves what they take. Everything counts "next
// to the houses" until the cattle has a place at night (0063 §7).
//
// Nobody writes in another system: the theft of tonight is kept here
// (thefts(), with its day) and the food takes the heads out of the house the
// next morning (FoodSystem::set_neighbours), as it does with delivered_kcal.
// The stolen heads are kept with their owner house (P467) for stage 3.
//
// Matiz 1a of decision 0058 (P667): the near castros also rob each other
// when the player is not there: every ordered pair, with its own kinship and
// distrust, robo_entre_vecinos a year with the usual multipliers, recorded as
// news (kCattleTheft with subject 0; the delay by distance and the outcome
// come with stages 7 and 3).
//
// Off and stateless until enabled (FoundingOptions::neighbours): worlds
// without neighbours keep their hashes. Registered the last, behind the
// prestige. Determinism: integers and Fixed; one daily stream (tag NGHB,
// neighbours in code order) and a stream per neighbour and night for the
// theft itself; houses in id order.

#include <algorithm>
#include <array>
#include <cstdint>
#include <string_view>
#include <vector>

#include "galsim/conflict_data.hpp"
#include "galsim/food.hpp"
#include "galsim/world.hpp"

namespace galsim {

class ConflictSystem;
class ArrivalsSystem;
class WeddingsSystem;

// Why the stance changed (event 65 value: old stance | reason << 8; stage 4a,
// ADR 0063 §16.1). Never renumber.
namespace stance_reason {
inline constexpr std::uint8_t kTest = 0;     // the test hook
inline constexpr std::uint8_t kOrder = 1;    // order 800
inline constexpr std::uint8_t kAuto = 2;     // «Atentos» on its own after a theft or a revenge (P768)
inline constexpr std::uint8_t kWarning = 3;  // «En peligro» with the warning at night (P769; recorded by the conflicts)
inline constexpr std::uint8_t kEnd = 4;      // the term of «Atentos sola» is over, or the party is back
inline constexpr std::int64_t value(std::uint8_t old_stance, std::uint8_t reason) noexcept {
    return static_cast<std::int64_t>(old_stance) | static_cast<std::int64_t>(reason) << 8;
}
}  // namespace stance_reason

// Payload of event_kind::kCattleTheft. subject = the house robbed (its lowest
// member) or 0 when the victim is another neighbour, object = the thief's
// neighbour code, value = pack().
struct TheftValue {
    std::uint8_t cattle = 0;
    std::uint8_t sheep = 0;
    std::uint8_t goats = 0;
    bool heard = false;
    std::uint8_t thieves = 0;
    std::uint8_t victim = 0;  // neighbour code + 1; 0 = our castro
    std::int64_t pack() const noexcept {
        return static_cast<std::int64_t>(cattle) | static_cast<std::int64_t>(sheep) << 8 |
               static_cast<std::int64_t>(goats) << 16 | static_cast<std::int64_t>(heard ? 1 : 0) << 24 |
               static_cast<std::int64_t>(thieves) << 32 | static_cast<std::int64_t>(victim) << 40;
    }
    static TheftValue unpack(std::int64_t v) noexcept {
        TheftValue t;
        t.cattle = static_cast<std::uint8_t>(v & 0xFF);
        t.sheep = static_cast<std::uint8_t>((v >> 8) & 0xFF);
        t.goats = static_cast<std::uint8_t>((v >> 16) & 0xFF);
        t.heard = ((v >> 24) & 1) != 0;
        t.thieves = static_cast<std::uint8_t>((v >> 32) & 0xFF);
        t.victim = static_cast<std::uint8_t>((v >> 40) & 0xFF);
        return t;
    }
    std::int32_t heads() const noexcept { return cattle + sheep + goats; }
};

// One neighbour's record (what changes; the rest is data).
struct NeighbourState {
    std::int32_t size = 0;           // people (Alto do Castro: counted monthly)
    std::int32_t hunger = 0;         // 0-100, today's
    std::int32_t hunger_offset = 0;  // its own, drawn every 1 October
    std::int32_t kinship = 0;        // 0-100 with us
    std::int32_t fame = 50;          // ours before them, 0-100
    std::int32_t distrust = 0;       // 0-100 (stage 3 moves it)
    std::int32_t open_conflicts = 0; // with us (stage 3)
    std::int64_t last_theft = -1;    // day of the last attempt on us (-1: none)
    std::int64_t last_robbed = -1;   // day it was last robbed by another neighbour (1a)
    friend bool operator==(const NeighbourState&, const NeighbourState&) = default;
};

// Heads that left with a neighbour, with the house they belong to (P467).
struct StolenHerd {
    std::int64_t day = 0;
    PersonId house = kNobody;
    std::uint8_t neighbour = 0;
    std::array<std::int32_t, food_code::kSpecies> heads{};
    friend bool operator==(const StolenHerd&, const StolenHerd&) = default;
};

class NeighbourSystem final : public System {
public:
    // `food` gives the houses and their heads; owned by the same world (may be
    // null: then there is nothing to steal).
    NeighbourSystem(NeighbourData neighbours, WarData war, const FoodSystem* food);

    std::string_view name() const noexcept override { return "neighbours"; }
    void on_day(World& world) override;
    bool has_state() const noexcept override { return enabled_; }

    // Switches the neighbours of `settlement` on (the player's castro;
    // `mother` is Alto do Castro, simulated, or kNoSettlement). False if
    // already on or unknown.
    bool enable(World& world, SettlementId settlement, SettlementId mother);
    bool enabled() const noexcept { return enabled_; }
    SettlementId settlement() const noexcept { return settlement_; }

    // Test hook until order 800 exists (P664): the castro's stance
    // (war_code::kCalm, kAlert or kDanger), from today. Records
    // kStanceChange; changes saved state like an order would.
    bool set_test_stance(World& world, std::uint8_t stance);
    std::uint8_t stance() const noexcept { return stance_; }
    // Stage 4a (ADR 0063 §16.1, P767, P768). Order 800 (target the castro or
    // 0; p0 the stance, war_code::kCalm..kDanger): from today, the player's.
    // «Atentos sola»: a theft against us (event 62 with a subject) or a
    // revenge opened against us puts the castro «Atentos» from the next day
    // for atentos_auto_dias (each motive lengthens it), and back to
    // «Tranquilos» on its own; set by the people, it costs no trust.
    OrderResult on_order(World& world, const Order& order) override;
    bool stance_by_player() const noexcept { return by_player_; }
    std::int64_t alert_until() const noexcept { return auto_until_; }
    // P1190: «Atentos» was said during «Atentos sola»: it stays, the player's, when the term ends.
    bool keeps_alert() const noexcept { return keep_after_; }
    // The day the stance was set (or set again by the player): the text's
    // «llevan {n} días velando» counts from it or from the last motive.
    std::int64_t stance_day() const noexcept { return stance_day_; }
    // The last day with a motive (a theft against us, an open revenge against
    // us or an open account of a break with a neighbour); -1 none.
    std::int64_t last_motive() const noexcept { return last_motive_; }
    // The trust each house loses today for a stance the player set without a
    // motive (P767): confianza_semana per week from dias_sin_motivo days
    // after the last motive (or after setting it); 0 for one set by the people.
    std::int32_t stance_trust_cost(std::int64_t today) const noexcept;
    // The pasture of the stance (the food's milk, P779): 1 calm.
    Fixed pasture() const noexcept;

    // Whether a neighbour exists in `year` (its phases; Alto do Castro while
    // its settlement does; the groups always).
    bool exists(const World& world, std::uint8_t code, std::int32_t year) const noexcept;
    const NeighbourState& state(std::uint8_t code) const noexcept { return state_[code]; }
    std::uint8_t pair_kinship(std::uint8_t a, std::uint8_t b) const noexcept { return pair_kinship_[a][b]; }
    std::uint8_t pair_distrust(std::uint8_t a, std::uint8_t b) const noexcept { return pair_distrust_[a][b]; }
    // Probability per day that `code` tries to steal from us today (0 if it
    // cannot: does not exist, too soon after the last one).
    Fixed theft_chance(const World& world, std::uint8_t code) const noexcept;
    // E4a (P1700, ADR 0092 «Segunda vuelta»): the bond of a gift or a feast
    // to `code` on `day`: robo_regalo or robo_convite (the lowest of the two
    // in force), 1 without one. It lasts regalo_vuelta_dias (comida.json)
    // from the delivery (event 106), a second one renews it from its day, an
    // event 107 «no lo han devuelto» cuts it, and it does not count while a
    // conflict with them is open (theft_chance). Derived from the log: not
    // saved, outside the hash, rebuilt in after_load.
    Fixed bond_factor(std::uint8_t code, std::int64_t day) const noexcept;
    // P1790-P1791: the bond in force with `code` on `day` that gives
    // bond_factor (the feast if both: the lower), for the text: its class
    // (outside_code; 0 none), the day of the delivery, the size of the gift
    // (outside_rules::k…) and the last day it lasts. `open` says whether a
    // conflict with them is open today (then it does not count).
    struct Bond {
        std::uint8_t cls = 0;
        std::int64_t day = -1;
        std::uint8_t size = 0;
        std::int64_t last = -1;
        bool open = false;
    };
    Bond bond_of(std::uint8_t code, std::int64_t day) const noexcept;
    void after_load(const World& world) override;

    // The thefts of the night of `thefts_day()` (read by the food the next day).
    struct NightTheft {
        PersonId house = kNobody;
        std::uint8_t neighbour = 0;
        std::array<std::int32_t, food_code::kSpecies> heads{};
        friend bool operator==(const NightTheft&, const NightTheft&) = default;
    };
    std::int64_t thefts_day() const noexcept { return thefts_day_; }
    const std::vector<NightTheft>& thefts() const noexcept { return tonight_; }
    const std::vector<StolenHerd>& stolen() const noexcept { return stolen_; }

    // The conflicts (owned by the same world, may be null; ADR 0063 §11):
    // the neighbours read what they left yesterday instead of keeping their
    // own counters: the open accounts (robo_cuentas, with us and between
    // pairs), the fame changes, the hunger of a robbed neighbour and the
    // thefts a revenge's fight brings (out of the daily draw, respecting
    // robo_dias_entre). Without conflicts everything is as before.
    void set_conflicts(const ConflictSystem* conflicts) noexcept { conflicts_ = conflicts; }
    // The people from outside (ADR 0091, may be null): the events of their
    // dawn move the size, the distrust and the kinship of their castro.
    void set_arrivals(const ArrivalsSystem* arrivals) noexcept { arrivals_ = arrivals; }
    // The weddings with the neighbours of records (CF18, ADR 0094; may be
    // null): the event 60 of the dawn moves the kinship (parentesco_boda, the
    // fading counted from it), the size (±1) and, between two neighbours,
    // their pair's kinship.
    void set_weddings(const WeddingsSystem* weddings) noexcept { weddings_ = weddings; }

    // P1438 (0063 §21.3.5): the forced theft of the test view and the demo.
    // Tonight (the next day processed) the nearest neighbour that exists
    // robs `house` one cow (or two goats or sheep if it has none), out of
    // the daily draw; with `pen`, the theft is heard and goes to the
    // enclosure without the draws of cercado_vigia or of hearing it.
    // Changes the world outside the orders (like the fire of the mountain):
    // not saved and outside the hash, consumed on the next day.
    // `neighbour`: the code of who robs (neighbour_code::kCount: the nearest castro; P1462).
    void force_theft_for_test(PersonId house, bool pen, std::uint8_t neighbour = neighbour_code::kCount) {
        forced_.clear();
        add_forced_theft_for_test(house, pen, neighbour);
    }
    // P1473: one more forced theft the same night, after those already asked
    // (in this order); only for the tests.
    void add_forced_theft_for_test(PersonId house, bool pen, std::uint8_t neighbour = neighbour_code::kCount) {
        if (house != kNobody) forced_.push_back(Forced{house, pen, neighbour});
    }
    // The theft of tonight forced to the enclosure (read by the conflicts' pen).
    bool forced_pen(PersonId house, std::int64_t day) const noexcept {
        return forced_pen_day_ == day && house != kNobody &&
               std::find(forced_pen_houses_.begin(), forced_pen_houses_.end(), house) != forced_pen_houses_.end();
    }

    const NeighbourData& neighbours() const noexcept { return data_; }
    const WarData& war() const noexcept { return war_; }

    std::uint64_t state_hash() const noexcept override;
    void save(Writer& out) const override;
    bool load(Reader& in) override;

private:
    std::int32_t count_living(const World& world, SettlementId s) const;
    void new_year(World& world, std::int32_t year, bool first);
    std::int32_t hunger_of(std::uint8_t code, std::int32_t month) const noexcept;
    void try_theft(World& world, std::uint8_t code);
    void forced_theft(World& world, PersonId house, bool to_pen, std::uint8_t wanted);
    void neighbours_rob(World& world, Rng& rng);
    void rob_between(World& world, std::uint8_t thief, std::uint8_t victim);
    bool grievance(std::uint8_t code) const noexcept;
    Fixed gift_factor(std::uint8_t size) const noexcept;
    void change_stance(World& world, std::uint8_t stance, std::uint8_t reason);
    void auto_alert(World& world, std::int64_t today);
    void read_bonds(const World& world, std::int64_t from, std::int64_t to);

    NeighbourData data_;
    WarData war_;
    const FoodSystem* food_ = nullptr;
    const ConflictSystem* conflicts_ = nullptr;
    const ArrivalsSystem* arrivals_ = nullptr;
    const WeddingsSystem* weddings_ = nullptr;
    bool enabled_ = false;
    SettlementId settlement_ = kNoSettlement;
    SettlementId mother_ = kNoSettlement;
    std::uint8_t stance_ = war_code::kCalm;
    std::int64_t stance_day_ = 0;
    // Stage 4a (the block's second part; a block of stage 2 or 3 ends before it).
    bool by_player_ = false;
    std::int64_t auto_until_ = -1;  // «Atentos sola» until this day (excluded); -1 none
    std::int64_t last_motive_ = -1;
    bool keep_after_ = false;  // P1190: «Atentos» said during «Atentos sola»: it stays when the term ends
    std::int64_t enabled_day_ = 0;
    std::int32_t agri_year_ = 0;       // agricultural year of the offsets
    std::uint8_t year_class_ = food_code::kNormalYear;  // of that year
    std::int32_t kin_year_ = 0;        // year of the last marriage (or enabling), for the fading
    std::array<NeighbourState, neighbour_code::kCount> state_{};
    using PairTable = std::array<std::array<std::uint8_t, neighbour_code::kCount>, neighbour_code::kCount>;
    PairTable pair_kinship_{};   // [a][b], 0-100, between near castros (P667)
    PairTable pair_distrust_{};  // [a][b], 0-100 (stage 3 moves it; it adds up, capped at 100: P665)
    std::vector<StolenHerd> stolen_;
    std::int64_t thefts_day_ = -1;
    std::vector<NightTheft> tonight_;
    // The test hook (force_theft_for_test): not saved, not in the hash.
    struct Forced {
        PersonId house = kNobody;
        bool pen = false;
        std::uint8_t neighbour = neighbour_code::kCount;
    };
    std::vector<Forced> forced_;
    // P1700: the day of the last gift and the last feast delivered to each
    // neighbour still bound (-1 none); derived from the events 106 and 107.
    std::array<std::int64_t, neighbour_code::kCount> bond_gift_{};
    std::array<std::int64_t, neighbour_code::kCount> bond_feast_{};
    std::array<std::uint8_t, neighbour_code::kCount> bond_size_{};  // P1791: the size of the last gift
    std::vector<PersonId> forced_pen_houses_;
    std::int64_t forced_pen_day_ = -1;
};

}  // namespace galsim
