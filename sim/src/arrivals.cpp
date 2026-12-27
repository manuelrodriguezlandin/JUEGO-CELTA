// The people from outside (decision 0087 §1, ADR 0091). See arrivals.hpp.

#include "galsim/arrivals.hpp"

#include <algorithm>
#include <cstddef>
#include <iterator>
#include <string_view>
#include <utility>

#include "galsim/agenda.hpp"
#include "galsim/assembly.hpp"
#include "galsim/calendar.hpp"
#include "galsim/demography.hpp"
#include "galsim/event_kinds.hpp"
#include "galsim/food.hpp"
#include "galsim/kinship.hpp"
#include "galsim/larder.hpp"
#include "galsim/life.hpp"
#include "galsim/mountain.hpp"
#include "galsim/neighbours.hpp"
#include "galsim/prestige.hpp"
#include "galsim/trade.hpp"
#include "galsim/weddings.hpp"

namespace galsim {

namespace {

using namespace arrival_code;

ArrivalLoadResult fail(std::string message) {
    ArrivalLoadResult result;
    result.error = std::move(message);
    return result;
}

std::string text_of(const json::Value* value) {
    if (value == nullptr) return {};
    const auto text = value->as_string();
    return text ? std::string(*text) : std::string();
}

std::uint64_t mix_text(std::uint64_t h, std::string_view text) {
    h = hash_mix(h, text.size());
    for (const char c : text) h = hash_mix(h, static_cast<std::uint8_t>(c));
    return h;
}

using AP = ArrivalParams;

// A named parameter: an integer or a decimal (Fixed), with its range.
struct ParamSlot {
    std::string_view id;
    std::string_view unit;
    bool integer;
    std::int64_t lo;
    std::int64_t hi;
    std::int32_t* (*int_ref)(AP&);
    Fixed* (*fixed_ref)(AP&);
};

#define GALSIM_INT(id, unit, lo, hi, expr) {id, unit, true, lo, hi, [](AP& p) -> std::int32_t* { return &(expr); }, nullptr}
#define GALSIM_FIX(id, unit, lo, hi, expr) {id, unit, false, lo, hi, nullptr, [](AP& p) -> Fixed* { return &(expr); }}

// Twin of ARRIVAL_PARAMETERS in tools/validar_datos.py: a new parameter goes in both.
const ParamSlot kArrivalParameters[] = {
    GALSIM_FIX("llegada_salida_base", "proporcion", 0, 1, p.leave_base),
    GALSIM_FIX("llegada_empuje_hambre", "factor", 1, 10, p.push_hunger),
    GALSIM_FIX("llegada_empuje_arruinada", "factor", 1, 10, p.push_ruined),
    GALSIM_FIX("llegada_pleito_base", "proporcion", 0, 1, p.dispute_base),
    GALSIM_FIX("llegada_pleito_sangre", "proporcion", 0, 1, p.dispute_blood),
    GALSIM_FIX("llegada_cuota_parentesco", "proporcion", 0, 1, p.share_kinship),
    GALSIM_FIX("llegada_cuota_min", "proporcion", 0, 1, p.share_min),
    GALSIM_FIX("llegada_cuota_max", "proporcion", 0, 1, p.share_max),
    GALSIM_FIX("llegada_cuota_fama_alta", "factor", 0, 5, p.share_fame_high),
    GALSIM_FIX("llegada_cuota_fama_baja", "factor", 0, 5, p.share_fame_low),
    GALSIM_FIX("llegada_cuota_comida_escasez", "factor", 0, 5, p.share_food[0]),
    GALSIM_FIX("llegada_cuota_comida_poco", "factor", 0, 5, p.share_food[1]),
    GALSIM_FIX("llegada_cuota_comida_justo", "factor", 0, 5, p.share_food[2]),
    GALSIM_FIX("llegada_cuota_comida_bien", "factor", 0, 5, p.share_food[3]),
    GALSIM_FIX("llegada_cuota_comida_sobra", "factor", 0, 5, p.share_food[4]),
    GALSIM_FIX("llegada_cuota_concordia_buena", "factor", 0, 5, p.share_concord[0]),
    GALSIM_FIX("llegada_cuota_concordia_tensa", "factor", 0, 5, p.share_concord[1]),
    GALSIM_FIX("llegada_cuota_concordia_mala", "factor", 0, 5, p.share_concord[2]),
    GALSIM_FIX("llegada_cuota_robo_nuestro", "factor", 0, 1, p.share_our_raid),
    GALSIM_INT("llegada_cuota_robo_nuestro_dias", "dias", 1, 3650, p.our_raid_days),
    GALSIM_INT("llegada_arruinada_dias", "dias", 1, 3650, p.ruined_days),
    GALSIM_INT("llegada_tope_anio", "peticiones", 1, 12, p.cap_year),
    GALSIM_INT("llegada_casa_anios", "anios", 0, 50, p.house_years),
    GALSIM_INT("llegada_votar_min_dias", "dias", 0, 90, p.vote_min_days),
    GALSIM_INT("llegada_escasez_dias", "dias", 1, 365, p.scarce_days),
    GALSIM_INT("llegada_pariente_suma", "generaciones", 1, 8, p.kin_total),
    GALSIM_INT("llegada_parentesco_edad", "anios", 16, 80, p.kin_age_min),
    GALSIM_INT("llegada_sola_edad_min", "anios", 16, 60, p.alone_age_min),
    GALSIM_INT("llegada_sola_edad_max", "anios", 16, 80, p.alone_age_max),
    GALSIM_FIX("llegada_pleito_hombre", "proporcion", 0, 1, p.dispute_man),
    GALSIM_INT("llegada_pareja_edad_min", "anios", 16, 60, p.couple_age_min),
    GALSIM_INT("llegada_pareja_edad_max", "anios", 16, 60, p.couple_age_max),
    GALSIM_INT("llegada_pareja_diferencia_max", "anios", 0, 30, p.couple_gap_max),
    GALSIM_INT("llegada_madre_edad_min", "anios", 16, 60, p.mother_age_min),
    GALSIM_INT("llegada_madre_edad_max", "anios", 16, 60, p.mother_age_max),
    GALSIM_INT("llegada_casa_edad_min", "anios", 16, 60, p.house_age_min),
    GALSIM_INT("llegada_casa_edad_max", "anios", 16, 60, p.house_age_max),
    GALSIM_INT("llegada_viejo_edad_min", "anios", 40, 90, p.elder_age_min),
    GALSIM_INT("llegada_viejo_edad_max", "anios", 40, 90, p.elder_age_max),
    GALSIM_INT("llegada_crio_edad_max", "anios", 0, 15, p.child_age_max),
    GALSIM_INT("llegada_madre_hijo_min", "anios", 16, 30, p.mother_gap_min),
    GALSIM_FIX("acoger_escala", "proporcion", 0, 1, p.take_in_scale),
    GALSIM_INT("acoger_puntos_casa", "puntos", 0, 10, p.points[kReasonHost]),
    GALSIM_INT("acoger_puntos_pariente", "puntos", 0, 10, p.points[kReasonKin]),
    GALSIM_INT("acoger_puntos_brazos", "puntos", 0, 10, p.points[kReasonArms]),
    GALSIM_INT("acoger_puntos_caracter", "puntos", 0, 10, p.points[kReasonCharacter]),
    GALSIM_INT("acoger_puntos_causa_hambre", "puntos", 0, 10, p.points[kReasonCause]),
    GALSIM_INT("acoger_puntos_causa_pleito", "puntos", 0, 10, p.dispute_points),
    GALSIM_INT("acoger_puntos_recelo", "puntos", 0, 10, p.points[kReasonDistrust]),
    GALSIM_INT("acoger_puntos_muchos", "puntos", 0, 10, p.points[kReasonMany]),
    GALSIM_INT("acoger_puntos_despensa_escasez", "puntos", -10, 10, p.larder_points[0]),
    GALSIM_INT("acoger_puntos_despensa_poco", "puntos", -10, 10, p.larder_points[1]),
    GALSIM_INT("acoger_puntos_despensa_justo", "puntos", -10, 10, p.larder_points[2]),
    GALSIM_INT("acoger_puntos_despensa_bien", "puntos", -10, 10, p.larder_points[3]),
    GALSIM_INT("acoger_puntos_despensa_sobra", "puntos", -10, 10, p.larder_points[4]),
    GALSIM_INT("acoger_brazos_personas", "personas", 1, 500, p.arms_people),
    GALSIM_INT("acoger_recelo_umbral", "recelo", 0, 100, p.distrust_line),
    GALSIM_INT("acoger_muchos", "personas", 2, 20, p.many_people),
    GALSIM_FIX("acoger_reclama_pleito", "proporcion", 0, 1, p.claim_dispute),
    GALSIM_INT("acoger_recelo", "recelo", 0, 50, p.distrust_yes_blood),
    GALSIM_INT("rechazar_recelo", "recelo", 0, 50, p.distrust_no),
    GALSIM_INT("rechazar_recelo_sin_jugador", "recelo", 0, 50, p.distrust_no_alone),
    GALSIM_INT("acoger_prestigio", "prestigio", 0, 20, p.prestige_yes),
    GALSIM_INT("rechazar_prestigio", "prestigio", 0, 20, p.prestige_no),
    GALSIM_INT("acoger_confianza", "confianza", 0, 20, p.trust_yes),
    GALSIM_INT("rechazar_confianza", "confianza", 0, 20, p.trust_no),
    GALSIM_INT("de_aqui_anios", "anios", 1, 20, p.local_years),
    GALSIM_INT("de_aqui_edad", "anios", 0, 18, p.local_age),
    GALSIM_INT("vuelta_hambre", "hambre", 0, 100, p.back_hunger),
    GALSIM_FIX("vuelta_prob", "proporcion", 0, 1, p.back_chance),
    GALSIM_INT("vuelta_mes", "mes", 1, 12, p.back_month),
    GALSIM_INT("sitio_comida_dias_max", "dias", 30, 180, p.place_food_days),
};

#undef GALSIM_INT
#undef GALSIM_FIX

// The causes of the data, by code ("causa" of "grupo" and "trae").
constexpr std::array<std::string_view, kCauses> kCauseIds = {"hambre",     "arruinada", "arruinada_fuego", "pleito",
                                                             "parentesco", "sin_causa", "huerfano"};
std::uint8_t cause_code(std::string_view id) {
    for (std::size_t c = 0; c < kCauseIds.size(); ++c) {
        if (kCauseIds[c] == id) return static_cast<std::uint8_t>(c);
    }
    return kCauses;
}

constexpr std::array<std::string_view, kReasons> kReasonIds = {"casa",     "pariente", "despensa", "brazos",
                                                               "caracter", "causa",    "recelo",   "muchos"};
constexpr std::array<std::string_view, 5> kStateIds = {"escasez", "poco", "justo", "bien", "sobra"};

// Streams: a fixed tag, a purpose, then the neighbour or arrival and the day.
constexpr std::uint64_t kArrivalStreamTag = 0x41525256ULL << 32;  // "ARRV"
constexpr std::uint64_t kPurposeDraw = 1;    // the monthly draw of a neighbour
constexpr std::uint64_t kPurposeBack = 2;    // going back when the hunger is over
constexpr std::uint64_t kPurposeForced = 3;  // the test hook
constexpr std::uint64_t kPurposeMotive = 4;  // P1741: the motive told by whoever comes from a castro of records

std::uint64_t stream_key(std::uint64_t purpose, std::uint64_t a, std::uint64_t b) {
    return hash_mix(hash_mix(hash_mix(kHashSeed, kArrivalStreamTag | purpose), a), b);
}

std::int64_t years_days(std::int64_t years) { return years * kDaysPerYear; }

// Index of a draw over integer weights, or weights.size() when all are zero.
template <std::size_t N>
std::size_t pick_share(const std::array<std::int32_t, N>& weights, Rng& rng) {
    std::int64_t total = 0;
    for (const std::int32_t w : weights) total += std::max(0, w);
    if (total <= 0) return N;
    std::int64_t r = rng.uniform_int(0, total - 1);
    for (std::size_t i = 0; i < N; ++i) {
        const std::int64_t w = std::max(0, weights[i]);
        if (r < w) return i;
        r -= w;
    }
    return N;
}

// The row of groups of a cause: the fire is the theft's ruined house; kin and
// no cause share theirs.
std::uint8_t group_row(std::uint8_t cause) { return cause == kRuinedFire ? kRuinedTheft : cause; }

}  // namespace

const ArrivalReasonPhrase* ArrivalData::phrase(std::uint8_t reason, std::int8_t which, std::int8_t sign) const noexcept {
    const ArrivalReasonPhrase* any = nullptr;
    for (const ArrivalReasonPhrase& p : phrases) {
        if (p.reason != reason || p.sign != sign) continue;
        if (p.which == which) return &p;
        if (p.which < 0) any = &p;
    }
    return any;
}

ArrivalLoadResult arrivals_from_json(const json::Value& document) {
    if (text_of(document.find("esquema")) != "llegadas") return fail("llegadas: expected \"esquema\": \"llegadas\"");
    const json::Value* records = document.find("registros");
    if (records == nullptr || !records->is_array()) return fail("llegadas: missing \"registros\" array");
    ArrivalData data;
    std::array<bool, std::size(kArrivalParameters)> seen{};
    std::array<bool, kCauses> group_seen{};
    std::array<bool, kCauses> brings_seen{};
    std::array<bool, neighbour_code::kCount> place_seen{};
    bool motive_seen = false;
    std::uint64_t h = kHashSeed;
    for (std::size_t i = 0; i < records->size(); ++i) {
        const json::Value& r = records->items()[i];
        const std::string id = text_of(r.find("id"));
        const std::string where = "llegadas: registros[" + std::to_string(i) + "] (" + id + ")";
        const std::string kind = text_of(r.find("tipo"));
        h = mix_text(h, id);
        if (kind == "parametro") {
            std::size_t slot = std::size(kArrivalParameters);
            for (std::size_t p = 0; p < std::size(kArrivalParameters); ++p) {
                if (kArrivalParameters[p].id == id) slot = p;
            }
            if (slot == std::size(kArrivalParameters)) return fail(where + ": unknown parameter");
            if (seen[slot]) return fail(where + ": repeated parameter");
            seen[slot] = true;
            const ParamSlot& s = kArrivalParameters[slot];
            if (text_of(r.find("unidad")) != s.unit) return fail(where + ": \"unidad\" must be \"" + std::string(s.unit) + "\"");
            const json::Value* value = r.find("valor");
            if (value == nullptr) return fail(where + ": missing \"valor\"");
            if (s.integer) {
                const std::optional<std::int64_t> n = value->as_int();
                if (!n || *n < s.lo || *n > s.hi) return fail(where + ": \"valor\" must be an integer in its range");
                *s.int_ref(data.params) = static_cast<std::int32_t>(*n);
                h = hash_mix(h, static_cast<std::uint64_t>(*n));
            } else {
                const std::optional<Fixed> f = value->as_fixed();
                if (!f || *f < Fixed::from_int(static_cast<std::int32_t>(s.lo)) ||
                    *f > Fixed::from_int(static_cast<std::int32_t>(s.hi))) {
                    return fail(where + ": \"valor\" must be a number in its range");
                }
                *s.fixed_ref(data.params) = *f;
                h = hash_mix(h, static_cast<std::uint64_t>(f->raw()));
            }
        } else if (kind == "grupo") {
            const std::uint8_t c = cause_code(text_of(r.find("causa")));
            if (c == kCauses || c == kRuinedFire || c == kOrphan) return fail(where + ": unknown \"causa\" for a group");
            if (group_seen[c]) return fail(where + ": repeated cause");
            group_seen[c] = true;
            std::int64_t total = 0;
            constexpr std::array<std::string_view, kGroups> kGroupIds = {"sola", "pareja", "madre", "casa"};
            for (std::size_t g = 0; g < kGroups; ++g) {
                const json::Value* v = r.find(kGroupIds[g]);
                const std::optional<std::int64_t> n = v != nullptr ? v->as_int() : std::nullopt;
                if (!n || *n < 0 || *n > 100) return fail(where + ": \"" + std::string(kGroupIds[g]) + "\" must be 0-100");
                data.groups[c][g] = static_cast<std::int32_t>(*n);
                total += *n;
                h = hash_mix(h, static_cast<std::uint64_t>(*n));
            }
            if (total != 100) return fail(where + ": the groups must sum to 100");
        } else if (kind == "motivo_registro") {
            // P1741: the weights of the motives and the ages each one fits.
            if (motive_seen) return fail(where + ": repeated motives");
            motive_seen = true;
            ArrivalData::RecordMotive& m = data.record_motive;
            constexpr std::array<std::string_view, kMotives> kMotiveIds = {"busca", "viuda", "hermanos", "nadie", "pareja"};
            std::int64_t total = 0;
            for (std::size_t k = 0; k < kMotives; ++k) {
                const json::Value* v = r.find(kMotiveIds[k]);
                const std::optional<std::int64_t> n = v != nullptr ? v->as_int() : std::nullopt;
                if (!n || *n < 0 || *n > 100) return fail(where + ": \"" + std::string(kMotiveIds[k]) + "\" must be 0-100");
                m.weights[k] = static_cast<std::int32_t>(*n);
                total += *n;
                h = hash_mix(h, static_cast<std::uint64_t>(*n));
            }
            if (total == 0 || m.weights[kMotiveNone] == 0) return fail(where + ": \"busca\" must weigh");
            const std::array<std::pair<std::string_view, std::int32_t*>, 4> ages = {
                {{"viuda_edad_min", &m.widowed_age_min},
                 {"hermanos_edad_min", &m.siblings_age_min},
                 {"hermanos_edad_max", &m.siblings_age_max},
                 {"nadie_edad_min", &m.nobody_age_min}}};
            for (const auto& [key, ref] : ages) {
                const json::Value* v = r.find(key);
                const std::optional<std::int64_t> n = v != nullptr ? v->as_int() : std::nullopt;
                if (!n || *n < 16 || *n > 80) return fail(where + ": \"" + std::string(key) + "\" must be 16-80");
                *ref = static_cast<std::int32_t>(*n);
                h = hash_mix(h, static_cast<std::uint64_t>(*n));
            }
            if (m.siblings_age_min > m.siblings_age_max) return fail(where + ": hermanos_edad_min above hermanos_edad_max");
        } else if (kind == "trae") {
            const std::uint8_t c = cause_code(text_of(r.find("causa")));
            if (c == kCauses || c == kRuinedFire) return fail(where + ": unknown \"causa\"");
            if (brings_seen[c]) return fail(where + ": repeated cause");
            brings_seen[c] = true;
            const json::Value* v = r.find("dias_comida");
            const std::optional<std::int64_t> n = v != nullptr ? v->as_int() : std::nullopt;
            if (!n || *n < 0 || *n > 365) return fail(where + ": \"dias_comida\" must be 0-365");
            data.brings_days[c] = static_cast<std::int32_t>(*n);
            h = hash_mix(h, static_cast<std::uint64_t>(*n));
        } else if (kind == "lugar") {
            const std::string neighbour = text_of(r.find("vecino"));
            std::size_t code = neighbour_code::kCount;
            for (std::size_t n = 0; n < kNeighbourIds.size(); ++n) {
                if (kNeighbourIds[n] == neighbour) code = n;
            }
            if (code == neighbour_code::kCount || code > neighbour_code::kCastrovite) {
                return fail(where + ": \"vecino\" must be a castro that can send people");
            }
            if (place_seen[code]) return fail(where + ": repeated neighbour");
            place_seen[code] = true;
            data.places[code].from = text_of(r.find("de_donde"));
            data.places[code].to = text_of(r.find("a_donde"));
            if (data.places[code].from.empty() || data.places[code].to.empty()) {
                return fail(where + ": \"de_donde\" and \"a_donde\" are required");
            }
            h = mix_text(mix_text(h, data.places[code].from), data.places[code].to);
        } else if (kind == "razon") {
            ArrivalReasonPhrase phrase;
            const std::string reason = text_of(r.find("razon"));
            std::size_t code = kReasons;
            for (std::size_t n = 0; n < kReasonIds.size(); ++n) {
                if (kReasonIds[n] == reason) code = n;
            }
            if (code == kReasons) return fail(where + ": unknown \"razon\"");
            phrase.reason = static_cast<std::uint8_t>(code);
            const json::Value* sign = r.find("signo");
            const std::optional<std::int64_t> sg = sign != nullptr ? sign->as_int() : std::nullopt;
            if (!sg || (*sg != 1 && *sg != -1)) return fail(where + ": \"signo\" must be 1 or -1");
            phrase.sign = static_cast<std::int8_t>(*sg);
            if (const json::Value* which = r.find("cual")) {
                const std::string w = text_of(which);
                std::size_t s = kStateIds.size();
                for (std::size_t n = 0; n < kStateIds.size(); ++n) {
                    if (kStateIds[n] == w) s = n;
                }
                if (code != kReasonLarder || s == kStateIds.size()) return fail(where + ": \"cual\" only for the larder's states");
                phrase.which = static_cast<std::int8_t>(s + larder_code::kScarce);
            }
            phrase.text = text_of(r.find("texto"));
            if (phrase.text.empty()) return fail(where + ": missing \"texto\"");
            h = mix_text(h, phrase.text);
            data.phrases.push_back(std::move(phrase));
        } else {
            return fail(where + ": unknown \"tipo\"");
        }
    }
    for (std::size_t p = 0; p < std::size(kArrivalParameters); ++p) {
        if (!seen[p]) return fail("llegadas: missing parameter " + std::string(kArrivalParameters[p].id));
    }
    for (const std::uint8_t c : {kHunger, kRuinedTheft, kDispute, kKin, kNone}) {
        if (!group_seen[c]) return fail("llegadas: missing the groups of " + std::string(kCauseIds[c]));
        if (!brings_seen[c]) return fail("llegadas: missing what " + std::string(kCauseIds[c]) + " brings");
    }
    if (!brings_seen[kOrphan]) return fail("llegadas: missing what an orphan brings");
    if (!motive_seen) return fail("llegadas: missing llegada_motivo_registro (P1741)");
    data.brings_days[kRuinedFire] = data.brings_days[kRuinedTheft];
    data.groups[kRuinedFire] = data.groups[kRuinedTheft];
    for (std::uint8_t code = 0; code <= neighbour_code::kCastrovite; ++code) {
        if (!place_seen[code]) return fail("llegadas: missing the words of " + std::string(kNeighbourIds[code]));
    }
    // A phrase for each reason and sign the vote can show.
    const auto has = [&](std::uint8_t reason, std::int8_t which, std::int8_t sign) {
        const ArrivalReasonPhrase* p = data.phrase(reason, which, sign);
        return p != nullptr;
    };
    for (const std::uint8_t reason : {kReasonHost, kReasonKin, kReasonArms}) {
        if (!has(reason, -1, 1)) return fail("llegadas: missing the phrase of " + std::string(kReasonIds[reason]));
    }
    for (const std::uint8_t reason : {kReasonDistrust, kReasonMany}) {
        if (!has(reason, -1, -1)) return fail("llegadas: missing the phrase of " + std::string(kReasonIds[reason]));
    }
    for (const std::uint8_t reason : {kReasonCharacter, kReasonCause}) {
        if (!has(reason, -1, 1) || !has(reason, -1, -1)) {
            return fail("llegadas: missing a phrase of " + std::string(kReasonIds[reason]));
        }
    }
    for (std::uint8_t s = 0; s < 5; ++s) {
        const std::int32_t points = data.params.larder_points[s];
        if (points == 0) continue;
        if (!has(kReasonLarder, static_cast<std::int8_t>(s + larder_code::kScarce), points > 0 ? 1 : -1)) {
            return fail("llegadas: missing the phrase of the larder's " + std::string(kStateIds[s]));
        }
    }
    const ArrivalParams& p = data.params;
    if (p.share_min > p.share_max) return fail("llegadas: llegada_cuota_min must be <= llegada_cuota_max");
    if (p.alone_age_min > p.alone_age_max || p.couple_age_min > p.couple_age_max || p.mother_age_min > p.mother_age_max ||
        p.house_age_min > p.house_age_max || p.elder_age_min > p.elder_age_max) {
        return fail("llegadas: every age range must go up (min <= max)");
    }
    if (p.couple_age_min < p.mother_gap_min || p.mother_age_min < p.mother_gap_min || p.house_age_min < p.mother_gap_min) {
        return fail("llegadas: a woman with children is at least llegada_madre_hijo_min");
    }
    data.fingerprint = h;
    ArrivalLoadResult result;
    result.data = std::move(data);
    return result;
}

ArrivalLoadResult load_arrivals(const std::string& path) {
    const json::ParseResult parsed = json::parse_file(path);
    if (!parsed) {
        return fail(path + ":" + std::to_string(parsed.error.line) + ":" + std::to_string(parsed.error.column) + ": " +
                    parsed.error.message);
    }
    ArrivalLoadResult result = arrivals_from_json(*parsed.value);
    if (!result) result.error = path + ": " + result.error;
    return result;
}

// ------------------------------------------------------------------ system

ArrivalsSystem::ArrivalsSystem(ArrivalData data, const AgendaSystem* agenda, const DemographySystem* demography,
                               const AssemblySystem* assembly, const FoodSystem* food,
                               const NeighbourSystem* neighbours)
    : data_(std::move(data)),
      agenda_(agenda),
      demography_(demography),
      assembly_(assembly),
      food_(food),
      neighbours_(neighbours) {}

bool ArrivalsSystem::enable(World& world, SettlementId settlement, SettlementId mother) {
    if (enabled_ || !world.settlements().contains(settlement)) return false;
    enabled_ = true;
    settlement_ = settlement;
    mother_ = mother;
    enabled_day_ = world.days_elapsed();
    return true;
}

const Arrival* ArrivalsSystem::find(std::uint32_t number) const noexcept {
    if (number < 1 || number > arrivals_.size()) return nullptr;
    return &arrivals_[number - 1];
}

const Arrival* ArrivalsSystem::arrival_of(PersonId person) const noexcept {
    const auto it = std::lower_bound(newcomers_.begin(), newcomers_.end(), person,
                                     [](const Newcomer& n, PersonId p) { return n.person < p; });
    if (it == newcomers_.end() || it->person != person) return nullptr;
    return find(it->arrival);
}

bool ArrivalsSystem::foreign(PersonId person, std::int64_t day) const noexcept {
    const auto it = std::lower_bound(newcomers_.begin(), newcomers_.end(), person,
                                     [](const Newcomer& n, PersonId p) { return n.person < p; });
    if (it == newcomers_.end() || it->person != person) return false;
    const Arrival* a = find(it->arrival);
    if (a == nullptr || a->day > day) return false;
    return it->local_day < 0 || it->local_day > day;
}

bool ArrivalsSystem::no_vote(PersonId person, std::int64_t day) const noexcept {
    if (!foreign(person, day)) return false;
    const Arrival* a = arrival_of(person);
    return a != nullptr && day - a->day < kDaysPerYear;
}

bool ArrivalsSystem::away(PersonId person) const noexcept {
    return std::binary_search(away_.begin(), away_.end(), person);
}

PersonId ArrivalsSystem::arriving_partner(PersonId woman) const noexcept {
    const Arrival* a = arrival_of(woman);
    return a != nullptr && a->woman == woman ? a->man : kNobody;
}

std::int32_t ArrivalsSystem::brought_days(PersonId person) const noexcept {
    const Arrival* a = arrival_of(person);
    if (a == nullptr || a->cause >= kCauses) return 0;
    return data_.brings_days[a->cause];
}

PersonId ArrivalsSystem::host_of(PersonId person) const noexcept {
    const Arrival* a = arrival_of(person);
    return a != nullptr ? a->host : kNobody;
}

void ArrivalsSystem::rebuild_derived() {
    lodgers_.clear();
    away_.clear();
    for (const Arrival& a : arrivals_) {
        const bool lodged = a.state == kWaiting ||
                            (a.state == kStays && (a.group == kAlone || a.group == kMother || a.group == kOrphans));
        if (lodged && a.host != kNobody) {
            for (const PersonId m : a.members) lodgers_.emplace_back(m, a.host);
        }
        // Out of the world: a record that left, or (P1681) who fled a quarrel, from anywhere.
        if ((a.state == kGone || a.state == kEarly || a.state == kBack) &&
            (a.origin != neighbour_code::kAltoDoCastro || a.cause == kDispute)) {
            for (const PersonId m : a.members) away_.push_back(m);
            for (const PersonId m : a.taken) away_.push_back(m);
        }
    }
    std::sort(lodgers_.begin(), lodgers_.end());
    std::sort(away_.begin(), away_.end());
    away_.erase(std::unique(away_.begin(), away_.end()), away_.end());
}

std::uint8_t ArrivalsSystem::food_state(const World& world, std::span<const PersonId> members) const {
    if (food_ == nullptr || !food_->enabled_for(settlement_) || members.empty()) return larder_code::kEnough;
    const std::int64_t today = world.days_elapsed();
    const HouseFood house = food_->group(world, members, today);
    const std::int64_t just = food_->just_kcal(world, settlement_, house, today);
    const std::int64_t margin = food_->margin_line(just, house.need_day, 0);
    larder_rules::Lines lines;
    lines.at = {house.need_day * data_.params.scarce_days, just, margin, trade_rules::spare_line(margin)};
    return larder_rules::state(house.food + house.acorns, lines, larder_code::kNoState, Fixed::zero());
}

std::vector<PersonId> ArrivalsSystem::house_members_of(const World& world, PersonId person) const {
    std::vector<PersonId> out;
    if (agenda_ == nullptr || person == kNobody || person > world.people().size()) return out;
    const std::int64_t today = world.days_elapsed();
    const std::vector<PersonId> houses = provisional_households(world, agenda_->data().params, demography_, today);
    const PersonId h = houses[person - 1];
    if (h == kNobody) return out;
    for (const PersonId id : world.people().living()) {
        if (houses[id - 1] == h) out.push_back(id);
    }
    return out;
}

std::uint8_t ArrivalsSystem::push_cause(const World& world, std::uint8_t code, const Facts& facts, Fixed& push) const {
    const ArrivalParams& p = data_.params;
    const NeighbourState& s = neighbours_->state(code);
    const std::int64_t today = world.days_elapsed();
    if (s.hunger >= neighbours_->neighbours().params.hunger_threshold) {
        push = p.push_hunger;
        return kHunger;
    }
    // Ruined: a theft between neighbours (P1573: never one of ours) or a fire
    // of our mountain that reached them, in the last llegada_arruinada_dias.
    if (s.last_robbed >= 0 && today - s.last_robbed <= p.ruined_days) {
        push = p.push_ruined;
        return kRuinedTheft;
    }
    if (facts.fire_day[code] >= 0 && today - facts.fire_day[code] <= p.ruined_days) {
        push = p.push_ruined;
        return kRuinedFire;
    }
    push = Fixed::one();
    return kNone;
}

ArrivalsSystem::Facts ArrivalsSystem::facts_of(const World& world) const {
    Facts f;
    f.fire_day.fill(-1);
    f.raid_day.fill(-1);
    const std::int64_t today = world.days_elapsed();
    const std::int64_t span = std::max(data_.params.ruined_days, data_.params.our_raid_days);
    for (const Event& e : world.events().between(std::max<std::int64_t>(0, today - span), today)) {
        if (e.object >= neighbour_code::kCount) continue;
        if (e.kind == event_kind::kFireEscape && mountain_value::kind_of(e.value) == mountain_code::kNeighbour) {
            f.fire_day[e.object] = e.day;
        } else if (e.kind == event_kind::kRaid) {
            f.raid_day[e.object] = e.day;
        }
    }
    std::vector<PersonId> everyone;
    for (const PersonId id : world.people().living()) {
        const SettlementId home = world.people().all()[id - 1].home;
        if (home == settlement_) everyone.push_back(id);
        if (home == mother_ && mother_ != kNoSettlement) ++f.mother_size;
    }
    f.food = forced_food_ != larder_code::kNoState ? forced_food_ : food_state(world, everyone);
    return f;
}

ArrivalDraw ArrivalsSystem::draw_of(const World& world, std::uint8_t code) const {
    return draw_of(world, code, facts_of(world));
}

ArrivalDraw ArrivalsSystem::draw_of(const World& world, std::uint8_t code, const Facts& facts) const {
    ArrivalDraw d;
    d.neighbour = code;
    if (!enabled_ || neighbours_ == nullptr || !neighbours_->enabled() || code > neighbour_code::kCastrovite) return d;
    if (!neighbours_->exists(world, code, world.date().year)) return d;
    if (code == neighbour_code::kAltoDoCastro && !world.settlements().contains(mother_)) return d;
    d.exists = true;
    const ArrivalParams& p = data_.params;
    const NeighbourState& s = neighbours_->state(code);
    d.cause = push_cause(world, code, facts, d.push);
    // The share that comes here (§3.3).
    Fixed share = std::clamp(Fixed::ratio(s.kinship, 100) * p.share_kinship, p.share_min, p.share_max);
    const NeighbourParams& np = neighbours_->neighbours().params;
    if (s.fame >= np.fame_high) share = share * p.share_fame_high;
    if (s.fame <= np.fame_low) share = share * p.share_fame_low;
    if (facts.food >= larder_code::kScarce && facts.food <= larder_code::kSpare) share = share * p.share_food[facts.food - larder_code::kScarce];
    std::uint8_t concord = concord_code::kTense;
    if (prestige_ != nullptr && prestige_->enabled_for(settlement_)) concord = prestige_->castro(settlement_)->concord;
    if (concord <= concord_code::kBad) share = share * p.share_concord[concord];
    share = std::clamp(share, p.share_min, p.share_max);
    // P1573: we went to their castro (804) in the last year: they go elsewhere.
    const std::int64_t today = world.days_elapsed();
    if (facts.raid_day[code] >= 0 && today - facts.raid_day[code] <= p.our_raid_days) share = share * p.share_our_raid;
    d.share = share;
    const std::int32_t size = code == neighbour_code::kAltoDoCastro ? facts.mother_size : s.size;
    d.chance = std::min(Fixed::one(), p.leave_base * Fixed::ratio(size, 50 * 12) * d.push * share);
    return d;
}

std::int64_t ArrivalsSystem::next_vote_day(const World& world, std::int64_t from) const {
    if (assembly_ == nullptr) return -1;
    std::int64_t day = assembly_->next_assembly_day(world, from);
    while (day >= 0 && day - from < data_.params.vote_min_days) day = assembly_->next_assembly_day(world, day);
    return day;
}

PersonId ArrivalsSystem::choose_host(const World& world, std::span<const PersonId> members, bool& kin,
                                     PersonId exclude_house) const {
    kin = false;
    if (agenda_ == nullptr) return kNobody;
    const People& people = world.people();
    const std::span<const Person> all = people.all();
    const std::int64_t today = world.days_elapsed();
    const std::vector<PersonId> houses = provisional_households(world, agenda_->data().params, demography_, today);
    const auto mine = [&](PersonId id) { return std::find(members.begin(), members.end(), id) != members.end(); };
    const auto guest = [&](PersonId id) {
        return std::any_of(lodgers_.begin(), lodgers_.end(), [&](const auto& l) { return l.first == id; });
    };
    // 1. The nearest kin here (llegada_pariente_suma), of any of them.
    PersonId best = kNobody;
    int best_total = 0;
    int best_farther = 0;
    for (const PersonId m : members) {
        const Ancestry line(people, m, Ancestry::kMaxDepth);
        if (line.size() <= 1) continue;
        for (const PersonId id : people.living()) {
            if (all[id - 1].home != settlement_ || mine(id) || guest(id) || houses[id - 1] == exclude_house) continue;
            const std::optional<Kinship> k = kinship(line, Ancestry(people, id, Ancestry::kMaxDepth));
            if (!k) continue;
            const int total = k->up_a + k->up_b;
            if (total > data_.params.kin_total) continue;
            if (best == kNobody || total < best_total || (total == best_total && k->farther() < best_farther)) {
                best = id;
                best_total = total;
                best_farther = k->farther();
            }
        }
    }
    if (best != kNobody) {
        kin = true;
        return best;
    }
    // 2. Without kin, the house with most food over its margin that is not
    //    short (P1560; the core has no «house that heads the castro»: ADR 0091),
    //    a house whose head «es de dar» first (P1659: generosity above zero).
    if (food_ == nullptr || !food_->enabled_for(settlement_)) {
        for (const PersonId id : people.living()) {
            if (all[id - 1].home == settlement_ && !mine(id) && !guest(id) && houses[id - 1] != exclude_house) return id;
        }
        return kNobody;
    }
    PersonId host = kNobody;
    std::int64_t best_over = 0;
    bool best_giving = false;
    for (const HouseFood& h : food_->houses(world, settlement_)) {
        if (h.house == exclude_house || h.members.empty()) continue;
        if (std::any_of(h.members.begin(), h.members.end(), [&](PersonId id) { return mine(id); })) continue;
        PersonId head = assembly_ != nullptr ? assembly_->head_of(world, h.members, today) : kNobody;
        if (head == kNobody) head = h.members.front();
        if (guest(head)) continue;
        if (food_state(world, h.members) <= larder_code::kScarce) continue;
        const std::int64_t just = food_->just_kcal(world, settlement_, h, today);
        const std::int64_t over = h.food + h.acorns - food_->margin_line(just, h.need_day, 0);
        const bool giving = assembly_ != nullptr && assembly_->generosity_of(world, head) > Fixed::zero();
        if (host == kNobody || (giving && !best_giving) || (giving == best_giving && over > best_over)) {
            host = head;
            best_over = over;
            best_giving = giving;
        }
    }
    return host;
}

std::vector<PersonId> ArrivalsSystem::pick_from_mother(World& world, std::uint8_t group, Rng& rng, PersonId& woman,
                                                       PersonId& man) const {
    woman = kNobody;
    man = kNobody;
    std::vector<PersonId> out;
    if (demography_ == nullptr || agenda_ == nullptr || !world.settlements().contains(mother_)) return out;
    const People& people = world.people();
    const std::span<const Person> all = people.all();
    const std::int64_t today = world.days_elapsed();
    const std::int64_t dependent = (demography_->params().dependent_age * Fixed::from_int(kDaysPerYear)).floor_int();
    const auto here = [&](PersonId id) { return id != kNobody && !all[id - 1].is_dead() && all[id - 1].home == mother_; };
    const auto age = [&](PersonId id) { return People::age_years(all[id - 1], today); };
    // Living children under the dependent age of a person, at Alto do Castro.
    const auto dependents = [&](PersonId parent) {
        std::vector<PersonId> kids;
        for (const PersonId c : people.children_of(parent)) {
            if (here(c) && today - all[c - 1].birth_day < dependent) kids.push_back(c);
        }
        return kids;
    };
    std::vector<std::vector<PersonId>> candidates;
    if (group == kHouse) {
        const std::vector<PersonId> houses = provisional_households(world, agenda_->data().params, demography_, today);
        std::vector<PersonId> ids;
        std::vector<std::vector<PersonId>> groups;
        for (const PersonId id : people.living()) {
            if (!here(id) || houses[id - 1] == kNobody) continue;
            const PersonId h = houses[id - 1];
            const auto it = std::lower_bound(ids.begin(), ids.end(), h);
            const auto at = static_cast<std::size_t>(it - ids.begin());
            if (it == ids.end() || *it != h) {
                ids.insert(it, h);
                groups.insert(groups.begin() + static_cast<std::ptrdiff_t>(at), std::vector<PersonId>{});
            }
            groups[at].push_back(id);
        }
        for (std::vector<PersonId>& g : groups) {
            if (static_cast<std::int32_t>(g.size()) >= data_.params.many_people) candidates.push_back(std::move(g));
        }
    } else {
        for (const PersonId id : people.living()) {
            if (!here(id) || age(id) < data_.params.alone_age_min) continue;
            const PersonId partner = demography_->partner_of(id);
            const bool widowed = !demography_->partners_of(id).empty() && partner == kNobody;
            const std::vector<PersonId> kids = dependents(id);
            if (group == kAlone) {
                if (partner != kNobody || !kids.empty()) continue;
                if (!widowed && age(id) > data_.params.alone_age_max) continue;
                candidates.push_back({id});
            } else if (group == kCouple) {
                if (all[id - 1].sex != Sex::Female || !here(partner)) continue;
                std::vector<PersonId> g = {id, partner};
                for (const PersonId k : kids) g.push_back(k);
                for (const PersonId k : dependents(partner)) {
                    if (std::find(g.begin(), g.end(), k) == g.end()) g.push_back(k);
                }
                candidates.push_back(std::move(g));
            } else if (group == kMother) {
                if (all[id - 1].sex != Sex::Female || !widowed || kids.empty() || kids.size() > 3) continue;
                std::vector<PersonId> g = {id};
                for (const PersonId k : kids) g.push_back(k);
                candidates.push_back(std::move(g));
            }
        }
    }
    // 0093: never a group with someone of a wedding with a neighbour (who came by it can end up at Alto do Castro).
    if (weddings_ != nullptr && weddings_->enabled() && !weddings_->weddings().empty()) {
        std::erase_if(candidates, [&](const std::vector<PersonId>& g) {
            return std::any_of(g.begin(), g.end(), [&](PersonId id) { return weddings_->wedding_of(id) != nullptr; });
        });
    }
    if (candidates.empty()) return out;
    out = candidates[static_cast<std::size_t>(rng.uniform_int(0, static_cast<std::int64_t>(candidates.size()) - 1))];
    std::sort(out.begin() + 1, out.end());
    return out;
}

std::vector<PersonId> ArrivalsSystem::create_people(World& world, std::uint8_t group, std::uint8_t cause, Rng& rng,
                                                    PersonId& woman, PersonId& man) {
    woman = kNobody;
    man = kNobody;
    const ArrivalParams& p = data_.params;
    const std::int64_t today = world.days_elapsed();
    const auto birth = [&](std::int64_t age) { return today - years_days(age) - rng.uniform_int(0, kDaysPerYear - 1); };
    std::vector<PersonId> out;
    const auto add = [&](std::int64_t born, Sex sex, PersonId mother, PersonId father) {
        const PersonId id = world.add_founder(born, sex, mother, father, kNoSettlement);
        if (id != kNobody) out.push_back(id);
        return id;
    };
    const auto children = [&](PersonId mother, PersonId father, std::int64_t mother_age, std::int64_t lo, std::int64_t hi) {
        const std::int64_t n = rng.uniform_int(lo, hi);
        const std::int64_t oldest = std::min<std::int64_t>(p.child_age_max, mother_age - p.mother_gap_min);
        for (std::int64_t i = 0; i < n && oldest >= 0; ++i) {
            const std::int64_t a = rng.uniform_int(0, oldest);
            // Never born before the mother was llegada_madre_hijo_min.
            std::int64_t born = birth(a);
            const std::int64_t first = world.people().all()[mother - 1].birth_day + years_days(p.mother_gap_min);
            born = std::clamp(born, first, today);
            (void)add(born, rng.chance(Fixed::ratio(1, 2)) ? Sex::Female : Sex::Male, mother, father);
        }
    };
    if (group == kAlone) {
        const bool male = cause == kDispute ? rng.chance(p.dispute_man) : rng.chance(Fixed::ratio(1, 2));
        (void)add(birth(rng.uniform_int(p.alone_age_min, p.alone_age_max)), male ? Sex::Male : Sex::Female, kNobody,
                  kNobody);
    } else if (group == kCouple || group == kHouse) {
        const bool house = group == kHouse;
        const std::int64_t her_age = rng.uniform_int(house ? p.house_age_min : p.couple_age_min,
                                                     house ? p.house_age_max : p.couple_age_max);
        const std::int64_t his_age = her_age + rng.uniform_int(0, p.couple_gap_max);
        PersonId elder = kNobody;
        if (house) {
            const std::int64_t elder_age =
                std::max<std::int64_t>(rng.uniform_int(p.elder_age_min, p.elder_age_max), his_age + p.mother_gap_min);
            elder = add(birth(elder_age), Sex::Female, kNobody, kNobody);
        }
        woman = add(birth(her_age), Sex::Female, kNobody, kNobody);
        std::int64_t his_birth = birth(his_age);
        if (elder != kNobody) {
            his_birth = std::max(his_birth, world.people().all()[elder - 1].birth_day + years_days(p.mother_gap_min));
        }
        man = add(his_birth, Sex::Male, elder, kNobody);
        if (woman == kNobody || man == kNobody) return {};
        children(woman, man, her_age, house ? 2 : 0, house ? 3 : 2);
        // Who leads them is the man; then her, then the others.
        std::vector<PersonId> ordered = {man, woman};
        for (const PersonId id : out) {
            if (id != man && id != woman) ordered.push_back(id);
        }
        out = std::move(ordered);
    } else if (group == kMother) {
        const std::int64_t her_age = rng.uniform_int(p.mother_age_min, p.mother_age_max);
        const PersonId mother = add(birth(her_age), Sex::Female, kNobody, kNobody);
        if (mother == kNobody) return {};
        children(mother, kNobody, her_age, 1, 3);
    }
    for (const PersonId id : out) (void)world.move_person(id, settlement_, event_kind::move_reason::kArrival);
    return out;
}

bool ArrivalsSystem::try_arrival(World& world, std::uint8_t origin, std::uint8_t cause, std::uint8_t group, bool blood,
                                 Rng& rng) {
    PersonId woman = kNobody;
    PersonId man = kNobody;
    std::vector<PersonId> members;
    const bool from_mother = origin == neighbour_code::kAltoDoCastro;
    if (from_mother) {
        members = pick_from_mother(world, group, rng, woman, man);
        woman = kNobody;  // a real couple is already one
        man = kNobody;
    }
    if (from_mother && members.empty()) return false;
    const std::int64_t today = world.days_elapsed();
    const std::int64_t vote_day = next_vote_day(world, today);
    if (vote_day < 0) return false;
    // The host first: with people of Alto do Castro, their kin here.
    bool kin = false;
    PersonId host = kNobody;
    if (from_mother) {
        host = choose_host(world, members, kin, kNobody);
        if (host == kNobody) return false;
        for (const PersonId id : members) (void)world.move_person(id, settlement_, event_kind::move_reason::kArrival);
    } else {
        host = choose_host(world, {}, kin, kNobody);
        if (host == kNobody) return false;
        members = create_people(world, group, cause, rng, woman, man);
        if (members.empty()) return false;
    }
    if (cause == kNone && kin) cause = kKin;
    Arrival a;
    a.number = static_cast<std::uint32_t>(arrivals_.size() + 1);
    a.day = today;
    a.origin = origin;
    a.cause = cause;
    a.blood = blood;
    a.group = group;
    a.has_kin = kin;
    a.members = members;
    a.woman = woman;
    a.man = man;
    a.host = host;
    a.vote_day = vote_day;
    if (group == kHouse) last_house_day_ = today;
    const std::span<const Person> all = world.people().all();
    for (const PersonId id : members) {
        Newcomer n;
        n.person = id;
        n.arrival = a.number;
        if (People::age_years(all[id - 1], today) < data_.params.local_age) n.local_day = today;
        newcomers_.insert(std::upper_bound(newcomers_.begin(), newcomers_.end(), id,
                                           [](PersonId p, const Newcomer& x) { return p < x.person; }),
                          n);
    }
    world.record_event(event_kind::kArrival, members.front(), host,
                       arrival_value::arrival(a.number, origin, cause, group,
                                              static_cast<std::uint8_t>(std::min<std::size_t>(members.size(), 255)), blood));
    arrivals_.push_back(std::move(a));
    return true;
}

void ArrivalsSystem::monthly_draw(World& world) {
    const std::int64_t today = world.days_elapsed();
    const std::int32_t year = world.date().year;
    // Topes (§3.4): one waiting at a time, llegada_tope_anio a year.
    std::int32_t this_year = 0;
    bool waiting = false;
    for (const Arrival& a : arrivals_) {
        if (a.cause == kOrphan) continue;
        waiting = waiting || a.state == kWaiting;
        if (date_from_days(world.config().start_year, a.day).year == year) ++this_year;
    }
    const Facts facts = facts_of(world);
    if (waiting || this_year >= data_.params.cap_year) {
        // P1689: what was not drawn (counters only: no draw, no state).
        std::int64_t n = 0;
        Fixed lost;  // P1740: the requests expected of them
        for (std::uint8_t code = 0; code <= neighbour_code::kCastrovite; ++code) {
            const ArrivalDraw d = draw_of(world, code, facts);
            if (!d.exists) continue;
            ++n;
            lost += d.chance;
        }
        if (waiting) {
            stats_.skipped_waiting += n;
            ++stats_.months_waiting;
            stats_.lost_waiting += lost;
        } else {
            stats_.skipped_cap += n;
            stats_.lost_cap += lost;
        }
        return;
    }
    for (std::uint8_t code = 0; code <= neighbour_code::kCastrovite; ++code) {
        const ArrivalDraw d = draw_of(world, code, facts);
        if (!d.exists) continue;
        ++stats_.months[code];
        stats_.push_sum[code] += d.push;
        if (d.cause < kCauses) ++stats_.causes[d.cause];
        Rng rng = world.stream(stream_key(kPurposeDraw, code, static_cast<std::uint64_t>(today)));
        if (!rng.chance(d.chance)) continue;
        std::uint8_t cause = d.cause;
        bool blood = false;
        if (cause == kNone && rng.chance(data_.params.dispute_base)) {
            cause = kDispute;
            blood = rng.chance(data_.params.dispute_blood);
        }
        std::array<std::int32_t, kGroups> weights = data_.groups[group_row(cause)];
        if (last_house_day_ >= 0 && today - last_house_day_ < years_days(data_.params.house_years)) weights[kHouse] = 0;
        const std::size_t group = pick_share(weights, rng);
        if (group >= kGroups) continue;
        if (try_arrival(world, code, cause, static_cast<std::uint8_t>(group), blood, rng)) return;  // one a month
    }
}

std::uint8_t ArrivalsSystem::record_motives_fit(const World& world, const Arrival& a) const {
    std::uint8_t fit = 1U << kMotiveNone;
    const std::span<const Person> all = world.people().all();
    if (a.members.empty() || a.members.front() == kNobody || a.members.front() > all.size()) return fit;
    const std::int64_t age = People::age_years(all[a.members.front() - 1], a.day);
    const ArrivalData::RecordMotive& m = data_.record_motive;
    if (age >= m.widowed_age_min && (a.group == kAlone || a.group == kMother)) fit |= 1U << kMotiveWidowed;
    if (a.group == kAlone && age >= m.siblings_age_min && age <= m.siblings_age_max) fit |= 1U << kMotiveSiblings;
    if (a.group == kAlone && age >= m.nobody_age_min) fit |= 1U << kMotiveNobody;
    // P1762: two adults of the arrival who are a couple, with their children or without.
    const auto member = [&](PersonId q) { return std::find(a.members.begin(), a.members.end(), q) != a.members.end(); };
    const auto adult = [&](PersonId q) {
        return q != kNobody && q <= all.size() && People::age_years(all[q - 1], a.day) >= data_.params.alone_age_min;
    };
    if (a.woman != kNobody && a.man != kNobody && member(a.woman) && member(a.man) && adult(a.woman) && adult(a.man)) {
        fit |= 1U << kMotivePair;
    }
    return fit;
}

std::uint8_t ArrivalsSystem::motive(const World& world, const Arrival& a) const {
    if (a.members.empty() || a.cause != kNone) return kMotiveNone;
    const std::span<const Person> all = world.people().all();
    const PersonId id = a.members.front();
    if (id == kNobody || id > all.size()) return kMotiveNone;
    if (a.origin != neighbour_code::kAltoDoCastro) {
        // P1741: told by them; nothing of their family is known, so nothing can contradict it.
        const std::uint8_t fit = record_motives_fit(world, a);
        std::array<std::int32_t, kMotives> weights{};
        for (std::uint8_t k = 0; k < kMotives; ++k) weights[k] = (fit >> k) & 1U ? data_.record_motive.weights[k] : 0;
        Rng rng = world.stream(stream_key(kPurposeMotive, a.number, static_cast<std::uint64_t>(a.day)));
        const std::size_t k = pick_share(weights, rng);
        return k < kMotives ? static_cast<std::uint8_t>(k) : kMotiveNone;
    }
    // P1688 (Roi; Iria, segunda tanda, [RECONSTRUCCIÓN]): the first that holds of their life.
    const Person& p = all[id - 1];
    const auto alive_then = [&](PersonId q) {
        return q != kNobody && q <= all.size() && (!all[q - 1].is_dead() || all[q - 1].death_day > a.day);
    };
    if (demography_ != nullptr) {
        for (const PersonId partner : demography_->partners_of(id)) {
            if (partner == kNobody || partner > all.size() || !all[partner - 1].is_dead()) continue;
            const std::int64_t died = all[partner - 1].death_day;
            if (died <= a.day && died + 3 * kDaysPerYear >= a.day) return kMotiveWidowed;
        }
    }
    std::int32_t siblings = 0;
    if (p.mother != kNobody || p.father != kNobody) {
        for (const PersonId s : world.people().children_of(p.mother != kNobody ? p.mother : p.father)) {
            if (s == id || all[s - 1].sex != p.sex || !alive_then(s) || all[s - 1].home == settlement_) continue;
            ++siblings;
        }
    }
    if (siblings >= 3) return kMotiveSiblings;
    const PersonId partner = demography_ != nullptr ? demography_->partner_of(id) : kNobody;
    const bool partnered = partner != kNobody && alive_then(partner);
    const bool parents = alive_then(p.mother) || alive_then(p.father);
    if (People::age_years(p, a.day) >= 25 && !partnered && !parents && a.members.size() == 1) return kMotiveNobody;
    return kMotiveNone;
}

void ArrivalsSystem::orphans(World& world) {
    if (agenda_ == nullptr || assembly_ == nullptr || !world.settlements().contains(mother_)) return;
    const std::int64_t today = world.days_elapsed();
    const People& people = world.people();
    const std::span<const Person> all = people.all();
    std::vector<PersonId> dead;
    for (const Event& e : world.events().between(today - 1, today - 1)) {
        if (e.kind == event_kind::kDeath && e.subject >= 1 && e.subject <= all.size() && all[e.subject - 1].home == mother_) {
            dead.push_back(e.subject);
        }
    }
    if (dead.empty()) return;
    const std::int32_t work_age = agenda_->data().params.work_age;
    const auto orphan = [&](PersonId c) {
        const Person& q = all[c - 1];
        if (q.is_dead() || q.home != mother_ || People::age_years(q, today) >= work_age) return false;
        for (const PersonId parent : {q.mother, q.father}) {
            if (parent != kNobody && !all[parent - 1].is_dead()) return false;
        }
        return true;
    };
    std::vector<PersonId> kids;
    for (const PersonId d : dead) {
        for (const PersonId c : people.children_of(d)) {
            if (orphan(c)) kids.push_back(c);
        }
    }
    std::sort(kids.begin(), kids.end());
    kids.erase(std::unique(kids.begin(), kids.end()), kids.end());
    if (kids.empty()) return;
    const std::vector<PersonId> houses = provisional_households(world, agenda_->data().params, demography_, today);
    // The heads of the houses of both castros.
    std::vector<PersonId> heads;
    {
        std::vector<PersonId> ids;
        std::vector<std::vector<PersonId>> groups;
        for (const PersonId id : people.living()) {
            const SettlementId home = all[id - 1].home;
            if ((home != mother_ && home != settlement_) || houses[id - 1] == kNobody) continue;
            const PersonId h = houses[id - 1];
            const auto it = std::lower_bound(ids.begin(), ids.end(), h);
            const auto at = static_cast<std::size_t>(it - ids.begin());
            if (it == ids.end() || *it != h) {
                ids.insert(it, h);
                groups.insert(groups.begin() + static_cast<std::ptrdiff_t>(at), std::vector<PersonId>{});
            }
            groups[at].push_back(id);
        }
        for (const std::vector<PersonId>& g : groups) {
            const PersonId head = assembly_->head_of(world, g, today);
            if (head != kNobody) heads.push_back(head);
        }
    }
    std::vector<bool> done(all.size() + 1, false);
    for (const PersonId c : kids) {
        if (done[c]) continue;
        const Ancestry line(people, c, Ancestry::kMaxDepth);
        PersonId best = kNobody;
        int best_total = 0;
        int best_farther = 0;
        for (const PersonId head : heads) {
            const std::optional<Kinship> k = kinship(line, Ancestry(people, head, Ancestry::kMaxDepth));
            if (!k) continue;
            const int total = k->up_a + k->up_b;
            if (best == kNobody || total < best_total || (total == best_total && k->farther() < best_farther) ||
                (total == best_total && k->farther() == best_farther && head < best)) {
                best = head;
                best_total = total;
                best_farther = k->farther();
            }
        }
        // The orphans of the same parents go together.
        std::vector<PersonId> group;
        for (const PersonId o : kids) {
            if (!done[o] && all[o - 1].mother == all[c - 1].mother && all[o - 1].father == all[c - 1].father) group.push_back(o);
        }
        for (const PersonId o : group) done[o] = true;
        if (best == kNobody || all[best - 1].home != settlement_) continue;
        Arrival a;
        a.number = static_cast<std::uint32_t>(arrivals_.size() + 1);
        a.day = today;
        a.origin = neighbour_code::kAltoDoCastro;
        a.cause = kOrphan;
        a.group = kOrphans;
        a.state = kStays;
        a.has_kin = true;
        a.members = group;
        a.host = best;
        a.end_day = today;
        for (const PersonId o : group) {
            (void)world.move_person(o, settlement_, event_kind::move_reason::kOrphan);
            Newcomer n;
            n.person = o;
            n.arrival = a.number;
            if (People::age_years(all[o - 1], today) < data_.params.local_age) n.local_day = today;
            newcomers_.insert(std::upper_bound(newcomers_.begin(), newcomers_.end(), o,
                                               [](PersonId p, const Newcomer& x) { return p < x.person; }),
                              n);
        }
        world.record_event(event_kind::kArrival, group.front(), best,
                           arrival_value::arrival(a.number, a.origin, kOrphan, kOrphans,
                                                  static_cast<std::uint8_t>(std::min<std::size_t>(group.size(), 255)), false));
        for (const PersonId o : group) world.record_event(event_kind::kOrphanArrives, o, best, a.number);
        arrivals_.push_back(std::move(a));
    }
}

std::vector<PersonId> ArrivalsSystem::who_leaves(const World& world, const Arrival& a, std::uint8_t why) const {
    const People& people = world.people();
    const std::span<const Person> all = people.all();
    const std::int64_t today = world.days_elapsed();
    const auto here = [&](PersonId id) {
        return id != kNobody && id <= all.size() && !all[id - 1].is_dead() && all[id - 1].home == settlement_;
    };
    std::vector<PersonId> going;
    for (const PersonId id : a.members) {
        if (!here(id)) continue;
        // Who became «de aquí» stays (going back by hunger only takes the «de fuera»);
        // a child among them goes with its parents below (H-F1).
        if (why == kLeftBack && !foreign(id, today)) continue;
        going.push_back(id);
    }
    std::sort(going.begin(), going.end());
    const auto goes = [&](PersonId id) { return std::binary_search(going.begin(), going.end(), id); };
    // H-F1: whoever has a partner here who does not go stays with them.
    if (demography_ != nullptr) {
        for (bool changed = true; changed;) {
            changed = false;
            for (std::size_t i = 0; i < going.size(); ++i) {
                const PersonId partner = demography_->partner_of(going[i]);
                if (partner != kNobody && here(partner) && !goes(partner)) {
                    going.erase(going.begin() + static_cast<std::ptrdiff_t>(i));
                    changed = true;
                    break;
                }
            }
        }
    }
    if (going.empty()) return going;
    // H-F1: the children under adult_age living here go with them (also the
    // ones born here, and the ones come under de_aqui_edad), unless a parent
    // of theirs stays here.
    const std::int32_t adult = agenda_ != nullptr ? agenda_->data().params.adult_age : 16;
    const auto minor = [&](PersonId id) { return here(id) && People::age_years(all[id - 1], today) < adult; };
    for (bool changed = true; changed;) {
        changed = false;
        std::vector<PersonId> kids;
        for (const PersonId m : a.members) {
            if (minor(m) && !goes(m)) kids.push_back(m);
        }
        for (const PersonId g : going) {
            for (const PersonId c : people.children_of(g)) {
                if (minor(c) && !goes(c)) kids.push_back(c);
            }
        }
        std::sort(kids.begin(), kids.end());
        kids.erase(std::unique(kids.begin(), kids.end()), kids.end());
        for (const PersonId c : kids) {
            const Person& q = all[c - 1];
            const bool parent_stays = (here(q.mother) && !goes(q.mother)) || (here(q.father) && !goes(q.father));
            if (parent_stays) continue;
            going.insert(std::upper_bound(going.begin(), going.end(), c), c);
            changed = true;
        }
    }
    return going;
}

void ArrivalsSystem::leave(World& world, Arrival& a, std::uint8_t why) {
    // P1681 (F2): who fled a quarrel and hears «no» (or goes before the assembly) cannot go back:
    // they leave the world, also from Alto do Castro (kept in the register, as a record).
    const bool to_mother = a.origin == neighbour_code::kAltoDoCastro && world.settlements().contains(mother_) &&
                           !(a.cause == kDispute && why != kLeftBack);
    const std::vector<PersonId> going = who_leaves(world, a, why);
    std::uint8_t gone = 0;
    PersonId lead = kNobody;
    // The members first (who leads them goes first in the log), then the children.
    std::vector<PersonId> order;
    for (const PersonId id : a.members) {
        if (std::binary_search(going.begin(), going.end(), id)) order.push_back(id);
    }
    for (const PersonId id : going) {
        if (std::find(a.members.begin(), a.members.end(), id) == a.members.end()) order.push_back(id);
    }
    for (const PersonId id : order) {
        const bool ok = to_mother ? world.move_person(id, mother_, event_kind::move_reason::kReturn)
                                  : world.leave_world(id, event_kind::move_reason::kReturn);
        if (!ok) continue;
        if (std::find(a.members.begin(), a.members.end(), id) == a.members.end()) a.taken.push_back(id);
        if (lead == kNobody) lead = id;
        if (gone < 255) ++gone;
    }
    a.state = why == kLeftBack ? kBack : why == kLeftEarly ? kEarly : kGone;
    a.end_day = world.days_elapsed();
    world.record_event(event_kind::kArrivalLeft, lead != kNobody ? lead : a.members.front(), to_mother ? mother_ : 0,
                       arrival_value::outcome(a.number, why, a.origin, 0, 0, gone));
}

void ArrivalsSystem::vote(World& world) {
    const std::int64_t today = world.days_elapsed();
    for (Arrival& a : arrivals_) {
        if (a.state != kWaiting || a.vote_day != today) continue;
        std::optional<AssemblyDecision> decision =
            assembly_ != nullptr ? assembly_->vote_take_in(world, today, *this, a) : std::nullopt;
        if (!decision) {
            // No assembly today after all (the castro changed): the next one.
            a.vote_day = next_vote_day(world, today);
            continue;
        }
        const ArrivalParams& p = data_.params;
        const bool yes = decision->outcome == assembly_outcome::kPassed;
        a.decision = std::move(decision);
        a.end_day = today;
        std::uint8_t distrust = 0;
        if (yes) {
            a.state = kStays;
            // A quarrel with blood: their castro takes it ill (§4.3; the claim of
            // acoger_reclama_pleito waits for the conflicts to read it: ADR 0091).
            if (a.cause == kDispute && a.blood) distrust = static_cast<std::uint8_t>(p.distrust_yes_blood);
        } else {
            a.state = kLeaving;
            const bool offence = a.has_kin || a.cause == kHunger;
            if (offence) {
                distrust = static_cast<std::uint8_t>(a.stance == kStanceAgainst ? p.distrust_no : p.distrust_no_alone);
            }
        }
        world.record_event(event_kind::kArrivalDecided, a.members.front(), a.host,
                           arrival_value::outcome(a.number, yes ? kDecidedYes : kDecidedNo, a.origin, distrust));
        // The prestige of the player's word (§4.3-§4.4), applied by the prestige today.
        if (prestige_ != nullptr && prestige_->enabled_for(settlement_)) {
            if (yes && a.stance == kStanceFor) {
                world.record_event(event_kind::kPrestigeSpent, settlement_, a.host,
                                   event_kind::prestige_value(-p.prestige_yes, prestige_code::kHosted));
            } else if (!yes && a.stance == kStanceAgainst) {
                const bool offence = a.has_kin || a.cause == kHunger;
                const PersonId blamed = a.has_kin ? a.host : kNobody;
                if (offence || blamed != kNobody) {
                    world.record_event(event_kind::kPrestigeSpent, settlement_, blamed,
                                       event_kind::prestige_value(offence ? p.prestige_no : 0, prestige_code::kTurnedAway));
                }
            }
        }
    }
}

void ArrivalsSystem::depart(World& world) {
    const std::int64_t today = world.days_elapsed();
    for (Arrival& a : arrivals_) {
        if (a.state == kLeaving && a.end_day < today) leave(world, a, kLeftNoPlace);
    }
}

void ArrivalsSystem::check_hosts(World& world) {
    const std::int64_t today = world.days_elapsed();
    const std::span<const Person> all = world.people().all();
    for (Arrival& a : arrivals_) {
        const bool lodged = a.state == kWaiting ||
                            (a.state == kStays && (a.group == kAlone || a.group == kMother || a.group == kOrphans));
        if (!lodged || a.host == kNobody) continue;
        // Everyone of them gone or dead: nothing to host.
        const bool anyone = std::any_of(a.members.begin(), a.members.end(), [&](PersonId id) {
            return !all[id - 1].is_dead() && all[id - 1].home == settlement_;
        });
        if (!anyone) continue;
        const Person& host = all[a.host - 1];
        const bool host_gone = host.is_dead() || host.home != settlement_;
        bool moved = false;
        if (host_gone) {
            // Another of the house of the host takes them (the house as it is now).
            bool kin = false;
            const PersonId next = choose_host(world, a.members, kin, kNobody);
            if (next == kNobody) continue;
            a.host = next;
            moved = a.state == kWaiting;
            rebuild_derived();
        } else if (a.state == kWaiting && (today % 7 == 0 || a.vote_day == today)) {
            // P1575 (H5): the host's house in shortage takes them to another.
            const std::vector<PersonId> house = house_members_of(world, a.host);
            if (food_state(world, house) > larder_code::kScarce) continue;
            const std::vector<PersonId> houses =
                provisional_households(world, agenda_->data().params, demography_, today);
            bool kin = false;
            const PersonId next = choose_host(world, a.members, kin, houses[a.host - 1]);
            if (next == kNobody || food_state(world, house_members_of(world, next)) <= larder_code::kScarce) {
                world.record_event(event_kind::kArrivalDecided, a.members.front(), a.host,
                                   arrival_value::outcome(a.number, kDecidedEarly, a.origin));
                leave(world, a, kLeftEarly);
                rebuild_derived();
                continue;
            }
            a.host = next;
            moved = true;
            rebuild_derived();
        }
        if (moved) {
            world.record_event(event_kind::kArrivalDecided, a.members.front(), a.host,
                               arrival_value::outcome(a.number, kDecidedMoved, a.origin));
        }
    }
}

void ArrivalsSystem::become_local(World& world) {
    const std::int64_t today = world.days_elapsed();
    const std::span<const Person> all = world.people().all();
    for (Newcomer& n : newcomers_) {
        if (n.local_day >= 0) continue;
        const Person& q = all[n.person - 1];
        if (q.is_dead() || q.home != settlement_) continue;
        const Arrival* a = find(n.arrival);
        if (a == nullptr || a->state != kStays) continue;
        std::uint8_t why = 0;
        if (today - a->day >= years_days(data_.params.local_years)) {
            why = kLocalYears;
        } else if (demography_ != nullptr) {
            const PersonId partner = demography_->partner_of(n.person);
            if (partner != kNobody && all[partner - 1].home == settlement_ && !foreign(partner, today)) why = kLocalUnion;
        }
        if (why == 0) continue;
        n.local_day = today;
        const std::uint8_t kin = why == kLocalUnion && neighbours_ != nullptr
                                     ? static_cast<std::uint8_t>(neighbours_->neighbours().params.kinship_marriage)
                                     : 0;
        world.record_event(event_kind::kArrivalLocal, n.person, 0, arrival_value::outcome(n.arrival, why, a->origin, 0, kin));
    }
}

void ArrivalsSystem::go_back(World& world) {
    const std::int64_t today = world.days_elapsed();
    for (Arrival& a : arrivals_) {
        if (a.state != kStays || a.cause != kHunger) continue;
        if (a.origin == neighbour_code::kAltoDoCastro && !world.settlements().contains(mother_)) continue;
        if (!neighbours_->exists(world, a.origin, world.date().year)) continue;
        if (a.back_tried || neighbours_->state(a.origin).hunger >= data_.params.back_hunger) continue;
        const bool anyone = std::any_of(a.members.begin(), a.members.end(), [&](PersonId id) {
            return world.people().all()[id - 1].home == settlement_ && foreign(id, today);
        });
        if (!anyone) continue;
        // P1568: the first harvest after the hunger of their castro is over, once.
        a.back_tried = true;
        Rng rng = world.stream(stream_key(kPurposeBack, a.number, static_cast<std::uint64_t>(today)));
        if (rng.chance(data_.params.back_chance)) leave(world, a, kLeftBack);
    }
}

void ArrivalsSystem::on_dawn(World& world) {
    if (!enabled_ || neighbours_ == nullptr || !neighbours_->enabled()) return;
    const std::int64_t today = world.days_elapsed();
    if (send_back_ != 0) {
        const std::uint32_t number = std::exchange(send_back_, 0);
        if (number <= arrivals_.size() && arrivals_[number - 1].state != kGone) {
            leave(world, arrivals_[number - 1], kLeftBack);
            rebuild_derived();
        }
    }
    const std::size_t before = arrivals_.size();
    orphans(world);
    depart(world);
    if (arrivals_.size() != before) rebuild_derived();
    // P1575 (GF11): the host's house is looked at before the vote, so it never votes in shortage.
    check_hosts(world);
    vote(world);
    if (std::any_of(arrivals_.begin(), arrivals_.end(), [&](const Arrival& a) { return a.end_day == today; })) {
        rebuild_derived();
    }
    const std::int32_t doy = world.date().day_of_year;
    if (day_of_month(doy) == 1 && month_of(doy) + 1 == data_.params.back_month) {
        go_back(world);
        rebuild_derived();
    }
    become_local(world);
    if (forced_.on) {
        forced_.on = false;
        Rng rng = world.stream(stream_key(kPurposeForced, forced_.origin, static_cast<std::uint64_t>(today)));
        const bool blood = forced_.cause == kDispute && rng.chance(data_.params.dispute_blood);
        (void)try_arrival(world, forced_.origin, forced_.cause, forced_.group, blood, rng);
        rebuild_derived();
    } else if (day_of_month(doy) == 1) {
        const std::size_t n = arrivals_.size();
        monthly_draw(world);
        if (arrivals_.size() != n) rebuild_derived();
    }
}

void ArrivalsSystem::on_day(World& /*world*/) {}

OrderResult ArrivalsSystem::on_order(World& world, const Order& order) {
    if (order.kind != order_kind::kSpeakForArrival) return OrderResult::not_mine();
    if (!enabled_) return OrderResult::rejected(order_reason::kNotPossible);
    if (life_ != nullptr && life_->mode() == play_mode::kLife) return OrderResult::rejected(order_reason::kNotInMode);
    if (order.target != 0 && order.target != settlement_) return OrderResult::rejected(order_reason::kInvalidTarget);
    if (order.params[0] < 1 || order.params[0] > static_cast<std::int64_t>(arrivals_.size()) || order.params[1] < 0 ||
        order.params[1] > 2 || order.params[2] != 0 || order.params[3] != 0) {
        return OrderResult::rejected(order_reason::kInvalidParams);
    }
    Arrival& a = arrivals_[static_cast<std::size_t>(order.params[0] - 1)];
    if (a.state != kWaiting || a.vote_day < world.days_elapsed()) return OrderResult::rejected(order_reason::kClosed);
    a.stance = static_cast<std::uint8_t>(order.params[1]);
    return OrderResult::applied();
}

std::array<std::int32_t, kReasons> ArrivalsSystem::take_in_points(const World& world, const Arrival& arrival,
                                                                  std::span<const PersonId> members, PersonId head,
                                                                  Fixed generosity, std::int64_t day) const {
    std::array<std::int32_t, kReasons> pts{};
    const ArrivalParams& p = data_.params;
    const People& people = world.people();
    const auto in = [&](PersonId id) { return std::find(members.begin(), members.end(), id) != members.end(); };
    const bool host = in(arrival.host);
    if (host) pts[kReasonHost] = p.points[kReasonHost];
    // Kin of whoever comes (llegada_pariente_suma), or of the host in the first degree.
    bool kin = false;
    for (const PersonId m : arrival.members) {
        if (kin || in(m)) break;
        const Ancestry line(people, m, Ancestry::kMaxDepth);
        if (line.size() <= 1) continue;
        for (const PersonId id : members) {
            if (std::find(arrival.members.begin(), arrival.members.end(), id) != arrival.members.end()) continue;
            const std::optional<Kinship> k = kinship(line, Ancestry(people, id, Ancestry::kMaxDepth));
            if (k && k->up_a + k->up_b <= p.kin_total) {
                kin = true;
                break;
            }
        }
    }
    if (!kin && !host && head != kNobody && arrival.host != kNobody) {
        const std::optional<Kinship> k = galsim::kinship(people, head, arrival.host, 2);
        kin = k && k->up_a + k->up_b <= 2;
    }
    if (kin) pts[kReasonKin] = p.points[kReasonKin];
    // Its food as the house is (with its guests: they eat from it; the same count as P1575's).
    const std::uint8_t state = food_state(world, members);
    if (state >= larder_code::kScarce && state <= larder_code::kSpare) pts[kReasonLarder] = p.larder_points[state - larder_code::kScarce];
    std::int32_t living = 0;
    for (const PersonId id : people.living()) {
        if (people.all()[id - 1].home == settlement_ && !foreign(id, day)) ++living;
    }
    if (living < p.arms_people) pts[kReasonArms] = p.points[kReasonArms];
    if (generosity > Fixed::zero()) pts[kReasonCharacter] = p.points[kReasonCharacter];
    if (generosity < Fixed::zero()) pts[kReasonCharacter] = -p.points[kReasonCharacter];
    if (arrival.cause == kHunger && arrival.has_kin) pts[kReasonCause] = p.points[kReasonCause];
    if (arrival.cause == kDispute && !kin && !host) pts[kReasonCause] = -p.dispute_points;
    if (neighbours_ != nullptr && neighbours_->state(arrival.origin).distrust >= p.distrust_line) {
        pts[kReasonDistrust] = -p.points[kReasonDistrust];
    }
    if (static_cast<std::int32_t>(arrival.members.size()) >= p.many_people) pts[kReasonMany] = -p.points[kReasonMany];
    return pts;
}

std::int8_t ArrivalsSystem::reason_which(const World& world, const Arrival& /*arrival*/, std::uint8_t reason,
                                         std::span<const PersonId> members, Fixed generosity) const {
    if (reason == kReasonLarder) return static_cast<std::int8_t>(food_state(world, members));
    if (reason == kReasonCharacter) return generosity >= Fixed::zero() ? assembly_code::kGenerous : assembly_code::kJealous;
    return -1;
}

// ------------------------------------------------------------------ save

namespace {
constexpr std::uint32_t kBlockVersion = 2;  // 2: Arrival::taken (H-F1)
}

std::uint64_t ArrivalsSystem::state_hash() const noexcept {
    std::uint64_t h = hash_mix(kHashSeed, data_.fingerprint);
    h = hash_mix(h, settlement_);
    h = hash_mix(h, mother_);
    h = hash_mix(h, static_cast<std::uint64_t>(enabled_day_));
    h = hash_mix(h, static_cast<std::uint64_t>(last_house_day_));
    h = hash_mix(h, arrivals_.size());
    for (const Arrival& a : arrivals_) {
        h = hash_mix(h, a.number);
        h = hash_mix(h, static_cast<std::uint64_t>(a.day));
        h = hash_mix(h, a.origin);
        h = hash_mix(h, a.cause);
        h = hash_mix(h, a.blood ? 1U : 0U);
        h = hash_mix(h, a.group);
        h = hash_mix(h, a.state);
        h = hash_mix(h, a.stance);
        h = hash_mix(h, a.has_kin ? 1U : 0U);
        h = hash_mix(h, a.members.size());
        for (const PersonId m : a.members) h = hash_mix(h, m);
        h = hash_mix(h, a.taken.size());
        for (const PersonId m : a.taken) h = hash_mix(h, m);
        h = hash_mix(h, a.woman);
        h = hash_mix(h, a.man);
        h = hash_mix(h, a.host);
        h = hash_mix(h, static_cast<std::uint64_t>(a.vote_day));
        h = hash_mix(h, static_cast<std::uint64_t>(a.end_day));
        h = hash_mix(h, a.back_tried ? 1U : 0U);
        h = hash_mix(h, a.decision ? 1U : 0U);
        if (a.decision) {
            const AssemblyDecision& d = *a.decision;
            h = hash_mix(h, d.outcome);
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
                for (const ShownReason& r : v.reasons) {
                    h = hash_mix(h, r.reason);
                    h = hash_mix(h, static_cast<std::uint64_t>(static_cast<std::uint8_t>(r.which)));
                    h = hash_mix(h, static_cast<std::uint64_t>(static_cast<std::uint8_t>(r.sign)));
                }
            }
        }
    }
    h = hash_mix(h, newcomers_.size());
    for (const Newcomer& n : newcomers_) {
        h = hash_mix(h, n.person);
        h = hash_mix(h, n.arrival);
        h = hash_mix(h, static_cast<std::uint64_t>(n.local_day));
    }
    return h;
}

