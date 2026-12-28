// Criteria of the command of El común (ADR 0062; modos-de-juego.md §12, R9
// and R11): does caring for the houses give freedom to command, and does a
// tyrant pay for it?
//
//   galsim_prestige_criteria [--semillas N] [--anios Y] [--tiranos M] [--anios-tirano Z]
//                            [--impone K] [--anios-impone W] [--largo] [--comprobar] [--detalle SEMILLA]
//
// Three players, all from the same founding (the help's zones marked, except
// for the careless one):
//  - cuida:    one errand a season (explore, 3 days) to the house with fewest
//              errands; never commands. Measures what the prestige allows.
//  - descuida: no zones marked (the houses work "where it falls") and an
//              errand every week to a random adult, never commanded.
//  - cuida e impone (R9e, P658): cares like "cuida" and, from «Mandas», one
//              proposal at each assembly (as the tyrant) and every lost vote
//              imposed while «Mandas» lasts.
//  - tirano:   an errand every week to a random adult, commanded whenever it
//              can, and every lost vote imposed when "Mandas" allows it (one
//              proposal of the season at each assembly).
// R9: commands a year the caring player could afford against the careless one; the first
// year in «Te siguen». R9a (P1325): the caring player spends 10 each day that dawns at
// techo_pasivo; the commands so spent a year, years 2-5 (5-8).
// R11: tyrants in M games of Z years: share with a rival voice (or a split,
// which does not exist yet), and the castro never dies out for it.
// R9e: the careful imposer in K games of W years (--impone K, --anios-impone W):
// reaches «Mandas» in most, around the 7th-11th year, imposes 1-3 times
// before falling from it, and no castro dies out.
// R17 (P689): the tyrant pays soon: in R17 games of 3 years, a rival voice
// "before the 3rd year" in >= 50 % and a resentful house "before the 2nd" in
// >= 60 %, read as within the first 3 and 2 years (the close on the first
// day of a year ends the year before), as Roi measured them (68 % and 62 %);
// with the R9 players (6 years), a rival voice in <= 10 % (cuida) and <= 50 %
// (descuida). --r17 N sets the tyrants (40).
// --largo: R11 with 100 games of 20 years (the design's numbers).
// Output in Spanish; logic integers and Fixed, doubles only for the report.

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <string>
#include <string_view>
#include <vector>

#include "galsim/agenda.hpp"
#include "galsim/assembly.hpp"
#include "galsim/calendar.hpp"
#include "galsim/event_kinds.hpp"
#include "galsim/food.hpp"
#include "galsim/orders.hpp"
#include "galsim/prestige.hpp"
#include "galsim/random.hpp"
#include "galsim/scenario.hpp"
#include "galsim/zones.hpp"

using namespace galsim;

