// Week 1 of «dominar el castro» (dominar-el-castro.md §2, §5; 0100, 69 a; 0101): no vote that does nothing
// (P1819), the assembly gathered in the croa in the evening (P1830), what passes from house to house (P1832) and
// the cause of the cold said (P1834).

#include <cstddef>
#include <cstdint>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#include "doctest.h"
#include "galsim/agenda.hpp"
#include "galsim/assembly.hpp"
#include "galsim/calendar.hpp"
#include "galsim/event_kinds.hpp"
#include "galsim/food.hpp"
#include "galsim/orders.hpp"
#include "galsim/scenario.hpp"
#include "galsim/trade.hpp"
#include "text_game.hpp"

using namespace galsim;

#ifndef GALSIM_DATA_DIR
#error "GALSIM_DATA_DIR must point to the repository's data/ folder"
#endif

namespace {

const std::string kDataDir = GALSIM_DATA_DIR;

FoundingSetup founding(std::uint64_t seed) {
    FoundingOptions options;
    options.trade = true;
    FoundingSetup setup = create_founding(seed, from_bce(300), kDataDir, options);
    REQUIRE_MESSAGE(setup, setup.error);
    REQUIRE(setup.food != nullptr);
    REQUIRE(setup.agenda != nullptr);
    REQUIRE(setup.assembly != nullptr);
    return setup;
}

}  // namespace

TEST_CASE("P1819: the four proposals no system carries out are not offered, and come back with their system") {
    for (std::uint32_t kind = order_kind::kFirstProposal; kind <= order_kind::kLastProposal; ++kind) {
        const bool done = FoodSystem::executes(kind) || ConstructionSystem::executes(kind);
        CAPTURE(kind);
        CHECK(proposal_offered(kind) == done);
    }
    CHECK_FALSE(proposal_offered(order_kind::kBorrowOxen));
    CHECK_FALSE(proposal_offered(order_kind::kHarvestHelp));
    CHECK_FALSE(proposal_offered(order_kind::kCommonWork));
    CHECK_FALSE(proposal_offered(order_kind::kClearLand));
    CHECK(proposal_offered(order_kind::kBurnShared));
    CHECK(proposal_offered(order_kind::kGiveOut));
    CHECK_FALSE(proposal_offered(order_kind::kMarker));

    text::GameOptions options;
    options.data_dir = kDataDir;
    std::string error;
    const std::unique_ptr<text::TextGame> game = text::TextGame::create(options, error);
    REQUIRE_MESSAGE(game != nullptr, error);
    std::ostringstream out;
    CHECK(game->execute("asamblea", out));
    const std::string menu = out.str();
    CHECK(menu.find("ASAMBLEA DE PRIMAVERA") != std::string::npos);
    CHECK(menu.find("yunta") == std::string::npos);
    CHECK(menu.find("todavía no la aplica") == std::string::npos);
    out.str("");
    CHECK(game->execute("proponer yunta a", out));
    CHECK(out.str().find("aún no tiene efecto") != std::string::npos);
    CHECK(game->recorded().empty());
}

TEST_CASE("P1830 (AS-R1): the evening of every assembly day the castro gathers in the croa, no child left alone") {
    FoundingSetup s = founding(5);
    World& world = *s.world;
    const AgendaData& data = s.agenda->data();
    const AgendaPlace* croa = data.find_place("croa");
    const Activity* gather = data.find_activity("reunirse");
    REQUIRE(croa != nullptr);
    REQUIRE(gather != nullptr);
    const auto croa_id = static_cast<std::uint8_t>(croa - data.places.data());
    const auto gather_id = static_cast<std::uint8_t>(gather - data.activities.data());
    std::int64_t assemblies = 0;
    std::int64_t houses_seen = 0;
    std::int64_t houses_there = 0;
    std::int64_t houses_excused = 0;
    for (int day = 0; day < 2 * kDaysPerYear; ++day) {
        world.step_days(1);
        const std::int64_t today = world.days_elapsed();
        if (!s.assembly->is_assembly_day(world, s.founded, today)) continue;
        ++assemblies;
        std::map<PersonId, bool> house_there;  // household -> someone of it in the croa
        for (const PersonId id : world.people().living()) {
            const Person& p = world.people().all()[id - 1];
            if (p.home != s.founded) continue;
            const PersonId house = s.agenda->household_of(id);
            const SlotPlan* evening = s.agenda->plan(id, agenda_code::kEvening);
            if (evening == nullptr || house == kNobody) continue;
            const bool there = evening->activity == gather_id && evening->place == croa_id;
            house_there[house] = house_there[house] || there;
            // P505: a small child is never alone in the evening: someone grown of its house is where it is.
            const std::int64_t age = (today - p.birth_day) / kDaysPerYear;
            if (age < data.params.work_age) {
                bool with = false;
                for (const PersonId m : world.people().living()) {
                    const Person& q = world.people().all()[m - 1];
                    if (m == id || s.agenda->household_of(m) != house || (today - q.birth_day) / kDaysPerYear < data.params.minding_age) continue;
                    const SlotPlan* theirs = s.agenda->plan(m, agenda_code::kEvening);
                    with = with || (theirs != nullptr && theirs->activity != agenda_code::kNone && theirs->place == evening->place);
                }
                CAPTURE(today);
                CAPTURE(id);
                CHECK(with);
            }
        }
        for (const auto& [house, there] : house_there) {
            ++houses_seen;
            houses_there += there ? 1 : 0;
            if (there) continue;
            // Excused: the door of a death that day (P1546, «reunirse» at home), the mourning, or all of it in bed.
            bool excused = false;
            std::string who;
            for (const PersonId id : world.people().living()) {
                if (s.agenda->household_of(id) != house) continue;
                const SlotPlan* e = s.agenda->plan(id, agenda_code::kEvening);
                if (e == nullptr || e->activity >= data.activities.size()) continue;
                const std::string& act = data.activities[e->activity].id;
                excused = excused || (act == "reunirse" && e->place == agenda_code::kHome) || act == "duelo";
                who += " " + std::to_string(id) + ":" + act + "@" + data.places[e->place].id;
            }
            houses_excused += excused ? 1 : 0;
            if (!excused) MESSAGE("dia " << today << " casa " << house << " no va:" << who);
        }
    }
    CHECK(assemblies >= 8);  // the day after the founding and the first of each season, two years
    // AS-R1: someone of each house in the croa; only the door of a death that evening or the mourning keep a house away.
    MESSAGE("AS-R1: " << houses_there << " de " << houses_seen << " casas en la croa (" << houses_excused << " ante la puerta de un muerto o de duelo), "
                      << assemblies << " asambleas");
    CHECK(houses_there + houses_excused == houses_seen);
    CHECK(houses_there > 0);
}

