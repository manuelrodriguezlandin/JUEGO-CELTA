// Criteria of the assembly (ADR 0028 and 0030; Roi's P89 and P97,
// asamblea-datos.md §5 and §10.1, un-ano-en-castrolandin.md §6): plays the first
// year of the founding for many seeds with typical players and prints how often
// proposals pass, what insisting does to trust, how varied the outcome of each
// option is and how many houses women head (ADR 0012 §3). Exit code 1 with
// --comprobar if a criterion fails; the variety by option is reported as
// pending until the food system exists (it gives the houses their differences,
// §10.1) and does not fail the check. Doubles are only for the report: the
// simulation itself is untouched.
//
//   galsim_assembly_criteria [--semillas 100] [--desde 1000] [--datos data] [--comprobar]

#include <cstdint>
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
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

// The count the player sees (P503): a vote that passes, or passes reduced,
// with more weight against than for goes against it. `pulled`: counting the
// undecided the player's voice pulls, as the rule does; otherwise the bare count.
bool goes_against_count(const AssemblySystem& assembly, const AssemblyDecision& d, bool pulled) {
    if (d.outcome != assembly_outcome::kPassed && d.outcome != assembly_outcome::kReduced) return false;
    const AssemblyParams& p = assembly.data().params;
    Fixed for_weight;
    Fixed against_weight;
    Fixed undecided;
    Fixed undecided_trust;
    for (const HouseVote& v : d.votes) {
        if (v.posture > p.neutral_band) {
            for_weight += v.weight;
        } else if (v.posture < -p.neutral_band) {
            against_weight += v.weight;
        } else {
            undecided += v.weight;
            undecided_trust += v.weight * Fixed::ratio(v.trust, 100);
        }
    }
    if (pulled && undecided > Fixed::zero()) {
        Fixed pull = undecided_trust / undecided * p.undecided_pull;
        if (d.insisted) pull = pull * p.insist_voice;
        for_weight += undecided * std::min(pull, Fixed::one());
    }
    return against_weight >= for_weight && against_weight > Fixed::zero();
}

}  // namespace

