#include "galsim/c_api.h"

#include <cstddef>
#include <cstring>
#include <new>
#include <span>
#include <string>

#include "galsim/calendar.hpp"
#include "galsim/construction.hpp"
#include "galsim/event_kinds.hpp"
#include "galsim/needs.hpp"
#include "galsim/orders.hpp"
#include "galsim/scenario.hpp"
#include "galsim/world.hpp"

struct galsim_world {
    galsim::World world;
    galsim::DemographySystem* demography = nullptr;  // Owned by `world`; null without demography.
    galsim::NamingSystem* naming = nullptr;          // Owned by `world`; null without names.
    galsim::AgendaSystem* agenda = nullptr;          // Owned by `world`; null without the agenda.
    galsim::AssemblySystem* assembly = nullptr;      // Owned by `world`; null without the assembly.
    galsim::ConstructionSystem* construction = nullptr;  // Owned by `world`; null without the construction.
    galsim::NeedsSystem* needs = nullptr;  // Owned by `world`; null without the castro systems (the weather).
};

static_assert(GALSIM_RAIN_DRY == galsim::weather_code::kDry && GALSIM_RAIN_DRIZZLE == galsim::weather_code::kDrizzle &&
              GALSIM_RAIN_RAIN == galsim::weather_code::kRain && GALSIM_RAIN_STORM == galsim::weather_code::kStorm);
static_assert(GALSIM_WEATHER_PERIODS == galsim::weather_code::kPeriods &&
              GALSIM_PERIOD_NIGHT == galsim::weather_code::kNight);
static_assert(sizeof(galsim_weather) == 16);

static_assert(GALSIM_ORDER_PARAMS == galsim::kOrderParams);
static_assert(GALSIM_ORDER_KIND_MARKER == galsim::order_kind::kMarker);
static_assert(GALSIM_ORDER_PENDING == static_cast<unsigned>(galsim::OrderStatus::kPending));
static_assert(GALSIM_ORDER_APPLIED == static_cast<unsigned>(galsim::OrderStatus::kApplied));
static_assert(GALSIM_ORDER_REJECTED == static_cast<unsigned>(galsim::OrderStatus::kRejected));
static_assert(GALSIM_ORDER_CANCELLED == static_cast<unsigned>(galsim::OrderStatus::kCancelled));
static_assert(GALSIM_AGENDA_SLOTS == galsim::agenda_code::kSlots);
static_assert(GALSIM_SLOT_MORNING == galsim::agenda_code::kMorning &&
              GALSIM_SLOT_AFTERNOON == galsim::agenda_code::kAfternoon &&
              GALSIM_SLOT_EVENING == galsim::agenda_code::kEvening);
static_assert(GALSIM_ACTIVITY_REST == galsim::agenda_code::kRest && GALSIM_PLACE_HOME == galsim::agenda_code::kHome);
static_assert(GALSIM_WORK_CLASS_HOUSE == galsim::build_code::kHouse &&
              GALSIM_WORK_CLASS_SHELTER == galsim::build_code::kShelter &&
              GALSIM_WORK_CLASS_REPAIR == galsim::build_code::kRepair &&
              GALSIM_WORK_CLASS_COMMON == galsim::build_code::kCommon);
static_assert(GALSIM_WORK_BUILDING == galsim::build_code::kBuilding &&
              GALSIM_WORK_HABITABLE == galsim::build_code::kHabitable &&
              GALSIM_WORK_FINISHED == galsim::build_code::kFinished && GALSIM_WORK_CLOSED == galsim::build_code::kClosed);
static_assert(GALSIM_CONDITION_SOUND == galsim::build_code::kSound &&
              GALSIM_CONDITION_LEAKING == galsim::build_code::kLeaking &&
              GALSIM_CONDITION_ROOFLESS == galsim::build_code::kRoofless &&
              GALSIM_CONDITION_TWISTED == galsim::build_code::kTwisted);
static_assert(GALSIM_HOUSING_NONE == galsim::build_code::kNoHousing &&
              GALSIM_HOUSING_OLD_CASTRO == galsim::build_code::kOldCastro &&
              GALSIM_HOUSING_SHELTER == galsim::build_code::kInShelter &&
              GALSIM_HOUSING_WITH_KIN == galsim::build_code::kWithKin &&
              GALSIM_HOUSING_OWN_HABITABLE == galsim::build_code::kOwnHabitable &&
              GALSIM_HOUSING_OWN_FINISHED == galsim::build_code::kOwnFinished);
