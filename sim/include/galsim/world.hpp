#pragma once

// The simulated world: owns time, the master seed and the list of systems.
//
// The core advances in whole days. Each system (demography, economy, weather...)
// is called once per simulated day in registration order. Systems are added in
// later phases; Phase 0 only provides the skeleton and its guarantees:
//  - deterministic: same seed + same systems + same commands => same state;
//  - headless: no engine, graphics or OS dependencies;
//  - observable: state_hash() summarises the state for reproducibility tests,
//    and the event log records what happened and why.

#include <cstdint>
#include <cstddef>
#include <memory>
#include <span>
#include <string_view>
#include <vector>

#include "galsim/calendar.hpp"
#include "galsim/event_log.hpp"
#include "galsim/orders.hpp"
#include "galsim/people.hpp"
#include "galsim/random.hpp"
#include "galsim/serialization.hpp"
#include "galsim/settlements.hpp"

namespace galsim {

class World;

class System {
public:
    virtual ~System() = default;
    virtual std::string_view name() const noexcept = 0;
    // Called once per simulated day, after the date has advanced.
    virtual void on_day(World& world) = 0;
    // Called once per simulated day after the orders of the day and before
    // any system's on_day: what today's dawn is, once the orders are known
    // (the night out after a theft, P1188). Most systems do nothing.
    virtual void on_dawn(World& /*world*/) {}
    // Mixes the system's state into the world hash (for determinism tests).
    virtual std::uint64_t state_hash() const noexcept { return 0; }
    // False while the system has no state at all (e.g. a feature not switched
    // on): its hash then stays out of the world hash, so adding such a system
    // does not change the hashes of games that never use it (ADR 0026).
    virtual bool has_state() const noexcept { return true; }
    // Save/load the system's full state. load() must return false on malformed
    // input; the world then restores its previous state.
    virtual void save(Writer& /*out*/) const {}
    virtual bool load(Reader& /*in*/) { return true; }
    // After every system of a World::load took its block: rebuild what is
    // derived and not saved but read before the next on_day (the orders of
    // tomorrow read the houses of the agenda; QA 1 of the 4b in the text, Q1).
    // Changes nothing saved nor hashed.
    virtual void after_load(const World& /*world*/) {}
    // A player order due today (see orders.hpp), offered before any system's
    // on_day. Return OrderResult::not_mine() for kinds this system does not
    // handle; otherwise apply or reject it. The world logs the outcome after
    // the events the system records while applying it.
    virtual OrderResult on_order(World& /*world*/, const Order& /*order*/) { return OrderResult::not_mine(); }
    // Asked about every order due today before any system handles it: a
    // reason (order_reason) rejects it whoever would have claimed it (the
    // way of playing, ADR 0053); order_reason::kNone lets it through.
    virtual std::uint32_t veto(const World& /*world*/, const Order& /*order*/) const { return 0; }
};

// Watches the daily loop of a world, for profiling tools only (galsim_bench
// --perfil, ADR 0041). It sees which system runs, never the state, and cannot
// change anything: a world with an observer runs and hashes exactly as one
// without. Index = registration order; index == system_count() is the
// application of the day's orders.
class SystemObserver {
public:
    virtual ~SystemObserver() = default;
    virtual void before(std::size_t index) = 0;
    virtual void after(std::size_t index) = 0;
};

struct WorldConfig {
    std::uint64_t seed = 1;
    std::int32_t start_year = from_bce(500);  // Astronomical year.
};

class World {
public:
    explicit World(const WorldConfig& config);

    World(const World&) = delete;
    World& operator=(const World&) = delete;
    World(World&&) noexcept = default;
    World& operator=(World&&) noexcept = default;
    ~World();

    // Takes ownership. Returns a non-owning pointer for convenience.
    System* add_system(std::unique_ptr<System> system);

    void step_days(std::int64_t days);

    // Profiling (see SystemObserver): not owned, not saved; nullptr = none.
    void set_observer(SystemObserver* observer) noexcept { observer_ = observer; }
    std::size_t system_count() const noexcept { return systems_.size(); }
    std::string_view system_name(std::size_t index) const noexcept;

    Date date() const noexcept { return date_from_days(config_.start_year, days_elapsed_); }
    std::int64_t days_elapsed() const noexcept { return days_elapsed_; }
    const WorldConfig& config() const noexcept { return config_; }

    // Order-free random stream for an entity or system (see Rng::for_stream).
    Rng stream(std::uint64_t stream_id) const noexcept {
        return Rng::for_stream(config_.seed, stream_id);
    }

    // Records an event dated today (see event_log.hpp and event_kinds.hpp).
    void record_event(std::uint32_t kind, std::uint32_t subject = 0, std::uint32_t object = 0,
                      std::int64_t value = 0);
    const EventLog& events() const noexcept { return events_; }

