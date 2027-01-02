#include "galsim/c_api.h"
#include "galsim/c_world.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <new>
#include <span>
#include <string>
#include <vector>

#include "galsim/agenda.hpp"
#include "galsim/assembly.hpp"
#include "galsim/calendar.hpp"
#include "galsim/conflict_data.hpp"
#include "galsim/conflicts.hpp"
#include "galsim/construction.hpp"
#include "galsim/event_kinds.hpp"
#include "galsim/food.hpp"
#include "galsim/mountain.hpp"
#include "galsim/needs.hpp"
#include "galsim/neighbours.hpp"
#include "galsim/skills.hpp"
#include "galsim/zones.hpp"
#include "galsim/orders.hpp"
#include "galsim/scenario.hpp"
#include "galsim/world.hpp"


static_assert(GALSIM_SEASON_WINTER == static_cast<unsigned>(galsim::Season::Winter) &&
              GALSIM_SEASON_SPRING == static_cast<unsigned>(galsim::Season::Spring) &&
              GALSIM_SEASON_SUMMER == static_cast<unsigned>(galsim::Season::Summer) &&
              GALSIM_SEASON_AUTUMN == static_cast<unsigned>(galsim::Season::Autumn));
static_assert(GALSIM_CROPS == galsim::food_code::kCrops && GALSIM_SPECIES == galsim::food_code::kSpecies);
static_assert(GALSIM_HEARTH_FULL == galsim::zone_code::kFireFull && GALSIM_HEARTH_POOR == galsim::zone_code::kFirePoor &&
              GALSIM_HEARTH_NONE == galsim::zone_code::kFireNone);
static_assert(GALSIM_NODE_PATCH == galsim::mountain_code::kPatch && GALSIM_NODE_FIELD == galsim::mountain_code::kField &&
              GALSIM_NODE_PATH == galsim::mountain_code::kPath && GALSIM_NODE_WOOD == galsim::mountain_code::kWood);
static_assert(GALSIM_TIRED_RESTED == galsim::needs_code::kWordRested && GALSIM_TIRED_A_BIT == galsim::needs_code::kWordBitTired &&
              GALSIM_TIRED == galsim::needs_code::kWordTired && GALSIM_TIRED_VERY == galsim::needs_code::kWordVeryTired &&
              GALSIM_TIRED_EXHAUSTED == galsim::needs_code::kWordExhausted);
static_assert(GALSIM_COLD_NONE == galsim::needs_code::kWordNoCold && GALSIM_COLD_MUCH == galsim::needs_code::kWordMuchCold &&
              GALSIM_COLD_FROZEN == galsim::needs_code::kWordFrozen);
static_assert(GALSIM_WET_DRY == galsim::needs_code::kWordDry && GALSIM_WET_AT_NIGHT == galsim::needs_code::kWordWet &&
              GALSIM_WET_SOAKED == galsim::needs_code::kWordSoaked);
static_assert(GALSIM_HEALTH_WELL == galsim::needs_code::kHealthy && GALSIM_HEALTH_COUGH == galsim::needs_code::kCough &&
              GALSIM_HEALTH_FEVER == galsim::needs_code::kFever && GALSIM_HEALTH_CHEST == galsim::needs_code::kChest &&
              GALSIM_HEALTH_CONVALESCENT == galsim::needs_code::kConvalescent);
static_assert(GALSIM_WOUND_BLOW == galsim::war_code::kBlow && GALSIM_WOUND_CUT == galsim::war_code::kCut &&
              GALSIM_WOUND_STAB == galsim::war_code::kStab);
static_assert(GALSIM_SEQUEL_LAME == 1U << galsim::war_code::kLame &&
              GALSIM_SEQUEL_CLUMSY_HAND == 1U << galsim::war_code::kClumsyHand &&
              GALSIM_SEQUEL_WEAK_CHEST == 1U << galsim::war_code::kWeakChest &&
              GALSIM_SEQUEL_SCAR == 1U << galsim::war_code::kScar);
static_assert(sizeof(galsim_day) == 32 && sizeof(galsim_castro) == 40 && sizeof(galsim_house) == 56 &&
              sizeof(galsim_mountain_node) == 32 && sizeof(galsim_person_state) == 44);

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
    std::unique_ptr<galsim::World> owned(new (std::nothrow) galsim::World(config));
    if (owned == nullptr) {
        return nullptr;
    }
    galsim::World& world = *owned;
    return new (std::nothrow) galsim_world{std::move(owned), world};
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
    world->set_systems(setup);
    write_error(error, error_capacity, "");
    return world;
}

