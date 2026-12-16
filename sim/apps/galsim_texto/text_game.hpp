#pragma once

// Text prototype of "Un año en Castrolandín", stages 1 and 2 (ADR 0027, 0028).
//
// A thin front-end over the public API of the core: it builds the founding of
// Castrolandín (create_founding, with the daily agenda on), advances days on
// request, tells what happens in plain Spanish (date and season, population,
// today's agenda, events) and sends the player's orders through the order
// queue (ADR 0022): the proposals of the seasonal assembly (proponer, after a
// read-only probe with sondear) and, for tests, raw orders. It stops on the eve
// of each assembly (seguir). It never sets up systems by hand nor changes the world
// other than by World::step_days and World::submit_order, so a game is repeated
// exactly by the same seed and its order script (play_order_script).
//
// Commands are lines of text (Spanish, ASCII; see TextGame::help), read from the
// keyboard or from a script, so that the tests and the CI do not need a
// keyboard. Output is in Spanish because the director reads it.

#include <cstdint>
#include <iosfwd>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "galsim/death_causes.hpp"
#include "galsim/orders.hpp"
#include "galsim/scenario.hpp"
#include "galsim/world.hpp"

namespace galsim::text {

struct GameOptions {
    std::uint64_t seed = 42;
    std::int32_t start_year = from_bce(300);
    FoundingOptions founding;  // the agenda is on by default
    std::string data_dir;
    // Where the order script is (re)written after every order; empty = nowhere.
    std::string record_path;
    // Test view (--pruebas): exact probes, with every house's reasons and the
    // numbers of the vote (P98, P99).
    bool details = false;
};

class TextGame {
public:
    // Builds the founding; nullptr (and the reason in `error`) on failure.
    static std::unique_ptr<TextGame> create(const GameOptions& options, std::string& error);

    // Welcome text and the first report (the day of the arrival).
    void intro(std::ostream& out);
    // Runs one command line. Returns false when the player ends the game.
    bool execute(std::string_view line, std::ostream& out);
    // Closing lines: final date, state hash, where the orders are and how to
    // repeat the game.
    void finish(std::ostream& out);
    // Plays `days` days of an order script, as galsim --ordenes does, and
    // writes the closing lines. False (and the reason in `error`) if the
    // world refuses an order.
    bool replay(const OrderScript& script, std::int64_t days, std::ostream& out, std::string& error);

    const World& world() const noexcept { return world_; }
    // Days since the start of play (0 = the day of the arrival).
    std::int64_t day() const noexcept { return world_.days_elapsed() - start_day_; }
    // Orders the world accepted, in submission order, as they go to the script.
    std::span<const ScriptedOrder> recorded() const noexcept { return recorded_; }

    static constexpr std::int64_t kMaxStep = 10 * kDaysPerYear;  // per command

private:
    TextGame(const GameOptions& options, FoundingSetup&& setup);

    void report(std::ostream& out);
    void advance(std::int64_t days, std::ostream& out);
    // Day of the next stop after today: the eve of the next assembly (P94).
    std::int64_t next_stop() const;
    // Today's activities of the player's castro, by slot (P95): the whole
    // table if `full` or on the first report; otherwise what changed since
    // the last report (asamblea-datos.md §7.5).
    void show_today(std::ostream& out, bool full);
    void show_houses(std::ostream& out) const;
    void show_food(std::ostream& out) const;     // the food of the player's castro (ADR 0031)
    bool applied(std::uint32_t kind) const;      // whether a norm of this kind is carried out (P92)
    std::string house_label(const HouseFood& house) const;
    void show_assembly_menu(std::ostream& out) const;
    void show_decision(const AssemblyDecision& decision, std::ostream& out) const;
    // What a house lets the player know (P99).
    enum class Heard { kAll, kPosture, kNothing };
    Heard heard(const HouseVote& vote, bool probe) const;
    // "Saldrá", "Va justo" or "Pinta mal" from what the houses told (P99).
    std::string outlook(const AssemblyDecision& decision) const;
    void show_votes(const AssemblyDecision& decision, bool probe, std::ostream& out) const;
    void show_norms(std::ostream& out) const;
    // proponer / sondear <propuesta> <letra> [insistir]
    void propose(std::span<const std::string_view> words, bool send, std::ostream& out);
    void show_agenda(std::string_view who, std::ostream& out) const;
    void show_people(std::ostream& out) const;
    void show_orders(std::ostream& out) const;
    void show_catalog(std::ostream& out) const;
    void submit(std::span<const std::string_view> words, std::ostream& out);
    bool write_record(std::ostream& out);
    void record_order(const OrderRequest& request);

    std::string name_of(PersonId id) const;
    std::string plain_name(PersonId id) const;  // without the id
    std::string settlement_name(SettlementId id) const;
    std::string agenda_slot(PersonId id, std::size_t slot) const;

    GameOptions options_;
    World world_;
    const DemographySystem* demography_ = nullptr;
    const NamingSystem* naming_ = nullptr;
    const AgendaSystem* agenda_ = nullptr;
    const AssemblySystem* assembly_ = nullptr;
    const FoodSystem* food_ = nullptr;
    std::optional<DeathCauseTable> causes_;  // P104; none: no cause is told
    SettlementId mother_ = kNoSettlement;
    SettlementId castro_ = kNoSettlement;
    std::int64_t start_day_ = 0;
    std::uint32_t attempts_ = 0;
    std::int64_t reported_until_ = 0;  // last day whose events were reported
    std::vector<std::uint8_t> today_shown_;  // activities of the last report (empty: none yet)
    std::vector<ScriptedOrder> recorded_;
    bool record_failed_ = false;
};

// Spanish text of an order kind and of a rejection reason, for front-ends.
std::string order_kind_name(std::uint32_t kind);
std::string order_reason_text(std::uint32_t reason);

}  // namespace galsim::text