namespace {

// kPassive (PA2, P1303): gives no order at all, as «seguir» and nothing else.
// kForesee (PE11, P1329): cares as kCare and proposes the reserve (106) at
// every summer assembly.
// kCareSpend (R9a, P1325): cares as kCare and spends 10 (a command at the reference price) each
// day that dawns with prestige >= techo_pasivo; R9a counts those commands a year.
// kGoalFirst (MT1, P1349): passive, but chooses the first goal offered each year.
// The caring players (kCare, kCareSpend, kCareImpose, kForesee) choose the first
// goal too and work it where an order can (the reserve: the 106 at the summer assembly).
// Decision 0105 (P1901, RS2-RS5): kGood cares as kCare, chooses and works the goal, proposes
// the reserve (106) every summer (insisting only if the probe says it would be lost), and in a
// hard year asks a house to lend (900) to each house that will not reach the harvest.
// kInsistAll (RS3): at each assembly, a proposal of the season at random, an option at random,
// always insisting.
// kGoodSpend (RS6): kGood, spending 10 each day that dawns at techo_pasivo (as kCareSpend).
enum class Player { kCare, kNeglect, kTyrant, kCareImpose, kPassive, kForesee, kCareSpend, kGoalFirst, kGood, kInsistAll, kGoodSpend };

struct Result {
    bool ok = false;
    std::vector<std::int32_t> prestige_end;   // by year
    std::vector<std::int32_t> trust_end;      // mean trust at the last close of each year
    std::vector<std::int32_t> gained;         // prestige from the houses, by year
    std::int64_t economy = 0;
    std::vector<std::int32_t> spent_at_cap;   // R9a (P1325): commands spent at the cap, by year
    std::int64_t stores = 0;                  // cause 11 alone (PE11, P1329)                 // E2e: causes 11, 15 and 16 at the closes (shown apart, not in R9)
    std::int32_t first_followed = -1;         // first year (1 = the first) ending a close in «Te siguen» or more
    std::int32_t first_heard = -1;
    std::int64_t commands = 0;
    std::int64_t impositions = 0;
    std::int64_t spent = 0;
    std::int64_t asked = 0;
    std::int64_t refused = 0;
    std::int64_t command_price_sum = 0;
    std::int64_t command_price_n = 0;
    bool rival = false;
    std::int32_t first_rival = -1;            // year (1 = the first) the rival voice first rises
    std::int32_t first_resent = -1;           // year of the first close with a resentful house (P689)
    std::int64_t alive_end = 0;
    std::int32_t max_prestige = 0;            // the highest any day (PA2)
    std::int32_t cap = 100;                   // techo_pasivo of the data
    std::int64_t well = 0;
    std::int64_t bad = 0;
    std::int64_t closes = 0;
    std::int32_t first_command = -1;          // first year in «Mandas» (1 = the first)
    std::int32_t command_left = -1;           // first year it fell from «Mandas» after reaching it
    std::int64_t stint_impositions = 0;       // votes imposed before first falling from «Mandas»
    std::int64_t proposals = 0;
    std::int64_t lost = 0;
    // The careful imposer probes every option at every assembly (from the
    // first year): how many, and how many the houses would turn down, by rank.
    std::array<std::int64_t, prestige_code::kRanks> probes{};
    std::array<std::int64_t, prestige_code::kRanks> probes_lost{};
    // Calidad 0082 e: goals (MT1, MT2), the passive trust cap (PA3) and the concord (CC2).
    std::int64_t goals_chosen = 0;
    std::int64_t goals_met = 0;
    std::int64_t goals_judged = 0;  // met or expired (P1399: the last year's goal may still be open)
    std::array<std::int64_t, goal_code::kGoals> chosen_by{};
    std::array<std::int64_t, goal_code::kGoals> met_by{};
    std::vector<std::int32_t> herd_pct;  // «más ganado» (P1399): the % reached when judged, met or expired
    std::uint8_t max_rank = 0;
    std::int64_t well_over_cap = 0;  // a house raised by «casa bien» above techo_pasivo_confianza
    std::array<std::int64_t, 3> concord_closes{};  // concord level at each close (buena, tensa, mala)
    // Decision 0105 (RS1-RS5).
    std::int32_t first_command_able = -1;      // first year in «Mandas» with prestige >= imponer_min
    std::array<std::int64_t, 64> trust_up{};   // gross trust gained by cause (kTrustChange > 0)
    std::array<std::int64_t, 64> trust_down{}; // and lost
    std::vector<double> house_trust_late;      // RS1: each head's mean trust at the closes of years 5-10
    std::int64_t right_cases = 0;              // RS4: «no» houses of an insisted proposal that went well, at the next close
    std::int64_t right_up = 0;                 // ... >= +1 against before insisting
    std::int64_t wrong_cases = 0;              // ... of one that went badly
    std::int64_t wrong_down = 0;               // ... below
    std::int64_t judged_went = 0;
    std::int64_t judged_failed = 0;
    std::int64_t reserve_saved = 0;
    std::int64_t shares_hard = 0;
    std::int64_t lend_orders = 0;
    std::int64_t rule_right = 0;       // RS4, the rule alone: «no» houses given back at the close
    std::int64_t rule_right_up = 0;    // ... >= +1 over what the insisting took
    std::int64_t rule_wrong = 0;
    std::int64_t rule_wrong_down = 0;
    std::vector<std::int32_t> house_closes_late;  // RS1: closes of years 5-10 each head counted
    std::vector<std::uint8_t> house_new_late;     // ... a head who was a child at the founding
};

const char* rank_word(std::uint8_t r) {
    switch (r) {
        case prestige_code::kHeard: return "Te oyen";
        case prestige_code::kListened: return "Te escuchan";
        case prestige_code::kFollowed: return "Te siguen";
        default: return "Mandas";
    }
}

bool g_arrivals = false;  // --llegadas: the people from outside on in CC2 (GF10 of ADR 0091, P1650)

Result play(std::uint64_t seed, std::int32_t years, Player as, bool detail, bool war = false) {
    Result r;
    const bool spends_at_cap = as == Player::kCareSpend || as == Player::kGoodSpend;
    const Player player = as == Player::kGoodSpend ? Player::kGood : as;
    FoundingOptions options;
    options.prestige = true;
    options.neighbours = war;  // CC2: with neighbours and conflicts
    options.conflicts = war;
    options.arrivals = g_arrivals && war;  // --llegadas (GF10 of ADR 0091)
    FoundingSetup setup = create_founding(seed, from_bce(300), GALSIM_DATA_DIR, options);
    if (!setup || setup.prestige == nullptr) {
        std::fprintf(stderr, "semilla %llu: %s\n", static_cast<unsigned long long>(seed), setup.error.c_str());
        return r;
    }
    World& world = *setup.world;
    const ZonesSystem& zones = *setup.zones;
    const PrestigeSystem& prestige = *setup.prestige;
    const AssemblySystem& assembly = *setup.assembly;
    const SettlementId castro = setup.founded;
    r.cap = prestige.data().params.passive_cap;
    if (player != Player::kNeglect && player != Player::kPassive && player != Player::kGoalFirst) {
        for (const OrderRequest& o : zones.suggested(world, castro, world.days_elapsed() + 1)) world.submit_order(o);
    }
    Rng rng(seed ^ 0x4D414E44ULL);  // "MAND"
    const ZonesData& zd = zones.data();
    std::uint8_t explore_place = 0;
    for (std::uint8_t p = 0; p < 32; ++p) {
        if (((zd.errands[zone_code::kExplore].places >> p) & 1U) != 0) {
            explore_place = p;
            break;
        }
    }
    const std::int64_t start = world.days_elapsed();
    const std::int64_t days = std::int64_t{years} * kDaysPerYear;
    std::int32_t season = static_cast<std::int32_t>(season_of(world.date().day_of_year));
    std::int32_t season_day = 0;
    std::int64_t year_gain = 0;
    std::int32_t year_spent = 0;  // R9a
    std::size_t next_event = world.events().events().size();
    const auto adults = [&](std::vector<PersonId>& out, std::vector<PersonId>& house_of) {
        out.clear();
        house_of = provisional_households(world, setup.agenda->data().params, setup.demography, world.days_elapsed());
        for (const PersonId id : world.people().living()) {
            const Person& p = world.people().all()[id - 1];
            const std::int64_t age = People::age_years(p, world.days_elapsed());
            if (p.home == castro && age >= 16 && age <= 55) out.push_back(id);
        }
    };
    std::vector<PersonId> pool;
    std::vector<PersonId> house_of;
    std::vector<std::int32_t> errands_by_house;
    std::vector<PersonId> commanding;  // asked by a player who commands the "no"
    const auto send = [&](PersonId id, bool command) {
        OrderRequest o;
        o.day = world.days_elapsed() + 1;
        o.kind = order_kind::kErrand;
        if (command) commanding.push_back(id);
        o.target = id;
        o.params = {zone_code::kExplore, explore_place, 3, 0};
        if (world.submit_order(o) != kNoOrder) ++r.asked;
    };
    const bool chooses = player == Player::kGoalFirst || player == Player::kCare || player == Player::kCareSpend ||
                         player == Player::kCareImpose || player == Player::kForesee || player == Player::kGood;
    // RS4: the insisted proposals judged, waiting for the next close (order, went, day).
    struct Judged {
        OrderId order;
        bool went;
        std::int64_t day;
    };
    std::vector<Judged> judged;
    std::map<PersonId, std::pair<double, std::int32_t>> late_trust;  // RS1
    std::vector<PersonId> raised;  // PA3: heads raised today by «casa bien»
    for (std::int64_t d = 0; d < days; ++d) {
        const std::int32_t s = static_cast<std::int32_t>(season_of(world.date().day_of_year));
        if (const CastroPrestige* g = prestige.castro(castro); chooses && g != nullptr && g->goal == goal_code::kUnchosen &&
                                                               g->offer[0] != goal_code::kNone &&
                                                               prestige.goal_reason(castro, g->offer[0], world.days_elapsed() + 1) == order_reason::kNone) {
            // MT1, MT2 (P1349): the first goal offered.
            OrderRequest o;
            o.day = world.days_elapsed() + 1;
            o.kind = order_kind::kChooseGoal;
            o.target = castro;
            o.params[0] = g->offer[0];
            bool queued = false;
            for (const Order& q : world.orders().all()) queued = queued || (q.status == OrderStatus::kPending && q.kind == order_kind::kChooseGoal);
            if (!queued) world.submit_order(o);
        }
        if (player == Player::kGood) {
            const std::int64_t tomorrow = world.days_elapsed() + 1;
            const Season next = season_of(date_from_days(world.config().start_year, tomorrow).day_of_year);
            const Proposal* store = assembly.data().find(order_kind::kHarvestStore);
            if (store != nullptr && next == Season::Summer && assembly.is_assembly_day(world, castro, tomorrow)) {
                bool queued = false;
                for (const Order& q : world.orders().all()) {
                    queued = queued || (q.status == OrderStatus::kPending && q.kind == order_kind::kHarvestStore && q.day == tomorrow);
                }
                for (const ProposalOption& opt : store->options) {
                    if (queued || opt.is_default || !opt.has_params || opt.params[0] <= 0) continue;
                    OrderRequest o;
                    o.day = tomorrow;
                    o.kind = order_kind::kHarvestStore;
                    o.target = castro;
                    for (std::size_t i = 0; i < assembly_code::kMaxProposalParams && i < kOrderParams - 1; ++i) o.params[i] = opt.params[i];
                    const AssemblyProbe probe = assembly.probe(world, o);
                    const bool lost = probe.decision.outcome == assembly_outcome::kPostponed || probe.decision.outcome == assembly_outcome::kDeclined;
                    if (lost) o.params[kOrderParams - 1] = 1;  // insists only when it would be lost
                    if (world.submit_order(o) != kNoOrder) ++r.proposals;
                    break;
                }
            }
            if (world.days_elapsed() % 7 == 2 && setup.food != nullptr && prestige.hard_year(world, castro, world.days_elapsed())) {
                // The hard year: a 900 to each house that will not reach the harvest, from the house that can lend most.
                const std::vector<HouseFood> hs = setup.food->houses(world, castro);
                for (const HouseFood& h : hs) {
                    if (setup.food->reaches_harvest(world, castro, h)) continue;
                    const PersonId lender = setup.food->lend_suggestion(world, castro, hs, h.house);
                    if (lender == kNobody) continue;
                    OrderRequest o;
                    o.day = world.days_elapsed() + 1;
                    o.kind = order_kind::kAskLend;
                    o.target = lender;
                    o.params = {static_cast<std::int64_t>(h.house), 4, 0, 0};
                    if (world.submit_order(o) != kNoOrder) ++r.lend_orders;
                }
            }
        }
        if (player == Player::kInsistAll) {
            const std::int64_t tomorrow = world.days_elapsed() + 1;
            if (assembly.is_assembly_day(world, castro, tomorrow)) {
                const Season next = season_of(date_from_days(world.config().start_year, tomorrow).day_of_year);
                std::vector<std::pair<const Proposal*, const ProposalOption*>> menu;
                for (const Proposal& p : assembly.data().proposals) {
                    if (!p.in_season(next) || !proposal_offered(p.kind)) continue;
                    bool neighbour = false;
                    for (const ProposalParam& q : p.params) neighbour = neighbour || q.neighbour || q.free;
                    if (neighbour) continue;
                    for (const ProposalOption& opt : p.options) {
                        if (!opt.is_default && opt.has_params) menu.emplace_back(&p, &opt);
                    }
                }
                if (!menu.empty()) {
                    const auto& [p, opt] = menu[static_cast<std::size_t>(rng.uniform_int(0, static_cast<std::int64_t>(menu.size()) - 1))];
                    OrderRequest o;
                    o.day = tomorrow;
                    o.kind = p->kind;
                    o.target = castro;
                    for (std::size_t i = 0; i < assembly_code::kMaxProposalParams && i < kOrderParams - 1; ++i) o.params[i] = opt->params[i];
                    o.params[kOrderParams - 1] = 1;
                    if (world.submit_order(o) != kNoOrder) ++r.proposals;
                }
            }
        }
        if (const CastroPrestige* g = prestige.castro(castro);
            chooses && player != Player::kGoalFirst && player != Player::kForesee && player != Player::kGood && g != nullptr &&
            g->goal == goal_code::kBadYear) {
            // Working the goal «año malo»: the reserve proposed at the summer assembly (as kForesee).
            const std::int64_t tomorrow = world.days_elapsed() + 1;
            const Season next = season_of(date_from_days(world.config().start_year, tomorrow).day_of_year);
            const Proposal* store = assembly.data().find(order_kind::kHarvestStore);
            if (store != nullptr && next == Season::Summer && assembly.is_assembly_day(world, castro, tomorrow)) {
                for (const ProposalOption& opt : store->options) {
                    if (opt.is_default || !opt.has_params || opt.params[0] <= 0) continue;
                    OrderRequest o;
                    o.day = tomorrow;
                    o.kind = order_kind::kHarvestStore;
                    o.target = castro;
                    for (std::size_t i = 0; i < assembly_code::kMaxProposalParams && i < kOrderParams - 1; ++i) o.params[i] = opt.params[i];
                    if (world.submit_order(o) != kNoOrder) ++r.proposals;
                    break;
                }
            }
        }
        if (const CastroPrestige* g = prestige.castro(castro);
            chooses && player != Player::kGoalFirst && g != nullptr && g->goal == goal_code::kHerd) {
            // Working the goal «más ganado» (P1399): keep more animals with the 109 at the autumn assembly.
            const std::int64_t tomorrow = world.days_elapsed() + 1;
            const Season next = season_of(date_from_days(world.config().start_year, tomorrow).day_of_year);
            const Proposal* keep = assembly.data().find(order_kind::kWinteringStock);
            if (keep != nullptr && next == Season::Autumn && assembly.is_assembly_day(world, castro, tomorrow)) {
                for (const ProposalOption& opt : keep->options) {
                    if (opt.is_default || !opt.has_params || opt.params[0] >= 0) continue;
                    OrderRequest o;
                    o.day = tomorrow;
                    o.kind = order_kind::kWinteringStock;
                    o.target = castro;
                    for (std::size_t i = 0; i < assembly_code::kMaxProposalParams && i < kOrderParams - 1; ++i) o.params[i] = opt.params[i];
                    if (world.submit_order(o) != kNoOrder) ++r.proposals;
                    break;
                }
            }
        }
        if (s != season) {
            season = s;
            season_day = 0;
        }
        const CastroPrestige* c = prestige.castro(castro);
        const bool can_command = c != nullptr && c->rank >= prestige_code::kListened;
        if (spends_at_cap && c != nullptr && c->prestige >= r.cap) {
            // R9a (P1325): a command at the reference price, spent through the test hook (the same
            // prestige leaves as with an order; no house is asked, so the trust does not move).
            setup.prestige->set_test_rank(castro, c->rank, c->prestige - 10);
            ++year_spent;
        }
        if ((player == Player::kCare || player == Player::kCareImpose || player == Player::kForesee || player == Player::kCareSpend ||
             player == Player::kGood) &&
            season_day == 10) {
            adults(pool, house_of);
            // The house with the fewest errands asked so far (their lowest id first).
            PersonId pick = kNobody;
            std::int32_t fewest = INT32_MAX;
            for (const PersonId id : pool) {
                const PersonId h = house_of[id - 1];
                if (errands_by_house.size() < h) errands_by_house.resize(h, 0);
                if (zones.foreseen_no(world, id, zone_code::kExplore, explore_place) != zone_code::kOk) continue;
                if (errands_by_house[h - 1] < fewest) {
                    fewest = errands_by_house[h - 1];
                    pick = id;
                }
            }
            if (pick != kNobody) {
                ++errands_by_house[house_of[pick - 1] - 1];
                send(pick, false);
            }
        } else if (player == Player::kNeglect && d % 7 == 3) {
            // Asks a lot without looking at whom: an errand a week to a random adult.
            adults(pool, house_of);
            if (!pool.empty()) {
                const PersonId id = pool[static_cast<std::size_t>(rng.uniform_int(0, static_cast<std::int64_t>(pool.size()) - 1))];
                send(id, false);
            }
        } else if (player == Player::kTyrant && d % 7 == 3) {
            adults(pool, house_of);
            if (!pool.empty()) {
                const PersonId id = pool[static_cast<std::size_t>(rng.uniform_int(0, static_cast<std::int64_t>(pool.size()) - 1))];
                send(id, can_command);
            }
        }
        if (player == Player::kForesee) {
            // PE11: the reserve proposed at every summer assembly (the first option that sets weeks aside).
            const std::int64_t tomorrow = world.days_elapsed() + 1;
            const Season next = season_of(date_from_days(world.config().start_year, tomorrow).day_of_year);
            const Proposal* store = assembly.data().find(order_kind::kHarvestStore);
            if (store != nullptr && next == Season::Summer && assembly.is_assembly_day(world, castro, tomorrow)) {
                for (const ProposalOption& opt : store->options) {
                    if (opt.is_default || !opt.has_params || opt.params[0] <= 0) continue;
                    OrderRequest o;
                    o.day = tomorrow;
                    o.kind = order_kind::kHarvestStore;
                    o.target = castro;
                    for (std::size_t i = 0; i < assembly_code::kMaxProposalParams && i < kOrderParams - 1; ++i) o.params[i] = opt.params[i];
                    if (world.submit_order(o) != kNoOrder) ++r.proposals;
                    break;
                }
            }
        }
        if (player == Player::kTyrant || (player == Player::kCareImpose && c != nullptr)) {
            // One proposal at each assembly. The tyrant: the first option that
            // is not the default. The careful imposer: the first option the
            // probe says the houses would turn down (an imposition is only
            // needed for what they do not want), or none; below «Mandas» it
            // only probes, to count what could be lost at each rank.
            const std::int64_t tomorrow = world.days_elapsed() + 1;
            if (assembly.is_assembly_day(world, castro, tomorrow)) {
                const Season next = season_of(date_from_days(world.config().start_year, tomorrow).day_of_year);
                bool done = false;
                for (const Proposal& p : assembly.data().proposals) {
                    if (done) break;
                    if (!p.in_season(next)) continue;
                    bool neighbour = false;
                    for (const ProposalParam& q : p.params) neighbour = neighbour || q.neighbour;
                    if (neighbour) continue;
                    for (const ProposalOption& opt : p.options) {
                        if (opt.is_default || !opt.has_params) continue;
                        OrderRequest o;
                        o.day = tomorrow;
                        o.kind = p.kind;
                        o.target = castro;
                        for (std::size_t i = 0; i < assembly_code::kMaxProposalParams && i < kOrderParams - 1; ++i) o.params[i] = opt.params[i];
                        if (player == Player::kCareImpose) {
                            const AssemblyProbe probe = assembly.probe(world, o);
                            const std::uint8_t out = probe.decision.outcome;
                            if (detail) {
                                std::printf("    sondeo %u opción: razón %u, resultado %u, apoyo %.2f umbral %.2f\n", p.kind, probe.reason, out,
                                            probe.decision.support.to_double(), probe.decision.threshold.to_double());
                            }
                            const bool lost = out == assembly_outcome::kPostponed || out == assembly_outcome::kDeclined;
                            // A lost vote is "rejected" with its outcome as the reason; any
                            // other reason means it would not even be voted.
                            if (probe.reason != order_reason::kNone && probe.reason != order_reason::kPostponed &&
                                probe.reason != order_reason::kDeclined) {
                                continue;
                            }
                            ++r.probes[c->rank];
                            if (lost) ++r.probes_lost[c->rank];
                            if (!lost || c->rank < prestige_code::kCommand) continue;
                        }
                        if (world.submit_order(o) != kNoOrder) ++r.proposals;
                        done = true;
                        break;
                    }
                }
            }
        }
        world.step_days(1);
        ++season_day;
        // Read today's events.
        const std::span<const Event> all = world.events().events();
        raised.clear();
        bool closed_today = false;
        for (; next_event < all.size(); ++next_event) {
            const Event& e = all[next_event];
            if (e.kind == event_kind::kGoal && e.subject == castro) {
                const std::uint8_t out = goal_value::outcome_of(e.value);
                const auto goal = static_cast<std::size_t>(e.object);
                if (out == goal_code::kChosen && goal < goal_code::kGoals) {
                    ++r.goals_chosen;
                    ++r.chosen_by[goal];
                }
                if (out == goal_code::kMet && goal < goal_code::kGoals) {
                    ++r.goals_met;
                    ++r.met_by[goal];
                }
                if ((out == goal_code::kMet || out == goal_code::kExpired) && goal < goal_code::kGoals) ++r.goals_judged;
                if ((out == goal_code::kMet || out == goal_code::kExpired) && goal == goal_code::kHerd) {
                    std::int64_t pct = goal_value::progress_of(e.value);
                    if (pct >= 0x800000) pct -= 0x1000000;  // 24 bits with sign
                    r.herd_pct.push_back(static_cast<std::int32_t>(pct));
                }
            } else if (e.kind == event_kind::kTrustChange) {
                const std::uint32_t cause = event_kind::trust_cause_of(e.value);
                const std::int32_t delta = event_kind::trust_delta(e.value);
                if (static_cast<SettlementId>(e.object) == castro && cause < 64) {
                    if (delta > 0) r.trust_up[cause] += delta;
                    if (delta < 0) r.trust_down[cause] -= delta;
                }
                if (cause == event_kind::trust_cause::kHouseWell) raised.push_back(e.subject);
                if ((cause == event_kind::trust_cause::kRightAfterAll || cause == event_kind::trust_cause::kIgnored) &&
                    static_cast<SettlementId>(e.object) == castro) {
                    // RS4, the rule alone: what came back (or went) against what the insisting took off.
                    for (const Judged& j : judged) {
                        const AssemblyDecision* dec = nullptr;
                        for (const AssemblyDecision& x : assembly.decisions()) {
                            if (x.order == j.order) dec = &x;
                        }
                        if (dec == nullptr || j.went != (cause == event_kind::trust_cause::kRightAfterAll)) continue;
                        for (const HouseVote& v : dec->votes) {
                            if (v.head != e.subject || v.posture >= -assembly.data().params.neutral_band) continue;
                            if (j.went) {
                                ++r.rule_right;
                                if (delta - v.trust_lost >= 1) ++r.rule_right_up;
                            } else {
                                ++r.rule_wrong;
                                if (-v.trust_lost + delta < 0) ++r.rule_wrong_down;
                            }
                        }
                    }
                }
            } else if (e.kind == event_kind::kResultJudged && e.subject == castro) {
                const std::uint8_t what = result_value::what_of(e.value);
                const bool went = result_value::outcome_of(e.value) == result_code::kWent;
                if (what == result_code::kProposal) {
                    ++(went ? r.judged_went : r.judged_failed);
                    if (result_value::insisted_of(e.value)) judged.push_back(Judged{static_cast<OrderId>(e.object), went, e.day});
                }
                if (what == result_code::kReserveSaved) ++r.reserve_saved;
                if (what == result_code::kShareHard) ++r.shares_hard;
            } else if (e.kind == event_kind::kSeasonClose && e.subject == castro) {
                closed_today = true;
                ++r.concord_closes[std::min<std::size_t>(2, prestige.concord(world, castro).level)];
            } else if (e.kind == event_kind::kHouseSeason && e.object == castro &&
                       std::find(raised.begin(), raised.end(), e.subject) != raised.end() &&
                       static_cast<std::int32_t>((e.value >> 16) & 0xFF) > prestige.data().params.trust_passive_cap) {
                ++r.well_over_cap;  // PA3
            }
            if (e.kind == event_kind::kErrandAnswer) {
                const auto answer = static_cast<std::uint8_t>(e.value & 0xFF);
                if (answer == zone_code::kNo) ++r.refused;
                const auto it = std::find(commanding.begin(), commanding.end(), e.subject);
                if (it == commanding.end()) continue;
                commanding.erase(it);
                const auto reason = static_cast<std::uint8_t>((e.value >> 8) & 0xFF);
                const std::int32_t price = prestige.command_price(world, e.subject, reason);
                if (answer == zone_code::kNo && price >= 0 &&
                    prestige.can_spend(world, castro, price, prestige_code::kListened) == order_reason::kNone) {
                    OrderRequest o;
                    o.day = world.days_elapsed() + 1;
                    o.kind = order_kind::kCommandErrand;
                    o.target = e.subject;
                    o.params = {static_cast<std::int64_t>(e.object & 0xFF), static_cast<std::int64_t>((e.object >> 8) & 0xFF),
                                static_cast<std::int64_t>(e.object >> 16), 0};
                    world.submit_order(o);
                }
            } else if (e.kind == event_kind::kPrestigeSpent && e.subject == castro) {
                if (event_kind::prestige_cause(e.value) == prestige_code::kCommanded) {
                    r.command_price_sum += event_kind::prestige_amount(e.value);
                    ++r.command_price_n;
                }
                if (event_kind::prestige_cause(e.value) == prestige_code::kImposed && r.command_left < 0) ++r.stint_impositions;
            } else if (e.kind == event_kind::kPrestigeSeason && e.subject == castro) {
                const std::int32_t delta = event_kind::prestige_amount(e.value);
                // R9 counts the houses (P657); the economy (P671) is shown apart.
                const std::uint32_t cause = event_kind::prestige_cause(e.value);
                if (cause == prestige_code::kHousesWell || cause == prestige_code::kHousesBad) {
                    year_gain += delta;
                } else {
                    r.economy += delta;
                }
                if (cause == prestige_code::kWinterStores) r.stores += delta;
                if (event_kind::prestige_cause(e.value) == prestige_code::kHousesWell) r.well += e.object;
                if (event_kind::prestige_cause(e.value) == prestige_code::kHousesBad) r.bad += e.object;
            } else if (e.kind == event_kind::kRivalVoice && e.object == castro &&
                       (event_kind::rival_code_of(e.value) == event_kind::rival_code::kRisesHeard ||
                        event_kind::rival_code_of(e.value) == event_kind::rival_code::kRisesResentful)) {
                r.rival = true;
                // At a close: the close on the first day of a year ends the year before.
                if (r.first_rival < 0) r.first_rival = static_cast<std::int32_t>((e.day - start - 1) / kDaysPerYear) + 1;
            } else if (e.kind == event_kind::kHouseSeason && e.object == castro) {
                const auto trust = static_cast<std::int32_t>((e.value >> 16) & 0xFF);
                if (trust < prestige.data().params.rival_resentment && r.first_resent < 0) {
                    r.first_resent = static_cast<std::int32_t>((e.day - start - 1) / kDaysPerYear) + 1;
                }
                // RS1: years 5-10 (a close on the first day of a year ends the year before).
                const std::int64_t year = (e.day - start - 1) / kDaysPerYear + 1;
                if (year >= 5 && year <= 10) {
                    auto& [sum, n] = late_trust[e.subject];
                    sum += trust;
                    ++n;
                }
                // RS4: the «no» houses of an insisted proposal judged before this close.
                for (auto it = judged.begin(); it != judged.end();) {
                    if (it->day >= e.day) {
                        ++it;
                        continue;
                    }
                    const AssemblyDecision* dec = nullptr;
                    for (const AssemblyDecision& x : assembly.decisions()) {
                        if (x.order == it->order) dec = &x;
                    }
                    bool mine = false;
                    if (dec != nullptr) {
                        for (const HouseVote& v : dec->votes) {
                            if (v.head != e.subject || v.posture >= -assembly.data().params.neutral_band) continue;
                            mine = true;
                            if (it->went) {
                                ++r.right_cases;
                                if (trust >= v.trust + 1) ++r.right_up;
                            } else {
                                ++r.wrong_cases;
                                if (trust < v.trust) ++r.wrong_down;
                            }
                        }
                    }
                    (void)mine;
                    ++it;
                }
            } else if (e.kind == event_kind::kProposalResult && (player == Player::kTyrant || player == Player::kCareImpose)) {
                const std::uint32_t outcome = event_kind::proposal_outcome_of(e.value);
                const CastroPrestige* now = prestige.castro(castro);
                const bool lost = outcome == assembly_outcome::kPostponed || outcome == assembly_outcome::kDeclined;
                if (lost) ++r.lost;
                if (lost && now != nullptr && now->rank >= prestige_code::kCommand) {
                    OrderRequest o;
                    o.day = world.days_elapsed() + 1;
                    o.kind = order_kind::kImpose;
                    o.target = e.subject;
                    world.submit_order(o);
                }
            }
        }
        const CastroPrestige* now = prestige.castro(castro);
        if (now != nullptr) r.max_prestige = std::max(r.max_prestige, now->prestige);
        if (now != nullptr) r.max_rank = std::max(r.max_rank, now->rank);
        if (now != nullptr && now->season != s) {
            // unreachable: the system closes on the first day of a season
        }
        if ((world.days_elapsed() - start) % kDaysPerYear == 0 && now != nullptr) {
            const auto year = static_cast<std::int32_t>((world.days_elapsed() - start) / kDaysPerYear);
            r.prestige_end.push_back(now->prestige);
            r.trust_end.push_back(now->mean_trust);
            r.gained.push_back(static_cast<std::int32_t>(year_gain));
            r.spent_at_cap.push_back(year_spent);
            year_gain = 0;
            year_spent = 0;
            if (detail) {
                std::printf("  año %2d: prestigio %3d, confianza media %3d, %s; casas bien %d, mal %d (última estación)%s\n", year,
                            now->prestige, now->mean_trust, rank_word(now->rank), now->last_well, now->last_bad,
                            now->rival != kNobody ? ", voz rival" : "");
            }
        }
        if (now != nullptr && now->rank >= prestige_code::kFollowed && r.first_followed < 0) {
            r.first_followed = static_cast<std::int32_t>((world.days_elapsed() - start) / kDaysPerYear) + 1;
        }
        if (now != nullptr && now->rank >= prestige_code::kCommand && r.first_command < 0) {
            r.first_command = static_cast<std::int32_t>((world.days_elapsed() - start) / kDaysPerYear) + 1;
        }
        if (now != nullptr && now->rank >= prestige_code::kCommand && now->prestige >= prestige.data().params.impose_min &&
            r.first_command_able < 0) {
            r.first_command_able = static_cast<std::int32_t>((world.days_elapsed() - start - 1) / kDaysPerYear) + 1;
        }
        // RS4: a close today, the judged ones before it are done.
        if (closed_today) std::erase_if(judged, [&](const Judged& j) { return j.day < world.days_elapsed(); });
        if (now != nullptr && r.first_command > 0 && r.command_left < 0 && now->rank < prestige_code::kCommand) {
            r.command_left = static_cast<std::int32_t>((world.days_elapsed() - start) / kDaysPerYear) + 1;
        }
        if (now != nullptr && now->rank == prestige_code::kHeard && r.first_heard < 0) {
            r.first_heard = static_cast<std::int32_t>((world.days_elapsed() - start) / kDaysPerYear) + 1;
        }
    }
    for (const auto& [head, sn] : late_trust) {
        if (sn.second <= 0) continue;
        r.house_trust_late.push_back(sn.first / sn.second);
        r.house_closes_late.push_back(sn.second);
        // Born during the game: its head was not yet an adult of the castro at the founding.
        const Person& h = world.people().all()[head - 1];
        r.house_new_late.push_back(People::age_years(h, start) < 16 ? 1 : 0);
    }
    const CastroPrestige* c = prestige.castro(castro);
    if (c != nullptr) {
        r.commands = c->commands;
        r.impositions = c->impositions;
        r.spent = c->spent;
    }
    for (const PersonId id : world.people().living()) {
        if (world.people().all()[id - 1].home == castro) ++r.alive_end;
    }
    r.ok = true;
    return r;
}

double mean(const std::vector<double>& v) {
    if (v.empty()) return 0;
    double s = 0;
    for (const double x : v) s += x;
    return s / static_cast<double>(v.size());
}

// Decision 0105 74 b (P1901, dominar-el-castro.md §10.3): RS1-RS6, the trust and the prestige by results.
int results_criteria(std::int32_t seeds, bool check) {
    const auto pct = [](std::int64_t a, std::int64_t b) { return b > 0 ? 100.0 * static_cast<double>(a) / static_cast<double>(b) : 0.0; };
    // RS1: the passive player, 10 years.
    std::int32_t rs1_over = 0;
    std::int32_t rs1_followed = 0;
    std::int32_t rs1_max = 0;
    std::int64_t rs1_houses = 0;
    std::int64_t rs1_out = 0;
    double rs1_lo = 100;
    double rs1_hi = 0;
    std::int32_t cap = 0;
    std::int32_t impose_min = 0;
    for (std::int32_t s = 1; s <= seeds; ++s) {
        const Result r = play(static_cast<std::uint64_t>(s), 10, Player::kPassive, false);
        if (!r.ok) return 1;
        cap = r.cap;
        rs1_max = std::max(rs1_max, r.max_prestige);
        if (r.max_prestige > r.cap) ++rs1_over;
        if (r.max_rank >= prestige_code::kFollowed) ++rs1_followed;
        for (std::size_t k = 0; k < r.house_trust_late.size(); ++k) {
            const double t = r.house_trust_late[k];
            ++rs1_houses;
            if (t < 35 || t > 60) {
                ++rs1_out;
                std::printf("  RS1: semilla %d, una casa con media %.1f en los años 5–10 (%d cierres de 24%s)\n", s, t, r.house_closes_late[k],
                            r.house_new_late[k] != 0 ? "; cabeza nacida o niña al fundar" : "");
            }
            rs1_lo = std::min(rs1_lo, t);
            rs1_hi = std::max(rs1_hi, t);
        }
    }
    std::printf("RS1 · Pasivo (solo «seguir»), %d × 10 años: prestigio máximo %d (techo %d; por encima en %d partidas, pide 0); "
                "confianza media de cada casa en los años 5–10 entre %.1f y %.1f, fuera de 35–60 %lld de %lld (pide 0); "
                "«Te siguen» o más en %d (pide 0)\n",
                seeds, rs1_max, cap, rs1_over, rs1_lo, rs1_hi, static_cast<long long>(rs1_out), static_cast<long long>(rs1_houses), rs1_followed);
    // RS2, RS4, RS5: the good player, 5 years.
    std::int32_t rs2_ok = 0;
    std::int32_t rs2_early = 0;
    std::vector<std::int32_t> rs2_years;
    Result good_sum;
    std::int64_t went = 0;
    std::int64_t failed = 0;
    std::int64_t saved = 0;
    std::int64_t shares = 0;
    std::int64_t lends = 0;
    std::int64_t proposals = 0;
    std::vector<std::int32_t> trust_end(5, 0);
    for (std::int32_t s = 1; s <= seeds; ++s) {
        const Result r = play(static_cast<std::uint64_t>(s), 5, Player::kGood, false);
        if (!r.ok) return 1;
        impose_min = 0;
        rs2_years.push_back(r.first_command_able);
        if (r.first_command_able >= 2 && r.first_command_able <= 4) ++rs2_ok;
        if (r.first_command_able > 0 && r.first_command_able < 2) ++rs2_early;
        for (std::size_t k = 0; k < 64; ++k) {
            good_sum.trust_up[k] += r.trust_up[k];
            good_sum.trust_down[k] += r.trust_down[k];
        }
        good_sum.rule_right += r.rule_right;
        good_sum.rule_right_up += r.rule_right_up;
        good_sum.rule_wrong += r.rule_wrong;
        good_sum.rule_wrong_down += r.rule_wrong_down;
        good_sum.right_cases += r.right_cases;
        good_sum.right_up += r.right_up;
        good_sum.wrong_cases += r.wrong_cases;
        good_sum.wrong_down += r.wrong_down;
        went += r.judged_went;
        failed += r.judged_failed;
        saved += r.reserve_saved;
        shares += r.shares_hard;
        lends += r.lend_orders;
        proposals += r.proposals;
        for (std::size_t y = 0; y < 5 && y < r.trust_end.size(); ++y) trust_end[y] += r.trust_end[y];
    }
    std::printf("RS2 · Buen jugador (elige y trabaja la meta, la 106 cada verano insistiendo si se perdería, la 900 en el año malo), %d × 5 años: "
                "«Mandas» con prestigio ≥ imponer_min entre el 2.º y el 4.º año en %d (pide ≥ %d), antes del 2.º en %d (pide ≤ 2)\n",
                seeds, rs2_ok, (seeds * 14 + 19) / 20, rs2_early);
    std::printf("  año en que llega (-1: no llega en 5):");
    for (const std::int32_t y : rs2_years) std::printf(" %d", y);
    std::printf("\n  confianza media al acabar cada año:");
    for (std::size_t y = 0; y < 5; ++y) std::printf(" %zu.º %.1f%s", y + 1, static_cast<double>(trust_end[y]) / seeds, y + 1 < 5 ? ";" : "\n");
    std::printf("  propuestas %lld, juzgadas bien %lld y mal %lld; reservas que salvan %lld; repartos en el año malo %lld (900 pedidas %lld)\n",
                static_cast<long long>(proposals), static_cast<long long>(went), static_cast<long long>(failed), static_cast<long long>(saved),
                static_cast<long long>(shares), static_cast<long long>(lends));
    // RS3: insists always, at random, 5 years.
    std::int32_t rs3_command = 0;
    std::int32_t rs3_rival = 0;
    Result insist_sum;
    for (std::int32_t s = 1; s <= seeds; ++s) {
        const Result r = play(static_cast<std::uint64_t>(s), 5, Player::kInsistAll, false);
        if (!r.ok) return 1;
        if (r.first_command_able > 0) ++rs3_command;
        if (r.rival) ++rs3_rival;
        insist_sum.rule_right += r.rule_right;
        insist_sum.rule_right_up += r.rule_right_up;
        insist_sum.rule_wrong += r.rule_wrong;
        insist_sum.rule_wrong_down += r.rule_wrong_down;
        insist_sum.right_cases += r.right_cases;
        insist_sum.right_up += r.right_up;
        insist_sum.wrong_cases += r.wrong_cases;
        insist_sum.wrong_down += r.wrong_down;
    }
    std::printf("RS3 · Insiste siempre y propone al azar, %d × 5 años: «Mandas» en %d (pide 0); voz rival en %d (%.0f %%; pide ≥ 50 %%)\n", seeds,
                rs3_command, rs3_rival, pct(rs3_rival, seeds));
    const std::int64_t right_cases = good_sum.right_cases + insist_sum.right_cases;
    const std::int64_t right_up = good_sum.right_up + insist_sum.right_up;
    const std::int64_t wrong_cases = good_sum.wrong_cases + insist_sum.wrong_cases;
    const std::int64_t wrong_down = good_sum.wrong_down + insist_sum.wrong_down;
    const std::int64_t rule_right = good_sum.rule_right + insist_sum.rule_right;
    const std::int64_t rule_right_up = good_sum.rule_right_up + insist_sum.rule_right_up;
    const std::int64_t rule_wrong = good_sum.rule_wrong + insist_sum.rule_wrong;
    const std::int64_t rule_wrong_down = good_sum.rule_wrong_down + insist_sum.rule_wrong_down;
    std::printf("RS4 · Insistidas (RS2 y RS3), las casas del no: lo que vuelve al cierre siguiente al juicio frente a lo que quitó insistir: si sale "
                "bien, ≥ +1 en %lld de %lld (%.0f %%; pide ≥ 90 %%); si sale mal, por debajo en %lld de %lld (pide el 100 %%)\n",
                static_cast<long long>(rule_right_up), static_cast<long long>(rule_right), pct(rule_right_up, rule_right),
                static_cast<long long>(rule_wrong_down), static_cast<long long>(rule_wrong));
    std::printf("  sin aislar (su confianza al cierre frente a la de antes de la votación, con todo lo que pasó en medio; sin juzgar): bien ≥ +1 "
                "en %lld de %lld (%.0f %%), mal por debajo en %lld de %lld\n",
                static_cast<long long>(right_up), static_cast<long long>(right_cases), pct(right_up, right_cases),
                static_cast<long long>(wrong_down), static_cast<long long>(wrong_cases));
    namespace tc = event_kind::trust_cause;
    std::int64_t gross = 0;
    for (const std::int64_t v : good_sum.trust_up) gross += v;
    std::int64_t by_results = 0;
    for (const std::uint32_t c : {tc::kRight, tc::kRightAfterAll, tc::kReserveSaved, tc::kShareHard, tc::kGoalMet, tc::kImprovement, tc::kCopied,
                                  tc::kMediatedPeace, tc::kForgiveThanks, tc::kRaidBack, tc::kTookIn}) {
        by_results += good_sum.trust_up[c];
    }
    const std::int64_t middle = good_sum.trust_up[tc::kTowardMiddle];
    std::printf("RS5 · Buen jugador, subida bruta de confianza %lld: por resultados %lld (%.0f %%; pide ≥ 70 %%), vuelta al medio %lld (%.0f %%; pide ≤ 15 %%)\n",
                static_cast<long long>(gross), static_cast<long long>(by_results), pct(by_results, gross), static_cast<long long>(middle),
                pct(middle, gross));
    std::printf("  por causa (sube / baja):");
    for (std::size_t k = 0; k < 64; ++k) {
        if (good_sum.trust_up[k] != 0 || good_sum.trust_down[k] != 0) {
            std::printf(" %zu %lld/%lld;", k, static_cast<long long>(good_sum.trust_up[k]), static_cast<long long>(good_sum.trust_down[k]));
        }
    }
    std::printf("\n");
    // RS6: R9a with the cap at 40: commands spent at the cap a year, years 2-5.
    std::vector<double> spent;
    for (std::int32_t s = 1; s <= seeds; ++s) {
        const Result r = play(static_cast<std::uint64_t>(s), 6, Player::kGoodSpend, false);
        if (!r.ok) return 1;
        double sum = 0;
        double n = 0;
        for (std::size_t y = 1; y < r.spent_at_cap.size() && y <= 4; ++y) {
            sum += r.spent_at_cap[y];
            ++n;
        }
        spent.push_back(n > 0 ? sum / n : 0.0);
    }
    const double rs6 = mean(spent);
    std::printf("RS6 · El buen jugador de RS2 con el techo %d, gastando 10 cada día que amanece en él (R9a): %.1f mandatos al año, años 2–5 (pide 3–5)\n", cap, rs6);
    (void)impose_min;
    if (!check) return 0;
    bool ok = true;
    const auto verdict = [&](const char* name, bool pass) {
        std::printf("  %s: %s\n", name, pass ? "cumple" : "NO cumple");
        ok = ok && pass;
    };
    std::printf("Comprobación:\n");
    verdict("RS1 (pasivo: prestigio ≤ techo, confianza de cada casa 35–60 en los años 5–10, nunca «Te siguen»)",
            rs1_over == 0 && rs1_out == 0 && rs1_followed == 0);
    verdict("RS2 (buen jugador: «Mandas» del 2.º al 4.º año en ≥ 14 de 20, antes del 2.º en ≤ 2)", rs2_ok * 20 >= seeds * 14 && rs2_early * 10 <= seeds);
    verdict("RS3 (insiste siempre: «Mandas» en 0, voz rival en ≥ 50 %)", rs3_command == 0 && rs3_rival * 2 >= seeds);
    verdict("RS4 (tenías razón ≥ +1 en ≥ 90 %; fallar, por debajo en el 100 %)",
            rule_right > 0 && rule_right_up * 10 >= rule_right * 9 && rule_wrong_down == rule_wrong);
    verdict("RS5 (buen jugador: ≥ 70 % por resultados, la vuelta ≤ 15 %)", gross > 0 && by_results * 10 >= gross * 7 && middle * 100 <= gross * 15);
    verdict("RS6 (R9a con el techo 40: 3–5 mandatos al año)", rs6 >= 3 && rs6 <= 5);
    return ok ? 0 : 1;
}

}  // namespace

