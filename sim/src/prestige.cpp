// The command of El común: prestige, ranks and the rival voice (ADR 0062). See prestige.hpp.

#include "galsim/prestige.hpp"

#include <algorithm>
#include <cstddef>
#include <iterator>
#include <string_view>
#include <utility>

#include "galsim/agenda.hpp"
#include "galsim/assembly.hpp"
#include "galsim/calendar.hpp"
#include "galsim/event_kinds.hpp"
#include "galsim/food.hpp"
#include "galsim/mountain.hpp"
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
};

std::int32_t clamp100(std::int64_t v) { return static_cast<std::int32_t>(std::clamp<std::int64_t>(v, 0, 100)); }

std::int32_t season_index(const World& world) { return static_cast<std::int32_t>(season_of(world.date().day_of_year)); }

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
    c.mean_trust = mean_trust(world, settlement);
    // Nobody starts above «Te escuchan» (§4.10.3): the rank goes up only by
    // closing seasons (P652).
    c.rank = std::min(rank_of(c.mean_trust), prestige_code::kListened);
    c.season = season_index(world);
    c.spent_day = world.days_elapsed();
    c.enabled_day = world.days_elapsed();
    const auto it = std::lower_bound(castros_.begin(), castros_.end(), settlement,
                                     [](const CastroPrestige& x, SettlementId s) { return x.id < s; });
    castros_.insert(it, c);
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
        if (cause != prestige_code::kBurnEscaped && cause != prestige_code::kAvoidableHunger && amount > 0) c->spent += amount;
        if (cause == prestige_code::kCommanded) ++c->commands;
        if (cause == prestige_code::kImposed) ++c->impositions;
        if (agenda_ == nullptr || assembly_ == nullptr) continue;
        const bool economy_trust = (cause == prestige_code::kLoanUnpaid || cause == prestige_code::kForgiveAsked) &&
                                   e.object != kNobody && food_ != nullptr;
        if (cause != prestige_code::kCommanded && cause != prestige_code::kImposed && !economy_trust &&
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
        if (economy_trust) {
            // E2d: the house that lent on your errand and got nothing back (trust
            // cause 12), or the house forgiven on your errand (13).
            if (const AssemblyHouse* h = house_of(e.object)) {
                const FoodParams& fp = food_->data().params;
                const bool unpaid = cause == prestige_code::kLoanUnpaid;
                change_house_trust(world, houses, h->house, h->head, h->base_trust, unpaid ? -fp.trust_loan_unpaid : fp.trust_forgive,
                                   unpaid ? event_kind::trust_cause::kLoanUnpaid : event_kind::trust_cause::kForgiveThanks);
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
                change_house_trust(world, houses, house.house, house.head, house.base_trust, p.trust_well,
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
        for (const PersonId id : world.people().living()) {
            if (castro(all[id - 1].home) == nullptr) continue;
            if (food_->hunger_of(id) >= low) person(id).hungry = 1;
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
    for (CastroPrestige& c : castros_) {
        if (c.season == season) continue;
        close_season(world, c, c.season);
        c.season = season;
        for (const PersonId id : world.people().living()) {
            if (all[id - 1].home == c.id && id <= season_.size()) season_[id - 1] = PersonSeason{};
        }
    }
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
}

bool PrestigeSystem::load(Reader& in) {
    if (in.at_end()) {
        castros_.clear();
        offsets_.clear();
        season_.clear();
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
    if (!in.ok() || !in.at_end()) return false;
    castros_ = std::move(castros);
    offsets_ = std::move(offset_of);
    season_ = std::move(seasons);
    return true;
}

}  // namespace galsim