TEST_CASE("P1832: what passes from house to house is read from the day's events, with no state") {
    FoundingSetup s = founding(1);
    World& world = *s.world;
    const std::uint64_t before = world.state_hash();
    (void)before;
    std::int64_t loans = 0;
    std::int64_t trades = 0;
    std::int64_t moves = 0;
    for (int day = 0; day < 2 * kDaysPerYear; ++day) {
        world.step_days(1);
        const std::int64_t today = world.days_elapsed();
        const std::uint64_t hash = world.state_hash();
        const std::vector<FoodSystem::Handover> all = s.food->handovers(world, today);
        CHECK(world.state_hash() == hash);  // a pure read
        std::int64_t expected = 0;
        for (const Event& e : world.events().between(today, today)) {
            if (e.subject == 0 || e.object == 0) continue;
            if (e.kind == event_kind::kLoan || e.kind == event_kind::kRepaid) ++expected;
            if (e.kind == event_kind::kTrade) {
                expected += trade_value::gave_good(e.value) < trade_good::kGoods ? 1 : 0;
                expected += trade_value::got_good(e.value) < trade_good::kGoods ? 1 : 0;
            }
            loans += e.kind == event_kind::kLoan ? 1 : 0;
            trades += e.kind == event_kind::kTrade ? 1 : 0;
        }
        std::int64_t from_events = 0;
        for (const FoodSystem::Handover& h : all) {
            CHECK(h.from != h.to);
            CHECK(h.amount > 0);
            CHECK(h.kind >= FoodSystem::HandoverKind::kLoan);
            CHECK(h.kind <= FoodSystem::HandoverKind::kSeed);
            from_events += h.kind != FoodSystem::HandoverKind::kCompensation ? 1 : 0;
        }
        CHECK(from_events <= expected);
        moves += static_cast<std::int64_t>(all.size());
    }
    MESSAGE("P1832: " << loans << " préstamos, " << trades << " tratos, " << moves << " cosas llevadas en dos años");
    CHECK(moves > 0);
}

TEST_CASE("P1830: the gesture of each head at the assembly comes from its votes of that day") {
    FoundingSetup s = founding(5);
    World& world = *s.world;
    world.step_days(1);  // day 1 after the departure... the founding's assembly is the day after it
    for (int d = 0; d < 3 && !s.assembly->is_assembly_day(world, s.founded, world.days_elapsed()); ++d) world.step_days(1);
    const std::int64_t today = world.days_elapsed();
    REQUIRE(s.assembly->is_assembly_day(world, s.founded, today));
    const std::vector<AssemblySystem::HeadGesture> heads = s.assembly->head_gestures(today, s.founded);
    std::set<PersonId> voted;
    for (const AssemblyDecision& d : s.assembly->decisions()) {
        if (d.day != today) continue;
        for (const HouseVote& v : d.votes) voted.insert(v.house);
    }
    CHECK(heads.size() == voted.size());
    for (std::size_t i = 0; i < heads.size(); ++i) {
        CHECK(voted.count(heads[i].house) == 1);
        CHECK(heads[i].gesture >= AssemblySystem::kGestureAgree);
        CHECK(heads[i].gesture <= AssemblySystem::kGestureRefuse);
        if (i > 0) CHECK(heads[i].house > heads[i - 1].house);
    }
}

TEST_CASE("P1832: a loan ordered in the text is carried the day the core makes it") {
    text::GameOptions options;
    options.data_dir = kDataDir;
    std::string error;
    const std::unique_ptr<text::TextGame> game = text::TextGame::create(options, error);
    REQUIRE_MESSAGE(game != nullptr, error);
    std::ostringstream out;
    for (const char* line : {"proponer techo c insistir", "proponer racion b", "dia", "semana 2", "prestar Burnus Camalus 4"}) {
        REQUIRE(game->execute(line, out));
    }
    const FoodSystem* food = game->bridge_systems().food;
    REQUIRE(food != nullptr);
    std::int64_t loans = 0;
    for (int day = 0; day < 7 && loans == 0; ++day) {
        REQUIRE(game->execute("dia", out));
        const World& world = game->world();
        for (const FoodSystem::Handover& h : food->handovers(world, world.days_elapsed())) {
            if (h.kind != FoodSystem::HandoverKind::kLoan) continue;
            ++loans;
            CHECK(h.amount > 0);
            bool event = false;
            for (const Event& e : world.events().between(world.days_elapsed(), world.days_elapsed())) {
                event = event || (e.kind == event_kind::kLoan && e.subject == h.from && e.object == h.to);
            }
            CHECK(event);
        }
    }
    CHECK(loans >= 1);
}