    // Every settlement of the world (see settlements.hpp). Changes go through
    // the functions below so that foundations and moves are always in the log.
    const Settlements& settlements() const noexcept { return settlements_; }
    // A settlement that already exists when it enters the simulation (initial
    // situation): no event. founded_day must not be after today.
    SettlementId add_settlement(std::string_view name, std::int64_t founded_day,
                                SettlementId parent = kNoSettlement);
    // A settlement founded today; records event_kind::kSettlementFounded.
    SettlementId found_settlement(std::string_view name, SettlementId parent = kNoSettlement);

    // Everyone who has lived in the world (see people.hpp). Changes go through
    // the functions below so that births, deaths and moves are always in the log.
    const People& people() const noexcept { return people_; }
    // A person already alive when they enter the simulation (initial population,
    // newcomers): no birth event. birth_day must not be after today and `home`
    // must be a registered settlement (or kNoSettlement).
    PersonId add_founder(std::int64_t birth_day, Sex sex, PersonId mother = kNobody,
                         PersonId father = kNobody, SettlementId home = kNoSettlement);
    // A birth today, at the mother's home; records event_kind::kBirth. Returns
    // kNobody if impossible.
    PersonId record_birth(Sex sex, PersonId mother, PersonId father = kNobody);
    // A death today; records event_kind::kDeath with the cause code.
    bool record_death(PersonId person, std::int64_t cause = 0);
    // A living person goes to live in another registered settlement today;
    // records event_kind::kMove with the reason (event_kind::move_reason).
    // Returns false for an unknown or dead person, an unknown settlement or a
    // move to the current home.
    bool move_person(PersonId person, SettlementId to, std::uint32_t reason);
    // A living person with a home leaves the simulated world today (someone
    // of a castro of records who goes back there, ADR 0091): their home is
    // kNoSettlement and event_kind::kMove is recorded with destination 0.
    // Returns false for an unknown or dead person or one without a home.
    bool leave_world(PersonId person, std::uint32_t reason);

    // Player orders (orders.hpp, ADR 0022). submit_order queues an order for
    // request.day, which must be after today; returns its id or kNoOrder. Due
    // orders are applied at the start of their day, before the systems run.
    OrderId submit_order(const OrderRequest& request);
    // As submit_order, but also accepts the kinds reserved for the automated
    // tests (order_kind::kTestFirst..kTestLast). Only for tests.
    OrderId submit_test_order(const OrderRequest& request);
    // Cancels a pending order today; records event_kind::kOrderCancelled.
    bool cancel_order(OrderId id);
    const OrderQueue& orders() const noexcept { return orders_; }

    // Stable 64-bit summary of the whole world state, including the event log.
    std::uint64_t state_hash() const noexcept;

    // Save game. The format is versioned and platform independent.
    std::vector<std::byte> save() const;

    // Restores a save made by a world with the same systems registered in the
    // same order; the save may lack the last ones if they have no state here
    // (System::has_state). On any error returns false and leaves the world
    // unchanged.
    bool load(std::span<const std::byte> data);

    static constexpr std::uint32_t kSaveMagic = 0x4D495347U;  // "GSIM"
    // 2: event log; 3: people; 4: settlements and homes; 5: union history of
    // the demography (relatives by marriage, ADR 0018); 6: player orders
    // (ADR 0022). Saves of format 5 still load, with no orders.
    static constexpr std::uint32_t kSaveFormatVersion = 6;
    static constexpr std::uint32_t kOldestSaveFormatVersion = 5;
    // Longest span a save may cover: 20 000 years, three times the whole game
    // (Neolithic to the Roman conquest). A save with more days, or whose last
    // year does not fit in the 32-bit year of Date, is rejected (it can only
    // come from a corrupt or forged file and would overflow the calendar).
    static constexpr std::int64_t kMaxDaysElapsed = std::int64_t{20000} * kDaysPerYear;

private:
    bool load_unchecked(std::span<const std::byte> data);
    void apply_due_orders();

    WorldConfig config_;
    std::int64_t days_elapsed_ = 0;
    EventLog events_;
    Settlements settlements_;
    People people_;
    OrderQueue orders_;
    std::vector<std::unique_ptr<System>> systems_;
    SystemObserver* observer_ = nullptr;
};

// FNV-1a style mixing helper shared by systems that implement state_hash().
constexpr std::uint64_t hash_mix(std::uint64_t h, std::uint64_t value) noexcept {
    for (int i = 0; i < 8; ++i) {
        h ^= (value >> (i * 8)) & 0xFFU;
        h *= 0x100000001B3ULL;
    }
    return h;
}

inline constexpr std::uint64_t kHashSeed = 0xCBF29CE484222325ULL;

}  // namespace galsim
