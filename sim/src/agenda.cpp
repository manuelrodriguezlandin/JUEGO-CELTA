#include "galsim/agenda.hpp"

#include "galsim/arrivals.hpp"
#include "galsim/life.hpp"

#include <algorithm>
#include <array>
#include <cassert>
#include <cstddef>
#include <iterator>
#include <limits>
#include <set>
#include <tuple>
#include <span>
#include <utility>
#include <vector>

#include "galsim/assembly.hpp"
#include "galsim/calendar.hpp"
#include "galsim/conflicts.hpp"
#include "galsim/construction.hpp"
#include "galsim/demography.hpp"
#include "galsim/event_kinds.hpp"
#include "galsim/kinship.hpp"
#include "galsim/mountain.hpp"
#include "galsim/needs.hpp"
#include "galsim/skills.hpp"
#include "galsim/weather.hpp"
#include "galsim/zones.hpp"

namespace galsim {

namespace {

using namespace agenda_code;

// ------------------------------------------------------------------ loader

AgendaLoadResult fail(std::string message) {
    AgendaLoadResult result;
    result.error = std::move(message);
    return result;
}

// Empty when the value is missing or not a string (avoids optional<string_view>,
// which trips GCC -O3 -Wmaybe-uninitialized).
std::string text_of(const json::Value* value) {
    if (value == nullptr) return {};
    const auto text = value->as_string();
    return text ? std::string(*text) : std::string();
}

bool int_in(const json::Value* value, std::int64_t lo, std::int64_t hi, std::int64_t& out) {
    if (value == nullptr) return false;
    const std::optional<std::int64_t> parsed = value->as_int();
    if (!parsed || *parsed < lo || *parsed > hi) return false;
    out = *parsed;
    return true;
}

bool fixed_in(const json::Value* value, Fixed lo, Fixed hi, Fixed& out) {
    if (value == nullptr) return false;
    const std::optional<Fixed> parsed = value->as_fixed();
    if (!parsed || *parsed < lo || *parsed > hi) return false;
    out = *parsed;
    return true;
}

constexpr std::string_view kSlotIds[kSlots] = {"manana", "tarde", "velada"};
constexpr std::string_view kGroupKeys[4] = {"nina", "nino", "mujer", "hombre"};
constexpr std::int32_t kDaysInMonth[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
constexpr std::size_t kMaxPlaces = 64;
constexpr std::size_t kMaxActivities = 200;  // below kNone
constexpr std::size_t kMaxDemands = 32;      // bits of Feast::kept_demands
const Fixed kMaxWeight = Fixed::from_int(1000);
// Customs stay small so that (custom x capacity)^2 of a whole settlement still
// fits in a Fixed sum (100 x 2 squared is 40 000 per candidate).
const Fixed kMaxTendency = Fixed::from_int(100);

struct ParameterSlot {
    std::string_view id;
    std::string_view unit;
    std::int32_t AgendaParams::*int_field;
    Fixed AgendaParams::*fixed_field;
};

constexpr ParameterSlot kParameters[] = {
    {"edad_trabajo", "anios", &AgendaParams::work_age, nullptr},
    {"edad_adulta", "anios", &AgendaParams::adult_age, nullptr},
    {"dias_final_embarazo", "dias", &AgendaParams::late_pregnancy_days, nullptr},
    {"dias_puerperio", "dias", &AgendaParams::postpartum_days, nullptr},
    {"dias_parida", "dias", &AgendaParams::lying_in_days, nullptr},
    {"dias_parida_sola", "dias", &AgendaParams::lying_in_alone_days, nullptr},
    {"dias_parida_dos", "dias", &AgendaParams::lying_in_two_days, nullptr},
    {"dias_crianza", "dias", &AgendaParams::nursing_days, nullptr},
    {"edad_vive_con_hijos", "anios", &AgendaParams::elder_with_children_age, nullptr},
    {"edad_cuida_ninos", "anios", &AgendaParams::minding_age, nullptr},
    {"edad_cuida_hermanos_hasta", "anios", &AgendaParams::sibling_minding_age, nullptr},
    {"exponente_tareas_fijas", "exponente", &AgendaParams::fixed_task_exponent, nullptr},
    {"capacidad_minima_fija", "proporcion", nullptr, &AgendaParams::min_fixed_capacity},
    {"dias_castro_nuevo", "dias", &AgendaParams::new_settlement_days, nullptr},
    {"edad_lleva_el_hogar", "anios", &AgendaParams::hearth_age, nullptr},
    {"parentesco_maximo_hogar", "generaciones", &AgendaParams::max_host_kinship, nullptr},
    {"umbral_combinar", "proporcion", nullptr, &AgendaParams::combine_threshold},
    {"dias_duelo", "dias", &AgendaParams::mourning_days, nullptr},
    {"dias_duelo_faena", "dias", &AgendaParams::mourning_harvest_days, nullptr},
    {"edad_reunion_duelo", "anios", &AgendaParams::wake_age, nullptr},
    {"parentesco_reunion_duelo", "generaciones", &AgendaParams::wake_kinship, nullptr},
};

// Slot mask from a list of slot ids (each at most once); 0 on error.
std::uint8_t slot_mask_of(const json::Value* list) {
    if (list == nullptr || !list->is_array() || list->size() == 0) return 0;
    std::uint8_t mask = 0;
    for (const json::Value& item : list->items()) {
        const std::string id = text_of(&item);
        std::size_t s = kSlots;
        for (std::size_t i = 0; i < kSlots; ++i) {
            if (kSlotIds[i] == id) s = i;
        }
        if (s == kSlots || has_slot(mask, s)) return 0;
        mask = static_cast<std::uint8_t>(mask | (1U << s));
    }
    return mask;
}

std::optional<std::uint8_t> index_of_activity(const AgendaData& data, const json::Value* value) {
    const std::string id = text_of(value);
    for (std::size_t i = 0; i < data.activities.size(); ++i) {
        if (data.activities[i].id == id) return static_cast<std::uint8_t>(i);
    }
    return std::nullopt;
}

std::optional<std::uint8_t> index_of_place(const AgendaData& data, const json::Value* value) {
    const std::string id = text_of(value);
    for (std::size_t i = 0; i < data.places.size(); ++i) {
        if (data.places[i].id == id) return static_cast<std::uint8_t>(i);
    }
    return std::nullopt;
}

std::string parse_slot(const json::Value& record, const std::string& where, AgendaData& data) {
    std::int64_t code = 0;
    if (!int_in(record.find("codigo"), 0, 255, code) || static_cast<std::size_t>(code) != data.slots.size() ||
        data.slots.size() >= kSlots) {
        return where + ": slot codes must be 0, 1, 2 in file order";
    }
    AgendaSlotDef slot;
    slot.id = text_of(record.find("id"));
    slot.name = text_of(record.find("nombre"));
    if (slot.id != kSlotIds[code]) return where + ": slot " + std::to_string(code) + " must be \"" + std::string(kSlotIds[code]) + "\"";
    if (slot.name.empty()) return where + ": missing \"nombre\"";
    const json::Value* minutes = record.find("minutos_mes");
    if (minutes == nullptr || !minutes->is_array() || minutes->size() != 12) {
        return where + ": \"minutos_mes\" must list 12 months";
    }
    for (std::size_t m = 0; m < 12; ++m) {
        std::int64_t value = 0;
        if (!int_in(&minutes->items()[m], 1, 720, value)) return where + ": minutes must be integers 1-720";
        slot.minutes[m] = static_cast<std::int32_t>(value);
    }
    data.slots.push_back(std::move(slot));
    return {};
}

std::string parse_place(const json::Value& record, const std::string& where, AgendaData& data) {
    std::int64_t code = 0;
    if (!int_in(record.find("codigo"), 0, 255, code) || static_cast<std::size_t>(code) != data.places.size() ||
        data.places.size() >= kMaxPlaces) {
        return where + ": place codes must be dense, in file order";
    }
    AgendaPlace place;
    place.id = text_of(record.find("id"));
    place.name = text_of(record.find("nombre"));
    if (place.id.empty() || place.name.empty()) return where + ": missing \"id\" or \"nombre\"";
    if (data.find_place(place.id) != nullptr) return where + ": repeated place";
    const json::Value* near = record.find("cerca_de_casa");
    const std::optional<bool> near_home = near != nullptr ? near->as_bool() : std::nullopt;
    if (!near_home) return where + ": \"cerca_de_casa\" must be true or false";
    place.near_home = *near_home;
    if (code == kHome && (place.id != "casa" || !place.near_home)) return where + ": place 0 must be \"casa\", near home";
    data.places.push_back(std::move(place));
    return {};
}

std::string parse_activity(const json::Value& record, const std::string& where, const FarmingData& farming,
                           AgendaData& data) {
    std::int64_t code = 0;
    if (!int_in(record.find("codigo"), 0, 255, code) || static_cast<std::size_t>(code) != data.activities.size() ||
        data.activities.size() >= kMaxActivities) {
        return where + ": activity codes must be dense, in file order";
    }
    Activity activity;
    activity.id = text_of(record.find("id"));
    activity.name = text_of(record.find("nombre"));
    if (activity.id.empty() || activity.name.empty()) return where + ": missing \"id\" or \"nombre\"";
    if (data.find_activity(activity.id) != nullptr) return where + ": repeated activity";

    const std::string effort = text_of(record.find("esfuerzo"));
    if (effort == "ninguno") {
        activity.effort = Effort::None;
    } else if (effort == "fuerza") {
        activity.effort = Effort::Strength;
    } else if (effort == "destreza") {
        activity.effort = Effort::Dexterity;
    } else {
        return where + ": \"esfuerzo\" must be ninguno, fuerza or destreza";
    }
    std::int64_t min_age = 0;
    if (!int_in(record.find("edad_min"), 0, 120, min_age)) return where + ": \"edad_min\" must be an integer 0-120";
    activity.min_age = static_cast<std::int32_t>(min_age);

    const json::Value* tendency = record.find("tendencia");
    if (tendency == nullptr || !tendency->is_object()) return where + ": missing \"tendencia\"";
    for (std::size_t g = 0; g < 4; ++g) {
        Fixed value;
        if (!fixed_in(tendency->find(kGroupKeys[g]), Fixed::zero(), kMaxTendency, value) || value == Fixed::zero()) {
            return where + ": \"tendencia\" needs nina, nino, mujer and hombre above 0 and at most 100 (a custom, never a ban)";
        }
        activity.tendency[g] = value;
    }

    activity.slot_mask = slot_mask_of(record.find("franjas"));
    if (activity.slot_mask == 0) return where + ": \"franjas\" must list known slots, each once";
    const json::Value* evening = record.find("peso_velada");
    if (activity.allowed_in(kEvening)) {
        // 0: only by assignment (the night watch, ADR 0063 §16.1.1), never chosen freely.
        if (!fixed_in(evening, Fixed::zero(), kMaxWeight, activity.evening_weight)) {
            return where + ": an evening activity needs \"peso_velada\" between 0 and the maximum";
        }
    } else if (evening != nullptr) {
        return where + ": \"peso_velada\" only for evening activities";
    }

    const json::Value* variants = record.find("variantes");
    if (variants == nullptr || !variants->is_array() || variants->size() == 0) {
        return where + ": \"variantes\" must be a non-empty list";
    }
    bool near_home_variant = false;
    for (const json::Value& item : variants->items()) {
        ActivityVariant variant;
        const std::optional<std::uint8_t> place = index_of_place(data, item.find("lugar"));
        if (!place) return where + ": variant with an unknown \"lugar\"";
        variant.place = *place;
        if (!fixed_in(item.find("peso"), Fixed::zero(), kMaxWeight, variant.weight)) {
            return where + ": variant \"peso\" must be a number 0-1000";
        }
        const json::Value* task = item.find("tarea");
        const json::Value* months = item.find("meses");
        if (task != nullptr && months != nullptr) return where + ": a variant has \"tarea\" or \"meses\", not both";
        if (task != nullptr) {
            const SeasonalTask* seasonal = farming.find_task(text_of(task));
            if (seasonal == nullptr) return where + ": unknown calendar task " + text_of(task);
            variant.month_mask = seasonal->month_mask;
        } else if (months != nullptr) {
            if (!months->is_array() || months->size() == 0) return where + ": \"meses\" must be a non-empty list";
            std::uint16_t mask = 0;
            for (const json::Value& m : months->items()) {
                std::int64_t month = 0;
                if (!int_in(&m, 1, 12, month)) return where + ": months must be 1-12";
                const auto bit = static_cast<std::uint16_t>(1U << (month - 1));
                if ((mask & bit) != 0) return where + ": repeated month";
                mask = static_cast<std::uint16_t>(mask | bit);
            }
            variant.month_mask = mask;
        }
        const json::Value* condition = item.find("condicion");
        if (condition != nullptr) {
            const std::string c = text_of(condition);
            if (c == "castro_nuevo") {
                variant.condition = variant_condition::kNewSettlement;
            } else if (c == "obra_casa") {
                variant.condition = variant_condition::kHouseWork;
            } else if (c == "obra_reparacion") {
                variant.condition = variant_condition::kRepairWork;
            } else if (c == "obra") {
                variant.condition = variant_condition::kAnyWork;
            } else {
                return where + ": variant \"condicion\" must be castro_nuevo, obra_casa, obra_reparacion or obra";
            }
        }
        if (data.places[variant.place].near_home) near_home_variant = true;
        activity.variants.push_back(variant);
    }
    if (activity.allowed_in(kEvening) && !near_home_variant) {
        return where + ": an evening activity needs a variant near home";
    }

    const std::string noise = text_of(record.find("ruido"));
    if (noise == "no") {
        activity.noise = Noise::None;
    } else if (noise == "suave") {
        activity.noise = Noise::Soft;
    } else if (noise == "si") {
        activity.noise = Noise::Loud;
    } else {
        return where + ": \"ruido\" must be no, suave or si";
    }

    if (code == kRest) {
        // Rest is the fallback of every slot: always possible, for anyone, at home.
        const bool fallback = std::any_of(activity.variants.begin(), activity.variants.end(), [](const ActivityVariant& v) {
            return v.place == kHome && v.month_mask == 0x0FFF && v.weight > Fixed::zero();
        });
        if (activity.id != "descansar" || activity.effort != Effort::None || activity.min_age != 0 ||
            activity.slot_mask != 0x7 || !fallback) {
            return where + ": activity 0 must be \"descansar\": no effort, any age, every slot, at home all year";
        }
    }
    data.activities.push_back(std::move(activity));
    return {};
}

std::string parse_combination(const json::Value& record, const std::string& where, AgendaData& data) {
    ActivityCombination combination;
    const std::optional<std::uint8_t> primary = index_of_activity(data, record.find("principal"));
    const std::optional<std::uint8_t> secondary = index_of_activity(data, record.find("secundaria"));
    if (!primary || !secondary) return where + ": unknown \"principal\" or \"secundaria\"";
    if (*primary == *secondary || *secondary == kRest) return where + ": the secondary must be another activity, not rest";
    combination.primary = *primary;
    combination.secondary = *secondary;
    combination.slot_mask = slot_mask_of(record.find("franjas"));
    if (combination.slot_mask == 0 || (combination.slot_mask & ~data.activities[*primary].slot_mask) != 0) {
        return where + ": \"franjas\" must be slots of the primary activity";
    }
    if (!fixed_in(record.find("rendimiento"), Fixed::zero(), Fixed::one(), combination.yield) ||
        combination.yield == Fixed::zero()) {
        return where + ": \"rendimiento\" must be above 0 and at most 1";
    }
    data.combinations.push_back(combination);
    return {};
}

std::string parse_demand(const json::Value& record, const std::string& where, AgendaData& data) {
    AgendaDemand demand;
    demand.id = text_of(record.find("id"));
    demand.water = demand.id == "agua_y_lena";  // the water of each day (construccion.md §5.8, P1484)
    if (demand.id.empty()) return where + ": missing \"id\"";
    if (data.demands.size() >= kMaxDemands) return where + ": too many demands";
    for (const AgendaDemand& other : data.demands) {
        if (other.id == demand.id) return where + ": repeated demand";
    }
    const std::optional<std::uint8_t> activity = index_of_activity(data, record.find("actividad"));
    if (!activity || *activity == kRest) return where + ": unknown \"actividad\" (rest is not a task)";
    demand.activity = *activity;
    demand.slot_mask = slot_mask_of(record.find("franjas"));
    if (demand.slot_mask == 0 || (demand.slot_mask & ~data.activities[*activity].slot_mask) != 0) {
        return where + ": \"franjas\" must be slots of the activity";
    }
    const std::string scope = text_of(record.find("ambito"));
    std::int64_t count = 0;
    if (scope == "casa") {
        demand.scope = DemandScope::House;
        if (!int_in(record.find("por_casa"), 1, 10, count)) return where + ": \"por_casa\" must be 1-10";
        demand.per_house = static_cast<std::int32_t>(count);
        for (const auto& [key, field] : {std::pair{"hogar", &AgendaDemand::needs_hearth},
                                         std::pair{"brazos", &AgendaDemand::needs_arms}}) {
            const json::Value* flag = record.find(key);
            if (flag == nullptr) continue;
            const std::optional<bool> value = flag->as_bool();
            if (!value) return where + ": \"" + key + "\" must be true or false";
            demand.*field = *value;
        }
        const std::string condition = text_of(record.find("condicion"));
        if (condition == "con_ninos") {
            demand.only_with_children = true;
        } else if (condition != "siempre") {
            return where + ": \"condicion\" must be siempre or con_ninos";
        }
        const json::Value* turn = record.find("personas_por_turno");
        if (turn != nullptr) {
            if (!int_in(turn, 1, 100, count)) return where + ": \"personas_por_turno\" must be 1-100";
            demand.people_per_turn = static_cast<std::int32_t>(count);
        }
    } else if (scope == "castro") {
        demand.scope = DemandScope::Settlement;
        if (!int_in(record.find("casas_por_persona"), 1, 1000, count)) {
            return where + ": \"casas_por_persona\" must be 1-1000";
        }
        demand.houses_per_person = static_cast<std::int32_t>(count);
        if (record.find("personas_por_turno") != nullptr || record.find("hogar") != nullptr ||
            record.find("brazos") != nullptr) {
            return where + ": \"personas_por_turno\", \"hogar\" and \"brazos\" only for casa";
        }
    } else {
        return where + ": \"ambito\" must be casa or castro";
    }
    data.demands.push_back(demand);
    return {};
}

std::string parse_feast(const json::Value& record, const std::string& where, const FarmingData& farming,
                        AgendaData& data) {
    Feast feast;
    feast.id = text_of(record.find("id"));
    std::int64_t month = 0;
    std::int64_t day = 0;
    const json::Value* task = record.find("fin_de_tarea");
    if (task != nullptr) {
        // The last day of the last month of a calendar task.
        if (record.find("mes") != nullptr || record.find("dia") != nullptr) {
            return where + ": a feast has \"fin_de_tarea\" or \"mes\" and \"dia\", not both";
        }
        const SeasonalTask* seasonal = farming.find_task(text_of(task));
        if (seasonal == nullptr || (seasonal->month_mask & 0x0FFF) == 0) {
            return where + ": unknown calendar task " + text_of(task);
        }
        for (std::int64_t m = 1; m <= 12; ++m) {
            if (((static_cast<unsigned>(seasonal->month_mask) >> (m - 1)) & 1U) != 0) month = m;
        }
        day = kDaysInMonth[month - 1];
    } else {
        if (!int_in(record.find("mes"), 1, 12, month)) return where + ": \"mes\" must be 1-12";
        if (!int_in(record.find("dia"), 1, kDaysInMonth[month - 1], day)) return where + ": \"dia\" is not a day of that month";
    }
    feast.month = static_cast<std::int32_t>(month - 1);
    feast.day = static_cast<std::int32_t>(day);
    for (const Feast& other : data.feasts) {
        if (other.month == feast.month && other.day == feast.day) return where + ": two feasts on one day";
    }
    const std::optional<std::uint8_t> activity = index_of_activity(data, record.find("actividad"));
    const std::optional<std::uint8_t> place = index_of_place(data, record.find("lugar"));
    if (!activity || !place) return where + ": unknown \"actividad\" or \"lugar\"";
    if (!data.places[*place].near_home || data.activities[*activity].slot_mask != 0x7 ||
        data.activities[*activity].effort == Effort::Strength) {
        return where + ": a feast is held near home, with an activity of every slot and no strength";
    }
    feast.activity = *activity;
    feast.place = *place;
    const json::Value* slots = record.find("franjas");
    if (slots != nullptr) {
        if (!slots->is_object()) return where + ": \"franjas\" must map slot ids to an activity and a place";
        for (std::size_t s = 0; s < data.slots.size() && s < kSlots; ++s) {
            const json::Value* slot = slots->find(data.slots[s].id);
            if (slot == nullptr) continue;
            const std::optional<std::uint8_t> a = index_of_activity(data, slot->find("actividad"));
            const std::optional<std::uint8_t> l = index_of_place(data, slot->find("lugar"));
            if (!a || !l) return where + ": unknown \"actividad\" or \"lugar\" in \"franjas\"";
            if (!data.activities[*a].allowed_in(s) || data.activities[*a].effort == Effort::Strength) {
                return where + ": the activity of a feast slot must be allowed in that slot and need no strength";
            }
            feast.slot_mask = static_cast<std::uint8_t>(feast.slot_mask | (1U << s));
            feast.slot_activity[s] = *a;
            feast.slot_place[s] = *l;
        }
        std::size_t named = 0;
        for (std::size_t s = 0; s < data.slots.size() && s < kSlots; ++s) named += slots->find(data.slots[s].id) != nullptr;
        if (named != slots->members().size()) return where + ": \"franjas\" names an unknown slot";
    }
    const json::Value* kept = record.find("mantiene");
    if (kept != nullptr) {
        if (!kept->is_array()) return where + ": \"mantiene\" must be a list of demand ids";
        for (const json::Value& item : kept->items()) {
            const std::string id = text_of(&item);
            std::size_t d = data.demands.size();
            for (std::size_t i = 0; i < data.demands.size(); ++i) {
                if (data.demands[i].id == id) d = i;
            }
            if (d == data.demands.size()) return where + ": \"mantiene\" names an unknown demand";
            const std::uint32_t bit = 1U << d;
            if ((feast.kept_demands & bit) != 0) return where + ": repeated demand in \"mantiene\"";
            feast.kept_demands |= bit;
        }
    }
    data.feasts.push_back(std::move(feast));
    return {};
}

std::string parse_capacity(const json::Value& record, const std::string& where, AgendaData& data) {
    CapacityBand band;
    std::int64_t from = 0;
    if (!int_in(record.find("edad_desde"), 0, 120, from)) return where + ": \"edad_desde\" must be an integer 0-120";
    band.from_age = static_cast<std::int32_t>(from);
    const std::int32_t expected_min = data.capacity.empty() ? 0 : data.capacity.back().from_age + 1;
    if ((data.capacity.empty() && band.from_age != 0) || band.from_age < expected_min) {
        return where + ": capacity bands must start at age 0 and go up";
    }
    if (!fixed_in(record.find("fuerza"), Fixed::zero(), Fixed::from_int(2), band.strength) ||
        !fixed_in(record.find("destreza"), Fixed::zero(), Fixed::from_int(2), band.dexterity)) {
        return where + ": \"fuerza\" and \"destreza\" must be numbers 0-2";
    }
    data.capacity.push_back(band);
    return {};
}

std::string parse_parameter(const json::Value& record, const std::string& where, AgendaData& data,
                            bool (&seen)[std::size(kParameters)]) {
    const std::string id = text_of(record.find("id"));
    std::size_t slot = std::size(kParameters);
    for (std::size_t p = 0; p < std::size(kParameters); ++p) {
        if (kParameters[p].id == id) slot = p;
    }
    if (slot == std::size(kParameters)) return where + ": unknown parameter";
    if (seen[slot]) return where + ": repeated parameter";
    seen[slot] = true;
    const ParameterSlot& p = kParameters[slot];
    if (text_of(record.find("unidad")) != p.unit) return where + ": \"unidad\" must be " + std::string(p.unit);
    if (p.int_field != nullptr) {
        std::int64_t value = 0;
        if (!int_in(record.find("valor"), 0, 36500, value)) return where + ": \"valor\" must be an integer 0-36500";
        data.params.*(p.int_field) = static_cast<std::int32_t>(value);
    } else {
        Fixed value;
        if (!fixed_in(record.find("valor"), Fixed::zero(), Fixed::one(), value)) {
            return where + ": \"valor\" must be a share 0-1";
        }
        data.params.*(p.fixed_field) = value;
    }
    return {};
}

}  // namespace

Fixed AgendaData::capacity_for(std::int64_t age_years, Effort effort) const noexcept {
    if (effort == Effort::None) return Fixed::one();
    const CapacityBand* band = nullptr;
    for (const CapacityBand& b : capacity) {
        if (age_years >= b.from_age) band = &b;
    }
    if (band == nullptr) return Fixed::zero();
    return effort == Effort::Strength ? band->strength : band->dexterity;
}

const Activity* AgendaData::find_activity(std::string_view id) const noexcept {
    for (const Activity& a : activities) {
        if (a.id == id) return &a;
    }
    return nullptr;
}

const AgendaPlace* AgendaData::find_place(std::string_view id) const noexcept {
    for (const AgendaPlace& p : places) {
        if (p.id == id) return &p;
    }
    return nullptr;
}

AgendaLoadResult agenda_from_json(const json::Value& document, const FarmingData& farming) {
    if (text_of(document.find("esquema")) != "agenda") return fail("expected \"esquema\": \"agenda\"");
    const json::Value* records = document.find("registros");
    if (records == nullptr || !records->is_array()) return fail("missing \"registros\" array");

    // References go to slots, places and activities: read those first, then the rest.
    constexpr std::string_view kOrder[] = {"franja", "lugar", "actividad", "combinacion",
                                           "demanda", "fiesta", "capacidad", "parametro"};
    for (std::size_t i = 0; i < records->size(); ++i) {
        const std::string type = text_of(records->items()[i].find("tipo"));
        if (std::find(std::begin(kOrder), std::end(kOrder), type) == std::end(kOrder)) {
            return fail("registros[" + std::to_string(i) + "]: unknown \"tipo\" " + type);
        }
    }
    AgendaData data;
    bool seen[std::size(kParameters)] = {};
    for (const std::string_view type : kOrder) {
        for (std::size_t i = 0; i < records->size(); ++i) {
            const json::Value& record = records->items()[i];
            if (text_of(record.find("tipo")) != type) continue;
            const std::string where = "registros[" + std::to_string(i) + "] (" + text_of(record.find("id")) + ")";
            std::string error;
            if (type == "franja") {
                error = parse_slot(record, where, data);
            } else if (type == "lugar") {
                error = parse_place(record, where, data);
            } else if (type == "actividad") {
                error = parse_activity(record, where, farming, data);
            } else if (type == "combinacion") {
                error = parse_combination(record, where, data);
            } else if (type == "demanda") {
                error = parse_demand(record, where, data);
            } else if (type == "fiesta") {
                error = parse_feast(record, where, farming, data);
            } else if (type == "capacidad") {
                error = parse_capacity(record, where, data);
            } else {
                error = parse_parameter(record, where, data, seen);
            }
            if (!error.empty()) return fail(error);
        }
        if (type == "franja" && data.slots.size() != kSlots) return fail("needs the slots manana, tarde and velada");
        if (type == "lugar" && data.places.empty()) return fail("needs at least the place \"casa\"");
        if (type == "actividad" && data.activities.empty()) return fail("needs at least the activity \"descansar\"");
    }
    if (data.capacity.empty()) return fail("needs the capacity curve");
    for (std::size_t p = 0; p < std::size(kParameters); ++p) {
        if (!seen[p]) return fail("missing parameter \"" + std::string(kParameters[p].id) + "\"");
    }
    if (data.params.work_age >= data.params.adult_age) return fail("\"edad_trabajo\" must be below \"edad_adulta\"");
    if (data.params.fixed_task_exponent < 1 || data.params.fixed_task_exponent > 2) {
        return fail("\"exponente_tareas_fijas\" must be 1 or 2");
    }
    if (data.params.lying_in_alone_days > data.params.lying_in_days || data.params.lying_in_days > data.params.lying_in_two_days ||
        data.params.lying_in_two_days > data.params.postpartum_days) {
        return fail("needs \"dias_parida_sola\" <= \"dias_parida\" <= \"dias_parida_dos\" <= \"dias_puerperio\"");
    }

    AgendaLoadResult result;
    result.data = std::move(data);
    return result;
}

AgendaLoadResult load_agenda(const std::string& path, const FarmingData& farming) {
    const json::ParseResult parsed = json::parse_file(path);
    if (!parsed) {
        return fail(path + ":" + std::to_string(parsed.error.line) + ":" + std::to_string(parsed.error.column) +
                    ": " + parsed.error.message);
    }
    AgendaLoadResult result = agenda_from_json(*parsed.value, farming);
    if (!result) result.error = path + ": " + result.error;
    return result;
}

// ------------------------------------------------------------------ system

namespace {

// Stream ids: a fixed tag and a purpose, then the settlement or person and the
// day. Never renumber: it would change every agenda of every saved world.
constexpr std::uint64_t kAgendaStreamTag = 0x41474E44ULL << 32;  // "AGND"
constexpr std::uint64_t kPurposeDemand = 1;                       // fixed tasks of a settlement
constexpr std::uint64_t kPurposePerson = 2;                       // free choices of a person
constexpr std::uint64_t kPurposeBuildNorm = 3;                    // the norm 100 moves a slot (ADR 0043)
constexpr std::uint64_t kPurposeRain = 4;                         // a slot postponed by the rain (ADR 0049)
constexpr std::uint64_t kPurposeTalk = 5;                         // the answers to the led person (ADR 0050)
constexpr std::uint64_t kPurposeZone = 6;                         // who a zone takes (ADR 0055)
constexpr std::uint64_t kPurposeMinding = 7;                      // who minds a small child (P505)
constexpr std::uint64_t kPurposeWood = 8;                         // who goes for wood when the woodpile is short (P510)
constexpr std::uint64_t kPurposeDanger = 9;                       // a slot «En peligro» at home (ADR 0063 §16.1.4)
constexpr std::uint64_t kPurposeMountain = 10;                    // who clears a field or opens a path (ADR 0075)
constexpr std::uint64_t kPurposeBurn = 11;                        // the crew of a burn (M1b)
constexpr std::uint64_t kPurposeBurnHelp = 12;                    // other houses helping a field's burn (P998)

std::uint64_t stream_key(std::uint64_t purpose, std::uint64_t a, std::uint64_t b) {
    return hash_mix(hash_mix(hash_mix(kHashSeed, kAgendaStreamTag | purpose), a), b);
}

// Index of a weighted draw, or weights.size() when every weight is zero.
std::size_t pick_weighted(const std::vector<Fixed>& weights, Rng& rng) {
    Fixed total;
    for (const Fixed w : weights) total += w;
    if (total <= Fixed::zero()) return weights.size();
    const Fixed r = rng.uniform_fixed() * total;
    Fixed acc;
    for (std::size_t i = 0; i < weights.size(); ++i) {
        acc += weights[i];
        if (weights[i] > Fixed::zero() && r < acc) return i;
    }
    // Rounding: the last positive weight.
    for (std::size_t i = weights.size(); i > 0; --i) {
        if (weights[i - 1] > Fixed::zero()) return i - 1;
    }
    return weights.size();
}

struct Facts {
    std::int64_t age = 0;
    AgeGroup group = AgeGroup::Woman;
    bool planned = false;         // living, with a home
    bool near_home_only = false;  // late pregnancy, postpartum or a baby under the nursing age
    bool no_strength = false;     // late pregnancy, postpartum or wounded (P1287: no grinding)
    bool lying_in = false;        // dias_parida after a birth: at home all day, no work (P1287)
    std::size_t family = 0;       // index into the families of the day
    Fixed strength;               // capacity for the age
    Fixed dexterity;
};

struct Family {
    SettlementId home = kNoSettlement;
    std::vector<PersonId> members;  // id order
    bool small_children = false;    // some member under the working age
    bool hearth = false;            // a woman or girl of edad_lleva_el_hogar keeps the hearth
    bool arms = false;              // someone of working age strong enough for fixed tasks
    std::size_t host = SIZE_MAX;    // family that helps (P83), if this one lacks hearth or arms
    std::int64_t guests_hearth = 0; // members of families eating at this hearth
    std::int64_t guests_arms = 0;   // members of families this one fetches water for
};

// Children of everyone who ever lived (compressed rows, any order), for
// finding kin by walking down from someone's ancestors (ADR 0041): two people
// linked within Ancestry::kMaxDepth generations share an ancestor X, and the
// second one is a descendant of X. Walking down from the first person's
// ancestors only meets their kin, instead of scanning the whole population.
class Descendants {
public:
    explicit Descendants(std::span<const Person> all) : begin_(all.size() + 2, 0) {
        for (const Person& c : all) {
            if (c.mother != kNobody) ++begin_[c.mother + 1];
            if (c.father != kNobody) ++begin_[c.father + 1];
        }
        for (std::size_t i = 1; i < begin_.size(); ++i) begin_[i] += begin_[i - 1];
        list_.resize(begin_.back());
        std::vector<std::uint32_t> fill(begin_.begin(), begin_.end() - 1);
        for (const Person& c : all) {
            if (c.mother != kNobody) list_[fill[c.mother]++] = c.id;
            if (c.father != kNobody) list_[fill[c.father]++] = c.id;
        }
    }
    // Everyone who may be linked to the person of `mine` with up_a + up_b <=
    // max_total (Ancestry::kMaxDepth at most on each side): the ancestors X
    // of `mine` and their descendants down to max_total - generation(X)
    // generations. Ascending ids, no repeats, dead people included.
    void kin_of(const Ancestry& mine, int max_total, std::vector<PersonId>& out) {
        out.clear();
        for (const Ancestry::Entry& e : mine) {
            const int down = std::min(Ancestry::kMaxDepth, max_total - static_cast<int>(e.generation));
            if (down < 0) continue;
            frontier_.assign(1, e.id);
            out.push_back(e.id);
            for (int g = 0; g < down && !frontier_.empty(); ++g) {
                next_.clear();
                for (const PersonId f : frontier_) {
                    next_.insert(next_.end(), list_.begin() + begin_[f], list_.begin() + begin_[f + 1]);
                }
                out.insert(out.end(), next_.begin(), next_.end());
                frontier_.swap(next_);
            }
        }
        std::sort(out.begin(), out.end());
        out.erase(std::unique(out.begin(), out.end()), out.end());
    }

private:
    std::vector<std::uint32_t> begin_;
    std::vector<PersonId> list_;
    std::vector<PersonId> frontier_;
    std::vector<PersonId> next_;
};

}  // namespace

std::vector<PersonId> provisional_households(const World& world, const AgendaParams& params,
                                             const DemographySystem* demography, std::int64_t today) {
    const People& people = world.people();
    const std::span<const Person> all = people.all();
    struct HouseFacts {
        bool planned = false;  // living, with a home
        std::int64_t age = 0;
    };
    std::vector<HouseFacts> facts(all.size() + 1);
    for (const PersonId id : people.living()) {
        const Person& p = all[id - 1];
        if (p.home == kNoSettlement) continue;
        facts[id].planned = true;
        facts[id].age = People::age_years(p, today);
    }
    const auto same_home_alive = [&](PersonId other, SettlementId home) {
        return other != kNobody && facts[other].planned && all[other - 1].home == home;
    };
    // Living children of each person, in id order (compressed rows: one pass,
    // instead of People::children_of, which scans everyone who ever lived).
    std::vector<std::uint32_t> child_begin(all.size() + 2, 0);
    for (const PersonId id : people.living()) {
        const Person& c = all[id - 1];
        if (c.mother != kNobody) ++child_begin[c.mother + 1];
        if (c.father != kNobody) ++child_begin[c.father + 1];
    }
    for (std::size_t i = 1; i < child_begin.size(); ++i) child_begin[i] += child_begin[i - 1];
    std::vector<PersonId> child_list(child_begin.back());
    {
        std::vector<std::uint32_t> fill(child_begin.begin(), child_begin.end() - 1);
        for (const PersonId id : people.living()) {
            const Person& c = all[id - 1];
            if (c.mother != kNobody) child_list[fill[c.mother]++] = id;
            if (c.father != kNobody) child_list[fill[c.father]++] = id;
        }
    }
    const auto living_children = [&](PersonId id) {
        return std::span<const PersonId>(child_list.data() + child_begin[id], child_begin[id + 1] - child_begin[id]);
    };
    // Base family of each person: the couple (keyed by the woman), or, never in
    // a union, the family of a parent living here (parents have lower ids).
    std::vector<PersonId> key_of(all.size() + 1, kNobody);
    for (const PersonId id : people.living()) {
        if (!facts[id].planned) continue;
        const Person& p = all[id - 1];
        PersonId key = id;
        const PersonId partner = demography != nullptr ? demography->partner_of(id) : kNobody;
        if (same_home_alive(partner, p.home)) {
            key = p.sex == Sex::Female ? id : partner;
        } else if (demography == nullptr || demography->partners_of(id).empty()) {
            if (same_home_alive(p.mother, p.home)) {
                key = key_of[p.mother];
            } else if (same_home_alive(p.father, p.home)) {
                key = key_of[p.father];
            }
        }
        key_of[id] = key;
    }
    // Families that share a house (ADR 0012 §2): merged with a union-find over
    // the keys, always joining two different roots, so no cycles.
    std::vector<PersonId> root(all.size() + 1, kNobody);
    for (PersonId id = 1; id < root.size(); ++id) root[id] = id;
    const auto find = [&](PersonId id) {
        while (root[id] != id) {
            root[id] = root[root[id]];
            id = root[id];
        }
        return id;
    };
    const auto join = [&](PersonId from, PersonId into) {
        const PersonId a = find(from);
        const PersonId b = find(into);
        if (a != b) root[a] = b;
    };
    // A couple without children of their own here starts in the house of his
    // parents, or else of hers.
    for (const PersonId id : people.living()) {
        const Person& woman = all[id - 1];
        if (!facts[id].planned || woman.sex != Sex::Female || key_of[id] != id || demography == nullptr) continue;
        const PersonId man = demography->partner_of(id);
        if (!same_home_alive(man, woman.home)) continue;
        bool children = false;
        for (const PersonId parent : {id, man}) {
            for (const PersonId child : living_children(parent)) children = children || same_home_alive(child, woman.home);
        }
        if (children) continue;
        const Person& him = all[man - 1];
        for (const PersonId parent : {him.mother, him.father, woman.mother, woman.father}) {
            if (same_home_alive(parent, woman.home)) {
                join(id, key_of[parent]);
                break;
            }
        }
    }
    // An elder without a living partner here, or a couple where both are
    // elders (carried by the woman, the key), lives with their eldest adult
    // child here (of either of the couple).
    for (const PersonId id : people.living()) {
        const Person& elder = all[id - 1];
        if (!facts[id].planned || facts[id].age < params.elder_with_children_age || key_of[id] != id) continue;
        const PersonId partner = demography != nullptr ? demography->partner_of(id) : kNobody;
        const bool couple = same_home_alive(partner, elder.home);
        if (couple && facts[partner].age < params.elder_with_children_age) continue;
        PersonId eldest = kNobody;
        for (const PersonId parent : {id, couple ? partner : kNobody}) {
            if (parent == kNobody) continue;
            for (const PersonId child : living_children(parent)) {
                if (same_home_alive(child, elder.home) && facts[child].age >= params.adult_age &&
                    (eldest == kNobody || child < eldest)) {
                    eldest = child;
                }
            }
        }
        if (eldest != kNobody) join(id, key_of[eldest]);
    }
    // Someone never in a union, with no parent here, lives with their eldest
    // brother or sister of this settlement.
    for (const PersonId id : people.living()) {
        const Person& p = all[id - 1];
        if (!facts[id].planned || key_of[id] != id || (p.mother == kNobody && p.father == kNobody)) continue;
        if (demography != nullptr && !demography->partners_of(id).empty()) continue;
        // Eldest first: the lowest id among the children of either parent.
        PersonId eldest = kNobody;
        for (const PersonId parent : {p.mother, p.father}) {
            if (parent == kNobody) continue;
            for (const PersonId other : living_children(parent)) {
                if (other != id && same_home_alive(other, p.home) && find(key_of[other]) != find(id) &&
                    (eldest == kNobody || other < eldest)) {
                    eldest = other;
                }
            }
        }
        if (eldest != kNobody) join(id, key_of[eldest]);
    }
    // An orphan child in a family without any adult (alone, or only with
    // brothers and sisters under age) lives, with them, with the nearest adult relative here (fewest generations to the common
    // ancestor, then the most even link, then the lowest id), or else with the
    // family with the most adults of the settlement.
    {
        std::vector<std::uint32_t> members(all.size() + 1, 0);
        std::vector<std::uint32_t> adults(all.size() + 1, 0);
        for (const PersonId id : people.living()) {
            if (!facts[id].planned) continue;
            const PersonId r = find(key_of[id]);
            ++members[r];
            if (facts[id].age >= params.adult_age) ++adults[r];
        }
        // Ancestries of the adults, built at most once a day and only if an
        // orphan needs them.
        std::vector<std::optional<Ancestry>> ancestry;
        // Kin of an orphan (Descendants, ADR 0041), set up only if one needs it.
        std::optional<Descendants> descendants;
        std::vector<PersonId> kin;
        // Root of the family with the most adults of each settlement, by
        // settlement id (kNobody: none), built only if an orphan needs it.
        std::optional<std::vector<PersonId>> family_with_most_adults;
        // The nearest adult relative of `id` here among `candidates` (ascending ids).
        const auto nearest = [&](PersonId id, const Ancestry& mine, std::span<const PersonId> candidates) {
            const SettlementId home = all[id - 1].home;
            PersonId best = kNobody;
            int best_total = 0;
            int best_farther = 0;
            for (const PersonId other : candidates) {
                if (other == id || !same_home_alive(other, home) || facts[other].age < params.adult_age) continue;
                if (ancestry.empty()) ancestry.resize(all.size() + 1);
                if (!ancestry[other]) ancestry[other].emplace(people, other, Ancestry::kMaxDepth);
                const std::optional<Kinship> link = kinship(mine, *ancestry[other]);
                if (!link) continue;
                const int total = link->up_a + link->up_b;
                const int farther = link->farther();
                if (best == kNobody || total < best_total || (total == best_total && farther < best_farther)) {
                    best = other;
                    best_total = total;
                    best_farther = farther;
                }
            }
            return best;
        };
        for (const PersonId id : people.living()) {
            const Person& p = all[id - 1];
            if (!facts[id].planned || facts[id].age >= params.adult_age || key_of[id] != id) continue;
            // Alone, or with brothers and sisters who are children too (K11:
            // two orphan siblings were a house without any adult).
            if (adults[find(id)] != 0) continue;
            const Ancestry mine(people, id, Ancestry::kMaxDepth);
            PersonId best = kNobody;
            // Without known parents there is no kinship to look for.
            if (mine.size() > 1) {
                if (!descendants) descendants.emplace(all);
                descendants->kin_of(mine, 2 * Ancestry::kMaxDepth, kin);
                best = nearest(id, mine, kin);
                // Debug builds check the shortcut against every living person.
                assert(best == nearest(id, mine, people.living()));
            }
            PersonId target = kNobody;
            if (best != kNobody) {
                target = find(key_of[best]);
            } else {
                // The family with the most adults here; on a tie, the lowest
                // root. Only orphans (with no adults) join families during this
                // loop, so the roots with adults and their counts do not change:
                // the choice of each settlement is made once (ADR 0041).
                if (!family_with_most_adults) {
                    family_with_most_adults.emplace();
                    std::vector<PersonId>& by_home = *family_with_most_adults;
                    for (const PersonId other : people.living()) {
                        if (!facts[other].planned) continue;
                        const SettlementId home = all[other - 1].home;
                        if (home >= by_home.size()) by_home.resize(home + 1, kNobody);
                        const PersonId r = find(key_of[other]);
                        const PersonId current = by_home[home];
                        if (adults[r] > 0 && (current == kNobody || adults[r] > adults[current] ||
                                              (adults[r] == adults[current] && r < current))) {
                            by_home[home] = r;
                        }
                    }
                }
                const std::vector<PersonId>& by_home = *family_with_most_adults;
                target = p.home < by_home.size() ? by_home[p.home] : kNobody;
#ifndef NDEBUG
                // Debug builds check it against the scan of every living person.
                std::uint32_t most = 0;
                for (const PersonId other : people.living()) {
                    if (other == id || !same_home_alive(other, p.home)) continue;
                    const PersonId r = find(key_of[other]);
                    if (adults[r] > most || (adults[r] == most && most > 0 && best != kNobody && r < find(key_of[best]))) {
                        most = adults[r];
                        best = other;
                    }
                }
                assert(target == (best == kNobody ? kNobody : find(key_of[best])));
#endif
            }
            if (target == kNobody) continue;
            join(id, target);
            members[target] += 1;
        }
    }
    // ADR 0091: a guest (someone who came asking to stay, while they wait, or
    // a person alone, a mother with her children or an orphan given a place)
    // lives in the house of their host until they pair with someone here.
    if (demography != nullptr && demography->arrivals() != nullptr) {
        const std::span<const std::pair<PersonId, PersonId>> lodgers = demography->arrivals()->lodgers();
        const auto lodger = [&](PersonId id) {
            return std::any_of(lodgers.begin(), lodgers.end(), [&](const auto& l) { return l.first == id; });
        };
        for (const auto& [guest, host] : lodgers) {
            if (guest < 1 || host < 1 || guest > all.size() || host > all.size() || !facts[guest].planned ||
                !facts[host].planned || all[guest - 1].home != all[host - 1].home) {
                continue;
            }
            const PersonId partner = demography->partner_of(guest);
            if (same_home_alive(partner, all[guest - 1].home) && !lodger(partner)) continue;
            join(key_of[guest], key_of[host]);
        }
    }
    // Each household is named by its lowest member: the first one met in id order.
    std::vector<PersonId> household(all.size(), kNobody);
    std::vector<PersonId> name_of_root(all.size() + 1, kNobody);
    for (const PersonId id : people.living()) {
        if (!facts[id].planned) continue;
        const PersonId r = find(key_of[id]);
        if (name_of_root[r] == kNobody) name_of_root[r] = id;
        household[id - 1] = name_of_root[r];
    }
    return household;
}

AgendaSystem::AgendaSystem(AgendaData data, const DemographySystem* demography)
    : data_(std::move(data)), demography_(demography) {
    const Activity* herd = data_.find_activity("pastorear");
    if (herd != nullptr) herd_activity_ = static_cast<std::uint8_t>(herd - data_.activities.data());
    const Activity* care = data_.find_activity("cuidar");
    if (care != nullptr) care_activity_ = static_cast<std::uint8_t>(care - data_.activities.data());
    const Activity* watch = data_.find_activity("vigilar_noche");
    if (watch != nullptr) watch_activity_ = static_cast<std::uint8_t>(watch - data_.activities.data());
    const Activity* chase = data_.find_activity("perseguir");
    if (chase != nullptr) chase_activity_ = static_cast<std::uint8_t>(chase - data_.activities.data());
    const Activity* explore = data_.find_activity("explorar");
    if (explore != nullptr) explore_activity_ = static_cast<std::uint8_t>(explore - data_.activities.data());
    const Activity* clear = data_.find_activity("rozar");
    if (clear != nullptr) clear_activity_ = static_cast<std::uint8_t>(clear - data_.activities.data());
    const Activity* burn = data_.find_activity("quemar");
    if (burn != nullptr) burn_activity_ = static_cast<std::uint8_t>(burn - data_.activities.data());
    const Activity* mourn = data_.find_activity("duelo");
    if (mourn != nullptr) mourn_activity_ = static_cast<std::uint8_t>(mourn - data_.activities.data());
    const Activity* gather = data_.find_activity("reunirse");
    if (gather != nullptr) gather_activity_ = static_cast<std::uint8_t>(gather - data_.activities.data());
    const Activity* reap = data_.find_activity("segar_trillar");
    if (reap != nullptr) reap_activity_ = static_cast<std::uint8_t>(reap - data_.activities.data());
    const AgendaPlace* croa = data_.find_place("croa");
    if (croa != nullptr) croa_place_ = static_cast<std::uint8_t>(croa - data_.places.data());
    const AgendaPlace* out = data_.find_place("fuera");
    if (out != nullptr) out_place_ = static_cast<std::uint8_t>(out - data_.places.data());
}

void AgendaSystem::set_enabled(bool enabled) {
    enabled_ = enabled;
    if (!enabled_) {
        plans_.clear();
        household_.clear();
        host_.clear();
        mourners_.clear();
        mourning_houses_.clear();
        wake_.clear();
        birth_visit_.clear();
        plea_meet_.clear();
    plea_along_.clear();
        plea_along_.clear();
        households_loaded_ = false;
        planned_day_ = -1;
    }
}

namespace {
// P1637: the days in bed after a birth by the other adult women of her house.
std::int32_t lying_in_for(const AgendaParams& params, std::int32_t others) {
    return others <= 0 ? params.lying_in_alone_days : others == 1 ? params.lying_in_days : params.lying_in_two_days;
}
}  // namespace

void AgendaSystem::plan_today(const World& world) {
    const People& people = world.people();
    const std::span<const Person> all = people.all();
    const std::int64_t today = world.days_elapsed();
    const std::int32_t day_of_year = world.date().day_of_year;
    const std::int32_t month = month_of(day_of_year);
    const std::int32_t mday = day_of_month(day_of_year);
    const AgendaParams& params = data_.params;

    // The deaths since the last plan, each with the house it had in that plan
    // (P856): before the houses of today replace those of yesterday.
    dead_houses_.clear();
    if (planned_day_ >= 0 && planned_day_ <= today && !household_.empty()) {
        for (const Event& e : world.events().between(planned_day_, today)) {
            if (e.kind == event_kind::kDeath && e.subject != kNobody && e.subject <= household_.size() && household_[e.subject - 1] != kNobody) {
                dead_houses_.emplace_back(static_cast<PersonId>(e.subject), household_[e.subject - 1]);
            }
        }
    }
    capture_deaths(world, today);
    households_loaded_ = false;
    plans_.assign(all.size(), DayPlan{});
    household_.assign(all.size(), kNobody);
    host_.assign(all.size(), kNobody);
    near_home_.assign(all.size(), 0);
    moved_.assign(all.size(), {kNone, kNone, kNone});
    rain_moved_.assign(all.size(), {kNone, kNone, kNone});
    carer_.assign(all.size(), kNobody);
    attendant_.assign(all.size(), kNobody);
    attending_.assign(all.size(), kNobody);
    minder_.assign(all.size(), {kNobody, kNobody, kNobody});
    free_.assign(all.size(), 0);
    const bool with_zones = zones_ != nullptr && !zones_->zones().empty();
    if (with_zones) {
        zone_tag_.assign(all.size(), {0, 0});
        zone_day_.assign(zones_->zones().size(), {ZoneSlotDay{}, ZoneSlotDay{}});
    } else {
        zone_tag_.clear();
        zone_day_.clear();
    }
    expected_.clear();
    pending_events_.clear();
    wake_.clear();
    birth_visit_.clear();
    plea_meet_.clear();
    plea_along_.clear();
    planned_day_ = today;

    // ---- who is who today
    std::vector<Facts> facts(all.size() + 1);
    for (const PersonId id : people.living()) {
        const Person& p = all[id - 1];
        if (p.home == kNoSettlement) continue;
        Facts& f = facts[id];
        f.planned = true;
        f.age = People::age_years(p, today);
        const bool adult = f.age >= params.adult_age;
        f.group = p.sex == Sex::Female ? (adult ? AgeGroup::Woman : AgeGroup::Girl)
                                       : (adult ? AgeGroup::Man : AgeGroup::Boy);
        f.strength = data_.capacity_for(f.age, Effort::Strength);
        f.dexterity = data_.capacity_for(f.age, Effort::Dexterity);
        if (demography_ != nullptr && p.sex == Sex::Female) {
            const std::int64_t due = demography_->days_to_birth(id, today);
            if (due >= 0 && due <= params.late_pregnancy_days) {
                f.near_home_only = true;
                f.no_strength = true;
            }
        }
        // P1287 (calidad 0082 §14): grinding is strength work, and nobody wounded does it
        // (yesterday's wounds of the needs, as the rest of the day reads them).
        if (needs_ != nullptr && needs_->enabled_for(p.home) && needs_->wounded(id)) f.no_strength = true;
    }
    for (const PersonId id : people.living()) {
        const Person& child = all[id - 1];
        const std::int64_t days_old = today - child.birth_day;
        if (child.mother == kNobody || days_old >= params.nursing_days) continue;
        Facts& mother = facts[child.mother];
        if (!mother.planned || all[child.mother - 1].home != child.home) continue;
        mother.near_home_only = true;
        if (days_old < params.postpartum_days) mother.no_strength = true;
        // lying_in: below, once the houses of today are known (P1637).
    }

    // ---- families (provisional households; see agenda.hpp)
    const std::vector<PersonId> house_of = provisional_households(world, params, demography_, today);
    const auto same_home_alive = [&](PersonId other, SettlementId home) {
        return other != kNobody && facts[other].planned && all[other - 1].home == home;
    };
    std::vector<Family> families;
    std::vector<std::size_t> family_of_house(all.size() + 1, SIZE_MAX);
    for (const PersonId id : people.living()) {
        if (!facts[id].planned) continue;
        const PersonId h = house_of[id - 1];
        if (family_of_house[h] == SIZE_MAX) {
            family_of_house[h] = families.size();
            families.push_back(Family{all[id - 1].home, {}, false});
        }
        Family& family = families[family_of_house[h]];
        family.members.push_back(id);
        if (facts[id].age < params.work_age) family.small_children = true;
        facts[id].family = family_of_house[h];
    }

    // ---- support between houses (P83): a family without someone to keep the
    // hearth, or without arms for water and firewood, is helped by another
    // family of the settlement that has both: the one of the nearest kinswoman
    // (adult, kinship within parentesco_maximo_hogar generations in total,
    // looked at from every member of working age), or else the one with the
    // fewest mouths. Recomputed every day; no state.
    for (Family& family : families) {
        for (const PersonId id : family.members) {
            if (all[id - 1].sex == Sex::Female && facts[id].age >= params.hearth_age) family.hearth = true;
            if (facts[id].age >= params.work_age && facts[id].strength >= params.min_fixed_capacity) family.arms = true;
        }
    }
    {
        // Built at most once per person and day, and only if a family needs help.
        std::vector<std::optional<Ancestry>> ancestry;
        const auto ancestry_of = [&](PersonId id) -> const Ancestry& {
            if (ancestry.empty()) ancestry.resize(all.size() + 1);
            if (!ancestry[id]) ancestry[id].emplace(people, id, Ancestry::kMaxDepth);
            return *ancestry[id];
        };
        const auto supports = [](const Family& f) { return f.hearth && f.arms; };
        // Adult women of families that can help, gathered once.
        std::vector<PersonId> helpers;
        std::vector<bool> is_helper(all.size() + 1, false);
        for (const PersonId woman : people.living()) {
            const Facts& f = facts[woman];
            if (f.planned && all[woman - 1].sex == Sex::Female && f.age >= params.adult_age && supports(families[f.family])) {
                helpers.push_back(woman);
                is_helper[woman] = true;
            }
        }
        std::optional<Descendants> descendants;
        std::vector<PersonId> kin;
        // Supporting families by (settlement, mouths, index), built only if a
        // family without kin needs one.
        std::optional<std::set<std::tuple<SettlementId, std::int64_t, std::size_t>>> by_mouths;
        for (std::size_t g = 0; g < families.size(); ++g) {
            Family& family = families[g];
            if (family.hearth && family.arms) continue;
            std::size_t best = SIZE_MAX;
            int best_total = 0;
            int best_farther = 0;
            PersonId best_woman = kNobody;
            // The nearest kinswoman of any member of working age: walking down
            // from their ancestors (ADR 0041) gives the same choice as looking
            // at every helper, whose order does not matter (ties go to the
            // lowest id).
            const auto consider = [&](PersonId member, PersonId woman, std::size_t& best_family, int& best_t,
                                      int& best_f, PersonId& best_w) {
                const Facts& f = facts[woman];
                if (f.family == g || all[woman - 1].home != family.home) return;
                const std::optional<Kinship> link = kinship(ancestry_of(member), ancestry_of(woman));
                if (!link) return;
                const int total = link->up_a + link->up_b;
                const int farther = link->farther();
                if (total > params.max_host_kinship) return;
                if (best_family == SIZE_MAX || total < best_t || (total == best_t && farther < best_f) ||
                    (total == best_t && farther == best_f && woman < best_w)) {
                    best_family = f.family;
                    best_t = total;
                    best_f = farther;
                    best_w = woman;
                }
            };
            for (const PersonId member : family.members) {
                if (facts[member].age < params.work_age) continue;
                if (!descendants) descendants.emplace(all);
                descendants->kin_of(ancestry_of(member), params.max_host_kinship, kin);
                for (const PersonId woman : kin) {
                    if (woman < is_helper.size() && is_helper[woman]) {
                        consider(member, woman, best, best_total, best_farther, best_woman);
                    }
                }
            }
#ifndef NDEBUG
            {
                // Debug builds check the shortcut against every helper.
                std::size_t check = SIZE_MAX;
                int check_total = 0;
                int check_farther = 0;
                PersonId check_woman = kNobody;
                for (const PersonId member : family.members) {
                    if (facts[member].age < params.work_age) continue;
                    for (const PersonId woman : helpers) {
                        consider(member, woman, check, check_total, check_farther, check_woman);
                    }
                }
                assert(check == best && check_woman == best_woman);
            }
#endif
            const auto mouths_of = [](const Family& f) {
                return static_cast<std::int64_t>(f.members.size()) + std::max(f.guests_hearth, f.guests_arms);
            };
            if (best == SIZE_MAX) {
                // No kin: the supporting family with the fewest mouths (members
                // and guests so far); on a tie, the first one. Kept ordered by
                // settlement (ADR 0041) instead of looking at every family for
                // every family in need.
                if (!by_mouths) {
                    by_mouths.emplace();
                    for (std::size_t o = 0; o < families.size(); ++o) {
                        if (supports(families[o])) by_mouths->emplace(families[o].home, mouths_of(families[o]), o);
                    }
                }
                const auto it = by_mouths->lower_bound({family.home, std::numeric_limits<std::int64_t>::min(), 0});
                if (it != by_mouths->end() && std::get<0>(*it) == family.home) best = std::get<2>(*it);
#ifndef NDEBUG
                {
                    // Debug builds check it against every family.
                    std::size_t check = SIZE_MAX;
                    std::int64_t least = 0;
                    for (std::size_t o = 0; o < families.size(); ++o) {
                        const Family& other = families[o];
                        if (o == g || other.home != family.home || !supports(other)) continue;
                        if (check == SIZE_MAX || mouths_of(other) < least) {
                            check = o;
                            least = mouths_of(other);
                        }
                    }
                    assert(check == best);
                }
#endif
            }
            if (best == SIZE_MAX) continue;
            family.host = best;
            Family& host = families[best];
            if (by_mouths) by_mouths->erase({host.home, mouths_of(host), best});
            const auto size = static_cast<std::int64_t>(family.members.size());
            if (!family.hearth) host.guests_hearth += size;
            if (!family.arms) host.guests_arms += size;
            if (by_mouths) by_mouths->emplace(host.home, mouths_of(host), best);
        }
    }

    for (const Family& family : families) {
        const PersonId host = family.host != SIZE_MAX ? families[family.host].members.front() : kNobody;
        for (const PersonId id : family.members) {
            household_[id - 1] = family.members.front();
            host_[id - 1] = host;
        }
    }
    // P1286, P1287, P1637: the mother lies in for dias_parida_sola, dias_parida or
    // dias_parida_dos days by the other adult women of her house today (the
    // same count as lying_in_days_of; only mothers of a baby that young count).
    {
        const std::int32_t longest = std::max({params.lying_in_alone_days, params.lying_in_days, params.lying_in_two_days});
        std::vector<PersonId> recent;
        for (const PersonId id : people.living()) {
            const Person& child = all[id - 1];
            if (child.mother == kNobody || today - child.birth_day >= longest) continue;
            if (!facts[child.mother].planned || all[child.mother - 1].home != child.home) continue;
            recent.push_back(id);
        }
        if (!recent.empty()) {
            // One pass for the adult women of each house (ADR 0029: nothing per mother over everyone).
            std::vector<std::int32_t> women(all.size() + 1, 0);
            for (const PersonId id : people.living()) {
                if (facts[id].planned && all[id - 1].sex == Sex::Female && facts[id].age >= params.adult_age) ++women[household_[id - 1]];
            }
            for (const PersonId id : recent) {
                const Person& child = all[id - 1];
                const PersonId mother = child.mother;
                const std::int32_t others = women[household_[mother - 1]] - (facts[mother].age >= params.adult_age ? 1 : 0);
                if (today - child.birth_day < lying_in_for(params, others)) facts[mother].lying_in = true;
            }
        }
    }

    for (const PersonId id : people.living()) {
        if (facts[id].near_home_only) near_home_[id - 1] = 1;
    }
    // The houses in mourning today (P854), and the first day of each in the
    // register (kMourning, after the plan).
    rebuild_mourning_houses(world);
    const SettlementId mourning_castro = assembly_ != nullptr ? assembly_->player_settlement() : kNoSettlement;
    for (const MourningHouse& mh : mourning_houses_) {
        if (mh.first != today || facts[mh.house].family >= families.size()) continue;
        const std::vector<PersonId>& members = families[facts[mh.house].family].members;
        PersonId head = assembly_ != nullptr ? assembly_->head_of(world, members, today) : kNobody;
        if (head == kNobody) {
            for (const Mourner& m : mourners_) {
                if (m.first <= today && today <= m.last && household_[m.person - 1] == mh.house) {
                    head = m.person;
                    break;
                }
            }
        }
        pending_events_.push_back(PendingEvent{event_kind::kMourning, mh.dead, head, mh.last});
    }
    // What the construction saw at the start of the day (P318; ADR 0043).
    build_view_.clear();
    if (construction_ != nullptr) construction_->plan_view(world, today, household_, build_view_);
    const auto view = [&](PersonId id) -> const BuildPlanView* {
        if (id > build_view_.size()) return nullptr;
        const BuildPlanView& v = build_view_[id - 1];
        return (v.flags & build_code::kViewActive) != 0 ? &v : nullptr;
    };

    // ---- helpers
    // Settlements founded less than dias_castro_nuevo days ago.
    std::vector<std::uint8_t> is_new(world.settlements().size() + 1, 0);
    for (const Settlement& settlement : world.settlements().all()) {
        if (today - settlement.founded_day < params.new_settlement_days) is_new[settlement.id] = 1;
    }
    const auto workable = [&](PersonId id, const Activity& activity, const ActivityVariant& variant) {
        const Facts& f = facts[id];
        if (!f.planned || f.age < params.work_age || f.age < activity.min_age) return false;
        if (f.no_strength && activity.effort == Effort::Strength) return false;
        if (f.near_home_only && !data_.places[variant.place].near_home) return false;
        if (variant.condition != variant_condition::kNone) {
            const BuildPlanView* v = variant.condition == variant_condition::kNewSettlement ? nullptr : view(id);
            if (v == nullptr) {
                if (variant.condition <= variant_condition::kHouseWork && is_new[all[id - 1].home] == 0) return false;
            } else {
                const std::uint8_t need = variant.condition == variant_condition::kHouseWork    ? build_code::kViewHouseWork
                                          : variant.condition == variant_condition::kRepairWork ? build_code::kViewRepair
                                                                                                 : build_code::kViewAnyWork;
                if ((v->flags & need) == 0) return false;
                if (f.near_home_only && (v->flags & build_code::kViewNearHome) == 0) return false;
            }
        }
        return variant.active_in(month);
    };
    const auto capacity = [&](PersonId id, const Activity& activity) {
        switch (activity.effort) {
            case Effort::Strength: return facts[id].strength;
            case Effort::Dexterity: return facts[id].dexterity;
            case Effort::None: break;
        }
        return Fixed::one();
    };
    // Stage 4b (P773): a clumsy hand is given other tasks if there are (the
    // weight of its crafts x agenda_peso); 1 without sequels.
    const bool sequels = needs_ != nullptr && !needs_->sequels().empty();
    const auto score = [&](PersonId id, const Activity& activity) {
        const Facts& f = facts[id];
        Fixed tendency = activity.tendency[static_cast<std::size_t>(f.group)];
        if (sequels) {
            tendency = tendency * needs_->sequel_agenda(id, static_cast<std::uint8_t>(&activity - data_.activities.data()));
        }
        switch (activity.effort) {
            case Effort::Strength: return tendency * f.strength;
            case Effort::Dexterity: return tendency * f.dexterity;
            case Effort::None: break;
        }
        return tendency;
    };
    // Mastery of the main skill of an activity in a slot and place (P136); 1
    // without skills.
    const auto mastery = [&](PersonId id, std::size_t slot, std::size_t activity, std::uint8_t place) {
        return skills_ != nullptr ? skills_->agenda_factor(id, slot, static_cast<std::uint8_t>(activity), place)
                                  : Fixed::one();
    };
    // Scratch buffers reused by every draw of the day (no allocation per draw).
    std::vector<const ActivityVariant*> variant_options;
    std::vector<Fixed> variant_weights;
    std::vector<PersonId> candidates;
    std::vector<Fixed> candidate_weights;
    std::vector<Fixed> draw_weights;
    std::vector<std::uint8_t> weak;  // below the minimum capacity for the task
    std::vector<std::pair<std::uint8_t, std::uint8_t>> choices;  // activity, place (free choices)
    // A workable variant of `activity` for `id` (weighted by the variant weight,
    // or uniform when every workable variant has weight 0), or nullptr.
    // In the evening only variants near home count.
    const auto pick_variant = [&](PersonId id, const Activity& activity, bool evening,
                                  Rng& rng) -> const ActivityVariant* {
        std::vector<const ActivityVariant*>& options = variant_options;
        std::vector<Fixed>& weights = variant_weights;
        options.clear();
        weights.clear();
        bool any_weight = false;
        for (const ActivityVariant& v : activity.variants) {
            if (!workable(id, activity, v) || (evening && !data_.places[v.place].near_home)) continue;
            options.push_back(&v);
            weights.push_back(v.weight);
            any_weight = any_weight || v.weight > Fixed::zero();
        }
        if (options.empty()) return nullptr;
        if (!any_weight) std::fill(weights.begin(), weights.end(), Fixed::one());
        if (options.size() == 1) return options.front();
        const std::size_t i = pick_weighted(weights, rng);
        return i < options.size() ? options[i] : nullptr;
    };
    const auto assign = [&](PersonId id, std::uint8_t slot_mask, std::uint8_t activity, std::uint8_t place) {
        for (std::size_t s = 0; s < kSlots; ++s) {
            if (!has_slot(slot_mask, s)) continue;
            SlotPlan& slot = plans_[id - 1][s];
            slot.activity = activity;
            slot.place = place;
        }
    };
    const auto free_in = [&](PersonId id, std::uint8_t slot_mask) {
        for (std::size_t s = 0; s < kSlots; ++s) {
            if (has_slot(slot_mask, s) && plans_[id - 1][s].activity != kNone) return false;
        }
        return true;
    };
    // Assigns a fixed task to up to `count` people drawn one after another
    // among `pool` (whoever is drawn leaves the pool), weighted by
    // (custom x capacity)^exponent. While someone in the pool reaches the
    // minimum capacity, those below it are left out. Returns how many got it.
    const auto fill_demand = [&](const AgendaDemand& demand, const std::vector<PersonId>& pool, std::int64_t count,
                                 Rng& rng) -> std::int64_t {
        const Activity& activity = data_.activities[demand.activity];
        const bool evening = has_slot(demand.slot_mask, kEvening);
        std::vector<Fixed>& weights = candidate_weights;
        candidates.clear();
        weights.clear();
        weak.clear();
        for (const PersonId id : pool) {
            if (!free_in(id, demand.slot_mask)) continue;
            const bool any = std::any_of(activity.variants.begin(), activity.variants.end(), [&](const ActivityVariant& v) {
                return workable(id, activity, v) && (!evening || data_.places[v.place].near_home);
            });
            if (!any) continue;
            Fixed weight = score(id, activity);
            if (skills_ != nullptr) {
                // The place of the first variant this person may do, in the first slot of the task.
                std::size_t first_slot = 0;
                while (first_slot + 1 < kSlots && !has_slot(demand.slot_mask, first_slot)) ++first_slot;
                for (const ActivityVariant& v : activity.variants) {
                    if (!workable(id, activity, v) || (evening && !data_.places[v.place].near_home)) continue;
                    weight = weight * mastery(id, first_slot, demand.activity, v.place);
                    break;
                }
            }
            if (params.fixed_task_exponent == 2) weight = weight * weight;
            candidates.push_back(id);
            weights.push_back(weight);
            weak.push_back(capacity(id, activity) < params.min_fixed_capacity ? 1 : 0);
        }
        std::int64_t done = 0;
        for (; done < count; ++done) {
            // The weak only when nobody able is left.
            bool able_left = false;
            for (std::size_t i = 0; i < candidates.size(); ++i) {
                able_left = able_left || (weak[i] == 0 && weights[i] > Fixed::zero());
            }
            draw_weights.assign(weights.begin(), weights.end());
            if (able_left) {
                for (std::size_t i = 0; i < candidates.size(); ++i) {
                    if (weak[i] != 0) draw_weights[i] = Fixed::zero();
                }
            }
            const std::size_t i = pick_weighted(draw_weights, rng);
            if (i >= candidates.size()) break;
            const ActivityVariant* variant = pick_variant(candidates[i], activity, evening, rng);
            if (variant == nullptr) break;
            assign(candidates[i], demand.slot_mask, demand.activity, variant->place);
            weights[i] = Fixed::zero();
        }
        return done;
    };

    // ---- the ill in bed or with fever rest at home all day, without fixed
    // tasks (yesterday's state of the needs; §27.1, §28.1; ADR 0049).
    const auto with_needs = [&](PersonId id) { return needs_ != nullptr && needs_->enabled_for(all[id - 1].home); };
    // Who is in bed does not change while the day is planned (last night's
    // needs, yesterday's wounds): asked once per person (ADR 0041; the loops
    // over a house ask it for every member).
    std::vector<std::int8_t> bed_memo(all.size() + 1, -1);
    const auto in_bed = [&](PersonId id) {
        std::int8_t& b = bed_memo[id];
        if (b < 0) b = needs_->bedridden(id) ? 1 : 0;
        return b != 0;
    };
    for (const PersonId id : people.living()) {
        if (facts[id].planned && with_needs(id) && in_bed(id)) assign(id, 0b111, kRest, kHome);
        // P1286, P1287: the day of a birth and the first dias_parida days the
        // mother stays at home with her baby, without any task.
        else if (facts[id].planned && facts[id].lying_in) assign(id, 0b111, kRest, kHome);
    }
    // ---- stage 4a of C1: the party out after a theft (§16.1.3): perseguir
    // «fuera» in its slots; back for the evening.
    const bool defence = conflicts_ != nullptr && conflicts_->defence_on() && chase_activity_ != kNone &&
                         out_place_ != kNone;
    if (defence) {
        for (const Chase& c : conflicts_->chases()) {
            if (c.theft_day != today - 1 || c.slots == 0) continue;
            for (const PersonId m : c.members) {
                if (m == kNobody || m > all.size() || !facts[m].planned || !free_in(m, c.slots)) continue;
                assign(m, c.slots, chase_activity_, out_place_);
            }
        }
        // P1412: a party gone to their castro, morning and afternoon (perseguir in «fuera»).
        for (const Raid& r : conflicts_->raids()) {
            if (r.day != today) continue;
            for (const PersonId m : r.members) {
                if (m == kNobody || m > all.size() || !facts[m].planned || !free_in(m, 0b011)) continue;
                assign(m, 0b011, chase_activity_, out_place_);
            }
        }
    }
    // 0085 (order 829, P1414): who goes to ask in another castro, out the
    // morning and the afternoon; back for the evening.
    if (defence && explore_activity_ != kNone) {
        for (const AskAround& a : conflicts_->asking()) {
            if (a.day != today || a.person == kNobody || a.person > all.size() || !facts[a.person].planned ||
                !free_in(a.person, 0b011)) {
                continue;
            }
            assign(a.person, 0b011, explore_activity_, out_place_);
        }
    }
    // ---- people on an errand (ADR 0055): all day at its place; the evening
    // too (they eat what they carried). Their house has one pair of arms less.
    if (zones_ != nullptr) {
        for (const Errand& e : zones_->errands()) {
            if (e.start_day > today || today >= e.start_day + e.days || e.person > all.size()) continue;
            if (!facts[e.person].planned || plans_[e.person - 1][kMorning].activity != kNone) continue;
            if (e.kind >= zones_->data().errands.size() || e.place >= data_.places.size()) continue;
            assign(e.person, 0b011, zones_->data().errands[e.kind].activity, e.place);
            assign(e.person, 0b100, kRest, e.place);
        }
    }

    const Feast* feast = nullptr;
    for (const Feast& f : data_.feasts) {
        if (f.month == month && f.day == mday) feast = &f;
    }
    // Who is in mourning today in the player's castro (P1588: nothing done «meanwhile»).
    std::vector<std::uint8_t> in_mourning(mourning_houses_.empty() ? 0 : all.size() + 1, 0);
    std::vector<PersonId> rite_today;  // households at their rite this morning (P1587), sorted

    // ---- settlements, in id order
    for (const Settlement& settlement : world.settlements().all()) {
        std::vector<PersonId> residents;
        std::vector<std::size_t> local_families;
        for (const PersonId id : people.living()) {
            if (facts[id].planned && all[id - 1].home == settlement.id && facts[id].age >= params.work_age) {
                residents.push_back(id);
            }
        }
        for (std::size_t i = 0; i < families.size(); ++i) {
            if (families[i].home == settlement.id) local_families.push_back(i);
        }
        if (residents.empty()) continue;

        // ---- the morning of the rite (P1587): the whole house of working age goes out with
        // the dead, also who had a fixed task that morning (it goes to the afternoon of the
        // house below, or another house takes it: the herding turn passes, the children go to a
        // kinswoman, P505); only who is in bed (already at home) or wounded stays. A baby at the
        // breast goes with its mother (mind_children).
        std::vector<PersonId> rite_houses;  // households in their rite this morning
        if (settlement.id == mourning_castro && !mourning_houses_.empty() && out_place_ != kNone) {
            for (const Mourner& m : mourners_) {
                if (m.first != today || m.last < today || !facts[m.person].planned) continue;
                const Facts& f = facts[m.person];
                if (all[m.person - 1].home != settlement.id || f.age < params.work_age) continue;
                rite_houses.push_back(household_[m.person - 1]);
                SlotPlan& slot = plans_[m.person - 1][kMorning];
                if (slot.activity != kNone) continue;  // in bed, lying in, out with a party, on an errand
                if (needs_ != nullptr && needs_->enabled_for(settlement.id) && needs_->wounded(m.person)) continue;
                slot.activity = mourn_activity_;
                slot.place = out_place_;
                slot.secondary = kRest;
                in_mourning[m.person] = 1;
            }
            std::sort(rite_houses.begin(), rite_houses.end());
            rite_houses.erase(std::unique(rite_houses.begin(), rite_houses.end()), rite_houses.end());
            rite_today.insert(rite_today.end(), rite_houses.begin(), rite_houses.end());
            std::sort(rite_today.begin(), rite_today.end());
        }

        Rng rng = world.stream(stream_key(kPurposeDemand, settlement.id, static_cast<std::uint64_t>(today)));
        for (std::size_t d = 0; d < data_.demands.size(); ++d) {
            const AgendaDemand& demand = data_.demands[d];
            if (feast != nullptr && ((feast->kept_demands >> d) & 1U) == 0) continue;
            const Activity& activity = data_.activities[demand.activity];
            const bool in_season = std::any_of(activity.variants.begin(), activity.variants.end(),
                                               [&](const ActivityVariant& v) { return v.active_in(month); });
            if (!in_season) continue;
            if (demand.scope == DemandScope::Settlement) {
                // Turns of houses (the vezeira): each day the next houses in
                // order; a house with nobody able passes the turn to the next.
                const auto houses = static_cast<std::int64_t>(local_families.size());
                if (houses == 0) continue;
                const std::int64_t count = (houses + demand.houses_per_person - 1) / demand.houses_per_person;
                const std::int64_t start = (today % houses) * (count % houses) % houses;
                std::int64_t filled = 0;
                for (std::int64_t k = 0; k < houses && filled < count; ++k) {
                    const std::size_t f = local_families[static_cast<std::size_t>((start + k) % houses)];
                    filled += fill_demand(demand, families[f].members, 1, rng);
                }
            } else {
                for (const std::size_t f : local_families) {
                    const Family& family = families[f];
                    if (demand.only_with_children) {
                        if (!family.small_children) continue;
                        // Someone of the minding age already near home in every
                        // slot of the task (grinding by the door) minds them.
                        const bool minded = std::any_of(family.members.begin(), family.members.end(), [&](PersonId id) {
                            if (facts[id].age < params.minding_age) return false;
                            for (std::size_t s = 0; s < kSlots; ++s) {
                                if (!has_slot(demand.slot_mask, s)) continue;
                                const SlotPlan& slot = plans_[id - 1][s];
                                if (slot.activity == kNone || !data_.places[slot.place].near_home) return false;
                            }
                            return true;
                        });
                        if (minded) continue;
                    }
                    // Done by the host family for a family without hearth or arms.
                    if (family.host != SIZE_MAX && ((demand.needs_hearth && !family.hearth) ||
                                                    (demand.needs_arms && !family.arms))) {
                        continue;
                    }
                    std::int32_t count = demand.per_house;
                    if (demand.people_per_turn > 0) {
                        // The host grinds and fetches for its guests too.
                        const std::int64_t guests = (demand.needs_hearth ? family.guests_hearth : 0) +
                                                    (demand.needs_arms ? family.guests_arms : 0);
                        const auto size = static_cast<std::int64_t>(family.members.size()) + guests;
                        // True with probability size / people_per_turn (exact, integers only).
                        const bool turn = size >= demand.people_per_turn || rng.uniform_int(1, demand.people_per_turn) <= size;
                        // P1484 (construccion.md §5.8): the water far from the solar where the house
                        // sleeps, one more turn now and then (no draw without it).
                        bool more = false;
                        if (demand.water && construction_ != nullptr) {
                            const Fixed chance = construction_->water_turn_chance(family.members);
                            more = chance > Fixed::zero() && rng.chance(chance);
                        }
                        if (!turn && !more) continue;
                        count = (turn ? demand.per_house : 0) + (more ? 1 : 0);
                    }
                    // P1587: a house at its rite this morning does that morning's task in the afternoon.
                    if (demand.slot_mask == (1U << kMorning) && !rite_houses.empty() &&
                        std::binary_search(rite_houses.begin(), rite_houses.end(), family.members.front())) {
                        AgendaDemand later = demand;
                        later.slot_mask = static_cast<std::uint8_t>(1U << kAfternoon);
                        fill_demand(later, family.members, count, rng);
                        continue;
                    }
                    fill_demand(demand, family.members, count, rng);
                }
            }
        }
        // ---- mourning (P854, P855): after the fixed tasks of the house and the
        // castro, every free slot of who is in mourning is "duelo" at home; the
        // morning of the first day "fuera" (the rite: out of the castro, no
        // place). It is still free for caring and minding (free_), never for
        // the zones nor the chores that can wait. A feast does not take them.
        if (settlement.id == mourning_castro && !mourning_houses_.empty()) {
            for (const Mourner& m : mourners_) {
                if (m.first > today || m.last < today || !facts[m.person].planned) continue;
                if (all[m.person - 1].home != settlement.id || facts[m.person].age < params.work_age) continue;
                in_mourning[m.person] = 1;
                for (std::size_t s = 0; s < kSlots; ++s) {
                    SlotPlan& slot = plans_[m.person - 1][s];
                    if (slot.activity == mourn_activity_ && slot.place == out_place_) continue;  // the rite (P1587): not free for caring
                    if (slot.activity != kNone) continue;
                    slot.activity = mourn_activity_;
                    slot.place = kHome;
                    slot.secondary = kRest;
                    free_[m.person - 1] = static_cast<std::uint8_t>(free_[m.person - 1] | (1U << s));
                }
            }
        }
        if (feast != nullptr) {
            for (const PersonId id : residents) {
                for (std::size_t s = 0; s < kSlots; ++s) {
                    if (plans_[id - 1][s].activity != kNone) continue;
                    // A slot of its own (the cattle out in the morning) for whoever
                    // may do it: age, strength and staying near home as any day.
                    bool own = has_slot(feast->slot_mask, s);
                    if (own) {
                        const Facts& f = facts[id];
                        const Activity& a = data_.activities[feast->slot_activity[s]];
                        own = f.age >= a.min_age && !(f.no_strength && a.effort == Effort::Strength) &&
                              !(f.near_home_only && !data_.places[feast->slot_place[s]].near_home);
                    }
                    assign(id, static_cast<std::uint8_t>(1U << s), own ? feast->slot_activity[s] : feast->activity,
                           own ? feast->slot_place[s] : feast->place);
                }
            }
        }
    }

    // "construir" as the norm 100 plans it: the place of its obra_casa variant.
    struct BuildData {
        std::uint8_t activity = kNone;
        std::uint8_t place = kHome;
        std::int64_t min_age = 0;
        bool strength = false;
    } build_norm_data;
    if (construction_ != nullptr) {
        const std::uint8_t a = construction_->data().build_activity;
        if (a < data_.activities.size()) {
            const Activity& act = data_.activities[a];
            build_norm_data.activity = a;
            build_norm_data.min_age = act.min_age;
            build_norm_data.strength = act.effort == Effort::Strength;
            for (const ActivityVariant& v : act.variants) {
                if (v.condition == variant_condition::kHouseWork) {
                    build_norm_data.place = v.place;
                    break;
                }
            }
        }
    }
    // ---- free choices and the evening, person by person
    for (const PersonId id : people.living()) {
        const Facts& f = facts[id];
        if (!f.planned || f.age < params.work_age) continue;
        Rng rng = world.stream(stream_key(kPurposePerson, id, static_cast<std::uint64_t>(today)));
        std::optional<Rng> norm_rng;
        std::vector<Fixed>& weights = candidate_weights;
        // The rest of the morning (P380, ADR 0047): the very tired rest more in
        // the free choice and the exhausted only do their fixed tasks.
        const std::optional<Fixed> rest_level = needs_ != nullptr ? needs_->morning_level(id) : std::nullopt;
        const bool very_tired = rest_level && *rest_level < needs_->data().params.level_very;
        const bool exhausted = rest_level && *rest_level < needs_->data().params.level_exhausted;
        for (std::size_t s = 0; s < kSlots; ++s) {
            SlotPlan& slot = plans_[id - 1][s];
            if (slot.activity != kNone) continue;
            free_[id - 1] = static_cast<std::uint8_t>(free_[id - 1] | (1U << s));
            if (exhausted && s != kEvening) {
                slot.activity = kRest;
                slot.place = kHome;
                continue;
            }
            weights.clear();
            choices.clear();
            for (std::size_t a = 0; a < data_.activities.size(); ++a) {
                const Activity& activity = data_.activities[a];
                if (!activity.allowed_in(s)) continue;
                const Fixed person_score = score(id, activity);
                if (person_score <= Fixed::zero()) continue;
                if (s == kEvening) {
                    if (activity.evening_weight <= Fixed::zero()) continue;  // only by assignment
                    // The evening is by the hearth: the first workable variant near home.
                    for (const ActivityVariant& v : activity.variants) {
                        if (!data_.places[v.place].near_home) continue;
                        if (a != kRest && !workable(id, activity, v)) continue;
                        if (a == kRest && !v.active_in(month)) continue;
                        choices.emplace_back(static_cast<std::uint8_t>(a), v.place);
                        weights.push_back(activity.evening_weight * person_score * mastery(id, s, a, v.place));
                        break;
                    }
                    continue;
                }
                for (const ActivityVariant& v : activity.variants) {
                    if (v.weight <= Fixed::zero()) continue;
                    if (a != kRest && !workable(id, activity, v)) continue;
                    if (a == kRest && !v.active_in(month)) continue;
                    choices.emplace_back(static_cast<std::uint8_t>(a), v.place);
                    Fixed weight = v.weight * person_score * mastery(id, s, a, v.place);
                    if (a == kRest && very_tired) weight = weight * needs_->data().params.rest_weight_tired;
                    if (v.condition >= variant_condition::kHouseWork) {
                        // Priority of the work (order 401): x1.5, x1, x0.5.
                        const BuildPlanView* bv = view(id);
                        if (bv != nullptr && bv->priority == build_code::kUrgent) weight = weight * Fixed::lit(1.5);
                        if (bv != nullptr && bv->priority == build_code::kCalm) weight = weight * Fixed::lit(0.5);
                    }
                    weights.push_back(weight);
                }
            }
            const std::size_t i = pick_weighted(weights, rng);
            if (i < choices.size()) {
                slot.activity = choices[i].first;
                slot.place = choices[i].second;
            } else {
                slot.activity = kRest;
                slot.place = kHome;
            }
            // The norm 100 (P315): a reassignable slot of a roofless house with
            // a hut goes to it with chance norm_pct, from its own stream.
            const BuildPlanView* bv = s == kEvening || feast != nullptr ? nullptr : view(id);
            if (bv != nullptr && (bv->flags & build_code::kViewNorm) != 0 && bv->norm_pct > 0 &&
                slot.activity < 32 && ((construction_->data().reassignable >> slot.activity) & 1U) != 0) {
                const BuildData& bd = build_norm_data;
                if (f.age >= bd.min_age && !(f.no_strength && bd.strength) &&
                    (!f.near_home_only || (bv->flags & build_code::kViewNearHome) != 0)) {
                    if (!norm_rng) norm_rng.emplace(world.stream(stream_key(kPurposeBuildNorm, id, static_cast<std::uint64_t>(today))));
                    if (bv->norm_pct >= 100 || norm_rng->uniform_int(1, 100) <= bv->norm_pct) {
                        moved_[id - 1][s] = slot.activity;
                        slot.activity = bd.activity;
                        slot.place = bd.place;
                    }
                }
            }
        }
        // Secondary activities done at the same time (none on a feast day, nor in mourning: P1588).
        const bool mourns = !in_mourning.empty() && in_mourning[id] != 0;
        for (std::size_t s = 0; s < kSlots && feast == nullptr && !mourns; ++s) {
            SlotPlan& slot = plans_[id - 1][s];
            for (const ActivityCombination& c : data_.combinations) {
                if (c.primary != slot.activity || !has_slot(c.slot_mask, s)) continue;
                const Activity& secondary = data_.activities[c.secondary];
                if (f.age < secondary.min_age || (f.no_strength && secondary.effort == Effort::Strength)) continue;
                if (score(id, secondary) < params.combine_threshold) continue;
                slot.secondary = c.secondary;
                break;
            }
        }
    }

    // ---- the zones (ADR 0055): each open zone of a castro, in its season,
    // takes the people it asks from the free slots of rest and chores that
    // can wait; those already doing its work there are counted first. Houses
    // that gave fewer turns this season go first, then a draw of the zone.
    if (with_zones) {
        const ZonesData& zd = zones_->data();
        std::vector<std::int32_t> house_turns(all.size() + 1, 0);
        std::vector<std::int32_t> house_size(all.size() + 1, 0);
        for (const PersonId id : people.living()) {
            if (!facts[id].planned || !zones_->enabled_for(all[id - 1].home)) continue;
            house_turns[house_of[id - 1]] += zones_->turns(id);
            ++house_size[house_of[id - 1]];
        }
        std::vector<std::pair<std::uint64_t, PersonId>> pool;
        for (const Zone& z : zones_->zones()) {
            if (!z.open) continue;
            const ZoneKind& kind = zd.kinds[z.kind];
            const ZoneSite& site = zd.sites[z.site];
            for (std::size_t s = 0; s < 2; ++s) {
                if (!has_slot(kind.slot_mask, s)) continue;
                ZoneSlotDay& day = zone_day_[z.id - 1][s];
                day.asked = z.people;
                if (feast != nullptr) {
                    day.why = zone_code::kWhyFeast;
                    continue;
                }
                if (z.people == 0) {
                    day.why = zone_code::kWhyNotAsked;
                    continue;
                }
                std::uint8_t act = kNone;
                for (const std::uint8_t a : kind.activities) {
                    const Activity& activity = data_.activities[a];
                    const bool active = std::any_of(activity.variants.begin(), activity.variants.end(),
                                                    [&](const ActivityVariant& v) { return v.active_in(month); });
                    if (active && activity.allowed_in(s)) {
                        act = a;
                        break;
                    }
                }
                if (!kind.in_season(month) || act == kNone) {
                    day.why = zone_code::kWhySeason;
                    continue;
                }
                if (kind.command == zone_code::kHouse && (z.owner == kNobody || z.owner > all.size())) {
                    day.why = zone_code::kWhyNoHouse;
                    continue;
                }
                if (const std::uint8_t why = zones_->limit(z); why != zone_code::kWhyOk) {
                    day.why = why;
                    continue;
                }
                const Activity& activity = data_.activities[act];
                const PersonId owner_house = kind.command == zone_code::kHouse ? house_of[z.owner - 1] : kNobody;
                if (kind.command == zone_code::kHouse && owner_house == kNobody) {
                    day.why = zone_code::kWhyNoHouse;
                    continue;
                }
                const std::int64_t min_age = std::max<std::int64_t>({params.work_age, activity.min_age, kind.min_age});
                // P592: an oak zone in the acorn months takes nobody of a house with its store full.
                const bool acorn_zone = z.kind == zone_code::kGather && kind.acorns_at(z.site, month);
                std::array<std::uint16_t, 32> busy{};
                pool.clear();
                Rng rng = world.stream(stream_key(kPurposeZone, std::uint64_t{z.id} * 2 + s, static_cast<std::uint64_t>(today)));
                for (const PersonId id : people.living()) {
                    const Facts& f = facts[id];
                    if (!f.planned || all[id - 1].home != z.settlement) continue;
                    if (owner_house != kNobody && house_of[id - 1] != owner_house) continue;
                    if (acorn_zone && zones_->acorns_full(z.settlement, house_of[id - 1])) continue;
                    if (!has_slot(free_[id - 1], s) || zone_tag_[id - 1][s] != 0) continue;
                    if (f.age < min_age || (f.no_strength && activity.effort == Effort::Strength) || f.near_home_only) continue;
                    if (needs_ != nullptr) {
                        const std::optional<Fixed> level = needs_->morning_level(id);
                        if (level && *level < needs_->data().params.level_very) continue;
                    }
                    const SlotPlan& slot = plans_[id - 1][s];
                    const bool same = slot.place == site.place &&
                                      std::find(kind.activities.begin(), kind.activities.end(), slot.activity) !=
                                          kind.activities.end();
                    std::uint64_t cls = 0;
                    if (!same) {
                        if (slot.activity < 32 && ((zd.movable_by_month[static_cast<std::size_t>(month)] >> slot.activity) & 1U) != 0) {
                            cls = 1;
                        } else {
                            if (slot.activity < 32) ++busy[slot.activity];
                            continue;
                        }
                    }
                    const PersonId h = house_of[id - 1];
                    // P728: a house set aside goes last (it still goes if nobody else does).
                    const bool aside = conflicts_ != nullptr && conflicts_->set_aside(id);
                    const auto per_head = static_cast<std::uint64_t>(
                        aside ? (1 << 29) - 1
                              : std::min<std::int64_t>((std::int64_t{house_turns[h]} * 16) / std::max(1, house_size[h]),
                                                       (1 << 29) - 1));
                    const std::uint64_t draw = rng.next_u64() & 0xFFFFFFFFULL;
                    pool.emplace_back((cls << 62) | (per_head << 32) | draw, id);
                }
                std::sort(pool.begin(), pool.end());
                for (std::size_t k = 0; k < pool.size() && day.got < day.asked; ++k) {
                    const PersonId id = pool[k].second;
                    SlotPlan& slot = plans_[id - 1][s];
                    if ((pool[k].first >> 62) != 0) {
                        slot.activity = act;
                        slot.place = site.place;
                        slot.secondary = kRest;
                    }
                    zone_tag_[id - 1][s] = z.id;
                    ++day.got;
                }
                if (day.got < day.asked) {
                    std::size_t top = 0;
                    for (std::size_t a = 1; a < busy.size(); ++a) {
                        if (busy[a] > busy[top]) top = a;
                    }
                    if (busy[top] > 0) {
                        day.why = zone_code::kWhyBusy;
                        day.busy = static_cast<std::uint8_t>(top);
                    } else {
                        day.why = zone_code::kWhyNobody;
                    }
                }
            }
        }
    }

    // ---- the woodpile short (P510): with less than lena_aviso_dias left, one
    // person every lena_reaccion_casas houses goes for wood in the afternoon
    // on their own, at most one a house, taken from what can wait (as a zone
    // takes them); whoever already brings wood that slot counts.
    wood_runners_.clear();
    if (zones_ != nullptr) {
        const ZonesData& zd = zones_->data();
        const ZoneKind& wood = zd.kinds[zone_code::kWood];
        std::vector<std::pair<SettlementId, std::int32_t>> short_of;
        for (const PersonId id : people.living()) {
            const SettlementId home = all[id - 1].home;
            if (!facts[id].planned || (!short_of.empty() && short_of.back().first == home)) continue;
            if (std::any_of(short_of.begin(), short_of.end(), [&](const auto& e) { return e.first == home; })) continue;
            short_of.emplace_back(home, zones_->enabled_for(home) ? zones_->wood_runners_wanted(home, month) : 0);
        }
        std::size_t slot = agenda_code::kSlots;
        for (std::size_t s = 0; s < 2 && slot == agenda_code::kSlots; ++s) {
            if (has_slot(wood.slot_mask, s)) slot = s;
        }
        std::uint8_t act = kNone;
        if (slot < agenda_code::kSlots && feast == nullptr && !wood.places.empty()) {
            for (const std::uint8_t a : wood.activities) {
                const Activity& activity = data_.activities[a];
                const bool active = std::any_of(activity.variants.begin(), activity.variants.end(),
                                                [&](const ActivityVariant& v) { return v.active_in(month); });
                if (active && activity.allowed_in(slot)) {
                    act = a;
                    break;
                }
            }
        }
        for (const auto& [castro, wanted] : short_of) {
            if (wanted <= 0 || act == kNone) continue;
            const Activity& activity = data_.activities[act];
            const std::int64_t min_age = std::max<std::int64_t>({params.work_age, activity.min_age, wood.min_age});
            std::vector<PersonId> bringing;  // houses with someone on wood this slot
            std::int32_t already = 0;
            std::vector<std::tuple<PersonId, std::uint64_t, PersonId>> pool;  // (house, draw, person)
            Rng rng = world.stream(stream_key(kPurposeWood, castro, static_cast<std::uint64_t>(today)));
            for (const PersonId id : people.living()) {
                const Facts& f = facts[id];
                if (!f.planned || all[id - 1].home != castro) continue;
                const SlotPlan& plan = plans_[id - 1][slot];
                if (zd.kind_for(plan.activity, plan.place) == zone_code::kWood) {
                    ++already;
                    bringing.push_back(house_of[id - 1]);
                    continue;
                }
                if (!has_slot(free_[id - 1], slot) || (!zone_tag_.empty() && zone_tag_[id - 1][slot] != 0)) continue;
                if (f.age < min_age || (f.no_strength && activity.effort == Effort::Strength) || f.near_home_only) continue;
                if (plan.activity >= 32 || ((zd.movable_by_month[static_cast<std::size_t>(month)] >> plan.activity) & 1U) == 0) continue;
                if (needs_ != nullptr) {
                    const std::optional<Fixed> level = needs_->morning_level(id);
                    if (level && *level < needs_->data().params.level_very) continue;
                }
                pool.emplace_back(house_of[id - 1], rng.next_u64(), id);
            }
            std::int32_t need = wanted - already;
            if (need <= 0) continue;
            std::sort(bringing.begin(), bringing.end());
            // One a house (the lowest draw), then the houses by draw.
            std::sort(pool.begin(), pool.end());
            std::vector<std::pair<std::uint64_t, PersonId>> picks;
            for (std::size_t i = 0; i < pool.size(); ++i) {
                const PersonId h = std::get<0>(pool[i]);
                if (i > 0 && std::get<0>(pool[i - 1]) == h) continue;
                if (std::binary_search(bringing.begin(), bringing.end(), h)) continue;
                picks.emplace_back(std::get<1>(pool[i]), std::get<2>(pool[i]));
            }
            std::sort(picks.begin(), picks.end());
            for (std::size_t k = 0; k < picks.size() && need > 0; ++k, --need) {
                SlotPlan& plan = plans_[picks[k].second - 1][slot];
                plan.activity = act;
                plan.place = wood.places[0];
                plan.secondary = kRest;
                wood_runners_.push_back(picks[k].second);
            }
        }
        std::sort(wood_runners_.begin(), wood_runners_.end());
    }

    // ---- the burn of today (M1b, §10.6, P823): the crew, from what can wait
    // (never someone very tired, nor who goes for wood): «quemar» in the
    // afternoon (the fire) and, if free, in the morning (the firebreak). A
    // common burn takes one a house in turn, the houses with most free arms
    // first; a field's burn its house first, then its kin (two generations)
    // and, only to reach gente_min, free arms of the other houses (P998).
    burners_.clear();
    if (mountain_ != nullptr && burn_activity_ != kNone && zones_ != nullptr && feast == nullptr) {
        if (const std::optional<MountainSystem::BurnJob> job = mountain_->burn_job(world, today)) {
            const SettlementId castro = mountain_->settlement();
            const Activity& activity = data_.activities[burn_activity_];
            const MountainParams& mp = mountain_->data().params;
            const std::uint32_t movable = zones_->data().movable_by_month[static_cast<std::size_t>(month)];
            const PersonId owner_house = job->house != kNobody && job->house <= all.size() ? house_of[job->house - 1] : kNobody;
            Rng rng = world.stream(stream_key(kPurposeBurn, job->site, static_cast<std::uint64_t>(today)));
            // The helpers of other houses draw from their own stream, so the
            // house and its kin are drawn as before P998.
            Rng help_rng = world.stream(stream_key(kPurposeBurnHelp, job->site, static_cast<std::uint64_t>(today)));
            struct Hand {
                PersonId house = kNobody;
                std::uint64_t group = 0;  // a field's burn: 0 its house, 1 its kin, 2 the others (P998)
                std::uint64_t draw = 0;
                PersonId id = kNobody;
            };
            std::vector<Hand> hands;
            for (const PersonId id : people.living()) {
                const Facts& f = facts[id];
                if (!f.planned || all[id - 1].home != castro) continue;
                if (f.age < mp.clear_age_min || f.age > mp.clear_age_max || f.age < activity.min_age) continue;
                if ((f.no_strength && activity.effort == Effort::Strength) || f.near_home_only || wood_runner(id)) continue;
                if (!has_slot(free_[id - 1], kAfternoon) || (!zone_tag_.empty() && zone_tag_[id - 1][kAfternoon] != 0)) continue;
                const SlotPlan& plan = plans_[id - 1][kAfternoon];
                if (plan.activity >= 32 || ((movable >> plan.activity) & 1U) == 0) continue;
                if (needs_ != nullptr) {
                    const std::optional<Fixed> level = needs_->morning_level(id);
                    if (level && *level < needs_->data().params.level_very) continue;
                }
                Hand h;
                h.house = house_of[id - 1];
                h.id = id;
                if (owner_house != kNobody) {
                    if (h.house != owner_house) {
                        const std::optional<Kinship> link = kinship(people, job->house, id, 2);
                        h.group = link && link->up_a + link->up_b <= 2 ? 1 : 2;
                    }
                }
                h.draw = h.group == 2 ? help_rng.next_u64() : rng.next_u64();
                hands.push_back(h);
            }
            // A common burn: round r takes the r-th of each house, the houses
            // with most free arms first (then by house id).
            std::vector<std::pair<std::uint64_t, std::size_t>> order;  // (key, index)
            if (owner_house == kNobody) {
                std::vector<std::pair<PersonId, std::uint64_t>> by_house;  // (house, draw) sorted
                for (const Hand& h : hands) by_house.emplace_back(h.house, h.draw);
                std::sort(by_house.begin(), by_house.end());
                for (std::size_t i = 0; i < hands.size(); ++i) {
                    const auto first = std::lower_bound(by_house.begin(), by_house.end(), std::pair<PersonId, std::uint64_t>{hands[i].house, 0});
                    const auto mine = std::lower_bound(by_house.begin(), by_house.end(), std::pair<PersonId, std::uint64_t>{hands[i].house, hands[i].draw});
                    const auto last = std::upper_bound(by_house.begin(), by_house.end(), std::pair<PersonId, std::uint64_t>{hands[i].house, UINT64_MAX});
                    const auto round = static_cast<std::uint64_t>(mine - first);
                    const auto free_arms = static_cast<std::uint64_t>(last - first);
                    order.emplace_back(round << 48 | (std::uint64_t{0xFFFF} - std::min<std::uint64_t>(free_arms, 0xFFFF)) << 32 | hands[i].house, i);
                }
            } else {
                for (std::size_t i = 0; i < hands.size(); ++i) order.emplace_back(hands[i].group << 62 | (hands[i].draw >> 2), i);
            }
            std::sort(order.begin(), order.end(), [&](const auto& a, const auto& b) {
                return a.first != b.first ? a.first < b.first : hands[a.second].draw < hands[b.second].draw;
            });
            const auto crew_min = static_cast<std::size_t>(std::max<std::int32_t>(mp.crew_min, 0));
            for (std::size_t k = 0; k < order.size() && k < job->people; ++k) {
                // Other houses only help until gente_min (P998): sorted last.
                if (hands[order[k].second].group == 2 && k >= crew_min) break;
                const PersonId id = hands[order[k].second].id;
                for (const std::size_t slot : {kMorning, kAfternoon}) {
                    SlotPlan& plan = plans_[id - 1][slot];
                    if (slot == kMorning && (!has_slot(free_[id - 1], kMorning) || plan.activity >= 32 ||
                                             ((movable >> plan.activity) & 1U) == 0 ||
                                             (!zone_tag_.empty() && zone_tag_[id - 1][kMorning] != 0))) {
                        continue;
                    }
                    plan.activity = burn_activity_;
                    plan.place = job->place;
                    plan.secondary = kRest;
                }
                burners_.push_back(id);
            }
            std::sort(burners_.begin(), burners_.end());
        }
    }

    // ---- the fields to clear (ADR 0075, P817): each free morning of the
    // clearing months, up to `people` adults of the field's house (from what
    // can wait, as the wood runners; never someone very tired), drawn from
    // the field's own stream, «rozar» at the field's place. With «rozar ya»
    // (721, M1b) in any month, also in the afternoon; a path to open (722)
    // takes adults of the castro.
    clearers_.clear();
    if (mountain_ != nullptr && clear_activity_ != kNone && zones_ != nullptr && feast == nullptr) {
        std::vector<MountainSystem::ClearJob> jobs;
        mountain_->clear_jobs(month, jobs);
        const Activity& activity = data_.activities[clear_activity_];
        const MountainParams& mp = mountain_->data().params;
        const std::uint32_t movable = zones_->data().movable_by_month[static_cast<std::size_t>(month)];
        std::vector<std::pair<std::uint64_t, PersonId>> pool;
        const auto can = [&](PersonId id, std::size_t slot) {
            const Facts& f = facts[id];
            if (!f.planned) return false;
            if (f.age < mp.clear_age_min || f.age > mp.clear_age_max || f.age < activity.min_age) return false;
            if ((f.no_strength && activity.effort == Effort::Strength) || f.near_home_only) return false;
            if (!has_slot(free_[id - 1], slot) || (!zone_tag_.empty() && zone_tag_[id - 1][slot] != 0)) return false;
            const SlotPlan& plan = plans_[id - 1][slot];
            if (plan.activity >= 32 || ((movable >> plan.activity) & 1U) == 0) return false;
            if (needs_ != nullptr) {
                const std::optional<Fixed> level = needs_->morning_level(id);
                if (level && *level < needs_->data().params.level_very) return false;
            }
            return true;
        };
        for (const MountainSystem::ClearJob& job : jobs) {
            for (const std::size_t slot : {kMorning, kAfternoon}) {
                if (slot == kAfternoon && !job.afternoon) continue;
                pool.clear();
                const std::uint64_t key = job.path ? 0x100U + job.field : job.field;
                Rng rng = world.stream(stream_key(kPurposeMountain, key + (slot == kAfternoon ? 0x10000U : 0U),
                                                  static_cast<std::uint64_t>(today)));
                if (job.path) {
                    const SettlementId castro = mountain_->settlement();
                    for (const PersonId id : people.living()) {
                        if (all[id - 1].home != castro || !can(id, slot)) continue;
                        pool.emplace_back(rng.next_u64(), id);
                    }
                } else {
                    if (job.owner == kNobody || job.owner > all.size()) continue;
                    const PersonId house = house_of[job.owner - 1];
                    if (house == kNobody || !facts[job.owner].planned || facts[job.owner].family >= families.size()) continue;
                    for (const PersonId id : families[facts[job.owner].family].members) {
                        if (house_of[id - 1] != house || !can(id, slot)) continue;
                        pool.emplace_back(rng.next_u64(), id);
                    }
                }
                std::sort(pool.begin(), pool.end());
                for (std::size_t k = 0; k < pool.size() && k < job.people; ++k) {
                    SlotPlan& plan = plans_[pool[k].second - 1][slot];
                    plan.activity = clear_activity_;
                    plan.place = job.place;
                    plan.secondary = kRest;
                    clearers_.push_back(Clearer{pool[k].second, job.field, static_cast<std::uint8_t>(slot), job.path});
                }
            }
        }
    }

    // ---- «En peligro» (§16.1.4, P769): in its slots nobody works away from
    // the castro; the task of the house instead (drawn like the rain's).
    if (defence) {
        const std::uint8_t danger = conflicts_->danger_mask(today);
        if (danger != 0) {
            std::vector<std::pair<std::uint8_t, std::uint8_t>>& home_choices = choices;
            std::vector<Fixed>& weights = candidate_weights;
            for (const PersonId id : people.living()) {
                const Facts& f = facts[id];
                if (!f.planned || all[id - 1].home != conflicts_->settlement()) continue;
                std::optional<Rng> danger_rng;
                for (std::size_t s = 0; s < agenda_code::kEvening; ++s) {
                    if (!has_slot(danger, s)) continue;
                    SlotPlan& slot = plans_[id - 1][s];
                    if (slot.activity == kNone || slot.activity == chase_activity_ || slot.place == kHome ||
                        data_.places[slot.place].near_home) {
                        continue;
                    }
                    if (slot.activity == mourn_activity_) {
                        slot.place = kHome;  // the rite waits: the mourning at home (P855)
                        continue;
                    }
                    home_choices.clear();
                    weights.clear();
                    for (std::size_t a = 0; a < data_.activities.size(); ++a) {
                        const Activity& activity = data_.activities[a];
                        if (activity.evening_weight <= Fixed::zero()) continue;
                        const Fixed person_score = score(id, activity);
                        if (person_score <= Fixed::zero()) continue;
                        for (const ActivityVariant& v : activity.variants) {
                            if (v.place != kHome || (a != kRest && !workable(id, activity, v))) continue;
                            if (a == kRest && !v.active_in(month)) continue;
                            home_choices.emplace_back(static_cast<std::uint8_t>(a), kHome);
                            weights.push_back(activity.evening_weight * person_score);
                            break;
                        }
                    }
                    if (!danger_rng) {
                        danger_rng.emplace(world.stream(stream_key(kPurposeDanger, id, static_cast<std::uint64_t>(today))));
                    }
                    const std::size_t i = pick_weighted(weights, *danger_rng);
                    slot.activity = i < home_choices.size() ? home_choices[i].first : kRest;
                    slot.place = kHome;
                    slot.secondary = kRest;
                }
            }
        }
    }

    // ---- the night watch of «Atentos» (§16.1.1, P778): one person at the
    // croa in the evening, by turn of house (the day picks the house, then the
    // next ones); first the vigías by age (ConflictSystem::lookout_age: 14-15
    // or 50 and over, P1316), then any sound adult; never under the edad_min
    // of the vigías (night and danger, P1316), never in
    // bed nor wounded nor out with the party. One house alone: by turn of its
    // candidates, so nobody watches two nights in a row if there are two.
    watcher_ = kNobody;
    if (defence && watch_activity_ != kNone && croa_place_ != kNone && conflicts_->lookout()) {
        std::vector<std::size_t> houses;
        for (std::size_t k = 0; k < families.size(); ++k) {
            if (!families[k].members.empty() && families[k].home == conflicts_->settlement()) houses.push_back(k);
        }
        const std::int64_t watch_min = conflicts_->war()->roles[war_code::kRoleLookout].age_min;
        const auto sound = [&](PersonId m) {
            const Facts& f = facts[m];
            if (!f.planned || f.age < watch_min || plans_[m - 1][kEvening].activity == chase_activity_) return false;
            // P1093: never a late pregnancy, a postpartum or a baby at the breast (given or not).
            if (f.near_home_only) return false;
            if (conflicts_->party_slots(m, today) != 0) return false;
            return !(with_needs(m) && (needs_->bedridden(m) || needs_->wounded(m)));
        };
        for (std::size_t step = 0; step < houses.size() && watcher_ == kNobody; ++step) {
            const Family& family = families[houses[static_cast<std::size_t>((today + static_cast<std::int64_t>(step)) %
                                                                            static_cast<std::int64_t>(houses.size()))]];
            std::vector<PersonId> first;
            std::vector<PersonId> second;
            for (const PersonId m : family.members) {
                if (!sound(m)) continue;
                const std::int64_t age = facts[m].age;
                // Stage 4b (P774): the vigías of the plan first; by default by their ages.
                const std::uint8_t given = conflicts_->roles_given().empty() ? war_code::kRoles : conflicts_->role_given(m);
                if (given == war_code::kRoleLookout || (given == war_code::kRoles && conflicts_->lookout_age(age))) {
                    first.push_back(m);
                } else if (age >= params.adult_age) {
                    second.push_back(m);
                }
            }
            const std::vector<PersonId>& pool = !first.empty() ? first : second;
            if (pool.empty()) continue;
            const std::int64_t turn = houses.size() == 1 ? today : today / static_cast<std::int64_t>(houses.size());
            watcher_ = pool[static_cast<std::size_t>(turn % static_cast<std::int64_t>(pool.size()))];
        }
        if (watcher_ != kNobody) {
            SlotPlan& evening = plans_[watcher_ - 1][kEvening];
            evening.activity = watch_activity_;
            evening.place = croa_place_;
            evening.secondary = kRest;
            free_[watcher_ - 1] = static_cast<std::uint8_t>(free_[watcher_ - 1] & ~(1U << kEvening));
        }
    }

    // ---- the weather and the ill (ADR 0049; contract §25, §28.3)
    if (needs_ != nullptr) {
        const NeedsData& nd = needs_->data();
        const DayWeather& weather = needs_->weather_today(world);
        // Rain (§25.1): under a roof, the croa goes home; what can wait is redone
        // among the tasks of the house with its own stream; the rest goes on
        // (the needs count the soaking, the drying and the way back).
        if (weather.rains() && !needs_->test().no_rain_rule) {
            std::vector<std::pair<std::uint8_t, std::uint8_t>>& home_choices = choices;
            std::vector<Fixed>& weights = candidate_weights;
            for (const PersonId id : people.living()) {
                const Facts& f = facts[id];
                if (!f.planned || f.age < params.work_age || !with_needs(id)) continue;
                std::optional<Rng> rain_rng;
                for (std::size_t s = 0; s < kSlots; ++s) {
                    const std::uint8_t rain = weather.rain[s];
                    SlotPlan& slot = plans_[id - 1][s];
                    if (rain == weather_code::kDry || slot.activity == kNone || slot.place == kHome) continue;
                    const std::uint8_t behaviour = nd.rain_behaviour(slot.activity, rain);
                    if (behaviour == needs_code::kCovered) {
                        if (data_.places[slot.place].near_home) slot.place = kHome;
                        continue;
                    }
                    if (behaviour != needs_code::kPostpone) continue;
                    home_choices.clear();
                    weights.clear();
                    for (std::size_t a = 0; a < data_.activities.size(); ++a) {
                        const Activity& activity = data_.activities[a];
                        if (activity.evening_weight <= Fixed::zero() || nd.rain[a] != needs_code::kCovered) continue;
                        const Fixed person_score = score(id, activity);
                        if (person_score <= Fixed::zero()) continue;
                        for (const ActivityVariant& v : activity.variants) {
                            if (v.place != kHome || (a != kRest && !workable(id, activity, v))) continue;
                            if (a == kRest && !v.active_in(month)) continue;
                            home_choices.emplace_back(static_cast<std::uint8_t>(a), kHome);
                            weights.push_back(activity.evening_weight * person_score * mastery(id, s, a, kHome));
                            break;
                        }
                    }
                    if (!rain_rng) rain_rng.emplace(world.stream(stream_key(kPurposeRain, id, static_cast<std::uint64_t>(today))));
                    const std::size_t i = pick_weighted(weights, *rain_rng);
                    rain_moved_[id - 1][s] = slot.activity;
                    slot.activity = i < home_choices.size() ? home_choices[i].first : kRest;
                    slot.place = kHome;
                    slot.secondary = kRest;
                }
            }
            // The relay of the cattle (§25.2): whoever ends the morning soaked
            // herding does not go back in the afternoon if someone of the house
            // is free for the turn (the one who herds best).
            const std::int32_t morning = slot_minutes(kMorning, month);
            const std::uint8_t rain = weather.rain[kMorning];
            for (const PersonId id : people.living()) {
                if (herd_activity_ == kNone || rain == weather_code::kDry || !facts[id].planned || !with_needs(id)) continue;
                SlotPlan& am = plans_[id - 1][kMorning];
                SlotPlan& pm = plans_[id - 1][kAfternoon];
                if (am.activity != herd_activity_ || pm.activity != herd_activity_ || am.place == kHome ||
                    pm.place == kHome || nd.soak_minutes(rain, false) > morning) {
                    continue;
                }
                const Activity& herd = data_.activities[herd_activity_];
                PersonId best = kNobody;
                Fixed best_score;
                for (const PersonId m : families[facts[id].family].members) {
                    const Facts& f = facts[m];
                    if (m == id || !f.planned || f.age < params.work_age || f.age < herd.min_age || f.near_home_only ||
                        (f.no_strength && herd.effort == Effort::Strength) || !has_slot(free_[m - 1], kAfternoon) ||
                        rain_moved_[m - 1][kAfternoon] != kNone || needs_->bedridden(m)) {
                        continue;
                    }
                    const Fixed sc = score(m, herd);
                    if (sc > best_score) {
                        best = m;
                        best_score = sc;
                    }
                }
                if (best == kNobody) continue;
                SlotPlan& theirs = plans_[best - 1][kAfternoon];
                rain_moved_[best - 1][kAfternoon] = theirs.activity;
                rain_moved_[id - 1][kAfternoon] = herd_activity_;
                std::swap(theirs, pm);
                free_[best - 1] = static_cast<std::uint8_t>(free_[best - 1] & ~(1U << kAfternoon));
            }
        }
        // Caring (§28.3): a house with someone with fever keeps someone in
        // "cuidar" at home one slot of the day; with the mal de pecho, both.
        std::vector<PersonId> ill_in_bed;
        for (const Family& family : families) {
            if (care_activity_ == kNone || family.members.empty() || !with_needs(family.members.front())) continue;
            std::int32_t need = 0;
            for (const PersonId m : family.members) {
                const NeedsSystem::PersonNeeds* n = needs_->person(m);
                if (n != nullptr && (n->health == needs_code::kChest || needs_->wound_in_bed(m))) need = 2;
                if (n != nullptr && n->health == needs_code::kFever) need = std::max(need, 1);
            }
            if (need == 0) continue;
            // The ill in bed of the house, once (the rank below looks at them for every member).
            ill_in_bed.clear();
            for (const PersonId m : family.members) {
                if (in_bed(m)) ill_in_bed.push_back(m);
            }
            std::uint8_t covered = 0;
            for (const PersonId m : family.members) {
                for (std::size_t s = 0; s < kEvening; ++s) {
                    const SlotPlan& slot = plans_[m - 1][s];
                    if (slot.activity == care_activity_ && slot.place == kHome && !in_bed(m)) {
                        covered = static_cast<std::uint8_t>(covered | (1U << s));
                    }
                }
            }
            const auto count = [](std::uint8_t mask) { return (mask & 1U) + ((mask >> 1) & 1U); };
            while (static_cast<std::int32_t>(count(covered)) < need) {
                // Who: whoever already cares, the mother or the partner of the ill, the eldest woman, the eldest.
                PersonId carer = kNobody;
                std::tuple<int, std::int64_t, PersonId> best_rank{99, 0, 0};
                for (const PersonId m : family.members) {
                    const Facts& f = facts[m];
                    const std::uint8_t open = static_cast<std::uint8_t>(free_[m - 1] & 0b011 & ~covered);
                    if (!f.planned || f.age < params.minding_age || in_bed(m) || open == 0) continue;
                    int rank = all[m - 1].sex == Sex::Female ? 3 : 4;
                    for (const PersonId ill : ill_in_bed) {
                        if (all[ill - 1].mother == m) rank = std::min(rank, 1);
                        if (demography_ != nullptr && demography_->partner_of(ill) == m) rank = std::min(rank, 2);
                    }
                    for (std::size_t s = 0; s < kEvening; ++s) {
                        if (plans_[m - 1][s].activity == care_activity_) rank = 0;
                    }
                    const std::tuple<int, std::int64_t, PersonId> r{rank, -f.age, m};
                    if (carer == kNobody || r < best_rank) {
                        carer = m;
                        best_rank = r;
                    }
                }
                if (carer == kNobody) break;
                const std::uint8_t open = static_cast<std::uint8_t>(free_[carer - 1] & 0b011 & ~covered);
                const std::size_t s = (open & (1U << kAfternoon)) != 0 ? kAfternoon : kMorning;
                SlotPlan& slot = plans_[carer - 1][s];
                if (rain_moved_[carer - 1][s] == kNone) rain_moved_[carer - 1][s] = slot.activity;
                slot.activity = care_activity_;
                slot.place = kHome;
                slot.secondary = kRest;
                free_[carer - 1] = static_cast<std::uint8_t>(free_[carer - 1] & ~(1U << s));
                covered = static_cast<std::uint8_t>(covered | (1U << s));
            }
            // Who cares in this house today (the needs read it for the risk).
            PersonId carer = kNobody;
            for (const PersonId m : family.members) {
                for (std::size_t s = 0; s < kEvening && carer == kNobody; ++s) {
                    const SlotPlan& slot = plans_[m - 1][s];
                    if (slot.activity == care_activity_ && slot.place == kHome && !in_bed(m)) carer = m;
                }
            }
            for (const PersonId m : family.members) carer_[m - 1] = m == carer ? kNobody : carer;
        }
    }

    // ---- P1830 (dominar-el-castro.md §2.1): the evening of an assembly day the
    // player's castro gathers in the croa. Every adult of it with a free evening
    // (no watch, no wake, no mourning, no errand), save who is in bed and who
    // cares for someone in bed of its house (they stay home). The children go with
    // whoever minds them (P505: kFitsHomeCroa). The evening stays free (free_)
    // for what comes after it (the door of a death, a child to mind).
    const bool assembly_evening = gather_activity_ != kNone && croa_place_ != kNone && mourning_castro != kNoSettlement &&
                                  assembly_->is_assembly_day(world, mourning_castro, today);
    if (assembly_evening) {
        std::vector<std::uint8_t> caring(all.size() + 1, 0);
        for (const PersonId c : carer_) {
            if (c != kNobody && c <= all.size()) caring[c] = 1;
        }
        for (const PersonId id : people.living()) {
            const Facts& f = facts[id];
            if (!f.planned || all[id - 1].home != mourning_castro || f.age < params.adult_age ||
                !has_slot(free_[id - 1], kEvening) || caring[id] != 0 || (with_needs(id) && in_bed(id)) ||
                (!in_mourning.empty() && in_mourning[id] != 0) || plans_[id - 1][kEvening].activity == mourn_activity_) {
                continue;  // the mourning keeps its evening free for caring, not for the assembly
            }
            SlotPlan& evening = plans_[id - 1][kEvening];
            evening.activity = gather_activity_;
            evening.place = croa_place_;
            evening.secondary = kRest;
        }
    }

    // ---- P1286: the day of a birth, a woman stays with the mother in the
    // afternoon (when the pains come): of her house, her own mother first and
    // then the eldest; without one, her mother or an elder sister from another
    // house of the castro. Someone with that slot free first; else the slot is
    // taken from her task (rain_moved_ keeps what it was, as for the ill).
    if (care_activity_ != kNone) {
        std::optional<Descendants> minding_descendants_birth;  // only on a day of a birth with nobody of her own
        for (const PersonId id : people.living()) {
            const Person& child = all[id - 1];
            if (child.birth_day != today || child.mother == kNobody || child.mother > all.size()) continue;
            const PersonId mother = child.mother;
            if (!facts[mother].planned) continue;
            const Person& her = all[mother - 1];
            std::vector<PersonId> pool;
            for (const PersonId m : families[facts[mother].family].members) pool.push_back(m);
            if (her.mother != kNobody) pool.push_back(her.mother);
            for (const PersonId m : people.living()) {
                if (m != mother && her.mother != kNobody && all[m - 1].mother == her.mother && all[m - 1].birth_day < her.birth_day) pool.push_back(m);
            }
            PersonId best = kNobody;
            std::tuple<int, int, int, std::int64_t, PersonId> best_rank{};
            for (const PersonId m : pool) {
                const Facts& f = facts[m];
                if (m == mother || !f.planned || f.lying_in || all[m - 1].sex != Sex::Female || f.age < params.adult_age ||
                    all[m - 1].home != her.home || (with_needs(m) && needs_->bedridden(m))) {
                    continue;
                }
                const int house = f.family == facts[mother].family ? 0 : 1;
                const int own = m == her.mother ? 0 : 1;
                const int busy = (free_[m - 1] & (1U << kAfternoon)) != 0 ? 0 : 1;
                const std::tuple<int, int, int, std::int64_t, PersonId> r{house, busy, own, -f.age, m};
                if (best == kNobody || r < best_rank) {
                    best = m;
                    best_rank = r;
                }
            }
            // Iria's veto (22-12, calidad-0082.md §14; [RECONSTRUCCIÓN]): nobody gives birth alone.
            // Without anyone of her house, her mother nor an elder sister, the nearest adult kinswoman
            // of another house of the castro (kinship within 4 generations in all, the closest first,
            // as rule c of P505 looks for kin); without one, a neighbour: an adult woman of another
            // house of the castro, free in the afternoon first, then the eldest (the core has no map of
            // the houses yet: «the nearest house» comes with their places).
            const auto may_attend = [&](PersonId m) {
                const Facts& f = facts[m];
                return m != mother && f.planned && !f.lying_in && all[m - 1].sex == Sex::Female && f.age >= params.adult_age &&
                       all[m - 1].home == her.home && !(with_needs(m) && needs_->bedridden(m)) &&
                       f.family != facts[mother].family;
            };
            if (best == kNobody) {
                if (!minding_descendants_birth) minding_descendants_birth.emplace(all);
                const Ancestry mine(people, mother, Ancestry::kMaxDepth);
                std::vector<PersonId> kin;
                minding_descendants_birth->kin_of(mine, 4, kin);
                std::tuple<int, int, std::int64_t, PersonId> rank{};
                for (const PersonId m : kin) {
                    if (!may_attend(m)) continue;
                    const std::optional<Kinship> link = kinship(mine, Ancestry(people, m, Ancestry::kMaxDepth));
                    if (!link || link->up_a + link->up_b > 4) continue;
                    const int busy = (free_[m - 1] & (1U << kAfternoon)) != 0 ? 0 : 1;
                    const std::tuple<int, int, std::int64_t, PersonId> r{link->up_a + link->up_b, busy, -facts[m].age, m};
                    if (best == kNobody || r < rank) {
                        best = m;
                        rank = r;
                    }
                }
            }
            if (best == kNobody) {
                std::tuple<int, std::int64_t, PersonId> rank{};
                for (const PersonId m : people.living()) {
                    if (!may_attend(m)) continue;
                    const int busy = (free_[m - 1] & (1U << kAfternoon)) != 0 ? 0 : 1;
                    const std::tuple<int, std::int64_t, PersonId> r{busy, -facts[m].age, m};
                    if (best == kNobody || r < rank) {
                        best = m;
                        rank = r;
                    }
                }
            }
            if (best == kNobody) continue;
            SlotPlan& slot = plans_[best - 1][kAfternoon];
            if (rain_moved_[best - 1][kAfternoon] == kNone && slot.activity != care_activity_) rain_moved_[best - 1][kAfternoon] = slot.activity;
            slot.activity = care_activity_;
            slot.place = kHome;
            slot.secondary = kRest;
            free_[best - 1] = static_cast<std::uint8_t>(free_[best - 1] & ~(1U << kAfternoon));
            attendant_[mother - 1] = best;
            attending_[best - 1] = mother;
        }
    }

    // ---- small children are never alone by day (P505). A baby under
    // dias_crianza goes with its mother (in arms or on her back), who only
    // works near home. From 1 to edad_trabajo, in the morning and the
    // afternoon, by this order: a) someone of the house of edad_cuida_ninos or
    // more already at home or in the croa; b) whoever of the house works near
    // home takes the child along; c) a grandmother, aunt or elder sister of
    // another house of the castro who is at home (or in the croa: a feast
    // gathers everyone there) (kinship within 3
    // generations in total); d) someone of the house is put to "cuidar" at
    // home: a sibling up to edad_cuida_hermanos_hasta first (drawn by the
    // custom of "cuidar"), then the adult with the least strength, the mother
    // last. The evening the child rests where its mother is, as before.
    // Run once on the plan and again after the led person's orders, which
    // only redo the slots where she left a child alone (`repair`).
    std::optional<Descendants> minding_descendants;
    std::vector<PersonId> minding_kin;
    const std::uint8_t croa = [&]() -> std::uint8_t {
        const AgendaPlace* place = data_.find_place("croa");
        return place != nullptr ? static_cast<std::uint8_t>(place - data_.places.data()) : kHome;
    }();
    // QA 0082 (2): a promise to mind a child (M2, promise_kind::kMind) names the child
    // (`Promise::visit`). Before her orders it counts only if the promise will be her slot
    // (the same checks as below); after them, only if she is minding at home.
    const PersonId minding_led = life_ != nullptr && life_->led() <= plans_.size() ? life_->led() : kNobody;
    // Two promises may share a slot (a load and a child): the one to mind a child.
    const auto mind_promise = [&](std::int64_t day, std::size_t s) -> const LifeSystem::Promise* {
        for (const LifeSystem::Promise& pr : life_->promises()) {
            if (pr.day == day && pr.slot == s && pr.kind == promise_kind::kMind) return &pr;
        }
        return nullptr;
    };
    const auto promised_child = [&](PersonId child, std::size_t s) {
        if (minding_led == kNobody || care_activity_ == kNone) return false;
        const LifeSystem::Promise* pr = mind_promise(today, s);
        if (pr == nullptr || pr->visit != child || pr->activity != care_activity_) return false;
        if (orders_day_ == today && std::any_of(slot_orders_.begin(), slot_orders_.end(),
                                                [&](const SlotOrder& o) { return o.id == minding_led && o.slot == s; })) {
            return plans_[minding_led - 1][s].activity == care_activity_ && plans_[minding_led - 1][s].place == kHome;
        }
        return check_slot(world, minding_led, s, pr->activity, pr->place) == slot_check::kOk;
    };
    // Who may mind a child in a slot: a) at home or in the croa (a child ill in
    // bed, only at home), b) near home.
    constexpr std::size_t kFitsHomeCroa = 0;
    constexpr std::size_t kFitsHome = 1;
    constexpr std::size_t kFitsNearHome = 2;
    constexpr std::size_t kFitsVariants = 3;
    const auto mind_fits = [&](std::size_t variant, std::uint8_t place) {
        if (variant == kFitsNearHome) return data_.places[place].near_home;
        return place == kHome || (variant == kFitsHomeCroa && place == croa);
    };
    // ADR 0041: a big house (the castro of the bench has one with a third of
    // the castro, its orphans) would walk all its members for every child and
    // slot. From kMindBigHouse members, the first able members of each slot and
    // place are kept, and forgotten when a member of that house is put to mind
    // in that slot. Only while the children never mind (edad_cuida_ninos at or
    // above edad_trabajo): then their own plans do not change who is able.
    constexpr std::size_t kMindBigHouse = 24;
    struct MindFirst {
        bool built = false;
        std::array<PersonId, 2> young{};  // the first up to edad_cuida_hermanos_hasta
        std::array<PersonId, 3> old{};    // the first older ones
    };
    const bool mind_fast = params.minding_age >= params.work_age;
    std::vector<std::int32_t> mind_cache_of;  // family -> row of mind_cache (-1: none)
    std::vector<std::array<MindFirst, kSlots * kFitsVariants>> mind_cache;
    const auto mind_first = [&](std::size_t family_index, std::size_t s, std::size_t variant) -> const MindFirst& {
        if (mind_cache_of.size() != families.size()) mind_cache_of.assign(families.size(), -1);
        std::int32_t& row = mind_cache_of[family_index];
        if (row < 0) {
            row = static_cast<std::int32_t>(mind_cache.size());
            mind_cache.emplace_back();
        }
        MindFirst& c = mind_cache[static_cast<std::size_t>(row)][s * kFitsVariants + variant];
        if (c.built) return c;
        c = MindFirst{};
        c.built = true;
        std::size_t young = 0;
        std::size_t old = 0;
        for (const PersonId m : families[family_index].members) {
            if (young == c.young.size() && old == c.old.size()) break;
            const Facts& q = facts[m];
            const SlotPlan& plan = plans_[m - 1][s];
            if (!q.planned || q.age < params.minding_age || (with_needs(m) && in_bed(m)) || plan.activity == kNone ||
                !mind_fits(variant, plan.place)) {
                continue;
            }
            if (q.age <= params.sibling_minding_age) {
                if (young < c.young.size()) c.young[young++] = m;
            } else if (old < c.old.size()) {
                c.old[old++] = m;
            }
        }
        return c;
    };
    const auto mind_forget = [&](std::size_t family_index, std::size_t s) {
        if (family_index >= mind_cache_of.size() || mind_cache_of[family_index] < 0) return;
        for (std::size_t v = 0; v < kFitsVariants; ++v) {
            mind_cache[static_cast<std::size_t>(mind_cache_of[family_index])][s * kFitsVariants + v].built = false;
        }
    };
    const auto mind_children = [&](bool repair) {
        mind_cache_of.clear();
        mind_cache.clear();
        if (!minding_) {
            // Before P505 (only for galsim_agenda_criteria --ninos, Q2): with the mother if she is near home.
            for (const PersonId id : people.living()) {
                const Facts& f = facts[id];
                if (!f.planned || f.age >= params.work_age) continue;
                const Person& p = all[id - 1];
                const bool with_mother = same_home_alive(p.mother, p.home) && !(with_needs(id) && in_bed(id));
                for (std::size_t s = 0; s < kSlots; ++s) {
                    SlotPlan& slot = plans_[id - 1][s];
                    slot.activity = kRest;
                    slot.place = kHome;
                    if (!with_mother) continue;
                    const SlotPlan& hers = plans_[p.mother - 1][s];
                    if (hers.activity != kNone && data_.places[hers.place].near_home) slot.place = hers.place;
                }
            }
            return;
        }
        for (const PersonId id : people.living()) {
            const Facts& f = facts[id];
            if (!f.planned || f.age >= params.work_age) continue;
            const Person& p = all[id - 1];
            const bool bedridden = with_needs(id) && in_bed(id);
            const bool with_mother = same_home_alive(p.mother, p.home) && !bedridden;
            const bool nursing = with_mother && today - p.birth_day < params.nursing_days;
            for (std::size_t s = 0; s < kSlots; ++s) {
                SlotPlan& slot = plans_[id - 1][s];
                PersonId& minder = minder_[id - 1][s];
                const auto here = [&](PersonId who) {
                    const SlotPlan& theirs = plans_[who - 1][s];
                    return theirs.activity != kNone && theirs.place == slot.place;
                };
                // QA 0082 (2): the child the led person said she would mind goes with her if she is
                // minding at home (in the second pass, even if someone of its house was with it).
                const bool promised = s != kEvening && !nursing && !bedridden && promised_child(id, s) &&
                                      all[minding_led - 1].home == p.home && facts[minding_led].planned &&
                                      facts[minding_led].age >= params.minding_age && !(with_needs(minding_led) && in_bed(minding_led)) &&
                                      plans_[minding_led - 1][s].activity != kNone &&
                                      (!repair || (plans_[minding_led - 1][s].activity == care_activity_ &&
                                                   plans_[minding_led - 1][s].place == kHome));
                if (repair && s != kEvening && !nursing && minder != kNobody && here(minder) && (!promised || minder == minding_led)) continue;
                slot.activity = kRest;
                slot.place = kHome;
                minder = kNobody;
                if (s == kEvening || nursing) {
                    // P1830: the evening of the assembly, a child without its mother there goes where its house
                    // is: home if someone of it stays, else the croa with them.
                    if (s == kEvening && assembly_evening && all[id - 1].home == mourning_castro &&
                        (!with_mother || plans_[p.mother - 1][s].activity == kNone)) {
                        bool home = false;
                        bool in_croa = false;
                        for (const PersonId m : families[f.family].members) {
                            if (m == id || !facts[m].planned || facts[m].age < params.minding_age) continue;
                            const SlotPlan& theirs = plans_[m - 1][s];
                            home = home || (theirs.activity != kNone && theirs.place == kHome);
                            in_croa = in_croa || (theirs.activity != kNone && theirs.place == croa_place_);
                        }
                        if (!home && in_croa) slot.place = croa_place_;
                        continue;
                    }
                    if (!with_mother) continue;
                    const SlotPlan& hers = plans_[p.mother - 1][s];
                    if (hers.activity != kNone && data_.places[hers.place].near_home) slot.place = hers.place;
                    // P1587: a baby at the breast goes with its mother out to the rite.
                    if (nursing && hers.activity == mourn_activity_ && hers.place == out_place_) slot.place = out_place_;
                    if (nursing && hers.activity != kNone && hers.place == slot.place) minder = p.mother;
                    if (!nursing || minder != kNobody) continue;
                }
                const Family& family = families[f.family];
                const auto able = [&](PersonId m) {
                    return m != id && facts[m].planned && facts[m].age >= params.minding_age &&
                           !(with_needs(m) && in_bed(m)) && plans_[m - 1][s].activity != kNone;
                };
                // a) at home or in the croa, b) near home: who of them minds it
                // is a grandmother first, then a sibling or cousin up to
                // edad_cuida_hermanos_hasta, then the others and the mother
                // last (ties by id): the mother is free to work while someone
                // else is with the child (P505, Q3).
                const auto rank_of = [&](PersonId m) {
                    const bool grandmother = (p.mother != kNobody && all[p.mother - 1].mother == m) ||
                                             (p.father != kNobody && all[p.father - 1].mother == m);
                    if (grandmother) return 0;
                    if (facts[m].age <= params.sibling_minding_age) return 1;
                    return m == p.mother ? 3 : 2;
                };
                const auto first_of_house = [&](std::size_t variant) {
                    PersonId best = kNobody;
                    for (const PersonId m : family.members) {
                        if (!able(m) || !mind_fits(variant, plans_[m - 1][s].place)) continue;
                        if (best == kNobody || rank_of(m) < rank_of(best)) best = m;
                    }
                    return best;
                };
                // The same choice from the first able members kept for a big house
                // (members in id order: the first is the lowest id). A grandmother of
                // the child; else the first up to edad_cuida_hermanos_hasta; else the
                // first older one who is not the mother; else the mother.
                const auto first_of_big_house = [&](std::size_t variant) {
                    const MindFirst& c = mind_first(f.family, s, variant);
                    const auto qualifies = [&](PersonId m) {
                        return m != kNobody && facts[m].planned && facts[m].family == f.family && able(m) &&
                               mind_fits(variant, plans_[m - 1][s].place);
                    };
                    PersonId best = kNobody;
                    for (const PersonId parent : {p.mother, p.father}) {
                        const PersonId grandmother = parent != kNobody ? all[parent - 1].mother : kNobody;
                        if (qualifies(grandmother) && (best == kNobody || grandmother < best)) best = grandmother;
                    }
                    if (best != kNobody) return best;
                    for (const PersonId m : c.young) {
                        if (m != kNobody && m != id) return m;
                    }
                    for (const PersonId m : c.old) {
                        if (m != kNobody && m != id && m != p.mother) return m;
                    }
                    return qualifies(p.mother) && facts[p.mother].age > params.sibling_minding_age ? p.mother : kNobody;
                };
                const auto first_able = [&](std::size_t variant) {
                    if (!mind_fast || family.members.size() < kMindBigHouse) return first_of_house(variant);
                    const PersonId fast = first_of_big_house(variant);
                    assert(fast == first_of_house(variant));  // ADR 0029: debug compares with the walk
                    return fast;
                };
                // QA 0082 (2): the child the led person said she would mind is with her in
                // that slot, not with whoever of its house; the house keeps its hand.
                if (promised) {
                    slot.place = kHome;
                    minder = minding_led;
                    continue;
                }
                // A child ill in bed stays home: only someone at home is with it.
                PersonId who = first_able(bedridden ? kFitsHome : kFitsHomeCroa);
                if (who == kNobody && !bedridden) who = first_able(kFitsNearHome);
                if (who != kNobody) {
                    slot.place = plans_[who - 1][s].place;
                    minder = who;
                    continue;
                }
                // c) kin of another house, at home.
                const auto kin_minder = [&]() {
                    if (!minding_descendants) minding_descendants.emplace(all);
                    const Ancestry mine(people, id, Ancestry::kMaxDepth);
                    minding_descendants->kin_of(mine, 3, minding_kin);
                    for (const PersonId k : minding_kin) {
                        const Facts& kf = facts[k];
                        if (k == id || all[k - 1].sex != Sex::Female || !able(k) || kf.family == f.family ||
                            all[k - 1].home != p.home ||
                            (plans_[k - 1][s].place != kHome && (bedridden || plans_[k - 1][s].place != croa))) {
                            continue;
                        }
                        const std::optional<Kinship> link = kinship(mine, Ancestry(people, k, Ancestry::kMaxDepth));
                        if (!link || link->up_a + link->up_b > 3 || link->up_b > link->up_a) continue;  // elder kin only
                        return k;
                    }
                    return kNobody;
                };
                // P728: nobody of another house minds the children of a house set
                // aside, unless nobody of the house can (then c) goes last; Iria, 18-12).
                const bool aside = conflicts_ != nullptr && conflicts_->set_aside(id);
                if (!aside) who = kin_minder();
                if (who != kNobody) {
                    slot.place = plans_[who - 1][s].place;
                    minder = who;
                    continue;
                }
                // P1587: the morning of its rite, a house leaves its children with a neighbour at
                // home (an adult of another house, a woman first, the eldest) before calling one
                // of its own back from the rite.
                if (s == kMorning && !rite_today.empty() && std::binary_search(rite_today.begin(), rite_today.end(), household_[id - 1])) {
                    PersonId neighbour = kNobody;
                    for (const PersonId m : people.living()) {
                        const Facts& mf = facts[m];
                        if (!mf.planned || mf.family == f.family || all[m - 1].home != p.home || mf.age < params.adult_age || !able(m) ||
                            plans_[m - 1][s].place != kHome || (!in_mourning.empty() && in_mourning[m] != 0)) {
                            continue;
                        }
                        const auto rank = [&](PersonId q) { return std::tuple{all[q - 1].sex == Sex::Female ? 0 : 1, all[q - 1].birth_day, q}; };
                        if (neighbour == kNobody || rank(m) < rank(neighbour)) neighbour = m;
                    }
                    if (neighbour != kNobody) {
                        slot.place = kHome;
                        minder = neighbour;
                        continue;
                    }
                    // Nobody at home: a neighbour leaves a task that can wait (her free choice) to mind it.
                    for (const PersonId m : people.living()) {
                        const Facts& mf = facts[m];
                        if (!mf.planned || mf.family == f.family || all[m - 1].home != p.home || mf.age < params.adult_age || !able(m) ||
                            !has_slot(free_[m - 1], s) || (!in_mourning.empty() && in_mourning[m] != 0) || care_activity_ == kNone) {
                            continue;
                        }
                        const auto rank = [&](PersonId q) { return std::tuple{all[q - 1].sex == Sex::Female ? 0 : 1, all[q - 1].birth_day, q}; };
                        if (neighbour == kNobody || rank(m) < rank(neighbour)) neighbour = m;
                    }
                    if (neighbour != kNobody) {
                        SlotPlan& theirs = plans_[neighbour - 1][s];
                        if (rain_moved_[neighbour - 1][s] == kNone) rain_moved_[neighbour - 1][s] = theirs.activity;
                        theirs.activity = care_activity_;
                        theirs.place = kHome;
                        theirs.secondary = kRest;
                        free_[neighbour - 1] = static_cast<std::uint8_t>(free_[neighbour - 1] & ~(1U << s));
                        if (!zone_tag_.empty() && zone_tag_[neighbour - 1][s] != 0) {
                            ZoneSlotDay& zd = zone_day_[zone_tag_[neighbour - 1][s] - 1][s];
                            if (zd.got > 0) --zd.got;
                            zone_tag_[neighbour - 1][s] = 0;
                        }
                        slot.place = kHome;
                        minder = neighbour;
                        continue;
                    }
                }
                // d) someone of the house to "cuidar" at home (never the led person's ordered slot).
                if (care_activity_ == kNone) continue;
                const auto ordered = [&](PersonId m) {
                    return std::any_of(slot_orders_.begin(), slot_orders_.end(),
                                       [&](const SlotOrder& o) { return o.id == m && o.slot == s; }) &&
                           orders_day_ == today;
                };
                // The herding turn goes on if anyone else can stay (the feast of the first pastures).
                const Activity& care = data_.activities[care_activity_];
                const auto choose = [&](bool herders) {
                    const auto may = [&](PersonId m) {
                        // Herders and people a zone took (ADR 0055) stay only if nobody else can.
                        return able(m) && !ordered(m) &&
                               (herders || (plans_[m - 1][s].activity != herd_activity_ &&
                                            (zone_tag_.empty() || s == kEvening || zone_tag_[m - 1][s] == 0)));
                    };
                    candidates.clear();
                    candidate_weights.clear();
                    for (const PersonId m : family.members) {
                        if (!may(m) || facts[m].age > params.sibling_minding_age) continue;
                        candidates.push_back(m);
                        candidate_weights.push_back(std::max(score(m, care), Fixed::lit(0.01)));
                    }
                    if (!candidates.empty()) {
                        Rng rng = world.stream(stream_key(kPurposeMinding, id, static_cast<std::uint64_t>(today) * 4 + s));
                        const std::size_t i = pick_weighted(candidate_weights, rng);
                        return candidates[i < candidates.size() ? i : 0];
                    }
                    PersonId best = kNobody;
                    for (const PersonId m : family.members) {
                        if (!may(m) || m == p.mother) continue;
                        if (best == kNobody || facts[m].strength < facts[best].strength) best = m;
                    }
                    if (best == kNobody && with_mother && may(p.mother)) best = p.mother;
                    return best;
                };
                who = choose(false);
                if (who == kNobody && feast != nullptr) {
                    // A feast gathers the castro in the croa: the child stays with the gathering
                    // rather than keeping a herder of the turn at home (rare: a house whose only
                    // one of edad_cuida_ninos or more takes the cattle out).
                    for (const PersonId m : people.living()) {
                        if (facts[m].planned && all[m - 1].home == p.home && facts[m].age >= params.adult_age &&
                            able(m) && plans_[m - 1][s].place == croa) {
                            slot.place = croa;
                            minder = m;
                            break;
                        }
                    }
                    if (minder != kNobody) continue;
                }
                if (who == kNobody) who = choose(true);
                if (who == kNobody && aside) {
                    who = kin_minder();
                    if (who != kNobody) {
                        slot.place = plans_[who - 1][s].place;
                        minder = who;
                        continue;
                    }
                }
                if (who == kNobody) {
                    // e) Nobody able: someone of the house in bed at home is
                    // still with the child (an ill mother, a grandmother).
                    for (const PersonId m : family.members) {
                        if (m != id && facts[m].planned && facts[m].age >= params.minding_age &&
                            plans_[m - 1][s].activity != kNone && plans_[m - 1][s].place == kHome) {
                            minder = m;
                            break;
                        }
                    }
                    continue;
                }
                if (repair) remember_expected(who);
                SlotPlan& theirs = plans_[who - 1][s];
                if (rain_moved_[who - 1][s] == kNone && theirs.activity != care_activity_) rain_moved_[who - 1][s] = theirs.activity;
                theirs.activity = care_activity_;
                theirs.place = kHome;
                theirs.secondary = kRest;
                mind_forget(f.family, s);
                free_[who - 1] = static_cast<std::uint8_t>(free_[who - 1] & ~(1U << s));
                if (!zone_tag_.empty() && s != kEvening && zone_tag_[who - 1][s] != 0) {
                    // The zone loses the one who stays to mind the child.
                    ZoneSlotDay& zd = zone_day_[zone_tag_[who - 1][s] - 1][s];
                    if (zd.got > 0) --zd.got;
                    zone_tag_[who - 1][s] = 0;
                }
                minder = who;
                // The children already with them go home with them.
                for (const PersonId c : family.members) {
                    if (c != id && minder_[c - 1][s] == who) plans_[c - 1][s].place = kHome;
                }
            }
        }
    };
    // ---- P1546: the evening of the first day of a house's mourning, at its
    // door ("reunirse" at home, wake_ names the house): the dead's kin of other
    // houses of wake_age or more (kinship up to wake_kinship generations in
    // all, P1175), each to the dead nearest to them if two houses start the
    // same day; then one person of every other house that sent none (who heads
    // it, or else its eldest adult who can), to the door with fewest people
    // while one has fewer than 3, else to the house in mourning with most
    // people; a door still under 3 takes whoever else can, the eldest first
    // (P1584). Only who has the evening free (the cooking and the watch stay),
    // never in bed, out with a party, lying in nor in their own mourning. On a
    // feast day the gathering of the feast goes to the door too (P1585).
    // P1548: the evening after a birth, the kin of the child of wake_age or
    // more of other houses gather in the mother's house (birth_visit_), unless
    // that house is in mourning or the child or the mother died.
    std::vector<std::pair<PersonId, PersonId>> births;  // (child, the mother's house today)
    if (gather_activity_ != kNone && mourning_castro != kNoSettlement && params.mourning_days > 0) {
        for (const Event& e : world.events().between(today - 1, today - 1)) {
            if (e.kind != event_kind::kBirth || e.subject == kNobody || e.subject > all.size() || e.object == kNobody ||
                e.object > all.size()) {
                continue;
            }
            const auto child = static_cast<PersonId>(e.subject);
            const auto mother = static_cast<PersonId>(e.object);
            if (!facts[child].planned || !facts[mother].planned || all[child - 1].home != mourning_castro) continue;
            const PersonId house = household_[mother - 1];
            if (house == kNobody || house_mourning(house) != nullptr) continue;
            births.emplace_back(child, house);
        }
    }
    const bool any_wake =
        std::any_of(mourning_houses_.begin(), mourning_houses_.end(), [&](const MourningHouse& mh) { return mh.first == today; });
    if (gather_activity_ != kNone && mourning_castro != kNoSettlement && (any_wake || !births.empty())) {
        struct Wake {
            PersonId house = kNobody;
            PersonId dead = kNobody;
            std::size_t size = 0;
            std::size_t at_door = 0;
        };
        // One door per dead: if the death split its house (a widow who now keeps her own),
        // the part with most people (then the lower house; P1586).
        std::vector<Wake> wakes;
        for (const MourningHouse& mh : mourning_houses_) {
            if (mh.first != today || facts[mh.house].family >= families.size()) continue;
            const Wake w{mh.house, mh.dead, families[facts[mh.house].family].members.size(), 0};
            const auto same = std::find_if(wakes.begin(), wakes.end(), [&](const Wake& o) { return o.dead == w.dead; });
            if (same == wakes.end()) {
                wakes.push_back(w);
            } else if (w.size > same->size) {
                *same = w;
            }
        }
        wake_.assign(all.size(), kNobody);
        birth_visit_.assign(all.size(), kNobody);
        const auto can_go = [&](PersonId m) {
            const Facts& f = facts[m];
            if (!f.planned || all[m - 1].home != mourning_castro || f.lying_in || m == watcher_) return false;
            // A free evening, or the feast's gathering (the door before the feast, as the house in
            // mourning; in the croa, or at home if it rains).
            const SlotPlan& evening = plans_[m - 1][kEvening];
            const bool feast_evening = feast != nullptr && evening.activity == feast->activity;
            if ((!has_slot(free_[m - 1], kEvening) && !feast_evening) || evening.activity == chase_activity_) return false;
            if (house_mourning(household_[m - 1]) != nullptr) return false;
            if (with_needs(m) && in_bed(m)) return false;
            return !(defence && conflicts_->party_slots(m, today) != 0);
        };
        const auto send = [&](PersonId m, PersonId house, bool birth) {
            SlotPlan& evening = plans_[m - 1][kEvening];
            evening.activity = gather_activity_;
            evening.place = kHome;
            evening.secondary = kRest;
            free_[m - 1] = static_cast<std::uint8_t>(free_[m - 1] & ~(1U << kEvening));
            (birth ? birth_visit_ : wake_)[m - 1] = house;
        };
        // The kin, walking down from the ancestors (ADR 0041), once a day of a gathering.
        Descendants gather_descendants(all);
        std::vector<PersonId> kin;
        // (total, index, person) of everyone of wake_age or more of another house linked to `who`.
        const auto kin_of = [&](PersonId who, PersonId house, std::size_t index, std::vector<std::tuple<int, std::size_t, PersonId>>& out) {
            const Ancestry mine(people, who, Ancestry::kMaxDepth);
            gather_descendants.kin_of(mine, params.wake_kinship, kin);
            for (const PersonId k : kin) {
                if (k == kNobody || k > all.size() || all[k - 1].is_dead() || !facts[k].planned) continue;
                if (facts[k].age < params.wake_age || household_[k - 1] == house || !can_go(k)) continue;
                const std::optional<Kinship> link = kinship(mine, Ancestry(people, k, Ancestry::kMaxDepth));
                if (!link || link->up_a + link->up_b > params.wake_kinship) continue;
                out.emplace_back(link->up_a + link->up_b, index, k);
            }
        };
        std::vector<std::tuple<int, std::size_t, PersonId>> nearest;
        for (std::size_t w = 0; w < wakes.size(); ++w) kin_of(wakes[w].dead, wakes[w].house, w, nearest);
        // The nearest dead first; on a tie, the house with more people, then the lower house.
        std::sort(nearest.begin(), nearest.end(), [&](const auto& a, const auto& b) {
            if (std::get<2>(a) != std::get<2>(b)) return std::get<2>(a) < std::get<2>(b);
            if (std::get<0>(a) != std::get<0>(b)) return std::get<0>(a) < std::get<0>(b);
            const Wake& wa = wakes[std::get<1>(a)];
            const Wake& wb = wakes[std::get<1>(b)];
            return wa.size != wb.size ? wa.size > wb.size : wa.house < wb.house;
        });
        std::vector<PersonId> sent_houses;
        for (std::size_t i = 0; i < nearest.size(); ++i) {
            const PersonId k = std::get<2>(nearest[i]);
            if (i > 0 && std::get<2>(nearest[i - 1]) == k) continue;
            Wake& w = wakes[std::get<1>(nearest[i])];
            send(k, w.house, false);
            ++w.at_door;
            sent_houses.push_back(household_[k - 1]);
        }
        std::sort(sent_houses.begin(), sent_houses.end());
        // The door the next one goes to (P1584): the one with fewest people while one has
        // fewer than 3; then the house in mourning with most people.
        constexpr std::size_t kDoorMin = 3;
        const auto next_door = [&]() -> Wake* {
            Wake* best = nullptr;
            const bool short_door = std::any_of(wakes.begin(), wakes.end(), [&](const Wake& w) { return w.at_door < kDoorMin; });
            for (Wake& w : wakes) {
                if (best == nullptr) {
                    best = &w;
                    continue;
                }
                const bool better = short_door ? (w.at_door < best->at_door || (w.at_door == best->at_door && w.size > best->size))
                                               : w.size > best->size;
                if (better) best = &w;
            }
            return best;
        };
        for (const Family& family : families) {
            if (wakes.empty()) break;
            if (family.home != mourning_castro || family.members.empty()) continue;
            const PersonId house = family.members.front();
            if (house_mourning(house) != nullptr || std::binary_search(sent_houses.begin(), sent_houses.end(), house)) continue;
            const PersonId head = assembly_->head_of(world, family.members, today);
            PersonId who = head != kNobody && facts[head].age >= params.adult_age && can_go(head) ? head : kNobody;
            // Else the eldest adult who can (the lower id among equals).
            for (const PersonId m : family.members) {
                if (head != kNobody && who == head) break;
                if (facts[m].age < params.adult_age || !can_go(m)) continue;
                if (who == kNobody || all[m - 1].birth_day < all[who - 1].birth_day) who = m;
            }
            if (who == kNobody) continue;
            Wake* door = next_door();
            send(who, door->house, false);
            ++door->at_door;
        }
        // A door still under 3: whoever else can, the eldest adults first (P1584).
        if (std::any_of(wakes.begin(), wakes.end(), [&](const Wake& w) { return w.at_door < kDoorMin; })) {
            std::vector<std::pair<std::int64_t, PersonId>> spare;  // (birth day, person)
            for (const PersonId m : people.living()) {
                if (facts[m].planned && facts[m].age >= params.adult_age && can_go(m)) spare.emplace_back(all[m - 1].birth_day, m);
            }
            std::sort(spare.begin(), spare.end());
            for (const auto& [born, m] : spare) {
                Wake* door = next_door();
                if (door->at_door >= kDoorMin) break;
                send(m, door->house, false);
                ++door->at_door;
            }
        }
        // P1548: the kin of a child born yesterday, in its mother's house.
        for (std::size_t b = 0; b < births.size(); ++b) {
            std::vector<std::tuple<int, std::size_t, PersonId>> visitors;
            kin_of(births[b].first, births[b].second, b, visitors);
            std::sort(visitors.begin(), visitors.end(), [](const auto& a, const auto& c) { return std::get<2>(a) < std::get<2>(c); });
            for (const auto& v : visitors) {
                if (can_go(std::get<2>(v))) send(std::get<2>(v), births[b].second, true);
            }
        }
    }

    // ---- ADR 0104 (P1840): the meeting of a dispute you mediated or settled today, in the
    // evening at the door of who mediates (the eldest head of a house outside it; with none,
    // in the croa): who mediates, the two heads (else the eldest adult of the house who can)
    // and up to two adults more of each house, the eldest first. Only who has the evening
    // free, never in bed, lying in, out with a party nor in mourning; the children, after.
    if (conflicts_ != nullptr && conflicts_->enabled() && gather_activity_ != kNone && assembly_ != nullptr) {
        const std::vector<ConflictSystem::PleaMeeting> meets = conflicts_->meetings(today);
        if (!meets.empty()) {
            plea_meet_.assign(all.size(), kNobody);
            plea_along_.assign(all.size(), kNobody);
            const SettlementId castro = conflicts_->settlement();
            const auto can_meet = [&](PersonId m) {
                if (m == kNobody || m > all.size() || all[m - 1].is_dead()) return false;
                const Facts& f = facts[m];
                if (!f.planned || all[m - 1].home != castro || f.lying_in || m == watcher_) return false;
                if (!has_slot(free_[m - 1], kEvening) || plea_meet_[m - 1] != kNobody) return false;
                if (house_mourning(household_[m - 1]) != nullptr) return false;
                if (with_needs(m) && in_bed(m)) return false;
                return !(defence && conflicts_->party_slots(m, today) != 0);
            };
            const auto send = [&](PersonId m, PersonId at) {
                SlotPlan& evening = plans_[m - 1][kEvening];
                evening.activity = gather_activity_;
                evening.place = at != kNobody ? kHome : croa_place_ != kNone ? croa_place_ : kHome;
                evening.secondary = kRest;
                free_[m - 1] = static_cast<std::uint8_t>(free_[m - 1] & ~(1U << kEvening));
                plea_meet_[m - 1] = at != kNobody ? at : household_[m - 1];
            };
            for (const ConflictSystem::PleaMeeting& meet : meets) {
                const bool host_here = meet.host != kNobody && meet.host <= all.size() && !all[meet.host - 1].is_dead() &&
                                       facts[meet.host].planned && all[meet.host - 1].home == castro;
                const PersonId at = host_here ? household_[meet.host - 1] : kNobody;
                if (host_here && can_meet(meet.host)) send(meet.host, at);
                for (const PersonId side : {meet.house, meet.accused}) {
                    if (side == kNobody || side > all.size() || all[side - 1].is_dead() || !facts[side].planned ||
                        facts[side].family >= families.size()) {
                        continue;
                    }
                    const std::vector<PersonId>& members = families[facts[side].family].members;
                    std::vector<PersonId> adults;
                    for (const PersonId m : members) {
                        if (facts[m].age >= params.adult_age && can_meet(m)) adults.push_back(m);
                    }
                    std::sort(adults.begin(), adults.end(), [&](PersonId x, PersonId y) {
                        return all[x - 1].birth_day != all[y - 1].birth_day ? all[x - 1].birth_day < all[y - 1].birth_day : x < y;
                    });
                    const PersonId head = assembly_->head_of(world, members, today);
                    const auto it = std::find(adults.begin(), adults.end(), head);
                    if (it != adults.end()) std::rotate(adults.begin(), it, std::next(it));  // the head first
                    // With small children at home, one adult of the house who was there stays with them (P505).
                    std::size_t at_home = 0;
                    bool small = false;
                    for (const PersonId m : members) {
                        small = small || facts[m].age < params.work_age;
                        at_home += facts[m].age >= params.adult_age && plans_[m - 1][kEvening].place == kHome ? 1U : 0U;
                    }
                    std::size_t cap = std::min<std::size_t>(3, adults.size());
                    if (small && at_home <= cap && cap > 1) cap = at_home > 1 ? at_home - 1 : 1;
                    for (std::size_t i = 0; i < cap; ++i) send(adults[i], at);
                    // The small children go along when nobody of the house stays at home that evening (P505).
                    bool someone_home = false;
                    for (const PersonId m : members) {
                        if (facts[m].age >= params.adult_age && plea_meet_[m - 1] == kNobody && plans_[m - 1][kEvening].place == kHome &&
                            house_at(m, kEvening) == household_[m - 1]) {
                            someone_home = true;
                        }
                    }
                    if (someone_home || cap == 0) continue;
                    for (const PersonId m : members) {
                        if (facts[m].age >= params.work_age || plans_[m - 1][kEvening].place != kHome) continue;
                        if (at == kNobody && croa_place_ != kNone) plans_[m - 1][kEvening].place = croa_place_;
                        plea_along_[m - 1] = at != kNobody ? at : household_[m - 1];
                    }
                }
            }
        }
    }

    mind_children(false);

    // ---- the led person, on top of everyone's plan (P385); her routines
    // (order 605, ADR 0053) count as orders of the day for the slots without one.
    if (life_ != nullptr && life_->led() != kNobody && life_->led() <= plans_.size()) {
        if (orders_day_ != today) {
            slot_orders_.clear();
            talk_orders_.clear();
            orders_day_ = today;
        }
        const PersonId led = life_->led();
        for (std::size_t s = 0; s < kSlots; ++s) {
            // A promise of a chat (M2, conversacion.md §7.3) is what the routine does that slot.
            LifeSystem::Routine r = life_->routines()[s];
            if (const LifeSystem::Promise* pr = life_->promise_in(today, s); pr != nullptr) {
                r = LifeSystem::Routine{pr->activity, pr->place, today};
            }
            if (r.activity == kNone || r.since > today || plans_[led - 1][s].activity == kNone) continue;
            const bool ordered = std::any_of(slot_orders_.begin(), slot_orders_.end(),
                                             [&](const SlotOrder& o) { return o.id == led && o.slot == s; });
            if (ordered || check_slot(world, led, s, r.activity, r.place) != slot_check::kOk) continue;
            slot_orders_.push_back(SlotOrder{led, static_cast<std::uint8_t>(s), r.activity, r.place});
        }
    }
    if (orders_day_ == today && (!slot_orders_.empty() || !talk_orders_.empty())) {
        apply_person_orders(world);
        mind_children(true);
    }
    // QA 0082 (2): however her slot came to be «cuidar» at home (her promise, or her own house
    // drafted her for another child), the child she promised to mind is with her.
    if (minding_ && minding_led != kNobody && care_activity_ != kNone) {
        for (std::size_t s = 0; s < kEvening; ++s) {
            const LifeSystem::Promise* pr = mind_promise(today, s);
            const SlotPlan& hers = plans_[minding_led - 1][s];
            if (pr == nullptr || pr->visit == kNobody || pr->visit > plans_.size() ||
                hers.activity != care_activity_ || hers.place != kHome) {
                continue;
            }
            const PersonId child = pr->visit;
            const Facts& cf = facts[child];
            const Person& c = all[child - 1];
            if (!cf.planned || cf.age >= params.work_age || c.home != all[minding_led - 1].home ||
                (with_needs(child) && needs_->bedridden(child)) ||
                (same_home_alive(c.mother, c.home) && today - c.birth_day < params.nursing_days)) {
                continue;
            }
            plans_[child - 1][s].activity = kRest;
            plans_[child - 1][s].place = kHome;
            minder_[child - 1][s] = minding_led;
        }
    }
    // P1629, P1630 (Roi): the day of a death (known at dawn: the demography kills at the start of
    // the day), the house of the dead does nothing «meanwhile» (P1588 from that day), and its
    // «cuidar» at home stays only with a living child in its charge that slot (minder_of) or
    // someone in bed it cares for; else the slot is at home, without a task.
    if (!mourners_.empty() && care_activity_ != kNone) {
        std::vector<std::uint8_t> charge;  // by person, a bit per slot
        for (const Mourner& m : mourners_) {
            if (m.first != today + 1 || m.person > plans_.size() || !facts[m.person].planned) continue;
            if (charge.empty()) {
                charge.assign(all.size() + 1, 0);
                for (const PersonId id : people.living()) {
                    for (std::size_t s = 0; s < kSlots; ++s) {
                        const PersonId by = id <= minder_.size() ? minder_[id - 1][s] : kNobody;
                        if (by != kNobody && by <= all.size()) charge[by] = static_cast<std::uint8_t>(charge[by] | (1U << s));
                    }
                    const PersonId carer = id <= carer_.size() ? carer_[id - 1] : kNobody;
                    if (carer != kNobody && carer <= all.size()) charge[carer] = static_cast<std::uint8_t>((1U << kSlots) - 1);
                }
            }
            for (std::size_t s = 0; s < kSlots; ++s) {
                SlotPlan& slot = plans_[m.person - 1][s];
                slot.secondary = kRest;
                if (slot.activity == care_activity_ && slot.place == kHome && !has_slot(charge[m.person], s)) slot.activity = kRest;
            }
        }
    }
    // P1546: who is not at the door after all (the led person's evening) is
    // at home; a small child resting where its mother is goes with her.
    for (std::vector<PersonId>* gathering : {&wake_, &birth_visit_}) {
        std::vector<PersonId>& at = *gathering;
        if (at.empty()) continue;
        for (const PersonId id : people.living()) {
            if (at[id - 1] != kNobody && plans_[id - 1][kEvening].activity != gather_activity_) at[id - 1] = kNobody;
        }
        for (const PersonId id : people.living()) {
            const Person& child = all[id - 1];
            if (!facts[id].planned || facts[id].age >= params.work_age || !same_home_alive(child.mother, child.home)) continue;
            const SlotPlan& mine = plans_[id - 1][kEvening];
            if (at[child.mother - 1] == kNobody || mine.activity == kNone || mine.place != kHome || (with_needs(id) && in_bed(id))) continue;
            at[id - 1] = at[child.mother - 1];
        }
    }
}

PersonId AgendaSystem::house_at_death(PersonId dead) const noexcept {
    for (const auto& [who, house] : dead_houses_) {
        if (who == dead) return house;
    }
    return kNobody;
}

void AgendaSystem::capture_deaths(const World& world, std::int64_t today) {
    const AgendaParams& params = data_.params;
    if (params.mourning_days <= 0 || mourn_activity_ == kNone) {
        mourners_.clear();
        return;
    }
    const std::span<const Person> all = world.people().all();
    // What is over (the last day passed, dead or gone) is forgotten; the
    // harvest ends a mourning past its first dias_duelo_faena days (P854, D3).
    const bool harvest = harvest_day(world.date().day_of_year);
    std::erase_if(mourners_, [&](const Mourner& m) {
        return m.last < today || m.person > all.size() || all[m.person - 1].is_dead() || m.dead > all.size() ||
               (harvest && m.first <= today && today - m.first >= params.mourning_harvest_days);
    });
    const SettlementId castro = assembly_ != nullptr ? assembly_->player_settlement() : kNoSettlement;
    if (castro == kNoSettlement || planned_day_ < 0 || planned_day_ > today || household_.empty()) return;
    for (const Event& e : world.events().between(planned_day_, today)) {
        if (e.kind != event_kind::kDeath || e.subject == kNobody || e.subject > household_.size()) continue;
        const PersonId dead = e.subject;
        // In the last plan: dead after it (on its day) or today before this one.
        // Who died before the last plan has no house in it (counted then).
        const PersonId house = house_at_death(dead);  // P1601: one definition
        if (house == kNobody || all[dead - 1].home != castro) continue;
        const std::int64_t first = e.day + 1;
        const auto doy = static_cast<std::int32_t>(
            ((world.date().day_of_year + (first - today)) % kDaysPerYear + kDaysPerYear) % kDaysPerYear);
        const std::int32_t days = harvest_day(doy) ? params.mourning_harvest_days : params.mourning_days;
        if (days <= 0) continue;
        const std::int64_t last = first + days - 1;
        for (const PersonId id : world.people().living()) {
            if (id > household_.size() || household_[id - 1] != house || all[id - 1].home != castro) continue;
            if (People::age_years(all[id - 1], first) < params.work_age) continue;
            const auto it = std::lower_bound(mourners_.begin(), mourners_.end(), id,
                                             [](const Mourner& m, PersonId p) { return m.person < p; });
            if (it != mourners_.end() && it->person == id) {
                if (it->dead == dead) continue;  // already counted
                // Two deaths that overlap: until the end of the last one; the rite of the new one.
                it->last = std::max(it->last, last);
                if (first > it->first) {
                    it->first = first;
                    it->dead = dead;
                }
                continue;
            }
            mourners_.insert(it, Mourner{id, dead, first, last});
        }
    }
}

void AgendaSystem::rebuild_mourning_houses(const World& world) {
    mourning_houses_.clear();
    const std::int64_t day = planned_day_;
    const std::span<const Person> all = world.people().all();
    for (const Mourner& m : mourners_) {
        if (m.first > day || m.last < day || m.person > household_.size() || m.person > all.size() || m.dead > all.size() ||
            all[m.person - 1].is_dead()) {
            continue;
        }
        const PersonId house = household_[m.person - 1];
        if (house == kNobody) continue;
        const auto it = std::lower_bound(mourning_houses_.begin(), mourning_houses_.end(), house,
                                         [](const MourningHouse& h, PersonId p) { return h.house < p; });
        if (it == mourning_houses_.end() || it->house != house) {
            mourning_houses_.insert(it, MourningHouse{house, m.dead, m.first, m.last});
            continue;
        }
        it->last = std::max(it->last, m.last);
        if (m.first > it->first) {
            it->first = m.first;
            it->dead = m.dead;
        }
    }
}

const AgendaSystem::Mourner* AgendaSystem::mourning(PersonId id, std::int64_t day) const noexcept {
    const auto it = std::lower_bound(mourners_.begin(), mourners_.end(), id,
                                     [](const Mourner& m, PersonId p) { return m.person < p; });
    return it != mourners_.end() && it->person == id && it->first <= day && day <= it->last ? &*it : nullptr;
}

const AgendaSystem::MourningHouse* AgendaSystem::house_mourning(PersonId house) const noexcept {
    const auto it = std::lower_bound(mourning_houses_.begin(), mourning_houses_.end(), house,
                                     [](const MourningHouse& h, PersonId p) { return h.house < p; });
    return it != mourning_houses_.end() && it->house == house && house != kNobody ? &*it : nullptr;
}

bool AgendaSystem::slot_free(PersonId id, std::size_t slot) const noexcept {
    return id != kNobody && id <= free_.size() && slot < kSlots && has_slot(free_[id - 1], slot);
}

PersonId AgendaSystem::wake_of(PersonId id) const noexcept {
    return id == kNobody || id > wake_.size() ? kNobody : wake_[id - 1];
}

PersonId AgendaSystem::birth_visit_of(PersonId id) const noexcept {
    return id == kNobody || id > birth_visit_.size() ? kNobody : birth_visit_[id - 1];
}

PersonId AgendaSystem::plea_meet_of(PersonId id) const noexcept {
    return id == kNobody || id > plea_meet_.size() ? kNobody : plea_meet_[id - 1];
}

PersonId AgendaSystem::plea_along_of(PersonId id) const noexcept {
    return id == kNobody || id > plea_along_.size() ? kNobody : plea_along_[id - 1];
}

bool AgendaSystem::harvest_day(std::int32_t day_of_year) const noexcept {
    const std::int32_t month = month_of(day_of_year);
    if (month < 6 || month > 8 || reap_activity_ == kNone) return false;
    const Activity& reap = data_.activities[reap_activity_];
    return std::any_of(reap.variants.begin(), reap.variants.end(), [&](const ActivityVariant& v) { return v.active_in(month); });
}

void AgendaSystem::on_day(World& world) {
    if (enabled_) {
        plan_today(world);
        for (const PendingEvent& e : pending_events_) world.record_event(e.kind, e.subject, e.object, e.value);
        pending_events_.clear();
    }
    slot_orders_.clear();
    talk_orders_.clear();
}

OrderResult AgendaSystem::on_order(World& world, const Order& order) {
    if (order.kind != order_kind::kPersonSlot && order.kind != order_kind::kPersonTalk) return OrderResult::not_mine();
    const std::int64_t today = world.days_elapsed();
    if (orders_day_ != today) {
        slot_orders_.clear();
        talk_orders_.clear();
        orders_day_ = today;
    }
    const std::span<const Person> all = world.people().all();
    const auto led = [&](PersonId id) {
        if (!enabled_ || id == kNobody || id > all.size()) return false;
        const Person& p = all[id - 1];
        return !p.is_dead() && p.home != kNoSettlement && People::age_years(p, today) >= data_.params.hearth_age;
    };
    if (!led(order.target)) return OrderResult::rejected(order_reason::kInvalidTarget);
    const std::array<std::int64_t, kOrderParams>& q = order.params;
    if (order.kind == order_kind::kPersonSlot) {
        if (q[0] < 0 || q[0] >= static_cast<std::int64_t>(kSlots) || q[1] < 0 ||
            q[1] >= static_cast<std::int64_t>(data_.activities.size()) || q[2] < 0 ||
            q[2] >= static_cast<std::int64_t>(data_.places.size()) || q[3] < 0 ||
            (q[3] & ~order_kind::kPersonSlotInSlot) > 24 * 60) {
            return OrderResult::rejected(order_reason::kInvalidParams);
        }
        const auto slot = static_cast<std::uint8_t>(q[0]);
        const auto activity = static_cast<std::uint8_t>(q[1]);
        const auto place = static_cast<std::uint8_t>(q[2]);
        if (check_slot(world, order.target, slot, activity, place) != slot_check::kOk) {
            return OrderResult::rejected(order_reason::kNotPossible);
        }
        // A later order for the same slot replaces the earlier one.
        std::erase_if(slot_orders_, [&](const SlotOrder& o) { return o.id == order.target && o.slot == slot; });
        slot_orders_.push_back(SlotOrder{order.target, slot, activity, place});
        return OrderResult::applied();
    }
    // 603: someone of the same castro, alive.
    const auto with = static_cast<std::uint64_t>(q[0]);
    if (q[0] <= 0 || with > all.size() || with == order.target || all[with - 1].is_dead() ||
        all[with - 1].home != all[order.target - 1].home) {
        return OrderResult::rejected(order_reason::kInvalidTarget);
    }
    if ((q[1] != talk_code::kHowAreYou && q[1] != talk_code::kHelp && q[1] != talk_code::kCareForMe) || q[2] < 0 ||
        q[2] >= static_cast<std::int64_t>(kSlots) || q[3] != 0) {
        return OrderResult::rejected(order_reason::kInvalidParams);
    }
    talk_orders_.push_back(TalkOrder{order.target, static_cast<PersonId>(with), static_cast<std::uint8_t>(q[1]),
                                     static_cast<std::uint8_t>(q[2])});
    return OrderResult::applied();
}

std::uint8_t AgendaSystem::check_slot(const World& world, PersonId id, std::size_t slot, std::uint8_t activity,
                                      std::uint8_t place) const {
    const std::span<const Person> all = world.people().all();
    if (!enabled_ || id == kNobody || id > all.size() || all[id - 1].is_dead() || all[id - 1].home == kNoSettlement) {
        return slot_check::kNobody;
    }
    if (slot >= kSlots || activity >= data_.activities.size() || place >= data_.places.size()) return slot_check::kSlot;
    const Activity& a = data_.activities[activity];
    const Person& p = all[id - 1];
    const std::int64_t today = world.days_elapsed();
    const AgendaParams& params = data_.params;
    if (!a.allowed_in(slot)) return slot_check::kSlot;
    if (People::age_years(p, today) < a.min_age) return slot_check::kAge;
    // Resting is possible anywhere (§12); anything else, where and when it is done.
    const std::int32_t month = month_of(world.date().day_of_year);
    if (activity != kRest) {
        const bool active = std::any_of(a.variants.begin(), a.variants.end(), [&](const ActivityVariant& v) {
            return v.place == place && v.active_in(month);
        });
        if (!active) {
            const bool there = std::any_of(a.variants.begin(), a.variants.end(),
                                           [&](const ActivityVariant& v) { return v.place == place; });
            return there ? slot_check::kSeason : slot_check::kPlace;
        }
    }
    // The same restrictions as for anyone: late pregnancy, a birth, a baby.
    bool near_home = false;
    bool no_strength = false;
    if (demography_ != nullptr && p.sex == Sex::Female) {
        const std::int64_t due = demography_->days_to_birth(id, today);
        if (due >= 0 && due <= params.late_pregnancy_days) near_home = no_strength = true;
        for (const PersonId child : world.people().children_of(id)) {
            const Person& c = all[child - 1];
            const std::int64_t days_old = today - c.birth_day;
            if (c.is_dead() || c.home != p.home || days_old >= params.nursing_days) continue;
            near_home = true;
            if (days_old < params.postpartum_days) no_strength = true;
        }
    }
    if (near_home && !data_.places[place].near_home) return slot_check::kNearHome;
    if (no_strength && a.effort == Effort::Strength) return slot_check::kStrength;
    return slot_check::kOk;
}

const SlotPlan* AgendaSystem::expected(PersonId id, std::size_t slot) const noexcept {
    if (slot >= kSlots) return nullptr;
    for (const Expected& e : expected_) {
        if (e.id == id) return e.plan[slot].activity == kNone ? nullptr : &e.plan[slot];
    }
    return plan(id, slot);
}

void AgendaSystem::remember_expected(PersonId id) {
    for (const Expected& e : expected_) {
        if (e.id == id) return;
    }
    expected_.push_back(Expected{id, plans_[id - 1]});
}

std::int32_t AgendaSystem::lying_in_days_of(const World& world, PersonId mother) const {
    const AgendaParams& params = data_.params;
    const PersonId house = household_of(mother);
    if (house == kNobody) return params.lying_in_days;
    const std::span<const Person> all = world.people().all();
    const std::int64_t today = world.days_elapsed();
    std::int32_t others = 0;
    for (const PersonId id : world.people().living()) {
        if (id == mother || household_of(id) != house) continue;
        const Person& p = all[id - 1];
        if (p.sex == Sex::Female && People::age_years(p, today) >= params.adult_age) ++others;
    }
    return lying_in_for(params, others);
}

// Who cares for the ill of the house of `member` after the orders (P414): a
// carer who left "cuidar" no longer counts, and whoever took it up does.
void AgendaSystem::recount_carer(const World& world, PersonId member) {
    const PersonId house = household_of(member);
    if (house == kNobody || needs_ == nullptr) return;
    std::vector<PersonId> members;
    for (const PersonId id : world.people().living()) {
        if (household_of(id) == house) members.push_back(id);
    }
    bool ill = false;
    for (const PersonId m : members) ill = ill || needs_->bedridden(m);
    if (!ill) return;
    PersonId carer = kNobody;
    for (const PersonId m : members) {
        for (std::size_t s = 0; s < kEvening && carer == kNobody; ++s) {
            const SlotPlan& slot = plans_[m - 1][s];
            if (slot.activity == care_activity_ && slot.place == kHome && !needs_->bedridden(m)) carer = m;
        }
    }
    for (const PersonId m : members) carer_[m - 1] = m == carer ? kNobody : carer;
}

void AgendaSystem::apply_person_orders(const World& world) {
    const std::span<const Person> all = world.people().all();
    const std::int64_t today = world.days_elapsed();
    std::vector<PersonId> touched;
    const auto put = [&](PersonId id, std::size_t s, std::uint8_t activity, std::uint8_t place) {
        remember_expected(id);
        SlotPlan& slot = plans_[id - 1][s];
        slot.activity = activity;
        slot.place = place;
        slot.secondary = kRest;
        free_[id - 1] = static_cast<std::uint8_t>(free_[id - 1] & ~(1U << s));
        touched.push_back(id);
    };
    std::optional<Rng> rng;
    const auto answer = [&](const TalkOrder& t) {
        const auto event = [&](std::uint32_t kind, std::int64_t value) {
            pending_events_.push_back(PendingEvent{kind, t.who, t.with, value});
        };
        const SlotPlan& mine = plans_[t.who - 1][t.slot];
        const SlotPlan& theirs = plans_[t.with - 1][t.slot];
        // Together: the same castro and place, and at home the same house (QA 3 of Uxía, 2).
        const bool present = mine.activity != kNone && theirs.activity != kNone && mine.place == theirs.place &&
                             all[t.who - 1].home == all[t.with - 1].home &&
                             (mine.place != kHome || household_of(t.who) == household_of(t.with));
        if (t.topic == talk_code::kHowAreYou) {
            std::uint8_t reaction = talk_code::kFine;
            if (!present) {
                reaction = talk_code::kAbsent;
            } else if (needs_ != nullptr && needs_->person(t.with) != nullptr) {
                const NeedsSystem::PersonNeeds* n = needs_->person(t.with);
                if (n->health != needs_code::kHealthy) {
                    reaction = talk_code::kIll;
                } else if (n->rest < needs_->data().params.level_tired) {
                    reaction = talk_code::kTired;
                }
            }
            event(event_kind::kConversation, t.topic | (std::int64_t{reaction} << 8));
            return;
        }
        // Help (§14) or "care for me" (§31): the next slot.
        std::uint8_t why = talk_code::kYes;
        const std::size_t next = std::size_t{t.slot} + 1;
        if (next >= kSlots) {
            why = talk_code::kNoLater;
        } else if (!present) {
            why = talk_code::kNotThere;
        } else if (People::age_years(all[t.with - 1], today) < data_.params.hearth_age) {
            why = talk_code::kTooYoung;
        } else if (needs_ != nullptr && (needs_->bedridden(t.with) ||
                                         (needs_->person(t.with) != nullptr &&
                                          needs_->person(t.with)->rest < needs_->data().params.level_exhausted))) {
            why = talk_code::kWornOut;
        } else if (!has_slot(free_[t.with - 1], next) && plans_[t.with - 1][next].activity != kRest) {
            why = talk_code::kFixedTask;
        } else {
            // Yes with 0.9 in the house, 0.6 for kin (<= 4 generations), 0.3 otherwise (P388).
            Fixed p = Fixed::lit(0.3);
            if (household_of(t.with) != kNobody && household_of(t.with) == household_of(t.who)) {
                p = Fixed::lit(0.9);
            } else {
                const std::optional<Kinship> k = kinship(world.people(), t.who, t.with, 3);
                if (k && k->up_a + k->up_b <= data_.params.max_host_kinship) p = Fixed::lit(0.6);
            }
            if (!rng) rng.emplace(world.stream(stream_key(kPurposeTalk, t.who, static_cast<std::uint64_t>(today))));
            if (!rng->chance(p)) why = talk_code::kRather;
        }
        event(event_kind::kHelpAsked, (why == talk_code::kYes ? 1 : 0) | (std::int64_t{why} << 8));
        if (why != talk_code::kYes) return;
        if (t.topic == talk_code::kCareForMe) {
            put(t.with, next, care_activity_ != kNone ? care_activity_ : kRest, kHome);
        } else {
            const SlotPlan& hers = plans_[t.who - 1][next];
            if (check_slot(world, t.with, next, hers.activity, hers.place) == slot_check::kOk) {
                put(t.with, next, hers.activity, hers.place);
            }
        }
    };
    for (std::size_t s = 0; s <= kSlots; ++s) {
        // The slot orders of slot s, then the talks of the slot before (whose
        // help goes to what she does in slot s, already decided).
        for (const SlotOrder& o : slot_orders_) {
            if (o.slot != s || plans_[o.id - 1][s].activity == kNone) continue;
            const SlotPlan before = plans_[o.id - 1][s];
            if (before.activity != kRest && (before.activity != o.activity || before.place != o.place)) {
                pending_events_.push_back(PendingEvent{event_kind::kSlotNeglected, o.id, static_cast<std::uint32_t>(s),
                                                       before.activity | (std::int64_t{o.activity} << 8)});
            }
            put(o.id, s, o.activity, o.place);
        }
        for (const TalkOrder& t : talk_orders_) {
            if (std::size_t{t.slot} + 1 == s || (s == kSlots && t.slot + 1U == kSlots)) {
                if (plans_[t.who - 1][t.slot].activity != kNone) answer(t);
            }
        }
    }
    // A carer who left the ill, or someone who took up caring (P414, §31).
    std::sort(touched.begin(), touched.end());
    touched.erase(std::unique(touched.begin(), touched.end()), touched.end());
    for (const PersonId id : touched) recount_carer(world, id);
}


PersonId AgendaSystem::host_of(PersonId id) const noexcept {
    return id == kNobody || id > host_.size() ? kNobody : host_[id - 1];
}

bool AgendaSystem::near_home_only(PersonId id) const noexcept {
    return id != kNobody && id <= near_home_.size() && near_home_[id - 1] != 0;
}

std::uint8_t AgendaSystem::moved_from(PersonId id, std::size_t slot) const noexcept {
    return id == kNobody || id > moved_.size() || slot >= kSlots ? kNone : moved_[id - 1][slot];
}

std::uint8_t AgendaSystem::rain_moved(PersonId id, std::size_t slot) const noexcept {
    return id == kNobody || id > rain_moved_.size() || slot >= kSlots ? kNone : rain_moved_[id - 1][slot];
}

void AgendaSystem::rebuild_households(const World& world) {
    if (!enabled_ || planned_day_ != world.days_elapsed()) {
        household_.clear();  // nothing of another world or day (kNobody until the next plan)
        mourning_houses_.clear();
        households_loaded_ = false;
        return;
    }
    // The houses of the plan came with the save (they hold who died after it,
    // whose house the mourning of tomorrow needs, P856): kept as they were.
    if (households_loaded_ && household_.size() <= world.people().size()) {
        household_.resize(world.people().size(), kNobody);
        rebuild_mourning_houses(world);
        return;
    }
    // As plan_today: each house is named by its first living member with a home.
    const std::vector<PersonId> house_of = provisional_households(world, data_.params, demography_, planned_day_);
    const std::span<const Person> all = world.people().all();
    household_.assign(all.size(), kNobody);
    std::vector<PersonId> first(all.size() + 1, kNobody);
    for (const PersonId id : world.people().living()) {
        if (all[id - 1].home == kNoSettlement) continue;
        PersonId& f = first[house_of[id - 1]];
        if (f == kNobody) f = id;
        household_[id - 1] = f;
    }
    rebuild_mourning_houses(world);
}

PersonId AgendaSystem::minder_of(PersonId id, std::size_t slot) const noexcept {
    return id == kNobody || id > minder_.size() || slot >= kSlots ? kNobody : minder_[id - 1][slot];
}

PersonId AgendaSystem::carer_of(PersonId id) const noexcept {
    return id == kNobody || id > carer_.size() ? kNobody : carer_[id - 1];
}

PersonId AgendaSystem::birth_attendant(PersonId mother) const noexcept {
    return mother == kNobody || mother > attendant_.size() ? kNobody : attendant_[mother - 1];
}

PersonId AgendaSystem::house_at(PersonId id, std::size_t slot) const noexcept {
    const SlotPlan* p = plan(id, slot);
    if (p == nullptr || p->place != kHome) return kNobody;
    if (slot == kEvening && wake_of(id) != kNobody) return wake_of(id);  // P1546: at the door of a house in mourning
    if (slot == kEvening && birth_visit_of(id) != kNobody) return birth_visit_of(id);  // P1548: in the house of a birth
    if (slot == kEvening && plea_meet_of(id) != kNobody && p->activity == gather_activity_) return plea_meet_of(id);  // ADR 0104: at the door of who mediates
    if (slot == kEvening && plea_along_of(id) != kNobody) return plea_along_of(id);  // ADR 0104: a small child goes along
    if (id <= attending_.size() && attending_[id - 1] != kNobody &&
        ((slot == kAfternoon && p->activity == care_activity_) || slot == kEvening)) {
        return household_of(attending_[id - 1]);  // A4 (§13.6): from the pains until the night
    }
    return household_of(id);
}

bool AgendaSystem::wood_runner(PersonId id) const noexcept {
    return std::binary_search(wood_runners_.begin(), wood_runners_.end(), id);
}


const ZoneSlotDay* AgendaSystem::zone_day(std::uint32_t zone, std::size_t slot) const noexcept {
    return zone != 0 && zone <= zone_day_.size() && slot < 2 ? &zone_day_[zone - 1][slot] : nullptr;
}

std::int32_t AgendaSystem::slot_minutes(std::size_t slot, std::int32_t month) const noexcept {
    if (slot >= data_.slots.size() || month < 0 || month >= 12) return 0;
    return data_.slots[slot].minutes[static_cast<std::size_t>(month)];
}

std::uint64_t AgendaSystem::state_hash() const noexcept {
    std::uint64_t h = hash_mix(kHashSeed, enabled_ ? 1U : 0U);
    h = hash_mix(h, static_cast<std::uint64_t>(planned_day_));
    h = hash_mix(h, plans_.size());
    // One mix per slot: packing the three slots of a day in one word would
    // push the morning out of it.
    for (const DayPlan& day : plans_) {
        for (const SlotPlan& slot : day) {
            h = hash_mix(h, (std::uint64_t{slot.activity} << 16) | (std::uint64_t{slot.place} << 8) | slot.secondary);
        }
    }
    // The mourning (P854), only when there is some: hashes without a death stay.
    if (!mourners_.empty()) {
        h = hash_mix(h, mourners_.size());
        for (const Mourner& m : mourners_) {
            h = hash_mix(h, m.person);
            h = hash_mix(h, m.dead);
            h = hash_mix(h, static_cast<std::uint64_t>(m.first));
            h = hash_mix(h, static_cast<std::uint64_t>(m.last));
        }
    }
    return h;
}

void AgendaSystem::save(Writer& out) const {
    out.boolean(enabled_);
    out.i64(planned_day_);
    out.u32(static_cast<std::uint32_t>(plans_.size()));
    for (const DayPlan& day : plans_) {
        for (const SlotPlan& slot : day) {
            out.u8(slot.activity);
            out.u8(slot.place);
            out.u8(slot.secondary);
        }
    }
    if (!enabled_) return;
    // The houses of the plan (derived, out of the hash): who died after the
    // plan keeps the house the mourning of tomorrow needs (P856), and the
    // orders of tomorrow read the same houses as without saving.
    out.u32(household_.empty() ? 0U : static_cast<std::uint32_t>(plans_.size()));
    for (std::size_t i = 0; !household_.empty() && i < plans_.size(); ++i) out.u32(i < household_.size() ? household_[i] : kNobody);
    // The mourning (P854), only if there is some.
    if (mourners_.empty()) return;
    out.u32(static_cast<std::uint32_t>(mourners_.size()));
    for (const Mourner& m : mourners_) {
        out.u32(m.person);
        out.u32(m.dead);
        out.i64(m.first);
        out.i64(m.last);
    }
}

bool AgendaSystem::load(Reader& in) {
    // The orders of a led person belong to one day of this world (600, 603).
    slot_orders_.clear();
    talk_orders_.clear();
    pending_events_.clear();
    expected_.clear();
    orders_day_ = -1;
    const std::uint8_t enabled = in.u8();
    const std::int64_t day = in.i64();
    const std::uint32_t count = in.u32();
    constexpr std::size_t kBytesPerPlan = kSlots * 3;
    if (!in.ok() || enabled > 1 || day < -1 || count > in.remaining() / kBytesPerPlan) return false;
    if (enabled == 0 && (count != 0 || day != -1)) return false;
    std::vector<DayPlan> plans(count);
    for (DayPlan& plan : plans) {
        for (SlotPlan& slot : plan) {
            slot.activity = in.u8();
            slot.place = in.u8();
            slot.secondary = in.u8();
            if (slot.activity == kNone) {
                if (slot.place != kHome || slot.secondary != kRest) return false;
                continue;
            }
            if (slot.activity >= data_.activities.size() || slot.place >= data_.places.size()) return false;
            if (slot.secondary != kRest &&
                (slot.secondary >= data_.activities.size() || slot.secondary == slot.activity)) {
                return false;
            }
        }
    }
    if (!in.ok()) return false;
    // Since P856: the houses of the plan and the mourning (a block of before ends here).
    std::vector<PersonId> households;
    bool with_households = false;
    if (!in.at_end()) {
        const std::uint32_t n = in.u32();
        if (!in.ok() || (n != 0 && n != count) || n > in.remaining() / 4) return false;
        households.resize(n);
        for (PersonId& h : households) {
            h = in.u32();
            if (h > count) return false;
        }
        with_households = true;
    }
    std::vector<Mourner> mourners;
    if (!in.at_end()) {
        const std::uint32_t n = in.u32();
        constexpr std::size_t kBytesPerMourner = 4 + 4 + 8 + 8;
        if (!in.ok() || n == 0 || n > in.remaining() / kBytesPerMourner) return false;
        mourners.resize(n);
        for (std::size_t i = 0; i < n; ++i) {
            Mourner& m = mourners[i];
            m.person = in.u32();
            m.dead = in.u32();
            m.first = in.i64();
            m.last = in.i64();
            if (!in.ok() || m.person == kNobody || m.dead == kNobody || m.person == m.dead || m.first < 0 || m.last < m.first ||
                m.last - m.first > 36500 || (i > 0 && mourners[i - 1].person >= m.person)) {
                return false;
            }
        }
    }
    if (!in.ok() || !in.at_end()) return false;
    enabled_ = enabled == 1;
    planned_day_ = day;
    plans_ = std::move(plans);
    mourners_ = std::move(mourners);
    mourning_houses_.clear();
    wake_.clear();
    birth_visit_.clear();
    plea_meet_.clear();
    plea_along_.clear();
    household_ = std::move(households);
    households_loaded_ = with_households && !household_.empty();
    if (!households_loaded_) household_.clear();
    host_.clear();
    rain_moved_.clear();
    carer_.clear();
    attendant_.clear();
    attending_.clear();
    minder_.clear();
    zone_tag_.clear();
    zone_day_.clear();
    wood_runners_.clear();
    clearers_.clear();
    return true;
}

}  // namespace galsim