galsim_world* galsim_world_create_founding(uint64_t seed, int32_t start_year, uint32_t mother_size,
                                           uint32_t group_size, const char* data_dir, char* error,
                                           size_t error_capacity) {
    return galsim_world_create_game(seed, start_year, mother_size, group_size, 0U, data_dir, error, error_capacity);
}

galsim_world* galsim_world_create_game(uint64_t seed, int32_t start_year, uint32_t mother_size, uint32_t group_size,
                                       uint32_t flags, const char* data_dir, char* error, size_t error_capacity) {
    if (data_dir == nullptr) {
        write_error(error, error_capacity, "data_dir is NULL");
        return nullptr;
    }
    galsim::FoundingOptions options;
    options.mother_size = mother_size;
    options.group_size = group_size;
    // The same switches as galsim::text::GameOptions and galsim_texto (P1034).
    options.prestige = (flags & GALSIM_GAME_PRESTIGE) != 0U;
    options.neighbours = (flags & GALSIM_GAME_NEIGHBOURS) != 0U;
    options.conflicts = (flags & GALSIM_GAME_CONFLICTS) != 0U;
    options.mountain = (flags & GALSIM_GAME_MOUNTAIN) != 0U;
    options.larder = (flags & GALSIM_GAME_LARDER) != 0U;
    options.trade = (flags & GALSIM_GAME_TRADE) != 0U;
    options.outside = (flags & GALSIM_GAME_OUTSIDE) != 0U;
    options.arrivals = (flags & GALSIM_GAME_ARRIVALS) != 0U;
    options.neighbour_weddings = (flags & GALSIM_GAME_WEDDINGS) != 0U;
    options.mode = (flags & GALSIM_GAME_LIFE) != 0U ? galsim::play_mode::kLife : galsim::play_mode::kCommon;
    galsim::FoundingSetup setup = galsim::create_founding(seed, start_year, data_dir, options);
    if (!setup) {
        write_error(error, error_capacity, setup.error);
        return nullptr;
    }
    std::unique_ptr<galsim::World> owned(new (std::nothrow) galsim::World(std::move(*setup.world)));
    galsim_world* world = nullptr;
    if (owned != nullptr) {
        galsim::World& w = *owned;
        world = new (std::nothrow) galsim_world{std::move(owned), w};
    }
    if (world != nullptr) {
        galsim::CastroSetup systems;
        systems.demography = setup.demography;
        systems.naming = setup.naming;
        systems.agenda = setup.agenda;
        systems.assembly = setup.assembly;
        systems.construction = setup.construction;
        systems.needs = setup.needs;
        systems.food = setup.food;
        systems.skills = setup.skills;
        systems.zones = setup.zones;
        systems.mountain = setup.mountain;
        systems.conflicts = setup.conflicts;
        world->set_systems(systems);
    }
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
    if (what == GALSIM_AGENDA_LABEL_ACTIVITY_NAME && code < data.activities.size()) {
        return copy_text(data.activities[code].name, out, capacity);
    }
    if (what == GALSIM_AGENDA_LABEL_PLACE_NAME && code < data.places.size()) {
        return copy_text(data.places[code].name, out, capacity);
    }
    if (what == GALSIM_AGENDA_LABEL_SLOT_NAME && code < data.slots.size()) {
        return copy_text(data.slots[code].name, out, capacity);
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

uint32_t galsim_world_work_tasks(const galsim_world* world, uint32_t id, uint16_t* out, uint32_t capacity) {
    if (world == nullptr || world->construction == nullptr) return 0;
    const galsim::ConstructionSystem::Work* w = world->construction->find(id);
    if (w == nullptr) return 0;
    const auto n = static_cast<uint32_t>(w->tasks.size());
    for (uint32_t p = 0; out != nullptr && p < n && p < capacity; ++p) {
        const galsim::ConstructionSystem::TaskState& t = w->tasks[p];
        out[p] = static_cast<uint16_t>(t.required <= galsim::Fixed::zero() ? 1000U : permille(t.done / t.required));
    }
    return n;
}

size_t galsim_world_work_task_label(const galsim_world* world, uint32_t type, uint32_t position, char* out,
                                    size_t capacity) {
    if (world == nullptr || world->construction == nullptr) return 0;
    const galsim::ConstructionData& data = world->construction->data();
    if (type >= data.works.size() || position >= data.works[type].tasks.size()) return 0;
    const std::uint8_t task = data.works[type].tasks[position];
    return task < data.tasks.size() ? copy_text(data.tasks[task].id, out, capacity) : 0;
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

uint32_t galsim_world_slot_house(const galsim_world* world, uint32_t person, uint32_t slot) {
    if (world == nullptr || world->agenda == nullptr || slot >= galsim::agenda_code::kSlots) return 0;
    return world->agenda->house_at(person, slot);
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

int galsim_world_day(const galsim_world* world, galsim_day* out) {
    if (world == nullptr || out == nullptr) return 0;
    const galsim::Date d = world->world.date();
    const std::int32_t month = galsim::month_of(d.day_of_year);
    galsim_day result{};
    result.day = world->world.days_elapsed();
    result.year = d.year;
    result.day_of_year = d.day_of_year;
    for (std::size_t s = 0; s < galsim::agenda_code::kSlots; ++s) {
        result.slot_minutes[s] =
            world->agenda != nullptr ? static_cast<uint32_t>(world->agenda->slot_minutes(s, month)) : 0U;
    }
    result.month = static_cast<uint8_t>(month);
    result.day_of_month = static_cast<uint8_t>(galsim::day_of_month(d.day_of_year));
    result.season = static_cast<uint8_t>(galsim::season_of(d.day_of_year));
    std::memcpy(out, &result, sizeof result);
    return 1;
}

int galsim_world_castro(const galsim_world* world, uint32_t settlement, galsim_castro* out) {
    if (world == nullptr || out == nullptr) return 0;
    const bool zones = world->zones != nullptr && world->zones->enabled_for(settlement);
    const bool mountain = world->mountain != nullptr && world->mountain->enabled_for(settlement);
    if (!zones && !mountain) return 0;
    galsim_castro result{};
    result.settlement = settlement;
    result.wood_days = -1;
    result.pasture_permille = 1000U;
    if (zones) {
        const std::int32_t month = galsim::month_of(world->world.date().day_of_year);
        if (const galsim::CastroZones* c = world->zones->castro(settlement)) {
            result.wood_loads_x10 = static_cast<int32_t>((c->wood * galsim::Fixed::from_int(10)).floor_int());
            result.stone_loads_x10 = static_cast<int32_t>((c->stone * galsim::Fixed::from_int(10)).floor_int());
            result.houses = static_cast<uint32_t>(c->houses);
        }
        result.wood_days = world->zones->wood_days(settlement, month);
        result.wood_runners = static_cast<uint32_t>(world->zones->wood_runners_wanted(settlement, month));
        result.zones_on = 1U;
    }
    if (mountain) {
        result.pasture_permille = permille(world->mountain->pasture_factor(settlement));
        result.mountain_on = 1U;
    }
    std::memcpy(out, &result, sizeof result);
    return 1;
}

uint32_t galsim_world_site_count(const galsim_world* world) {
    if (world == nullptr || world->zones == nullptr) return 0;
    return static_cast<uint32_t>(world->zones->data().sites.size());
}

size_t galsim_world_site_label(const galsim_world* world, uint32_t site, char* out, size_t capacity) {
    if (world == nullptr || world->zones == nullptr) return 0;
    const auto& sites = world->zones->data().sites;
    return site < sites.size() ? copy_text(sites[site].id, out, capacity) : 0;
}

uint32_t galsim_world_handovers(const galsim_world* world, galsim_handover* out, uint32_t capacity) {
    if (world == nullptr || world->food == nullptr) return 0;
    const std::vector<galsim::FoodSystem::Handover> all = world->food->handovers(world->world, world->world.days_elapsed());
    for (std::size_t i = 0; out != nullptr && i < all.size() && i < capacity; ++i) {
        galsim_handover r{};
        r.from = all[i].from;
        r.to = all[i].to;
        r.amount = static_cast<uint32_t>(std::clamp<std::int64_t>(all[i].amount, 0, UINT32_MAX));
        r.kind = all[i].kind;
        r.good = all[i].good;
        out[i] = r;
    }
    return static_cast<uint32_t>(all.size());
}

uint32_t galsim_world_plea_meetings(const galsim_world* world, galsim_plea_meeting* out, uint32_t capacity) {
    if (world == nullptr || world->conflicts == nullptr || !world->conflicts->enabled()) return 0;
    const std::int64_t today = world->world.days_elapsed();
    uint32_t n = 0;
    for (const galsim::PleaAct& a : world->conflicts->pleas()) {
        if (a.day != today) continue;
        const galsim::Conflict* c = world->conflicts->get(a.conflict);
        if (c == nullptr) continue;
        if (out != nullptr && n < capacity) {
            galsim_plea_meeting r{};
            r.conflict = a.conflict;
            r.host = a.host;
            r.house = c->house;
            r.accused = c->accused;
            r.what = a.what;
            r.result = a.result;
            out[n] = r;
        }
        ++n;
    }
    return n;
}

int galsim_world_assembly_day(const galsim_world* world, galsim_head_vote* out, uint32_t capacity, uint32_t* count) {
    if (count != nullptr) *count = 0;
    if (world == nullptr || world->assembly == nullptr) return 0;
    const galsim::SettlementId castro = world->assembly->player_settlement();
    const std::int64_t today = world->world.days_elapsed();
    if (castro == galsim::kNoSettlement || !world->assembly->is_assembly_day(world->world, castro, today)) return 0;
    const std::vector<galsim::AssemblySystem::HeadGesture> heads = world->assembly->head_gestures(today, castro);
    for (std::size_t i = 0; out != nullptr && i < heads.size() && i < capacity; ++i) {
        galsim_head_vote r{};
        r.house = heads[i].house;
        r.head = heads[i].head;
        r.gesture = heads[i].gesture;
        out[i] = r;
    }
    if (count != nullptr) *count = static_cast<uint32_t>(heads.size());
    return 1;
}

uint32_t galsim_world_houses(const galsim_world* world, uint32_t settlement, galsim_house* out, uint32_t capacity) {
    if (world == nullptr || world->food == nullptr || !world->food->enabled_for(settlement)) return 0;
    const std::vector<galsim::HouseFood> houses = world->food->houses(world->world, settlement);
    for (std::size_t i = 0; out != nullptr && i < houses.size() && i < capacity; ++i) {
        const galsim::HouseFood& h = houses[i];
        galsim_house result{};
        result.acorns_kcal = h.acorns;
        for (std::size_t k = 0; k < galsim::food_code::kSpecies; ++k) {
            result.heads_x100[k] = static_cast<int32_t>((h.heads[k] * galsim::Fixed::from_int(100)).floor_int());
        }
        for (std::size_t c = 0; c < galsim::food_code::kCrops; ++c) {
            result.sown_m2[c] = static_cast<int32_t>(h.area_m2[c] > INT32_MAX ? INT32_MAX : h.area_m2[c]);
        }
        result.house = h.house;
        result.members = static_cast<uint32_t>(h.members.size());
        result.hearth = galsim::zone_code::kFireFull;
        result.pasture_site = GALSIM_NO_SITE;
        // P854, P1549: the house in mourning today (the agenda's houses of the planned day).
        if (world->agenda != nullptr && world->agenda->planned_day() == world->world.days_elapsed()) {
            const std::int64_t today = world->world.days_elapsed();
            for (const galsim::PersonId m : h.members) {
                const galsim::AgendaSystem::MourningHouse* mh = world->agenda->house_mourning(world->agenda->household_of(m));
                if (mh == nullptr || mh->first > today || mh->last < today) continue;
                const std::int64_t left = std::min<std::int64_t>(mh->last - today + 1, 0x7F);
                result.mourning = static_cast<uint8_t>(left | (mh->first == today ? GALSIM_MOURNING_FIRST : 0U));
                break;
            }
        }
        if (world->zones != nullptr && world->zones->enabled_for(settlement)) {
            result.hearth = world->zones->hearth(settlement, h.house);
            result.acorns_full = world->zones->acorns_full(settlement, h.house) ? 1U : 0U;
            // Where its herd grazed today: the site of the first herding slot of
            // a member (the same site the mountain counts as grazed).
            for (std::size_t m = 0; m < h.members.size() && result.pasture_site == GALSIM_NO_SITE; ++m) {
                for (std::size_t s = 0; s < 2 && world->agenda != nullptr; ++s) {
                    const galsim::SlotPlan* plan = world->agenda->plan(h.members[m], s);
                    if (plan == nullptr ||
                        world->zones->data().kind_for(plan->activity, plan->place) != galsim::zone_code::kPasture) {
                        continue;
                    }
                    const std::uint8_t site = world->zones->site_of_slot(h.members[m], s);
                    if (site != 0xFF) {
                        result.pasture_site = site;
                        break;
                    }
                }
            }
        }
        std::memcpy(&out[i], &result, sizeof result);
    }
    return static_cast<uint32_t>(houses.size());
}

int galsim_world_crop(const galsim_world* world, uint32_t crop, galsim_crop* out) {
    if (world == nullptr || world->food == nullptr || crop >= GALSIM_CROPS || out == nullptr) return 0;
    const galsim::FoodSystem::CropDays days = world->food->crop_days(crop);
    *out = {days.sow, days.harvest};
    return 1;
}

size_t galsim_world_crop_label(const galsim_world* world, uint32_t crop, char* out, size_t capacity) {
    if (world == nullptr || world->food == nullptr || crop >= GALSIM_CROPS) return 0;
    return copy_text(std::string(galsim::food_code::kCropNames[crop]), out, capacity);
}

uint32_t galsim_world_mountain(const galsim_world* world, galsim_mountain_node* out, uint32_t capacity) {
    if (world == nullptr || world->mountain == nullptr) return 0;
    const galsim::MountainSystem& m = *world->mountain;
    if (!m.enabled_for(m.settlement())) return 0;
    const std::int64_t today = world->world.days_elapsed();
    const galsim::MountainParams& params = m.data().params;
    uint32_t n = 0;
    const auto put = [&](const galsim_mountain_node& node) {
        if (out != nullptr && n < capacity) std::memcpy(&out[n], &node, sizeof node);
        ++n;
    };
    for (const galsim::MountainPatch& p : m.patches()) {
        galsim_mountain_node node{};
        node.kind = p.kind;
        node.site = p.site;
        node.index = p.index;
        node.count = p.count;
        node.idle_days = p.days;
        node.stage = m.patch_stage(world->world, p);
        node.soil_lost = p.soil;
        const bool burnt = p.burns[0] != galsim::MountainPatch::kNeverBurnt;
        node.last_burn_day = burnt ? p.burns[0] : -1;
        node.black = burnt && today - p.burns[0] < params.pasture_from_day ? 1U : 0U;
        put(node);
    }
    for (const galsim::MountainField& f : m.fields()) {
        galsim_mountain_node node{};
        node.kind = galsim::mountain_code::kField;
        node.site = f.site;
        node.index = f.index;
        node.count = 1U;
        node.idle_days = f.days;
        node.last_burn_day = -1;
        node.house = f.owner != galsim::kNobody && world->agenda != nullptr ? world->agenda->household_of(f.owner) : 0U;
        if (node.house == 0U) node.house = f.owner;
        const galsim::Fixed left = f.need - f.done;
        node.clear_left_x10 =
            f.need > galsim::Fixed::zero() && left > galsim::Fixed::zero()
                ? static_cast<int32_t>((left * galsim::Fixed::from_int(10)).floor_int())
                : 0;
        node.stage = m.field_stage(world->world, f);
        node.burnt = f.burnt ? 1U : 0U;
        put(node);
    }
    for (const galsim::MountainPath& p : m.paths()) {
        galsim_mountain_node node{};
        node.kind = galsim::mountain_code::kPath;
        node.site = p.site;
        node.count = 1U;
        node.idle_days = static_cast<int32_t>(today - p.last_walked);
        node.last_burn_day = -1;
        node.stage = m.path_state(p, today);
        put(node);
    }
    return n;
}

int galsim_world_person_state(const galsim_world* world, uint32_t person, galsim_person_state* out) {
    if (world == nullptr || out == nullptr) return 0;
    const galsim::Person* p = world->world.people().find(person);
    if (p == nullptr || p->is_dead()) return 0;
    galsim_person_state result{};
    result.id = person;
    result.site[0] = GALSIM_NO_SITE;
    result.site[1] = GALSIM_NO_SITE;
    result.ate_pct = 100U;
    if (world->agenda != nullptr) {
        for (std::size_t s = 0; s < galsim::agenda_code::kSlots; ++s) result.minder[s] = world->agenda->minder_of(person, s);
    }
    if (world->food != nullptr) result.hunger_days = world->food->hunger_of(person);
    if (world->zones != nullptr) {
        for (std::size_t s = 0; s < 2; ++s) result.site[s] = world->zones->site_of_slot(person, s);
    }
    if (world->needs != nullptr) {
        const galsim::NeedsSystem& needs = *world->needs;
        if (const galsim::NeedsSystem::PersonNeeds* n = needs.person(person)) {
            const galsim::NeedsSystem::Words words = needs.words(person);
            result.has_needs = 1U;
            result.tired = words.tired;
            result.hungry = words.hungry ? 1U : 0U;
            result.cold_word = words.cold;
            result.wet = words.wet;
            result.cold = n->cold;
            result.cold_night = n->cold >= needs.data().params.cold_night ? 1U : 0U;
            result.health = n->health;
            result.ate_pct = n->ate_pct;
        }
        result.in_bed = needs.bedridden(person) ? 1U : 0U;
        if (const galsim::NeedsSystem::WoundState* w = needs.wound(person)) {
            result.wounded = 1U;
            result.wound = w->type;
            result.wound_infected = w->infected ? 1U : 0U;
            result.wound_days = w->days;
        } else if (needs.wounded(person)) {
            result.wounded = 1U;
        }
        result.sequels = needs.sequels_of(person);
    }
    std::memcpy(out, &result, sizeof result);
    return 1;
}

uint32_t galsim_world_person_skills(const galsim_world* world, uint32_t person, uint8_t* levels, uint32_t capacity) {
    if (world == nullptr || world->skills == nullptr) return 0;
    const galsim::Person* p = world->world.people().find(person);
    if (p == nullptr || p->is_dead() || !world->skills->enabled_for(p->home)) return 0;
    const std::size_t count = world->skills->data().skills.size();
    for (std::size_t k = 0; levels != nullptr && k < count && k < capacity; ++k) {
        const std::int32_t level = world->skills->level(person, k);
        levels[k] = static_cast<uint8_t>(level < 0 ? 0 : (level > 255 ? 255 : level));
    }
    return static_cast<uint32_t>(count);
}

size_t galsim_world_skill_label(const galsim_world* world, uint32_t skill, char* out, size_t capacity) {
    if (world == nullptr || world->skills == nullptr) return 0;
    const auto& skills = world->skills->data().skills;
    return skill < skills.size() ? copy_text(skills[skill].id, out, capacity) : 0;
}

uint32_t galsim_world_theft_cases(const galsim_world* world, galsim_theft_case* out, uint32_t capacity) {
    if (world == nullptr || world->conflicts == nullptr || !world->conflicts->defence_on()) return 0;
    const std::span<const galsim::TheftCase> cases = world->conflicts->theft_cases();
    const std::span<const galsim::Event> log = world->world.events().events();
    for (std::size_t i = 0; out != nullptr && i < cases.size() && i < capacity; ++i) {
        const galsim::TheftCase& k = cases[i];
        galsim_theft_case result{};
        result.day = k.day;
        result.number = k.number;
        result.house = k.house;
        result.dawn = k.dawn;
        result.night_rain = (k.rain & galsim::theft_code::kRainNight) != 0 ? 1U : 0U;
        result.morning_rain = (k.rain & galsim::theft_code::kRainMorning) != 0 ? 1U : 0U;
        if (k.origin >= 0 && static_cast<std::size_t>(k.origin) < log.size()) {
            const galsim::TheftValue v = galsim::TheftValue::unpack(log[static_cast<std::size_t>(k.origin)].value);
            result.thieves = v.thieves;
            result.heard = v.heard ? 1U : 0U;
        }
        result.state = k.state;
        result.phase = k.phase;
        result.raid = k.raid;
        const std::array<std::int32_t, galsim::food_code::kSpecies> heads = galsim::ConflictSystem::case_heads(world->world, k);
        for (std::size_t s = 0; s < heads.size() && s < 4; ++s) {
            result.heads[s] = static_cast<uint8_t>(heads[s] < 0 ? 0 : heads[s] > 255 ? 255 : heads[s]);
        }
        std::memcpy(&out[i], &result, sizeof result);
    }
    return static_cast<uint32_t>(cases.size());
}

}  // extern "C"