void ArrivalsSystem::save(Writer& out) const {
    if (!enabled_) return;  // an empty block: off
    out.u32(kBlockVersion);
    out.u64(data_.fingerprint);
    out.u32(settlement_);
    out.u32(mother_);
    out.i64(enabled_day_);
    out.i64(last_house_day_);
    out.u32(static_cast<std::uint32_t>(arrivals_.size()));
    for (const Arrival& a : arrivals_) {
        out.i64(a.day);
        out.u8(a.origin);
        out.u8(a.cause);
        out.boolean(a.blood);
        out.u8(a.group);
        out.u8(a.state);
        out.u8(a.stance);
        out.boolean(a.has_kin);
        out.u32(static_cast<std::uint32_t>(a.members.size()));
        for (const PersonId m : a.members) out.u32(m);
        out.u32(static_cast<std::uint32_t>(a.taken.size()));
        for (const PersonId m : a.taken) out.u32(m);
        out.u32(a.woman);
        out.u32(a.man);
        out.u32(a.host);
        out.i64(a.vote_day);
        out.i64(a.end_day);
        out.boolean(a.back_tried);
        out.boolean(a.decision.has_value());
        if (a.decision) {
            const AssemblyDecision& d = *a.decision;
            out.i64(d.day);
            out.u32(d.settlement);
            out.u8(d.outcome);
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
                for (const ShownReason& r : v.reasons) {
                    out.u8(r.reason);
                    out.u8(static_cast<std::uint8_t>(r.which));
                    out.u8(static_cast<std::uint8_t>(r.sign));
                }
            }
        }
    }
    out.u32(static_cast<std::uint32_t>(newcomers_.size()));
    for (const Newcomer& n : newcomers_) {
        out.u32(n.person);
        out.u32(n.arrival);
        out.i64(n.local_day);
    }
}