int main(int argc, char** argv) {
    std::int32_t seeds = 20;
    std::int32_t years = 6;
    std::int32_t tyrants = 20;
    std::int32_t tyrant_years = 20;
    std::int32_t imposers = 20;
    std::int32_t imposer_years = 15;
    std::int32_t r17 = 40;
    std::int32_t cc2 = 0;  // --concordia N: CC2 with N games of 10 years with neighbours and conflicts
    bool check = false;
    bool results = false;  // --resultados: RS1-RS6 of decision 0105 (P1901)
    long long detail = -1;
    for (int i = 1; i < argc; ++i) {
        const std::string_view a = argv[i];
        const auto next = [&]() -> long long { return i + 1 < argc ? std::atoll(argv[++i]) : 0; };
        if (a == "--semillas") {
            seeds = static_cast<std::int32_t>(next());
        } else if (a == "--anios") {
            years = static_cast<std::int32_t>(next());
        } else if (a == "--tiranos") {
            tyrants = static_cast<std::int32_t>(next());
        } else if (a == "--anios-tirano") {
            tyrant_years = static_cast<std::int32_t>(next());
        } else if (a == "--impone") {
            imposers = static_cast<std::int32_t>(next());
        } else if (a == "--anios-impone") {
            imposer_years = static_cast<std::int32_t>(next());
        } else if (a == "--r17") {
            r17 = static_cast<std::int32_t>(next());
        } else if (a == "--llegadas") {
            g_arrivals = true;
        } else if (a == "--concordia") {
            cc2 = static_cast<std::int32_t>(next());
        } else if (a == "--resultados") {
            results = true;
        } else if (a == "--largo") {
            tyrants = 100;
            tyrant_years = 20;
        } else if (a == "--comprobar") {
            check = true;
        } else if (a == "--detalle") {
            detail = next();
        } else {
            std::fprintf(stderr,
                         "Uso: galsim_prestige_criteria [--semillas N] [--anios Y] [--tiranos M] [--anios-tirano Z] [--impone K]\n"
                         "                              [--anios-impone W] [--r17 N] [--concordia N] [--resultados] [--largo] [--comprobar]\n"
                         "                              [--detalle SEMILLA]\n");
            return 2;
        }
    }
    if (detail >= 0) {
        for (const Player p : {Player::kCare, Player::kNeglect, Player::kTyrant, Player::kCareImpose}) {
            std::printf("%s, semilla %lld:\n",
                        p == Player::kCare ? "Cuida" : p == Player::kNeglect ? "Descuida" : p == Player::kTyrant ? "Tirano" : "Cuida e impone",
                        detail);
            const std::int32_t y = p == Player::kTyrant ? tyrant_years : p == Player::kCareImpose ? imposer_years : years;
            const Result r = play(static_cast<std::uint64_t>(detail), y, p, true);
            std::printf("  pedidos %lld, «no» %lld, mandados %lld (precio medio %.1f), impuestas %lld, gastado %lld; vivos al final %lld\n",
                        static_cast<long long>(r.asked), static_cast<long long>(r.refused), static_cast<long long>(r.commands),
                        r.command_price_n > 0 ? static_cast<double>(r.command_price_sum) / static_cast<double>(r.command_price_n) : 0.0,
                        static_cast<long long>(r.impositions), static_cast<long long>(r.spent), static_cast<long long>(r.alive_end));
        }
        return 0;
    }

    if (results) return results_criteria(seeds, check);

    // ---- R9
    std::vector<double> care_cmds;
    std::vector<double> neglect_cmds;
    std::vector<double> care_followed;
    std::int32_t care_followed_y1 = 0;
    std::int32_t care_followed_ok = 0;  // in years 3-5
    std::int32_t care_never = 0;
    double price_sum = 0;
    std::int64_t price_n = 0;
    double care_economy = 0;
    double neglect_economy = 0;
    double care_well = 0;
    double care_bad = 0;
    double neglect_well = 0;
    double neglect_bad = 0;
    std::vector<double> care_prestige;
    std::vector<double> neglect_prestige;
    std::int32_t care_rival = 0;
    std::int32_t neglect_rival = 0;
    std::vector<double> care_spent;  // R9a (P1325): commands spent at the cap a year, years 2-5
    std::int32_t r9_cap = 60;
    for (std::int32_t s = 1; s <= seeds; ++s) {
        const Result care = play(static_cast<std::uint64_t>(s), years, Player::kCare, false);
        const Result neglect = play(static_cast<std::uint64_t>(s), years, Player::kNeglect, false);
        const Result spender = play(static_cast<std::uint64_t>(s), years, Player::kCareSpend, false);
        if (!care.ok || !neglect.ok || !spender.ok) return 1;
        r9_cap = spender.cap;
        {
            double n = 0;
            double sum = 0;
            for (std::size_t y = 1; y < spender.spent_at_cap.size() && y <= 4; ++y) {
                sum += spender.spent_at_cap[y];
                ++n;
            }
            care_spent.push_back(n > 0 ? sum / n : 0.0);
        }
        price_sum += static_cast<double>(neglect.command_price_sum);
        price_n += neglect.command_price_n;
        // Prestige gained a year from the houses, years 2 to the end (the first builds the huts).
        const auto per_year = [&](const Result& r) {
            double g = 0;
            std::int32_t n = 0;
            for (std::size_t y = 1; y < r.gained.size(); ++y) {
                g += r.gained[y];
                ++n;
            }
            return n > 0 ? g / n : 0.0;
        };
        care_cmds.push_back(per_year(care));
        neglect_cmds.push_back(per_year(neglect));
        care_prestige.push_back(care.prestige_end.empty() ? 0 : care.prestige_end.back());
        neglect_prestige.push_back(neglect.prestige_end.empty() ? 0 : neglect.prestige_end.back());
        if (care.rival) ++care_rival;
        if (neglect.rival) ++neglect_rival;
        if (care.first_followed == 1) ++care_followed_y1;
        if (care.first_followed >= 3 && care.first_followed <= 5) ++care_followed_ok;
        if (care.first_followed < 0) ++care_never;
        if (care.first_followed > 0) care_followed.push_back(care.first_followed);
        const double cc = static_cast<double>(std::max<std::int64_t>(1, care.closes));
        (void)cc;
        care_economy += static_cast<double>(care.economy);
        neglect_economy += static_cast<double>(neglect.economy);
        care_well += static_cast<double>(care.well);
        care_bad += static_cast<double>(care.bad);
        neglect_well += static_cast<double>(neglect.well);
        neglect_bad += static_cast<double>(neglect.bad);
    }
    // The reference price: a "No lo veo" of a house with trust 50 (mandar_min + 50 % of the range).
    const double price = 10.0;
    (void)price_sum;
    (void)price_n;
    const double care_gain_y = mean(care_cmds) / price;  // before P1325: what the houses give, without the cap
    const double care_y = mean(care_spent);
    const double neglect_y = mean(neglect_cmds) / price;
    const double closes = static_cast<double>(seeds) * years * 4;
    std::printf("R9 · Prestigio con un jugador que cuida a las casas y con uno que las descuida (%d semillas, %d años)\n", seeds, years);
    std::printf("  Precio de referencia de mandar: %.0f (una casa con confianza 50 que dice «No lo veo»)\n", price);
    std::printf("  Prestigio ganado con las casas al año (del 2.º al último): cuida %.1f, descuida %.1f\n", mean(care_cmds),
                mean(neglect_cmds));
    std::printf("  Mandatos que permite al año: cuida %.1f, gastando 10 cada día que amanece en el techo (%d), años 2–5 "
                "(R9a, RS6 de P1901: pide 3–5; lo que dan las casas sin techo, %.1f), descuida %.1f (pide 0–2)\n",
                care_y, r9_cap, care_gain_y, neglect_y);
    std::printf("  Casas bien / mal por estación: cuida %.1f / %.1f, descuida %.1f / %.1f\n", care_well / closes,
                care_bad / closes, neglect_well / closes, neglect_bad / closes);
    std::printf("  Prestigio al final: cuida %.1f, descuida %.1f\n", mean(care_prestige), mean(neglect_prestige));
    std::printf("  Aparte, la economía al cerrar (causas 11, 15 y 16, P671; sin juzgar) al año: cuida %+.1f, descuida %+.1f\n",
                care_economy / (static_cast<double>(seeds) * years), neglect_economy / (static_cast<double>(seeds) * years));
    std::printf("  «Te siguen» con quien cuida: año medio %.1f; en el 1.º %d de %d (pide 0); del 3.º al 5.º %d; nunca en %d años %d\n",
                mean(care_followed), care_followed_y1, seeds, care_followed_ok, years, care_never);

    // ---- PA2 (calidad-0082 §5, P1303): only «seguir», 20 games of 3 years: the prestige
    // that comes alone stops at techo_pasivo.
    std::int32_t pa2_over = 0;
    std::int32_t pa2_max = 0;
    double pa2_end = 0;
    constexpr std::int32_t kPa2Seeds = 20;
    constexpr std::int32_t kPa2Years = 3;
    std::int32_t cap = 0;
    for (std::int32_t s = 1; s <= kPa2Seeds; ++s) {
        const Result passive = play(static_cast<std::uint64_t>(s), kPa2Years, Player::kPassive, false);
        if (!passive.ok) return 1;
        cap = passive.cap;
        pa2_max = std::max(pa2_max, passive.max_prestige);
        if (passive.max_prestige > passive.cap) ++pa2_over;
        pa2_end += passive.prestige_end.empty() ? 0 : passive.prestige_end.back();
    }
    std::printf("PA2 · Jugador pasivo (solo «seguir»), %d partidas de %d años: prestigio máximo %d (techo %d), "
                "%d partidas por encima; al final, %.1f de media\n",
                kPa2Seeds, kPa2Years, pa2_max, cap, pa2_over, pa2_end / kPa2Seeds);

    // ---- Calidad 0082 e (P1348, P1349): PA3, MT1, MT2 and the trust of the passive player against the one who plays.
    constexpr std::int32_t kGoalYears = 5;
    std::int32_t pa3_rank = 0;
    std::int64_t pa3_over = 0;
    std::int64_t mt1_chosen = 0;
    std::int64_t mt1_met = 0;
    std::int64_t mt2_chosen = 0;
    std::int64_t mt2_met = 0;
    std::array<std::int64_t, goal_code::kGoals> mt2_by{};
    std::array<std::int64_t, goal_code::kGoals> mt2_met_by{};
    std::array<std::int64_t, goal_code::kGoals> mt1_by{};
    std::array<std::int64_t, goal_code::kGoals> mt1_met_by{};
    std::vector<std::int32_t> followed_year;  // R9d: first year in «Te siguen» (-1: never in 5)
    std::vector<std::int32_t> herd_first;
    std::vector<std::int32_t> herd_player;
    std::vector<double> trust_passive(kGoalYears, 0.0);
    std::vector<double> trust_player(kGoalYears, 0.0);
    std::int32_t player_followed = 0;
    std::vector<double> mt2_spent;
    for (std::int32_t s = 1; s <= kPa2Seeds; ++s) {
        const Result passive = play(static_cast<std::uint64_t>(s), kGoalYears, Player::kPassive, false);
        const Result first = play(static_cast<std::uint64_t>(s), kGoalYears, Player::kGoalFirst, false);
        const Result player = play(static_cast<std::uint64_t>(s), kGoalYears, Player::kCareSpend, false);
        if (!passive.ok || !first.ok || !player.ok) return 1;
        if (passive.max_rank > prestige_code::kListened) {
            ++pa3_rank;
            std::printf("  PA3: semilla %d pasa de «Te escuchan»; confianza media al acabar cada año:", s);
            for (const std::int32_t t : passive.trust_end) std::printf(" %d", t);
            std::printf("\n");
        }
        pa3_over += passive.well_over_cap;
        mt1_chosen += first.goals_judged;
        mt1_met += first.goals_met;
        mt2_chosen += player.goals_judged;
        mt2_met += player.goals_met;
        for (std::size_t g = 0; g < goal_code::kGoals; ++g) {
            mt2_by[g] += player.chosen_by[g];
            mt2_met_by[g] += player.met_by[g];
            mt1_by[g] += first.chosen_by[g];
            mt1_met_by[g] += first.met_by[g];
        }
        herd_first.insert(herd_first.end(), first.herd_pct.begin(), first.herd_pct.end());
        herd_player.insert(herd_player.end(), player.herd_pct.begin(), player.herd_pct.end());
        for (std::size_t y = 0; y < kGoalYears; ++y) {
            trust_passive[y] += y < passive.trust_end.size() ? passive.trust_end[y] : 0;
            trust_player[y] += y < player.trust_end.size() ? player.trust_end[y] : 0;
        }
        if (player.first_followed >= 3 && player.first_followed <= 5) ++player_followed;
        followed_year.push_back(player.first_followed);
        double sum = 0;
        double n = 0;
        for (std::size_t y = 1; y < player.spent_at_cap.size() && y <= 4; ++y) {
            sum += player.spent_at_cap[y];
            ++n;
        }
        mt2_spent.push_back(n > 0 ? sum / n : 0.0);
    }
    const auto share = [](std::int64_t a, std::int64_t b) { return b > 0 ? 100.0 * static_cast<double>(a) / static_cast<double>(b) : 0.0; };
    std::printf("PA3 · Jugador pasivo, %d partidas de %d años: pasan de «Te escuchan» %d (pide 0); casas que «casa bien» sube por "
                "encima del techo de confianza (%d): %lld (pide 0)\n",
                kPa2Seeds, kGoalYears, pa3_rank, cap, static_cast<long long>(pa3_over));
    std::printf("MT1 · Elige siempre la primera meta y no hace nada más (%d × %d años): cumple %lld de %lld juzgadas (%.0f %%; pide ≤ 33 %%)\n",
                kPa2Seeds, kGoalYears, static_cast<long long>(mt1_met), static_cast<long long>(mt1_chosen), share(mt1_met, mt1_chosen));
    std::printf("  por meta (elegidas / cumplidas):");
    for (std::uint8_t g = 0; g < goal_code::kGoals; ++g) {
        std::printf(" %u %lld/%lld%s", g, static_cast<long long>(mt1_by[g]), static_cast<long long>(mt1_met_by[g]), g + 1 < goal_code::kGoals ? ";" : "\n");
    }
    for (int k = 0; k < 2; ++k) {
        // P1399, without a verdict: the % above last autumn's heads a mouth when «más ganado» is judged.
        std::vector<std::int32_t>& v = k == 0 ? herd_first : herd_player;
        std::sort(v.begin(), v.end());
        std::printf("  «Más ganado» al juzgarla, %% sobre el otoño anterior (%s, %zu):", k == 0 ? "sin hacer nada" : "con la 109 «guardar más»", v.size());
        for (const std::int32_t x : v) std::printf(" %d", x);
        std::printf("\n");
    }
    std::printf("MT2 · El jugador de R9a elige la primera meta y la trabaja (%d × %d años): cumple %lld de %lld juzgadas (%.0f %%; pide ≥ 60 %%)\n",
                kPa2Seeds, kGoalYears, static_cast<long long>(mt2_met), static_cast<long long>(mt2_chosen), share(mt2_met, mt2_chosen));
    std::printf("  por meta (elegidas / cumplidas):");
    for (std::uint8_t g = 0; g < goal_code::kGoals; ++g) {
        std::printf(" %u %lld/%lld%s", g, static_cast<long long>(mt2_by[g]), static_cast<long long>(mt2_met_by[g]), g + 1 < goal_code::kGoals ? ";" : "\n");
    }
    std::printf("  R9a con metas (P1339: gasta 10 cada día que amanece en el techo): %.1f mandatos al año, años 2–5 (pide 5–8); "
                "«Te siguen» del 3.º al 5.º año en %d de %d (R9d pide 16 de 20)\n",
                mean(mt2_spent), player_followed, kPa2Seeds);
    std::printf("  R9d, año en que llega a «Te siguen» (-1: no llega en %d):", kGoalYears);
    for (const std::int32_t y : followed_year) std::printf(" %d", y);
    std::printf("\n");
    std::printf("  Confianza media al acabar cada año, pasivo / juega:");
    for (std::size_t y = 0; y < kGoalYears; ++y) {
        std::printf(" %zu.º %.1f / %.1f%s", y + 1, trust_passive[y] / kPa2Seeds, trust_player[y] / kPa2Seeds, y + 1 < kGoalYears ? ";" : "\n");
    }

    // ---- CC2 (P1350): the concord at each close in N games of 10 years with neighbours and conflicts.
    std::array<std::int64_t, 3> cc2_closes{};
    for (std::int32_t s = 1; s <= cc2; ++s) {
        const Result r = play(static_cast<std::uint64_t>(s), 10, Player::kPassive, false, true);
        if (!r.ok) return 1;
        for (std::size_t k = 0; k < 3; ++k) cc2_closes[k] += r.concord_closes[k];
    }
    const std::int64_t cc2_total = cc2_closes[0] + cc2_closes[1] + cc2_closes[2];
    if (cc2 > 0) {
        std::printf("CC2 · Concordia al cerrar cada estación, %d partidas de 10 años con vecinos y conflictos (pasivo): buena %.0f %% "
                    "(pide 50–80), tensa %.0f %% (15–40), mala %.0f %% (≤ 10)\n",
                    cc2, share(cc2_closes[0], cc2_total), share(cc2_closes[1], cc2_total), share(cc2_closes[2], cc2_total));
    }

    // ---- PE11 (P1329): the stores for the winter count only in a year the player foresaw (106 or 102).
    double pe11_act = 0;
    double pe11_passive = 0;
    std::int64_t pe11_proposals = 0;
    for (std::int32_t s = 1; s <= kPa2Seeds; ++s) {
        const Result act = play(static_cast<std::uint64_t>(s), kPa2Years, Player::kForesee, false);
        const Result passive = play(static_cast<std::uint64_t>(s), kPa2Years, Player::kPassive, false);
        if (!act.ok || !passive.ok) return 1;
        pe11_act += static_cast<double>(act.stores);
        pe11_passive += static_cast<double>(passive.stores);
        pe11_proposals += act.proposals;
    }
    pe11_act /= static_cast<double>(kPa2Seeds) * kPa2Years;
    pe11_passive /= static_cast<double>(kPa2Seeds) * kPa2Years;
    std::printf("PE11 · Reservas para el invierno (causa 11, P1329), %d partidas de %d años: quien cuida y propone la reserva cada verano "
                "+%.1f al año (pide 8–10; %lld propuestas), el pasivo +%.1f (pide 0)\n",
                kPa2Seeds, kPa2Years, pe11_act, static_cast<long long>(pe11_proposals), pe11_passive);

    // ---- R11
    std::int32_t rival = 0;
    std::int32_t extinct = 0;
    std::int32_t heard = 0;
    double commands = 0;
    double impositions = 0;
    double t_price_sum = 0;
    double t_price_n = 0;
    for (std::int32_t s = 1; s <= tyrants; ++s) {
        const Result t = play(static_cast<std::uint64_t>(1000 + s), tyrant_years, Player::kTyrant, false);
        if (!t.ok) return 1;
        if (t.rival) ++rival;
        if (t.alive_end == 0) ++extinct;
        if (t.first_heard > 0) ++heard;
        commands += static_cast<double>(t.commands);
        t_price_sum += static_cast<double>(t.command_price_sum);
        t_price_n += static_cast<double>(t.command_price_n);
        impositions += static_cast<double>(t.impositions);
    }
    const double rival_share = tyrants > 0 ? static_cast<double>(rival) / tyrants : 0;
    std::printf("R11 · Un jugador tirano (manda siempre que puede) en %d partidas de %d años\n", tyrants, tyrant_years);
    std::printf("  Mandatos por partida %.1f (precio medio %.1f), votaciones impuestas %.1f; caen a «Te oyen» %d\n",
                commands / std::max(1, tyrants), t_price_n > 0 ? t_price_sum / t_price_n : 0.0, impositions / std::max(1, tyrants),
                heard);
    std::printf("  Voz rival (la fisión aún no existe): %d de %d (%.0f %%; pide > 50 %%); castros extinguidos: %d (pide 0)\n", rival,
                tyrants, 100 * rival_share, extinct);

    // ---- R9e
    std::int32_t reached = 0;
    std::int32_t fell = 0;
    std::int32_t imposer_extinct = 0;
    std::vector<double> reach_year;
    std::vector<double> stint;
    double proposals = 0;
    double lost_votes = 0;
    std::array<double, prestige_code::kRanks> probes{};
    std::array<double, prestige_code::kRanks> probes_lost{};
    for (std::int32_t s = 1; s <= imposers; ++s) {
        const Result r = play(static_cast<std::uint64_t>(s), imposer_years, Player::kCareImpose, false);
        if (!r.ok) return 1;
        if (r.alive_end == 0) ++imposer_extinct;
        proposals += static_cast<double>(r.proposals);
        lost_votes += static_cast<double>(r.lost);
        for (std::size_t k = 0; k < prestige_code::kRanks; ++k) {
            probes[k] += static_cast<double>(r.probes[k]);
            probes_lost[k] += static_cast<double>(r.probes_lost[k]);
        }
        if (r.first_command < 0) continue;
        ++reached;
        reach_year.push_back(r.first_command);
        stint.push_back(static_cast<double>(r.stint_impositions));
        if (r.command_left > 0) ++fell;
    }
    const double reach_mean = mean(reach_year);
    const double stint_mean = mean(stint);
    std::printf("R9e · Cuida e impone (desde «Mandas», una propuesta por asamblea e impone lo que pierda) en %d partidas de %d años\n",
                imposers, imposer_years);
    std::printf("  Llegan a «Mandas» %d de %d, año medio %.1f (pide 7.º–11.º); pierden el rango después %d\n", reached, imposers,
                reach_mean, fell);
    std::printf("  Votaciones impuestas antes de bajar de «Mandas» (o hasta el final): media %.1f (pide 1–3); propuestas %.1f, perdidas %.1f por partida\n",
                stint_mean, proposals / std::max(1, imposers), lost_votes / std::max(1, imposers));
    std::printf("  Opciones sondeadas que las casas rechazarían, por rango:");
    for (std::uint8_t k = prestige_code::kListened; k < prestige_code::kRanks; ++k) {
        std::printf(" %s %.0f de %.0f (%.1f %%)%s", rank_word(k), probes_lost[k], probes[k],
                    probes[k] > 0 ? 100 * probes_lost[k] / probes[k] : 0.0, k + 1 < prestige_code::kRanks ? ";" : "\n");
    }
    std::printf("  Castros extinguidos: %d (pide 0)\n", imposer_extinct);

    // ---- R17
    std::int32_t t_rival3 = 0;
    std::int32_t t_rival2 = 0;
    std::int32_t t_rival1 = 0;
    std::int32_t t_resent1 = 0;
    std::int32_t t_resent2 = 0;
    std::vector<double> t_rival_year;
    for (std::int32_t s = 1; s <= r17; ++s) {
        const Result t = play(static_cast<std::uint64_t>(1000 + s), 3, Player::kTyrant, false);
        if (!t.ok) return 1;
        if (t.first_rival > 0) {
            ++t_rival3;
            t_rival_year.push_back(t.first_rival);
            if (t.first_rival <= 2) ++t_rival2;
            if (t.first_rival <= 1) ++t_rival1;
        }
        if (t.first_resent > 0 && t.first_resent <= 1) ++t_resent1;
        if (t.first_resent > 0 && t.first_resent <= 2) ++t_resent2;
    }
    const auto pct = [](std::int32_t a, std::int32_t b) { return b > 0 ? 100.0 * a / b : 0.0; };
    std::printf("R17 · El tirano paga pronto (P689): %d tiranos de 3 años; quien cuida y quien descuida, %d de %d años (los de R9)\n",
                r17, seeds, years);
    std::printf("  Voz rival con el tirano: en los 3 años %d (%.0f %%; pide ≥ 50 %%), en los 2 primeros %d, en el 1.º %d; año medio %.1f\n",
                t_rival3, pct(t_rival3, r17), t_rival2, t_rival1, mean(t_rival_year));
    std::printf("  Alguna casa resentida con el tirano: en los 2 primeros años %d (%.0f %%; pide ≥ 60 %%), en el 1.º %d\n", t_resent2,
                pct(t_resent2, r17), t_resent1);
    std::printf("  Voz rival en %d años: cuida %d de %d (%.0f %%; pide ≤ 10 %%), descuida %d (%.0f %%; pide ≤ 50 %%)\n", years,
                care_rival, seeds, pct(care_rival, seeds), neglect_rival, pct(neglect_rival, seeds));

    if (!check) return 0;
    bool ok = true;
    const auto verdict = [&](const char* name, bool pass) {
        std::printf("  %s: %s\n", name, pass ? "cumple" : "NO cumple");
        ok = ok && pass;
    };
    std::printf("Comprobación:\n");
    verdict("PA2 (pasivo: prestigio ≤ techo_pasivo todo el tiempo)", pa2_over == 0);
    verdict("PA3 (pasivo 5 años: nunca «Te siguen»; «casa bien» no pasa del techo de confianza)", pa3_rank == 0 && pa3_over == 0);
    verdict("MT1 (la primera meta sin hacer nada: ≤ 1 de cada 3)", mt1_met * 3 <= mt1_chosen);
    verdict("MT2 (el jugador de R9a con su meta: ≥ 60 %)", mt2_met * 10 >= mt2_chosen * 6);
    if (cc2 > 0) {
        verdict("CC2 (concordia: buena 50–80 %, tensa 15–40 %, mala ≤ 10 %)",
                cc2_closes[0] * 100 >= cc2_total * 50 && cc2_closes[0] * 100 <= cc2_total * 80 && cc2_closes[1] * 100 >= cc2_total * 15 &&
                    cc2_closes[1] * 100 <= cc2_total * 40 && cc2_closes[2] * 100 <= cc2_total * 10);
    }
    verdict("PE11 (causa 11: quien prevé +8 a +10 al año, el pasivo 0)", pe11_act >= 8 && pe11_act <= 10 && pe11_passive == 0);
    verdict("R9a (cuida: 3–5 mandatos al año con el techo 40; RS6, P1901)", care_y >= 3 && care_y <= 5);
    verdict("R9b (descuida: 0–2)", neglect_y <= 2);
    verdict("R9c («Te siguen» nunca en el 1.º año)", care_followed_y1 == 0);
    // P1399: 16 of 20 (P656, calidad 0082 §16.2), not a bare majority.
    verdict("R9d («Te siguen» del 3.º al 5.º año en 16 de 20)", care_followed_ok * 5 >= seeds * 4);
    verdict("R9e (cuida e impone: «Mandas» en la mayoría, año 7–11, 1–3 impuestas, 0 extinguidos)",
            reached * 2 > imposers && reach_mean >= 7 && reach_mean <= 11 && stint_mean >= 1 && stint_mean <= 3 &&
                imposer_extinct == 0);
    verdict("R11a (voz rival en más del 50 %)", rival_share > 0.5);
    verdict("R11b (ningún castro se extingue)", extinct == 0);
    verdict("R17a (tirano: voz rival en los 3 años en ≥ 50 %)", t_rival3 * 2 >= r17);
    verdict("R17b (tirano: casa resentida en los 2 primeros años en ≥ 60 %)", t_resent2 * 10 >= r17 * 6);
    verdict("R17c (cuida: voz rival en ≤ 10 %)", care_rival * 10 <= seeds);
    verdict("R17d (descuida: voz rival en ≤ 50 %)", neglect_rival * 2 <= seeds);
    return ok ? 0 : 1;
}
