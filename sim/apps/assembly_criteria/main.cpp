// Criteria of the assembly (ADR 0028; Roi's P89, asamblea-datos.md §5 and
// un-ano-en-castrolandin.md §6): plays the first year of the founding for many
// seeds with typical players and prints how often proposals pass and what
// insisting does to trust. Exit code 1 with --comprobar if a criterion fails.
// Doubles are only for the report: the simulation itself is untouched.
//
//   galsim_assembly_criteria [--semillas 100] [--datos data] [--comprobar]

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "galsim/assembly.hpp"
#include "galsim/calendar.hpp"
#include "galsim/random.hpp"
#include "galsim/scenario.hpp"

namespace {

using namespace galsim;

struct Tally {
    std::int64_t outcomes[5] = {};  // by assembly_outcome
    std::int64_t total() const { return outcomes[1] + outcomes[2] + outcomes[3] + outcomes[4]; }
    double percent(std::uint8_t outcome) const {
        return total() > 0 ? 100.0 * static_cast<double>(outcomes[outcome]) / static_cast<double>(total()) : 0.0;
    }
    void print(const char* label) const {
        std::printf("  %-34s sale %5.1f %% · con rebaja %5.1f %% · se aplaza %5.1f %% · no sale %5.1f %%  (%lld)\n", label,
                    percent(assembly_outcome::kPassed), percent(assembly_outcome::kReduced),
                    percent(assembly_outcome::kPostponed), percent(assembly_outcome::kDeclined),
                    static_cast<long long>(total()));
    }
};

// A proposal of a scripted player: (proposal id, option id) at the assembly of a season.
struct Pick {
    Season season;
    const char* proposal;
    const char* option;
};

struct Player {
    const char* name;
    std::vector<Pick> picks;
};

World restore(const std::vector<std::byte>& save, const WorldConfig& config, const std::string& data_dir,
              AssemblySystem*& assembly) {
    World world(config);
    const CastroSetup setup = setup_castro(world, 0, data_dir);
    if (!setup || !world.load(std::span<const std::byte>(save))) {
        std::fprintf(stderr, "cannot restore the founding: %s\n", setup.error.c_str());
        std::exit(2);
    }
    assembly = setup.assembly;
    return world;
}

Season season_of_day(const World& world, std::int64_t day) {
    return season_of(date_from_days(world.config().start_year, day).day_of_year);
}

OrderRequest request_for(const AssemblySystem& assembly, const Proposal& p, const ProposalOption& o,
                         std::int64_t day, SettlementId neighbour, bool insist) {
    OrderRequest r;
    r.day = day;
    r.kind = p.kind;
    r.target = assembly.player_settlement();
    for (std::size_t i = 0; i < p.params.size(); ++i) r.params[i] = p.params[i].neighbour ? neighbour : o.params[i];
    r.params[3] = insist ? 1 : 0;
    return r;
}

}  // namespace

