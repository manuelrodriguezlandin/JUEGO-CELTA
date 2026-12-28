// The command of El común: prestige, ranks and the rival voice (ADR 0062). See prestige.hpp.

#include "galsim/prestige.hpp"

#include <algorithm>
#include <cstddef>
#include <iterator>
#include <string_view>
#include <utility>

#include "galsim/agenda.hpp"
#include "galsim/arrivals.hpp"
#include "galsim/assembly.hpp"
#include "galsim/calendar.hpp"
#include "galsim/conflicts.hpp"
#include "galsim/construction.hpp"
#include "galsim/event_kinds.hpp"
#include "galsim/food.hpp"
#include "galsim/larder.hpp"
#include "galsim/mountain.hpp"
#include "galsim/outside.hpp"
#include "galsim/skills.hpp"
#include "galsim/trade.hpp"
#include "galsim/zones.hpp"

namespace galsim {

namespace {

PrestigeLoadResult fail(std::string message) {
    PrestigeLoadResult result;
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

struct ParamSlot {
    std::string_view id;
    std::string_view unit;
    std::int32_t PrestigeParams::*value;
    std::int32_t lo;
    std::int32_t hi;
};

using PP = PrestigeParams;
// Twin of PRESTIGE_PARAMETERS in tools/validar_datos.py: a new parameter goes in both.
constexpr ParamSlot kPrestigeParameters[] = {
    {"prestigio_inicial", "prestigio", &PP::initial, 0, 100},
    {"prestigio_casa_bien", "prestigio", &PP::house_well, 0, 20},
    {"prestigio_casa_mal", "prestigio", &PP::house_bad, 0, 20},
    {"mandar_min", "prestigio", &PP::command_min, 0, 100},
    {"mandar_max", "prestigio", &PP::command_max, 0, 100},
    {"mandar_razon_fuerte", "prestigio", &PP::command_strong, 0, 100},
    {"imponer_min", "prestigio", &PP::impose_min, 0, 100},
    {"imponer_max", "prestigio", &PP::impose_max, 0, 100},
    {"rango_te_escuchan", "confianza", &PP::rank_listened, 0, 100},
    {"rango_te_siguen", "confianza", &PP::rank_followed, 0, 100},
    {"rango_mandas", "confianza", &PP::rank_command, 0, 100},
    {"confianza_casa_bien", "confianza", &PP::trust_well, 0, 20},
    {"confianza_casa_mal", "confianza", &PP::trust_bad, 0, 20},
    {"confianza_mandar", "confianza", &PP::trust_command, 0, 50},
    {"confianza_imponer", "confianza", &PP::trust_impose, 0, 50},
    {"estaciones_voz_rival", "estaciones", &PP::rival_seasons, 1, 12},
    {"encargos_casa_cargada", "encargos", &PP::loaded_errands, 1, 100},
    {"confianza_mandar_parientes", "porcentaje", &PP::trust_command_kin, 0, 100},
    {"voz_rival_rencor", "confianza", &PP::rival_resentment, 0, 100},
    {"techo_pasivo", "prestigio", &PP::passive_cap, 0, 100},
    {"reservas_casa", "prestigio", &PP::stores_house, 0, 20},
    {"reservas_margen", "prestigio", &PP::stores_margin, 0, 20},
    {"reservas_tope", "prestigio", &PP::stores_cap, 0, 100},
    {"acaparar", "prestigio", &PP::hoard, 0, 50},
    {"acaparar_dias", "dias", &PP::hoard_days, 7, 91},
    {"acaparar_tope", "prestigio", &PP::hoard_cap, 0, 100},
    {"hambre_evitable", "prestigio", &PP::avoidable_death, 0, 100},
    {"invierno_sin_prever", "prestigio", &PP::unforeseen_winter, 0, 100},
    // Calidad 0082 e (P1348-P1350).
    {"techo_pasivo_confianza", "confianza", &PP::trust_passive_cap, 50, 64},
    {"meta_prestigio", "prestigio", &PP::goal_prestige, 0, 20},
    {"meta_confianza", "confianza", &PP::goal_trust, 0, 10},
    {"metas_ofrecidas", "metas", &PP::goals_offered, 1, 3},
    {"meta_mes_techo", "mes", &PP::goal_roof_month, 1, 12},
    {"meta_mes_siega", "mes", &PP::goal_harvest_month, 1, 12},
    {"meta_lena_dias", "dias", &PP::goal_wood_days, 1, 730},
    {"meta_reserva_dias", "dias", &PP::goal_reserve_days, 1, 365},
    {"meta_ganado_pct", "porcentaje", &PP::goal_herd_pct, 1, 200},
    {"meta_saber_nivel", "nivel", &PP::goal_skill_level, 1, 10},
    {"meta_saber_edad_min", "anios", &PP::goal_skill_age_min, 0, 100},
    {"meta_saber_edad_max", "anios", &PP::goal_skill_age_max, 0, 100},
    {"concordia_pleito", "puntos", &PP::concord_dispute, 0, 20},
    {"concordia_aviso", "puntos", &PP::concord_leaving, 0, 20},
    {"concordia_deuda", "puntos", &PP::concord_debt, 0, 20},
    {"concordia_hambre", "puntos", &PP::concord_hunger, 0, 20},
    {"concordia_confianza_baja", "confianza", &PP::concord_trust_low, 0, 100},
    {"concordia_puntos_baja", "puntos", &PP::concord_trust_low_points, 0, 20},
    {"concordia_confianza_muy_baja", "confianza", &PP::concord_trust_very_low, 0, 100},
    {"concordia_puntos_muy_baja", "puntos", &PP::concord_trust_very_low_points, 0, 20},
    {"concordia_tensa", "puntos", &PP::concord_tense, 1, 50},
    {"concordia_mala", "puntos", &PP::concord_bad, 1, 50},
    // Decision 0105 74 b (P1896-P1899).
    {"confianza_medio", "confianza", &PP::trust_middle, 0, 100},
    {"confianza_banda_medio", "confianza", &PP::trust_middle_band, 0, 50},
    {"confianza_vuelve", "confianza", &PP::trust_back, 0, 10},
    {"confianza_reserva_salva", "confianza", &PP::trust_reserve_saved, 0, 20},
    {"prestigio_reserva_salva", "prestigio", &PP::prestige_reserve_saved, 0, 30},
    {"confianza_reparto_malo", "confianza", &PP::trust_share_hard, 0, 20},
    {"prestigio_acierto", "prestigio", &PP::prestige_right, 0, 20},
    {"prestigio_fallo", "prestigio", &PP::prestige_wrong, 0, 20},
    {"prestigio_razon", "prestigio", &PP::prestige_right_insisted, 0, 20},
    {"razon_extra", "confianza", &PP::right_extra, 0, 10},
    {"fallo_insistida_confianza", "confianza", &PP::wrong_insisted_trust, 0, 20},
    {"prestigio_fallo_insistida", "prestigio", &PP::prestige_wrong_insisted, 0, 20},
    {"confianza_mejora", "confianza", &PP::trust_improvement, 0, 20},
    {"prestigio_mejora", "prestigio", &PP::prestige_improvement, 0, 20},
    {"prestigio_mejora_tope", "prestigio", &PP::prestige_improvement_cap, 0, 100},
    {"confianza_copia", "confianza", &PP::trust_copy, 0, 20},
    {"prestigio_copia", "prestigio", &PP::prestige_copy, 0, 20},
    {"prestigio_copia_tope", "prestigio", &PP::prestige_copy_cap, 0, 100},
    {"confianza_mediar", "confianza", &PP::trust_mediate, 0, 20},
};

std::int32_t clamp100(std::int64_t v) { return static_cast<std::int32_t>(std::clamp<std::int64_t>(v, 0, 100)); }

std::int32_t season_index(const World& world) { return static_cast<std::int32_t>(season_of(world.date().day_of_year)); }

// The day of the year (0 = 1 January) of the 1st of `month` (1-12).
std::int32_t first_of_month(std::int32_t month) {
    constexpr std::int32_t kStart[12] = {0, 31, 59, 90, 120, 151, 181, 212, 243, 273, 304, 334};
    return kStart[std::clamp(month, 1, 12) - 1];
}

// The first game day after `from` whose day of the year is `doy`.
std::int64_t next_day_of_year(const World& world, std::int64_t from, std::int32_t doy) {
    for (std::int64_t d = from + 1; d <= from + kDaysPerYear; ++d) {
        if (date_from_days(world.config().start_year, d).day_of_year == doy) return d;
    }
    return -1;
}

// The first day of the year (0 = 1 January) of a season.
std::int32_t season_first_day(Season season) {
    for (std::int32_t d = 0; d < 365; ++d) {
        if (season_of(d) == season && season_of((d + 364) % 365) != season) return d;
    }
    return 0;
}

std::uint8_t goal_bit(std::uint8_t goal) { return static_cast<std::uint8_t>(1U << goal); }

}  // namespace

PrestigeLoadResult prestige_from_json(const json::Value& document) {
    if (text_of(document.find("esquema")) != "mando") return fail("mando: expected \"esquema\": \"mando\"");
    const json::Value* records = document.find("registros");
    if (records == nullptr || !records->is_array()) return fail("mando: missing \"registros\" array");
    PrestigeData data;
    std::array<bool, std::size(kPrestigeParameters)> seen{};
    std::uint64_t h = kHashSeed;
    for (std::size_t i = 0; i < records->size(); ++i) {
        const json::Value& r = records->items()[i];
        const std::string id = text_of(r.find("id"));
        const std::string where = "mando: registros[" + std::to_string(i) + "] (" + id + ")";
        if (text_of(r.find("tipo")) != "parametro") return fail(where + ": \"tipo\" must be \"parametro\"");
        std::size_t slot = std::size(kPrestigeParameters);
        for (std::size_t p = 0; p < std::size(kPrestigeParameters); ++p) {
            if (kPrestigeParameters[p].id == id) slot = p;
        }
        if (slot == std::size(kPrestigeParameters)) return fail(where + ": unknown parameter");
        if (seen[slot]) return fail(where + ": repeated parameter");
        seen[slot] = true;
        const ParamSlot& s = kPrestigeParameters[slot];
        if (text_of(r.find("unidad")) != s.unit) return fail(where + ": \"unidad\" must be \"" + std::string(s.unit) + "\"");
        const json::Value* value = r.find("valor");
        const std::optional<std::int64_t> n = value != nullptr ? value->as_int() : std::nullopt;
        if (!n || *n < s.lo || *n > s.hi) return fail(where + ": \"valor\" must be an integer in its range");
        data.params.*(s.value) = static_cast<std::int32_t>(*n);
        h = mix_text(h, id);
        h = hash_mix(h, static_cast<std::uint64_t>(*n));
    }
    for (std::size_t p = 0; p < std::size(kPrestigeParameters); ++p) {
        if (!seen[p]) return fail("mando: missing parameter " + std::string(kPrestigeParameters[p].id));
    }
    const PrestigeParams& p = data.params;
    if (p.command_min > p.command_max) return fail("mando: mandar_min must be <= mandar_max");
    if (p.impose_min > p.impose_max) return fail("mando: imponer_min must be <= imponer_max");
    if (!(p.rank_listened < p.rank_followed && p.rank_followed < p.rank_command)) {
        return fail("mando: the rank thresholds must go up (te_escuchan < te_siguen < mandas)");
    }
    if (p.goal_skill_age_min > p.goal_skill_age_max) return fail("mando: meta_saber_edad_min must be <= meta_saber_edad_max");
    if (p.concord_trust_very_low > p.concord_trust_low) {
        return fail("mando: concordia_confianza_muy_baja must be <= concordia_confianza_baja");
    }
    if (p.concord_tense >= p.concord_bad) return fail("mando: concordia_tensa must be < concordia_mala");
    if (p.trust_middle - p.trust_middle_band < 0 || p.trust_middle + p.trust_middle_band > 100) {
        return fail("mando: confianza_medio +- confianza_banda_medio must stay within 0-100");
    }
    data.fingerprint = h;
    PrestigeLoadResult result;
    result.data = std::move(data);
    return result;
}

PrestigeLoadResult load_prestige(const std::string& path) {
    const json::ParseResult parsed = json::parse_file(path);
    if (!parsed) {
        return fail(path + ":" + std::to_string(parsed.error.line) + ":" + std::to_string(parsed.error.column) + ": " +
                    parsed.error.message);
    }
    PrestigeLoadResult result = prestige_from_json(*parsed.value);
    if (!result) result.error = path + ": " + result.error;
    return result;
}

// ------------------------------------------------------------------ system

PrestigeSystem::PrestigeSystem(PrestigeData data, const AgendaSystem* agenda, const DemographySystem* demography,
                               const AssemblySystem* assembly)
    : data_(std::move(data)), agenda_(agenda), demography_(demography), assembly_(assembly) {}

const CastroPrestige* PrestigeSystem::castro(SettlementId id) const noexcept {
    const auto it = std::lower_bound(castros_.begin(), castros_.end(), id,
                                     [](const CastroPrestige& c, SettlementId s) { return c.id < s; });
    return it != castros_.end() && it->id == id ? &*it : nullptr;
}

CastroPrestige* PrestigeSystem::castro_mut(SettlementId id) noexcept {
    return const_cast<CastroPrestige*>(std::as_const(*this).castro(id));
}

PrestigeSystem::PersonSeason& PrestigeSystem::person(PersonId id) {
    if (season_.size() < id) season_.resize(id);
    return season_[id - 1];
}

std::uint8_t PrestigeSystem::rank_of(std::int32_t mean_trust) const noexcept {
    const PrestigeParams& p = data_.params;
    if (mean_trust >= p.rank_command) return prestige_code::kCommand;
    if (mean_trust >= p.rank_followed) return prestige_code::kFollowed;
    if (mean_trust >= p.rank_listened) return prestige_code::kListened;
    return prestige_code::kHeard;
}

std::int32_t PrestigeSystem::mean_trust(const World& world, SettlementId settlement) const {
    if (assembly_ == nullptr || assembly_->player_settlement() != settlement) return 0;
    const std::vector<AssemblyHouse> houses = assembly_->houses(world, world.days_elapsed());
    Fixed weighted;
    Fixed total;
    for (const AssemblyHouse& h : houses) {
        weighted += h.weight * Fixed::from_int(h.trust);
        total += h.weight;
    }
    return total > Fixed::zero() ? clamp100((weighted / total).round_int()) : 0;
}

bool PrestigeSystem::set_test_rank(SettlementId settlement, std::uint8_t rank, std::int32_t prestige) noexcept {
    CastroPrestige* c = castro_mut(settlement);
    if (c == nullptr || rank >= prestige_code::kRanks) return false;
    c->rank = rank;
    c->prestige = clamp100(prestige);
    return true;
}

bool PrestigeSystem::enable(World& world, SettlementId settlement) {
    if (!world.settlements().contains(settlement) || castro(settlement) != nullptr) return false;
    CastroPrestige c;
    c.id = settlement;
    c.prestige = data_.params.initial;
    // P1399 c) (calidad-0082 §16.9): nobody is born following you. In the
    // player's castro, a house seen above techo_pasivo_confianza starts at it;
    // the assembly's own trust is not touched (it goes by the offset).
    if (agenda_ != nullptr && assembly_ != nullptr && assembly_->player_settlement() == settlement) {
        const std::int64_t today = world.days_elapsed();
        const std::int32_t cap = data_.params.trust_passive_cap;
        std::vector<PersonId> households;
        for (const AssemblyHouse& h : assembly_->houses(world, today)) {
            const std::int32_t seen = clamp100(std::int64_t{h.base_trust} + trust_offset(h.head));
            if (seen <= cap) continue;
            if (households.empty()) households = provisional_households(world, agenda_->data().params, demography_, today);
            change_house_trust(world, households, h.house, h.head, h.base_trust, cap - seen,
                               event_kind::trust_cause::kFoundingCap);
        }
    }
    c.mean_trust = mean_trust(world, settlement);
    // Nobody starts above «Te escuchan» (§4.10.3): the rank goes up only by
    // closing seasons (P652).
    c.rank = std::min(rank_of(c.mean_trust), prestige_code::kListened);
    c.season = season_index(world);
    c.spent_day = world.days_elapsed();
    c.enabled_day = world.days_elapsed();
    const auto it = std::lower_bound(castros_.begin(), castros_.end(), settlement,
                                     [](const CastroPrestige& x, SettlementId s) { return x.id < s; });
    CastroPrestige& added = *castros_.insert(it, c);
    see_year(added);
    // P1349: the goals of the year are offered on the eve of the first assembly too.
    if (assembly_ != nullptr && assembly_->player_settlement() == settlement &&
        assembly_->is_assembly_day(world, settlement, world.days_elapsed() + 1)) {
        make_offer(world, added);
    }
    added.concord = concord(world, settlement).level;
    return true;
}

std::uint8_t PrestigeSystem::rank(SettlementId settlement) const noexcept {
    const CastroPrestige* c = castro(settlement);
    return c != nullptr ? c->rank : prestige_code::kHeard;
}

std::int32_t PrestigeSystem::available(const World& world, SettlementId settlement) const noexcept {
    const CastroPrestige* c = castro(settlement);
    if (c == nullptr) return 0;
    std::int64_t left = c->prestige;
    const std::int64_t today = world.days_elapsed();
    if (c->spent_day < today) {
        for (const Event& e : world.events().between(today, today)) {
            if (e.kind == event_kind::kPrestigeSpent && e.subject == settlement) left -= event_kind::prestige_amount(e.value);
        }
    }
    // M1c: a burn you ordered that escaped is recorded after the prestige's
    // day and applied the next morning: count it meanwhile.
    if (mountain_ != nullptr) {
        const auto late = [&](std::int64_t day) {
            for (const Event& e : world.events().between(day, day)) {
                if (e.kind == event_kind::kPrestigeSpent && e.subject == settlement &&
                    event_kind::prestige_cause(e.value) == prestige_code::kBurnEscaped) {
                    left -= event_kind::prestige_amount(e.value);
                }
            }
        };
        if (c->spent_day >= today && mountain_->fire_on(today)) late(today);
        if (c->spent_day < today && mountain_->fire_on(today - 1)) late(today - 1);
    }
    return clamp100(left);
}

std::uint32_t PrestigeSystem::can_spend(const World& world, SettlementId settlement, std::int32_t amount,
                                        std::uint8_t min_rank) const noexcept {
    const CastroPrestige* c = castro(settlement);
    if (c == nullptr || c->rank < min_rank || amount < 0 || available(world, settlement) < amount) {
        return order_reason::kNotPossible;
    }
    return order_reason::kNone;
}

bool PrestigeSystem::commandable(std::uint8_t reason) noexcept {
    // Only a "no" of will (P651): the draw of trust, "we gave enough this
    // season" and the harvest. Nobody is commanded out of bed, away from a
    // baby or a sick child, too young or too old, or twice out of one house.
    return reason == zone_code::kRather || reason == zone_code::kEnough || reason == zone_code::kHarvest;
}

std::int32_t PrestigeSystem::command_price(const World& world, PersonId person, std::uint8_t reason) const {
    (void)world;
    if (!commandable(reason)) return -1;
    const PrestigeParams& p = data_.params;
    std::int32_t trust = p.rank_listened + (p.rank_followed - p.rank_listened) / 2;  // unknown: "bastante"
    if (assembly_ != nullptr) {
        if (const std::optional<std::int32_t> t = assembly_->trust_of(person)) trust = *t;
    }
    std::int32_t price = p.command_min + (100 - trust) * (p.command_max - p.command_min) / 100;
    if (reason != zone_code::kRather) price += p.command_strong;
    return std::clamp(price, p.command_min, p.command_max);
}

std::int32_t PrestigeSystem::impose_price(Fixed against) const noexcept {
    const PrestigeParams& p = data_.params;
    const Fixed share = std::clamp(against, Fixed::zero(), Fixed::one());
    const std::int64_t price = p.impose_min + (share * Fixed::from_int(p.impose_max - p.impose_min)).round_int();
    return static_cast<std::int32_t>(std::clamp<std::int64_t>(price, p.impose_min, p.impose_max));
}

void PrestigeSystem::change_house_trust(World& world, std::span<const PersonId> houses, PersonId house, PersonId head,
                                        std::int32_t base, std::int32_t delta, std::uint32_t cause) {
    if (house == kNobody || delta == 0) return;
    const std::int32_t before = clamp100(std::int64_t{base} + trust_offset(head));
    const std::int32_t after = clamp100(std::int64_t{before} + delta);
    if (after == before) return;
    const std::int32_t offset = after - base;
    if (offsets_.size() < houses.size()) offsets_.resize(houses.size(), 0);
    for (std::size_t i = 0; i < houses.size(); ++i) {
        if (houses[i] == house) offsets_[i] = offset;
    }
    world.record_event(event_kind::kTrustChange, head, world.people().all()[head - 1].home,
                       event_kind::trust_value(after - before, cause));
}

void PrestigeSystem::apply_today(World& world) {
    const std::int64_t today = world.days_elapsed();
    std::vector<PersonId> houses;  // built only if a command touches trust today
    std::vector<AssemblyHouse> votes_houses;
    // A copy: recording trust changes below may move the log.
    const std::span<const Event> logged = world.events().between(today, today);
    std::vector<Event> todays;
    // M1c: the burns you ordered that escaped yesterday (the mountain records
    // them after the prestige's day).
    if (mountain_ != nullptr && mountain_->fire_on(today - 1)) {
        for (const Event& e : world.events().between(today - 1, today - 1)) {
            if (e.kind == event_kind::kPrestigeSpent && event_kind::prestige_cause(e.value) == prestige_code::kBurnEscaped) {
                todays.push_back(e);
            }
        }
    }
    // P1495: the trust of a party you sent to their castro yesterday (the
    // conflicts record it at the end of the raid's day).
    if (conflicts_ != nullptr && conflicts_->raid_on(today - 1)) {
        for (const Event& e : world.events().between(today - 1, today - 1)) {
            const std::uint32_t cause = e.kind == event_kind::kPrestigeSpent ? event_kind::prestige_cause(e.value) : 0;
            if (cause == prestige_code::kRaidBack || cause == prestige_code::kRaidWounded || cause == prestige_code::kRaidFailed) todays.push_back(e);
        }
    }
    for (const Event& e : logged) {
        if (e.kind == event_kind::kErrandAnswer || e.kind == event_kind::kPrestigeSpent) todays.push_back(e);
    }
    for (const Event& e : todays) {
        if (e.kind == event_kind::kErrandAnswer) {
            const auto answer = static_cast<std::uint8_t>(e.value & 0xFF);
            if (answer != zone_code::kNo && e.subject != kNobody && e.subject <= world.people().size()) {
                PersonSeason& s = person(e.subject);
                if (s.errands < UINT16_MAX) ++s.errands;
            }
            continue;
        }
        if (e.kind != event_kind::kPrestigeSpent) continue;
        CastroPrestige* c = castro_mut(e.subject);
        if (c == nullptr || c->spent_day >= today) continue;
        const std::int32_t amount = event_kind::prestige_amount(e.value);
        const std::uint32_t cause = event_kind::prestige_cause(e.value);
        c->prestige = clamp100(std::int64_t{c->prestige} - amount);
        if (cause < prestige_code::kAccountCauses) c->account[cause] -= amount;
        // A loss (the fire, the avoidable hunger) or a gain (E2d, 12), not a spending.
        if (cause != prestige_code::kBurnEscaped && cause != prestige_code::kAvoidableHunger &&
            cause != prestige_code::kTurnedAway && cause != prestige_code::kHoarding && amount > 0) {
            c->spent += amount;
        }
        if (cause == prestige_code::kCommanded) ++c->commands;
        if (cause == prestige_code::kImposed) ++c->impositions;
        if (agenda_ == nullptr || assembly_ == nullptr) continue;
        const bool economy_trust = (cause == prestige_code::kLoanUnpaid || cause == prestige_code::kForgiveAsked ||
                                    cause == prestige_code::kTradeOffended) &&
                                   e.object != kNobody && food_ != nullptr;
        const bool raid_trust = (cause == prestige_code::kRaidBack || cause == prestige_code::kRaidWounded || cause == prestige_code::kRaidFailed) &&
                                e.object != kNobody && conflicts_ != nullptr;
        // ADR 0091: the house that took them in with your word for, or the kin house blamed.
        const bool arrival_trust = (cause == prestige_code::kHosted || cause == prestige_code::kTurnedAway) &&
                                   e.object != kNobody && arrivals_ != nullptr;
        // Decision 0105 (P1898), the hooks of prosperar: the house the betterment was offered to, or the one that copied.
        const bool result_trust = (cause == prestige_code::kImprovement || cause == prestige_code::kCopied) && e.object != kNobody;
        if (cause != prestige_code::kCommanded && cause != prestige_code::kImposed && !economy_trust && !raid_trust && !arrival_trust &&
            !result_trust &&
            !(cause == prestige_code::kBurnEscaped && e.object != kNobody && mountain_ != nullptr)) {
            continue;
        }
        if (houses.empty()) {
            houses = provisional_households(world, agenda_->data().params, demography_, today);
            votes_houses = assembly_->houses(world, today);
        }
        const auto house_of = [&](PersonId id) -> const AssemblyHouse* {
            if (id == kNobody || id > houses.size()) return nullptr;
            for (const AssemblyHouse& h : votes_houses) {
                if (h.house == houses[id - 1]) return &h;
            }
            return nullptr;
        };
        if (result_trust) {
            if (const AssemblyHouse* h = house_of(e.object)) {
                const bool copied = cause == prestige_code::kCopied;
                change_house_trust(world, houses, h->house, h->head, h->base_trust,
                                   copied ? data_.params.trust_copy : data_.params.trust_improvement,
                                   copied ? event_kind::trust_cause::kCopied : event_kind::trust_cause::kImprovement);
            }
        } else if (arrival_trust) {
            if (const AssemblyHouse* h = house_of(e.object)) {
                const ArrivalParams& ap = arrivals_->data().params;
                const bool hosted = cause == prestige_code::kHosted;
                change_house_trust(world, houses, h->house, h->head, h->base_trust, hosted ? ap.trust_yes : -ap.trust_no,
                                   hosted ? event_kind::trust_cause::kTookIn : event_kind::trust_cause::kTurnedAway);
            }
        } else if (economy_trust) {
            // E2d: the house that lent on your errand and got nothing back (trust
            // cause 12), or the house forgiven on your errand (13).
            if (const AssemblyHouse* h = house_of(e.object)) {
                const FoodParams& fp = food_->data().params;
                const bool unpaid = cause == prestige_code::kLoanUnpaid;
                if (cause == prestige_code::kTradeOffended) {  // E3c: the offence of a 910
                    change_house_trust(world, houses, h->house, h->head, h->base_trust, -fp.trade_offence_trust,
                                       event_kind::trust_cause::kTradeOffended);
                } else {
                    change_house_trust(world, houses, h->house, h->head, h->base_trust, unpaid ? -fp.trust_loan_unpaid : fp.trust_forgive,
                                       unpaid ? event_kind::trust_cause::kLoanUnpaid : event_kind::trust_cause::kForgiveThanks);
                }
            }
        } else if (raid_trust) {
            // P1495: the house robbed (the cattle came home) or every other
            // house (ours came back wounded).
            const AssemblyHouse* robbed = house_of(e.object);
            if (cause == prestige_code::kRaidBack) {
                if (robbed != nullptr) {
                    change_house_trust(world, houses, robbed->house, robbed->head, robbed->base_trust, conflicts_->raid_trust_back(),
                                       event_kind::trust_cause::kRaidBack);
                }
            } else if (cause == prestige_code::kRaidFailed) {
                // P1598: back with nothing, the house robbed.
                if (robbed != nullptr) {
                    change_house_trust(world, houses, robbed->house, robbed->head, robbed->base_trust, -conflicts_->raid_trust_failed(),
                                       event_kind::trust_cause::kRaidFailed);
                }
            } else {
                const PersonId robbed_house = robbed != nullptr ? robbed->house : kNobody;
                for (const AssemblyHouse& h : votes_houses) {
                    if (h.house == robbed_house) continue;
                    change_house_trust(world, houses, h.house, h.head, h.base_trust, -conflicts_->raid_trust_wounded(),
                                       event_kind::trust_cause::kRaidWounded);
                }
            }
        } else if (cause == prestige_code::kBurnEscaped) {
            // The house whose field or roof the fire reached (M1c).
            if (const AssemblyHouse* h = house_of(e.object)) {
                change_house_trust(world, houses, h->house, h->head, h->base_trust, mountain_->data().params.trust_escape,
                                   event_kind::trust_cause::kFireOnYours);
            }
        } else if (cause == prestige_code::kCommanded) {
            if (const AssemblyHouse* h = house_of(e.object)) {
                // Commanding the same house again in a season costs more (§7.6, P653).
                std::int32_t before = 0;
                for (std::size_t i = 0; i < houses.size() && i < season_.size(); ++i) {
                    if (houses[i] == h->house) before += season_[i].commanded;
                }
                const std::int32_t loss = data_.params.trust_command * (1 + before);
                change_house_trust(world, houses, h->house, h->head, h->base_trust, -loss,
                                   event_kind::trust_cause::kCommanded);
                // Its kin houses hear of it too: a part of that, rounded (P689).
                const std::int32_t kin_loss = (loss * data_.params.trust_command_kin + 50) / 100;
                if (kin_loss > 0) {
                    const AssemblyHouse commanded = *h;
                    for (const AssemblyHouse& k : votes_houses) {
                        if (k.house == commanded.house || !assembly_->related_houses(world, commanded.head, k.head)) continue;
                        change_house_trust(world, houses, k.house, k.head, k.base_trust, -kin_loss,
                                           event_kind::trust_cause::kCommandedKin);
                    }
                }
            }
            PersonSeason& s = person(e.object);
            if (s.commanded < UINT8_MAX) ++s.commanded;
        } else {
            // The houses that voted against the imposed proposal (object = its order).
            const AssemblyDecision* lost = nullptr;
            for (const AssemblyDecision& d : assembly_->decisions()) {
                if (d.order == e.object) lost = &d;
            }
            if (lost == nullptr) continue;
            const Fixed band = assembly_->data().params.neutral_band;
            for (const HouseVote& v : lost->votes) {
                if (v.posture >= -band) continue;
                if (const AssemblyHouse* h = house_of(v.head)) {
                    change_house_trust(world, houses, h->house, h->head, h->base_trust, -data_.params.trust_impose,
                                       event_kind::trust_cause::kImposed);
                }
            }
        }
        // Later changes today see the new trust.
        votes_houses = assembly_->houses(world, today);
    }
    for (CastroPrestige& c : castros_) c.spent_day = today;
}

std::vector<HouseSeasonView> PrestigeSystem::season_houses(const World& world, SettlementId settlement,
                                                          std::int32_t season) const {
    std::vector<HouseSeasonView> out;
    if (assembly_ == nullptr || agenda_ == nullptr || assembly_->player_settlement() != settlement) return out;
    const PrestigeParams& p = data_.params;
    const std::int64_t today = world.days_elapsed();
    const std::vector<AssemblyHouse> hs = assembly_->houses(world, today);
    const std::vector<PersonId> houses = provisional_households(world, agenda_->data().params, demography_, today);
    const std::span<const Person> all = world.people().all();
    // Per house: hungry, errands, commanded (from its living members of this castro).
    std::vector<std::uint8_t> hungry(hs.size(), 0);
    out.resize(hs.size());
    for (const PersonId id : world.people().living()) {
        if (all[id - 1].home != settlement || id > houses.size()) continue;
        const PersonId house = houses[id - 1];
        for (std::size_t h = 0; h < hs.size(); ++h) {
            if (hs[h].house != house) continue;
            if (id <= season_.size()) {
                hungry[h] = static_cast<std::uint8_t>(hungry[h] | season_[id - 1].hungry);
                out[h].errands += season_[id - 1].errands;
                out[h].commanded += season_[id - 1].commanded;
            }
            break;
        }
    }
    std::int64_t total = 0;
    for (const HouseSeasonView& v : out) total += v.errands;
    const auto n = static_cast<std::int64_t>(hs.size());
    for (std::size_t h = 0; h < hs.size(); ++h) {
        const AssemblyHouse& house = hs[h];
        HouseSeasonView& v = out[h];
        v.house = house.house;
        v.head = house.head;
        v.base_trust = house.base_trust;
        v.trust = house.trust;
        v.weight = house.weight;
        const bool roofless = house.indicators[assembly_code::kRoofless] > Fixed::zero();
        // A loaded house is badly off: encargos_casa_cargada or more accepted
        // in the season and above the mean (P657; if every house carries the
        // same, none complains).
        if (hungry[h] != 0) v.why |= prestige_code::kWhyHungry;
        if (roofless && season == static_cast<std::int32_t>(Season::Winter)) v.why |= prestige_code::kWhyRoofWinter;
        if (v.errands >= p.loaded_errands && v.errands * n > total) v.why |= prestige_code::kWhyLoaded;
        if (v.commanded >= 2) v.why |= prestige_code::kWhyCommandedTwice;  // P689
        if (v.why != 0) {
            v.verdict = prestige_code::kVerdictBad;
            continue;
        }
        // Well: under a roof, "sin cargar con más encargos que la media" (at
        // most the mean, rounded up) and not commanded this season (P689).
        if (roofless) v.why |= prestige_code::kWhyRoofless;
        if (v.errands * n > total + n - 1) v.why |= prestige_code::kWhyAboveMean;
        if (v.commanded == 1) v.why |= prestige_code::kWhyCommanded;
        v.verdict = v.why != 0 ? prestige_code::kVerdictNeutral : prestige_code::kVerdictWell;
    }
    return out;
}

// E2e (P671, modos-de-juego §4.10.2 bis): the economy at the close of a
// season. 15 at every close: each house that spent acaparar_dias or more of
// the season below lo justo while the castro could have covered it (the
// weekly look of on_day), up to acaparar_tope. At the close of the autumn,
// 11 (only in a year the player proposed the 106 or the 102, P1329): each
// house with its food and its part of the reserve above lo justo, one more
// above its margin, up to reservas_tope; and 16: the castro enters
// the winter below lo justo without a proposal of the reserve (106) or the
// ration (102) in the year. The houses hoarding are named one event each (0
// once the cap is reached); the rest one event a cause.
std::int32_t PrestigeSystem::close_economy(World& world, CastroPrestige& c, std::int32_t closed_season,
                                           const std::vector<HouseSeasonView>& closes, const std::vector<PersonId>& houses,
                                           std::int32_t base) {
    if (food_ == nullptr || !food_->enabled_for(c.id)) return 0;
    const PrestigeParams& p = data_.params;
    const std::int64_t today = world.days_elapsed();
    const std::span<const Person> all = world.people().all();
    std::int32_t delta = 0;
    // 15: hoarding.
    if (!closes.empty() && p.hoard_days > 0) {
        std::vector<std::uint8_t> short_of(closes.size(), 0);
        for (const PersonId id : world.people().living()) {
            if (all[id - 1].home != c.id || id > houses.size() || id > season_.size()) continue;
            for (std::size_t h = 0; h < closes.size(); ++h) {
                if (closes[h].house == houses[id - 1]) short_of[h] = std::max(short_of[h], season_[id - 1].short_days);
            }
        }
        std::int32_t taken = 0;
        for (std::size_t h = 0; h < closes.size(); ++h) {
            if (short_of[h] < p.hoard_days) continue;
            const std::int32_t amount = std::clamp(p.hoard_cap - taken, 0, p.hoard);
            taken += amount;
            c.account[prestige_code::kHoarding] -= amount;
            delta -= amount;
            world.record_event(event_kind::kPrestigeSeason, c.id, closes[h].head,
                               event_kind::prestige_value(-amount, prestige_code::kHoarding));
        }
    }
    if (closed_season != static_cast<std::int32_t>(Season::Autumn)) return delta;
    const CastroCover cover = food_->cover_today(world, c.id);
    if (cover.size() == 0) return delta;
    // Whether the player foresaw the winter: a proposal of the reserve (106)
    // or of the ration (102) in the last year (imposing one with the 751
    // needs that proposal too).
    bool foreseen = false;
    for (const Order& o : world.orders().all()) {
        foreseen = foreseen || ((o.kind == order_kind::kHarvestStore || o.kind == order_kind::kRationing) && o.target == c.id &&
                                o.submitted_day > today - kDaysPerYear);
    }
    // 11: the stores for the winter, only in a year the player foresaw (P1329).
    std::int32_t above_just = 0;
    std::int32_t above_margin = 0;
    std::int64_t have = 0;
    std::int64_t just = 0;
    for (std::size_t g = 0; g < cover.size(); ++g) {
        const std::int64_t stores = cover.free[g] + cover.reserve[g];
        have += stores;
        just += cover.just[g];
        if (stores < cover.just[g]) continue;
        ++above_just;
        above_margin += stores >= cover.margin[g] ? 1 : 0;
    }
    // P1303: the stores come alone, so they stop at techo_pasivo as the houses
    // well (calidad 0082 d, A2). Cut to 0, the event still says why (amount 0).
    const std::int32_t stores_full =
        foreseen ? std::min(above_just * p.stores_house + above_margin * p.stores_margin, p.stores_cap) : 0;
    const std::int32_t stores_gain = std::min(stores_full, std::max(0, p.passive_cap - (base + delta)));
    if (stores_full > 0) {
        c.account[prestige_code::kWinterStores] += stores_gain;
        delta += stores_gain;
        world.record_event(event_kind::kPrestigeSeason, c.id,
                           static_cast<std::uint32_t>(above_just) | (static_cast<std::uint32_t>(above_margin) << 16),
                           event_kind::prestige_value(stores_gain, prestige_code::kWinterStores));
    }
    // 16: the winter not foreseen.
    if (have < just && p.unforeseen_winter > 0) {
        if (!foreseen) {
            c.account[prestige_code::kAvoidableHunger] -= p.unforeseen_winter;
            delta -= p.unforeseen_winter;
            world.record_event(event_kind::kPrestigeSeason, c.id, 0,
                               event_kind::prestige_value(-p.unforeseen_winter, prestige_code::kAvoidableHunger));
        }
    }
    return delta;
}

void PrestigeSystem::close_season(World& world, CastroPrestige& c, std::int32_t closed_season) {
    const std::int64_t today = world.days_elapsed();
    const PrestigeParams& p = data_.params;
    std::int32_t well = 0;
    std::int32_t bad = 0;
    // How each house closed (P687), recorded after the account; the heaviest
    // resentful house (P689).
    std::vector<HouseSeasonView> closes = season_houses(world, c.id, closed_season);
    PersonId resentful = kNobody;
    const std::vector<PersonId> houses =
        closes.empty() ? std::vector<PersonId>{} : provisional_households(world, agenda_->data().params, demography_, today);
    if (!closes.empty()) {
        Fixed heaviest;
        for (HouseSeasonView& house : closes) {
            if (house.verdict == prestige_code::kVerdictBad) {
                ++bad;
                change_house_trust(world, houses, house.house, house.head, house.base_trust, -p.trust_bad,
                                   event_kind::trust_cause::kHouseBad);
            } else if (house.verdict == prestige_code::kVerdictWell) {
                ++well;
                // P1348: what comes alone raises the trust the assembly sees only up to techo_pasivo_confianza.
                const std::int32_t seen = clamp100(std::int64_t{house.base_trust} + trust_offset(house.head));
                const std::int32_t up = std::min(p.trust_well, std::max(0, p.trust_passive_cap - seen));
                change_house_trust(world, houses, house.house, house.head, house.base_trust, up,
                                   event_kind::trust_cause::kHouseWell);
            }
            house.trust = clamp100(std::int64_t{house.base_trust} + trust_offset(house.head));
            if (house.trust < p.rival_resentment && (resentful == kNobody || house.weight > heaviest)) {
                resentful = house.head;
                heaviest = house.weight;
            }
        }
        // Every member of a house carries its offset (the head's): newcomers too.
        if (offsets_.size() < houses.size()) offsets_.resize(houses.size(), 0);
        for (const HouseSeasonView& house : closes) {
            const std::int32_t offset = trust_offset(house.head);
            for (std::size_t i = 0; i < houses.size(); ++i) {
                if (houses[i] == house.house) offsets_[i] = offset;
            }
        }
        // Decision 0105 (P1899, P1896): «tenías razón» of the judgements before
        // today, then each house a step towards the middle; the resentment with both.
        right_after_all(world, c, houses);
        toward_middle(world, closes, houses);
        resentful = kNobody;
        heaviest = Fixed{};
        for (HouseSeasonView& house : closes) {
            house.trust = clamp100(std::int64_t{house.base_trust} + trust_offset(house.head));
            if (house.trust < p.rival_resentment && (resentful == kNobody || house.weight > heaviest)) {
                resentful = house.head;
                heaviest = house.weight;
            }
        }
    }
    // P1303 (calidad-0082 §5): what comes alone (houses well) raises it only up to techo_pasivo;
    // above it, only what the player does (propuestas, mediar, defensa, metas).
    const std::int32_t gain = std::min(well * p.house_well, std::max(0, p.passive_cap - c.prestige));
    const std::int32_t loss = bad * p.house_bad;
    const std::int32_t prestige_before = c.prestige;
    c.account[prestige_code::kHousesWell] += gain;
    c.account[prestige_code::kHousesBad] -= loss;
    if (gain != 0) {
        world.record_event(event_kind::kPrestigeSeason, c.id, static_cast<std::uint32_t>(well),
                           event_kind::prestige_value(gain, prestige_code::kHousesWell));
    }
    if (loss != 0) {
        world.record_event(event_kind::kPrestigeSeason, c.id, static_cast<std::uint32_t>(bad),
                           event_kind::prestige_value(-loss, prestige_code::kHousesBad));
    }
    if (closed_season == static_cast<std::int32_t>(Season::Autumn)) {
        // P1349: the reserve and the herd are judged when the autumn closes (after the slaughter).
        judge_goal_at(world, c, goal_code::kBadYear, true);
        judge_goal_at(world, c, goal_code::kHerd, true);
        c.herd_autumn = herd_per_mouth(world, c.id);
    }
    const std::int32_t economy = close_economy(world, c, closed_season, closes, houses, c.prestige + gain - loss);
    c.prestige = clamp100(std::int64_t{c.prestige} + gain - loss + economy);
    c.last_well = well;
    c.last_bad = bad;

    // The rank: one step a close towards the band of the mean trust, never up
    // in the first year: the houses arrive with the trust of before, the rank
    // is earned by caring for them (P652).
    const std::int32_t old_trust = c.mean_trust;
    c.mean_trust = mean_trust(world, c.id);
    const std::uint8_t target = rank_of(c.mean_trust);
    const std::uint8_t old = c.rank;
    if (target > c.rank && today - c.enabled_day >= kDaysPerYear) ++c.rank;
    if (target < c.rank) --c.rank;
    world.record_event(event_kind::kSeasonClose, c.id, static_cast<std::uint32_t>(c.mean_trust),
                       event_kind::season_close_value(old_trust, prestige_before, c.prestige, c.rank));
    for (const HouseSeasonView& h : closes) {
        world.record_event(event_kind::kHouseSeason, h.head, c.id,
                           event_kind::house_season_value(h.verdict, h.why, h.trust, h.errands, h.commanded));
    }
    if (c.rank != old) {
        world.record_event(event_kind::kRankChange, c.id, c.rank,
                           static_cast<std::int64_t>(old) | (static_cast<std::int64_t>(c.mean_trust) << 8));
    }

    // The rival voice (P446, P655, P689).
    if (c.rank == prestige_code::kHeard) {
        ++c.heard_closes;
        c.other_closes = 0;
    } else {
        ++c.other_closes;
        c.heard_closes = 0;
    }
    c.resent_closes = resentful != kNobody ? c.resent_closes + 1 : 0;
    c.calm_closes = resentful == kNobody && c.rank != prestige_code::kHeard ? c.calm_closes + 1 : 0;
    const std::span<const Person> all = world.people().all();
    if (c.rival != kNobody) {
        const bool gone = c.rival > all.size() || all[c.rival - 1].is_dead() || all[c.rival - 1].home != c.id;
        if (gone || c.calm_closes >= p.rival_seasons) {
            world.record_event(event_kind::kRivalVoice, c.rival, c.id,
                               event_kind::rival_value(event_kind::rival_code::kFades, c.calm_closes, c.rival_cause));
            c.rival = kNobody;
            c.rival_cause = 0;
        } else {
            // It goes on: what silences it, at every close (P702).
            world.record_event(event_kind::kRivalVoice, c.rival, c.id,
                               event_kind::rival_value(event_kind::rival_code::kGoesOn, c.calm_closes, c.rival_cause));
        }
    }
    if (c.rival == kNobody && assembly_ != nullptr && assembly_->player_settlement() == c.id) {
        PersonId rival = kNobody;
        std::uint32_t cause = event_kind::rival_code::kRisesHeard;
        if (c.heard_closes >= p.rival_seasons) {
            Fixed best;
            for (const AssemblyHouse& h : assembly_->houses(world, today)) {
                if (rival == kNobody || h.weight > best) {
                    rival = h.head;
                    best = h.weight;
                }
            }
        } else if (c.resent_closes >= p.rival_seasons) {
            rival = resentful;
            cause = event_kind::rival_code::kRisesResentful;  // its own words, not the rank's (QA 2, N1)
        } else if (c.resent_closes == 1) {
            world.record_event(event_kind::kRivalVoice, resentful, c.id, event_kind::rival_code::kWarning);
        }
        if (rival != kNobody) {
            c.rival = rival;
            c.rival_cause = static_cast<std::uint8_t>(cause);
            world.record_event(event_kind::kRivalVoice, rival, c.id, cause);
        }
    }
    c.last_account = c.account;
    c.account = {};
}

void PrestigeSystem::on_day(World& world) {
    if (castros_.empty()) return;
    apply_today(world);
    const std::int64_t today = world.days_elapsed();
    const std::int32_t season = season_index(world);
    const std::span<const Person> all = world.people().all();
    // Who went hungry this season: a weekly look (P650).
    if (food_ != nullptr && today % 7 == 0) {
        const std::int32_t low = food_->data().params.hunger_low_days;
        const std::int32_t mid = food_->data().params.hunger_mid_days;
        for (const PersonId id : world.people().living()) {
            if (castro(all[id - 1].home) == nullptr) continue;
            const std::int32_t hunger = food_->hunger_of(id);
            if (hunger >= low) person(id).hungry = 1;
            if (hunger >= mid) {
                // Decision 0105 (P1898): «nadie llegó a hambre media», per person.
                if (mid_hunger_.size() < id) mid_hunger_.resize(id, 0);
                mid_hunger_[id - 1] = static_cast<std::int32_t>(today + 1);
            }
        }
        // E2e (cause 15): the houses below lo justo that the castro could
        // have covered this week (the reserve of the others and what they
        // have above their margin).
        for (const CastroPrestige& c : castros_) {
            const CastroCover cover = food_->cover_today(world, c.id);
            for (std::size_t g = 0; g < cover.size(); ++g) {
                if (cover.gap[g] <= 0 || cover.could_for(g) < cover.gap[g]) continue;
                for (const PersonId id : cover.members[g]) {
                    if (id < 1 || id > all.size() || all[id - 1].is_dead()) continue;
                    PersonSeason& s = person(id);
                    s.short_days = static_cast<std::uint8_t>(std::min(255, s.short_days + 7));
                }
            }
        }
    }
    const PrestigeParams& p = data_.params;
    const std::int32_t doy = world.date().day_of_year;
    {
        // Decision 0105 (P1898): what can be judged by its results, from today's events (copied: judging records).
        const std::span<const Event> logged = world.events().between(today, today);
        const std::vector<Event> todays(logged.begin(), logged.end());
        read_results(world, todays);
    }
    for (CastroPrestige& c : castros_) {
        see_year(c);
        judge_results(world, c);
    }
    // Out: what was judged (an insisted one that went well waits for the next close).
    std::erase_if(pending_, [&](const Pending& q) {
        if ((q.state & result_code::kStateRight) != 0) return false;
        return q.what == result_code::kPendingProposal ? q.judge >= 0 && q.judge <= today : q.judge <= today;
    });
    for (CastroPrestige& c : castros_) {
        // P1349: the goals judged on their date, every year, chosen or not.
        if (c.offer_day >= 0) {
            if (doy == first_of_month(p.goal_harvest_month)) judge_goal_at(world, c, goal_code::kHarvest, true);
            if (doy == first_of_month(p.goal_roof_month)) {
                judge_goal_at(world, c, goal_code::kRoof, true);
                judge_goal_at(world, c, goal_code::kWood, true);
            }
            if (today % 7 == 0 && (c.met & goal_bit(goal_code::kKnow)) == 0) judge_goal_at(world, c, goal_code::kKnow, false);
        }
        if (c.season == season) continue;
        close_season(world, c, c.season);
        c.season = season;
        for (const PersonId id : world.people().living()) {
            if (all[id - 1].home == c.id && id <= season_.size()) season_[id - 1] = PersonSeason{};
        }
    }
    for (CastroPrestige& c : castros_) {
        // The eve of the spring assembly: the year closes and the new goals are offered.
        if (assembly_ != nullptr && assembly_->player_settlement() == c.id && season == static_cast<std::int32_t>(Season::Winter) &&
            assembly_->is_assembly_day(world, c.id, today + 1) &&
            season_of(date_from_days(world.config().start_year, today + 1).day_of_year) == Season::Spring) {
            make_offer(world, c);
        }
        // P1350: the concord's level looked at once a week (with the hunger's look; 0041: the food's
        // part costs ~60 ns a person-day if read every day). The header reads it every day.
        if (today % 7 == 0) look_concord(world, c);
    }
}


// ------------------------------------------------------------------ decision 0105 (74 b)
// The trust and the prestige by results (P1896-P1899, dominar-el-castro.md
// §10.3): what goes well (or badly) of yours is judged on its day; what comes
// alone moves the trust only back towards the middle.

void PrestigeSystem::see_year(CastroPrestige& c) {
    if (food_ == nullptr || !food_->enabled_for(c.id)) return;
    const YearWeather& w = food_->weather();
    if (w.year == c.weather_year) return;
    c.last_class = c.weather_year != CastroPrestige::kNoYear && w.year == c.weather_year + 1 ? c.year_class : food_code::kNormalYear;
    c.year_class = w.year_class;
    c.weather_year = w.year;
}

std::uint8_t PrestigeSystem::feeding_class(const World& world, const CastroPrestige& c, std::int64_t day) const noexcept {
    if (c.weather_year == CastroPrestige::kNoYear) return food_code::kNormalYear;
    // The harvest that feeds `day`: from the 1st of meta_mes_siega, that of this
    // summer (its agricultural year began the 1 October of last year).
    const Date date = date_from_days(world.config().start_year, day);
    const std::int32_t fed_by = date.year - (date.day_of_year >= first_of_month(data_.params.goal_harvest_month) ? 1 : 2);
    if (fed_by == c.weather_year) return c.year_class;
    if (fed_by == c.weather_year - 1) return c.last_class;
    return food_code::kNormalYear;
}

bool PrestigeSystem::hard_year(const World& world, SettlementId settlement, std::int64_t day) const noexcept {
    const CastroPrestige* c = castro(settlement);
    if (c == nullptr) return false;
    const std::uint8_t k = feeding_class(world, *c, day);
    return k == food_code::kScarceYear || k == food_code::kBadYear;
}

bool PrestigeSystem::house_hungry_since(const World& world, std::span<const PersonId> houses, PersonId member,
                                        std::int64_t since) const {
    if (member == kNobody || member > houses.size()) return false;
    const PersonId house = houses[member - 1];
    if (house == kNobody) return false;
    for (std::size_t i = 0; i < houses.size() && i < mid_hunger_.size(); ++i) {
        if (houses[i] == house && mid_hunger_[i] > since) return true;  // day + 1 > since: a look on `since` or later
    }
    (void)world;
    return false;
}

void PrestigeSystem::read_results(World& world, std::span<const Event> todays) {
    if (assembly_ == nullptr) return;
    const std::int64_t today = world.days_elapsed();
    const std::int32_t harvest = first_of_month(data_.params.goal_harvest_month);
    const std::span<const Person> all = world.people().all();
    for (const Event& e : todays) {
        if (e.kind == event_kind::kProposalResult) {
            const auto settlement = static_cast<SettlementId>(e.object);
            const std::uint32_t kind = event_kind::proposal_kind_of(e.value);
            const std::uint32_t outcome = event_kind::proposal_outcome_of(e.value);
            if (e.subject == kNoOrder || castro(settlement) == nullptr || settlement != assembly_->player_settlement() ||
                (outcome != assembly_outcome::kPassed && outcome != assembly_outcome::kReduced)) {
                continue;
            }
            // P1898: only what can be judged; 110, 111 and the rotation of prosperar wait for their systems.
            std::int64_t judge = 0;
            if (kind == order_kind::kHarvestStore) {
                judge = next_day_of_year(world, today + 180, harvest);  // the harvest the reserve went through
            } else if (kind == order_kind::kGiveOut) {
                judge = today + kDaysPerYear;
            } else if (kind == order_kind::kBurnShared) {
                judge = -1;  // the afternoon it burns (the mountain's event, read the next morning)
            } else {
                continue;
            }
            pending_.push_back(Pending{static_cast<OrderId>(e.subject), result_code::kPendingProposal, 0, today, judge, kNobody});
        } else if (e.kind == event_kind::kDelivery || e.kind == event_kind::kNeighbourGives) {
            // A 115: the distrust it took off, or what came back.
            const bool good = e.kind == event_kind::kDelivery ? outside_value::delivery_of(e.value).distrust > 0
                                                              : outside_value::gives_qty(e.value) > 0;
            if (!good) continue;
            for (Pending& q : pending_) {
                if (q.what == result_code::kPendingProposal && q.order == static_cast<OrderId>(e.object)) q.state |= result_code::kStateSeen;
            }
        } else if (e.kind == event_kind::kLoan) {
            // A 900 or 901 of yours in a hard year: the house it went to, judged at the next harvest.
            const std::uint8_t cause = loan_value::field(e.value, 2);
            if (cause != loan_value::kOrdered && cause != loan_value::kReserve) continue;
            if (e.object == kNobody || e.object > all.size()) continue;
            const SettlementId settlement = all[e.object - 1].home;
            if (castro(settlement) == nullptr || !hard_year(world, settlement, today)) continue;
            pending_.push_back(Pending{kNoOrder, cause == loan_value::kOrdered ? result_code::kPendingShare : result_code::kPendingReserve, 0,
                                       today, next_day_of_year(world, today, harvest), static_cast<PersonId>(e.object)});
        }
    }
}

void PrestigeSystem::judge_proposal(World& world, CastroPrestige& c, Pending& pending, bool went) {
    const AssemblyDecision* decision = nullptr;
    for (const AssemblyDecision& d : assembly_->decisions()) {
        if (d.order == pending.order) decision = &d;
    }
    pending.judge = world.days_elapsed();
    if (decision == nullptr) return;
    const PrestigeParams& p = data_.params;
    const AssemblyParams& ap = assembly_->data().params;
    const bool insisted = decision->insisted;
    const std::int32_t before = c.prestige;
    const std::int32_t change = went ? (insisted ? p.prestige_right_insisted : p.prestige_right)
                                     : -(insisted ? p.prestige_wrong_insisted : p.prestige_wrong);
    c.prestige = clamp100(std::int64_t{c.prestige} + change);
    if (went && insisted) pending.state |= result_code::kStateRight;
    world.record_event(event_kind::kResultJudged, c.id, pending.order,
                       result_value::pack(result_code::kProposal, went ? result_code::kWent : result_code::kFailed, insisted,
                                          decision->kind, c.prestige - before));
    if (agenda_ == nullptr) return;
    const std::int64_t today = world.days_elapsed();
    const std::vector<PersonId> houses = provisional_households(world, agenda_->data().params, demography_, today);
    const std::vector<HouseVote> votes = decision->votes;  // a copy: the decisions do not move, but stay safe
    const Fixed band = ap.neutral_band;
    std::vector<PersonId> done;
    for (const HouseVote& v : votes) {
        const bool yes = v.posture > band;
        const bool no = v.posture < -band;
        std::int32_t delta = 0;
        std::uint32_t cause = 0;
        if (yes) {
            delta = went ? ap.trust_success : ap.trust_failure;
            cause = went ? event_kind::trust_cause::kRight : event_kind::trust_cause::kWrong;
        } else if (no && !went && insisted) {
            delta = -p.wrong_insisted_trust;
            cause = event_kind::trust_cause::kIgnored;
        }
        if (delta == 0 || v.head == kNobody || v.head > houses.size()) continue;
        const std::span<const Person> all = world.people().all();
        if (all[v.head - 1].is_dead() || all[v.head - 1].home != c.id) continue;
        for (const AssemblyHouse& h : assembly_->houses(world, today)) {
            if (h.house != houses[v.head - 1] || std::find(done.begin(), done.end(), h.house) != done.end()) continue;
            done.push_back(h.house);
            change_house_trust(world, houses, h.house, h.head, h.base_trust, delta, cause);
            break;
        }
    }
}

void PrestigeSystem::judge_results(World& world, CastroPrestige& c) {
    if (pending_.empty() || assembly_ == nullptr) return;
    const PrestigeParams& p = data_.params;
    const std::int64_t today = world.days_elapsed();
    const std::span<const Person> all = world.people().all();
    std::vector<PersonId> houses;
    const auto households = [&]() -> const std::vector<PersonId>& {
        if (houses.empty() && agenda_ != nullptr) houses = provisional_households(world, agenda_->data().params, demography_, today);
        return houses;
    };
    const auto of_castro = [&](OrderId order) {
        const Order* o = world.orders().find(order);
        return o != nullptr && static_cast<SettlementId>(o->target) == c.id;
    };
    // The 114: yesterday's burns of the mountain (recorded after the prestige's day).
    bool burns = false;
    for (const Pending& q : pending_) burns = burns || (q.what == result_code::kPendingProposal && q.judge < 0 && of_castro(q.order));
    if (burns) {
        const std::span<const Event> logged = world.events().between(today - 1, today - 1);
        const std::vector<Event> yesterday(logged.begin(), logged.end());
        bool escaped = false;
        for (const Event& e : yesterday) {
            escaped = escaped || (e.kind == event_kind::kFireEscape && mountain_value::fire_origin(e.value) == mountain_code::kOriginAssembly);
        }
        for (Pending& q : pending_) {
            if (q.what != result_code::kPendingProposal || q.judge >= 0 || !of_castro(q.order)) continue;
            const AssemblyDecision* d = nullptr;
            for (const AssemblyDecision& x : assembly_->decisions()) {
                if (x.order == q.order) d = &x;
            }
            if (d == nullptr || today - q.day > kDaysPerYear / 2) {
                q.judge = today;  // nothing to judge: out without a word
                continue;
            }
            for (const Event& e : yesterday) {
                if (e.kind != event_kind::kBurn || static_cast<SettlementId>(e.subject) != c.id ||
                    mountain_value::origin_of(e.value) != mountain_code::kOriginAssembly ||
                    mountain_value::site_of(e.value) != static_cast<std::uint8_t>(d->approved[0])) {
                    continue;
                }
                const std::uint8_t result = mountain_value::stage_of(e.value);
                if (result == mountain_code::kBurnt) {
                    judge_proposal(world, c, q, !escaped);
                } else if (result == mountain_code::kWindowOver) {
                    judge_proposal(world, c, q, false);
                }
                break;
            }
        }
    }
    // The 115 at 365 days.
    for (Pending& q : pending_) {
        if (q.what == result_code::kPendingProposal && q.judge == today && of_castro(q.order) && (q.state & result_code::kStateRight) == 0) {
            const Order* o = world.orders().find(q.order);
            if (o != nullptr && o->kind == order_kind::kGiveOut) judge_proposal(world, c, q, (q.state & result_code::kStateSeen) != 0);
        }
    }
    // The harvest (the 1st of meta_mes_siega): the 106, and the hard year's reserve and shares.
    if (world.date().day_of_year == first_of_month(p.goal_harvest_month)) {
        const bool hard = hard_year(world, c.id, today - 1);
        std::vector<PersonId> saved;  // houses fed by a reserve of yours (today's household ids)
        const auto save_house = [&](PersonId house) {
            if (house != kNobody && std::find(saved.begin(), saved.end(), house) == saved.end()) saved.push_back(house);
        };
        std::vector<PersonId> shared;
        for (Pending& q : pending_) {
            if (q.judge != today) continue;
            if (q.what == result_code::kPendingProposal) {
                const Order* o = world.orders().find(q.order);
                if (o == nullptr || o->kind != order_kind::kHarvestStore || static_cast<SettlementId>(o->target) != c.id ||
                    (q.state & result_code::kStateRight) != 0) {
                    continue;
                }
                bool hungry = false;
                for (const PersonId id : world.people().living()) {
                    hungry = hungry || (all[id - 1].home == c.id && id <= mid_hunger_.size() && mid_hunger_[id - 1] > q.day);
                }
                judge_proposal(world, c, q, !hungry);
                q.judge = today;
                if (hard) {
                    const std::vector<PersonId>& hs = households();
                    for (const PersonId id : world.people().living()) {
                        if (all[id - 1].home != c.id || id > hs.size()) continue;
                        if (!house_hungry_since(world, hs, id, q.day)) save_house(hs[id - 1]);
                    }
                }
                continue;
            }
            const std::vector<PersonId>& hs = households();
            const PersonId member = q.house;
            if (member == kNobody || member > all.size() || all[member - 1].is_dead() || all[member - 1].home != c.id ||
                member > hs.size() || house_hungry_since(world, hs, member, q.day)) {
                continue;
            }
            if (q.what == result_code::kPendingReserve) {
                save_house(hs[member - 1]);
            } else if (std::find(shared.begin(), shared.end(), hs[member - 1]) == shared.end()) {
                shared.push_back(hs[member - 1]);
            }
        }
        if ((!saved.empty() || !shared.empty()) && agenda_ != nullptr) {
            const std::vector<PersonId>& hs = households();
            const std::vector<AssemblyHouse> votes = assembly_->houses(world, today);
            for (const AssemblyHouse& h : votes) {
                if (std::find(saved.begin(), saved.end(), h.house) != saved.end()) {
                    change_house_trust(world, hs, h.house, h.head, h.base_trust, p.trust_reserve_saved, event_kind::trust_cause::kReserveSaved);
                } else if (std::find(shared.begin(), shared.end(), h.house) != shared.end()) {
                    // P1898: one line a house (its head).
                    change_house_trust(world, hs, h.house, h.head, h.base_trust, p.trust_share_hard, event_kind::trust_cause::kShareHard);
                    world.record_event(event_kind::kResultJudged, c.id, h.head,
                                       result_value::pack(result_code::kShareHard, result_code::kWent, false, 0, 0));
                }
            }
            if (!saved.empty()) {
                const std::int32_t before = c.prestige;
                c.prestige = clamp100(std::int64_t{c.prestige} + p.prestige_reserve_saved);
                world.record_event(event_kind::kResultJudged, c.id, static_cast<std::uint32_t>(saved.size()),
                                   result_value::pack(result_code::kReserveSaved, result_code::kWent, false, order_kind::kHarvestStore,
                                                      c.prestige - before));
            }
        }
    }
}

void PrestigeSystem::right_after_all(World& world, CastroPrestige& c, const std::vector<PersonId>& houses) {
    // P1899: «Tenías razón»: what each «no» house lost by your insisting, back, and razon_extra more.
    if (assembly_ == nullptr) return;
    const std::int64_t today = world.days_elapsed();
    const Fixed band = assembly_->data().params.neutral_band;
    const std::span<const Person> all = world.people().all();
    for (Pending& q : pending_) {
        if ((q.state & result_code::kStateRight) == 0 || q.judge >= today) continue;
        const Order* o = world.orders().find(q.order);
        if (o == nullptr || static_cast<SettlementId>(o->target) != c.id) continue;
        q.state = 0;  // done: out below
        const AssemblyDecision* decision = nullptr;
        for (const AssemblyDecision& d : assembly_->decisions()) {
            if (d.order == q.order) decision = &d;
        }
        if (decision == nullptr) continue;
        const std::vector<HouseVote> votes = decision->votes;
        std::vector<PersonId> done;
        for (const HouseVote& v : votes) {
            if (v.posture >= -band || v.head == kNobody || v.head > houses.size() || all[v.head - 1].is_dead() ||
                all[v.head - 1].home != c.id) {
                continue;
            }
            for (const AssemblyHouse& h : assembly_->houses(world, today)) {
                if (h.house != houses[v.head - 1] || std::find(done.begin(), done.end(), h.house) != done.end()) continue;
                done.push_back(h.house);
                change_house_trust(world, houses, h.house, h.head, h.base_trust, v.trust_lost + data_.params.right_extra,
                                   event_kind::trust_cause::kRightAfterAll);
                break;
            }
        }
    }
    std::erase_if(pending_, [&](const Pending& q) { return q.what == result_code::kPendingProposal && q.state == 0 && q.judge >= 0 && q.judge < today; });
}

void PrestigeSystem::toward_middle(World& world, const std::vector<HouseSeasonView>& closes, const std::vector<PersonId>& houses) {
    // P1896: outside the band, a step towards the middle; inside, nothing.
    const PrestigeParams& p = data_.params;
    if (p.trust_back == 0) return;
    for (const HouseSeasonView& h : closes) {
        const std::int32_t seen = clamp100(std::int64_t{h.base_trust} + trust_offset(h.head));
        std::int32_t delta = 0;
        if (seen > p.trust_middle + p.trust_middle_band) delta = -std::min(p.trust_back, seen - p.trust_middle - p.trust_middle_band);
        if (seen < p.trust_middle - p.trust_middle_band) delta = std::min(p.trust_back, p.trust_middle - p.trust_middle_band - seen);
        change_house_trust(world, houses, h.house, h.head, h.base_trust, delta, event_kind::trust_cause::kTowardMiddle);
    }
}


// ------------------------------------------------------------------ calidad 0082 e

Concord PrestigeSystem::concord(const World& world, SettlementId settlement) const {
    // P1350: points of what already exists, read today; no conduct changes.
    Concord out;
    const PrestigeParams& p = data_.params;
    const CastroPrestige* c = castro(settlement);
    if (c == nullptr) return out;
    const std::span<const Person> all = world.people().all();
    const auto ours = [&](PersonId id) { return id >= 1 && id <= all.size() && all[id - 1].home == settlement; };
    // A warning first, then disputes, hunger, trust and debts (the order of ties).
    if (conflicts_ != nullptr && conflicts_->enabled()) {
        for (const LeaveWarning& w : conflicts_->leave_warnings()) {
            if (ours(w.house)) out.causes.push_back({concord_code::kLeaving, p.concord_leaving, w.house, w.other});
        }
        for (const Conflict& k : conflicts_->conflicts()) {
            if (k.open() && k.inside() && ours(k.house)) out.causes.push_back({concord_code::kDispute, p.concord_dispute, k.house, k.accused});
        }
    }
    if (food_ != nullptr && food_->enabled_for(settlement)) {
        const CastroCover cover = food_->cover_today(world, settlement, false);
        // QA 4 (calidad-0082 §17.3, P1535): «sobra» with the larder's raya S (trade_rules::spare_line),
        // passed by x (1 + histeresis) as the larder asks to rise: never «sobra» of a house the larder
        // still sees «para un año malo»; below J is at once in both.
        const Fixed rise = food_->larder_data() != nullptr ? food_->larder_data()->params.hysteresis : Fixed::lit(0.05);
        const auto spare_seen = [&](std::int64_t margin) {
            const std::int64_t s = trade_rules::spare_line(margin);
            return s + food_classes::mul_div(s, rise.raw(), std::int64_t{1} << Fixed::kFracBits);
        };
        // The house furthest below lo justo (by days of its need) and the one furthest above its margin.
        std::size_t low = cover.size();
        std::size_t high = cover.size();
        std::int64_t low_days = 0;
        std::int64_t high_days = 0;
        for (std::size_t g = 0; g < cover.size(); ++g) {
            const std::int64_t need = std::max<std::int64_t>(1, cover.need_day[g]);
            const std::int64_t stores = cover.free[g] + cover.reserve[g];
            if (cover.free[g] < cover.just[g]) {
                const std::int64_t days = (cover.just[g] - cover.free[g]) / need;
                if (low == cover.size() || days > low_days) {
                    low = g;
                    low_days = days;
                }
            } else if (cover.free[g] >= spare_seen(cover.margin[g])) {
                const std::int64_t days = (stores - cover.margin[g]) / need;
                if (high == cover.size() || days > high_days) {
                    high = g;
                    high_days = days;
                }
            }
        }
        if (low < cover.size() && high < cover.size()) {
            out.causes.push_back({concord_code::kUnevenHunger, p.concord_hunger, cover.house[low], cover.house[high]});
        }
    }
    if (c->mean_trust < p.concord_trust_very_low) {
        out.causes.push_back({concord_code::kLowTrust, p.concord_trust_very_low_points, static_cast<PersonId>(c->mean_trust), kNobody});
    } else if (c->mean_trust < p.concord_trust_low) {
        out.causes.push_back({concord_code::kLowTrust, p.concord_trust_low_points, static_cast<PersonId>(c->mean_trust), kNobody});
    }
    if (food_ != nullptr && food_->enabled_for(settlement)) {
        for (const Debt& d : food_->debts()) {
            if (d.settlement != settlement || !d.overdue || d.left <= 0 || d.borrower.empty()) continue;
            out.causes.push_back({concord_code::kDebt, p.concord_debt, d.borrower.front(), d.lender.empty() ? kNobody : d.lender.front()});
        }
    }
    std::stable_sort(out.causes.begin(), out.causes.end(),
                     [](const ConcordCause& a, const ConcordCause& b) { return a.points > b.points; });
    std::erase_if(out.causes, [](const ConcordCause& x) { return x.points <= 0; });
    for (const ConcordCause& x : out.causes) out.points += x.points;
    out.level = out.points >= p.concord_bad     ? concord_code::kBad
                : out.points >= p.concord_tense ? concord_code::kTense
                                                : concord_code::kGood;
    return out;
}

std::int32_t PrestigeSystem::herd_per_mouth(const World& world, SettlementId settlement) const {
    if (food_ == nullptr || !food_->enabled_for(settlement)) return -1;
    const HerdView v = food_->herd_view(world, settlement);
    if (!v.on || v.units_x100 <= 0) return -1;
    std::int64_t raw = 0;
    for (const Fixed h : v.heads) raw += std::max<std::int64_t>(0, h.raw());
    // heads x 100 000 / (units x 100) = heads a mouth x 1000; the heads in Q32.32.
    const std::int64_t value = (raw / v.units_x100) * 100000 / (std::int64_t{1} << 32);
    return static_cast<std::int32_t>(std::clamp<std::int64_t>(value, 0, INT32_MAX));
}

GoalProgress PrestigeSystem::goal_progress(const World& world, SettlementId settlement, std::uint8_t goal) const {
    GoalProgress g;
    g.goal = goal;
    const CastroPrestige* c = castro(settlement);
    if (c == nullptr || goal >= goal_code::kGoals) return g;
    const PrestigeParams& p = data_.params;
    const std::int64_t today = world.days_elapsed();
    const std::int64_t from = c->offer_day >= 0 ? c->offer_day : today;
    const std::int64_t year_end = next_day_of_year(world, from, season_first_day(Season::Spring) - 1);
    const bool food = food_ != nullptr && food_->enabled_for(settlement);
    switch (goal) {
        case goal_code::kRoof: {
            // Houses under their own roof or with kin, of all the houses (one a house).
            std::int64_t houses = 0;
            if (agenda_ != nullptr) {
                for (const PersonId id : world.people().living()) {
                    if (world.people().all()[id - 1].home == settlement && agenda_->household_of(id) == id) ++houses;
                }
            }
            const std::int64_t roofless =
                construction_ != nullptr && construction_->enabled_for(settlement) ? construction_->houses_without_roof(world, settlement) : 0;
            g.now = houses - roofless;
            g.target = houses;
            g.met_now = construction_ != nullptr && construction_->enabled_for(settlement) && houses > 0 && roofless == 0;
            g.deadline = next_day_of_year(world, from, first_of_month(p.goal_roof_month));
            break;
        }
        case goal_code::kHarvest: {
            const CastroCover cover = food ? food_->cover_today(world, settlement, false) : CastroCover{};
            std::int64_t below = 0;
            for (std::size_t h = 0; h < cover.size(); ++h) below += cover.free[h] < cover.just[h] ? 1 : 0;
            g.now = cover.size() > 0 ? below : -1;  // -1: the food did not count the houses today (the founding day)
            g.target = 0;
            g.met_now = food && cover.size() > 0 && below == 0;
            g.deadline = next_day_of_year(world, from, first_of_month(p.goal_harvest_month));
            break;
        }
        case goal_code::kWood: {
            const std::int64_t days = zones_ != nullptr ? zones_->wood_days(settlement, p.goal_roof_month - 1) : -1;
            g.now = std::max<std::int64_t>(0, days);
            g.target = p.goal_wood_days;
            g.met_now = days >= p.goal_wood_days;
            g.deadline = next_day_of_year(world, from, first_of_month(p.goal_roof_month));
            break;
        }
        case goal_code::kPeace: {
            const Concord k = concord(world, settlement);
            for (const ConcordCause& x : k.causes) {
                g.now += x.kind == concord_code::kDispute || x.kind == concord_code::kLeaving ? 1 : 0;
            }
            g.target = 0;
            g.met_now = g.now == 0;
            g.deadline = year_end;
            break;
        }
        case goal_code::kBadYear: {
            const CastroCover cover = food ? food_->cover_today(world, settlement, false) : CastroCover{};
            std::int64_t reserve = 0;
            std::int64_t need = 0;
            for (std::size_t h = 0; h < cover.size(); ++h) {
                reserve += cover.reserve[h];
                need += cover.need_day[h];
            }
            g.now = need > 0 ? reserve / need : -1;
            g.target = p.goal_reserve_days;
            g.met_now = need > 0 && g.now >= p.goal_reserve_days;
            g.deadline = next_day_of_year(world, from, season_first_day(Season::Winter));
            break;
        }
        case goal_code::kHerd: {
            // The % above last autumn's heads a mouth (the base when offered).
            const std::int32_t base = c->offer_day >= 0 ? c->herd_base : c->herd_autumn;
            const std::int32_t now = herd_per_mouth(world, settlement);
            g.now = base > 0 && now >= 0 ? (std::int64_t{now} - base) * 100 / base : 0;
            g.target = p.goal_herd_pct;
            g.met_now = base > 0 && now >= 0 && std::int64_t{now} * 100 >= std::int64_t{base} * (100 + p.goal_herd_pct);
            g.deadline = next_day_of_year(world, from, season_first_day(Season::Winter));
            break;
        }
        case goal_code::kKnow: {
            // The best level of someone young enough in healing or building.
            std::int64_t best = 0;
            if (skills_ != nullptr) {
                for (const PersonId id : world.people().living()) {
                    const Person& person = world.people().all()[id - 1];
                    if (person.home != settlement) continue;
                    const std::int64_t age = People::age_years(person, today);
                    if (age < p.goal_skill_age_min || age > p.goal_skill_age_max) continue;
                    for (const std::size_t skill : {std::size_t{skill_code::kHealing}, std::size_t{skill_code::kBuilding}}) {
                        best = std::max<std::int64_t>(best, skills_->level(id, skill));
                    }
                }
            }
            g.now = best;
            g.target = p.goal_skill_level;
            g.met_now = skills_ != nullptr && best >= p.goal_skill_level;
            g.deadline = year_end;
            break;
        }
        default: break;
    }
    return g;
}

std::uint32_t PrestigeSystem::goal_reason(SettlementId settlement, std::uint8_t goal, std::int64_t day) const noexcept {
    const CastroPrestige* c = castro(settlement);
    if (c == nullptr || c->goal != goal_code::kUnchosen || day > c->choose_until || day <= c->offer_day) {
        return order_reason::kNotPossible;
    }
    if (goal == goal_code::kNone) return order_reason::kNone;
    return std::find(c->offer.begin(), c->offer.end(), goal) != c->offer.end() ? order_reason::kNone : order_reason::kInvalidParams;
}

OrderResult PrestigeSystem::on_order(World& world, const Order& order) {
    if (order.kind != order_kind::kChooseGoal) return OrderResult::not_mine();
    if (order.params[0] < 0 || order.params[0] > 0xFF || order.params[1] != 0 || order.params[2] != 0 || order.params[3] != 0) {
        return OrderResult::rejected(order_reason::kInvalidParams);
    }
    const auto settlement = static_cast<SettlementId>(order.target);
    const auto goal = static_cast<std::uint8_t>(order.params[0]);
    const std::uint32_t reason = goal_reason(settlement, goal, world.days_elapsed());
    if (reason != order_reason::kNone) return OrderResult::rejected(reason);
    CastroPrestige& c = *castro_mut(settlement);
    c.goal = goal;
    const GoalProgress g = goal_progress(world, settlement, goal);
    world.record_event(event_kind::kGoal, settlement, goal, goal_value::pack(goal_code::kChosen, g.now, g.target));
    return OrderResult::applied();
}

// Judges goal `goal` today: its bit if it is met; the chosen one, met (with
// its reward) or, if `final`, expired.
void PrestigeSystem::judge_goal_at(World& world, CastroPrestige& c, std::uint8_t goal, bool final) {
    if (c.offer_day < 0 || goal >= goal_code::kGoals) return;
    const GoalProgress g = goal_progress(world, c.id, goal);
    if (g.met_now) c.met = static_cast<std::uint8_t>(c.met | goal_bit(goal));
    if (c.goal != goal || c.goal_done != 0) return;
    if (!g.met_now && !final) return;
    const std::int64_t value = goal_value::pack(g.met_now ? goal_code::kMet : goal_code::kExpired, g.now, g.target);
    world.record_event(event_kind::kGoal, c.id, goal, value);
    c.goal_done = g.met_now ? goal_code::kMet : goal_code::kExpired;
    if (!g.met_now) return;
    // P1349: above both passive caps.
    const PrestigeParams& p = data_.params;
    const std::int32_t before = c.prestige;
    c.prestige = clamp100(std::int64_t{c.prestige} + p.goal_prestige);
    c.account[prestige_code::kGoalMet] += c.prestige - before;
    if (agenda_ == nullptr || assembly_ == nullptr || p.goal_trust == 0) return;
    const std::int64_t today = world.days_elapsed();
    const std::vector<PersonId> houses = provisional_households(world, agenda_->data().params, demography_, today);
    for (const AssemblyHouse& h : assembly_->houses(world, today)) {
        change_house_trust(world, houses, h.house, h.head, h.base_trust, p.goal_trust, event_kind::trust_cause::kGoalMet);
    }
}

void PrestigeSystem::make_offer(World& world, CastroPrestige& c) {
    const std::int64_t today = world.days_elapsed();
    if (c.offer_day >= 0) {
        // The year closes: peace and knowledge on their day, and the chosen one if still open.
        judge_goal_at(world, c, goal_code::kPeace, true);
        judge_goal_at(world, c, goal_code::kKnow, true);
        if (c.goal < goal_code::kGoals) judge_goal_at(world, c, c.goal, true);
        c.last_met = c.met;
        c.last_goal = c.goal == goal_code::kUnchosen ? goal_code::kNone : c.goal;
    }
    c.met = 0;
    c.goal_done = 0;
    c.offer_day = today;
    c.herd_base = c.herd_autumn;
    const std::int64_t next = assembly_ != nullptr ? assembly_->next_assembly_day(world, today + 1) : -1;
    c.choose_until = next > today + 1 ? next - 1 : today + 91;
    c.offer.fill(goal_code::kNone);
    std::size_t n = 0;
    const auto wanted = static_cast<std::size_t>(std::clamp<std::int32_t>(data_.params.goals_offered, 1, goal_code::kOffered));
    for (std::uint8_t goal = 0; goal < goal_code::kGoals && n < wanted; ++goal) {
        // Not the one met alone last year without choosing it (P1349), nor one met today.
        if ((c.last_met & goal_bit(goal)) != 0 && c.last_goal != goal) continue;
        if (goal == goal_code::kHerd && c.herd_base <= 0) continue;
        if (goal == goal_code::kWood && (zones_ == nullptr || zones_->wood_days(c.id, 0) < 0)) continue;
        if ((goal == goal_code::kHarvest || goal == goal_code::kBadYear || goal == goal_code::kHerd) &&
            (food_ == nullptr || !food_->enabled_for(c.id))) {
            continue;
        }
        if (goal == goal_code::kRoof && (construction_ == nullptr || !construction_->enabled_for(c.id))) continue;
        if (goal == goal_code::kKnow && skills_ == nullptr) continue;
        const GoalProgress g = goal_progress(world, c.id, goal);
        // Met today, or not known yet (the founding day). The herd counts only after the slaughter:
        // in spring the births are in, so «today» says nothing.
        if ((g.met_now && goal != goal_code::kHerd) || g.now < 0) continue;
        c.offer[n++] = goal;
    }
    c.goal = n > 0 ? goal_code::kUnchosen : goal_code::kNone;
}

void PrestigeSystem::look_concord(World& world, CastroPrestige& c) {
    const Concord k = concord(world, c.id);
    if (k.level > c.concord) {
        // Told when it gets worse, never when it gets better (P1350), with the cause that weighs most.
        std::int64_t value = 0;
        if (!k.causes.empty()) {
            const ConcordCause& x = k.causes.front();
            value = static_cast<std::int64_t>(x.kind) | (static_cast<std::int64_t>(x.a & 0xFFFFFF) << 8) |
                    (static_cast<std::int64_t>(x.b & 0xFFFFFF) << 32);
        }
        world.record_event(event_kind::kConcord, c.id, k.level, value);
    }
    c.concord = k.level;
}

// ------------------------------------------------------------------ save

std::uint64_t PrestigeSystem::state_hash() const noexcept {
    std::uint64_t h = hash_mix(kHashSeed, castros_.size());
    for (const CastroPrestige& c : castros_) {
        h = hash_mix(h, c.id);
        h = hash_mix(h, static_cast<std::uint64_t>(c.prestige));
        h = hash_mix(h, c.rank);
        h = hash_mix(h, static_cast<std::uint64_t>(c.mean_trust));
        h = hash_mix(h, static_cast<std::uint64_t>(c.season));
        h = hash_mix(h, static_cast<std::uint64_t>(c.heard_closes));
        h = hash_mix(h, static_cast<std::uint64_t>(c.other_closes));
        h = hash_mix(h, c.rival);
        h = hash_mix(h, static_cast<std::uint64_t>(c.spent_day));
        h = hash_mix(h, static_cast<std::uint64_t>(c.enabled_day));
        for (std::size_t i = 0; i < prestige_code::kCauses; ++i) {
            h = hash_mix(h, static_cast<std::uint64_t>(static_cast<std::int64_t>(c.account[i])));
        }
        for (std::size_t i = 0; i < prestige_code::kCauses; ++i) {
            h = hash_mix(h, static_cast<std::uint64_t>(static_cast<std::int64_t>(c.last_account[i])));
        }
        // E2e: the causes from kCauses on, only if any (worlds without them keep their hash).
        for (std::size_t i = prestige_code::kCauses; i < prestige_code::kAccountCauses; ++i) {
            if (c.account[i] != 0) h = hash_mix(hash_mix(h, 0x100 + i), static_cast<std::uint64_t>(static_cast<std::int64_t>(c.account[i])));
            if (c.last_account[i] != 0) {
                h = hash_mix(hash_mix(h, 0x200 + i), static_cast<std::uint64_t>(static_cast<std::int64_t>(c.last_account[i])));
            }
        }
        h = hash_mix(h, static_cast<std::uint64_t>(c.last_well));
        h = hash_mix(h, static_cast<std::uint64_t>(c.last_bad));
        h = hash_mix(h, static_cast<std::uint64_t>(c.commands));
        h = hash_mix(h, static_cast<std::uint64_t>(c.impositions));
        h = hash_mix(h, static_cast<std::uint64_t>(c.spent));
        h = hash_mix(h, static_cast<std::uint64_t>(c.resent_closes));
        h = hash_mix(h, static_cast<std::uint64_t>(c.calm_closes));
        if (c.rival_cause != 0) h = hash_mix(h, c.rival_cause);  // worlds without a rival keep their hash
        // Calidad 0082 e: the goals and the concord, once they exist.
        if (c.offer_day >= 0 || c.concord != concord_code::kGood || c.herd_autumn >= 0) {
            for (const std::uint8_t g : c.offer) h = hash_mix(h, g);
            h = hash_mix(h, static_cast<std::uint64_t>(c.offer_day));
            h = hash_mix(h, static_cast<std::uint64_t>(c.choose_until));
            h = hash_mix(h, c.goal);
            h = hash_mix(h, c.goal_done);
            h = hash_mix(h, c.met);
            h = hash_mix(h, c.last_met);
            h = hash_mix(h, c.last_goal);
            h = hash_mix(h, static_cast<std::uint64_t>(static_cast<std::int64_t>(c.herd_autumn)));
            h = hash_mix(h, static_cast<std::uint64_t>(static_cast<std::int64_t>(c.herd_base)));
            h = hash_mix(h, c.concord);
        }
        // Decision 0105: the years seen, once seen.
        if (c.weather_year != CastroPrestige::kNoYear) {
            h = hash_mix(h, static_cast<std::uint64_t>(static_cast<std::int64_t>(c.weather_year)));
            h = hash_mix(h, c.year_class);
            h = hash_mix(h, c.last_class);
        }
    }
    for (const Pending& q : pending_) {
        h = hash_mix(h, q.order);
        h = hash_mix(h, q.what);
        h = hash_mix(h, q.state);
        h = hash_mix(h, static_cast<std::uint64_t>(q.day));
        h = hash_mix(h, static_cast<std::uint64_t>(q.judge));
        h = hash_mix(h, q.house);
    }
    for (std::size_t i = 0; i < mid_hunger_.size(); ++i) {
        if (mid_hunger_[i] == 0) continue;
        h = hash_mix(h, 0x4D00000000ULL | i);
        h = hash_mix(h, static_cast<std::uint64_t>(mid_hunger_[i]));
    }
    for (std::size_t i = 0; i < offsets_.size(); ++i) {
        if (offsets_[i] == 0) continue;
        h = hash_mix(h, i);
        h = hash_mix(h, static_cast<std::uint64_t>(static_cast<std::int64_t>(offsets_[i])));
    }
    for (std::size_t i = 0; i < season_.size(); ++i) {
        if (season_[i] == PersonSeason{}) continue;
        h = hash_mix(h, i);
        h = hash_mix(h, season_[i].hungry);
        h = hash_mix(h, season_[i].errands);
        h = hash_mix(h, season_[i].commanded);
        if (season_[i].short_days != 0) h = hash_mix(h, 0x5300U | season_[i].short_days);
    }
    return h;
}

void PrestigeSystem::save(Writer& out) const {
    if (castros_.empty()) return;  // an empty block, as before this system existed
    out.u64(data_.fingerprint);
    out.u32(static_cast<std::uint32_t>(castros_.size()));
    for (const CastroPrestige& c : castros_) {
        out.u32(c.id);
        out.i32(c.prestige);
        out.u8(c.rank);
        out.i32(c.mean_trust);
        out.i32(c.season);
        out.i32(c.heard_closes);
        out.i32(c.other_closes);
        out.u32(c.rival);
        out.i64(c.spent_day);
        out.i64(c.enabled_day);
        for (std::size_t i = 0; i < prestige_code::kCauses; ++i) out.i32(c.account[i]);
        for (std::size_t i = 0; i < prestige_code::kCauses; ++i) out.i32(c.last_account[i]);
        out.i32(c.last_well);
        out.i32(c.last_bad);
        out.i64(c.commands);
        out.i64(c.impositions);
        out.i64(c.spent);
    }
    std::uint32_t nonzero = 0;
    for (const std::int32_t o : offsets_) nonzero += o != 0 ? 1U : 0U;
    out.u32(nonzero);
    for (std::size_t i = 0; i < offsets_.size(); ++i) {
        if (offsets_[i] == 0) continue;
        out.u32(static_cast<std::uint32_t>(i + 1));
        out.i32(offsets_[i]);
    }
    std::uint32_t used = 0;
    for (const PersonSeason& s : season_) used += s.old_part_empty() ? 0U : 1U;
    out.u32(used);
    for (std::size_t i = 0; i < season_.size(); ++i) {
        if (season_[i].old_part_empty()) continue;
        out.u32(static_cast<std::uint32_t>(i + 1));
        out.u8(season_[i].hungry);
        out.u16(season_[i].errands);
        out.u8(season_[i].commanded);
    }
    // Second part (P689): a block of before ends above and loads with zeros.
    for (const CastroPrestige& c : castros_) {
        out.i32(c.resent_closes);
        out.i32(c.calm_closes);
    }
    // Third part (QA 2, N1): why the rival speaks.
    for (const CastroPrestige& c : castros_) out.u8(c.rival_cause);
    // Fourth part (E2e): the account's causes from kCauses on, and the days
    // below lo justo that could be covered (cause 15). A block of before ends
    // above and loads with zeros.
    for (const CastroPrestige& c : castros_) {
        for (std::size_t i = prestige_code::kCauses; i < prestige_code::kAccountCauses; ++i) out.i32(c.account[i]);
        for (std::size_t i = prestige_code::kCauses; i < prestige_code::kAccountCauses; ++i) out.i32(c.last_account[i]);
    }
    std::uint32_t short_count = 0;
    for (const PersonSeason& s : season_) short_count += s.short_days != 0 ? 1U : 0U;
    out.u32(short_count);
    for (std::size_t i = 0; i < season_.size(); ++i) {
        if (season_[i].short_days == 0) continue;
        out.u32(static_cast<std::uint32_t>(i + 1));
        out.u8(season_[i].short_days);
    }
    // Fifth part (calidad 0082 e): the goals of the year and the concord's level.
    for (const CastroPrestige& c : castros_) {
        for (const std::uint8_t g : c.offer) out.u8(g);
        out.i64(c.offer_day);
        out.i64(c.choose_until);
        out.u8(c.goal);
        out.u8(c.goal_done);
        out.u8(c.met);
        out.u8(c.last_met);
        out.u8(c.last_goal);
        out.i32(c.herd_autumn);
        out.i32(c.herd_base);
        out.u8(c.concord);
    }
    // Sixth part (decision 0105): the years seen, what is pending a judgement
    // and the last look in hunger media of each person. A block of before ends
    // above and loads with nothing pending.
    for (const CastroPrestige& c : castros_) {
        out.i32(c.weather_year);
        out.u8(c.year_class);
        out.u8(c.last_class);
    }
    out.u32(static_cast<std::uint32_t>(pending_.size()));
    for (const Pending& q : pending_) {
        out.u32(q.order);
        out.u8(q.what);
        out.u8(q.state);
        out.i64(q.day);
        out.i64(q.judge);
        out.u32(q.house);
    }
    std::uint32_t looks = 0;
    for (const std::int32_t d : mid_hunger_) looks += d != 0 ? 1U : 0U;
    out.u32(looks);
    for (std::size_t i = 0; i < mid_hunger_.size(); ++i) {
        if (mid_hunger_[i] == 0) continue;
        out.u32(static_cast<std::uint32_t>(i + 1));
        out.i32(mid_hunger_[i]);
    }
}

bool PrestigeSystem::load(Reader& in) {
    if (in.at_end()) {
        castros_.clear();
        offsets_.clear();
        season_.clear();
        pending_.clear();
        mid_hunger_.clear();
        return true;
    }
    if (in.u64() != data_.fingerprint) return false;
    const std::uint32_t count = in.u32();
    if (!in.ok() || count == 0 || count > 1024) return false;
    std::vector<CastroPrestige> castros;
    for (std::uint32_t i = 0; i < count; ++i) {
        CastroPrestige c;
        c.id = in.u32();
        c.prestige = in.i32();
        c.rank = in.u8();
        c.mean_trust = in.i32();
        c.season = in.i32();
        c.heard_closes = in.i32();
        c.other_closes = in.i32();
        c.rival = in.u32();
        c.spent_day = in.i64();
        c.enabled_day = in.i64();
        for (std::size_t k = 0; k < prestige_code::kCauses; ++k) c.account[k] = in.i32();
        for (std::size_t k = 0; k < prestige_code::kCauses; ++k) c.last_account[k] = in.i32();
        c.last_well = in.i32();
        c.last_bad = in.i32();
        c.commands = in.i64();
        c.impositions = in.i64();
        c.spent = in.i64();
        const auto in_range = [](std::int32_t v, std::int32_t lo, std::int32_t hi) { return v >= lo && v <= hi; };
        if (!in.ok() || c.id == kNoSettlement || (!castros.empty() && castros.back().id >= c.id) ||
            !in_range(c.prestige, 0, 100) || c.rank >= prestige_code::kRanks || !in_range(c.mean_trust, 0, 100) ||
            !in_range(c.season, 0, 3) || c.heard_closes < 0 || c.other_closes < 0 || c.spent_day < -1 || c.enabled_day < 0 ||
            c.last_well < 0 || c.last_bad < 0 || c.commands < 0 || c.impositions < 0 || c.spent < 0) {
            return false;
        }
        for (const std::int32_t a : c.account) {
            if (!in_range(a, -100000, 100000)) return false;
        }
        for (const std::int32_t a : c.last_account) {
            if (!in_range(a, -100000, 100000)) return false;
        }
        castros.push_back(c);
    }
    const std::uint32_t offsets = in.u32();
    if (!in.ok() || offsets > in.remaining() / 8) return false;
    std::vector<std::int32_t> offset_of;
    std::uint32_t last = 0;
    for (std::uint32_t i = 0; i < offsets; ++i) {
        const std::uint32_t id = in.u32();
        const std::int32_t o = in.i32();
        if (!in.ok() || id <= last || id > (1U << 24) || o == 0 || o < -100 || o > 100) return false;
        last = id;
        if (offset_of.size() < id) offset_of.resize(id, 0);
        offset_of[id - 1] = o;
    }
    const std::uint32_t used = in.u32();
    if (!in.ok() || used > in.remaining() / 8) return false;
    std::vector<PersonSeason> seasons;
    last = 0;
    for (std::uint32_t i = 0; i < used; ++i) {
        const std::uint32_t id = in.u32();
        PersonSeason s;
        s.hungry = in.u8();
        s.errands = in.u16();
        s.commanded = in.u8();
        if (!in.ok() || id <= last || id > (1U << 24) || s.hungry > 1 || s == PersonSeason{}) return false;
        last = id;
        if (seasons.size() < id) seasons.resize(id);
        seasons[id - 1] = s;
    }
    if (!in.ok()) return false;
    if (!in.at_end()) {
        for (CastroPrestige& c : castros) {
            c.resent_closes = in.i32();
            c.calm_closes = in.i32();
            if (!in.ok() || c.resent_closes < 0 || c.calm_closes < 0) return false;
        }
    }
    if (!in.at_end()) {
        for (CastroPrestige& c : castros) {
            c.rival_cause = in.u8();
            const bool known = c.rival_cause == event_kind::rival_code::kRisesHeard ||
                               c.rival_cause == event_kind::rival_code::kRisesResentful;
            if (!in.ok() || (c.rival == kNobody) != (c.rival_cause == 0) || (c.rival != kNobody && !known)) return false;
        }
    } else {
        // A block of before: a rival out of «Te oyen» can only come from resentment.
        for (CastroPrestige& c : castros) {
            if (c.rival == kNobody) continue;
            c.rival_cause = c.rank == prestige_code::kHeard ? event_kind::rival_code::kRisesHeard
                                                            : event_kind::rival_code::kRisesResentful;
        }
    }
    if (in.ok() && !in.at_end()) {
        // Fourth part (E2e).
        for (CastroPrestige& c : castros) {
            for (std::size_t k = prestige_code::kCauses; k < prestige_code::kAccountCauses; ++k) c.account[k] = in.i32();
            for (std::size_t k = prestige_code::kCauses; k < prestige_code::kAccountCauses; ++k) c.last_account[k] = in.i32();
            for (std::size_t k = prestige_code::kCauses; k < prestige_code::kAccountCauses; ++k) {
                if (c.account[k] < -100000 || c.account[k] > 100000 || c.last_account[k] < -100000 || c.last_account[k] > 100000) {
                    return false;
                }
            }
        }
        const std::uint32_t shorts = in.u32();
        if (!in.ok() || shorts > in.remaining() / 5) return false;
        last = 0;
        for (std::uint32_t i = 0; i < shorts; ++i) {
            const std::uint32_t id = in.u32();
            const std::uint8_t days = in.u8();
            if (!in.ok() || id <= last || id > (1U << 24) || days == 0) return false;
            last = id;
            if (seasons.size() < id) seasons.resize(id);
            seasons[id - 1].short_days = days;
        }
    }
    if (in.ok() && !in.at_end()) {
        // Fifth part (calidad 0082 e); a block of before loads with no goals.
        const auto goal_ok = [](std::uint8_t g, bool open) {
            return g < goal_code::kGoals || g == goal_code::kNone || (open && g == goal_code::kUnchosen);
        };
        for (CastroPrestige& c : castros) {
            for (std::uint8_t& g : c.offer) g = in.u8();
            c.offer_day = in.i64();
            c.choose_until = in.i64();
            c.goal = in.u8();
            c.goal_done = in.u8();
            c.met = in.u8();
            c.last_met = in.u8();
            c.last_goal = in.u8();
            c.herd_autumn = in.i32();
            c.herd_base = in.i32();
            c.concord = in.u8();
            if (!in.ok() || c.offer_day < -1 || c.choose_until < -1 || !goal_ok(c.goal, true) || !goal_ok(c.last_goal, false) ||
                (c.goal_done != 0 && c.goal_done != goal_code::kMet && c.goal_done != goal_code::kExpired) ||
                c.met >= (1U << goal_code::kGoals) || c.last_met >= (1U << goal_code::kGoals) || c.herd_autumn < -1 ||
                c.herd_base < -1 || c.concord > concord_code::kBad) {
                return false;
            }
            for (const std::uint8_t g : c.offer) {
                if (!goal_ok(g, false)) return false;
            }
        }
    }
    std::vector<Pending> pending;
    std::vector<std::int32_t> mid;
    if (in.ok() && !in.at_end()) {
        // Sixth part (decision 0105).
        for (CastroPrestige& c : castros) {
            c.weather_year = in.i32();
            c.year_class = in.u8();
            c.last_class = in.u8();
            if (!in.ok() || c.year_class > food_code::kBadYear || c.last_class > food_code::kBadYear) return false;
        }
        const std::uint32_t n = in.u32();
        if (!in.ok() || n > in.remaining() / 26) return false;
        for (std::uint32_t i = 0; i < n; ++i) {
            Pending q;
            q.order = in.u32();
            q.what = in.u8();
            q.state = in.u8();
            q.day = in.i64();
            q.judge = in.i64();
            q.house = in.u32();
            if (!in.ok() || q.what < result_code::kPendingProposal || q.what > result_code::kPendingReserve || q.state > 3 || q.day < 0 ||
                q.judge < -1 || (q.what == result_code::kPendingProposal) != (q.order != kNoOrder) ||
                (q.what == result_code::kPendingProposal) == (q.house != kNobody) || q.house > (1U << 24)) {
                return false;
            }
            pending.push_back(q);
        }
        const std::uint32_t looks = in.u32();
        if (!in.ok() || looks > in.remaining() / 8) return false;
        last = 0;
        for (std::uint32_t i = 0; i < looks; ++i) {
            const std::uint32_t id = in.u32();
            const std::int32_t day = in.i32();
            if (!in.ok() || id <= last || id > (1U << 24) || day <= 0) return false;
            last = id;
            if (mid.size() < id) mid.resize(id, 0);
            mid[id - 1] = day;
        }
    }
    if (!in.ok() || !in.at_end()) return false;
    castros_ = std::move(castros);
    offsets_ = std::move(offset_of);
    season_ = std::move(seasons);
    pending_ = std::move(pending);
    mid_hunger_ = std::move(mid);
    return true;
}

}  // namespace galsim