int main(int argc, char** argv) {
    std::int64_t seeds = 100;
    std::int64_t first_seed = 1000;  // first seed (--desde): another batch to check a measure
    std::string data_dir = GALSIM_DATA_DIR;
    bool check = false;
    for (int i = 1; i < argc; ++i) {
        const std::string_view arg = argv[i];
        if (arg == "--desde" && i + 1 < argc) {
            first_seed = std::strtoll(argv[++i], nullptr, 10);
            continue;
        }
        if (arg == "--semillas" && i + 1 < argc) {
            seeds = std::strtoll(argv[++i], nullptr, 10);
        } else if (arg == "--datos" && i + 1 < argc) {
            data_dir = argv[++i];
        } else if (arg == "--comprobar") {
            check = true;
        } else {
            std::fprintf(stderr, "uso: galsim_assembly_criteria [--semillas N] [--desde N] [--datos DIR] [--comprobar]\n");
            return 2;
        }
    }
    if (seeds < 1) seeds = 1;
    if (first_seed < 0) first_seed = 0;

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
    std::map<std::string, Tally> by_option;  // the same, per "proposal option"
    std::int64_t houses_seen = 0;            // houses at the four assemblies of every seed
    std::int64_t headed_by_women = 0;
    Tally every_insisted;    // the same, insisting (trust not yet lowered by other proposals)
    std::int64_t against_majority = 0;  // passed or reduced with more weight against than for (P503)
    std::int64_t counted = 0;
    std::int64_t against_bare = 0;  // the same without the undecided the voice pulls (information)
    std::int64_t insisted_with_loss = 0;  // insisted votes where at least one house loses trust (P539)
    Tally typed[4];          // the typical players
    Tally insisting;         // three proposals per assembly, always insisting
    std::int64_t below_little = 0;
    double mean_trust_sum = 0.0;
    double mean_trust_start = 0.0;

    for (std::int64_t s = 0; s < seeds; ++s) {
        const std::uint64_t seed = static_cast<std::uint64_t>(first_seed + s);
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
                for (const AssemblyHouse& h : assembly->houses(world, day)) {
                    ++houses_seen;
                    headed_by_women += world.people().all()[h.head - 1].sex == Sex::Female ? 1 : 0;
                }
                for (const Proposal& p : assembly->data().proposals) {
                    // The 114 is the mountain's (M1b, ADR 0075): without the mountain it is not voted;
                    // galsim_monte_criteria measures it (MV9b).
                    if (!p.in_season(season) || p.kind == order_kind::kBurnShared) continue;
                    for (const ProposalOption& o : p.options) {
                        if (o.is_default) continue;
                        const AssemblyProbe probe = assembly->probe(world, request_for(*assembly, p, o, day, neighbour, false));
                        ++every_option.outcomes[probe.decision.outcome];
                        ++by_option[p.id + " " + o.id].outcomes[probe.decision.outcome];
                        const AssemblyProbe insisted =
                            assembly->probe(world, request_for(*assembly, p, o, day, neighbour, true));
                        ++every_insisted.outcomes[insisted.decision.outcome];
                        insisted_with_loss += std::any_of(insisted.decision.votes.begin(), insisted.decision.votes.end(),
                                                          [](const HouseVote& v) { return v.trust_lost > 0; })
                                                  ? 1
                                                  : 0;
                        against_majority += goes_against_count(*assembly, probe.decision, true) ? 1 : 0;
                        against_majority += goes_against_count(*assembly, insisted.decision, true) ? 1 : 0;
                        against_bare += goes_against_count(*assembly, probe.decision, false) ? 1 : 0;
                        against_bare += goes_against_count(*assembly, insisted.decision, false) ? 1 : 0;
                        ++counted;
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
    std::printf("Asamblea · %lld semillas (%lld-%lld), primer año de la fundación, con la comida real (ADR 0031)\n",
                static_cast<long long>(seeds), static_cast<long long>(first_seed),
                static_cast<long long>(first_seed + seeds - 1));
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
    const double with_loss = counted > 0 ? 100.0 * static_cast<double>(insisted_with_loss) / static_cast<double>(counted) : 0.0;
    std::printf("  Insistiendo una: al menos una casa pierde confianza en el %.1f %% de las votaciones\n", with_loss);

    // Variety by option (P97): options whose outcome is the same in 90 % or
    // more of the seeds.
    std::int64_t fixed_options = 0;
    std::printf("  Por opción (sale · con rebaja · se aplaza · no sale), sin insistir:\n");
    for (const auto& [option, tally] : by_option) {
        bool fixed = false;
        for (std::uint8_t o = assembly_outcome::kPassed; o <= assembly_outcome::kDeclined; ++o) {
            fixed = fixed || tally.percent(o) >= 90.0;
        }
        fixed_options += fixed ? 1 : 0;
        std::printf("    %-22s %5.1f · %5.1f · %5.1f · %5.1f %s\n", option.c_str(), tally.percent(assembly_outcome::kPassed),
                    tally.percent(assembly_outcome::kReduced), tally.percent(assembly_outcome::kPostponed),
                    tally.percent(assembly_outcome::kDeclined), fixed ? " (fija)" : "");
    }
    const double women = houses_seen > 0 ? 100.0 * static_cast<double>(headed_by_women) / static_cast<double>(houses_seen) : 0.0;
    std::printf("  Casas encabezadas por mujeres: %.1f %% (%lld de %lld casas en las cuatro asambleas)\n", women,
                static_cast<long long>(headed_by_women), static_cast<long long>(houses_seen));

    const double somehow = sale + every_option.percent(assembly_outcome::kReduced);
    const double not_out = every_option.percent(assembly_outcome::kPostponed) + every_option.percent(assembly_outcome::kDeclined);
    const double declined = every_option.percent(assembly_outcome::kDeclined);
    std::printf("  Votaciones comprobadas contra el recuento: %lld (cada opción, sin insistir e insistiendo); salen con"
                " tanto peso en contra como a favor sin contar las indecisas que arrastra tu voz: %lld\n",
                static_cast<long long>(2 * counted), static_cast<long long>(against_bare));
    const auto options = static_cast<std::int64_t>(by_option.size());
    struct Criterion {
        std::string text;
        bool ok;
        double value;
        const char* unit;
    };
    const std::vector<Criterion> criteria = {
        {"«sale tal cual» entre el 40 y el 65 %", sale >= 40.0 && sale <= 65.0, sale, "%"},
        {"«sale de alguna forma» (tal cual o con rebaja) entre el 70 y el 92 %", somehow >= 70.0 && somehow <= 92.0, somehow, "%"},
        {"«se aplaza o no sale» entre el 8 y el 30 %", not_out >= 8.0 && not_out <= 30.0, not_out, "%"},
        {"«no sale» entre el 3 y el 15 % (P503)", declined >= 3.0 && declined <= 15.0, declined, "%"},
        {"ninguna votación sale, ni a medias, con tanto peso en contra como a favor, contando las indecisas que arrastra tu voz (P503)", against_majority == 0,
         static_cast<double>(against_majority), "votaciones"},
        {"insistir siempre deja la confianza por debajo de «poco» en el 80 % o más", low_trust >= 80.0, low_trust, "%"},
        {"insistir una vez cuesta confianza a alguna casa en el 80 % de las votaciones o más (P539)", with_loss >= 80.0, with_loss, "%"},
        {"casas encabezadas por mujeres entre el 10 y el 30 % (0012 §3)", women >= 10.0 && women <= 30.0, women, "%"},
    };
    bool all_ok = true;
    for (const Criterion& c : criteria) {
        std::printf("Criterio %s: %s (%.1f %s)\n", c.text.c_str(), c.ok ? "cumple" : "NO cumple", c.value, c.unit);
        all_ok = all_ok && c.ok;
    }
    // P111: with the real food, at most half of the options fixed closes the
    // stage (and counts in --comprobar); the goal of P97 stays at one in three.
    const bool variety_ok = fixed_options * 2 <= options;
    const bool variety_goal = fixed_options * 3 <= options;
    std::printf("Criterio «como mucho la mitad de las opciones con el mismo resultado en el 90 %% de las semillas» "
                "(P111; objetivo de P97: 1 de cada 3): %s (%lld de %lld; objetivo %s)\n",
                variety_ok ? "cumple" : "NO cumple", static_cast<long long>(fixed_options),
                static_cast<long long>(options), variety_goal ? "cumplido" : "aún no");
    all_ok = all_ok && variety_ok;
    return check && !all_ok ? 1 : 0;
}
