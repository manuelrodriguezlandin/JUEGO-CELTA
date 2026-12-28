#include "galsim/assembly.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdlib>
#include <iterator>
#include <optional>
#include <span>
#include <utility>

#include "galsim/arrivals.hpp"
#include "galsim/construction.hpp"
#include "galsim/calendar.hpp"
#include "galsim/demography.hpp"
#include "galsim/event_kinds.hpp"
#include "galsim/food.hpp"
#include "galsim/kinship.hpp"
#include "galsim/mountain.hpp"
#include "galsim/neighbours.hpp"
#include "galsim/prestige.hpp"
#include "galsim/weddings.hpp"

namespace galsim {

using namespace assembly_code;

namespace {

AssemblyLoadResult fail(std::string message) {
    AssemblyLoadResult result;
    result.error = std::move(message);
    return result;
}

std::string text_of(const json::Value* value) {
    if (value == nullptr) return {};
    const auto text = value->as_string();
    return text ? std::string(*text) : std::string();
}

// ---------------------------------------------------------------- parameters

struct ParameterSlot {
    std::string_view id;
    std::string_view unit;
    Fixed AssemblyParams::*fixed;         // one of the two is set
    std::int32_t AssemblyParams::*integer;
    Fixed lo;
    Fixed hi;
};

constexpr ParameterSlot fixed_slot(std::string_view id, std::string_view unit, Fixed AssemblyParams::*field,
                                   Fixed lo, Fixed hi) {
    return {id, unit, field, nullptr, lo, hi};
}
constexpr ParameterSlot int_slot(std::string_view id, std::string_view unit, std::int32_t AssemblyParams::*field,
                                 std::int32_t lo, std::int32_t hi) {
    return {id, unit, nullptr, field, Fixed::from_int(lo), Fixed::from_int(hi)};
}

// Twin of ASSEMBLY_PARAMETERS in tools/validar_datos.py (same ids, units and
// ranges): a new parameter goes in both places.
constexpr ParameterSlot kParameters[] = {
    int_slot("propuestas_por_asamblea", "propuestas", &AssemblyParams::proposals_per_assembly, 1, 13),
    fixed_slot("peso_base", "peso", &AssemblyParams::base_weight, Fixed::lit(0.0), Fixed::lit(10.0)),
    fixed_slot("peso_edad", "peso", &AssemblyParams::age_weight, Fixed::lit(0.0), Fixed::lit(10.0)),
    int_slot("edad_peso_edad", "anios", &AssemblyParams::age_weight_age, 16, 100),
    fixed_slot("peso_prestigio_maximo", "peso", &AssemblyParams::prestige_max, Fixed::lit(0.0), Fixed::lit(10.0)),
    fixed_slot("prestigio_inicial", "peso", &AssemblyParams::prestige_initial, Fixed::lit(0.0), Fixed::lit(10.0)),
    fixed_slot("peso_por_casa_pariente", "peso", &AssemblyParams::weight_per_kin_house, Fixed::lit(0.0),
               Fixed::lit(10.0)),
    int_slot("parentesco_casa_pariente", "generaciones", &AssemblyParams::kin_generations, 1, 8),
    fixed_slot("peso_parientes_maximo", "peso", &AssemblyParams::kin_weight_max, Fixed::lit(0.0), Fixed::lit(10.0)),
    fixed_slot("peso_maximo", "peso", &AssemblyParams::max_weight, Fixed::lit(0.0), Fixed::lit(100.0)),
    int_slot("edad_minima_cabeza", "anios", &AssemblyParams::min_head_age, 12, 100),
    fixed_slot("voz_fraccion", "proporcion", &AssemblyParams::voice_share, Fixed::lit(0.0), Fixed::lit(1.0)),
    fixed_slot("umbral_sale", "proporcion", &AssemblyParams::pass_threshold, Fixed::lit(0.0), Fixed::lit(1.0)),
    fixed_slot("banda_neutral", "postura", &AssemblyParams::neutral_band, Fixed::lit(0.0), Fixed::lit(0.99)),
    fixed_slot("insistir_voz", "factor", &AssemblyParams::insist_voice, Fixed::lit(1.0), Fixed::lit(10.0)),
    fixed_slot("mayoria", "proporcion", &AssemblyParams::majority, Fixed::lit(0.0), Fixed::lit(1.0)),
    fixed_slot("arrastre_indecisas", "factor", &AssemblyParams::undecided_pull, Fixed::lit(0.0), Fixed::lit(10.0)),
    int_slot("insistir_coste_minimo", "confianza", &AssemblyParams::insist_cost_min, 0, 100),
    int_slot("insistir_coste_maximo", "confianza", &AssemblyParams::insist_cost_max, 0, 100),
    int_slot("confianza_inicial_minima", "confianza", &AssemblyParams::trust_initial_min, 0, 100),
    int_slot("confianza_inicial_maxima", "confianza", &AssemblyParams::trust_initial_max, 0, 100),
    int_slot("confianza_mucho", "confianza", &AssemblyParams::trust_much, 0, 100),
    int_slot("confianza_bastante", "confianza", &AssemblyParams::trust_enough, 0, 100),
    int_slot("confianza_poco", "confianza", &AssemblyParams::trust_little, 0, 100),
    int_slot("confianza_acierto", "confianza", &AssemblyParams::trust_success, 0, 100),
    int_slot("confianza_error", "confianza", &AssemblyParams::trust_failure, -100, 0),
    fixed_slot("peso_razon_necesidad", "factor", &AssemblyParams::weight_need, Fixed::lit(0.0), Fixed::lit(10.0)),
    fixed_slot("peso_razon_esfuerzo", "factor", &AssemblyParams::weight_effort, Fixed::lit(0.0), Fixed::lit(10.0)),
    fixed_slot("peso_razon_riesgo", "factor", &AssemblyParams::weight_risk, Fixed::lit(0.0), Fixed::lit(10.0)),
    fixed_slot("peso_razon_solidaridad", "factor", &AssemblyParams::weight_solidarity, Fixed::lit(0.0),
               Fixed::lit(10.0)),
    fixed_slot("peso_razon_confianza", "factor", &AssemblyParams::weight_trust, Fixed::lit(0.0), Fixed::lit(10.0)),
    fixed_slot("inercia", "postura", &AssemblyParams::inertia, Fixed::lit(0.0), Fixed::lit(1.0)),
    fixed_slot("esfuerzo_base", "factor", &AssemblyParams::effort_base, Fixed::lit(0.0), Fixed::lit(10.0)),
    fixed_slot("peso_aporte", "factor", &AssemblyParams::weight_share, Fixed::lit(0.0), Fixed::lit(10.0)),
    fixed_slot("cumplir_a_favor", "probabilidad", &AssemblyParams::comply_in_favour, Fixed::lit(0.0),
               Fixed::lit(1.0)),
    fixed_slot("cumplir_pendiente_postura", "factor", &AssemblyParams::comply_slope, Fixed::lit(0.0),
               Fixed::lit(10.0)),
    fixed_slot("cumplir_confianza", "factor", &AssemblyParams::comply_trust, Fixed::lit(0.0), Fixed::lit(10.0)),
    fixed_slot("cumplir_minimo", "probabilidad", &AssemblyParams::comply_min, Fixed::lit(0.0), Fixed::lit(1.0)),
    fixed_slot("cumplir_maximo", "probabilidad", &AssemblyParams::comply_max, Fixed::lit(0.0), Fixed::lit(1.0)),
    fixed_slot("brazos_fuerza_minima", "proporcion", &AssemblyParams::arms_min_strength, Fixed::lit(0.0),
               Fixed::lit(1.0)),
    fixed_slot("pocos_brazos_umbral", "personas_por_brazo", &AssemblyParams::few_arms_threshold, Fixed::lit(0.0),
               Fixed::lit(100.0)),
    fixed_slot("pocos_brazos_escala", "personas_por_brazo", &AssemblyParams::few_arms_scale, Fixed::lit(0.01),
               Fixed::lit(100.0)),
    int_slot("ninos_edad", "anios", &AssemblyParams::children_age, 1, 18),
    fixed_slot("ninos_factor", "factor", &AssemblyParams::children_factor, Fixed::lit(0.0), Fixed::lit(100.0)),
    fixed_slot("sustituto_sin_techo", "indicador", &AssemblyParams::substitute_roofless, Fixed::lit(0.0),
               Fixed::lit(1.0)),
    fixed_slot("sustituto_poca_comida", "indicador", &AssemblyParams::substitute_low_food, Fixed::lit(0.0),
               Fixed::lit(1.0)),
    fixed_slot("sustituto_ganado", "indicador", &AssemblyParams::substitute_livestock, Fixed::lit(0.0),
               Fixed::lit(1.0)),
    fixed_slot("poca_comida_semanas", "semanas", &AssemblyParams::low_food_weeks, Fixed::lit(0.0), Fixed::lit(52.0)),
    fixed_slot("poca_comida_escala", "semanas", &AssemblyParams::low_food_scale, Fixed::lit(0.1), Fixed::lit(52.0)),
    fixed_slot("ganado_factor", "factor", &AssemblyParams::livestock_factor, Fixed::lit(0.0), Fixed::lit(10.0)),
};

constexpr std::string_view kIndicatorIds[kIndicators] = {"sin_techo", "poca_comida", "pocos_brazos", "ninos",
                                                         "ganado"};
constexpr std::string_view kReasonIds[kReasons] = {"necesidad", "esfuerzo", "riesgo", "solidaridad", "confianza",
                                                   "inercia"};
constexpr std::string_view kSeasonIds[4] = {"invierno", "primavera", "verano", "otono"};  // = Season

std::int8_t indicator_code(std::string_view id) {
    for (std::size_t i = 0; i < kIndicators; ++i) {
        if (kIndicatorIds[i] == id) return static_cast<std::int8_t>(i);
    }
    return kNoWhich;
}

// "cual" of a phrase for a reason: kNoWhich when the reason takes none; -2 when
// the text is not valid for that reason.
std::int8_t which_of(std::uint8_t reason, const json::Value* value) {
    const std::string text = text_of(value);
    switch (reason) {
        case kNeed: {
            const std::int8_t code = indicator_code(text);
            return code == kNoWhich ? std::int8_t{-2} : code;
        }
        case kRisk:
            return text == "atrevida" ? kBold : text == "prudente" ? kPrudent : std::int8_t{-2};
        case kSolidarity:
            return text == "generosa"   ? kGenerous
                   : text == "celosa"   ? kJealous
                   : text == "pedida"   ? kAsked
                   : text == "pedida_2" ? static_cast<std::int8_t>(kAsked + 1)
                   : text == "pedida_3" ? static_cast<std::int8_t>(kAsked + 2)
                   : text == "lleva"    ? kCarries
                   : text == "prepara"  ? kPrepares
                                        : std::int8_t{-2};
        default:
            return value == nullptr ? kNoWhich : std::int8_t{-2};
    }
}

bool fixed_in(const json::Value* value, Fixed lo, Fixed hi, Fixed& out) {
    const std::optional<Fixed> parsed = value != nullptr ? value->as_fixed() : std::nullopt;
    if (!parsed || *parsed < lo || *parsed > hi) return false;
    out = *parsed;
    return true;
}

constexpr std::int64_t kMaxAmount = 1'000'000'000;

// An option's amounts ("parametros" or "rebaja"): an array of exactly the
// proposal's parameters, each in its range (a neighbouring castro: any id).
std::string parse_amounts(const json::Value& list, const Proposal& proposal,
                          std::array<std::int64_t, kMaxProposalParams>& out) {
    if (!list.is_array() || list.size() != proposal.params.size()) {
        return "needs " + std::to_string(proposal.params.size()) + " integers";
    }
    for (std::size_t i = 0; i < proposal.params.size(); ++i) {
        const std::optional<std::int64_t> v = list.items()[i].as_int();
        const ProposalParam& p = proposal.params[i];
        if (!v) return "parameter " + std::to_string(i) + " is not an integer";
        if (p.neighbour ? (*v < 1 || *v > 0xFFFFFFFFLL) : (*v < p.min || *v > p.max)) {
            return "parameter " + std::to_string(i) + " out of its range";
        }
        out[i] = *v;
    }
    return {};
}

// Same amounts, a neighbouring castro matching any castro.
bool same_amounts(const Proposal& proposal, const std::array<std::int64_t, kMaxProposalParams>& a,
                  const std::array<std::int64_t, kMaxProposalParams>& b) {
    for (std::size_t i = 0; i < proposal.params.size(); ++i) {
        if (!proposal.params[i].neighbour && !proposal.params[i].free && a[i] != b[i]) return false;
    }
    return true;
}

bool valid_option_id(std::string_view id) {
    if (id.empty() || id.size() > 8) return false;
    return std::all_of(id.begin(), id.end(), [](char c) { return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9'); });
}

std::string parse_proposal(const json::Value& record, const std::string& where, AssemblyData& data) {
    Proposal p;
    p.id = text_of(record.find("id"));
    const json::Value* code = record.find("codigo");
    const std::optional<std::int64_t> kind = code != nullptr ? code->as_int() : std::nullopt;
    if (!kind || !order_kind::is_proposal(static_cast<std::uint32_t>(std::clamp<std::int64_t>(*kind, 0, 0xFFFF)))) {
        return where + ": \"codigo\" must be a proposal kind (100-112, 114, 115)";
    }
    p.kind = static_cast<std::uint32_t>(*kind);
    if (data.find(p.kind) != nullptr) return where + ": repeated \"codigo\"";
    p.name = text_of(record.find("nombre"));
    if (p.name.empty()) return where + ": missing \"nombre\"";

    const json::Value* seasons = record.find("estaciones");
    if (seasons == nullptr || !seasons->is_array() || seasons->size() == 0) {
        return where + ": \"estaciones\" must be a non-empty list";
    }
    for (const json::Value& s : seasons->items()) {
        const std::string name = text_of(&s);
        std::size_t found = std::size(kSeasonIds);
        for (std::size_t i = 0; i < std::size(kSeasonIds); ++i) {
            if (kSeasonIds[i] == name) found = i;
        }
        if (found == std::size(kSeasonIds)) return where + ": unknown season \"" + name + "\"";
        const auto bit = static_cast<std::uint8_t>(1U << found);
        if ((p.season_mask & bit) != 0) return where + ": repeated season";
        p.season_mask = static_cast<std::uint8_t>(p.season_mask | bit);
    }

    const json::Value* params = record.find("parametros");
    if (params == nullptr || !params->is_array() || params->size() == 0 || params->size() > kMaxProposalParams) {
        return where + ": \"parametros\" must list 1 to 3 parameters";
    }
    for (std::size_t i = 0; i < params->size(); ++i) {
        const json::Value& item = params->items()[i];
        ProposalParam param;
        param.name = text_of(item.find("nombre"));
        if (param.name.empty()) return where + ": parameter " + std::to_string(i) + " needs \"nombre\"";
        if (const json::Value* castro = item.find("castro")) {
            if (text_of(castro) != "vecino") return where + ": \"castro\" can only be \"vecino\"";
            param.neighbour = true;
        } else {
            const json::Value* lo = item.find("minimo");
            const json::Value* hi = item.find("maximo");
            const std::optional<std::int64_t> min = lo != nullptr ? lo->as_int() : std::nullopt;
            const std::optional<std::int64_t> max = hi != nullptr ? hi->as_int() : std::nullopt;
            if (!min || !max || *min > *max || *min < -kMaxAmount || *max > kMaxAmount) {
                return where + ": parameter " + std::to_string(i) + " needs integers minimo <= maximo";
            }
            param.min = *min;
            param.max = *max;
            if (const json::Value* free = item.find("libre")) {
                if (free->as_bool() != std::optional<bool>(true)) return where + ": \"libre\" can only be true";
                param.free = true;
            }
        }
        p.params.push_back(std::move(param));
    }

    const json::Value* options = record.find("opciones");
    if (options == nullptr || !options->is_array() || options->size() < 2 || options->size() > 16) {
        return where + ": \"opciones\" must list 2 to 16 options";
    }
    std::size_t defaults = 0;
    for (std::size_t i = 0; i < options->size(); ++i) {
        const json::Value& item = options->items()[i];
        const std::string at = where + " option " + std::to_string(i);
        ProposalOption option;
        option.id = text_of(item.find("id"));
        if (!valid_option_id(option.id)) return at + ": \"id\" must be 1-8 lowercase letters or digits";
        for (const ProposalOption& other : p.options) {
            if (other.id == option.id) return at + ": repeated option id";
        }
        option.text = text_of(item.find("texto"));
        if (option.text.empty()) return at + ": missing \"texto\"";
        if (const json::Value* flag = item.find("por_defecto")) {
            if (flag->as_bool() != std::optional<bool>(true)) return at + ": \"por_defecto\" can only be true";
            option.is_default = true;
            ++defaults;
        }
        const json::Value* amounts = item.find("parametros");
        if (amounts == nullptr) return at + ": missing \"parametros\"";
        if (!amounts->is_null()) {
            const std::string error = parse_amounts(*amounts, p, option.params);
            if (!error.empty()) return at + ": \"parametros\" " + error;
            option.has_params = true;
        }
        if (option.is_default) {
            for (const char* key : {"rebaja", "texto_rebaja", "esfuerzo", "riesgo", "reparto", "necesidad", "razones"}) {
                if (item.find(key) != nullptr) return at + ": the default option takes no \"" + key + "\"";
            }
        } else {
            if (!option.has_params) return at + ": only the default option can have \"parametros\": null";
            const json::Value* reduction = item.find("rebaja");
            if (reduction == nullptr) return at + ": missing \"rebaja\" (null if none)";
            if (!reduction->is_null()) {
                const std::string error = parse_amounts(*reduction, p, option.reduction);
                if (!error.empty()) return at + ": \"rebaja\" " + error;
                if (same_amounts(p, option.reduction, option.params)) return at + ": \"rebaja\" equals the option";
                option.has_reduction = true;
                option.reduction_text = text_of(item.find("texto_rebaja"));
                if (option.reduction_text.empty()) return at + ": a \"rebaja\" needs its \"texto_rebaja\"";
            } else if (item.find("texto_rebaja") != nullptr) {
                return at + ": \"texto_rebaja\" without a \"rebaja\"";
            }
            const Fixed one = Fixed::one();
            if (!fixed_in(item.find("esfuerzo"), -one, one, option.effort) ||
                !fixed_in(item.find("riesgo"), -one, one, option.risk) ||
                !fixed_in(item.find("reparto"), -one, one, option.share)) {
                return at + ": \"esfuerzo\", \"riesgo\" and \"reparto\" must be numbers in -1..1";
            }
            const json::Value* need = item.find("necesidad");
            if (need == nullptr || !need->is_object()) return at + ": \"necesidad\" must be an object";
            for (const json::Value::Member& member : need->members()) {
                const std::int8_t indicator = indicator_code(member.first);
                if (indicator == kNoWhich) return at + ": unknown indicator \"" + std::string(member.first) + "\"";
                if (!fixed_in(&member.second, -one, one, option.need[static_cast<std::size_t>(indicator)])) {
                    return at + ": needs must be numbers in -1..1";
                }
            }
            if (const json::Value* own = item.find("razones")) {
                if (!own->is_object()) return at + ": \"razones\" must be an object";
                std::size_t n = 0;
                for (const json::Value::Member& member : own->members()) {
                    const std::size_t k = member.first == "a_favor" ? 0 : member.first == "en_contra" ? 1 : member.first == "sin_decidir" ? 2 : 3;
                    if (k == 3) return at + ": unknown key in \"razones\": \"" + std::string(member.first) + "\"";
                    option.own_reasons[k] = text_of(&member.second);
                    if (option.own_reasons[k].empty()) return at + ": \"razones\" needs texts";
                    ++n;
                }
                if (n != 3) return at + ": \"razones\" needs a_favor, en_contra and sin_decidir";
            }
        }
        p.options.push_back(std::move(option));
    }
    if (defaults != 1) return where + ": exactly one option must be \"por_defecto\"";
    for (std::size_t i = 0; i < p.options.size(); ++i) {
        if (p.options[i].is_default) p.default_option = i;
    }
    // Every option the player can send must be told apart from the others and
    // from what the houses would do anyway.
    for (std::size_t i = 0; i < p.options.size(); ++i) {
        for (std::size_t j = i + 1; j < p.options.size(); ++j) {
            const ProposalOption& a = p.options[i];
            const ProposalOption& b = p.options[j];
            if (a.has_params && b.has_params && same_amounts(p, a.params, b.params)) {
                return where + ": options " + a.id + " and " + b.id + " have the same amounts";
            }
        }
    }

    if (const json::Value* refusals = record.find("rechazos")) {
        if (!refusals->is_array()) return where + ": \"rechazos\" must be a list of texts";
        for (const json::Value& r : refusals->items()) {
            const std::string text = text_of(&r);
            if (text.empty()) return where + ": \"rechazos\" must be a list of texts";
            p.refusals.push_back(text);
        }
    }
    if (const json::Value* workdays = record.find("jornadas_por_tramo")) {
        if (!workdays->is_object()) return where + ": \"jornadas_por_tramo\" must be an object";
        for (const json::Value::Member& member : workdays->members()) {
            std::int64_t type = 0;
            const std::string key(member.first);
            for (const char c : key) {
                if (c < '0' || c > '9' || type > kMaxAmount) return where + ": \"jornadas_por_tramo\" keys are integers";
                type = type * 10 + (c - '0');
            }
            const std::optional<std::int64_t> days = member.second.as_int();
            if (key.empty() || !days || *days < 1 || *days > kMaxAmount) {
                return where + ": \"jornadas_por_tramo\" needs positive integers";
            }
            p.workdays_per_stretch.emplace_back(type, *days);
        }
    }
    data.proposals.push_back(std::move(p));
    return {};
}

std::string parse_phrase(const json::Value& record, const std::string& where, AssemblyData& data) {
    AssemblyPhrase phrase;
    const std::string reason = text_of(record.find("razon"));
    for (std::size_t i = 0; i < kReasons; ++i) {
        if (kReasonIds[i] == reason) phrase.reason = static_cast<std::uint8_t>(i);
    }
    if (phrase.reason == kNoReason) return where + ": unknown \"razon\"";
    phrase.which = which_of(phrase.reason, record.find("cual"));
    if (phrase.which == -2) return where + ": \"cual\" does not fit the reason";
    const json::Value* sign = record.find("signo");
    const std::optional<std::int64_t> s = sign != nullptr ? sign->as_int() : std::nullopt;
    if (!s || (*s != 1 && *s != -1)) return where + ": \"signo\" must be 1 or -1";
    phrase.sign = static_cast<std::int8_t>(*s);
    phrase.text = text_of(record.find("texto"));
    if (phrase.text.empty()) return where + ": missing \"texto\"";
    if (data.phrase(phrase.reason, phrase.which, phrase.sign) != nullptr) return where + ": repeated phrase";
    data.phrases.push_back(std::move(phrase));
    return {};
}

}  // namespace

// ---------------------------------------------------------------- data

bool proposal_offered(std::uint32_t kind) noexcept {
    return order_kind::is_proposal(kind) && (FoodSystem::executes(kind) || ConstructionSystem::executes(kind) ||
                                             kind == order_kind::kBurnShared || kind == order_kind::kGiveOut);
}

const Proposal* AssemblyData::find(std::uint32_t kind) const noexcept {
    for (const Proposal& p : proposals) {
        if (p.kind == kind) return &p;
    }
    return nullptr;
}

const Proposal* AssemblyData::find(std::string_view id) const noexcept {
    for (const Proposal& p : proposals) {
        if (p.id == id) return &p;
    }
    return nullptr;
}

const AssemblyPhrase* AssemblyData::phrase(std::uint8_t reason, std::int8_t which, std::int8_t sign) const noexcept {
    for (const AssemblyPhrase& p : phrases) {
        if (p.reason == reason && p.which == which && p.sign == sign) return &p;
    }
    return nullptr;
}

const char* AssemblyData::trust_word(std::int32_t trust) const noexcept {
    if (trust >= params.trust_much) return "mucho";
    if (trust >= params.trust_enough) return "bastante";
    if (trust >= params.trust_little) return "poco";
    return "nada";
}

Fixed AssemblyData::compliance(Fixed posture, std::int32_t trust) const noexcept {
    if (posture >= Fixed::zero()) return params.comply_in_favour;
    const Fixed value = params.comply_in_favour + params.comply_slope * posture +
                        params.comply_trust * Fixed::ratio(trust - 50, 50);
    return std::clamp(value, params.comply_min, params.comply_max);
}

AssemblyLoadResult assembly_from_json(const json::Value& document) {
    if (text_of(document.find("esquema")) != "asamblea") return fail("expected \"esquema\": \"asamblea\"");
    const json::Value* records = document.find("registros");
    if (records == nullptr || !records->is_array()) return fail("missing \"registros\" array");

    AssemblyData data;
    bool seen[std::size(kParameters)] = {};
    bool indicator_seen[kIndicators] = {};
    for (std::size_t i = 0; i < records->size(); ++i) {
        const json::Value& record = records->items()[i];
        const std::string id = text_of(record.find("id"));
        const std::string where = "registros[" + std::to_string(i) + "] (" + id + ")";
        const std::string type = text_of(record.find("tipo"));
        if (type == "parametro") {
            std::size_t slot = std::size(kParameters);
            for (std::size_t p = 0; p < std::size(kParameters); ++p) {
                if (kParameters[p].id == id) slot = p;
            }
            if (slot == std::size(kParameters)) return fail(where + ": unknown parameter");
            if (seen[slot]) return fail(where + ": repeated parameter");
            seen[slot] = true;
            const ParameterSlot& s = kParameters[slot];
            if (text_of(record.find("unidad")) != s.unit) {
                return fail(where + ": \"unidad\" must be \"" + std::string(s.unit) + "\"");
            }
            const json::Value* value = record.find("valor");
            if (s.integer != nullptr) {
                const std::optional<std::int64_t> v = value != nullptr ? value->as_int() : std::nullopt;
                if (!v || *v < s.lo.floor_int() || *v > s.hi.floor_int()) {
                    return fail(where + ": \"valor\" must be an integer in its range");
                }
                data.params.*(s.integer) = static_cast<std::int32_t>(*v);
            } else {
                Fixed v;
                if (!fixed_in(value, s.lo, s.hi, v)) return fail(where + ": \"valor\" must be a number in its range");
                data.params.*(s.fixed) = v;
            }
        } else if (type == "indicador") {
            const std::int8_t code = indicator_code(id);
            const json::Value* c = record.find("codigo");
            if (code == kNoWhich || c == nullptr || c->as_int() != std::optional<std::int64_t>(code)) {
                return fail(where + ": the indicators are sin_techo 0, poca_comida 1, pocos_brazos 2, ninos 3, ganado 4");
            }
            const auto index = static_cast<std::size_t>(code);
            if (indicator_seen[index]) return fail(where + ": repeated indicator");
            indicator_seen[index] = true;
            data.indicators[index] = id;
        } else if (type == "frase") {
            const std::string error = parse_phrase(record, where, data);
            if (!error.empty()) return fail(error);
        } else if (type == "propuesta") {
            const std::string error = parse_proposal(record, where, data);
            if (!error.empty()) return fail(error);
        } else {
            return fail(where + ": unknown \"tipo\"");
        }
    }
    for (std::size_t p = 0; p < std::size(kParameters); ++p) {
        if (!seen[p]) return fail("missing parameter \"" + std::string(kParameters[p].id) + "\"");
    }
    for (std::size_t k = 0; k < kIndicators; ++k) {
        if (!indicator_seen[k]) return fail("missing indicator \"" + std::string(kIndicatorIds[k]) + "\"");
    }
    for (std::uint32_t kind = order_kind::kFirstProposal; kind <= order_kind::kLastProposal; ++kind) {
        if (data.find(kind) == nullptr) return fail("missing proposal " + std::to_string(kind));
    }
    // Every phrase the vote can show.
    const auto need_phrase = [&](std::uint8_t reason, std::int8_t which, std::int8_t sign) -> std::string {
        if (data.phrase(reason, which, sign) != nullptr) return {};
        return "missing phrase for " + std::string(kReasonIds[reason]) +
               (which == kNoWhich ? std::string() : " " + std::to_string(which)) + (sign > 0 ? " +1" : " -1");
    };
    for (const std::int8_t sign : {std::int8_t{1}, std::int8_t{-1}}) {
        std::string error;
        for (std::size_t k = 0; k < kIndicators && error.empty(); ++k) {
            error = need_phrase(kNeed, static_cast<std::int8_t>(k), sign);
        }
        for (const std::int8_t pole : {std::int8_t{0}, std::int8_t{1}}) {
            if (error.empty()) error = need_phrase(kRisk, pole, sign);
            if (error.empty()) error = need_phrase(kSolidarity, pole, sign);
        }
        if (sign < 0) {  // P1750: the house asked for the 115 only says these against
            for (std::int8_t w = kAsked; w < kAsked + kAskedVariants && error.empty(); ++w) error = need_phrase(kSolidarity, w, sign);
            if (error.empty()) error = need_phrase(kSolidarity, kCarries, sign);
            if (error.empty()) error = need_phrase(kSolidarity, kPrepares, sign);
        }
        if (error.empty()) error = need_phrase(kEffort, kNoWhich, sign);
        if (error.empty()) error = need_phrase(kTrust, kNoWhich, sign);
        if (!error.empty()) return fail(error);
    }
    if (const std::string error = need_phrase(kInertia, kNoWhich, -1); !error.empty()) return fail(error);

    const AssemblyParams& p = data.params;
    if (p.max_weight < p.base_weight) return fail("peso_maximo must be at least peso_base");
    if (p.insist_cost_min > p.insist_cost_max) return fail("insistir_coste_minimo must not exceed insistir_coste_maximo");
    if (p.trust_initial_min > p.trust_initial_max) {
        return fail("confianza_inicial_minima must not exceed confianza_inicial_maxima");
    }
    if (p.trust_little > p.trust_enough || p.trust_enough > p.trust_much) {
        return fail("needs confianza_poco <= confianza_bastante <= confianza_mucho");
    }
    if (p.comply_min > p.comply_max) return fail("cumplir_minimo must not exceed cumplir_maximo");

    AssemblyLoadResult result;
    result.data = std::move(data);
    return result;
}

AssemblyLoadResult load_assembly(const std::string& path) {
    const json::ParseResult parsed = json::parse_file(path);
    if (!parsed) {
        return fail(path + ":" + std::to_string(parsed.error.line) + ":" + std::to_string(parsed.error.column) + ": " +
                    parsed.error.message);
    }
    AssemblyLoadResult result = assembly_from_json(*parsed.value);
    if (!result) result.error = path + ": " + result.error;
    return result;
}

// ---------------------------------------------------------------- system

namespace {

// Stream ids: never renumber, it would change every house of every saved world.
constexpr std::uint64_t kAssemblyStreamTag = 0x41534D42ULL << 32;  // "ASMB"
constexpr std::uint64_t kPurposeHouse = 1;                          // character and trust of a new house

std::uint64_t stream_key(std::uint64_t purpose, std::uint64_t a) {
    return hash_mix(hash_mix(kHashSeed, kAssemblyStreamTag | purpose), a);
}

Fixed clamp01(Fixed v) { return std::clamp(v, Fixed::zero(), Fixed::one()); }

std::int8_t sign_of(Fixed v) { return v > Fixed::zero() ? std::int8_t{1} : v < Fixed::zero() ? std::int8_t{-1} : std::int8_t{0}; }

}  // namespace

struct AssemblySystem::Session {
    std::int64_t day = 0;
    SettlementId settlement = kNoSettlement;
    std::vector<AssemblyHouse> houses;          // voting houses, in household-id order
    std::vector<std::vector<PersonId>> members; // of each voting house
    std::vector<Traits> traits;                 // index = PersonId - 1; synced with the houses
    std::vector<std::uint32_t> kinds;           // proposals already voted that day
    std::vector<std::int64_t> burn_sites;       // the sites of the 114 already voted that day (one a site, M1b)
};

AssemblySystem::AssemblySystem(AssemblyData data, const AgendaSystem* agenda, const DemographySystem* demography)
    : data_(std::move(data)), agenda_(agenda), demography_(demography) {}

std::vector<AssemblySystem::HeadGesture> AssemblySystem::head_gestures(std::int64_t day, SettlementId settlement) const {
    std::vector<std::pair<PersonId, std::int32_t>> tally;  // house -> sum of signs
    std::vector<HeadGesture> out;
    for (const AssemblyDecision& d : decisions_) {
        if (d.day != day || d.settlement != settlement) continue;
        for (const HouseVote& v : d.votes) {
            const std::int32_t sign = v.posture > data_.params.neutral_band ? 1 : v.posture < -data_.params.neutral_band ? -1 : 0;
            auto it = std::find_if(tally.begin(), tally.end(), [&](const auto& t) { return t.first == v.house; });
            if (it == tally.end()) {
                tally.emplace_back(v.house, sign);
                out.push_back({v.house, v.head, 0});
            } else {
                it->second += sign;
                out[static_cast<std::size_t>(it - tally.begin())].head = v.head;
            }
        }
    }
    for (std::size_t i = 0; i < out.size(); ++i) {
        out[i].gesture = tally[i].second > 0 ? kGestureAgree : tally[i].second < 0 ? kGestureRefuse : kGestureDoubt;
    }
    std::sort(out.begin(), out.end(), [](const HeadGesture& a, const HeadGesture& b) { return a.house < b.house; });
    return out;
}

bool AssemblySystem::is_assembly_day(const World& world, SettlementId settlement, std::int64_t day) const {
    const Settlement* s = world.settlements().find(settlement);
    if (s == nullptr || day <= s->founded_day) return false;
    if (day == s->founded_day + 1) return true;
    const std::int32_t year = world.config().start_year;
    return season_of(date_from_days(year, day).day_of_year) != season_of(date_from_days(year, day - 1).day_of_year);
}

std::int64_t AssemblySystem::next_assembly_day(const World& world, std::int64_t day) const {
    for (std::int64_t d = day + 1; d <= day + kDaysPerYear + 1; ++d) {
        if (is_assembly_day(world, player_, d)) return d;
    }
    return -1;
}

AssemblySystem::Session AssemblySystem::open_session(const World& world, std::int64_t day,
                                                     SettlementId settlement) const {
    Session session;
    session.day = day;
    session.settlement = settlement;
    for (const AssemblyDecision& d : decisions_) {
        if (d.day != day || d.settlement != settlement || d.order == kNoOrder) continue;  // the custom's 114 takes no room
        if (d.kind == order_kind::kBurnShared) {
            const Order* o = world.orders().find(d.order);
            session.burn_sites.push_back(o != nullptr ? o->params[0] : -1);
        }
        session.kinds.push_back(d.kind);
    }
    const People& people = world.people();
    const std::span<const Person> all = people.all();
    session.traits.assign(all.size(), Traits{});
    for (const auto& [id, t] : known_) {
        if (id >= 1 && id <= all.size()) session.traits[id - 1] = t;
    }
    if (agenda_ == nullptr || !world.settlements().contains(settlement)) return session;

    const AgendaData& agenda = agenda_->data();
    const AssemblyParams& p = data_.params;
    const std::vector<PersonId> house_of = provisional_households(world, agenda.params, demography_, day);
    // Members of each household of the settlement, in household-id order.
    std::vector<std::size_t> index_of(all.size() + 1, SIZE_MAX);
    std::vector<PersonId> house_ids;
    std::vector<std::vector<PersonId>> groups;
    for (const PersonId id : people.living()) {
        const PersonId h = house_of[id - 1];
        if (h == kNobody || all[id - 1].home != settlement) continue;
        if (index_of[h] == SIZE_MAX) {
            index_of[h] = groups.size();
            groups.emplace_back();
            house_ids.push_back(h);
        }
        groups[index_of[h]].push_back(id);
    }
    const Settlement* s = world.settlements().find(settlement);
    const Fixed roofless = day - s->founded_day < agenda.params.new_settlement_days ? p.substitute_roofless : Fixed::zero();
    // The real huts of each house, where the construction is on (ADR 0043).
    const bool with_construction = construction_ != nullptr && construction_->enabled_for(settlement);
    // The real food of each house, where it is on (ADR 0031).
    const bool with_food = food_ != nullptr && food_->enabled_for(settlement);
    std::vector<Fixed> low_food(groups.size(), p.substitute_low_food);
    std::vector<Fixed> livestock(groups.size(), p.substitute_livestock);
    if (with_food) {
        std::vector<Fixed> heads(groups.size());
        Fixed total;
        for (std::size_t g = 0; g < groups.size(); ++g) {
            const HouseFood food = food_->group(world, groups[g], day);
            const Fixed weeks = Fixed::ratio(food.weeks_x10(), 10);
            low_food[g] = clamp01((p.low_food_weeks - weeks) / p.low_food_scale);
            for (const Fixed h : food.heads) heads[g] += h;
            total += heads[g];
        }
        const Fixed mean = groups.empty() ? Fixed::zero() : total / Fixed::from_int(static_cast<std::int32_t>(groups.size()));
        for (std::size_t g = 0; g < groups.size(); ++g) {
            livestock[g] = mean > Fixed::zero() ? clamp01(p.livestock_factor * heads[g] / mean) : Fixed::zero();
        }
    }

    for (std::size_t g = 0; g < groups.size(); ++g) {
        const std::vector<PersonId>& members = groups[g];
        // Head (ADR 0012 §3, P102), on a tie the lowest id:
        //   1. the eldest man of the eldest generation: of edad_minima_cabeza
        //      or more, without his father or mother alive in the house;
        //   2. else the eldest woman of that generation (normally the widow),
        //      while the agenda counts her as a pair of arms;
        //   3. else the eldest member with a living partner (a married son or
        //      daughter);
        //   4. else the eldest of edad_minima_cabeza or more.
        const PersonId head = head_of(world, members, day);
        if (head == kNobody) continue;  // no one old enough: the house does not vote

        AssemblyHouse house;
        house.house = house_ids[g];
        house.head = head;
        house.members = static_cast<std::int32_t>(members.size());
        for (const PersonId id : members) {
            const std::int64_t age = People::age_years(all[id - 1], day);
            if (agenda.capacity_for(age, Effort::Strength) >= p.arms_min_strength) ++house.arms;
            if (age < p.children_age) ++house.small_children;
        }
        house.indicators[kRoofless] = with_construction ? construction_->roofless(members) : roofless;
        house.indicators[kLowFood] = low_food[g];
        house.indicators[kLivestock] = livestock[g];
        house.indicators[kFewArms] =
            house.arms == 0 ? Fixed::one()
                            : clamp01((Fixed::ratio(house.members, house.arms) - p.few_arms_threshold) / p.few_arms_scale);
        house.indicators[kChildren] = clamp01(p.children_factor * Fixed::ratio(house.small_children, house.members));

        // Trust is the house's: the head's, else a member's (id order), else
        // new. Character is the head's own (P103): drawn from the head's
        // stream the first time this person heads a house. The draws keep the
        // order of stage 2 (boldness, generosity, trust).
        Traits traits = session.traits[head - 1];
        for (std::size_t m = 0; !traits.known && m < members.size(); ++m) {
            const Traits& member = session.traits[members[m] - 1];
            if (member.known) traits.trust = member.trust;
            traits.known = member.known;
        }
        if (!traits.has_character || !traits.known) {
            Rng rng = world.stream(stream_key(kPurposeHouse, head));
            const Fixed boldness = rng.uniform_fixed() * Fixed::from_int(2) - Fixed::one();
            const Fixed generosity = rng.uniform_fixed() * Fixed::from_int(2) - Fixed::one();
            const auto trust = static_cast<std::int32_t>(rng.uniform_int(p.trust_initial_min, p.trust_initial_max));
            if (!traits.has_character) {
                traits.has_character = true;
                traits.boldness = boldness;
                traits.generosity = generosity;
            }
            if (!traits.known) {
                traits.known = true;
                traits.trust = trust;
            }
        }
        for (const PersonId id : members) {
            session.traits[id - 1].known = true;
            session.traits[id - 1].trust = traits.trust;
        }
        session.traits[head - 1] = traits;
        house.boldness = traits.boldness;
        house.generosity = traits.generosity;
        house.base_trust = traits.trust;
        house.trust = effective_trust(traits.trust, head);
        session.houses.push_back(house);
        session.members.push_back(members);
    }

    // Weights: kin houses (head or partner related to head or partner).
    for (std::size_t i = 0; i < session.houses.size(); ++i) {
        AssemblyHouse& house = session.houses[i];
        for (std::size_t j = 0; j < session.houses.size(); ++j) {
            if (j != i && related_houses(world, house.head, session.houses[j].head)) ++house.kin_houses;
        }
        const bool elder = People::age_years(all[house.head - 1], day) >= p.age_weight_age;
        const Fixed weight = p.base_weight + (elder ? p.age_weight : Fixed::zero()) +
                             std::min(p.prestige_max, p.prestige_initial) +
                             std::min(p.kin_weight_max, p.weight_per_kin_house * Fixed::from_int(house.kin_houses));
        house.weight = std::min(p.max_weight, weight);
    }
    return session;
}

std::uint32_t AssemblySystem::vote(const World& world, const Order& order, Session& session,
                                   AssemblyDecision& out, bool custom) const {
    const Proposal* proposal = data_.find(order.kind);
    if (proposal == nullptr) return order_reason::kUnknownKind;
    if (player_ == kNoSettlement || order.target != player_ || order.target != session.settlement) {
        return order_reason::kInvalidTarget;
    }
    const std::int64_t insist = order.params[kOrderParams - 1];
    if (insist != 0 && insist != 1) return order_reason::kInvalidParams;
    if (!is_assembly_day(world, order.target, order.day) ||
        !proposal->in_season(season_of(date_from_days(world.config().start_year, order.day).day_of_year))) {
        return order_reason::kNotPossible;
    }
    std::array<std::int64_t, kMaxProposalParams> amounts{};
    for (std::size_t i = 0; i < kMaxProposalParams; ++i) {
        if (i >= proposal->params.size()) {
            if (order.params[i] != 0) return order_reason::kInvalidParams;
            continue;
        }
        amounts[i] = order.params[i];
        if (proposal->params[i].free && (order.params[i] < proposal->params[i].min || order.params[i] > proposal->params[i].max)) {
            return order_reason::kInvalidParams;
        }
        if (proposal->params[i].neighbour) {
            const std::int64_t castro = order.params[i];
            if (castro < 1 || castro > 0xFFFFFFFFLL || castro == order.target ||
                !world.settlements().contains(static_cast<SettlementId>(castro))) {
                return order_reason::kInvalidTarget;
            }
        }
    }
    std::size_t chosen = proposal->options.size();
    for (std::size_t o = 0; o < proposal->options.size(); ++o) {
        const ProposalOption& option = proposal->options[o];
        if (option.has_params && same_amounts(*proposal, option.params, amounts)) chosen = o;
    }
    if (chosen == proposal->options.size() || proposal->options[chosen].is_default) {
        return order_reason::kInvalidParams;
    }
    // The shared mountain (M1b): its site and patch, and our turn (P862).
    if (order.kind == order_kind::kBurnShared) {
        if (mountain_ == nullptr) return order_reason::kNotPossible;
        const std::uint32_t reason = mountain_->proposal_reason(world, order.day, order.params[0], order.params[1]);
        if (reason != order_reason::kNone) return reason;
    }
    // E4a (ADR 0092): what the castro gives out, carried out by the food; the
    // houses the reparto asks nothing of vote by their trust alone (§19.3).
    std::optional<FoodSystem::GiveOutPlan> give_out;
    if (order.kind == order_kind::kGiveOut) {
        if (food_ == nullptr) return order_reason::kNoSystemYet;
        const auto cls = static_cast<std::uint8_t>(std::clamp<std::int64_t>(order.params[0], 0, 0xFF));
        const std::uint32_t reason = food_->give_out_reason(world, order.target, order.day, cls, order.params[1], order.params[2]);
        if (reason != order_reason::kNone) return reason;
        // QA regalo R4: with the day of the vote, also in the probe of the eve.
        give_out = food_->give_out_plan(world, order.target, cls, order.params[1], order.params[2], order.day);
    }
    // One proposal of a kind an assembly; the 114, one a shared mountain (M1b).
    const bool repeated = order.kind == order_kind::kBurnShared
                              ? std::find(session.burn_sites.begin(), session.burn_sites.end(), order.params[0]) != session.burn_sites.end()
                              : std::find(session.kinds.begin(), session.kinds.end(), order.kind) != session.kinds.end();
    if (!custom && (repeated || session.kinds.size() >= static_cast<std::size_t>(data_.params.proposals_per_assembly))) {
        return order_reason::kNoRoom;
    }

    // ---- the vote (asamblea-datos.md §3)
    const ProposalOption& option = proposal->options[chosen];
    const AssemblyParams& p = data_.params;
    out = AssemblyDecision{};
    out.day = order.day;
    out.order = order.id;
    out.kind = order.kind;
    out.settlement = order.target;
    out.option = static_cast<std::uint8_t>(chosen);
    out.insisted = insist == 1;
    Fixed total_weight;
    Fixed weighted_trust;
    Fixed support;
    std::int8_t asked_said = 0;  // houses asked that already gave their phrase: the next takes the next variant
    for (const AssemblyHouse& house : session.houses) {
        std::array<Fixed, kReasons> terms{};
        bool share_asked = false;
        bool only_carries = false;
        std::int64_t gives = 0;
        std::int32_t carries = 0;
        Fixed need;
        std::size_t top_need = kIndicators;
        Fixed top_need_value;
        for (std::size_t k = 0; k < kIndicators; ++k) {
            const Fixed contribution = option.need[k] * house.indicators[k];
            need += contribution;
            if (contribution != Fixed::zero() && (top_need == kIndicators || abs(contribution) > abs(top_need_value))) {
                top_need = k;
                top_need_value = contribution;
            }
        }
        terms[kNeed] = p.weight_need * need;
        terms[kEffort] = -(p.weight_effort * option.effort * (p.effort_base + house.indicators[kFewArms]));
        terms[kRisk] = p.weight_risk * option.risk * house.boldness;
        terms[kSolidarity] = p.weight_solidarity * option.share * house.generosity;
        if (give_out) {
            bool asked = true;  // a house the plan does not know (a birthday tomorrow) votes as asked
            Fixed part;         // what is asked of what it may give (P1705, P1770); only carrying: 0,1
            for (const FoodSystem::GiveOutHouse& gh : give_out->houses) {
                if (gh.house != house.house) continue;
                gives = gh.puts;
                carries = gh.carries;
                asked = gh.asked > 0 || gh.carries > 0;
                only_carries = gh.asked <= 0 && gh.carries > 0;
                if (gh.asked > 0) {
                    part = gh.can > 0 ? Fixed::ratio(std::min(gh.asked, gh.can), gh.can) : Fixed::zero();
                } else if (gh.carries > 0) {
                    part = Fixed::lit(0.1);
                }
            }
            if (!asked) {
                terms[kNeed] = terms[kEffort] = terms[kRisk] = terms[kSolidarity] = Fixed::zero();
                top_need = kIndicators;
                top_need_value = Fixed::zero();
            } else if (part > Fixed::zero()) {
                // The house votes by what is asked of it (§19.3, P1705,
                // P1770), said with its own phrase (Iria), not the jealous one.
                terms[kSolidarity] -= p.weight_share * part;
                share_asked = true;
            }
        }
        terms[kTrust] = custom ? Fixed::zero() : p.weight_trust * Fixed::ratio(house.trust - 50, 50);
        terms[kInertia] = custom ? Fixed::zero() : -p.inertia;
        Fixed sum;
        for (const Fixed t : terms) sum += t;
        const Fixed posture = std::clamp(sum, -Fixed::one(), Fixed::one());

        HouseVote v;
        v.house = house.house;
        v.head = house.head;
        v.weight = house.weight;
        v.posture = posture;
        v.trust = house.trust;
        v.gives = gives;
        v.carries = carries;
        // The reasons go with the vote (P504): a house for gives its two
        // largest reasons for, one against its two largest against, and an
        // undecided one the largest of each side. Inertia only if nothing
        // else counts on its side; ties go to the earlier reason.
        const std::int8_t side = posture > p.neutral_band ? 1 : posture < -p.neutral_band ? -1 : 0;
        std::size_t shown = 0;
        std::array<bool, kReasons> used{};
        bool shown_for = false;
        bool shown_against = false;
        const auto shown_sign = [&](std::uint8_t r) {
            if (r == kNeed) return sign_of(top_need_value);
            return sign_of(terms[r]);
        };
        while (shown < 2) {
            std::uint8_t best = kNoReason;
            for (std::uint8_t r = 0; r < kInertia; ++r) {
                if (used[r] || terms[r] == Fixed::zero()) continue;
                const std::int8_t sign = shown_sign(r);
                if (side != 0 ? sign != side : (sign > 0 ? shown_for : shown_against)) continue;
                if (best == kNoReason || abs(terms[r]) > abs(terms[best])) best = r;
            }
            if (best == kNoReason) break;
            used[best] = true;
            ShownReason reason;
            reason.reason = best;
            reason.sign = shown_sign(best);
            if (best == kNeed) {
                reason.which = static_cast<std::int8_t>(top_need);
            } else if (best == kRisk) {
                reason.which = house.boldness >= Fixed::zero() ? kBold : kPrudent;
            } else if (best == kSolidarity) {
                if (share_asked && terms[kSolidarity] < Fixed::zero()) {
                    // R12 (Iria): in a feast nothing is carried, it is prepared.
                    const bool feast = give_out->cls == outside_code::kFeast;
                    reason.which = only_carries ? (feast ? kPrepares : kCarries) : static_cast<std::int8_t>(kAsked + asked_said % kAskedVariants);
                    if (!only_carries) ++asked_said;
                } else {
                    reason.which = house.generosity >= Fixed::zero() ? kGenerous : kJealous;
                }
            }
            (reason.sign > 0 ? shown_for : shown_against) = true;
            v.reasons[shown++] = reason;
        }
        if (side <= 0 && !shown_against && shown < 2 && terms[kInertia] != Fixed::zero()) {
            v.reasons[shown++] = ShownReason{kInertia, kNoWhich, -1};
        }
        out.votes.push_back(v);

        total_weight += house.weight;
        weighted_trust += house.weight * Fixed::ratio(house.trust, 100);
        support += house.weight * posture;
    }
    out.give_plan = give_out.has_value();
    out.voice = custom ? Fixed::zero() : p.voice_share * weighted_trust;
    if (out.insisted) out.voice = out.voice * p.insist_voice;
    out.support = support + out.voice;
    out.threshold = p.pass_threshold * total_weight;
    const auto with_castro = [&](const std::array<std::int64_t, kMaxProposalParams>& values) {
        std::array<std::int64_t, kMaxProposalParams> result = values;
        for (std::size_t i = 0; i < proposal->params.size(); ++i) {
            if (proposal->params[i].neighbour || proposal->params[i].free) result[i] = amounts[i];
        }
        return result;
    };
    if (out.support > out.threshold) {
        out.outcome = assembly_outcome::kPassed;
        out.approved = with_castro(option.params);
    } else if (out.support >= -out.threshold) {
        out.outcome = option.has_reduction ? assembly_outcome::kReduced : assembly_outcome::kPostponed;
        if (option.has_reduction) out.approved = with_castro(option.reduction);
    } else {
        out.outcome = assembly_outcome::kDeclined;
    }
    // ---- the result never goes against the count the player sees (P503):
    // the houses for (F), against (A) and undecided (U), with the voice
    // pulling part of the undecided: F' = F + U x min(1, their mean trust /
    // 100 x arrastre_indecisas), x insistir_voz when insisting.
    {
        const Tally count = tally(out);
        const Fixed against_weight = count.against;
        const Fixed for_pulled = count.pulled;
        const Fixed majority = count.majority;
        std::uint8_t cap = assembly_outcome::kPassed;
        if (against_weight >= majority && against_weight > Fixed::zero()) {
            cap = assembly_outcome::kDeclined;
        } else if (against_weight >= for_pulled && against_weight > Fixed::zero()) {
            cap = assembly_outcome::kPostponed;
        } else if (for_pulled < majority) {
            cap = option.has_reduction ? assembly_outcome::kReduced : assembly_outcome::kPostponed;
        }
        if (custom) {
            // The custom (P860): it goes unless the houses turn it down. It
            // keeps its site and patch in `approved` either way (the mountain reads them).
            const bool down = out.support < -out.threshold || (against_weight >= majority && against_weight > Fixed::zero());
            out.outcome = down ? assembly_outcome::kDeclined : assembly_outcome::kPassed;
            out.approved = with_castro(option.params);
            cap = out.outcome;
        }
        // Outcomes go from kPassed (best) to kDeclined (worst).
        if (cap > out.outcome) {
            out.outcome = cap;
            out.approved = {};
            if (cap == assembly_outcome::kReduced) out.approved = with_castro(option.reduction);
        }
    }

    // ---- insisting costs trust in the houses against (posture taken before).
    if (out.insisted) {
        const Fixed band = p.neutral_band;
        for (std::size_t h = 0; h < out.votes.size(); ++h) {
            HouseVote& v = out.votes[h];
            if (v.posture > band) continue;  // only the houses in favour do not mind (P539)
            std::int64_t cost = 0;
            if (v.posture < -band) {
                const Fixed share = (-v.posture - band) / (Fixed::one() - band);
                cost = (Fixed::from_int(p.insist_cost_min) + Fixed::from_int(p.insist_cost_max - p.insist_cost_min) * share)
                           .round_int();
            } else {
                // Undecided: half of what a house against at the band pays, rounded up, at least 1.
                cost = std::max<std::int64_t>(1, (p.insist_cost_min + 1) / 2);
            }
            const std::int32_t lost = static_cast<std::int32_t>(std::clamp<std::int64_t>(cost, 0, v.trust));
            v.trust_lost = lost;
            // The loss comes off the assembly's own trust; the command's offset
            // (ADR 0062) stays. Without it, base == v.trust as before.
            AssemblyHouse& house = session.houses[h];
            const std::int32_t base = std::max(0, house.base_trust - lost);
            for (const PersonId id : session.members[h]) session.traits[id - 1].trust = base;
            house.base_trust = base;
            house.trust = effective_trust(base, house.head);
        }
    }
    if (!custom) {
        session.kinds.push_back(order.kind);
        if (order.kind == order_kind::kBurnShared) session.burn_sites.push_back(order.params[0]);
    }
    return order_reason::kNone;
}

std::optional<AssemblyDecision> AssemblySystem::vote_take_in(const World& world, std::int64_t day,
                                                             const ArrivalsSystem& arrivals, const Arrival& arrival) const {
    if (player_ == kNoSettlement || !is_assembly_day(world, player_, day)) return std::nullopt;
    const Session session = open_session(world, day, player_);
    const AssemblyParams& p = data_.params;
    const ArrivalParams& ap = arrivals.data().params;
    AssemblyDecision out;
    out.day = day;
    out.order = kNoOrder;
    out.kind = order_kind::kTakeIn;
    out.settlement = player_;
    out.approved[0] = arrival.number;
    Fixed total_weight;
    Fixed weighted_trust;
    Fixed support;
    for (std::size_t h = 0; h < session.houses.size(); ++h) {
        const AssemblyHouse& house = session.houses[h];
        const std::vector<PersonId>& members = session.members[h];
        const std::array<std::int32_t, arrival_code::kReasons> points =
            arrivals.take_in_points(world, arrival, members, house.head, house.generosity, day);
        std::int32_t sum = 0;
        for (const std::int32_t v : points) sum += v;
        const Fixed posture = std::clamp(Fixed::from_int(sum) * ap.take_in_scale, -Fixed::one(), Fixed::one());
        HouseVote v;
        v.house = house.house;
        v.head = house.head;
        v.weight = house.weight;
        v.posture = posture;
        v.trust = house.trust;
        // Its two largest reasons on its side (P504); an undecided house, one of each.
        const std::int8_t side = posture > p.neutral_band ? 1 : posture < -p.neutral_band ? -1 : 0;
        std::array<bool, arrival_code::kReasons> used{};
        bool shown_for = false;
        bool shown_against = false;
        for (std::size_t shown = 0; shown < 2;) {
            std::size_t best = arrival_code::kReasons;
            for (std::size_t r = 0; r < arrival_code::kReasons; ++r) {
                if (used[r] || points[r] == 0) continue;
                const std::int8_t sign = points[r] > 0 ? 1 : -1;
                if (side != 0 ? sign != side : (sign > 0 ? shown_for : shown_against)) continue;
                if (best == arrival_code::kReasons || std::abs(points[r]) > std::abs(points[best])) best = r;
            }
            if (best == arrival_code::kReasons) break;
            used[best] = true;
            ShownReason reason;
            reason.reason = static_cast<std::uint8_t>(arrival_code::kFirstReason + best);
            reason.sign = points[best] > 0 ? 1 : -1;
            reason.which = arrivals.reason_which(world, arrival, static_cast<std::uint8_t>(best), members, house.generosity);
            (reason.sign > 0 ? shown_for : shown_against) = true;
            v.reasons[shown++] = reason;
        }
        out.votes.push_back(v);
        total_weight += house.weight;
        weighted_trust += house.weight * Fixed::ratio(house.trust, 100);
        support += house.weight * posture;
    }
    // The player's word (940): the voice of ADR 0028, for or against.
    const std::int8_t word = arrival.stance == arrival_code::kStanceFor       ? 1
                             : arrival.stance == arrival_code::kStanceAgainst ? -1
                                                                              : 0;
    out.voice = word == 0 ? Fixed::zero() : p.voice_share * weighted_trust;
    out.support = word < 0 ? support - out.voice : support + out.voice;
    out.threshold = p.pass_threshold * total_weight;
    // The count the player sees (P503): the voice pulls part of the undecided to its side.
    Fixed for_weight;
    Fixed against_weight;
    Fixed undecided_weight;
    Fixed undecided_trust;
    for (const HouseVote& v : out.votes) {
        if (v.posture > p.neutral_band) {
            for_weight += v.weight;
        } else if (v.posture < -p.neutral_band) {
            against_weight += v.weight;
        } else {
            undecided_weight += v.weight;
            undecided_trust += v.weight * Fixed::ratio(v.trust, 100);
        }
    }
    Fixed pull;
    if (word != 0 && undecided_weight > Fixed::zero()) {
        pull = std::min(Fixed::one(), undecided_trust / undecided_weight * p.undecided_pull);
    }
    const Fixed pulled = undecided_weight * pull;
    const Fixed for_count = for_weight + (word > 0 ? pulled : Fixed::zero());
    const Fixed against_count = against_weight + (word < 0 ? pulled : Fixed::zero());
    const Fixed majority = p.majority * total_weight;
    const bool passed = out.support > out.threshold && for_count > against_count && for_count >= majority &&
                        total_weight > Fixed::zero();
    out.outcome = passed ? assembly_outcome::kPassed : assembly_outcome::kDeclined;
    return out;
}

void AssemblySystem::commit(const Session& session) {
    known_.clear();
    for (std::size_t i = 0; i < session.traits.size(); ++i) {
        if (session.traits[i].known) known_.emplace_back(static_cast<PersonId>(i + 1), session.traits[i]);
    }
}

void AssemblySystem::on_day(World& world) {
    if (mountain_ == nullptr || player_ == kNoSettlement || !mountain_->enabled_for(player_)) return;
    const std::int64_t today = world.days_elapsed();
    const std::int32_t doy = world.date().day_of_year;
    if (season_of(doy) != Season::Winter || doy == 0 || season_of(doy - 1) == Season::Winter ||
        !is_assembly_day(world, player_, today) || data_.find(order_kind::kBurnShared) == nullptr) {
        return;
    }
    const ZonesData& zd = mountain_->zones()->data();
    std::optional<Session> session;
    for (std::size_t s = 0; s < zd.sites.size() && s < 255; ++s) {
        if (zd.sites[s].shared_with == 0) continue;
        // A 114 of the player for this site replaces the custom's vote.
        bool brought = false;
        for (const AssemblyDecision& d : decisions_) {
            if (d.day != today || d.kind != order_kind::kBurnShared || d.order == kNoOrder) continue;
            const Order* o = world.orders().find(d.order);
            brought = brought || (o != nullptr && o->params[0] == static_cast<std::int64_t>(s));
        }
        if (brought) continue;
        const std::optional<std::uint8_t> patch = mountain_->custom_shared(world, today, static_cast<std::uint8_t>(s));
        if (!patch) continue;
        if (!session) session = open_session(world, today, player_);
        Order order;
        order.day = today;
        order.kind = order_kind::kBurnShared;
        order.target = player_;
        order.params = {static_cast<std::int64_t>(s), std::int64_t{*patch} + 1, 1, 0};
        order.submitted_day = today;
        AssemblyDecision decision;
        if (vote(world, order, *session, decision, true) != order_reason::kNone) continue;
        commit(*session);
        world.record_event(event_kind::kProposalResult, kNoOrder, player_,
                           event_kind::proposal_value(order.kind, decision.outcome));
        decisions_.push_back(std::move(decision));
    }
}

std::int32_t AssemblySystem::effective_trust(std::int32_t base, PersonId head) const noexcept {
    std::int32_t trust = base;
    if (prestige_ != nullptr) trust += prestige_->trust_offset(head);
    if (neighbours_ != nullptr && neighbours_->enabled()) {
        // The neighbours run after us: today is the day after their last.
        trust -= neighbours_->stance_trust_cost(neighbours_->thefts_day() + 1);
    }
    if (prestige_ == nullptr && trust == base) return base;
    return std::clamp(trust, 0, 100);
}

Fixed AssemblySystem::against_share(const AssemblyDecision& decision, Fixed neutral_band) noexcept {
    Fixed total;
    Fixed against;
    for (const HouseVote& v : decision.votes) {
        total += v.weight;
        if (v.posture < -neutral_band) against += v.weight;
    }
    return total > Fixed::zero() ? against / total : Fixed::zero();
}

const AssemblyDecision* AssemblySystem::imposable(const World& world, OrderId order) const noexcept {
    const AssemblyDecision* found = nullptr;
    for (const AssemblyDecision& d : decisions_) {
        if (d.order == order) found = &d;
    }
    if (found == nullptr || found->settlement != player_ ||
        (found->outcome != assembly_outcome::kPostponed && found->outcome != assembly_outcome::kDeclined)) {
        return nullptr;
    }
    // This season only: no later than the next assembly day after the vote.
    const std::int64_t today = world.days_elapsed();
    if (today < found->day || season_of(world.date().day_of_year) != season_of(date_from_days(world.config().start_year, found->day).day_of_year) ||
        today - found->day >= kDaysPerYear / 4 + 1) {
        return nullptr;
    }
    // Not imposed already: an imposition is a later decision of the same kind
    // and option whose order is an order 751 aimed at this one.
    for (const AssemblyDecision& d : decisions_) {
        if (d.day < found->day || d.kind != found->kind || d.outcome != assembly_outcome::kPassed) continue;
        const Order* o = world.orders().find(d.order);
        if (o != nullptr && o->kind == order_kind::kImpose && o->target == order) return nullptr;
    }
    return found;
}

OrderResult AssemblySystem::on_order(World& world, const Order& order) {
    if (order.kind == order_kind::kImpose) {
        // Imposing a lost vote (ADR 0062): only with «Mandas» and the price in prestige.
        if (prestige_ == nullptr) return OrderResult::not_mine();
        if (order.params != std::array<std::int64_t, kOrderParams>{}) return OrderResult::rejected(order_reason::kInvalidParams);
        const AssemblyDecision* lost = imposable(world, order.target);
        if (lost == nullptr) return OrderResult::rejected(order_reason::kInvalidTarget);
        const Proposal* proposal = data_.find(lost->kind);
        const Order* original = world.orders().find(lost->order);
        if (proposal == nullptr || original == nullptr || lost->option >= proposal->options.size() ||
            !proposal->options[lost->option].has_params) {
            return OrderResult::rejected(order_reason::kNotPossible);
        }
        const std::int32_t price = prestige_->impose_price(against_share(*lost, data_.params.neutral_band));
        if (prestige_->can_spend(world, lost->settlement, price, prestige_code::kCommand) != order_reason::kNone) {
            return OrderResult::rejected(order_reason::kNotPossible);
        }
        AssemblyDecision imposed = *lost;
        imposed.day = world.days_elapsed();
        imposed.order = order.id;
        imposed.outcome = assembly_outcome::kPassed;
        imposed.approved = proposal->options[lost->option].params;
        for (std::size_t i = 0; i < proposal->params.size() && i < kMaxProposalParams; ++i) {
            if (proposal->params[i].neighbour || proposal->params[i].free) imposed.approved[i] = original->params[i];
        }
        const SettlementId settlement = imposed.settlement;
        decisions_.push_back(std::move(imposed));
        world.record_event(event_kind::kPrestigeSpent, settlement, order.target,
                           event_kind::prestige_value(price, prestige_code::kImposed));
        return OrderResult::applied();
    }
    if (!order_kind::is_proposal(order.kind)) return OrderResult::not_mine();
    Session session = open_session(world, order.day, order.target);
    AssemblyDecision decision;
    const std::uint32_t invalid = vote(world, order, session, decision);
    if (invalid != order_reason::kNone) return OrderResult::rejected(invalid);

    // Commit: the houses' character and trust, then the decision.
    commit(session);
    for (const HouseVote& v : decision.votes) {
        if (v.trust_lost > 0) {
            world.record_event(event_kind::kTrustChange, v.head, order.id,
                               event_kind::trust_value(-v.trust_lost, event_kind::trust_cause::kInsisted));
        }
    }
    world.record_event(event_kind::kProposalResult, order.id, order.target,
                       event_kind::proposal_value(order.kind, decision.outcome));
    const std::uint8_t outcome = decision.outcome;
    decisions_.push_back(std::move(decision));
    switch (outcome) {
        case assembly_outcome::kPostponed: return OrderResult::rejected(order_reason::kPostponed);
        case assembly_outcome::kDeclined: return OrderResult::rejected(order_reason::kDeclined);
        default: return OrderResult::applied();
    }
}

AssemblyProbe AssemblySystem::probe(const World& world, const OrderRequest& request) const {
    AssemblyProbe result;
    if (!order_kind::is_proposal(request.kind)) {
        result.reason = order_reason::kUnknownKind;
        return result;
    }
    if (request.day <= world.days_elapsed()) {
        result.reason = order_reason::kClosed;
        return result;
    }
    Session session = open_session(world, request.day, request.target);
    // The proposals already queued for that day are voted first.
    for (const Order& queued : world.orders().all()) {
        if (queued.status != OrderStatus::kPending || queued.day != request.day ||
            !order_kind::is_proposal(queued.kind)) {
            continue;
        }
        AssemblyDecision ignored;
        (void)vote(world, queued, session, ignored);
    }
    Order order;
    order.day = request.day;
    order.kind = request.kind;
    order.target = request.target;
    order.params = request.params;
    order.submitted_day = world.days_elapsed();
    result.reason = vote(world, order, session, result.decision);
    if (result.reason == order_reason::kNone) {
        if (result.decision.outcome == assembly_outcome::kPostponed) result.reason = order_reason::kPostponed;
        if (result.decision.outcome == assembly_outcome::kDeclined) result.reason = order_reason::kDeclined;
    }
    return result;
}

std::vector<AssemblyHouse> AssemblySystem::houses(const World& world, std::int64_t day) const {
    return open_session(world, day, player_).houses;
}

std::vector<const AssemblyDecision*> AssemblySystem::norms() const {
    std::vector<const AssemblyDecision*> result;
    for (const AssemblyDecision& d : decisions_) {
        if (d.outcome == assembly_outcome::kPassed || d.outcome == assembly_outcome::kReduced) result.push_back(&d);
    }
    return result;
}

bool AssemblySystem::related_houses(const World& world, PersonId head_a, PersonId head_b) const {
    const auto pair_of = [&](PersonId head) {
        const PersonId partner = demography_ != nullptr ? demography_->partner_of(head) : kNobody;
        return std::array<PersonId, 2>{head, partner};
    };
    const std::int32_t generations = data_.params.kin_generations;
    for (const PersonId a : pair_of(head_a)) {
        for (const PersonId b : pair_of(head_b)) {
            if (a == kNobody || b == kNobody) continue;
            const std::optional<Kinship> link = kinship(world.people(), a, b, generations);
            if (link && link->up_a + link->up_b <= generations) return true;
        }
    }
    return false;
}

std::optional<std::int32_t> AssemblySystem::trust_of(PersonId id) const noexcept {
    const auto it = std::lower_bound(known_.begin(), known_.end(), id,
                                     [](const std::pair<PersonId, Traits>& entry, PersonId key) { return entry.first < key; });
    if (it == known_.end() || it->first != id) return std::nullopt;
    return effective_trust(it->second.trust, id);
}

std::int32_t AssemblySystem::house_trust(const World& world, PersonId head, std::span<const PersonId> members) const {
    // The same lookup as open_session (the session starts from known_).
    const auto known = [&](PersonId id) -> const Traits* {
        const auto it = std::lower_bound(known_.begin(), known_.end(), id,
                                         [](const std::pair<PersonId, Traits>& entry, PersonId key) { return entry.first < key; });
        return it != known_.end() && it->first == id && it->second.known ? &it->second : nullptr;
    };
    if (const Traits* t = known(head)) return effective_trust(t->trust, head);
    for (const PersonId id : members) {
        if (const Traits* t = known(id)) return effective_trust(t->trust, head);
    }
    // The first draws of open_session for a new house: boldness, generosity, trust.
    Rng rng = world.stream(stream_key(kPurposeHouse, head));
    (void)rng.uniform_fixed();
    (void)rng.uniform_fixed();
    const auto trust = static_cast<std::int32_t>(rng.uniform_int(data_.params.trust_initial_min, data_.params.trust_initial_max));
    return effective_trust(trust, head);
}

Fixed AssemblySystem::boldness_of(const World& world, PersonId head) const {
    const auto it = std::lower_bound(known_.begin(), known_.end(), head,
                                     [](const std::pair<PersonId, Traits>& entry, PersonId key) { return entry.first < key; });
    if (it != known_.end() && it->first == head && it->second.has_character) return it->second.boldness;
    // The same first draw as open_session for a head without character yet.
    Rng rng = world.stream(stream_key(kPurposeHouse, head));
    return rng.uniform_fixed() * Fixed::from_int(2) - Fixed::one();
}

Fixed AssemblySystem::generosity_of(const World& world, PersonId head) const {
    const auto it = std::lower_bound(known_.begin(), known_.end(), head,
                                     [](const std::pair<PersonId, Traits>& entry, PersonId key) { return entry.first < key; });
    if (it != known_.end() && it->first == head && it->second.has_character) return it->second.generosity;
    Rng rng = world.stream(stream_key(kPurposeHouse, head));
    (void)rng.uniform_fixed();
    return rng.uniform_fixed() * Fixed::from_int(2) - Fixed::one();
}

// ---------------------------------------------------------------- persistence

AssemblySystem::Tally AssemblySystem::tally(const AssemblyDecision& d) const {
    const AssemblyParams& p = data_.params;
    Tally t;
    Fixed total_weight;
    Fixed undecided_trust;
    for (const HouseVote& v : d.votes) {
        total_weight += v.weight;
        if (v.posture > p.neutral_band) {
            t.for_weight += v.weight;
        } else if (v.posture < -p.neutral_band) {
            t.against += v.weight;
        } else {
            t.undecided += v.weight;
            undecided_trust += v.weight * Fixed::ratio(v.trust, 100);
        }
    }
    Fixed pull;
    if (t.undecided > Fixed::zero()) {
        pull = undecided_trust / t.undecided * p.undecided_pull;
        if (d.insisted) pull = pull * p.insist_voice;
        pull = std::min(pull, Fixed::one());
    }
    t.pulled = t.for_weight + t.undecided * pull;
    t.majority = p.majority * total_weight;
    return t;
}

std::uint64_t AssemblySystem::state_hash() const noexcept {
    std::uint64_t h = kHashSeed;
    h = hash_mix(h, player_);
    h = hash_mix(h, known_.size());
    for (const auto& [id, t] : known_) {
        h = hash_mix(h, id);
        h = hash_mix(h, static_cast<std::uint64_t>(t.boldness.raw()));
        h = hash_mix(h, static_cast<std::uint64_t>(t.generosity.raw()));
        h = hash_mix(h, static_cast<std::uint64_t>(t.trust));
        h = hash_mix(h, t.has_character ? 1U : 0U);
    }
    h = hash_mix(h, decisions_.size());
    for (const AssemblyDecision& d : decisions_) {
        h = hash_mix(h, static_cast<std::uint64_t>(d.day));
        h = hash_mix(h, d.order);
        h = hash_mix(h, d.kind);
        h = hash_mix(h, d.settlement);
        h = hash_mix(h, d.option);
        h = hash_mix(h, d.insisted ? 1U : 0U);
        h = hash_mix(h, d.outcome);
        for (const std::int64_t a : d.approved) h = hash_mix(h, static_cast<std::uint64_t>(a));
        h = hash_mix(h, static_cast<std::uint64_t>(d.support.raw()));
        h = hash_mix(h, static_cast<std::uint64_t>(d.threshold.raw()));
        h = hash_mix(h, static_cast<std::uint64_t>(d.voice.raw()));
        h = hash_mix(h, d.votes.size());
        for (const HouseVote& v : d.votes) {
            h = hash_mix(h, v.house);
            h = hash_mix(h, v.head);
            h = hash_mix(h, static_cast<std::uint64_t>(v.weight.raw()));
            h = hash_mix(h, static_cast<std::uint64_t>(v.posture.raw()));
            h = hash_mix(h, static_cast<std::uint64_t>(v.trust));
            h = hash_mix(h, static_cast<std::uint64_t>(v.trust_lost));
            for (const ShownReason& r : v.reasons) {
                h = hash_mix(h, r.reason);
                h = hash_mix(h, static_cast<std::uint64_t>(static_cast<std::uint8_t>(r.which)));
                h = hash_mix(h, static_cast<std::uint64_t>(static_cast<std::uint8_t>(r.sign)));
            }
        }
        if (d.give_plan) {  // only a 115 (QA regalo R4): the hashes without one do not change
            h = hash_mix(h, 0x115U);
            for (const HouseVote& v : d.votes) {
                h = hash_mix(h, static_cast<std::uint64_t>(v.gives));
                h = hash_mix(h, static_cast<std::uint64_t>(v.carries));
            }
        }
    }
    return h;
}

PersonId AssemblySystem::head_of(const World& world, std::span<const PersonId> members, std::int64_t day) const {
    // P1795: without the men who came by a wedding with a neighbour, if anyone else heads it.
    if (weddings_ != nullptr && weddings_->any_came()) {
        const std::span<const Person> everyone = world.people().all();
        std::vector<PersonId> blood;
        blood.reserve(members.size());
        for (const PersonId id : members) {
            if (everyone[id - 1].sex != Sex::Male || weddings_->wedding_partner(id) == kNobody) blood.push_back(id);
        }
        if (blood.size() != members.size() && !blood.empty()) {
            const PersonId head = head_by_rule(world, blood, day);
            if (head != kNobody) return head;
        }
    }
    return head_by_rule(world, members, day);
}

PersonId AssemblySystem::head_by_rule(const World& world, std::span<const PersonId> members, std::int64_t day) const {
    const std::span<const Person> all = world.people().all();
    const AssemblyParams& p = data_.params;
    if (agenda_ == nullptr) return kNobody;
    const AgendaData& agenda = agenda_->data();
    // ADR 0091: whoever is «de fuera» in their first year never heads a house.
    const auto adult = [&](const Person& q) {
        return People::age_years(q, day) >= p.min_head_age && (arrivals_ == nullptr || !arrivals_->no_vote(q.id, day));
    };
    const auto parent_at_home = [&](const Person& q) {
        for (const PersonId parent : {q.mother, q.father}) {
            if (parent != kNobody && parent <= all.size() && !all[parent - 1].is_dead() &&
                std::find(members.begin(), members.end(), parent) != members.end()) {
                return true;
            }
        }
        return false;
    };
    const auto eldest = [&](auto&& accept) {
        PersonId best = kNobody;
        for (const PersonId id : members) {
            const Person& q = all[id - 1];
            if (!accept(id, q)) continue;
            if (best == kNobody || q.birth_day < all[best - 1].birth_day ||
                (q.birth_day == all[best - 1].birth_day && id < best)) {
                best = id;
            }
        }
        return best;
    };
    PersonId head = eldest([&](PersonId, const Person& q) {
        return q.sex == Sex::Male && adult(q) && !parent_at_home(q);
    });
    if (head == kNobody) {
        const PersonId woman = eldest([&](PersonId, const Person& q) {
            return q.sex == Sex::Female && adult(q) && !parent_at_home(q);
        });
        if (woman != kNobody &&
            agenda.capacity_for(People::age_years(all[woman - 1], day), Effort::Strength) >= p.arms_min_strength) {
            head = woman;
        }
    }
    if (head == kNobody && demography_ != nullptr) {
        head = eldest([&](PersonId id, const Person& q) { return adult(q) && demography_->partner_of(id) != kNobody; });
    }
    if (head == kNobody) head = eldest([&](PersonId, const Person& q) { return adult(q); });
    return head;
}

void AssemblySystem::save(Writer& out) const {
    out.u32(player_);
    out.u32(static_cast<std::uint32_t>(known_.size()));
    for (const auto& [id, t] : known_) {
        out.u32(id);
        out.i64(t.boldness.raw());
        out.i64(t.generosity.raw());
        out.i32(t.trust);
    }
    out.u32(static_cast<std::uint32_t>(decisions_.size()));
    for (const AssemblyDecision& d : decisions_) {
        out.i64(d.day);
        out.u32(d.order);
        out.u32(d.kind);
        out.u32(d.settlement);
        out.u8(d.option);
        out.boolean(d.insisted);
        out.u8(d.outcome);
        for (const std::int64_t a : d.approved) out.i64(a);
        out.i64(d.support.raw());
        out.i64(d.threshold.raw());
        out.i64(d.voice.raw());
        out.u32(static_cast<std::uint32_t>(d.votes.size()));
        for (const HouseVote& v : d.votes) {
            out.u32(v.house);
            out.u32(v.head);
            out.i64(v.weight.raw());
            out.i64(v.posture.raw());
            out.i32(v.trust);
            out.i32(v.trust_lost);
            for (const ShownReason& r : v.reasons) {
                out.u8(r.reason);
                out.u8(static_cast<std::uint8_t>(r.which));
                out.u8(static_cast<std::uint8_t>(r.sign));
            }
        }
    }
    // Who has a character of their own (P103). A stage-2 blob ends before
    // this list: then every known person had the house's character (so does
    // a blob with no one known, which keeps the empty layout of stage 2).
    const bool plans = std::any_of(decisions_.begin(), decisions_.end(), [](const AssemblyDecision& d) { return d.give_plan; });
    if (known_.empty() && !plans) return;
    std::uint32_t characters = 0;
    for (const auto& entry : known_) characters += entry.second.has_character ? 1U : 0U;
    out.u32(characters);
    for (const auto& [id, t] : known_) {
        if (t.has_character) out.u32(id);
    }
    // The plans of the 115 voted (QA regalo R4), only if there is one: one
    // blob of before ends with the characters.
    if (!plans) return;
    std::uint32_t count = 0;
    for (const AssemblyDecision& d : decisions_) count += d.give_plan ? 1U : 0U;
    out.u32(count);
    for (std::size_t i = 0; i < decisions_.size(); ++i) {
        if (!decisions_[i].give_plan) continue;
        out.u32(static_cast<std::uint32_t>(i));
        for (const HouseVote& v : decisions_[i].votes) {
            out.i64(v.gives);
            out.i32(v.carries);
        }
    }
}

bool AssemblySystem::load(Reader& in) {
    const SettlementId player = in.u32();
    const std::uint32_t known_count = in.u32();
    constexpr std::size_t kTraitBytes = 4 + 8 + 8 + 4;
    if (!in.ok() || known_count > in.remaining() / kTraitBytes) return false;
    const Fixed one = Fixed::one();
    const auto valid_trust = [](std::int32_t t) { return t >= 0 && t <= 100; };
    std::vector<std::pair<PersonId, Traits>> known;
    known.reserve(known_count);
    for (std::uint32_t i = 0; i < known_count; ++i) {
        Traits t;
        const PersonId id = in.u32();
        t.known = true;
        t.boldness = Fixed::from_raw(in.i64());
        t.generosity = Fixed::from_raw(in.i64());
        t.trust = in.i32();
        if (!in.ok() || id == kNobody || (!known.empty() && id <= known.back().first) || abs(t.boldness) > one ||
            abs(t.generosity) > one || !valid_trust(t.trust)) {
            return false;
        }
        known.emplace_back(id, t);
    }
    const std::uint32_t decision_count = in.u32();
    constexpr std::size_t kMinDecisionBytes = 8 + 4 * 3 + 3 + 8 * 3 + 8 * 3 + 4;
    if (!in.ok() || decision_count > in.remaining() / kMinDecisionBytes) return false;
    std::vector<AssemblyDecision> decisions;
    decisions.reserve(decision_count);
    for (std::uint32_t i = 0; i < decision_count; ++i) {
        AssemblyDecision d;
        d.day = in.i64();
        d.order = in.u32();
        d.kind = in.u32();
        d.settlement = in.u32();
        d.option = in.u8();
        const std::uint8_t insisted = in.u8();
        d.insisted = insisted == 1;
        d.outcome = in.u8();
        for (std::int64_t& a : d.approved) a = in.i64();
        d.support = Fixed::from_raw(in.i64());
        d.threshold = Fixed::from_raw(in.i64());
        d.voice = Fixed::from_raw(in.i64());
        const std::uint32_t votes = in.u32();
        constexpr std::size_t kVoteBytes = 4 + 4 + 8 + 8 + 4 + 4 + 6;
        const Proposal* proposal = data_.find(d.kind);
        if (!in.ok() || proposal == nullptr || d.option >= proposal->options.size() ||
            proposal->options[d.option].is_default || insisted > 1 || d.outcome < assembly_outcome::kPassed ||
            d.outcome > assembly_outcome::kDeclined || (d.order == kNoOrder && d.kind != order_kind::kBurnShared) ||
            d.settlement == kNoSettlement ||
            d.day < 0 || (!decisions.empty() && d.day < decisions.back().day) || votes > in.remaining() / kVoteBytes) {
            return false;
        }
        for (std::uint32_t v = 0; v < votes; ++v) {
            HouseVote vote;
            vote.house = in.u32();
            vote.head = in.u32();
            vote.weight = Fixed::from_raw(in.i64());
            vote.posture = Fixed::from_raw(in.i64());
            vote.trust = in.i32();
            vote.trust_lost = in.i32();
            for (ShownReason& r : vote.reasons) {
                r.reason = in.u8();
                r.which = static_cast<std::int8_t>(in.u8());
                r.sign = static_cast<std::int8_t>(in.u8());
                const bool none = r.reason == kNoReason;
                if ((!none && r.reason >= kReasons) || r.which < kNoWhich ||
                    r.which >= kWhichEnd || r.sign < -1 || r.sign > 1) {
                    return false;
                }
            }
            if (!in.ok() || vote.house == kNobody || vote.head == kNobody || vote.weight < Fixed::zero() ||
                abs(vote.posture) > one || !valid_trust(vote.trust) || vote.trust_lost < 0 ||
                vote.trust_lost > vote.trust) {
                return false;
            }
            d.votes.push_back(vote);
        }
        decisions.push_back(std::move(d));
    }
    if (!in.ok()) return false;
    if (in.at_end()) {
        for (auto& entry : known) entry.second.has_character = true;  // stage-2 layout
    } else {
        const std::uint32_t characters = in.u32();
        if (!in.ok() || characters > known.size()) return false;
        std::size_t next = 0;
        for (std::uint32_t i = 0; i < characters; ++i) {
            const PersonId id = in.u32();
            while (next < known.size() && known[next].first < id) ++next;
            if (!in.ok() || next == known.size() || known[next].first != id) return false;
            known[next++].second.has_character = true;
        }
        for (const auto& entry : known) {
            if (!entry.second.has_character &&
                (entry.second.boldness != Fixed::zero() || entry.second.generosity != Fixed::zero())) {
                return false;
            }
        }
        if (!in.at_end()) {  // the plans of the 115 voted (QA regalo R4)
            const std::uint32_t count = in.u32();
            if (!in.ok() || count == 0 || count > decisions.size()) return false;
            std::int64_t last = -1;
            for (std::uint32_t i = 0; i < count; ++i) {
                const std::uint32_t at = in.u32();
                if (!in.ok() || at >= decisions.size() || static_cast<std::int64_t>(at) <= last ||
                    decisions[at].kind != order_kind::kGiveOut) {
                    return false;
                }
                last = at;
                AssemblyDecision& d = decisions[at];
                d.give_plan = true;
                for (HouseVote& v : d.votes) {
                    v.gives = in.i64();
                    v.carries = in.i32();
                    if (!in.ok() || v.gives < 0 || v.carries < 0) return false;
                }
            }
            if (!in.at_end()) return false;
        }
    }
    player_ = player;
    known_ = std::move(known);
    decisions_ = std::move(decisions);
    return true;
}

}  // namespace galsim