int main(int argc, char** argv) {
    std::int64_t seeds = 100;
    std::string data_dir = GALSIM_DATA_DIR;
    bool check = false;
    for (int i = 1; i < argc; ++i) {
        const std::string_view arg = argv[i];
        if (arg == "--semillas" && i + 1 < argc) {
            seeds = std::strtoll(argv[++i], nullptr, 10);
        } else if (arg == "--datos" && i + 1 < argc) {
            data_dir = argv[++i];
        } else if (arg == "--comprobar") {
            check = true;
        } else {
            std::fprintf(stderr, "uso: galsim_assembly_criteria [--semillas N] [--datos DIR] [--comprobar]\n");
            return 2;
        }
    }
    if (seeds < 1) seeds = 1;

    // Typical players of un-ano-en-castrolandin.md §6, without insisting.
    const std::vector<Player> players = {
        {"prudente", {{Season::Spring, "racion", "b"}, {Season::Summer, "guardar", "c"},
                      {Season::Autumn, "bellota", "b"}, {Season::Winter, "obra", "b1"}, {Season::Winter, "racion", "b"}}},
        {"atrevido", {{Season::Spring, "siembra_primavera", "b"}, {Season::Autumn, "siembra_invierno", "c"},
                      {Season::Winter, "obra", "a2"}, {Season::Winter, "roturar", "a"}}},
        {"trabajador", {{Season::Spring, "techo", "b"}, {Season::Summer, "esfuerzo_siega", "a"},
                        {Season::Winter, "obra", "a2"}}},
        {"festivo", {{Season::Autumn, "ganado_invierno", "c"}, {Season::Winter, "banquete", "a"}}},
    };

    Tally every_option;      // every option, first proposal of its assembly, no insisting
    Tally every_insisted;    // the same, insisting (trust not yet lowered by other proposals)
    Tally typed[4];          // the typical players
    Tally insisting;         // three proposals per assembly, always insisting
    std::int64_t below_little = 0;
    double mean_trust_sum = 0.0;
    double mean_trust_start = 0.0;

    for (std::int64_t s = 0; s < seeds; ++s) {
        const std::uint64_t seed = 1000 + static_cast<std::uint64_t>(s);
        FoundingSetup founding = create_founding(seed, from_bce(300), data_dir);
        if (!founding) {
            std::fprintf(stderr, "founding failed: %s\n", founding.error.c_str());
            return 2;
        }
        const std::vector<std::byte> start = founding.world->save();
        const WorldConfig config = founding.world->config();
        const SettlementId neighbour = founding.mother;

        // (1) Every option at the four assemblies, as the first proposal.
        {
            AssemblySystem* assembly = nullptr;
            World world = restore(start, config, data_dir, assembly);
            for (int a = 0; a < 4; ++a) {
                const std::int64_t day = assembly->next_assembly_day(world, world.days_elapsed());
                world.step_days(day - 1 - world.days_elapsed());
                const Season season = season_of_day(world, day);
                for (const Proposal& p : assembly->data().proposals) {
                    if (!p.in_season(season)) continue;
                    for (const ProposalOption& o : p.options) {
                        if (o.is_default) continue;
                        const AssemblyProbe probe = assembly->probe(world, request_for(*assembly, p, o, day, neighbour, false));
                        ++every_option.outcomes[probe.decision.outcome];
                        const AssemblyProbe insisted =
                            assembly->probe(world, request_for(*assembly, p, o, day, neighbour, true));
                        ++every_insisted.outcomes[insisted.decision.outcome];
                    }
                }
                world.step_days(1);
            }
        }
        // (2) The typical players.
        for (std::size_t t = 0; t < players.size(); ++t) {
            AssemblySystem* assembly = nullptr;
            World world = restore(start, config, data_dir, assembly);
            for (int a = 0; a < 4; ++a) {
                const std::int64_t day = assembly->next_assembly_day(world, world.days_elapsed());
                world.step_days(day - 1 - world.days_elapsed());
                for (const Pick& pick : players[t].picks) {
                    if (pick.season != season_of_day(world, day)) continue;
                    const Proposal* p = assembly->data().find(std::string_view(pick.proposal));
                    for (const ProposalOption& o : p->options) {
                        if (o.id == pick.option) {
                            (void)world.submit_order(request_for(*assembly, *p, o, day, neighbour, false));
                        }
                    }
                }
                world.step_days(1);
            }
            for (const AssemblyDecision& d : assembly->decisions()) ++typed[t].outcomes[d.outcome];
        }
        // (3) Insisting always: three proposals per assembly (the first three
        // of the season, a random option of each), twelve in the year.
        {
            AssemblySystem* assembly = nullptr;
            World world = restore(start, config, data_dir, assembly);
            Rng rng(seed * 7919U + 17U);  // the tool's own choices, not the world's
            for (int a = 0; a < 4; ++a) {
                const std::int64_t day = assembly->next_assembly_day(world, world.days_elapsed());
                world.step_days(day - 1 - world.days_elapsed());
                int sent = 0;
                for (const Proposal& p : assembly->data().proposals) {
                    if (!p.in_season(season_of_day(world, day)) || sent == 3) continue;
                    std::vector<const ProposalOption*> options;
                    for (const ProposalOption& o : p.options) {
                        if (!o.is_default) options.push_back(&o);
                    }
                    const auto pick = static_cast<std::size_t>(rng.uniform_int(0, static_cast<std::int64_t>(options.size()) - 1));
                    (void)world.submit_order(request_for(*assembly, p, *options[pick], day, neighbour, true));
                    ++sent;
                }
                world.step_days(1);
            }
            for (const AssemblyDecision& d : assembly->decisions()) ++insisting.outcomes[d.outcome];
            const std::span<const AssemblyDecision> decisions = assembly->decisions();
            if (!decisions.empty()) {
                const AssemblyDecision& first = decisions.front();
                const AssemblyDecision& last = decisions.back();
                double before = 0.0;
                double after = 0.0;
                for (const HouseVote& v : first.votes) before += v.trust;
                for (const HouseVote& v : last.votes) after += v.trust - v.trust_lost;
                const double houses_first = static_cast<double>(first.votes.size());
                const double houses_last = static_cast<double>(last.votes.size());
                mean_trust_start += houses_first > 0 ? before / houses_first : 0.0;
                const double mean = houses_last > 0 ? after / houses_last : 0.0;
                mean_trust_sum += mean;
                if (mean < static_cast<double>(assembly->data().params.trust_little)) ++below_little;
            }
        }
    }

    const double n = static_cast<double>(seeds);
    const double sale = every_option.percent(assembly_outcome::kPassed);
    const double low_trust = 100.0 * static_cast<double>(below_little) / n;
    std::printf("Asamblea · %lld semillas (1000-%lld), primer año de la fundación, sin comida (P91)\n",
                static_cast<long long>(seeds), static_cast<long long>(1000 + seeds - 1));
    every_option.print("Todas las opciones, sin insistir");
    every_insisted.print("Todas las opciones, insistiendo una");
    for (std::size_t t = 0; t < players.size(); ++t) {
        const std::string label = std::string("Jugador ") + players[t].name + ", sin insistir";
        typed[t].print(label.c_str());
    }
    insisting.print("Insistiendo siempre (12 al año)");
    std::printf("  Confianza media de las casas: %.1f al empezar y %.1f tras 12 propuestas insistidas\n",
                mean_trust_start / n, mean_trust_sum / n);
    std::printf("  Partidas con la confianza media por debajo de «poco» al acabar el año: %.1f %%\n", low_trust);

    const bool sale_ok = sale >= 50.0 && sale <= 85.0;
    const bool insist_ok = low_trust >= 80.0;
    std::printf("Criterio «sale sin insistir entre el 50 y el 85 %%»: %s (%.1f %%)\n", sale_ok ? "cumple" : "NO cumple",
                sale);
    std::printf("Criterio «insistir siempre deja la confianza por debajo de poco en el 80 %% o más»: %s (%.1f %%)\n",
                insist_ok ? "cumple" : "NO cumple", low_trust);
    return check && !(sale_ok && insist_ok) ? 1 : 0;
}