static_assert(galsim::event_kind::kOrderApplied == 6 && galsim::event_kind::kOrderRejected == 7 &&
              galsim::event_kind::kOrderCancelled == 8);

namespace {

// Writes a NUL-terminated message into `error` (cut to `capacity` bytes).
void write_error(char* error, size_t capacity, const std::string& message) {
    if (error == nullptr || capacity == 0) return;
    const std::size_t n = message.size() < capacity - 1 ? message.size() : capacity - 1;
    std::memcpy(error, message.data(), n);
    error[n] = '\0';
}

// Copies `text` NUL-terminated into `out` when it fits; returns its length.
size_t copy_text(const std::string& text, char* out, size_t capacity) {
    if (out != nullptr && capacity > text.size()) {
        std::memcpy(out, text.data(), text.size());
        out[text.size()] = '\0';
    }
    return text.size();
}

// A share 0..1 as 0..1000 (display only; the core keeps the Fixed).
uint32_t permille(galsim::Fixed share) {
    const std::int64_t v = (share * galsim::Fixed::from_int(1000)).floor_int();
    return static_cast<uint32_t>(v < 0 ? 0 : (v > 1000 ? 1000 : v));
}

}  // namespace

extern "C" {

uint32_t galsim_api_version(void) { return GALSIM_API_VERSION; }

galsim_world* galsim_world_create(uint64_t seed, int32_t start_year) {
    galsim::WorldConfig config;
    config.seed = seed;
    config.start_year = start_year;
    return new (std::nothrow) galsim_world{galsim::World(config)};
}

void galsim_world_destroy(galsim_world* world) { delete world; }

void galsim_world_step_days(galsim_world* world, int64_t days) {
    if (world != nullptr) {
        world->world.step_days(days);
    }
}

galsim_date galsim_world_date(const galsim_world* world) {
    if (world == nullptr) {
        return galsim_date{0, 0};
    }
    const galsim::Date d = world->world.date();
    return galsim_date{d.year, d.day_of_year};
}

int64_t galsim_world_days_elapsed(const galsim_world* world) {
    return world != nullptr ? world->world.days_elapsed() : 0;
}

uint64_t galsim_world_state_hash(const galsim_world* world) {
    return world != nullptr ? world->world.state_hash() : 0;
}

size_t galsim_world_save(const galsim_world* world, uint8_t* out, size_t capacity) {
    if (world == nullptr) {
        return 0;
    }
    const std::vector<std::byte> bytes = world->world.save();
    if (out != nullptr && capacity >= bytes.size()) {
        std::memcpy(out, bytes.data(), bytes.size());
    }
    return bytes.size();
}

int galsim_world_load(galsim_world* world, const uint8_t* data, size_t size) {
    if (world == nullptr || (data == nullptr && size != 0)) {
        return 0;
    }
    const auto* bytes = reinterpret_cast<const std::byte*>(data);
    return world->world.load(std::span<const std::byte>(bytes, size)) ? 1 : 0;
}

uint64_t galsim_world_event_count(const galsim_world* world) {
    return world != nullptr ? world->world.events().size() : 0;
}

int galsim_world_event(const galsim_world* world, uint64_t index, galsim_event* out) {
    if (world == nullptr || out == nullptr || index >= world->world.events().size()) {
        return 0;
    }
    const galsim::Event& e = world->world.events().events()[static_cast<std::size_t>(index)];
    *out = galsim_event{e.day, e.value, e.kind, e.subject, e.object, 0};
    return 1;
}

uint64_t galsim_world_person_count(const galsim_world* world) {
    return world != nullptr ? world->world.people().size() : 0;
}

uint64_t galsim_world_living_count(const galsim_world* world) {
    return world != nullptr ? world->world.people().living().size() : 0;
}

int galsim_world_person(const galsim_world* world, uint32_t id, galsim_person* out) {
    if (world == nullptr || out == nullptr) {
        return 0;
    }
    const galsim::Person* p = world->world.people().find(id);
    if (p == nullptr) {
        return 0;
    }
    galsim_person result{};
    result.birth_day = p->birth_day;
    result.death_day = p->death_day;
    result.id = p->id;
    result.mother = p->mother;
    result.father = p->father;
    result.sex = static_cast<uint8_t>(p->sex);
    *out = result;
    return 1;
}

galsim_world* galsim_world_create_castro(uint64_t seed, int32_t start_year, uint32_t founders,
                                         const char* data_dir, char* error, size_t error_capacity) {
    if (data_dir == nullptr) {
        write_error(error, error_capacity, "data_dir is NULL");
        return nullptr;
    }
    galsim_world* world = galsim_world_create(seed, start_year);
    if (world == nullptr) {
        write_error(error, error_capacity, "out of memory");
        return nullptr;
    }
    const galsim::CastroSetup setup = galsim::setup_castro(world->world, founders, data_dir);
    if (!setup) {
        write_error(error, error_capacity, setup.error);
        delete world;
        return nullptr;
    }
    world->demography = setup.demography;
    world->naming = setup.naming;
    world->agenda = setup.agenda;
    world->assembly = setup.assembly;
    world->construction = setup.construction;
    world->needs = setup.needs;
    write_error(error, error_capacity, "");
    return world;
}

galsim_world* galsim_world_create_founding(uint64_t seed, int32_t start_year, uint32_t mother_size,
                                           uint32_t group_size, const char* data_dir, char* error,
                                           size_t error_capacity) {
    if (data_dir == nullptr) {
        write_error(error, error_capacity, "data_dir is NULL");
        return nullptr;
    }
    galsim::FoundingOptions options;
    options.mother_size = mother_size;
    options.group_size = group_size;
    galsim::FoundingSetup setup = galsim::create_founding(seed, start_year, data_dir, options);
    if (!setup) {
        write_error(error, error_capacity, setup.error);
        return nullptr;
    }
    galsim_world* world = new (std::nothrow) galsim_world{std::move(*setup.world), setup.demography, setup.naming,
                                                          setup.agenda, setup.assembly, setup.construction,
                                                          setup.needs};
    write_error(error, error_capacity, world != nullptr ? "" : "out of memory");
    return world;
}

uint32_t galsim_world_partner(const galsim_world* world, uint32_t id) {
    if (world == nullptr || world->demography == nullptr) {
        return 0;
    }
    return world->demography->partner_of(id);
}

size_t galsim_world_person_name(const galsim_world* world, uint32_t id, char* out, size_t capacity) {
    if (world == nullptr || world->naming == nullptr) {
        return 0;
    }
    const galsim::PersonalName* name = world->naming->name_of(id);
    if (name == nullptr) {
        return 0;
    }
    return copy_text(name->name, out, capacity);
}

uint32_t galsim_world_settlement_count(const galsim_world* world) {
    return world != nullptr ? static_cast<uint32_t>(world->world.settlements().size()) : 0U;
}

size_t galsim_world_settlement_name(const galsim_world* world, uint32_t id, char* out, size_t capacity) {
    if (world == nullptr) {
        return 0;
    }
    const galsim::Settlement* settlement = world->world.settlements().find(id);
    return settlement != nullptr ? copy_text(settlement->name, out, capacity) : 0;
}

uint32_t galsim_world_person_home(const galsim_world* world, uint32_t id) {
    if (world == nullptr) {
        return 0;
    }
    const galsim::Person* person = world->world.people().find(id);
    return person != nullptr ? person->home : 0U;
}

uint32_t galsim_world_submit_order(galsim_world* world, const galsim_order* order) {
    if (world == nullptr || order == nullptr) {
        return 0;
    }
    galsim::OrderRequest request;
    request.day = order->day;
    request.kind = order->kind;
    request.target = order->target;
    for (std::size_t i = 0; i < galsim::kOrderParams; ++i) request.params[i] = order->params[i];
    return world->world.submit_order(request);
}

int galsim_world_cancel_order(galsim_world* world, uint32_t id) {
    return world != nullptr && world->world.cancel_order(id) ? 1 : 0;
}

uint32_t galsim_world_order_count(const galsim_world* world) {
    return world != nullptr ? static_cast<uint32_t>(world->world.orders().size()) : 0U;
}

int galsim_world_order(const galsim_world* world, uint32_t id, galsim_order_info* out) {
    if (world == nullptr || out == nullptr) {
        return 0;
    }
    const galsim::Order* order = world->world.orders().find(id);
    if (order == nullptr) {
        return 0;
    }
    galsim_order_info info{};
    info.order.day = order->day;
    for (std::size_t i = 0; i < galsim::kOrderParams; ++i) info.order.params[i] = order->params[i];
    info.order.kind = order->kind;
    info.order.target = order->target;
    info.submitted_day = order->submitted_day;
    info.id = order->id;
    info.status = static_cast<uint32_t>(order->status);
    info.reason = order->reason;
    *out = info;
    return 1;
}

int galsim_world_agenda(const galsim_world* world, uint32_t person, uint32_t slot, galsim_agenda_entry* out) {
    if (world == nullptr || out == nullptr || world->agenda == nullptr) {
        return 0;
    }
    const galsim::SlotPlan* plan = world->agenda->plan(person, slot);
    if (plan == nullptr) {
        return 0;
    }
    galsim_agenda_entry entry{};
    entry.person = person;
    entry.slot = slot;
    entry.activity = plan->activity;
    entry.place = plan->place;
    entry.secondary = plan->secondary;
    entry.minutes = static_cast<uint32_t>(
        world->agenda->slot_minutes(slot, galsim::month_of(world->world.date().day_of_year)));
    *out = entry;
    return 1;
}

int galsim_world_set_agenda(galsim_world* world, int enabled) {
    if (world == nullptr || world->agenda == nullptr) {
        return 0;
    }
    world->agenda->set_enabled(enabled != 0);
    if (enabled != 0) world->agenda->plan_today(world->world);
    return 1;
}

size_t galsim_world_agenda_label(const galsim_world* world, uint32_t what, uint32_t code, char* out,
                                 size_t capacity) {
    if (world == nullptr || world->agenda == nullptr) {
        return 0;
    }
    const galsim::AgendaData& data = world->agenda->data();
    if (what == GALSIM_AGENDA_LABEL_ACTIVITY && code < data.activities.size()) {
        return copy_text(data.activities[code].id, out, capacity);
    }
    if (what == GALSIM_AGENDA_LABEL_PLACE && code < data.places.size()) {
        return copy_text(data.places[code].id, out, capacity);
    }
    if (what == GALSIM_AGENDA_LABEL_SLOT && code < data.slots.size()) {
        return copy_text(data.slots[code].id, out, capacity);
    }
    return 0;
}

int64_t galsim_world_next_assembly_day(const galsim_world* world) {
    if (world == nullptr || world->assembly == nullptr) {
        return -1;
    }
    return world->assembly->next_assembly_day(world->world, world->world.days_elapsed());
}

int galsim_world_probe_order(const galsim_world* world, const galsim_order* order, galsim_probe* out,
                             galsim_vote* votes, uint32_t capacity) {
    if (world == nullptr || order == nullptr || out == nullptr || world->assembly == nullptr ||
        !galsim::order_kind::is_proposal(order->kind)) {
        return 0;
    }
    galsim::OrderRequest request;
    request.day = order->day;
    request.kind = order->kind;
    request.target = order->target;
    for (std::size_t i = 0; i < galsim::kOrderParams; ++i) request.params[i] = order->params[i];
    const galsim::AssemblyProbe probe = world->assembly->probe(world->world, request);
    galsim_probe result{};
    result.reason = probe.reason;
    const bool voted = probe.decision.outcome != galsim::assembly_outcome::kNone;
    if (voted) {
        const galsim::AssemblyDecision& d = probe.decision;
        result.outcome = d.outcome;
        result.option = d.option;
        result.insisted = d.insisted ? 1U : 0U;
        for (std::size_t i = 0; i < galsim::assembly_code::kMaxProposalParams; ++i) result.approved[i] = d.approved[i];
        result.support_raw = d.support.raw();
        result.threshold_raw = d.threshold.raw();
        result.voice_raw = d.voice.raw();
        result.vote_count = static_cast<uint32_t>(d.votes.size());
        for (std::size_t i = 0; votes != nullptr && i < d.votes.size() && i < capacity; ++i) {
            const galsim::HouseVote& v = d.votes[i];
            galsim_vote entry{};
            entry.house = v.house;
            entry.head = v.head;
            entry.weight_raw = v.weight.raw();
            entry.posture_raw = v.posture.raw();
            entry.trust = v.trust;
            entry.trust_lost = v.trust_lost;
            for (std::size_t r = 0; r < 2; ++r) {
                entry.reason[r] = v.reasons[r].reason;
                entry.which[r] = v.reasons[r].which;
                entry.sign[r] = v.reasons[r].sign;
            }
            votes[i] = entry;
        }
    }
    *out = result;
    return 1;
}

size_t galsim_world_assembly_phrase(const galsim_world* world, uint32_t reason, int32_t which, int32_t sign,
                                    char* out, size_t capacity) {
    if (world == nullptr || world->assembly == nullptr || reason > 0xFFU || which < -128 || which > 127 ||
        sign < -1 || sign > 1) {
        return 0;
    }
    const galsim::AssemblyPhrase* phrase = world->assembly->data().phrase(
        static_cast<uint8_t>(reason), static_cast<int8_t>(which), static_cast<int8_t>(sign));
    return phrase != nullptr ? copy_text(phrase->text, out, capacity) : 0;
}

uint32_t galsim_world_work_count(const galsim_world* world) {
    if (world == nullptr || world->construction == nullptr) return 0;
    return static_cast<uint32_t>(world->construction->works().size());
}

int galsim_world_work(const galsim_world* world, uint32_t id, galsim_work* out) {
    if (world == nullptr || out == nullptr || world->construction == nullptr) return 0;
    const galsim::ConstructionSystem& construction = *world->construction;
    const galsim::ConstructionSystem::Work* w = construction.find(id);
    if (w == nullptr || w->type >= construction.data().works.size()) return 0;
    galsim_work result{};
    result.opened_day = w->opened;
    result.closed_day = w->closed_day;
    result.id = w->id;
    result.type = w->type;
    result.settlement = w->settlement;
    result.owner = w->owner;
    result.target = w->target;
    result.x_dm = w->x_dm;
    result.y_dm = w->y_dm;
    result.diameter_dm = w->diameter_dm;
    result.door_deg = w->door_deg;
    result.progress = static_cast<uint32_t>(construction.progress(*w));
    result.habitable_progress = static_cast<uint32_t>(construction.habitable_progress(*w));
    result.roof = permille(w->roof);
    result.posts = permille(w->posts);
    result.work_class = construction.data().works[w->type].cls;
    result.status = w->status;
    result.condition = w->condition;
    result.paused = w->paused ? 1U : 0U;
    *out = result;
    return 1;
}

size_t galsim_world_work_label(const galsim_world* world, uint32_t type, char* out, size_t capacity) {
    if (world == nullptr || world->construction == nullptr) return 0;
    const auto& works = world->construction->data().works;
    return type < works.size() ? copy_text(works[type].id, out, capacity) : 0;
}

uint32_t galsim_world_person_housing(const galsim_world* world, uint32_t person, uint32_t* work) {
    if (work != nullptr) *work = 0;
    if (world == nullptr || world->construction == nullptr) return GALSIM_HOUSING_NONE;
    const galsim::ConstructionSystem::PersonState* s = world->construction->person(person);
    if (s == nullptr) return GALSIM_HOUSING_NONE;
    if (work != nullptr) *work = s->sleeps_in;
    return s->housing;
}

uint32_t galsim_world_household(const galsim_world* world, uint32_t person) {
    if (world == nullptr || world->agenda == nullptr) return 0;
    return world->agenda->household_of(person);
}

uint32_t galsim_world_person_work_today(const galsim_world* world, uint32_t person, uint32_t slot) {
    if (world == nullptr || world->construction == nullptr) return 0;
    if (world->construction->worked_day() != world->world.days_elapsed()) return 0;
    const galsim::ConstructionSystem::Assignment* a = world->construction->task_of(person, slot);
    return a != nullptr ? a->work : 0U;
}

int galsim_world_weather(const galsim_world* world, uint32_t day, galsim_weather* out) {
    if (world == nullptr || out == nullptr || world->needs == nullptr || day > 1U) return 0;
    const galsim::DayWeather& w =
        day == 0U ? world->needs->weather_today(world->world) : world->needs->weather_tomorrow(world->world);
    galsim_weather result{};
    for (std::size_t p = 0; p < galsim::weather_code::kPeriods; ++p) result.rain[p] = w.rain[p];
    result.frost = w.frost ? 1U : 0U;
    result.heat = w.heat ? 1U : 0U;
    result.wind = w.wind ? 1U : 0U;
    result.reserved = 0U;
    result.streak = w.streak;
    result.dry_run = w.dry_run;
    std::memcpy(out, &result, sizeof result);
    return 1;
}

}  // extern "C"
