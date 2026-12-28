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
    kHint,
    kQueue,
    kQueueMore,
    kTodo,
    kTodoFood,
    kTodoRoof,
    kTodoAssemblyTomorrow,
    kTodoAssemblyDay,
    kTodoThings,
    kStops,
    kRuns,
    kIfNot,
    kDefault,
    kWhy,
    kCannot,
    kGone,
    kNone,
    kLeft,
    kSitesTitle,
    kSitesSituation,
    kSitesDispute,
    kSitesNoDispute,
    kSitesFree,
    kSitesBegun,
    kSitesLet,
    kSitesLetThen,
    kSitesMe,
    kSitesMeThen,
    kSitesIfNot,
    kSiteTitle,
    kSiteSituation,
    kSiteSituationOne,
    kSiteWanted,
    kSiteWantedOne,
    kSiteDisplaces,
    kSitePeople,
    kSiteChildren,
    kSiteChild,
    kSiteLet,
    kSiteLetThen,
    kSiteIfNot,
    kSiteFlat,
    kSiteShelter,
    kSiteWater,
    kSiteStone,
    kSiteNumber,
    kSiteOld,
    kGoalTitle,
    kGoalSituation,
    kGoalSituationShort,
    kGoalPrestige,
    kGoalTrust,
    kGoalLater,
    kGoalLaterThen,
    kGoalIfNot,
    kGoalRoof,
    kGoalHarvest,
    kGoalWood,
    kGoalPeace,
    kGoalBadYear,
    kGoalHerd,
    kGoalKnow,
    kGoalRoofThen,
    kGoalHarvestThen,
    kGoalWoodThen,
    kGoalPeaceThen,
    kGoalBadYearThen,
    kGoalHerdThen,
    kGoalKnowThen,
    kAssemblyTitle,
    kAssemblySituation,
    kAssemblyProposals,
    kAssemblyConcord,
    kAssemblySee,
    kAssemblySeeThen,
    kAssemblyNone,
    kAssemblyNoneThen,
    kAssemblyIfNot,
    kProposalFull,
    kOption,
    kCount
};
}  // namespace card_phrase

inline constexpr std::array<std::string_view, card_phrase::kCount> kCardPhraseIds = {
    "pista",
    "cola",
    "cola_mas",
    "toca",
    "toca_comida",
    "toca_techo",
    "toca_asamblea_manana",
    "toca_asamblea_dia",
    "toca_cosas",
    "para",
    "corre",
    "si_no",
    "haran",
    "porque",
    "no_se_puede",
    "ya_no",
    "nada",
    "dejado",
    "sitios_titulo",
    "sitios_situacion",
    "sitios_disputa",
    "sitios_sin_disputa",
    "sitios_libres",
    "sitios_empezadas",
    "sitios_dejar",
    "sitios_dejar_que",
    "sitios_yo",
    "sitios_yo_que",
    "sitios_si_no",
    "sitio_titulo",
    "sitio_situacion",
    "sitio_situacion_uno",
    "sitio_disputa",
    "sitio_disputa_una",
    "sitio_desplaza",
    "sitio_gente",
    "sitio_criaturas",
    "sitio_criatura",
    "sitio_dejar",
    "sitio_dejar_que",
    "sitio_si_no",
    "sitio_llano",
    "sitio_abrigo",
    "sitio_agua",
    "sitio_piedra",
    "sitio_numero",
    "sitio_vieja",
    "meta_titulo",
    "meta_situacion",
    "meta_situacion_corta",
    "meta_prestigio",
    "meta_confianza",
    "meta_tarde",
    "meta_tarde_que",
    "meta_si_no",
    "meta_techo",
    "meta_siega",
    "meta_lena",
    "meta_paz",
    "meta_ano_malo",
    "meta_ganado",
    "meta_saber",
    "meta_techo_que",
    "meta_siega_que",
    "meta_lena_que",
    "meta_paz_que",
    "meta_ano_malo_que",
    "meta_ganado_que",
    "meta_saber_que",
    "asamblea_titulo",
    "asamblea_situacion",
    "asamblea_propuestas",
    "asamblea_concordia",
    "asamblea_ver",
    "asamblea_ver_que",
    "asamblea_nada",
    "asamblea_nada_que",
    "asamblea_si_no",
    "propuesta_llenas",
    "opcion",
};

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