bool ArrivalsSystem::load(Reader& in) {
    if (in.at_end()) {
        // An empty block: off (or a save of before the arrivals).
        enabled_ = false;
        settlement_ = kNoSettlement;
        mother_ = kNoSettlement;
        enabled_day_ = 0;
        last_house_day_ = -1;
        arrivals_.clear();
        newcomers_.clear();
        rebuild_derived();
        return true;
    }
    if (in.u32() != kBlockVersion || in.u64() != data_.fingerprint) return false;
    const SettlementId settlement = in.u32();
    const SettlementId mother = in.u32();
    const std::int64_t enabled_day = in.i64();
    const std::int64_t last_house = in.i64();
    const std::uint32_t count = in.u32();
    if (!in.ok() || settlement == kNoSettlement || enabled_day < 0 || last_house < -1 || count > in.remaining() / 40) {
        return false;
    }
    std::vector<Arrival> arrivals;
    arrivals.reserve(count);
    const auto valid_day = [](std::int64_t d) { return d >= -1 && d <= World::kMaxDaysElapsed; };
    for (std::uint32_t i = 0; i < count; ++i) {
        Arrival a;
        a.number = i + 1;
        a.day = in.i64();
        a.origin = in.u8();
        a.cause = in.u8();
        a.blood = in.boolean();
        a.group = in.u8();
        a.state = in.u8();
        a.stance = in.u8();
        a.has_kin = in.boolean();
        const std::uint32_t members = in.u32();
        if (!in.ok() || a.day < 0 || a.day > World::kMaxDaysElapsed || a.origin > neighbour_code::kCastrovite ||
            a.cause >= kCauses || a.group > kOrphans || a.state > kBack || a.stance > kStanceAgainst || members == 0 ||
            members > 255 || members > in.remaining() / 4 || (!arrivals.empty() && a.day < arrivals.back().day)) {
            return false;
        }
        for (std::uint32_t m = 0; m < members; ++m) {
            const PersonId id = in.u32();
            if (id == kNobody) return false;
            a.members.push_back(id);
        }
        const std::uint32_t taken = in.u32();
        if (!in.ok() || taken > 255 || taken > in.remaining() / 4) return false;
        for (std::uint32_t m = 0; m < taken; ++m) {
            const PersonId id = in.u32();
            if (id == kNobody) return false;
            a.taken.push_back(id);
        }
        a.woman = in.u32();
        a.man = in.u32();
        a.host = in.u32();
        a.vote_day = in.i64();
        a.end_day = in.i64();
        a.back_tried = in.boolean();
        const bool decided = in.boolean();
        if (!in.ok() || !valid_day(a.vote_day) || !valid_day(a.end_day) || (a.woman == kNobody) != (a.man == kNobody)) {
            return false;
        }
        if (decided) {
            AssemblyDecision d;
            d.day = in.i64();
            d.kind = order_kind::kTakeIn;
            d.settlement = in.u32();
            d.outcome = in.u8();
            d.approved[0] = a.number;
            d.support = Fixed::from_raw(in.i64());
            d.threshold = Fixed::from_raw(in.i64());
            d.voice = Fixed::from_raw(in.i64());
            const std::uint32_t votes = in.u32();
            if (!in.ok() || d.day < 0 || d.day > World::kMaxDaysElapsed || d.outcome < assembly_outcome::kPassed ||
                d.outcome > assembly_outcome::kDeclined || votes > in.remaining() / 34) {
                return false;
            }
            for (std::uint32_t v = 0; v < votes; ++v) {
                HouseVote vote;
                vote.house = in.u32();
                vote.head = in.u32();
                vote.weight = Fixed::from_raw(in.i64());
                vote.posture = Fixed::from_raw(in.i64());
                vote.trust = in.i32();
                for (ShownReason& r : vote.reasons) {
                    r.reason = in.u8();
                    r.which = static_cast<std::int8_t>(in.u8());
                    r.sign = static_cast<std::int8_t>(in.u8());
                    const bool none = r.reason == assembly_code::kNoReason;
                    if ((!none && (r.reason < kFirstReason || r.reason >= kFirstReason + kReasons)) || r.which < -1 ||
                        r.which > larder_code::kSpare || r.sign < -1 || r.sign > 1) {
                        return false;
                    }
                }
                if (!in.ok() || vote.house == kNobody || vote.head == kNobody || vote.weight < Fixed::zero() ||
                    abs(vote.posture) > Fixed::one() || vote.trust < 0 || vote.trust > 100) {
                    return false;
                }
                d.votes.push_back(vote);
            }
            a.decision = std::move(d);
        }
        arrivals.push_back(std::move(a));
    }
    const std::uint32_t people = in.u32();
    if (!in.ok() || people > in.remaining() / 16) return false;
    std::vector<Newcomer> newcomers;
    newcomers.reserve(people);
    for (std::uint32_t i = 0; i < people; ++i) {
        Newcomer n;
        n.person = in.u32();
        n.arrival = in.u32();
        n.local_day = in.i64();
        if (!in.ok() || n.person == kNobody || n.arrival < 1 || n.arrival > arrivals.size() || !valid_day(n.local_day) ||
            (!newcomers.empty() && n.person <= newcomers.back().person)) {
            return false;
        }
        newcomers.push_back(n);
    }
    if (!in.ok() || !in.at_end()) return false;
    enabled_ = true;
    settlement_ = settlement;
    mother_ = mother;
    enabled_day_ = enabled_day;
    last_house_day_ = last_house;
    arrivals_ = std::move(arrivals);
    newcomers_ = std::move(newcomers);
    rebuild_derived();
    return true;
}

void ArrivalsSystem::after_load(const World& world) {
    // The ids must name people of this world (the save may be forged).
    const std::size_t n = world.people().size();
    bool bad = false;
    for (const Arrival& a : arrivals_) {
        for (const PersonId m : a.members) bad = bad || m > n;
        for (const PersonId m : a.taken) bad = bad || m > n;
        bad = bad || a.host > n || a.woman > n || a.man > n;
    }
    for (const Newcomer& c : newcomers_) bad = bad || c.person > n;
    if (bad) {
        // Cannot fail here (after_load is void): forget what does not fit.
        arrivals_.clear();
        newcomers_.clear();
    }
    rebuild_derived();
    stats_ = Stats{};
}

}  // namespace galsim
