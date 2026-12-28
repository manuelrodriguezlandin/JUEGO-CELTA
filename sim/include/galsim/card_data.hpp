#pragma once

// The short words of the decision cards (decision 0098, interfaz-decidir.md §4;
// ADR 0099; data in data/tarjetas.json, {"esquema": "tarjetas"}). Not part of
// the simulation: only the text game reads them (TextGame::cards), so that a
// title, a verb or a consequence changes without touching the code. Every
// phrase of the closed list `card_phrase` must be there (CARD_PHRASES of
// tools/validar_datos.py is its twin); the proposals with a card name their
// proposal of asamblea.json and give the verb and the consequence of every
// option, in its order.

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "galsim/json.hpp"

namespace galsim {

// The phrases, by fixed index (only add at the end; the ids in kCardPhraseIds).
namespace card_phrase {
enum : std::uint8_t {
    kHint,             // the line under the queue in galsim_texto
    kQueue,            // «Esperan: {lista}.»
    kQueueMore,        // «y {n} más»
    kTodo,             // «LO QUE TOCA»
    kTodoFood,         // «Comida: a los de {casa} no les llega»
    kTodoRoof,         // «Techo: {hechas} de {casas} casas, {plazo}»
    kTodoAssemblyTomorrow,
    kTodoAssemblyDay,  // «Asamblea: el {dia}»
    kTodoThings,       // «{n} cosas por decidir»
    kStops,            // «para el tiempo»
    kRuns,             // «el tiempo corre»
    kIfNot,            // «Si no decides:»
    kDefault,          // «lo que harán»
    kWhy,              // «¿Por qué?»
    kCannot,           // «no se puede»
    kGone,             // a key no longer on the queue
    kNone,             // nothing to decide
    kLeft,             // the default chosen: as they would do without you
    kSitesTitle,
    kSitesSituation,
    kSitesDispute,     // «{N} quieren {sitio} y solo cabe una.»
    kSitesHouses,
    kSitesFree,
    kSitesBegun,
    kSitesLet,
    kSitesLetThen,
    kSitesMe,
    kSitesMeThen,
    kSitesIfNot,
    kSiteTitle,        // «La cabaña de {casa}»
    kSiteSituation,    // «Prefieren {sitio}.»
    kSiteDispute,      // «Lo quieren {n} casas.»
    kSiteDisplaces,    // «Allí tiene empezada la suya la casa de {casa}.»
    kSitePeople,       // «{n} en casa»
    kSiteChildren,     // «{n} criaturas»
    kSiteChild,        // «una criatura»
    kSiteLet,
    kSiteLetThen,
    kSiteIfNot,
    kSiteFlat,         // the buttons of a site, by its name (Uxía, point 4)
    kSiteShelter,
    kSiteWater,
    kSiteStone,
    kSiteNumber,       // «El sitio {n}»
    kSiteOld,
    kGoalTitle,
    kGoalSituation,    // «Cumplida: +{prestigio} de prestigio y +{confianza} de confianza en cada casa.»
    kGoalUntil,        // «hasta el {dia}»
    kGoalLater,
    kGoalLaterThen,
    kGoalIfNot,        // «sin meta este año; puedes elegirla hasta el {dia}.»
    kGoalRoof,         // the verbs of the seven goals, in goal_code order
    kGoalHarvest,
    kGoalWood,
    kGoalPeace,
    kGoalBadYear,
    kGoalHerd,
    kGoalKnow,
    kProposalVoters,   // «votan {n} casas»
    kProposalTomorrow, // «asamblea mañana»
    kProposalFull,     // «ya llevas {n} propuestas»
    kOption,           // a number that is not an option: «Elige del 1 al {n}.»
    kCount
};
}  // namespace card_phrase

inline constexpr std::array<std::string_view, card_phrase::kCount> kCardPhraseIds = {
    "pista",           "cola",              "cola_mas",         "toca",             "toca_comida",
    "toca_techo",      "toca_asamblea_manana", "toca_asamblea_dia", "toca_cosas",    "para",
    "corre",           "si_no",             "haran",            "porque",           "no_se_puede",
    "ya_no",           "nada",              "dejado",           "sitios_titulo",    "sitios_situacion",
    "sitios_disputa",  "sitios_casas",      "sitios_libres",    "sitios_empezadas", "sitios_dejar",
    "sitios_dejar_que", "sitios_yo",        "sitios_yo_que",    "sitios_si_no",     "sitio_titulo",
    "sitio_situacion", "sitio_disputa",     "sitio_desplaza",   "sitio_gente",      "sitio_criaturas",
    "sitio_criatura",  "sitio_dejar",       "sitio_dejar_que",  "sitio_si_no",      "sitio_llano",
    "sitio_abrigo",    "sitio_agua",        "sitio_piedra",     "sitio_numero",     "sitio_vieja",
    "meta_titulo",     "meta_situacion",    "meta_plazo",       "meta_tarde",       "meta_tarde_que",
    "meta_si_no",      "meta_techo",        "meta_siega",       "meta_lena",        "meta_paz",
    "meta_ano_malo",   "meta_ganado",       "meta_saber",       "propuesta_casas",  "propuesta_manana",
    "propuesta_llenas", "opcion"};

struct CardProposalOption {
    std::string id;    // the option's id in asamblea.json («a», «b1»)
    std::string verb;  // ≤ 3 words
    std::string then;  // ≤ 8 words
};

struct CardProposal {
    std::string proposal;  // its id in asamblea.json («techo»)
    std::string title;
    std::string situation;
    std::string if_not;
    std::vector<CardProposalOption> options;  // every option of the proposal, in its order
};

struct CardData {
    std::array<std::string, card_phrase::kCount> phrases;
    std::vector<CardProposal> proposals;

    const std::string& phrase(std::uint8_t id) const noexcept { return phrases[id]; }
    const CardProposal* proposal(std::string_view id) const noexcept;
};

struct CardDataLoadResult {
    std::optional<CardData> data;
    std::string error;
    explicit operator bool() const noexcept { return data.has_value(); }
};

// Mirrors tools/validar_datos.py: unique ids; every phrase of kCardPhraseIds
// once («tipo»: «frase», a non-empty «texto»); «propuesta» records with a
// non-empty «propuesta», «titulo», «situacion» and «si_no» and 1–6 «opciones»
// (unique «id», non-empty «verbo» and «consecuencia»). Whether a proposal and
// its options exist in asamblea.json is checked by the text when it loads both
// (and by the validator).
CardDataLoadResult card_data_from_json(const json::Value& document);

// Reads `path` (normally data_dir + "/tarjetas.json").
CardDataLoadResult load_card_data(const std::string& path);

}  // namespace galsim
