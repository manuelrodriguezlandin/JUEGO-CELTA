// The two ways of playing and the people who come up to the led person (ADR 0053). See life.hpp.

#include "galsim/life.hpp"

#include <algorithm>
#include <limits>
#include <iterator>
#include <string_view>
#include <utility>

#include "galsim/assembly.hpp"
#include "galsim/conflicts.hpp"
#include "galsim/construction.hpp"
#include "galsim/demography.hpp"
#include "galsim/event_kinds.hpp"
#include "galsim/food.hpp"
#include "galsim/kinship.hpp"
#include "galsim/larder.hpp"
#include "galsim/mountain.hpp"
#include "galsim/orders.hpp"

namespace galsim {

namespace {

LifeLoadResult fail(std::string message) {
    LifeLoadResult result;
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
    std::int32_t LifeParams::*integer;
    Fixed LifeParams::*fixed;
    std::int32_t motive;  // >= 0: chance of approach_code motive
    Fixed lo;
    Fixed hi;
};

using LP = LifeParams;
// Twin of LIFE_PARAMETERS in tools/validar_datos.py: a new parameter goes in both.
constexpr ParamSlot kLifeParameters[] = {
    {"edad_minima_llevar", "anios", &LP::lead_min_age, nullptr, -1, Fixed::lit(6), Fixed::lit(20)},
    {"edad_minima_abordar", "anios", &LP::approach_min_age, nullptr, -1, Fixed::lit(3), Fixed::lit(20)},
    {"max_abordajes_dia", "abordajes", &LP::max_per_day, nullptr, -1, Fixed::lit(0), Fixed::lit(3)},
    {"dias_enfermedad_reciente", "dias", &LP::recent_ill_days, nullptr, -1, Fixed::lit(0), Fixed::lit(30)},
    {"semanas_escasez", "semanas", nullptr, &LP::short_weeks, -1, Fixed::lit(0), Fixed::lit(52)},
    {"semanas_sobra", "semanas", nullptr, &LP::spare_weeks, -1, Fixed::lit(0), Fixed::lit(104)},
    {"p_cuidame", "probabilidad", nullptr, nullptr, approach_code::kCareForMe, Fixed::lit(0), Fixed::lit(1)},
    {"p_asamblea", "probabilidad", nullptr, nullptr, approach_code::kAssembly, Fixed::lit(0), Fixed::lit(1)},
    {"p_como_esta", "probabilidad", nullptr, nullptr, approach_code::kHowAreYou, Fixed::lit(0), Fixed::lit(1)},
    {"p_comida", "probabilidad", nullptr, nullptr, approach_code::kFood, Fixed::lit(0), Fixed::lit(1)},
    {"p_ayuda", "probabilidad", nullptr, nullptr, approach_code::kHelp, Fixed::lit(0), Fixed::lit(1)},
    {"p_charla", "probabilidad", nullptr, nullptr, approach_code::kChat, Fixed::lit(0), Fixed::lit(1)},
    {"charlas_que_cortan", "charlas", &LP::chats_that_cut, nullptr, -1, Fixed::lit(0), Fixed::lit(3)},
    {"aviso_comida_dias_ultimo", "dias", &LP::food_warn_last_days, nullptr, -1, Fixed::lit(0), Fixed::lit(120)},
    {"aviso_comida_rearme", "dias", &LP::food_warn_rearm_days, nullptr, -1, Fixed::lit(0), Fixed::lit(365)},
    {"ayuda_dias_misma_persona", "dias", &LP::help_same_person_days, nullptr, -1, Fixed::lit(0), Fixed::lit(60)},
    {"ayuda_max_semana", "peticiones", &LP::help_max_week, nullptr, -1, Fixed::lit(0), Fixed::lit(7)},
    {"ayuda_parentesco_max", "generaciones", &LP::help_kinship, nullptr, -1, Fixed::lit(0), Fixed::lit(4)},
    {"como_esta_rearme", "dias", &LP::how_rearm_days, nullptr, -1, Fixed::lit(0), Fixed::lit(30)},
    {"charla_dias_misma_persona", "dias", &LP::chat_same_person_days, nullptr, -1, Fixed::lit(0), Fixed::lit(30)},
    {"charlas_casa_dia", "charlas", &LP::house_chats_day, nullptr, -1, Fixed::lit(0), Fixed::lit(3)},
    {"comida_dias_misma_casa", "dias", &LP::food_same_house_days, nullptr, -1, Fixed::lit(0), Fixed::lit(120)},
    {"visita_viene_prob", "probabilidad", nullptr, &LP::visitor_chance, -1, Fixed::lit(0), Fixed::lit(1)},
    {"visita_viene_semana_max", "visitas", &LP::visitor_week_max, nullptr, -1, Fixed::lit(0), Fixed::lit(7)},
    {"visita_viene_confianza", "confianza", &LP::visitor_trust, nullptr, -1, Fixed::lit(0), Fixed::lit(100)},
    {"visita_viene_dias_nacimiento", "dias", &LP::visitor_birth_days, nullptr, -1, Fixed::lit(0), Fixed::lit(60)},
    {"visita_viene_dias_convalecencia", "dias", &LP::visitor_convalescence_days, nullptr, -1, Fixed::lit(0), Fixed::lit(30)},
    {"visita_viene_confianza_nacimiento", "confianza", &LP::visitor_birth_trust, nullptr, -1, Fixed::lit(0), Fixed::lit(100)},
    {"embarazo_se_sabe_dias", "dias", &LP::expecting_known_days, nullptr, -1, Fixed::lit(0), Fixed::lit(280)},
    {"embarazo_se_nota_dias", "dias", &LP::expecting_seen_days, nullptr, -1, Fixed::lit(0), Fixed::lit(280)},
    {"embarazo_se_mueve_dias", "dias", &LP::expecting_moves_days, nullptr, -1, Fixed::lit(0), Fixed::lit(280)},
    {"como_esta_embarazo_dias", "dias", &LP::expecting_how_days, nullptr, -1, Fixed::lit(1), Fixed::lit(60)},
};
constexpr std::string_view kHelpList = "ayuda_actividades";

// Stream ids: a fixed tag, the purpose (the motive, or 16 + slot for a chat),
// the person and the day. Never renumber.
constexpr std::uint64_t kLifeStreamTag = 0x4C494645ULL << 32;  // "LIFE"
constexpr std::uint64_t kThanksPurpose = 11;  // TALK stream: whether a kept promise is thanked (P952)

std::uint64_t stream_key(std::uint64_t purpose, std::uint64_t person, std::int64_t day) {
    return hash_mix(hash_mix(hash_mix(kHashSeed, kLifeStreamTag | purpose), person), static_cast<std::uint64_t>(day));
}

// Where each motive may happen, first choice first (P474).
constexpr std::array<std::array<std::int8_t, 2>, approach_code::kMotives> kSlotsOf = {{
    {-1, -1},  // none
    {0, -1},   // care for me: at dawn, before going out (P590)
    {2, 1},    // the assembly: in the evening
    {2, 1},    // how are you
    {0, 2},    // food: at home
    {1, 0},    // help: at the task, the afternoon first (P546)
    {-1, -1},  // chat: any free slot, drawn slot by slot
    {0, 2},    // lend (E2d): at home, like the food
    {0, 2},    // trade (E3c): at home, like the lend
}};

bool alive_in(const World& world, PersonId id, SettlementId castro) {
    const std::span<const Person> all = world.people().all();
    return id != kNobody && id <= all.size() && !all[id - 1].is_dead() && all[id - 1].home == castro;
}

}  // namespace

LifeLoadResult life_from_json(const json::Value& document, const AgendaData& agenda) {
    if (text_of(document.find("esquema")) != "vida") return fail("vida: expected \"esquema\": \"vida\"");
    const json::Value* records = document.find("registros");
    if (records == nullptr || !records->is_array()) return fail("vida: missing \"registros\" array");
    LifeData data;
    std::array<bool, std::size(kLifeParameters)> seen{};
    std::uint64_t h = kHashSeed;
    bool list_seen = false;
    for (std::size_t i = 0; i < records->size(); ++i) {
        const json::Value& r = records->items()[i];
        const std::string id = text_of(r.find("id"));
        const std::string where = "vida: registros[" + std::to_string(i) + "] (" + id + ")";
        if (text_of(r.find("tipo")) == "lista") {
            // ayuda_actividades (P546): known activities of the agenda, not "descansar", not repeated.
            if (id != kHelpList) return fail(where + ": unknown list");
            if (list_seen) return fail(where + ": repeated list");
            list_seen = true;
            const json::Value* values = r.find("valores");
            if (values == nullptr || !values->is_array()) return fail(where + ": missing \"valores\" array");
            data.help_activities.assign(agenda.activities.size(), false);
            h = mix_text(h, id);
            for (std::size_t k = 0; k < values->size(); ++k) {
                const std::string name = text_of(&values->items()[k]);
                const Activity* a = agenda.find_activity(name);
                if (a == nullptr) return fail(where + ": unknown activity \"" + name + "\"");
                const auto code = static_cast<std::size_t>(a - agenda.activities.data());
                if (code == agenda_code::kRest) return fail(where + ": \"descansar\" is not a task to help with");
                if (data.help_activities[code]) return fail(where + ": repeated activity \"" + name + "\"");
                data.help_activities[code] = true;
                h = mix_text(h, name);
            }
            continue;
        }
        if (text_of(r.find("tipo")) != "parametro") return fail(where + ": \"tipo\" must be \"parametro\" or \"lista\"");
        std::size_t slot = std::size(kLifeParameters);
        for (std::size_t p = 0; p < std::size(kLifeParameters); ++p) {
            if (kLifeParameters[p].id == id) slot = p;
        }
        if (slot == std::size(kLifeParameters)) return fail(where + ": unknown parameter");
        if (seen[slot]) return fail(where + ": repeated parameter");
        seen[slot] = true;
        const ParamSlot& s = kLifeParameters[slot];
        if (text_of(r.find("unidad")) != s.unit) return fail(where + ": \"unidad\" must be \"" + std::string(s.unit) + "\"");
        const json::Value* value = r.find("valor");
        const std::optional<Fixed> v = value != nullptr ? value->as_fixed() : std::nullopt;
        if (!v || *v < s.lo || *v > s.hi) return fail(where + ": \"valor\" out of its range");
        if (s.integer != nullptr) {
            const std::optional<std::int64_t> n = value->as_int();
            if (!n) return fail(where + ": \"valor\" must be an integer");
            data.params.*(s.integer) = static_cast<std::int32_t>(*n);
        } else if (s.fixed != nullptr) {
            data.params.*(s.fixed) = *v;
        } else {
            data.params.chance[static_cast<std::size_t>(s.motive)] = *v;
        }
        h = mix_text(h, id);
        h = hash_mix(h, static_cast<std::uint64_t>(v->raw()));
    }
    for (std::size_t p = 0; p < std::size(kLifeParameters); ++p) {
        if (!seen[p]) return fail("vida: missing parameter " + std::string(kLifeParameters[p].id));
    }
    if (!list_seen) return fail("vida: missing list " + std::string(kHelpList));
    if (data.params.spare_weeks < data.params.short_weeks) return fail("vida: semanas_sobra must be >= semanas_escasez");
    data.fingerprint = h;
    LifeLoadResult result;
    result.data = std::move(data);
    return result;
}

LifeLoadResult load_life(const std::string& path, const AgendaData& agenda) {
    const json::ParseResult parsed = json::parse_file(path);
    if (!parsed) {
        return fail(path + ":" + std::to_string(parsed.error.line) + ":" + std::to_string(parsed.error.column) + ": " +
                    parsed.error.message);
    }
    LifeLoadResult result = life_from_json(*parsed.value, agenda);
    if (!result) result.error = path + ": " + result.error;
    return result;
}

LifeSystem::LifeSystem(LifeData data, const AgendaSystem* agenda, const AssemblySystem* assembly,
                       const FoodSystem* food, const NeedsSystem* needs, const ConstructionSystem* construction)
    : data_(std::move(data)), agenda_(agenda), assembly_(assembly), food_(food), needs_(needs),
      construction_(construction) {
    if (agenda_ != nullptr) {
        const Activity* build = agenda_->data().find_activity("construir");
        if (build != nullptr) build_activity_ = static_cast<std::uint8_t>(build - agenda_->data().activities.data());
        const AgendaData& ad = agenda_->data();
        const auto act = [&](std::string_view id) {
            const Activity* a = ad.find_activity(id);
            return a != nullptr ? static_cast<std::uint8_t>(a - ad.activities.data()) : agenda_code::kNone;
        };
        const auto place = [&](std::string_view id) {
            const AgendaPlace* pl = ad.find_place(id);
            return pl != nullptr ? static_cast<std::uint8_t>(pl - ad.places.data()) : agenda_code::kHome;
        };
        act_reap_ = act("segar_trillar");
        act_sow_ = act("sembrar_escardar");
        act_build_ = act("construir");
        act_carry_ = act("acarrear");
        act_care_ = act("cuidar");
        act_chase_ = act("perseguir");
        act_watch_ = act("vigilar_noche");
        act_meet_ = act("reunirse");
        act_mourn_ = act("duelo");
        place_fields_ = place("campos");
        place_wood_ = place("bosque");
        place_out_ = place("fuera");
    }
}

bool LifeSystem::start(World& world, std::uint8_t mode, SettlementId castro) {
    if (mode >= play_mode::kModes || mode_ != play_mode::kCommon) return false;
    if (mode == play_mode::kCommon) return true;
    mode_ = mode;
    castro_ = castro;
    take_outlook(world, world.days_elapsed() + 1);
    return true;
}

bool LifeSystem::can_lead(const World& world, PersonId id) const {
    return alive_in(world, id, castro_) &&
           People::age_years(world.people().all()[id - 1], world.days_elapsed()) >= data_.params.lead_min_age;
}

std::uint32_t LifeSystem::veto(const World& /*world*/, const Order& order) const {
    if (mode_ != play_mode::kLife) return order_reason::kNone;
    // "Una vida": the organiser has no voice (0054, question 18b), and the
    // person orders are only for the person the player is.
    // The zones and errands (ADR 0055) are the organiser's too.
    // The chase and the encounter (802, 803) pass: the conflicts take them
    // only from the person who leads the party (P1100, P1183).
    if (order_kind::is_zone(order.kind) && order.id != kNoOrder && order.id <= community_last_) {
        return order_reason::kNone;  // the community's zones of the first day (P594)
    }
    if (order_kind::is_proposal(order.kind) || order_kind::is_dilemma(order.kind) || order_kind::is_build(order.kind) ||
        order_kind::is_zone(order.kind) || order_kind::is_command(order.kind) || order_kind::is_mountain(order.kind) ||
        order.kind == order_kind::kStance || order_kind::is_economy_common(order.kind)) {
        return order_reason::kNotInMode;
    }
    if (order_kind::is_person(order.kind) && order.kind != order_kind::kPersonLead && order.target != led_) {
        return order_reason::kNotInMode;
    }
    return order_reason::kNone;
}

OrderResult LifeSystem::on_order(World& world, const Order& order) {
    if (order.kind != order_kind::kPersonRoutine && order.kind != order_kind::kPersonLead &&
        order.kind != order_kind::kTalkAnswer) {
        return OrderResult::not_mine();
    }
    if (mode_ != play_mode::kLife) return OrderResult::rejected(order_reason::kNotInMode);
    const std::array<std::int64_t, kOrderParams>& q = order.params;
    if (order.kind == order_kind::kTalkAnswer) {
        // 607 (M2): p0 the chat of the day (0 = first), p1 the answer 1-3; kept for today only.
        // P972: p2 = 1, the answer to the request for food (p0 = 0).
        if (order.target != led_ || led_ == kNobody) return OrderResult::rejected(order_reason::kInvalidTarget);
        if (q[0] < 0 || q[0] > 8 || q[1] < 1 || q[1] > 3 || q[2] < 0 || q[2] > 1 || (q[2] == 1 && q[0] != 0) || q[3] != 0) {
            return OrderResult::rejected(order_reason::kInvalidParams);
        }
        const std::int64_t today = world.days_elapsed();
        if (answers_day_ != today) {
            answers_.clear();
            food_answer_ = 0;
            answers_day_ = today;
        }
        if (q[2] == 1) {
            food_answer_ = static_cast<std::uint8_t>(q[1]);
            return OrderResult::applied();
        }
        std::erase_if(answers_, [&](const auto& a) { return a.first == static_cast<std::size_t>(q[0]); });
        answers_.emplace_back(static_cast<std::size_t>(q[0]), static_cast<std::uint8_t>(q[1]));
        return OrderResult::applied();
    }
    if (order.kind == order_kind::kPersonLead) {
        if (!can_lead(world, order.target)) return OrderResult::rejected(order_reason::kInvalidTarget);
        if (q[0] != 0 || q[1] != 0 || q[2] != 0 || q[3] != 0) return OrderResult::rejected(order_reason::kInvalidParams);
        if (order.target != led_) routines_ = {};
        led_ = order.target;
        take_outlook(world, world.days_elapsed());
        return OrderResult::applied();
    }
    // 605: p0 slot, p1 activity, p2 place, p3 0 set / 1 remove.
    if (order.target != led_ || led_ == kNobody) return OrderResult::rejected(order_reason::kInvalidTarget);
    if (agenda_ == nullptr || q[0] < 0 || q[0] >= static_cast<std::int64_t>(agenda_code::kSlots) || q[3] < 0 || q[3] > 1) {
        return OrderResult::rejected(order_reason::kInvalidParams);
    }
    const auto slot = static_cast<std::size_t>(q[0]);
    if (q[3] == 1) {
        routines_[slot] = Routine{};
        return OrderResult::applied();
    }
    const AgendaData& data = agenda_->data();
    if (q[1] < 0 || q[1] >= static_cast<std::int64_t>(data.activities.size()) || q[2] < 0 ||
        q[2] >= static_cast<std::int64_t>(data.places.size())) {
        return OrderResult::rejected(order_reason::kInvalidParams);
    }
    const Activity& a = data.activities[static_cast<std::size_t>(q[1])];
    const bool somewhere = q[1] == agenda_code::kRest ||
                           std::any_of(a.variants.begin(), a.variants.end(),
                                       [&](const ActivityVariant& v) { return v.place == q[2]; });
    if (!a.allowed_in(slot) || !somewhere) return OrderResult::rejected(order_reason::kNotPossible);
    routines_[slot] = Routine{static_cast<std::uint8_t>(q[1]), static_cast<std::uint8_t>(q[2]), world.days_elapsed() + 1};
    return OrderResult::applied();
}

void LifeSystem::take_outlook(const World& world, std::int64_t for_day) {
    outlook_ = Outlook{};
    if (led_ == kNobody || agenda_ == nullptr) return;
    const std::int64_t today = world.days_elapsed();
    const NeedsSystem::PersonNeeds* n = needs_ != nullptr ? needs_->person(led_) : nullptr;
    if (n != nullptr) {
        outlook_.ill = n->health == needs_code::kFever || n->health == needs_code::kChest;
        outlook_.chest = n->health == needs_code::kChest;
        outlook_.worn_out = n->evening_level < needs_->data().params.level_very;
    }
    outlook_.in_bed = needs_ != nullptr && needs_->bedridden(led_);
    const std::span<const Event> events = world.events().events();
    for (std::size_t i = events.size(); i > 0; --i) {
        const Event& e = events[i - 1];
        if (e.day + data_.params.recent_ill_days <= today) break;
        outlook_.recent = outlook_.recent || (e.kind == event_kind::kCatarro && e.subject == led_);
    }
    outlook_.house = agenda_->household_of(led_);
    if (outlook_.house != kNobody && needs_ != nullptr) {
        for (const PersonId id : world.people().living()) {
            if (id != led_ && agenda_->household_of(id) == outlook_.house && needs_->bedridden(id)) {
                outlook_.bedridden.push_back(id);
            }
        }
    }
    // The house shortest of food asks hers, if hers has to spare (P474). The
    // houses are only worked out on the days the motive's draw comes up (the
    // same stream draw_approaches will use), so it costs a quarter.
    Rng draw = world.stream(stream_key(approach_code::kFood, led_, for_day));
    if (food_ != nullptr && food_->enabled_for(castro_) && assembly_ != nullptr &&
        draw.chance(data_.params.chance[approach_code::kFood])) {
        const std::int64_t short_x10 = (data_.params.short_weeks * Fixed::from_int(10)).floor_int();
        const std::int64_t spare_x10 = (data_.params.spare_weeks * Fixed::from_int(10)).floor_int();
        const std::vector<HouseFood> houses = food_->houses(world, castro_);
        const HouseFood* mine = nullptr;
        const HouseFood* neediest = nullptr;
        for (const HouseFood& h : houses) {
            if (std::find(h.members.begin(), h.members.end(), led_) != h.members.end()) {
                mine = &h;
            } else if (h.weeks_x10() < short_x10 && (neediest == nullptr || h.weeks_x10() < neediest->weeks_x10())) {
                neediest = &h;
            }
        }
        if (mine != nullptr && neediest != nullptr && mine->weeks_x10() >= spare_x10) {
            outlook_.food_asker = assembly_->head_of(world, neediest->members, today);
        }
    }
}

// P1175: the visit that comes to her house this evening. Only with a fact of her house in force
// (news_), her evening at home (no visit promised, not out nor at the assembly) and fewer than
// visita_viene_semana_max in 7 days; then with visita_viene_prob (LIFE stream, purpose 32).
// Who: 14 or more, of another house, not in bed, spending the evening at home resting or
// meeting, whose house did not come for that fact; kin of her house (kinship, generations summed
// <= 4; the nearest first) or, without kin, with the trust of their house >= visita_viene_confianza.
void LifeSystem::draw_visitor(World& world, const SlotPlan* evening, std::int32_t visitors_week) {
    constexpr std::uint64_t kVisitorPurpose = 32;
    constexpr std::int32_t kMinAge = 14;
    constexpr std::int32_t kMaxKin = 4;
    const std::int64_t today = world.days_elapsed();
    const LifeParams& p = data_.params;
    if (!visitors_on_ || news_.empty() || evening == nullptr || evening->place != agenda_code::kHome || visit_.went || visitors_week >= p.visitor_week_max) {
        return;
    }
    if (const Promise* pr = promise_in(today, agenda_code::kEvening); pr != nullptr && pr->kind == promise_kind::kVisit) return;
    HouseNews* fact = nullptr;
    for (HouseNews& n : news_) {
        if (n.day <= today && n.until >= today && fact == nullptr) fact = &n;
    }
    if (fact == nullptr) return;
    Rng rng = world.stream(stream_key(kVisitorPurpose, led_, today));
    if (!rng.chance(p.visitor_chance)) return;
    const std::span<const Person> all = world.people().all();
    const PersonId house = agenda_->household_of(led_);
    std::vector<PersonId> members;
    std::vector<PersonId> candidates;
    for (const PersonId id : world.people().living()) {
        if (all[id - 1].home != castro_) continue;
        const PersonId theirs = agenda_->household_of(id);
        if (id == led_ || (house != kNobody && theirs == house)) {
            members.push_back(id);
            continue;
        }
        if (People::age_years(all[id - 1], today) < kMinAge || (needs_ != nullptr && needs_->bedridden(id))) continue;
        const SlotPlan* plan = agenda_->plan(id, agenda_code::kEvening);
        if (plan == nullptr || plan->place != agenda_code::kHome || (plan->activity != act_meet_ && plan->activity != agenda_code::kRest)) continue;
        if (std::find(fact->came.begin(), fact->came.end(), theirs) != fact->came.end()) continue;
        candidates.push_back(id);
    }
    if (candidates.empty()) return;
    std::vector<Ancestry> ours;
    ours.reserve(members.size());
    for (const PersonId m : members) ours.emplace_back(world.people(), m, std::min(kMaxKin, Ancestry::kMaxDepth));
    std::int32_t best = kMaxKin + 1;
    std::vector<PersonId> nearest;
    std::vector<PersonId> trusted;
    for (const PersonId id : candidates) {
        const Ancestry theirs(world.people(), id, std::min(kMaxKin, Ancestry::kMaxDepth));
        std::int32_t gens = kMaxKin + 1;
        for (const Ancestry& a : ours) {
            if (const std::optional<Kinship> k = kinship(a, theirs); k) gens = std::min<std::int32_t>(gens, k->up_a + k->up_b);
        }
        if (gens <= kMaxKin) {
            if (gens < best) {
                best = gens;
                nearest.clear();
            }
            if (gens == best) nearest.push_back(id);
            continue;
        }
        const std::optional<std::int32_t> tr = assembly_ != nullptr ? assembly_->trust_of(id) : std::nullopt;
        if (tr.value_or(50) + talk_trust(id) >= p.visitor_trust) trusted.push_back(id);
    }
    // P1222: for a birth, also a neighbour: an adult woman of another house with the trust of hers at
    // least visita_viene_confianza_nacimiento; after kin and the trusted, the one of most trust.
    std::vector<PersonId> neighbours;
    if (nearest.empty() && trusted.empty() && fact->why == visitor_why::kBirth) {
        std::int32_t most = std::numeric_limits<std::int32_t>::min();
        const std::int32_t adult = agenda_->data().params.adult_age;
        for (const PersonId id : candidates) {
            if (all[id - 1].sex != Sex::Female || People::age_years(all[id - 1], today) < adult) continue;
            const std::optional<std::int32_t> tr = assembly_ != nullptr ? assembly_->trust_of(id) : std::nullopt;
            const std::int32_t t = tr.value_or(50) + talk_trust(id);
            if (t < p.visitor_birth_trust || t < most) continue;
            if (t > most) neighbours.clear();
            most = t;
            neighbours.push_back(id);
        }
    }
    const std::vector<PersonId>& from = !nearest.empty() ? nearest : !trusted.empty() ? trusted : neighbours;
    if (from.empty()) return;
    const PersonId who = from[static_cast<std::size_t>(rng.uniform_int(0, static_cast<std::int64_t>(from.size()) - 1))];
    fact->came.push_back(agenda_->household_of(who));
    visitor_ = Visitor{today, who, fact->why, fact->about, nearest.empty() && trusted.empty()};
}

void LifeSystem::draw_approaches(World& world) {
    const std::int64_t today = world.days_elapsed();
    today_.clear();
    today_day_ = today;
    visit_ = VisitDay{};
    visitor_ = Visitor{};
    if (agenda_ == nullptr || !agenda_->enabled() || agenda_->planned_day() != today || !can_lead(world, led_)) return;
    const LifeParams& p = data_.params;
    const std::span<const Person> all = world.people().all();
    const PersonId house = agenda_->household_of(led_);
    const auto old_enough = [&](PersonId id) { return People::age_years(all[id - 1], today) >= p.approach_min_age; };
    const auto bedridden = [&](PersonId id) { return needs_ != nullptr && needs_->bedridden(id); };
    std::vector<PersonId> housemates;
    for (const PersonId id : world.people().living()) {
        if (id != led_ && house != kNobody && agenda_->household_of(id) == house && old_enough(id) && !bedridden(id)) {
            housemates.push_back(id);
        }
    }
    // Her level at the start of each slot of today, with today's real plan
    // (the needs already ran: level_today), and whether her body cut today
    // (fever or mal de pecho at dawn, or very tired or exhausted in a slot:
    // the same as life_cuts).
    std::array<Fixed, agenda_code::kSlots> level{};
    level.fill(Fixed::from_int(100));
    bool body_cut = outlook_.ill;
    if (needs_ != nullptr && needs_->person(led_) != nullptr) {
        for (std::size_t s = 0; s < agenda_code::kSlots; ++s) {
            level[s] = needs_->level_today(world, led_, s);
            body_cut = body_cut || level[s] < needs_->data().params.level_very;
        }
    }
    const auto worn_out = [&](std::size_t slot) {
        return needs_ != nullptr && level[slot] < needs_->data().params.level_very;
    };
    // The approaches of the last days, from the event log (no state of their own).
    const std::int64_t look_back =
        std::max<std::int64_t>({p.help_same_person_days, 7, p.how_rearm_days, p.chat_same_person_days, p.expecting_how_days, 1});
    std::vector<PersonId> recent_helpers;
    std::vector<PersonId> recent_chatters;   // P585
    std::vector<std::uint8_t> phrases_used;  // P588: yesterday's chat phrases (and today's, as they come)
    std::int32_t helps_week = 0;
    std::int32_t visitors_week = 0;  // P1175
    std::uint8_t last_how = 0;  // the worst "¿cómo estás?" within como_esta_rearme days
    bool asked_expecting = false;  // P1285: one for her pregnancy within como_esta_embarazo_dias
    // P952: who she kept a promise with in the last 7 days and has not thanked her yet
    // (kPromise kept, and the thanks are chats with kThanks, in the same pass). Whether
    // that person thanks her at all is drawn once per promise (0.5), so meeting her
    // twice does not raise it.
    std::vector<PersonId> owed;
    const bool thanks_on = talk_enabled() && !data_.talk->rhythm.thanks.empty();
    for (const Event& e : world.events().between(today - look_back, today - 1)) {
        // P1049: a visit is thanked that same evening, never later.
        if (thanks_on && e.kind == event_kind::kPromise && e.subject == led_ && e.day >= today - 7 &&
            ((e.value >> 8) & 0xFF) == promise_state::kKept && (e.value & 0xFF) != promise_kind::kVisit) {
            const auto with = static_cast<PersonId>(e.object);
            if (world.stream(talk_stream_key(kThanksPurpose, with, e.day)).chance(Fixed::lit(0.5))) owed.push_back(with);
        }
        if (e.kind != event_kind::kApproach || e.object != led_) continue;
        const std::uint8_t motive = approach_code::motive_of(e.value);
        if (motive == approach_code::kChat && approach_code::detail_of(e.value) == chat_code::kThanks) {
            std::erase(owed, static_cast<PersonId>(e.subject));
        }
        if (motive == approach_code::kChat && approach_code::detail_of(e.value) == chat_code::kVisitor && e.day > today - 7) ++visitors_week;
        if (motive == approach_code::kHelp) {
            if (e.day > today - p.help_same_person_days) recent_helpers.push_back(static_cast<PersonId>(e.subject));
            if (e.day > today - 7) ++helps_week;
        } else if (motive == approach_code::kHowAreYou && approach_code::detail_of(e.value) == how_code::kExpecting) {
            asked_expecting = asked_expecting || e.day > today - p.expecting_how_days;
        } else if (motive == approach_code::kHowAreYou && e.day > today - p.how_rearm_days) {
            last_how = std::max(last_how, approach_code::detail_of(e.value));
        } else if (motive == approach_code::kChat) {
            if (e.day > today - p.chat_same_person_days) recent_chatters.push_back(static_cast<PersonId>(e.subject));
            if (e.day == today - 1) phrases_used.push_back(approach_code::detail_of(e.value));
        }
    }
    // P1285: days to her birth (-1: not expecting), read from the demography.
    const DemographySystem* demography = agenda_->demography();
    const std::int64_t expecting_left = demography != nullptr ? demography->days_to_birth(led_, today) : -1;
    std::array<bool, agenda_code::kSlots> taken{};
    std::int32_t count = 0;
    const auto add = [&](std::uint8_t motive, PersonId who, std::size_t slot, std::uint8_t detail) {
        taken[slot] = true;
        ++count;
        today_.push_back(Approach{who, motive, static_cast<std::uint8_t>(slot), true, detail});
    };
    // Whoever already came up to her today does not come again (CH6, P585).
    const auto came_today = [&](PersonId id) {
        return std::any_of(today_.begin(), today_.end(), [&](const Approach& a) { return a.who == id; });
    };
    // Soaked: rained on in the open in the slot and in the one before, more than the
    // tolerance of wet clothes (QA 3 of Uxía, 8; read from the plans, so no later decision moves it).
    const DayWeather* weather = needs_ != nullptr ? &needs_->weather_today(world) : nullptr;
    const auto pick = [](const std::vector<PersonId>& from, Rng& rng) {
        return from[static_cast<std::size_t>(rng.uniform_int(0, static_cast<std::int64_t>(from.size()) - 1))];
    };
    // QA 1 of M2 (Q15): what comes in a slot (a chat, a hand asked) comes at its start, so from
    // where she was then: a decision taken while living that slot (order 600 with kPersonSlotInSlot)
    // does not move it; one taken before (a routine, «hasta-que-acabe»), yes.
    std::array<std::optional<SlotPlan>, agenda_code::kSlots> start;
    for (std::size_t s = 0; s < agenda_code::kSlots; ++s) {
        if (const SlotPlan* real = agenda_->plan(led_, s); real != nullptr) start[s] = *real;
    }
    {
        std::array<bool, agenda_code::kSlots> seen{};
        const std::span<const Order> orders = world.orders().all();
        for (std::size_t i = orders.size(); i > 0 && orders[i - 1].submitted_day >= today - 1; --i) {
            const Order& o = orders[i - 1];
            if (o.day != today || o.kind != order_kind::kPersonSlot || o.target != led_ || o.status != OrderStatus::kApplied ||
                o.params[0] < 0 || o.params[0] >= static_cast<std::int64_t>(agenda_code::kSlots)) {
                continue;
            }
            const auto s = static_cast<std::size_t>(o.params[0]);
            if (seen[s]) continue;  // the last order of a slot is the one that counts
            seen[s] = true;
            if ((o.params[3] & order_kind::kPersonSlotInSlot) == 0 || !start[s]) continue;
            const SlotPlan* expected = agenda_->expected(led_, s);
            SlotPlan before = expected != nullptr ? *expected : *start[s];
            Routine r = routines_[s];
            if (const Promise* pr = promise_in(today, s); pr != nullptr) r = Routine{pr->activity, pr->place, today};
            if (r.activity != agenda_code::kNone && r.since <= today &&
                agenda_->check_slot(world, led_, s, r.activity, r.place) == slot_check::kOk) {
                before = SlotPlan{r.activity, r.place, agenda_code::kRest};
            }
            start[s] = before;
        }
    }
    // P1099 (§20.6): nobody comes to chat, ask for a hand or tell the evening's
    // news in a slot she is out with a party or watching at night.
    std::array<bool, agenda_code::kSlots> busy{};
    for (std::size_t s = 0; s < agenda_code::kSlots; ++s) {
        busy[s] = start[s] && start[s]->activity != agenda_code::kNone &&
                  (start[s]->activity == act_chase_ || start[s]->activity == act_watch_);
    }
    // P1046-P1048: the visit of this evening, if one is due: where she is at the start of the
    // evening (Q15) says whether she went; her real plan, whether it was kept.
    if (talk_enabled()) {
        if (const Promise* pr = promise_in(today, agenda_code::kEvening); pr != nullptr && pr->kind == promise_kind::kVisit) {
            visit_ = visit_for(world, *pr, start[agenda_code::kEvening] ? &*start[agenda_code::kEvening] : nullptr);
        }
    }
    // She spends the evening in the visited house (kept, or in vain with someone of it there).
    const bool away_evening = visit_.went && visit_.host != kNobody;
    const auto in_visited = [&](PersonId id) {
        return id == visit_.host || std::find(visit_.there.begin(), visit_.there.end(), id) != visit_.there.end();
    };
    const Ancestry mine_kin(world.people(), led_, std::min(p.help_kinship, Ancestry::kMaxDepth));
    // Who may ask her for a hand in `slot` (P546): someone at her place with a
    // task of ayuda_actividades (not a combined one), from her house or near
    // kin, who did not ask her in the last ayuda_dias_misma_persona days;
    // never to her ill, with a recent catarro or very tired in the slot, never
    // from someone ill. With `expected`, the plans before her decisions.
    const auto help_candidates = [&](std::size_t slot, bool expected) {
        std::vector<PersonId> who;
        if (outlook_.ill || outlook_.recent || worn_out(slot)) return who;
        const auto plan_in = [&](PersonId id, std::size_t s) { return expected ? agenda_->expected(id, s) : agenda_->plan(id, s); };
        const auto plan_of = [&](PersonId id) { return plan_in(id, slot); };
        const SlotPlan* here = expected ? plan_of(led_) : (start[slot] ? &*start[slot] : nullptr);  // Q15
        if (here == nullptr) return who;
        const auto wet_with = [&](std::size_t s, const SlotPlan* mine) {
            return weather != nullptr && (weather->rain[s] == weather_code::kStorm ||
                                          (weather->rain[s] >= weather_code::kRain && mine != nullptr &&
                                           mine->place != agenda_code::kHome));
        };
        const auto wet = [&](std::size_t s) { return wet_with(s, plan_in(led_, s)); };
        // The morning looks ahead at the afternoon her house expects (never at her
        // later decisions, QA 4 of Uxía, 4): two wet slots in a row either way.
        if (slot > 0 && wet(slot) && wet(slot - 1)) return who;
        if (slot == 0 && wet(0) && weather->rain[0] == weather_code::kStorm && wet_with(1, agenda_->expected(led_, 1))) return who;
        for (const PersonId id : world.people().living()) {
            if (id == led_ || all[id - 1].home != castro_ || !old_enough(id) || bedridden(id)) continue;
            const SlotPlan* theirs = plan_of(id);
            if (theirs == nullptr || theirs->place != here->place || theirs->activity == here->activity ||
                theirs->secondary != agenda_code::kRest || theirs->activity >= data_.help_activities.size() ||
                !data_.help_activities[theirs->activity]) {
                continue;
            }
            // Q4-6: «casa» is one place code for every house: at home, only who is in the same house
            // (hers, or the one she visits this evening).
            if (here->place == agenda_code::kHome) {
                const bool visiting = slot == agenda_code::kEvening && away_evening;
                if (visiting ? !in_visited(id) : (house == kNobody || agenda_->household_of(id) != house)) continue;
            }
            if (std::find(recent_helpers.begin(), recent_helpers.end(), id) != recent_helpers.end() || came_today(id)) continue;
            if (house == kNobody || agenda_->household_of(id) != house) {
                const std::optional<Kinship> k =
                    kinship(mine_kin, Ancestry(world.people(), id, std::min(p.help_kinship, Ancestry::kMaxDepth)));
                if (!k || k->up_a + k->up_b > p.help_kinship) continue;
            }
            if (!expected && agenda_->check_slot(world, led_, slot, theirs->activity, theirs->place) != slot_check::kOk) {
                continue;
            }
            who.push_back(id);
        }
        return who;
    };
    // A4 (calidad-0082.md §13.6, Iria's veto): the day of a birth in her house and the 3 after, nothing
    // trivial is said (only the cares, the child, the thanks and the visits); after a birth whose child
    // did not live, 7 days; and to the mother herself, in her dias_parida, nobody asks for work or a hand.
    std::int64_t since_birth = -1;  // her own last birth
    bool quiet = false;
    {
        const std::int32_t parida = agenda_->lying_in_days_of(world, led_);  // P1637
        for (const Event& e : world.events().between(std::max<std::int64_t>(0, today - std::max(parida, 7)), today)) {
            if (e.kind != event_kind::kBirth || e.subject == 0 || e.subject > all.size()) continue;
            const Person& baby = all[e.subject - 1];
            const bool sad = baby.is_dead() && baby.death_day == e.day;
            if (baby.mother == led_) since_birth = today - e.day;
            const bool of_hers = baby.mother == led_ || (house != kNobody && baby.mother != kNobody && agenda_->household_of(baby.mother) == house);
            if (of_hers && (today - e.day <= 3 || (sad && today - e.day <= 7))) quiet = true;
        }
    }
    const bool no_asks = since_birth >= 0 && since_birth <= agenda_->lying_in_days_of(world, led_);
    // E2d (§16.6, P1279): a kin house asked hers today (the food's request, read the same day, after
    // the food): a decision of hers, before any other motive; the head of that house comes, at home.
    PersonId lend_house = kNobody;
    if (const FoodSystem::LifeAsk* ask = food_ != nullptr ? food_->life_ask(today) : nullptr;
        ask != nullptr && ask->asker != led_ && alive_in(world, ask->asker, castro_)) {
        for (const std::int8_t s : kSlotsOf[approach_code::kLend]) {
            if (s < 0) break;
            const auto slot = static_cast<std::size_t>(s);
            if (taken[slot] || busy[slot]) continue;
            add(approach_code::kLend, ask->asker, slot, ask->crop == 0xFF ? 0 : static_cast<std::uint8_t>(ask->crop + 1));
            lend_house = agenda_->household_of(ask->asker);
            break;
        }
    }
    // E3c (§17.7, P1133): the trade of the week offered to her house (the food's, read the same
    // day, after the food): a decision of hers or a word to the head; the head of that house comes.
    if (const FoodSystem::LifeOffer* offer = food_ != nullptr ? food_->life_offer(today) : nullptr;
        offer != nullptr && offer->asker != led_ && alive_in(world, offer->asker, castro_)) {
        for (const std::int8_t s : kSlotsOf[approach_code::kTrade]) {
            if (s < 0) break;
            const auto slot = static_cast<std::size_t>(s);
            if (taken[slot] || busy[slot]) continue;
            add(approach_code::kTrade, offer->asker, slot, 0);
            break;
        }
    }
    // The motives in priority order, each once a day at most (P474).
    for (std::uint8_t motive = approach_code::kCareForMe; motive <= approach_code::kHelp; ++motive) {
        if (count >= p.max_per_day) break;
        if (motive == approach_code::kHelp && (helps_week >= p.help_max_week || no_asks)) continue;  // P546; A4
        Rng rng = world.stream(stream_key(motive, led_, today));
        if (!rng.chance(p.chance[motive])) continue;
        for (const std::int8_t s : kSlotsOf[motive]) {
            if (s < 0) break;
            const auto slot = static_cast<std::size_t>(s);
            if (taken[slot] || busy[slot]) continue;
            std::vector<PersonId> who;
            std::uint8_t detail = 0;
            bool slot_done = false;  // no other slot for this motive today
            switch (motive) {
                case approach_code::kCareForMe:
                    // P590: not to her if she is in bed herself (fever or mal de pecho; a catarro, yes).
                    if (outlook_.ill) break;
                    for (const PersonId id : outlook_.bedridden) {
                        if (alive_in(world, id, castro_) && old_enough(id)) who.push_back(id);
                    }
                    break;
                case approach_code::kAssembly:
                    if (assembly_ != nullptr && assembly_->is_assembly_day(world, castro_, today + 1)) who = housemates;
                    break;
                case approach_code::kHowAreYou:
                    // P547: ill, a recent catarro, or very tired in the slot it is said in;
                    // not again within como_esta_rearme days unless she got worse.
                    detail = outlook_.ill ? how_code::kIll
                             : outlook_.recent ? how_code::kCatarro
                             : worn_out(slot)  ? how_code::kWornOut
                                               : 0;
                    if (detail != 0 && detail > last_how) who = housemates;
                    // P1285: her pregnancy, only when nothing of the above (ill or worn out
                    // wins); her house from embarazo_se_sabe_dias, whoever of another house
                    // is at her place (not at home) from embarazo_se_nota_dias.
                    if (detail == 0 && !asked_expecting && expecting_left >= 0) {
                        if (expecting_left <= p.expecting_known_days) who = housemates;
                        if (expecting_left <= p.expecting_seen_days && start[slot] && start[slot]->place != agenda_code::kHome) {
                            for (const PersonId id : world.people().living()) {
                                if (id == led_ || all[id - 1].home != castro_ || !old_enough(id) || bedridden(id)) continue;
                                if (house != kNobody && agenda_->household_of(id) == house) continue;
                                const SlotPlan* theirs = agenda_->plan(id, slot);
                                if (theirs != nullptr && theirs->place == start[slot]->place) who.push_back(id);
                            }
                        }
                        if (!who.empty()) detail = how_code::kExpecting;
                    }
                    break;
                case approach_code::kFood:
                    // E2d: not the house that asked hers to lend today (one request, §16.6).
                    if (outlook_.food_asker != led_ && alive_in(world, outlook_.food_asker, castro_) &&
                        agenda_->household_of(outlook_.food_asker) != house &&
                        (lend_house == kNobody || agenda_->household_of(outlook_.food_asker) != lend_house)) {
                        // P972: the same house once in comida_dias_misma_casa days, and before only
                        // below aviso_comida_dias_ultimo days of food (once).
                        if (const std::optional<std::uint8_t> d = food_request(world, outlook_.food_asker); d) {
                            who.push_back(outlook_.food_asker);
                            detail = *d;
                        }
                    }
                    break;
                case approach_code::kHelp: {
                    // P546: someone at the same place as she really is, now, at a
                    // task of the list. The afternoon is tried first, but whether
                    // it falls back to the morning is read from the expected plans
                    // (before her decisions), so a decision of the afternoon never
                    // changes the morning already lived.
                    if (slot == agenda_code::kMorning) {
                        who = help_candidates(slot, false);
                    } else if (!help_candidates(slot, true).empty()) {
                        who = help_candidates(slot, false);
                        slot_done = true;  // the afternoon or nothing
                    }
                    break;
                }
                default: break;
            }
            std::erase_if(who, came_today);
            if (who.empty()) {
                if (slot_done) break;
                continue;
            }
            const PersonId chosen = pick(who, rng);
            if (motive == approach_code::kHelp) detail = agenda_->plan(chosen, slot)->activity;
            add(motive, chosen, slot, detail);
            break;
        }
    }
    // Whoever comes up to her has to be where she really is (her decisions
    // and routines of the day included): at dawn everybody is still at home;
    // any approach whose person is somewhere else falls (P546: a hand is only
    // asked by whoever is with her) (QA of M1: "ir río" in
    // the afternoon and a chat from someone at home). It only reads the plans
    // of its own slot, so a slot already lived never changes.
    const auto same_place = [&](PersonId who, std::size_t slot) {
        if (slot == agenda_code::kEvening && away_evening) return in_visited(who);  // P1046: in that house
        const SlotPlan* mine = start[slot] ? &*start[slot] : nullptr;  // Q15: where she was at the start of the slot
        const SlotPlan* theirs = agenda_->plan(who, slot);
        return mine != nullptr && theirs != nullptr && mine->place == theirs->place;
    };
    std::erase_if(today_, [&](const Approach& a) {
        const bool fall = a.slot != 0 && !same_place(a.who, a.slot);
        if (fall) taken[a.slot] = false;
        return fall;
    });
    // P1049: a visit kept is thanked that same evening by the visited (or who receives her), a
    // company line that neither cuts nor asks; the thanks of P952 for this visit.
    if (visit_.went && visit_.state == promise_state::kKept && visit_.host != kNobody) {
        today_.push_back(Approach{visit_.host, approach_code::kChat, static_cast<std::uint8_t>(agenda_code::kEvening), false,
                                  chat_code::kVisitThanks});
    }
    // E2d (§20 of the bank): what a house gave back to hers today (92) or the house that lent to
    // hers forgave (94), told by its head in the evening at home: a company line, no cut nor answer.
    if (food_ != nullptr && house != kNobody && start[agenda_code::kEvening] && start[agenda_code::kEvening]->place == agenda_code::kHome &&
        !away_evening && !busy[agenda_code::kEvening]) {
        std::vector<std::pair<PersonId, std::uint8_t>> told;
        for (const Event& e : world.events().between(today, today)) {
            std::uint8_t code = 0;
            PersonId other = kNobody;
            if (e.kind == event_kind::kRepaid && e.subject != 0 && e.object != 0 && agenda_->household_of(static_cast<PersonId>(e.object)) == house &&
                (loan_value::field(e.value, 0) & loan_value::kByYou) == 0) {
                code = (loan_value::field(e.value, 0) & loan_value::kAll) != 0 ? chat_code::kRepaid : chat_code::kRepaidPart;
                other = static_cast<PersonId>(e.subject);
            } else if (e.kind == event_kind::kDebtForgiven && e.subject != 0 && e.object != 0 &&
                       agenda_->household_of(static_cast<PersonId>(e.object)) == house &&
                       (loan_value::field(e.value, 0) == loan_value::kCouldNot || loan_value::field(e.value, 0) == loan_value::kForgiven ||
                        loan_value::field(e.value, 0) == loan_value::kAskedForgive)) {
                code = chat_code::kForgiven;
                other = static_cast<PersonId>(e.subject);
            }
            if (code == 0 || !alive_in(world, other, castro_)) continue;
            const PersonId other_house = agenda_->household_of(other);
            if (other_house == kNobody || other_house == house) continue;
            if (std::any_of(told.begin(), told.end(), [&](const auto& t) { return t.first == other_house; })) continue;
            told.emplace_back(other_house, code);
        }
        for (const auto& [other_house, code] : told) {
            PersonId head = kNobody;
            for (const PersonId id : world.people().living()) {
                if (all[id - 1].home == castro_ && agenda_->household_of(id) == other_house && old_enough(id) && !bedridden(id) &&
                    (head == kNobody || all[id - 1].birth_day < all[head - 1].birth_day)) {
                    head = id;
                }
            }
            if (assembly_ != nullptr) {
                std::vector<PersonId> members;
                for (const PersonId id : world.people().living()) {
                    if (agenda_->household_of(id) == other_house) members.push_back(id);
                }
                if (const PersonId h = assembly_->head_of(world, members, today); h != kNobody && old_enough(h) && !bedridden(h)) head = h;
            }
            if (head == kNobody || came_today(head)) continue;
            // A part given back comes every week: told once in 28 days by the same house.
            if (code == chat_code::kRepaidPart) {
                bool told_lately = false;
                for (const Event& e : world.events().between(today - 28, today - 1)) {
                    told_lately = told_lately || (e.kind == event_kind::kApproach && e.object == led_ &&
                                                  approach_code::motive_of(e.value) == approach_code::kChat &&
                                                  approach_code::detail_of(e.value) == chat_code::kRepaidPart &&
                                                  agenda_->household_of(static_cast<PersonId>(e.subject)) == other_house);
                }
                if (told_lately) continue;
            }
            today_.push_back(Approach{head, approach_code::kChat, static_cast<std::uint8_t>(agenda_code::kEvening), false, code});
        }
    }
    // P1175: someone of another house comes to her house this evening (the arrival and a company
    // line, neither cuts nor asks); the evening's chat is theirs.
    if (talk_enabled()) {
        draw_visitor(world, start[agenda_code::kEvening] ? &*start[agenda_code::kEvening] : nullptr, visitors_week);
        if (visitor_.who != kNobody) {
            today_.push_back(Approach{visitor_.who, approach_code::kChat, static_cast<std::uint8_t>(agenda_code::kEvening), false,
                                      chat_code::kVisitor});
        }
    }
    // Chats, slot by slot: someone at the same place as she really is (at
    // home, only the house). Nobody who came up to her today already or chatted
    // within charla_dias_misma_persona days (P585), and from her own house at
    // most charlas_casa_dia a day (P586): if only they are left, no chat.
    const auto ours = [&](PersonId id) { return house != kNobody && agenda_->household_of(id) == house; };
    std::int32_t house_chats = 0;
    for (std::size_t slot = 0; slot < agenda_code::kSlots && count < p.max_per_day; ++slot) {
        if (taken[slot] || busy[slot]) continue;
        Rng rng = world.stream(stream_key(16 + slot, led_, today));
        if (!rng.chance(p.chance[approach_code::kChat]) && !(slot == agenda_code::kEvening && visitor_.who != kNobody)) continue;
        if (!start[slot]) continue;
        const SlotPlan* mine = &*start[slot];
        std::vector<PersonId> who;
        const bool visiting = slot == agenda_code::kEvening && away_evening;
        const bool visited = slot == agenda_code::kEvening && visitor_.who != kNobody;  // P1175
        if (visited) {
            // P1175: the chat of that evening comes from who came (the usual draw, no forced matter),
            // not if they chatted with her within charla_dias_misma_persona days (CH7, P585).
            if (talk_enabled() && std::find(recent_chatters.begin(), recent_chatters.end(), visitor_.who) == recent_chatters.end()) {
                Rng trng = world.stream(talk_stream_key(1 + slot, led_, today));
                bool topic = false;
                PersonId chosen = kNobody;
                const std::array<PersonId, 1> guest{visitor_.who};
                draw_talk(world, slot, guest, trng, topic, chosen);
                if (topic) add(approach_code::kChat, chosen, slot, chat_code::kTopic);
            }
            continue;
        }
        if (visiting) {
            who = visit_.there;  // P1049: the chats of that evening come from the visited house
        } else if (mine->place == agenda_code::kHome) {
            for (const PersonId id : housemates) {
                const SlotPlan* theirs = agenda_->plan(id, slot);
                if (theirs != nullptr && theirs->place == agenda_code::kHome) who.push_back(id);
            }
        } else {
            for (const PersonId id : world.people().living()) {
                if (id == led_ || all[id - 1].home != castro_ || !old_enough(id) || bedridden(id)) continue;
                const SlotPlan* theirs = agenda_->plan(id, slot);
                if (theirs != nullptr && theirs->place == mine->place) who.push_back(id);
            }
        }
        std::erase_if(who, [&](PersonId id) {
            return came_today(id) ||
                   std::find(recent_chatters.begin(), recent_chatters.end(), id) != recent_chatters.end() ||
                   (house_chats >= p.house_chats_day && ours(id));
        });
        if (who.empty()) continue;
        // M2: first the topic, then who brings it (§3); without any, a chat without
        // content only with p_charla_sin_tema (P530).
        PersonId chosen = kNobody;
        bool topic = false;
        if (talk_enabled()) {
            Rng trng = world.stream(talk_stream_key(1 + slot, led_, today));
            draw_talk(world, slot, who, trng, topic, chosen);
            // P952: no topic, and someone she kept a promise with is here: the thanks, a
            // company line (no cut, no answer), once per promise.
            PersonId thanks = kNobody;
            if (!topic) {
                for (const PersonId id : owed) {
                    if (thanks == kNobody && std::find(who.begin(), who.end(), id) != who.end()) thanks = id;
                }
            }
            if (thanks != kNobody) {
                std::erase(owed, thanks);
                house_chats += ours(thanks) ? 1 : 0;
                phrases_used.push_back(chat_code::kThanks);
                add(approach_code::kChat, thanks, slot, chat_code::kThanks);
                continue;
            }
            // A4: on the quiet days only the cares and the child (topics 2 and 3); in her days of
            // parida, nobody asks her for work (the hut, a small request).
            if (quiet || no_asks) {
                std::uint8_t drawn = talk_topic::kNone;
                for (const TalkLine& l : talks_) {
                    if (l.slot == slot) drawn = l.topic;
                }
                const bool keep = topic && (quiet ? drawn == talk_topic::kIllHungry || drawn == talk_topic::kLifeEvent
                                                  : drawn != talk_topic::kWork && drawn != talk_topic::kRequest);
                if (!keep && (quiet || topic)) {
                    std::erase_if(talks_, [&](const TalkLine& l) { return l.slot == slot; });
                    continue;
                }
            }
            if (!topic && !trng.chance(data_.talk->params.p_no_topic)) {
                // P926: no candidate and no chat without content: the company line of M1
                // (P588) with p_compania, a line in passing that never cuts and asks nothing.
                if (!trng.chance(data_.talk->params.p_company)) continue;
            } else if (!topic) {
                chosen = pick(who, rng);
                const std::uint8_t none = tmpl_code("sin_tema");
                if (none != 0xFF) {
                    TalkLine line;
                    line.who = chosen;
                    line.slot = static_cast<std::uint8_t>(slot);
                    line.tmpl = none;
                    line.text = static_cast<std::uint8_t>(trng.uniform_int(
                        0, static_cast<std::int64_t>(data_.talk->templates[none].texts.size()) - 1));
                    talks_.push_back(line);
                    topic = true;  // a line of the bank (tema 0): its words are the talk's
                }
            }
        }
        if (quiet && !topic) continue;  // A4: no company line on the quiet days
        if (chosen == kNobody) chosen = pick(who, rng);
        const bool hearth = (mine->place == agenda_code::kHome && ours(chosen)) || visiting;
        house_chats += ours(chosen) ? 1 : 0;
        // The words (P588, with Iria's conditions): at home, by the fire (the
        // bedtime one only in the evening); elsewhere, «mientras trabajáis» only
        // if both are at a task, «por los tuyos» never from her own house.
        const SlotPlan* theirs = agenda_->plan(chosen, slot);
        const bool working = mine->activity != agenda_code::kRest && theirs != nullptr && theirs->activity != agenda_code::kRest;
        std::vector<std::uint8_t> phrases;
        if (visiting) {
            phrases = {chat_code::kHearth, chat_code::kPokes, chat_code::kStays};  // by the fire of the house she visits
        } else if (hearth) {
            phrases = {chat_code::kHearth, chat_code::kPokes};
            if (slot == agenda_code::kEvening) phrases.push_back(chat_code::kBedtime);
        } else {
            phrases = {chat_code::kComes, chat_code::kWeather, chat_code::kRoad, chat_code::kStays};
            if (working) phrases.push_back(chat_code::kWorking);
            if (!ours(chosen)) phrases.push_back(chat_code::kYours);
        }
        std::vector<std::uint8_t> fresh = phrases;
        std::erase_if(fresh, [&](std::uint8_t c) {
            return std::find(phrases_used.begin(), phrases_used.end(), c) != phrases_used.end();
        });
        if (fresh.empty()) fresh = phrases;
        const std::uint8_t phrase =
            fresh[static_cast<std::size_t>(rng.uniform_int(0, static_cast<std::int64_t>(fresh.size()) - 1))];
        phrases_used.push_back(phrase);
        add(approach_code::kChat, chosen, slot, topic ? chat_code::kTopic : phrase);
    }
    // Stable: two approaches of one slot (P1049's thanks and a chat) keep their order on every platform.
    std::stable_sort(today_.begin(), today_.end(), [](const Approach& a, const Approach& b) { return a.slot < b.slot; });
    // Only the first charlas_que_cortan chats from outside her house stop the
    // time (P501, P586), and "¿cómo estás?" only on a day her body did not cut
    // already (P547).
    std::int32_t chats = 0;
    bool house_cut = false;  // P948: once a day
    // P948: a fact of her house that already cut as cut_house (a birth or a death in it,
    // a fever or a mal de pecho of a housemate): one fact, one cut.
    const auto cut_as_house = [&](const TalkFact& f) {
        return (f.source == talk_source::kBirth || f.source == talk_source::kDeath || f.source == talk_source::kCatarro ||
                f.source == talk_source::kInBed) &&
               (ours(f.house) || ours(f.about));
    };
    // M2b (P1153): a dispute of her house told by someone from outside it cuts, unless that fact
    // already cut by P806 (her house's fight or set aside: one fact, one cut); and a complaint
    // to her face (7h-7l with her house pointed at) cuts too.
    const auto face_cut = [&](const TalkLine& l) {
        if (ours(l.who)) return false;
        const TalkFact& f = l.fact;
        if (f.source == talk_source::kWhatHappened) return ours(f.other);
        if (!is_dispute_source(f.source) || !(ours(f.house) || ours(f.other))) return false;
        if (f.source == talk_source::kSetAside) return false;
        return !(f.source == talk_source::kDisputeClosed && conflict_value::outcome_of(f.value) == conflict_code::kFight);
    };
    for (Approach& a : today_) {
        if (a.motive == approach_code::kHowAreYou) a.cuts = !body_cut;
        if (a.motive != approach_code::kChat || a.detail == chat_code::kVisitThanks || a.detail == chat_code::kVisitor ||
            a.detail >= chat_code::kRepaid) {
            continue;  // E2d: the lines of what is given back or forgiven are company too
        }
        if (talk_enabled()) {
            // M2 (§6): the first chats with a topic from outside her house cut; after
            // them, only the grave ones; a chat without topic never.
            TalkLine* line = nullptr;
            for (TalkLine& l : talks_) {
                if (l.slot == a.slot) line = &l;
            }
            if (line == nullptr || line->topic == talk_topic::kNone) {
                a.cuts = false;
                continue;
            }
            // P1290: a line that asks for nothing is heard in passing: it never cuts nor takes a cut.
            if (data_.talk->no_answer(line->tmpl, line->text)) {
                a.cuts = false;
                line->cuts = false;
                continue;
            }
            line->grave = grave_talk(world, *line);
            // P930: after the first, a chat from outside cuts only if its topic is unexpected
            // (2 of another house, 3, 6, 7 or 8: the same definition as CH4).
            const bool other_house = line->fact.house == kNobody || !ours(line->fact.house);
            const bool unexpected = (line->topic == talk_topic::kIllHungry && other_house) || line->topic == talk_topic::kLifeEvent ||
                                    line->topic == talk_topic::kErrand || line->topic == talk_topic::kGrievance ||
                                    line->topic == talk_topic::kGossip || line->topic == talk_topic::kDispute;
            a.cuts = (!ours(a.who) && chats < p.chats_that_cut && (chats == 0 || unexpected)) || line->grave || face_cut(*line);
            // P948: the unexpected of her own house (topics 2 and 3) cuts too, once a day and
            // outside charlas_que_cortan, unless that fact already cut as her house's.
            if (!a.cuts && house_cuts_on_ && !house_cut && ours(a.who) &&
                (line->topic == talk_topic::kIllHungry || line->topic == talk_topic::kLifeEvent) && !cut_as_house(line->fact)) {
                a.cuts = true;
                house_cut = true;
                line->house_cut = true;
            }
            line->cuts = a.cuts;
            chats += ours(a.who) ? 0 : 1;
            continue;
        }
        if (ours(a.who)) {
            a.cuts = false;
            continue;
        }
        a.cuts = chats < p.chats_that_cut;
        ++chats;
    }
    // P949: a day with nothing to decide so far ends with the evening's news.
    // P1049: not on the day of a visit (she is not at home); P1099: not out chasing or watching.
    // P1175: nor when someone came to see her (their chat takes its place).
    if (evening_on_ && talk_enabled() && start[agenda_code::kEvening] && !visit_.went && !busy[agenda_code::kEvening] &&
        visitor_.who == kNobody && !quiet &&  // A4: no evening news on the quiet days
        !day_has_something(world, body_cut)) {
        draw_evening(world, *start[agenda_code::kEvening], housemates);
    }
    for (const Approach& a : today_) {
        world.record_event(event_kind::kApproach, a.who, led_, approach_code::value(a.motive, a.slot, a.detail));
    }
}

void LifeSystem::on_day(World& world) {
    if (mode_ != play_mode::kLife) return;
    if (led_ != kNobody && !alive_in(world, led_, castro_)) {
        // Dead or gone: the front-end asks for someone else (P439).
        led_ = kNobody;
        routines_ = {};
    }
    talks_.clear();
    if (talk_enabled() && can_lead(world, led_)) {
        rewarn_promises(world);  // P966: before the day's chats and cuts read it
        collect_facts(world);
    }
    draw_approaches(world);
    if (talk_enabled() && can_lead(world, led_)) {
        std::sort(talks_.begin(), talks_.end(), [](const TalkLine& a, const TalkLine& b) { return a.slot < b.slot; });
        settle_talks(world);
        settle_food(world);
        settle_repaid(world);
        settle_promises(world);
    }
    take_outlook(world, world.days_elapsed() + 1);
}

bool LifeSystem::close_kin(const World& world, PersonId id) const noexcept {
    const std::span<const Person> all = world.people().all();
    if (id == kNobody || led_ == kNobody || id == led_ || id > all.size() || led_ > all.size()) return false;
    const Person& d = all[id - 1];
    if (d.home != all[led_ - 1].home) return false;  // of another castro: not known at dawn
    const Person& me = all[led_ - 1];
    if (d.mother == led_ || d.father == led_ || me.mother == id || me.father == id) return true;
    return (d.mother != kNobody && d.mother == me.mother) || (d.father != kNobody && d.father == me.father);
}

std::vector<TimeCut> LifeSystem::life_cuts(const World& world, const DayStart& start) const {
    std::vector<TimeCut> cuts;
    if (mode_ != play_mode::kLife || led_ == kNobody || agenda_ == nullptr) return cuts;
    cuts.reserve(16);  // also keeps GCC 13 -O3 from a false -Wstringop-overflow
    const std::int64_t today = world.days_elapsed();
    const auto cut = [&](std::size_t slot, std::uint8_t kind, std::uint8_t detail, std::uint64_t who) {
        TimeCut& t = cuts.emplace_back();
        t.slot = static_cast<std::uint8_t>(slot);
        t.kind = kind;
        t.detail = detail;
        t.who = who;
    };
    // The morning: her body at dawn, the house, the assembly.
    if (start.health == needs_code::kFever || start.health == needs_code::kChest) cut(0, cut_code::kBody, cut_body::kIll, led_);
    if (food_ != nullptr && (start.hunger_days == 1 || start.hunger_days == food_->data().params.hunger_low_days)) {
        cut(0, cut_code::kBody, cut_body::kHungry, led_);
    }
    const auto housemate = [&](PersonId id) {
        return id == led_ || std::find(start.housemates.begin(), start.housemates.end(), id) != start.housemates.end();
    };
    for (const Event& e : world.events().between(today - 1, today)) {
        if (e.day == today && (e.kind == event_kind::kBirth || e.kind == event_kind::kDeath)) {
            // A birth: the mother is the object... or the subject is the baby; both read through the house.
            const bool ours = housemate(e.subject) || housemate(e.object);
            // P1627: her parents, children, brothers and sisters of another house (the hunger kills
            // by day: told at night, as before).
            if (!ours && e.kind == event_kind::kDeath && e.value != death_cause::kHunger &&
                close_kin(world, static_cast<PersonId>(e.subject))) {
                const std::span<const Person> all = world.people().all();
                const bool of_birth = e.value == death_cause::kChildbirth || all[e.subject - 1].birth_day == today;
                cut(of_birth ? agenda_code::kAfternoon : 0, cut_code::kHouse, cut_house::kKinDeath, e.subject);
            }
            if (ours && e.subject != led_) {
                // P1286: a birth is told when the pains come, in the afternoon; so is a
                // death of that birth (the mother in childbirth, the baby the same day).
                const std::span<const Person> all = world.people().all();
                const bool of_birth = e.kind == event_kind::kBirth ||
                                      (e.subject >= 1 && e.subject <= all.size() &&
                                       (e.value == death_cause::kChildbirth || all[e.subject - 1].birth_day == today));
                cut(of_birth ? agenda_code::kAfternoon : 0, cut_code::kHouse,
                    e.kind == event_kind::kBirth ? cut_house::kBirth : cut_house::kDeath, e.subject);
            }
        }
        if (e.day == today - 1 && housemate(e.subject) && e.subject != led_ &&
            (e.kind == event_kind::kChestIllness || (e.kind == event_kind::kCatarro && e.value >= 4))) {
            cut(0, cut_code::kHouse, cut_house::kIll, e.subject);
        }
    }
    if (assembly_ != nullptr && assembly_->is_assembly_day(world, castro_, today)) cut(0, cut_code::kAssembly, 0, 0);
    // P966: the task of her house changed in the slot of a promise of today: the dawn says
    // it (once a day, however many promises).
    for (const Event& e : world.events().between(today, today)) {
        if (e.kind == event_kind::kPromise && static_cast<PersonId>(e.subject) == led_ &&
            ((e.value >> 8) & 0xFF) == promise_state::kRewarned && promise_warned_of(e.value) != agenda_code::kNone) {
            cut(0, cut_code::kPromiseTask, 0, static_cast<std::uint64_t>(e.object));
            break;
        }
    }
    // P806 (QA 1 of 3b): a fight in which her house is a party, or her house
    // set aside, cuts the evening (the conflicts run at the end of the day).
    for (const Event& e : world.events().between(today, today)) {
        if (e.kind == event_kind::kSetAside && e.value == 1 && housemate(static_cast<PersonId>(e.subject))) {
            cut(agenda_code::kSlots - 1, cut_code::kConflict, cut_conflict::kSetAside, static_cast<std::uint64_t>(e.object));
        }
        if (e.kind != event_kind::kConflictClosed || conflict_value::outcome_of(e.value) != conflict_code::kFight) continue;
        // The object is a house of ours in scale A, or when a neighbour complains (bits 44-55 of the value).
        const auto v = static_cast<std::uint64_t>(e.value);
        const bool object_house = ((v >> 44) & 0xF) == conflict_scale::kA || ((v >> 48) & 0xFF) != 0;
        if ((e.subject != 0 && housemate(static_cast<PersonId>(e.subject))) ||
            (object_house && housemate(static_cast<PersonId>(e.object)))) {
            cut(agenda_code::kSlots - 1, cut_code::kConflict, cut_conflict::kFight, conflict_value::id_of(e.value));
        }
    }
    // P1050: the evening of a visit stops the time (where she goes and who is there).
    if (today_day_ == today && visit_.day == today && visit_.went) {
        cut(agenda_code::kEvening, cut_code::kVisit, visit_.state, visit_.target);
    }
    // Slot by slot: who comes, the storm, the body.
    const DayWeather* w = needs_ != nullptr ? &needs_->weather_today(world) : nullptr;
    const NeedsParams* np = needs_ != nullptr ? &needs_->data().params : nullptr;
    bool soaked = false;
    std::size_t last_build = agenda_code::kSlots;
    for (std::size_t s = 0; s < agenda_code::kSlots; ++s) {
        if (today_day_ == today) {
            for (const Approach& a : today_) {
                if (a.slot == s && a.cuts) cut(s, cut_code::kApproach, a.motive, a.who);
            }
        }
        if (w != nullptr && w->rain[s] == weather_code::kStorm && (s == 0 || w->rain[s - 1] != weather_code::kStorm)) {
            cut(s, cut_code::kStorm, 0, 0);
        }
        if (np != nullptr) {
            const Fixed level = start.levels[s];
            const Fixed before = s == 0 ? Fixed::from_int(100) : start.levels[s - 1];
            if (level < np->level_exhausted && before >= np->level_exhausted) {
                cut(s, cut_code::kBody, cut_body::kExhausted, led_);
            } else if (level < np->level_very && before >= np->level_very) {
                cut(s, cut_code::kBody, cut_body::kVeryTired, led_);
            }
            if (!soaked && start.exposure.rained_on[s] && start.exposure.excess_min > 0) {
                soaked = true;
                cut(s, cut_code::kBody, cut_body::kSoaked, led_);
            }
        }
        const SlotPlan* plan = agenda_->plan(led_, s);
        if (plan != nullptr && plan->activity == build_activity_) last_build = s;
    }
    // A task of the house's work done today, if she worked on it.
    if (construction_ != nullptr && last_build < agenda_code::kSlots) {
        for (const Event& e : world.events().between(today, today)) {
            if (e.kind != event_kind::kWorkTaskDone) continue;
            const ConstructionSystem::Work* work = construction_->find(static_cast<WorkId>(e.subject));
            if (work != nullptr && housemate(work->owner)) {
                cut(last_build, cut_code::kTaskDone, 0, e.subject);
                break;
            }
        }
    }
    std::stable_sort(cuts.begin(), cuts.end(), [](const TimeCut& a, const TimeCut& b) { return a.slot < b.slot; });
    return cuts;
}

std::vector<TimeCut> LifeSystem::common_cuts(const World& world, SettlementId castro) const {
    std::vector<TimeCut> cuts;
    const std::int64_t today = world.days_elapsed();
    const std::span<const Person> all = world.people().all();
    for (const Event& e : world.events().between(today, today)) {
        const bool here = e.subject >= 1 && e.subject <= all.size() && all[e.subject - 1].home == castro;
        if (here && e.kind == event_kind::kDeath) cuts.push_back(TimeCut{0, cut_code::kDeath, 0, e.subject});
        if (here && e.kind == event_kind::kChestIllness) cuts.push_back(TimeCut{0, cut_code::kChestIll, 0, e.subject});
        // M1c (ADR 0075; P1004, P1005): the fire of a burn that reached a field,
        // a roof or a neighbour, a soil loss, the eve of a common burn (once a day each).
        if (const std::uint8_t mc = MountainSystem::cut_of(e); mc != mountain_code::kCutNone) {
            const bool object_here = e.object >= 1 && e.object <= all.size() && all[e.object - 1].home == castro;
            const bool mine = e.kind == event_kind::kFireEscape ? here || object_here : static_cast<SettlementId>(e.object) == castro;
            const std::uint8_t code = mc == mountain_code::kCutWind || mc == mountain_code::kCutLate ? cut_code::kBurnEve : cut_code::kFireEscape;
            if (mine && std::none_of(cuts.begin(), cuts.end(), [&](const TimeCut& c) { return c.kind == code; })) {
                cuts.push_back(TimeCut{0, code, mc, code == cut_code::kBurnEve ? static_cast<std::uint64_t>(e.value) : e.subject});
            }
        }
    }
    if (assembly_ != nullptr && assembly_->is_assembly_day(world, castro, today + 1)) {
        cuts.push_back(TimeCut{0, cut_code::kAssemblyEve, 0, 0});
    }
    food_cuts(world, castro, cuts);
    return cuts;
}

// QA 4 (calidad-0082 §17.1, §17.4, §17.6): the cuts of the food, read from the
// larder (one word on every screen). P1536: a house in «escasez» of food that
// does not reach the harvest (LarderHouse::reaches_harvest), once a house
// every aviso_comida_rearme days, and once more if it still does not reach
// with aviso_comida_dias_ultimo days left and nobody lent it nor opened the
// reserve since. P1538: a house in «escasez» of the seed of a crop within
// pedir_simiente_dias before its sowing, on the day of the kin's weekly round
// (lend_week), once a house, crop and sowing. P1530 (test 1): only with an
// order that passes its checks (FoodSystem::lend_suggestion, reserve_possible).
void LifeSystem::food_cuts(const World& world, SettlementId castro, std::vector<TimeCut>& cuts) const {
    if (food_ == nullptr || larder_ == nullptr || !food_->enabled_for(castro) || !larder_->enabled_for(castro)) return;
    const std::span<const LarderHouse> houses = larder_->houses(castro);
    if (houses.empty()) return;
    const std::int64_t today = world.days_elapsed();
    const LifeParams& p = data_.params;
    std::vector<HouseFood> food;  // read only when a cut is near (0041)
    const auto food_houses = [&]() -> std::span<const HouseFood> {
        if (food.empty()) food = food_->houses(world, castro);
        return food;
    };
    constexpr std::int32_t kFirst = 1;
    constexpr std::int32_t kSecond = 2;
    constexpr std::int32_t kSeedMark = 0x100;  // + crop
    for (const LarderHouse& h : houses) {
        if (h.need_day <= 0) continue;
        const std::uint8_t st = h.state[larder_code::kFood];
        if (st == larder_code::kScarce && !h.reaches_harvest()) {
            const auto first = food_warned_.find({h.house, kFirst});
            const auto second = food_warned_.find({h.house, kSecond});
            const bool fresh = first == food_warned_.end() || today - first->second >= p.food_warn_rearm_days;
            std::int32_t mark = 0;
            if (first != food_warned_.end() && first->second == today) {
                cuts.push_back(TimeCut{0, cut_code::kFoodLow, static_cast<std::uint8_t>(kFirst), h.house});  // asked again today
            } else if (second != food_warned_.end() && second->second == today) {
                cuts.push_back(TimeCut{0, cut_code::kFoodLow, static_cast<std::uint8_t>(kSecond), h.house});
            } else if (fresh) {
                mark = kFirst;
            } else if (p.food_warn_last_days > 0 && h.days_left() < p.food_warn_last_days && second == food_warned_.end() &&
                       today - first->second >= p.food_warn_last_days) {  // not the day after the first: it had its days
                // The second, only if nobody lent nor opened the reserve since the first.
                bool helped = false;
                for (const Event& e : world.events().between(first->second, today)) {
                    helped = helped || (e.kind == event_kind::kLoan &&
                                        std::find(h.members.begin(), h.members.end(), static_cast<PersonId>(e.object)) != h.members.end());
                }
                if (!helped) mark = kSecond;
            }
            if (mark != 0) {
                const std::span<const HouseFood> hs = food_houses();
                if (food_->lend_suggestion(world, castro, hs, h.house) != kNobody || food_->reserve_possible(world, castro, hs, h.house)) {
                    if (mark == kFirst) food_warned_.erase({h.house, kSecond});
                    food_warned_[{h.house, mark}] = today;
                    cuts.push_back(TimeCut{0, cut_code::kFoodLow, static_cast<std::uint8_t>(mark), h.house});
                }
            }
        }
        // P1861 (economia.md §20.4): a house reaches the long hunger today (event 182, once an episode),
        // only with an order that passes (P1530).
        for (const Event& e : world.events().between(today, today)) {
            if (e.kind != event_kind::kHungerHouse || e.value != 3 || static_cast<PersonId>(e.subject) != h.house ||
                static_cast<SettlementId>(e.object) != castro) {
                continue;
            }
            const std::span<const HouseFood> hs = food_houses();
            if (food_->lend_suggestion(world, castro, hs, h.house) != kNobody || food_->reserve_possible(world, castro, hs, h.house)) {
                cuts.push_back(TimeCut{0, cut_code::kFoodLow, static_cast<std::uint8_t>(3), h.house});
            }
        }
        if (today % 7 != 0) continue;  // the seed: after the kin's weekly round (lend_week)
        for (std::size_t crop = 0; crop < food_code::kCrops; ++crop) {
            if (((static_cast<unsigned>(h.seed_window) >> crop) & 1U) == 0 || h.state[larder_code::kSeedFirst + crop] != larder_code::kScarce ||
                !food_->in_seed_ask_window(world, crop)) {
                continue;
            }
            const std::pair<PersonId, std::int32_t> key{h.house, kSeedMark + static_cast<std::int32_t>(crop)};
            const auto it = food_warned_.find(key);
            if (it != food_warned_.end() && it->second == today) {
                cuts.push_back(TimeCut{0, cut_code::kSeedLow, static_cast<std::uint8_t>(crop), h.house});  // asked again today
                continue;
            }
            if (it != food_warned_.end() && today - it->second < kDaysPerYear / 2) continue;  // once a sowing
            if (food_->lend_suggestion(world, castro, food_houses(), h.house, crop) == kNobody) continue;
            food_warned_[key] = today;
            cuts.push_back(TimeCut{0, cut_code::kSeedLow, static_cast<std::uint8_t>(crop), h.house});
        }
    }
}

std::uint64_t LifeSystem::state_hash() const noexcept {
    std::uint64_t h = hash_mix(kHashSeed, mode_);
    h = hash_mix(h, castro_);
    h = hash_mix(h, led_);
    if (community_last_ != kNoOrder) h = hash_mix(h, community_last_);
    for (const Routine& r : routines_) {
        h = hash_mix(h, r.activity);
        h = hash_mix(h, r.place);
        h = hash_mix(h, static_cast<std::uint64_t>(r.since));
    }
    h = hash_mix(h, outlook_.ill);
    h = hash_mix(h, outlook_.recent);
    h = hash_mix(h, outlook_.worn_out);
    h = hash_mix(h, outlook_.house);
    h = hash_mix(h, outlook_.bedridden.size());
    for (const PersonId id : outlook_.bedridden) h = hash_mix(h, id);
    h = hash_mix(h, outlook_.food_asker);
    // M2 (only when there is something: M1 games keep their hash).
    for (const TalkFact& f : facts_) {
        for (const std::uint64_t v : {static_cast<std::uint64_t>(f.day), static_cast<std::uint64_t>(f.until), std::uint64_t{f.source},
                                      std::uint64_t{f.tmpl}, std::uint64_t{f.with_you}, std::uint64_t{f.about}, std::uint64_t{f.house},
                                      std::uint64_t{f.other}, static_cast<std::uint64_t>(f.value), f.key}) {
            h = hash_mix(h, v);
        }
    }
    for (const Known& k : known_) {
        for (const std::uint64_t v : {static_cast<std::uint64_t>(k.day), k.key, std::uint64_t{k.topic}, std::uint64_t{k.tmpl},
                                      std::uint64_t{k.grade}, std::uint64_t{k.teller}, std::uint64_t{k.about}}) {
            h = hash_mix(h, v);
        }
    }
    for (const Promise& pr : promises_) {
        for (const std::uint64_t v : {static_cast<std::uint64_t>(pr.day), std::uint64_t{pr.slot}, std::uint64_t{pr.kind},
                                      std::uint64_t{pr.activity}, std::uint64_t{pr.place}, std::uint64_t{pr.with}, pr.key}) {
            h = hash_mix(h, v);
        }
        if (pr.warned != agenda_code::kNone) h = hash_mix(h, std::uint64_t{pr.warned});  // P961
        if (pr.visit != kNobody || pr.visit_words != visit_words::kHouse) h = hash_mix(hash_mix(h, std::uint64_t{pr.visit}), std::uint64_t{pr.visit_words});  // Q2-5
        if (pr.told != kNobody) h = hash_mix(h, std::uint64_t{pr.told});  // P971
    }
    for (const Witness& x : witnesses_) {  // P957
        h = hash_mix(hash_mix(hash_mix(h, static_cast<std::uint64_t>(x.day)), x.key), std::uint64_t{x.person});
    }
    for (const Said& s : said_) {
        h = hash_mix(hash_mix(hash_mix(hash_mix(h, static_cast<std::uint64_t>(s.day)), s.key), std::uint64_t{s.house}), std::uint64_t{s.grade});
    }
    for (std::size_t i = 0; i < trust_.size(); ++i) {
        if (trust_[i] != 0) h = hash_mix(hash_mix(h, i), static_cast<std::uint64_t>(static_cast<std::int64_t>(trust_[i])));
    }
    for (const Gossip& g : gossip_) {
        h = hash_mix(hash_mix(hash_mix(h, static_cast<std::uint64_t>(g.day)), std::uint64_t{g.about}), static_cast<std::uint64_t>(g.value));
    }
    if (outlook_.chest) h = hash_mix(h, std::uint64_t{0xC4E57});  // P1164
    if (outlook_.in_bed) h = hash_mix(h, std::uint64_t{0xBED});    // P1207
    for (const HouseNews& n : news_) {  // P1175
        for (const std::uint64_t v : {static_cast<std::uint64_t>(n.day), static_cast<std::uint64_t>(n.until), std::uint64_t{n.why},
                                      std::uint64_t{n.about}, std::uint64_t{n.came.size()}}) {
            h = hash_mix(h, v);
        }
        for (const PersonId c : n.came) h = hash_mix(h, c);
    }
    for (const Side& x : sides_) {  // P1156
        for (const std::uint64_t v : {static_cast<std::uint64_t>(x.day), std::uint64_t{x.conflict}, std::uint64_t{x.house}, std::uint64_t{x.side}}) {
            h = hash_mix(h, v);
        }
    }
    return h;
}

// Bytes of each M2 record as save() writes it (QA 1 M2, Q2: the load check must
// match the writer, or a long list is rejected). Keep beside save().
namespace {
constexpr std::size_t kFactBytes = 8 + 8 + 1 + 1 + 1 + 4 + 4 + 4 + 8 + 8;  // 47
constexpr std::size_t kKnownBytes = 8 + 8 + 1 + 1 + 1 + 4 + 4;             // 27
constexpr std::size_t kPromiseBytes = 8 + 1 + 1 + 1 + 1 + 4 + 8;           // 24
constexpr std::size_t kSaidBytes = 8 + 8 + 4 + 1;                          // 21
constexpr std::size_t kGossipBytes = 8 + 4 + 8;                            // 20
constexpr std::size_t kWitnessBytes = 8 + 8 + 4;                           // 20
}  // namespace

void LifeSystem::save(Writer& out) const {
    if (mode_ == play_mode::kCommon) return;  // El común: an empty block, as before this system existed
    out.u64(data_.fingerprint);
    out.u8(mode_);
    out.u32(castro_);
    out.u32(led_);
    for (const Routine& r : routines_) {
        out.u8(r.activity);
        out.u8(r.place);
        out.i64(r.since);
    }
    out.u8(static_cast<std::uint8_t>((outlook_.ill ? 1U : 0U) | (outlook_.recent ? 2U : 0U) | (outlook_.worn_out ? 4U : 0U) |
                                     (outlook_.chest ? 8U : 0U) | (outlook_.in_bed ? 16U : 0U)));
    out.u32(outlook_.house);
    out.u32(static_cast<std::uint32_t>(outlook_.bedridden.size()));
    for (const PersonId id : outlook_.bedridden) out.u32(id);
    out.u32(outlook_.food_asker);
    out.u32(community_last_);  // P594; a block of before ends above
    // M2 (conversacion.md §12.3): only if there is something, so an M1 block stays as it was.
    const bool any_trust = std::any_of(trust_.begin(), trust_.end(), [](std::int32_t t) { return t != 0; });
    // P1175: the news of her house, last and only if any (all the sections before are written then).
    // P1156: the sides she knows, after the news (which is then written, maybe empty).
    const bool news = !news_.empty() || !sides_.empty();
    if (facts_.empty() && known_.empty() && promises_.empty() && said_.empty() && !any_trust && gossip_.empty() &&
        witnesses_.empty() && !news) {
        return;
    }
    out.u64(data_.talk ? data_.talk->fingerprint : 0);
    out.u32(static_cast<std::uint32_t>(facts_.size()));
    for (const TalkFact& f : facts_) {
        out.i64(f.day);
        out.i64(f.until);
        out.u8(f.source);
        out.u8(f.tmpl);
        out.u8(f.with_you ? 1 : 0);
        out.u32(f.about);
        out.u32(f.house);
        out.u32(f.other);
        out.i64(f.value);
        out.u64(f.key);
    }
    out.u32(static_cast<std::uint32_t>(known_.size()));
    for (const Known& k : known_) {
        out.i64(k.day);
        out.u64(k.key);
        out.u8(k.topic);
        out.u8(k.tmpl);
        out.u8(k.grade);
        out.u32(k.teller);
        out.u32(k.about);
    }
    out.u32(static_cast<std::uint32_t>(promises_.size()));
    for (const Promise& pr : promises_) {
        out.i64(pr.day);
        out.u8(pr.slot);
        out.u8(pr.kind);
        out.u8(pr.activity);
        out.u8(pr.place);
        out.u32(pr.with);
        out.u64(pr.key);
    }
    out.u32(static_cast<std::uint32_t>(said_.size()));
    for (const Said& s : said_) {
        out.i64(s.day);
        out.u64(s.key);
        out.u32(s.house);
        out.u8(s.grade);
    }
    out.u32(static_cast<std::uint32_t>(trust_.size()));
    for (const std::int32_t t : trust_) out.i32(t);
    // P953, and P957 and P961 after it, only if any (a block of before ends above).
    const bool warned = std::any_of(promises_.begin(), promises_.end(), [](const Promise& pr) { return pr.warned != agenda_code::kNone; });
    // QA 2 of M2 (Q2-5 b, Q2-11): whom each visit is to, last and only if any.
    const bool visits = std::any_of(promises_.begin(), promises_.end(), [](const Promise& pr) {
        return pr.visit != kNobody || pr.visit_words != visit_words::kHouse;
    });
    // P971: who told her, last and only if any.
    const bool told = std::any_of(promises_.begin(), promises_.end(), [](const Promise& pr) { return pr.told != kNobody; });
    if (gossip_.empty() && witnesses_.empty() && !warned && !visits && !told && !news) return;
    out.u32(static_cast<std::uint32_t>(gossip_.size()));
    for (const Gossip& g : gossip_) {
        out.i64(g.day);
        out.u32(g.about);
        out.i64(g.value);
    }
    if (witnesses_.empty() && !warned && !visits && !told && !news) return;
    out.u32(static_cast<std::uint32_t>(promises_.size()));
    for (const Promise& pr : promises_) out.u8(pr.warned);
    out.u32(static_cast<std::uint32_t>(witnesses_.size()));
    for (const Witness& x : witnesses_) {
        out.i64(x.day);
        out.u64(x.key);
        out.u32(x.person);
    }
    if (!visits && !told && !news) return;
    out.u32(static_cast<std::uint32_t>(promises_.size()));
    for (const Promise& pr : promises_) {
        out.u32(pr.visit);
        out.u8(pr.visit_words);
    }
    if (!told && !news) return;
    out.u32(static_cast<std::uint32_t>(promises_.size()));
    for (const Promise& pr : promises_) out.u32(pr.told);
    if (!news) return;
    out.u32(static_cast<std::uint32_t>(news_.size()));
    for (const HouseNews& n : news_) {
        out.i64(n.day);
        out.i64(n.until);
        out.u8(n.why);
        out.u32(n.about);
        out.u32(static_cast<std::uint32_t>(n.came.size()));
        for (const PersonId c : n.came) out.u32(c);
    }
    if (sides_.empty()) return;
    out.u32(static_cast<std::uint32_t>(sides_.size()));
    for (const Side& x : sides_) {
        out.i64(x.day);
        out.u32(x.conflict);
        out.u32(x.house);
        out.u32(x.side);
    }
}

bool LifeSystem::load(Reader& in) {
    today_.clear();
    today_day_ = -1;
    talks_.clear();
    day_facts_.clear();
    answers_.clear();
    answers_day_ = -1;
    food_answer_ = 0;
    visit_ = VisitDay{};
    visitor_ = Visitor{};
    news_.clear();
    sides_.clear();
    facts_.clear();
    known_.clear();
    promises_.clear();
    said_.clear();
    trust_.clear();
    gossip_.clear();
    witnesses_.clear();
    if (in.at_end()) {
        mode_ = play_mode::kCommon;
        castro_ = kNoSettlement;
        led_ = kNobody;
        routines_ = {};
        outlook_ = Outlook{};
        community_last_ = kNoOrder;
        return true;
    }
    if (in.u64() != data_.fingerprint) return false;
    const std::uint8_t mode = in.u8();
    const SettlementId castro = in.u32();
    const PersonId led = in.u32();
    std::array<Routine, agenda_code::kSlots> routines{};
    const std::size_t activities = agenda_ != nullptr ? agenda_->data().activities.size() : 0;
    const std::size_t places = agenda_ != nullptr ? agenda_->data().places.size() : 0;
    for (Routine& r : routines) {
        r.activity = in.u8();
        r.place = in.u8();
        r.since = in.i64();
        if (r.since < 0 || (r.activity != agenda_code::kNone && (r.activity >= activities || r.place >= places))) return false;
    }
    Outlook outlook;
    const std::uint8_t flags = in.u8();
    outlook.ill = (flags & 1U) != 0;
    outlook.recent = (flags & 2U) != 0;
    outlook.worn_out = (flags & 4U) != 0;
    outlook.chest = (flags & 8U) != 0;
    outlook.in_bed = (flags & 16U) != 0;
    outlook.house = in.u32();
    const std::uint32_t count = in.u32();
    if (!in.ok() || mode != play_mode::kLife || castro == kNoSettlement || flags > 31 || count > 4096 ||
        count * 4ULL > in.remaining()) {
        return false;
    }
    for (std::uint32_t i = 0; i < count; ++i) outlook.bedridden.push_back(in.u32());
    outlook.food_asker = in.u32();
    const OrderId community = in.ok() && !in.at_end() ? in.u32() : kNoOrder;
    if (!in.ok()) return false;
    if (!in.at_end()) {
        // M2.
        if (!data_.talk || in.u64() != data_.talk->fingerprint) return false;
        const std::size_t templates = data_.talk->templates.size();
        const auto count_ok = [&](std::uint32_t n, std::size_t limit, std::size_t bytes) {
            return in.ok() && n <= limit && n * bytes <= in.remaining();
        };
        std::uint32_t n = in.u32();
        if (!count_ok(n, 4096, kFactBytes)) return false;
        for (std::uint32_t i = 0; i < n; ++i) {
            TalkFact f;
            f.day = in.i64();
            f.until = in.i64();
            f.source = in.u8();
            f.tmpl = in.u8();
            const std::uint8_t with_you = in.u8();
            f.with_you = with_you == 1;
            f.about = in.u32();
            f.house = in.u32();
            f.other = in.u32();
            f.value = in.i64();
            f.key = in.u64();
            if (!in.ok() || f.source >= talk_source::kSources || (f.tmpl != 0xFF && f.tmpl >= templates) || with_you > 1) return false;
            facts_.push_back(f);
        }
        n = in.u32();
        if (!count_ok(n, 4096, kKnownBytes)) return false;
        for (std::uint32_t i = 0; i < n; ++i) {
            Known k;
            k.day = in.i64();
            k.key = in.u64();
            k.topic = in.u8();
            k.tmpl = in.u8();
            k.grade = in.u8();
            k.teller = in.u32();
            k.about = in.u32();
            if (!in.ok() || k.topic >= talk_topic::kTopics || k.tmpl >= templates || k.grade > 2) return false;
            known_.push_back(k);
        }
        n = in.u32();
        if (!count_ok(n, 64, kPromiseBytes)) return false;
        for (std::uint32_t i = 0; i < n; ++i) {
            Promise pr;
            pr.day = in.i64();
            pr.slot = in.u8();
            pr.kind = in.u8();
            pr.activity = in.u8();
            pr.place = in.u8();
            pr.with = in.u32();
            pr.key = in.u64();
            if (!in.ok() || pr.slot >= agenda_code::kSlots || pr.kind == 0 || pr.kind > promise_kind::kLast ||
                (pr.activity != agenda_code::kNone && pr.activity >= activities)) {
                return false;
            }
            promises_.push_back(pr);
        }
        n = in.u32();
        if (!count_ok(n, 4096, kSaidBytes)) return false;
        for (std::uint32_t i = 0; i < n; ++i) {
            Said s;
            s.day = in.i64();
            s.key = in.u64();
            s.house = in.u32();
            s.grade = in.u8();
            if (s.grade > 2) return false;
            said_.push_back(s);
        }
        n = in.u32();
        if (!count_ok(n, 1U << 24, 4)) return false;
        trust_.resize(n);
        for (std::int32_t& t : trust_) t = in.i32();
        if (!in.ok()) return false;
        if (!in.at_end()) {
            n = in.u32();
            if (!count_ok(n, 4096, kGossipBytes)) return false;
            for (std::uint32_t i = 0; i < n; ++i) {
                Gossip g;
                g.day = in.i64();
                g.about = in.u32();
                g.value = in.i64();
                gossip_.push_back(g);
            }
        }
        if (in.ok() && !in.at_end()) {
            // P961: the task each promise's warning named; P957: who worked on a work.
            n = in.u32();
            if (!in.ok() || n != promises_.size() || n > in.remaining()) return false;
            for (Promise& pr : promises_) {
                pr.warned = in.u8();
                if (pr.warned != agenda_code::kNone && pr.warned >= activities) return false;
            }
            n = in.u32();
            if (!count_ok(n, 4096, kWitnessBytes)) return false;
            for (std::uint32_t i = 0; i < n; ++i) {
                Witness x;
                x.day = in.i64();
                x.key = in.u64();
                x.person = in.u32();
                witnesses_.push_back(x);
            }
        }
        if (in.ok() && !in.at_end()) {
            // QA 2 of M2 (Q2-5 b, Q2-11): whom each visit is to.
            n = in.u32();
            if (!in.ok() || n != promises_.size() || n * 5ULL > in.remaining()) return false;
            for (Promise& pr : promises_) {
                pr.visit = in.u32();
                pr.visit_words = in.u8();
                if (pr.visit_words > visit_words::kLast) return false;  // `visit` is checked where it is read
            }
        }
        if (in.ok() && !in.at_end()) {
            // P971: who told her the fact of each promise.
            n = in.u32();
            if (!in.ok() || n != promises_.size() || n * 4ULL > in.remaining()) return false;
            for (Promise& pr : promises_) pr.told = in.u32();  // checked where it is read
        }
        if (in.ok() && !in.at_end()) {
            // P1175: the news of her house and the houses that came.
            n = in.u32();
            if (!count_ok(n, 64, 8 + 8 + 1 + 4 + 4)) return false;
            for (std::uint32_t i = 0; i < n; ++i) {
                HouseNews h;
                h.day = in.i64();
                h.until = in.i64();
                h.why = in.u8();
                h.about = in.u32();
                const std::uint32_t came = in.u32();
                if (!count_ok(came, 256, 4) || h.why == 0 || h.why > visitor_why::kLast) return false;
                for (std::uint32_t c = 0; c < came; ++c) h.came.push_back(in.u32());
                news_.push_back(std::move(h));
            }
        }
        if (in.ok() && !in.at_end()) {
            // P1156: the sides she knows.
            n = in.u32();
            if (!count_ok(n, 256, 8 + 4 + 4 + 4)) return false;
            for (std::uint32_t i = 0; i < n; ++i) {
                Side x;
                x.day = in.i64();
                x.conflict = in.u32();
                x.house = in.u32();
                x.side = in.u32();
                sides_.push_back(x);
            }
        }
        if (!in.ok() || !in.at_end()) return false;
    }
    community_last_ = community;
    mode_ = mode;
    castro_ = castro;
    led_ = led;
    routines_ = routines;
    outlook_ = std::move(outlook);
    return true;
}

}  // namespace galsim
