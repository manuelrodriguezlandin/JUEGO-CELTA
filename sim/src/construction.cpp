// The construction system, stage 1 (ADR 0043). The loader is in construction_data.cpp.

#include "galsim/construction.hpp"
#include "galsim/needs.hpp"

#include <algorithm>
#include <cassert>
#include <cstddef>
#include <limits>
#include <utility>

#include "galsim/assembly.hpp"
#include "galsim/calendar.hpp"
#include "galsim/conflicts.hpp"
#include "galsim/demography.hpp"
#include "galsim/event_kinds.hpp"
#include "galsim/food.hpp"
#include "galsim/kinship.hpp"
#include "galsim/life.hpp"
#include "galsim/mountain.hpp"
#include "galsim/zones.hpp"

namespace galsim {

namespace {

using namespace build_code;

// Stream ids: a fixed tag and a purpose, then the entity. Never renumber.
constexpr std::uint64_t kBuildStreamTag = 0x42494C44ULL << 32;  // "BILD"
constexpr std::uint64_t kPurposeInitial = 1;                     // share done at the start (P37), per house
constexpr std::uint64_t kPurposeShelter = 2;                     // life of a shelter, per work
constexpr std::uint64_t kPurposeStorm = 3;                       // a storm hits a roof, per work and year
constexpr std::uint64_t kPurposeStormDamage = 4;                 // how much it takes, per work and year

std::uint64_t stream_key(std::uint64_t purpose, std::uint64_t a, std::uint64_t b = 0) {
    return hash_mix(hash_mix(hash_mix(kHashSeed, kBuildStreamTag | purpose), a), b);
}

constexpr std::uint32_t kNoHouse = 0xFFFFFFFFU;
constexpr std::uint8_t kNoMaterial = 0xFF;
constexpr std::size_t kTaskSlots = 16 * 2;  // (task position, slot) of a work

bool in_mask(std::uint16_t mask, std::int32_t month) {
    return month >= 0 && month < 12 && ((static_cast<unsigned>(mask) >> static_cast<unsigned>(month)) & 1U) != 0;
}

std::int32_t month_on(const World& world, std::int64_t day) {
    return month_of(date_from_days(world.config().start_year, day).day_of_year);
}

}  // namespace

ConstructionSystem::ConstructionSystem(ConstructionData data, const AgendaSystem* agenda,
                                       const DemographySystem* demography, const AssemblySystem* assembly,
                                       const FoodSystem* food, const SkillsSystem* skills)
    : data_(std::move(data)), agenda_(agenda), demography_(demography), assembly_(assembly), food_(food),
      skills_(skills) {}

bool ConstructionSystem::enabled_for(SettlementId settlement) const noexcept {
    return std::binary_search(settlements_.begin(), settlements_.end(), settlement);
}

bool ConstructionSystem::executes(std::uint32_t kind) noexcept { return kind == order_kind::kRoofOrField; }

const ConstructionSystem::Work* ConstructionSystem::find(WorkId id) const noexcept {
    return id == kNoWork || id > works_.size() ? nullptr : &works_[id - 1];
}

const ConstructionSystem::PersonState* ConstructionSystem::person(PersonId id) const noexcept {
    return id == kNobody || id > people_.size() ? nullptr : &people_[id - 1];
}

const ConstructionSystem::Assignment* ConstructionSystem::task_of(PersonId id, std::size_t slot) const noexcept {
    for (const Assignment& a : today_) {
        if (a.person == id && a.slot == slot) return &a;
    }
    return nullptr;
}

std::int32_t ConstructionSystem::progress(const Work& work) const noexcept {
    Fixed done;
    Fixed required;
    for (const TaskState& t : work.tasks) {
        done += t.done;
        required += t.required;
    }
    if (required <= Fixed::zero()) return 1000;
    return static_cast<std::int32_t>((done * Fixed::from_int(1000) / required).floor_int());
}

std::int32_t ConstructionSystem::habitable_progress(const Work& work) const noexcept {
    const std::uint32_t mask = data_.works[work.type].habitable_closure;
    Fixed done;
    Fixed required;
    for (std::size_t p = 0; p < work.tasks.size(); ++p) {
        if (((mask >> p) & 1U) == 0) continue;
        done += work.tasks[p].done;
        required += work.tasks[p].required;
    }
    if (required <= Fixed::zero()) return 1000;
    return static_cast<std::int32_t>((done * Fixed::from_int(1000) / required).floor_int());
}

Fixed ConstructionSystem::task_quality(const Work& work, std::size_t task) const noexcept {
    if (task >= work.tasks.size() || work.tasks[task].hours <= Fixed::zero()) return Fixed::zero();
    return work.tasks[task].quality / work.tasks[task].hours;
}

std::uint32_t ConstructionSystem::done_mask(const Work& work) const noexcept {
    std::uint32_t mask = 0;
    for (std::size_t p = 0; p < work.tasks.size(); ++p) {
        if (work.tasks[p].done >= work.tasks[p].required) mask |= 1U << p;
    }
    return mask;
}

bool ConstructionSystem::is_dwelling(const Work& work) const noexcept {
    const std::uint8_t cls = data_.works[work.type].cls;
    return (cls == kHouse || cls == kShelter) && (work.status == kHabitable || work.status == kFinished);
}

bool ConstructionSystem::has_roof(const Work& work) const noexcept {
    if (!is_dwelling(work)) return false;
    return data_.works[work.type].cls == kShelter || work.roof >= data_.params.roof_gone;
}

std::uint32_t ConstructionSystem::available(const Work& work, std::int32_t month) const noexcept {
    if (work.status == kClosed || work.status == kFinished || work.paused) return 0;
    const BuildWorkDef& def = data_.works[work.type];
    if (def.cls == kRepair && !work.urgent_repair && !in_mask(data_.repair_mask, month)) return 0;
    const std::uint32_t done = done_mask(work);
    std::uint32_t mask = 0;
    for (std::size_t p = 0; p < work.tasks.size(); ++p) {
        if (((done >> p) & 1U) != 0 || (def.requires_mask[p] & ~done) != 0) continue;
        bool season = true;
        for (const auto& [m, amount] : data_.tasks[def.tasks[p]].materials) {
            const std::uint8_t material = m == kChosenCover ? work.cover : m;
            if (material < data_.materials.size() && !in_mask(data_.materials[material].month_mask, month)) season = false;
        }
        if (season) mask |= 1U << p;
    }
    return mask;
}

Fixed ConstructionSystem::level_yield(std::int32_t level, std::size_t skill) const noexcept {
    const auto l = static_cast<std::size_t>(std::clamp(level, 0, skill_code::kMaxLevel));
    const Fixed weight = skill < data_.skill_weight.size() ? data_.skill_weight[skill] : Fixed::zero();
    return Fixed::one() + weight * (data_.yield[l] - Fixed::one());
}

Fixed ConstructionSystem::contribution_quality(std::int32_t level, bool haste) const noexcept {
    const BuildParams& p = data_.params;
    const Fixed ordinary = Fixed::from_int(p.quality_ordinary);
    const Fixed time = haste ? std::max(Fixed::zero(), ordinary - Fixed::from_int(p.quality_grade * p.haste_grades)) : ordinary;
    return data_.quality_level * Fixed::from_int(level) + data_.quality_material * ordinary +
           data_.quality_tool * ordinary + data_.quality_time * time;
}

std::optional<std::int32_t> ConstructionSystem::kin_gens(const People& people, PersonId a, PersonId b) const {
    if (a == kNobody || b == kNobody) return std::nullopt;
    if (a == b) return 0;
    const std::uint64_t key = (std::uint64_t{std::min(a, b)} << 32) | std::max(a, b);
    const auto it = std::lower_bound(kin_cache_.begin(), kin_cache_.end(), key,
                                     [](const std::pair<std::uint64_t, std::int8_t>& e, std::uint64_t k) { return e.first < k; });
    std::int8_t gens = -1;
    if (it != kin_cache_.end() && it->first == key) {
        gens = it->second;
    } else {
        const Ancestry aa(people, std::min(a, b), Ancestry::kMaxDepth);
        const Ancestry ab(people, std::max(a, b), Ancestry::kMaxDepth);
        const std::optional<Kinship> k = kinship(aa, ab);
        gens = k ? static_cast<std::int8_t>(k->up_a + k->up_b) : std::int8_t{-1};
        kin_cache_.insert(it, {key, gens});
    }
    if (gens < 0) return std::nullopt;
    return gens;
}

// ------------------------------------------------------------------ houses and norm

void ConstructionSystem::collect_houses(const World& world, SettlementId settlement, std::span<const PersonId> household,
                                        std::int64_t day, std::vector<House>& out,
                                        std::vector<std::uint32_t>& house_of) const {
    const People& people = world.people();
    const std::span<const Person> all = people.all();
    out.clear();
    house_of.assign(all.size() + 1, kNoHouse);
    std::vector<std::uint32_t> index(all.size() + 1, kNoHouse);  // by household id
    for (const PersonId id : people.living()) {
        if (all[id - 1].home != settlement || id > household.size()) continue;
        const PersonId h = household[id - 1];
        if (h == kNobody || h > all.size()) continue;
        if (index[h] == kNoHouse) {
            index[h] = static_cast<std::uint32_t>(out.size());
            out.emplace_back();
            out.back().id = h;
        }
        out[index[h]].members.push_back(id);
        house_of[id] = index[h];
    }
    for (House& house : out) {
        house.ref = assembly_ != nullptr ? assembly_->head_of(world, house.members, day) : kNobody;
        if (house.ref == kNobody) house.ref = house.members.front();
    }
}

ConstructionSystem::Norm ConstructionSystem::norm(SettlementId settlement, std::int64_t day) const {
    Norm best;
    std::int64_t best_day = INT64_MIN;
    const auto consider = [&](std::int64_t when, std::int64_t p0, std::int64_t p1) {
        if (when > day || day - when >= kDaysPerYear || when < best_day) return;
        best_day = when;
        best.found = true;
        best.day = when;
        best.params = {p0, p1};
    };
    if (assembly_ != nullptr) {
        for (const AssemblyDecision& d : assembly_->decisions()) {
            if (d.kind != order_kind::kRoofOrField || d.settlement != settlement) continue;
            if (d.outcome != assembly_outcome::kPassed && d.outcome != assembly_outcome::kReduced) continue;
            consider(d.day, d.approved[0], d.approved[1]);
        }
    }
    for (const ForcedNorm& f : forced_) {
        if (f.settlement == settlement) consider(f.day, f.params[0], f.params[1]);
    }
    if (best.found) return best;
    // What the houses do without the player: the default option.
    const Proposal* proposal = assembly_ != nullptr ? assembly_->data().find(order_kind::kRoofOrField) : nullptr;
    if (proposal != nullptr && !proposal->options.empty()) {
        const ProposalOption& option = proposal->options[proposal->default_option];
        if (option.has_params) {
            best.found = true;
            best.day = INT64_MIN / 2;
            best.params = {option.params[0], option.params[1]};
        }
    }
    return best;
}

std::int32_t ConstructionSystem::norm_pct(const Norm& n, std::int64_t day) const noexcept {
    if (!n.found) return 0;
    if (n.day > INT64_MIN / 2 && n.params[1] > 0 && day >= n.day + n.params[1]) return 0;
    return static_cast<std::int32_t>(std::clamp<std::int64_t>(n.params[0], 0, 100));
}

PersonId ConstructionSystem::heir_of(const World& world, PersonId owner, SettlementId settlement) const {
    const People& people = world.people();
    const std::span<const Person> all = people.all();
    const auto here = [&](PersonId id) {
        return id != kNobody && id <= all.size() && !all[id - 1].is_dead() && all[id - 1].home == settlement;
    };
    if (owner == kNobody || owner > all.size()) return kNobody;
    if (demography_ != nullptr) {
        const PersonId partner = demography_->partner_of(owner);
        if (here(partner)) return partner;
    }
    PersonId eldest = kNobody;
    for (const PersonId child : people.children_of(owner)) {
        if (!here(child)) continue;
        if (eldest == kNobody || all[child - 1].birth_day < all[eldest - 1].birth_day) eldest = child;
    }
    if (eldest != kNobody) return eldest;
    PersonId best = kNobody;
    std::int32_t best_gens = data_.params.max_kinship + 1;
    for (const PersonId id : people.living()) {
        if (!here(id)) continue;
        const std::optional<std::int32_t> g = kin_gens(people, owner, id);
        if (g && *g < best_gens) {
            best_gens = *g;
            best = id;
        }
    }
    return best;
}

bool ConstructionSystem::site_free(SettlementId settlement, std::int32_t x, std::int32_t y, std::int32_t diameter_dm,
                                   WorkId ignore) const {
    for (const Work& w : works_) {
        if (w.settlement != settlement || w.status == kClosed || w.id == ignore || data_.works[w.type].cls == kRepair) {
            continue;
        }
        const std::int64_t dx = std::int64_t{x} - w.x_dm;
        const std::int64_t dy = std::int64_t{y} - w.y_dm;
        const std::int64_t reach = (std::int64_t{diameter_dm} + w.diameter_dm) / 2 + data_.params.gap_dm;
        if (dx * dx + dy * dy < reach * reach) return false;
    }
    return true;
}

std::string ConstructionSystem::site_castro(const World& world, SettlementId settlement) const {
    // The plots of this castro (by name, letters folded), else of the first castro listed.
    const Settlement* s = world.settlements().find(settlement);
    std::string name;
    for (const char c : s != nullptr ? s->name : std::string()) {
        const auto u = static_cast<unsigned char>(c);
        if (u >= 'A' && u <= 'Z') name += static_cast<char>(u - 'A' + 'a');
        else if (u >= 'a' && u <= 'z') name += c;
        else if (u == 0xAD || u == 0x8D) name += 'i';  // í / Í (second byte in UTF-8)
    }
    std::string castro = data_.sites.empty() ? std::string() : data_.sites.front().castro;
    for (const BuildSite& site : data_.sites) {
        if (site.castro == name) castro = name;
    }
    return castro;
}

// ------------------------------------------------------------------ the site of a hut (§5.8, P1480-P1489)

std::size_t ConstructionSystem::site_of(const Work& work) const noexcept {
    for (std::size_t i = 0; i < data_.sites.size(); ++i) {
        if (data_.sites[i].x_dm == work.x_dm && data_.sites[i].y_dm == work.y_dm) return i;
    }
    return solar_code::kNoSite;
}

bool ConstructionSystem::site_open(const World& world, SettlementId settlement, std::size_t site) const noexcept {
    if (site >= data_.sites.size()) return false;
    if (!sites_ || data_.sites[site].from_year <= 1) return true;
    const Settlement* s = world.settlements().find(settlement);
    if (s == nullptr) return true;
    const std::int64_t since = world.days_elapsed() - s->founded_day;
    return since >= 0 && since / kDaysPerYear + 1 >= data_.sites[site].from_year;
}

bool ConstructionSystem::begun(const Work& work) noexcept {
    return std::any_of(work.tasks.begin(), work.tasks.end(), [](const TaskState& t) { return t.done > Fixed::zero(); });
}

void ConstructionSystem::move_hut(Work& work, std::int32_t x_dm, std::int32_t y_dm) {
    auto it = std::find_if(moved_.begin(), moved_.end(), [&](const Moved& m) { return m.work == work.id; });
    if (it == moved_.end()) {
        moved_.push_back(Moved{work.id, work.x_dm, work.y_dm, site_of(work), work.tasks, work.initial});
        it = moved_.end() - 1;
    }
    std::size_t to = solar_code::kNoSite;
    for (std::size_t i = 0; i < data_.sites.size(); ++i) {
        if (data_.sites[i].x_dm == x_dm && data_.sites[i].y_dm == y_dm) to = i;
    }
    // From the hut as it was before today's first move: back on its solar, as it was; elsewhere,
    // from zero (clearing and levelling included), with part of the wood and clay gathered (P1604).
    work.tasks = it->tasks;
    work.initial = it->initial;
    if (x_dm != it->x_dm || y_dm != it->y_dm) {
        const std::uint32_t keep_mask = data_.works[work.type].move_keep_mask;
        const Fixed keep = Fixed::ratio(data_.params.site_move_keep_pct, 100);
        for (std::size_t pos = 0; pos < work.tasks.size(); ++pos) {
            TaskState& t = work.tasks[pos];
            const bool kept = pos < 32 && ((keep_mask >> pos) & 1U) != 0;
            t.done = kept ? t.done * keep : Fixed::zero();
            t.hours = kept ? t.hours * keep : Fixed::zero();
            t.quality = kept ? t.quality * keep : Fixed::zero();
        }
        work.initial = Fixed::zero();
    }
    move_site_hours(work, it->from, to);
    work.x_dm = x_dm;
    work.y_dm = y_dm;
}

bool ConstructionSystem::in_site_window(const Work& work, std::int64_t day) const noexcept {
    return work.status == kBuilding && data_.works[work.type].cls == kHouse && day >= work.opened &&
           day <= work.opened + data_.params.site_choose_days && !is_dwelling(work);
}

const ConstructionSystem::Work* ConstructionSystem::window_hut(const World& world, PersonId member, std::int64_t day) const {
    if (agenda_ == nullptr || member == kNobody || member > world.people().size()) return nullptr;
    const PersonId house = agenda_->household_of(member) != kNobody ? agenda_->household_of(member) : member;
    for (const Work& w : works_) {
        if (!in_site_window(w, day) || w.owner == kNobody || w.owner > world.people().size()) continue;
        const PersonId of = agenda_->household_of(w.owner) != kNobody ? agenda_->household_of(w.owner) : w.owner;
        if (of == house) return &w;
    }
    return nullptr;
}

Fixed ConstructionSystem::nearest_water(std::string_view castro) const noexcept {
    Fixed best = Fixed::from_int(-1);
    for (const BuildSite& s : data_.sites) {
        if (s.castro == castro && (best < Fixed::zero() || s.water_min < best)) best = s.water_min;
    }
    return std::max(best, Fixed::zero());
}

Fixed ConstructionSystem::nearest_stone(std::string_view castro) const noexcept {
    Fixed best = Fixed::from_int(-1);
    for (const BuildSite& s : data_.sites) {
        if (s.castro == castro && (best < Fixed::zero() || s.stone_min < best)) best = s.stone_min;
    }
    return std::max(best, Fixed::zero());
}

Fixed ConstructionSystem::site_level_days(std::size_t site) const noexcept {
    if (site >= data_.sites.size() || !sites_) return Fixed::zero();
    const Fixed over = data_.sites[site].slope_pct - data_.params.site_flat_pct;
    return over > Fixed::zero() ? over * data_.params.site_level_days : Fixed::zero();
}

Fixed ConstructionSystem::site_haul_days(std::size_t site) const noexcept {
    if (site >= data_.sites.size() || !sites_) return Fixed::zero();
    const Fixed over = data_.sites[site].stone_min - nearest_stone(data_.sites[site].castro);
    return over > Fixed::zero() ? over * data_.params.site_haul_days : Fixed::zero();
}

const ConstructionSystem::Work* ConstructionSystem::old_hut_on(PersonId member, std::size_t site, WorkId except) const {
    if (site >= data_.sites.size() || member == kNobody || agenda_ == nullptr) return nullptr;
    const auto house_of = [&](PersonId id) { return agenda_->household_of(id) != kNobody ? agenda_->household_of(id) : id; };
    const PersonId house = house_of(member);
    for (const Work& w : works_) {
        if (w.id == except || w.owner == kNobody || data_.works[w.type].cls != kHouse || !is_dwelling(w) ||
            w.condition != kTwisted || w.x_dm != data_.sites[site].x_dm || w.y_dm != data_.sites[site].y_dm) {
            continue;
        }
        if (house_of(w.owner) == house) return &w;
    }
    return nullptr;
}

void ConstructionSystem::move_site_hours(Work& work, std::size_t from, std::size_t to) const {
    if (from == to || work.type >= data_.works.size()) return;
    const BuildWorkDef& def = data_.works[work.type];
    const Fixed hours = Fixed::from_int(data_.params.hours_per_day);
    const auto shift = [&](std::uint8_t pos, Fixed before, Fixed after) {
        if (pos >= work.tasks.size() || before == after) return;
        TaskState& t = work.tasks[pos];
        t.required = std::max(Fixed::zero(), t.required + (after - before) * hours);
        if (t.done > t.required) t.done = t.required;
    };
    // P1618: where its own old hut stands the ground is made (no levelling; the hauling as always).
    const auto level = [&](std::size_t site) {
        return old_hut_on(work.owner, site, work.id) != nullptr ? Fixed::zero() : site_level_days(site);
    };
    shift(def.level_task, level(from), level(to));
    shift(def.haul_task, site_haul_days(from), site_haul_days(to));
}

std::vector<ConstructionSystem::SiteValue> ConstructionSystem::site_values(const World& world, SettlementId settlement,
                                                                          PersonId member, std::int32_t diameter_dm,
                                                                          bool provisional,
                                                                          std::span<const std::size_t> also_taken) const {
    std::vector<SiteValue> out;
    const std::string castro = site_castro(world, settlement);
    const std::int64_t today = world.days_elapsed();
    const std::span<const Person> all = world.people().all();
    // The house: its mouths (the water) and its own hut in the window (never in its way).
    std::int32_t mouths = 0;
    PersonId house = member;
    if (agenda_ != nullptr && member != kNobody && member <= all.size() && agenda_->household_of(member) != kNobody) {
        house = agenda_->household_of(member);
    }
    if ((agenda_ == nullptr || member == kNobody || member > all.size() || agenda_->household_of(member) == kNobody) &&
        member < house_of_.size() && house_of_[member] != kNoHouse && house_of_[member] < houses_.size()) {
        // Before the agenda's first plan (the huts of the founding, enable): the construction's own houses.
        for (const PersonId id : houses_[house_of_[member]].members) mouths += all[id - 1].home == settlement ? 1 : 0;
    } else {
        for (const PersonId id : world.people().living()) {
            const PersonId of = agenda_ != nullptr && agenda_->household_of(id) != kNobody ? agenda_->household_of(id) : id;
            if (all[id - 1].home == settlement && of == house) ++mouths;
        }
    }
    const Work* own = window_hut(world, member, today + 1);
    if (own == nullptr) own = window_hut(world, member, today);
    const BuildParams& p = data_.params;
    const Fixed water0 = nearest_water(castro);
    const Fixed stone0 = nearest_stone(castro);
    const auto near_far = [](Fixed over, Fixed near, Fixed far) { return over <= near ? 1 : over >= far ? -1 : 0; };
    for (std::size_t i = 0; i < data_.sites.size(); ++i) {
        const BuildSite& s = data_.sites[i];
        if (s.castro != castro || !site_open(world, settlement, i)) continue;
        SiteValue v;
        v.site = i;
        if (s.max_diameter_dm < diameter_dm) v.free = solar_code::kTooSmall;
        if (v.free == solar_code::kFree && std::find(also_taken.begin(), also_taken.end(), i) != also_taken.end()) {
            v.free = solar_code::kTaken;
        }
        const Work* old = old_hut_on(member, i);  // P1618: its own old hut never takes its solar for it
        if (old != nullptr && v.free == solar_code::kFree) {
            v.old = true;
            v.work = old->id;
        }
        for (const Work& w : works_) {
            if (v.free != solar_code::kFree) break;
            if (w.settlement != settlement || w.status == kClosed || data_.works[w.type].cls == kRepair) continue;
            if (own != nullptr && w.id == own->id) continue;
            if (old != nullptr && w.id == old->id) continue;
            if (provisional && in_site_window(w, today + 1)) continue;  // the orders of today apply tomorrow
            const std::int64_t dx = std::int64_t{s.x_dm} - w.x_dm;
            const std::int64_t dy = std::int64_t{s.y_dm} - w.y_dm;
            const std::int64_t reach = (std::int64_t{diameter_dm} + w.diameter_dm) / 2 + p.gap_dm;
            if (dx * dx + dy * dy < reach * reach) {
                v.free = solar_code::kTaken;
                v.work = w.id;
                v.old = false;
            }
        }
        v.notes[solar_code::kNoteSlope] = s.slope_pct <= p.site_flat_pct ? 1 : s.slope_pct > p.site_steep_pct ? -1 : 0;
        v.notes[solar_code::kNoteShelter] = s.shelter;
        // P1614: the water weighs by the house's mouths (none below site_few_mouths, double from site_many_mouths).
        v.notes[solar_code::kNoteWater] = near_far(s.water_min - water0, p.site_water_near_min, p.site_water_far_min) *
                                         (mouths < p.site_few_mouths ? 0 : mouths >= p.site_many_mouths ? 2 : 1);
        v.notes[solar_code::kNoteStone] = near_far(s.stone_min - stone0, p.site_stone_near_min, p.site_stone_far_min);
        bool deep = false;
        for (std::size_t k = 0; k < solar_code::kCriteria; ++k) {
            v.value += v.notes[k];
            deep = deep || v.notes[k] <= -2;
        }
        v.state = deep || v.value <= p.site_bad_value ? solar_code::kBad
                  : v.value >= p.site_good_value     ? solar_code::kGood
                                                     : solar_code::kFair;
        out.push_back(v);
    }
    // The main reason (P1605): of the notes in favour, the one in which the solar stands out most
    // against the median of the free ones (twice: note x 2 - the two middle values); table order on
    // a tie. Nothing in favour: no reason («lo que queda»).
    std::array<std::int32_t, solar_code::kCriteria> median2{};
    for (std::size_t k = 0; k < solar_code::kCriteria; ++k) {
        std::vector<std::int32_t> notes;
        for (const SiteValue& v : out) {
            if (v.free == solar_code::kFree) notes.push_back(v.notes[k]);
        }
        if (notes.empty()) continue;
        std::sort(notes.begin(), notes.end());
        median2[k] = notes[(notes.size() - 1) / 2] + notes[notes.size() / 2];
    }
    for (SiteValue& v : out) {
        std::int32_t best = 0;
        for (std::size_t k = 0; k < solar_code::kCriteria; ++k) {
            if (v.notes[k] <= 0) continue;
            const std::int32_t over = 2 * v.notes[k] - median2[k];
            if (v.reason == solar_code::kNoReason || over > best) {
                v.reason = static_cast<std::uint8_t>(k);
                best = over;
            }
        }
    }
    // The marked ones (P1486): the 3 of most value among the free, list order on a tie; 2 if
    // the third is bad and the first two are not.
    std::vector<std::size_t> order;
    for (std::size_t k = 0; k < out.size(); ++k) {
        if (out[k].free == solar_code::kFree) order.push_back(k);
    }
    std::stable_sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) { return out[a].value > out[b].value; });
    // P1618: where its old hut stood, if it is good or it serves, the house takes it alone.
    for (std::size_t k = 0; k < order.size(); ++k) {
        if (!out[order[k]].old || out[order[k]].state == solar_code::kBad) continue;
        std::rotate(order.begin(), order.begin() + static_cast<std::ptrdiff_t>(k), order.begin() + static_cast<std::ptrdiff_t>(k) + 1);
        break;
    }
    std::size_t marked = std::min<std::size_t>(3, order.size());
    if (marked == 3 && out[order[2]].state == solar_code::kBad && out[order[0]].state != solar_code::kBad &&
        out[order[1]].state != solar_code::kBad) {
        marked = 2;
    }
    for (std::size_t k = 0; k < marked; ++k) out[order[k]].rank = static_cast<std::uint8_t>(k + 1);
    return out;
}

bool ConstructionSystem::find_house_site(const World& world, SettlementId settlement, PersonId member,
                                         std::int32_t diameter_dm, std::int32_t& x, std::int32_t& y) const {
    if (!sites_) return find_site(world, settlement, diameter_dm, x, y);
    for (const SiteValue& v : site_values(world, settlement, member, diameter_dm, false)) {
        if (v.rank != 1) continue;
        x = data_.sites[v.site].x_dm;
        y = data_.sites[v.site].y_dm;
        return true;
    }
    return find_site(world, settlement, diameter_dm, x, y);
}

Fixed ConstructionSystem::winter_wood_factor(std::span<const PersonId> members) const noexcept {
    if (!sites_) return Fixed::one();
    for (const PersonId id : members) {
        const PersonState* s = person(id);
        if (s == nullptr || s->sleeps_in == kNoWork || s->sleeps_in > works_.size()) continue;
        const Work& w = works_[s->sleeps_in - 1];
        if (data_.works[w.type].cls != kHouse) return Fixed::one();
        const std::size_t site = site_of(w);
        if (site == solar_code::kNoSite) return Fixed::one();
        const Fixed f = Fixed::one() - Fixed::ratio(std::int64_t{data_.sites[site].shelter} * data_.params.site_wood_pct, 100);
        return std::max(f, Fixed::zero());
    }
    return Fixed::one();
}

Fixed ConstructionSystem::water_turn_chance(std::span<const PersonId> members) const noexcept {
    if (!sites_) return Fixed::zero();
    for (const PersonId id : members) {
        const PersonState* s = person(id);
        if (s == nullptr || s->sleeps_in == kNoWork || s->sleeps_in > works_.size()) continue;
        const Work& w = works_[s->sleeps_in - 1];
        if (data_.works[w.type].cls != kHouse) return Fixed::zero();
        const std::size_t site = site_of(w);
        if (site == solar_code::kNoSite) return Fixed::zero();
        const Fixed over = data_.sites[site].water_min - nearest_water(data_.sites[site].castro);
        if (over <= Fixed::zero()) return Fixed::zero();
        const Fixed chance = over * data_.params.site_water_turn_pct * Fixed::from_int(static_cast<std::int32_t>(members.size())) /
                             Fixed::from_int(100);
        return std::min(chance, Fixed::one());
    }
    return Fixed::zero();
}

OrderResult ConstructionSystem::site_order(World& world, const Order& order) {
    const std::int64_t today = world.days_elapsed();
    if (order.target == kNoWork || order.target > works_.size()) return OrderResult::rejected(order_reason::kInvalidTarget);
    Work& w = works_[order.target - 1];
    if (!enabled_for(w.settlement) || !in_site_window(w, today)) return OrderResult::rejected(order_reason::kInvalidTarget);
    if (order.params[0] < 1 || order.params[0] > static_cast<std::int64_t>(data_.sites.size()) || order.params[1] != 0 ||
        order.params[2] != 0 || order.params[3] != 0) {
        return OrderResult::rejected(order_reason::kInvalidParams);
    }
    const auto site = static_cast<std::size_t>(order.params[0] - 1);
    const BuildSite& s = data_.sites[site];
    if (s.castro != site_castro(world, w.settlement) || s.max_diameter_dm < w.diameter_dm ||
        !site_open(world, w.settlement, site)) {
        return OrderResult::rejected(order_reason::kNotPossible);
    }
    if (sited_day_ != today) {
        sited_day_ = today;
        sited_.clear();
        moved_.clear();
    }
    // What stands there: a provisional hut (in its window, not sited today) moves on; anything else says no.
    std::vector<WorkId> displaced;
    for (const Work& o : works_) {
        if (o.id == w.id || o.settlement != w.settlement || o.status == kClosed || data_.works[o.type].cls == kRepair) continue;
        const std::int64_t dx = std::int64_t{s.x_dm} - o.x_dm;
        const std::int64_t dy = std::int64_t{s.y_dm} - o.y_dm;
        const std::int64_t reach = (std::int64_t{w.diameter_dm} + o.diameter_dm) / 2 + data_.params.gap_dm;
        if (dx * dx + dy * dy >= reach * reach) continue;
        if (!in_site_window(o, today) || std::find(sited_.begin(), sited_.end(), o.id) != sited_.end()) {
            return OrderResult::rejected(order_reason::kNotPossible);
        }
        displaced.push_back(o.id);
    }
    move_hut(w, s.x_dm, s.y_dm);  // P1604: a begun hut does not travel
    sited_.push_back(w.id);
    for (const WorkId id : displaced) {
        Work& o = works_[id - 1];
        std::int32_t x = o.x_dm;
        std::int32_t y = o.y_dm;
        const std::int32_t old_x = o.x_dm;
        const std::int32_t old_y = o.y_dm;
        // Out of its own way while it looks (find_site's rings count every work).
        o.x_dm = std::numeric_limits<std::int32_t>::min() / 4;
        o.y_dm = o.x_dm;
        if (!find_house_site(world, o.settlement, o.owner, o.diameter_dm, x, y)) {
            x = s.x_dm;  // nowhere: it stays (never happens with the rings inside the croa)
            y = s.y_dm;
        }
        o.x_dm = old_x;
        o.y_dm = old_y;
        move_hut(o, x, y);  // P1604: moved by the player's choice, it starts again too
    }
    return OrderResult::applied();
}

bool ConstructionSystem::find_site(const World& world, SettlementId settlement, std::int32_t diameter_dm, std::int32_t& x,
                                   std::int32_t& y, bool spare_offer) const {
    const std::string castro = site_castro(world, settlement);
    for (int pass = spare_offer && sites_ ? 0 : 1; pass < 2; ++pass) {
        for (std::size_t i = 0; i < data_.sites.size(); ++i) {
            const BuildSite& site = data_.sites[i];
            if (site.castro != castro || site.max_diameter_dm < diameter_dm || site_open(world, settlement, i) != (pass == 1)) {
                continue;
            }
            if (site_free(settlement, site.x_dm, site.y_dm, diameter_dm, kNoWork)) {
                x = site.x_dm;
                y = site.y_dm;
                return true;
            }
        }
    }
    // No plot left: rings around the centre, every 10 m, inside the croa.
    const std::int64_t a = data_.params.croa_x_dm;
    const std::int64_t b = data_.params.croa_y_dm;
    for (std::int32_t ring = 1; ring <= 8; ++ring) {
        for (std::int32_t k = 0; k < 8 * ring; ++k) {
            const std::int32_t side = k / (2 * ring);
            const std::int32_t step = k % (2 * ring);
            std::int32_t cx = 0;
            std::int32_t cy = 0;
            switch (side) {
                case 0: cx = -ring + step; cy = -ring; break;
                case 1: cx = ring; cy = -ring + step; break;
                case 2: cx = ring - step; cy = ring; break;
                default: cx = -ring; cy = ring - step; break;
            }
            const std::int64_t px = std::int64_t{cx} * 100;
            const std::int64_t py = std::int64_t{cy} * 100;
            if (px * px * b * b + py * py * a * a > a * a * b * b) continue;
            if (site_free(settlement, static_cast<std::int32_t>(px), static_cast<std::int32_t>(py), diameter_dm, kNoWork)) {
                x = static_cast<std::int32_t>(px);
                y = static_cast<std::int32_t>(py);
                return true;
            }
        }
    }
    return false;
}

WorkId ConstructionSystem::open_work(World& world, std::uint8_t type, SettlementId settlement, PersonId owner,
                                     std::int32_t x_dm, std::int32_t y_dm, std::int32_t diameter_dm,
                                     std::int32_t door_deg, std::uint8_t cover) {
    const BuildWorkDef& def = data_.works[type];
    Work w;
    w.id = static_cast<WorkId>(works_.size() + 1);
    w.type = type;
    w.settlement = settlement;
    w.owner = owner;
    w.opened = world.days_elapsed();
    w.advanced = w.opened;  // P1353
    w.priority = def.cls == kShelter ? kUrgent : kNormal;
    w.x_dm = x_dm;
    w.y_dm = y_dm;
    w.diameter_dm = diameter_dm > 0 ? diameter_dm : def.diameter_default_dm;
    w.door_deg = door_deg;
    w.cover = cover != kNoMaterial ? cover : def.default_cover;
    w.roof = Fixed::one();
    w.posts = Fixed::one();
    const Fixed ratio = def.diameter_default_dm > 0 ? Fixed::ratio(w.diameter_dm, def.diameter_default_dm) : Fixed::one();
    for (const std::uint8_t t : def.tasks) {
        const BuildTaskDef& task = data_.tasks[t];
        Fixed scale = Fixed::one();
        if (task.scale == kPerimeter) scale = ratio;
        if (task.scale == kSurface) scale = ratio * ratio;
        TaskState s;
        s.required = task.days * scale * Fixed::from_int(data_.params.hours_per_day);
        w.tasks.push_back(s);
    }
    if (def.cls == kHouse) move_site_hours(w, solar_code::kNoSite, site_of(w));  // P1484: levelling and hauling
    works_.push_back(std::move(w));
    world.record_event(event_kind::kWorkOpened, works_.back().id, owner, static_cast<std::int64_t>(type) + 1);
    return works_.back().id;
}

void ConstructionSystem::close(World& world, Work& work, std::uint32_t reason) {
    if (work.status == kClosed) return;
    work.status = kClosed;
    work.close_reason = static_cast<std::uint8_t>(reason);
    work.closed_day = world.days_elapsed();
    world.record_event(event_kind::kWorkClosed, work.id, 0, reason);
}

PersonId ConstructionSystem::foreman_of(const World& world, const Work& work) const {
    if (agenda_ == nullptr || work.status == kClosed) return kNobody;
    const People& people = world.people();
    const std::span<const Person> all = people.all();
    const std::int64_t today = world.days_elapsed();
    const std::int32_t adult = agenda_->data().params.adult_age;
    const PersonId house = agenda_->household_of(work.owner);
    if (house == kNobody) return kNobody;
    const auto fits = [&](PersonId id) {
        return id != kNobody && id <= all.size() && !all[id - 1].is_dead() && all[id - 1].home == work.settlement &&
               agenda_->household_of(id) == house && People::age_years(all[id - 1], today) >= adult;
    };
    if (fits(work.foreman)) return work.foreman;
    PersonId best = kNobody;
    for (const PersonId id : people.living()) {
        if (!fits(id)) continue;
        if (best == kNobody) {
            best = id;
            continue;
        }
        const std::int32_t a = skills_ != nullptr ? skills_->level(id, data_.building_skill) : 0;
        const std::int32_t b = skills_ != nullptr ? skills_->level(best, data_.building_skill) : 0;
        if (a > b || (a == b && all[id - 1].birth_day < all[best - 1].birth_day)) best = id;
    }
    return best;
}

// ------------------------------------------------------------------ what the others read

void ConstructionSystem::plan_view(const World& world, std::int64_t day, std::span<const PersonId> household,
                                   std::vector<BuildPlanView>& out) const {
    out.assign(world.people().size(), BuildPlanView{});
    if (settlements_.empty()) return;
    const People& people = world.people();
    const std::int32_t month = month_on(world, day);
    std::vector<House> houses;
    std::vector<std::uint32_t> house_of;
    for (const SettlementId settlement : settlements_) {
        collect_houses(world, settlement, household, day, houses, house_of);
        struct Flags {
            bool house_work = false;
            bool repair = false;
            bool near = false;
            std::uint8_t priority = kCalm + 1;
            bool own_hut = false;
        };
        std::vector<Flags> flags(houses.size());
        std::vector<std::pair<WorkId, std::uint32_t>> huts;  // roofless kin houses' huts with a task: (work, house)
        for (const Work& w : works_) {
            if (w.settlement != settlement || w.owner == kNobody || w.owner >= house_of.size()) continue;
            const std::uint32_t h = house_of[w.owner];
            if (h == kNoHouse) continue;
            const std::uint32_t avail = available(w, month);
            if (avail == 0) continue;
            const BuildWorkDef& def = data_.works[w.type];
            bool near = false;
            for (std::size_t p = 0; p < w.tasks.size(); ++p) {
                if (((avail >> p) & 1U) == 0) continue;
                const std::int32_t place = data_.tasks[def.tasks[p]].place;
                const std::size_t at = place == kCoverPlace ? data_.sources[data_.materials[w.cover].source].place
                                                            : static_cast<std::size_t>(place);
                near = near || (agenda_ != nullptr && at < agenda_->data().places.size() && agenda_->data().places[at].near_home);
            }
            Flags& f = flags[h];
            if (def.cls == kHouse || def.cls == kShelter) {
                f.house_work = true;
                f.own_hut = f.own_hut || def.cls == kHouse;
                f.priority = std::min(f.priority, w.priority);
                f.near = f.near || near;
                const PersonState* ref = person(houses[h].ref);
                if (def.cls == kHouse && w.status == kBuilding && (ref == nullptr || ref->housing < kOwnHabitable)) {
                    huts.emplace_back(w.id, h);
                }
            } else if (def.cls == kRepair) {
                f.repair = true;
                f.near = f.near || near;
            }
        }
        // Help of kin (P310): a house with nothing of its own helps the nearest
        // roofless kin house's hut.
        for (std::size_t h = 0; h < houses.size(); ++h) {
            Flags& f = flags[h];
            if (f.house_work) continue;
            std::int32_t best = data_.params.max_kinship + 1;
            for (const auto& [id, owner_house] : huts) {
                if (owner_house == h) continue;
                const Work& w = works_[id - 1];
                if (conflicts_ != nullptr && conflicts_->set_aside(w.owner)) continue;  // P728
                const std::optional<std::int32_t> g = kin_gens(people, houses[h].ref, w.owner);
                if (!g || *g >= best) continue;
                best = *g;
                f.house_work = true;
                f.priority = w.priority;
                f.near = true;  // the hut has tasks at the croa sooner or later; the construction checks each task
            }
        }
        const Norm n = norm(settlement, day);
        const std::int32_t pct = norm_pct(n, day);
        for (std::size_t h = 0; h < houses.size(); ++h) {
            const Flags& f = flags[h];
            BuildPlanView v;
            v.flags = kViewActive;
            if (f.house_work) v.flags |= kViewHouseWork;
            if (f.repair) v.flags |= kViewRepair;
            if (f.house_work || f.repair) v.flags |= kViewAnyWork;
            if (f.near) v.flags |= kViewNearHome;
            const PersonState* ref = person(houses[h].ref);
            if (f.own_hut && pct > 0 && (ref == nullptr || ref->housing < kOwnHabitable)) {
                v.flags |= kViewNorm;
                v.norm_pct = static_cast<std::uint8_t>(pct);
            }
            v.priority = f.priority <= kCalm ? f.priority : kNormal;
            for (const PersonId id : houses[h].members) out[id - 1] = v;
        }
    }
}

Fixed ConstructionSystem::field_share_lost(std::span<const PersonId> members, std::size_t sowing) const noexcept {
    if (sowing > 1) return Fixed::zero();
    std::int64_t slots = 0;
    std::int64_t moved = 0;
    for (const PersonId id : members) {
        const PersonState* s = person(id);
        if (s == nullptr) continue;
        slots += s->field_slots[sowing];
        moved += s->field_moved[sowing];
    }
    return slots > 0 ? Fixed::ratio(moved, slots) : Fixed::zero();
}

Fixed ConstructionSystem::roofless(std::span<const PersonId> members) const noexcept {
    if (members.empty()) return Fixed::zero();
    for (const PersonId id : members) {
        const PersonState* s = person(id);
        if (s != nullptr && s->housing >= kWithKin) return Fixed::zero();
    }
    std::int32_t best = 0;
    for (const Work& w : works_) {
        if (w.status != kBuilding || data_.works[w.type].cls != kHouse) continue;
        if (std::find(members.begin(), members.end(), w.owner) == members.end()) continue;
        best = std::max(best, habitable_progress(w));
    }
    return Fixed::one() - Fixed::ratio(best, 1000);
}

std::int32_t ConstructionSystem::houses_without_roof(const World& world, SettlementId settlement) const {
    if (!enabled_for(settlement) || agenda_ == nullptr) return 0;
    const People& people = world.people();
    std::int32_t count = 0;
    for (const PersonId id : people.living()) {
        if (people.all()[id - 1].home != settlement || agenda_->household_of(id) != id) continue;  // one per house
        const PersonState* s = person(id);
        if (s != nullptr && s->housing != kNoHousing && s->housing < kWithKin) ++count;
    }
    return count;
}

// ------------------------------------------------------------------ switching on

bool ConstructionSystem::enable(World& world, SettlementId settlement) {
    if (!world.settlements().contains(settlement) || enabled_for(settlement) || agenda_ == nullptr) return false;
    settlements_.insert(std::upper_bound(settlements_.begin(), settlements_.end(), settlement), settlement);
    const People& people = world.people();
    people_.resize(people.size());
    const std::int64_t today = world.days_elapsed();
    const std::vector<PersonId> household = provisional_households(world, agenda_->data().params, demography_, today);
    collect_houses(world, settlement, household, today, houses_, house_of_);
    const BuildWorkDef* hut = data_.first_of_class(kHouse);
    const std::uint8_t hut_type = data_.work_index(hut);
    const std::int32_t adult = agenda_->data().params.adult_age;
    for (House& house : houses_) {
        bool has_adult = false;
        for (const PersonId id : house.members) {
            has_adult = has_adult || People::age_years(people.all()[id - 1], today) >= adult;
        }
        if (!has_adult) continue;
        std::int32_t x = 0;
        std::int32_t y = 0;
        (void)find_house_site(world, settlement, house.ref, hut->diameter_default_dm, x, y);  // P1487
        const WorkId id = open_work(world, hut_type, settlement, house.ref, x, y, 0, 0, kNoMaterial);
        Work& w = works_[id - 1];
        // The part done before the start is of the hut itself; the site's extra workdays come on top.
        const std::size_t site = site_of(w);
        move_site_hours(w, site, solar_code::kNoSite);
        // The part done before the start (P37), tasks in order.
        Rng rng = world.stream(stream_key(kPurposeInitial, house.ref));
        const BuildParams& p = data_.params;
        w.initial = p.initial_min + rng.uniform_fixed() * (p.initial_max - p.initial_min);
        Fixed total;
        for (const TaskState& t : w.tasks) total += t.required;
        Fixed left = total * w.initial;
        PersonId foreman = foreman_of(world, w);
        for (std::size_t k = 0; k < w.tasks.size() && left > Fixed::zero(); ++k) {
            TaskState& t = w.tasks[k];
            const Fixed take = std::min(left, t.required);
            t.done = take;
            t.hours = take;
            const BuildTaskDef& task = data_.tasks[hut->tasks[k]];
            const std::int32_t level = skills_ != nullptr && foreman != kNobody && skills_->tracked(foreman)
                                           ? skills_->level(foreman, task.skill)
                                           : p.reference_level;
            t.quality = take * contribution_quality(level, false);
            left -= take;
        }
        move_site_hours(w, solar_code::kNoSite, site);
    }
    // Where each house sleeps from today (P314).
    update_housing(world, settlement, today);
    return true;
}

// ------------------------------------------------------------------ housing

void ConstructionSystem::update_housing(World& world, SettlementId settlement, std::int64_t today) {
    const People& people = world.people();
    const std::span<const Person> all = people.all();
    const std::int32_t month = month_on(world, today);
    const BuildParams& p = data_.params;
    const std::int32_t adult = agenda_->data().params.adult_age;
    const std::uint8_t shelter_type = data_.work_index(data_.first_of_class(kShelter));
    const std::uint8_t hut_type = data_.work_index(data_.first_of_class(kHouse));
    std::vector<std::int32_t> guests(houses_.size(), 0);
    for (std::size_t h = 0; h < houses_.size(); ++h) {
        House& house = houses_[h];
        std::uint8_t state = kOldCastro;
        WorkId sleeps = kNoWork;
        if (house.dwelling != kNoWork && has_roof(works_[house.dwelling - 1])) {
            const Work& d = works_[house.dwelling - 1];
            state = d.status == kFinished ? kOwnFinished : kOwnHabitable;
            sleeps = d.id;
        }
        if (state == kOldCastro) {
            // With kin who have room (P314, 2): nearest kin, then the lowest house.
            std::int32_t best = p.max_kinship + 1;
            std::size_t host = SIZE_MAX;
            for (std::size_t k = 0; k < houses_.size(); ++k) {
                if (k == h || houses_[k].dwelling == kNoWork) continue;
                const Work& d = works_[houses_[k].dwelling - 1];
                if (!has_roof(d) || data_.works[d.type].cls != kHouse) continue;
                const std::optional<std::int32_t> g = kin_gens(people, house.ref, houses_[k].ref);
                if (!g || *g >= best) continue;
                const auto persons = static_cast<std::int32_t>(houses_[k].members.size() + house.members.size()) + guests[k];
                const Fixed radius = Fixed::ratio(d.diameter_dm, 20);
                const Fixed area = Fixed::lit(3.14159265) * radius * radius;
                if (Fixed::from_int(persons) * data_.works[d.type].m2_per_person > area * p.crowding) continue;
                best = *g;
                host = k;
            }
            if (host != SIZE_MAX) {
                guests[host] += static_cast<std::int32_t>(house.members.size());
                state = kWithKin;
                sleeps = houses_[host].dwelling;
            }
        }
        // Shelters of the house.
        Work* shelter = nullptr;
        for (Work& w : works_) {
            if (w.settlement != settlement || w.status == kClosed || data_.works[w.type].cls != kShelter) continue;
            if (w.owner < house_of_.size() && house_of_[w.owner] == h) shelter = &w;
        }
        if (state == kOldCastro && shelter != nullptr && is_dwelling(*shelter)) {
            state = kInShelter;
            sleeps = shelter->id;
        }
        if (state >= kWithKin && shelter != nullptr && shelter->status == kBuilding) close(world, *shelter, event_kind::work_close::kUndone);
        PersonState& ref = people_[house.ref - 1];
        std::int64_t old_since = -1;
        if (state == kOldCastro) {
            old_since = ref.housing == kOldCastro && ref.old_since >= 0 ? ref.old_since : today;
            bool has_adult = false;
            for (const PersonId id : house.members) has_adult = has_adult || People::age_years(all[id - 1], today) >= adult;
            if (shelter == nullptr && has_adult) {
                const bool bold = assembly_ != nullptr && assembly_->boldness_of(world, house.ref) >= Fixed::zero();
                const bool waited = today - old_since >= std::int64_t{p.old_castro_weeks} * 7 && !in_mask(data_.winter_mask, month);
                if (bold || waited) {
                    std::int32_t x = 0;
                    std::int32_t y = 0;
                    (void)find_site(world, settlement, data_.works[shelter_type].diameter_default_dm, x, y, true);
                    open_work(world, shelter_type, settlement, house.ref, x, y, 0, 0, kNoMaterial);
                }
            }
        }
        if (ref.housing != state || ref.sleeps_in != sleeps) {
            if (ref.housing != state) world.record_event(event_kind::kHousing, house.ref, sleeps, state);
        }
        for (const PersonId id : house.members) {
            PersonState& s = people_[id - 1];
            s.housing = state;
            s.sleeps_in = sleeps;
            s.old_since = old_since;
        }
        house.housing = state;
        // A house without a standing dwelling of its own (or with a twisted one)
        // opens its hut in the building season (P313).
        bool has_adult = false;
        for (const PersonId id : house.members) has_adult = has_adult || People::age_years(all[id - 1], today) >= adult;
        if (!has_adult || !in_mask(data_.season_mask, month)) continue;
        bool needs = true;
        bool building = false;
        for (const Work& w : works_) {
            if (w.settlement != settlement || w.status == kClosed || data_.works[w.type].cls != kHouse) continue;
            if (w.owner >= house_of_.size() || house_of_[w.owner] != h) continue;
            if (w.status == kBuilding) building = true;
            if (is_dwelling(w) && w.condition != kTwisted) needs = false;
        }
        if (needs && !building) {
            std::int32_t x = 0;
            std::int32_t y = 0;
            (void)find_house_site(world, settlement, house.ref, data_.works[hut_type].diameter_default_dm, x, y);  // P1487
            open_work(world, hut_type, settlement, house.ref, x, y, 0, 0, kNoMaterial);
        }
    }
}

// ------------------------------------------------------------------ the day

void ConstructionSystem::on_day(World& world) {
    if (settlements_.empty() || agenda_ == nullptr) return;
    today_.clear();
    pile_today_.clear();
    pile_short_.clear();
    worked_day_ = world.days_elapsed();
    people_.resize(world.people().size());
    if (agenda_->planned_day() != worked_day_) return;  // the agenda is off: nobody plans, nothing happens
    for (const SettlementId settlement : settlements_) process(world, settlement);
}

void ConstructionSystem::process(World& world, SettlementId settlement) {
    const People& people = world.people();
    const std::span<const Person> all = people.all();
    const std::int64_t today = world.days_elapsed();
    const Date date = world.date();
    const std::int32_t month = month_of(date.day_of_year);
    const BuildParams& p = data_.params;
    const AgendaData& agenda = agenda_->data();

    std::vector<PersonId> household(all.size(), kNobody);
    for (const PersonId id : people.living()) {
        if (all[id - 1].home == settlement) household[id - 1] = agenda_->household_of(id);
    }
    collect_houses(world, settlement, household, today, houses_, house_of_);
    for (Work& w : works_) {
        if (w.settlement == settlement && w.advanced < 0) w.advanced = today;  // P1353: a save made before it
    }
    const auto house_idx = [&](PersonId id) { return id < house_of_.size() ? house_of_[id] : kNoHouse; };

    // 1. Owners: the heir of the dead and departed (P313).
    for (Work& w : works_) {
        if (w.settlement != settlement || w.status == kClosed || data_.works[w.type].cls == kRepair) continue;
        if (w.owner == kNobody || house_idx(w.owner) != kNoHouse) continue;
        const PersonId heir = heir_of(world, w.owner, settlement);
        if (heir != kNobody && house_idx(heir) != kNoHouse) {
            w.owner = heir;
        } else if (w.status == kBuilding) {
            close(world, w, event_kind::work_close::kLeft);
        } else {
            w.owner = kNobody;
        }
    }

    // 1b. Two huts being built in one house (two houses became one: a union,
    // an orphan taken in; P367): the most advanced stays; each other goes to
    // the nearest kin house without a hut nor a dwelling (with an adult), else
    // it waits, unworked, until the house splits again.
    std::vector<std::uint8_t> parked(works_.size(), 0);
    {
        std::vector<std::vector<WorkId>> building(houses_.size());
        std::vector<std::uint8_t> has_home(houses_.size(), 0);
        for (const Work& w : works_) {
            if (w.settlement != settlement || w.status == kClosed || w.owner == kNobody || data_.works[w.type].cls != kHouse) continue;
            const std::uint32_t h = house_idx(w.owner);
            if (h == kNoHouse) continue;
            has_home[h] = 1;
            if (w.status == kBuilding) building[h].push_back(w.id);
        }
        for (std::size_t h = 0; h < houses_.size(); ++h) {
            if (building[h].size() < 2) continue;
            WorkId keep = building[h].front();
            for (const WorkId id : building[h]) {
                if (habitable_progress(works_[id - 1]) > habitable_progress(works_[keep - 1])) keep = id;
            }
            for (const WorkId id : building[h]) {
                if (id == keep) continue;
                Work& w = works_[id - 1];
                std::size_t target = SIZE_MAX;
                std::int32_t best = p.max_kinship + 1;
                for (std::size_t k = 0; k < houses_.size(); ++k) {
                    if (k == h || has_home[k] != 0) continue;
                    bool adult = false;
                    for (const PersonId m : houses_[k].members) {
                        adult = adult || People::age_years(all[m - 1], today) >= agenda.params.adult_age;
                    }
                    if (!adult) continue;
                    const std::optional<std::int32_t> g = kin_gens(people, houses_[h].ref, houses_[k].ref);
                    if (!g || *g >= best) continue;
                    best = *g;
                    target = k;
                }
                if (target == SIZE_MAX) {
                    parked[id - 1] = 1;
                    continue;
                }
                const PersonId before = w.owner;
                w.owner = houses_[target].ref;
                w.foreman = kNobody;
                has_home[target] = 1;
                world.record_event(event_kind::kWorkHandedOver, w.id, w.owner, before);
            }
        }
    }

    // 1b. P1618: a hut raised where its house's old one stands takes the old one down once its window
    // of order 404 is over (the house sleeps with its kin, in a shelter or in the old castro until the
    // new one is habitable: the dwellings below no longer find it).
    if (sites_) {
        for (std::size_t i = 0; i < works_.size(); ++i) {
            const Work& w = works_[i];
            if (w.settlement != settlement || w.status != kBuilding || data_.works[w.type].cls != kHouse || w.owner == kNobody ||
                today <= w.opened + p.site_choose_days) {
                continue;
            }
            const std::size_t site = site_of(w);
            if (site == solar_code::kNoSite) continue;
            if (const Work* old = old_hut_on(w.owner, site, w.id); old != nullptr) close(world, works_[old->id - 1], event_kind::work_close::kDismantled);
        }
    }

    // 2. Dwellings: each house uses its best one; the others go to roofless kin (P313).
    for (House& h : houses_) h.dwelling = kNoWork;
    const auto better = [&](const Work& a, const Work& b) {
        if (has_roof(a) != has_roof(b)) return has_roof(a);
        if ((a.condition == kTwisted) != (b.condition == kTwisted)) return b.condition == kTwisted;
        if ((a.status == kFinished) != (b.status == kFinished)) return a.status == kFinished;
        if (a.roof != b.roof) return a.roof > b.roof;
        return a.id < b.id;
    };
    std::vector<WorkId> spare;
    for (Work& w : works_) {
        if (w.settlement != settlement || !is_dwelling(w) || data_.works[w.type].cls != kHouse) continue;
        const std::uint32_t h = w.owner == kNobody ? kNoHouse : house_idx(w.owner);
        if (h == kNoHouse) {
            spare.push_back(w.id);
            continue;
        }
        House& house = houses_[h];
        if (house.dwelling == kNoWork) {
            house.dwelling = w.id;
        } else if (better(w, works_[house.dwelling - 1])) {
            spare.push_back(house.dwelling);
            house.dwelling = w.id;
        } else {
            spare.push_back(w.id);
        }
    }
    std::sort(spare.begin(), spare.end());
    for (const WorkId id : spare) {
        Work& w = works_[id - 1];
        if (!has_roof(w)) continue;
        for (House& house : houses_) {
            if (house.dwelling != kNoWork) continue;
            if (w.owner != kNobody) {
                const std::optional<std::int32_t> g = kin_gens(people, w.owner, house.ref);
                if (!g || *g > p.max_kinship) continue;
            }
            w.owner = house.ref;
            house.dwelling = id;
            break;
        }
    }
    for (Work& w : works_) {
        if (w.settlement != settlement || w.status == kClosed || data_.works[w.type].cls != kRepair) continue;
        const Work& target = works_[w.target - 1];
        if (target.status == kClosed || target.owner == kNobody) {
            close(world, w, event_kind::work_close::kLeft);
        } else {
            w.owner = target.owner;
        }
    }

    // 3. Work (P309-P311).
    const Norm n = norm(settlement, today);
    const std::int32_t pct = norm_pct(n, today);
    const std::size_t count = works_.size();
    std::vector<std::uint32_t> avail(count, 0);
    std::vector<std::uint32_t> done_start(count, 0);
    std::vector<PersonId> foreman(count, kNobody);
    std::vector<std::vector<WorkId>> own(houses_.size());
    std::vector<WorkId> huts;  // roofless houses' huts with a task
    for (const Work& w : works_) {
        if (w.settlement != settlement || w.status == kClosed || w.owner == kNobody) continue;
        const std::uint32_t h = house_idx(w.owner);
        if (h == kNoHouse) continue;
        avail[w.id - 1] = w.id - 1 < parked.size() && parked[w.id - 1] != 0 ? 0U : available(w, month);
        done_start[w.id - 1] = done_mask(w);
        if (avail[w.id - 1] == 0) continue;
        own[h].push_back(w.id);
        if (data_.works[w.type].cls == kHouse && w.status == kBuilding && houses_[h].housing < kOwnHabitable) {
            huts.push_back(w.id);
        }
        // Foreman: the order's, else the adult of the house with most Construction, the eldest on a tie.
        const House& house = houses_[h];
        PersonId best = kNobody;
        for (const PersonId id : house.members) {
            if (People::age_years(all[id - 1], today) < agenda.params.adult_age) continue;
            if (id == w.foreman) {
                best = id;
                break;
            }
            if (best == kNobody) {
                best = id;
                continue;
            }
            const std::int32_t a = skills_ != nullptr ? skills_->level(id, data_.building_skill) : 0;
            const std::int32_t b = skills_ != nullptr ? skills_->level(best, data_.building_skill) : 0;
            if (a > b || (a == b && all[id - 1].birth_day < all[best - 1].birth_day)) best = id;
        }
        foreman[w.id - 1] = best;
    }
    for (std::vector<WorkId>& list : own) {
        std::sort(list.begin(), list.end(), [&](WorkId a, WorkId b) {
            return works_[a - 1].priority != works_[b - 1].priority ? works_[a - 1].priority < works_[b - 1].priority : a < b;
        });
    }
    std::vector<std::uint8_t> taken(count * kTaskSlots, 0);  // people on (work, task, slot) today
    const auto place_of = [&](const Work& w, std::size_t pos) -> std::uint8_t {
        const std::int32_t place = data_.tasks[data_.works[w.type].tasks[pos]].place;
        if (place == kCoverPlace) {
            return w.cover < data_.materials.size() ? data_.sources[data_.materials[w.cover].source].place : 0;
        }
        return static_cast<std::uint8_t>(place);
    };
    const auto level_of = [&](PersonId id, std::size_t skill) {
        const std::int32_t level = skills_ != nullptr && skills_->tracked(id) ? skills_->level(id, skill) : -1;
        return level >= 0 ? level : p.reference_level;
    };
    struct Pending {
        std::size_t assignment = 0;
        std::int32_t level = 0;
    };
    std::vector<Pending> pending;
    for (const PersonId id : people.living()) {
        if (all[id - 1].home != settlement) continue;
        const std::uint32_t h = house_idx(id);
        const std::int64_t age = People::age_years(all[id - 1], today);
        const bool near_only = agenda_->near_home_only(id);
        for (std::size_t s = 0; s < agenda_code::kEvening; ++s) {
            const SlotPlan* plan = agenda_->plan(id, s);
            if (plan == nullptr || plan->activity != data_.build_activity) continue;
            ++stats_.build_slots;
            const auto takes = [&](WorkId wid) -> std::int32_t {
                const Work& w = works_[wid - 1];
                const BuildWorkDef& def = data_.works[w.type];
                std::int32_t pick = -1;
                std::int32_t pick_diff = 0;
                std::int32_t easiest = -1;
                std::int32_t easiest_diff = 1000;
                for (std::size_t pos = 0; pos < w.tasks.size(); ++pos) {
                    if (((avail[wid - 1] >> pos) & 1U) == 0 || w.tasks[pos].done >= w.tasks[pos].required) continue;
                    const BuildTaskDef& task = data_.tasks[def.tasks[pos]];
                    if (age < task.min_age || taken[(wid - 1) * kTaskSlots + pos * 2 + s] >= task.max_people) continue;
                    const std::uint8_t place = place_of(w, pos);
                    if (near_only && (place >= agenda.places.size() || !agenda.places[place].near_home)) continue;
                    const auto at = static_cast<std::int32_t>(pos);
                    if (task.difficulty < easiest_diff) {
                        easiest = at;
                        easiest_diff = task.difficulty;
                    }
                    if (id == foreman[wid - 1]) {
                        if (pick < 0 || task.difficulty > pick_diff) {
                            pick = at;
                            pick_diff = task.difficulty;
                        }
                    } else if (pick < 0 && level_of(id, task.skill) >= task.difficulty - 2) {
                        pick = at;
                    }
                }
                return pick >= 0 ? pick : easiest;
            };
            WorkId chosen = kNoWork;
            std::int32_t pos = -1;
            // P1051: the led person's promise of a hand in another house's work, first.
            const PersonId promised = life_ != nullptr && id == life_->led() ? life_->promised_work_house(today, s) : kNobody;
            if (const std::uint32_t ph = promised != kNobody ? house_idx(promised) : kNoHouse; ph != kNoHouse && ph != h) {
                for (const WorkId wid : own[ph]) {
                    pos = takes(wid);
                    if (pos >= 0) {
                        chosen = wid;
                        break;
                    }
                }
            }
            if (chosen == kNoWork && h != kNoHouse) {
                for (const WorkId wid : own[h]) {
                    pos = takes(wid);
                    if (pos >= 0) {
                        chosen = wid;
                        break;
                    }
                }
            }
            if (chosen == kNoWork && h != kNoHouse) {
                // A roofless kin house's hut: nearest kin, then the most behind, then the lowest id.
                std::int32_t best_gens = p.max_kinship + 1;
                std::int32_t best_progress = 0;
                for (const WorkId wid : huts) {
                    const Work& w = works_[wid - 1];
                    if (house_idx(w.owner) == h) continue;
                    const std::optional<std::int32_t> g = kin_gens(people, houses_[h].ref, w.owner);
                    if (!g || *g > best_gens) continue;
                    const std::int32_t prog = habitable_progress(w);
                    if (*g == best_gens && prog >= best_progress) continue;
                    const std::int32_t at = takes(wid);
                    if (at < 0) continue;
                    best_gens = *g;
                    best_progress = prog;
                    chosen = wid;
                    pos = at;
                }
            }
            if (chosen == kNoWork) {
                ++stats_.lost_slots;
                continue;
            }
            Work& w = works_[chosen - 1];
            const BuildTaskDef& task = data_.tasks[data_.works[w.type].tasks[static_cast<std::size_t>(pos)]];
            if (age < task.min_age) ++stats_.minors;
            const Fixed hours = Fixed::ratio(agenda_->slot_minutes(s, month), 60);
            const std::int32_t level = level_of(id, task.skill);
            Fixed effective = hours * level_yield(level, task.skill) / level_yield(p.reference_level, task.skill);
            if (food_ != nullptr) effective = effective * food_->work_factor(id);
            // The rest at the start of the slot (P379, ADR 0047): fewer hours and lower quality.
            std::int32_t tired_grades = 0;
            if (needs_ != nullptr) {
                effective = effective * needs_->work_factor(world, id, s);
                tired_grades = needs_->quality_penalty(world, id, s);
            }
            TaskState& t = w.tasks[static_cast<std::size_t>(pos)];
            // The pile of stone and clay (P511): with its loads at hand, the
            // hauling part of the task is skipped.
            if (zones_ != nullptr && task.haul_share > Fixed::zero() && task.haul_share < Fixed::one() && effective > Fixed::zero()) {
                Fixed kg;
                for (const auto& [m, amount] : task.materials) {
                    if (m < data_.materials.size() && data_.materials[m].from_pile) kg += amount * data_.materials[m].carry_kg;
                }
                const CastroZones* cz = zones_->castro(settlement);
                if (kg > Fixed::zero() && cz != nullptr && task.days > Fixed::zero()) {
                    const Fixed boosted = effective / (Fixed::one() - task.haul_share);
                    const Fixed work = std::min(boosted, t.required - t.done);
                    const Fixed hours_default = task.days * Fixed::from_int(p.hours_per_day);
                    const Fixed loads = work * kg / (hours_default * Fixed::from_int(zone_code::kLoadKg));
                    auto it = std::find_if(pile_today_.begin(), pile_today_.end(), [&](const auto& e) { return e.first == settlement; });
                    if (it == pile_today_.end()) {
                        pile_today_.emplace_back(settlement, Fixed::zero());
                        it = pile_today_.end() - 1;
                    }
                    if (cz->stone - it->second >= loads) {
                        it->second += loads;
                        stats_.pile_hours_saved += boosted - effective;
                        stats_.pile_loads += loads;
                        effective = boosted;
                        ++stats_.pile_slots;
                    } else if (std::none_of(pile_short_.begin(), pile_short_.end(), [&](const PileShort& ps) { return ps.work == chosen; })) {
                        std::uint8_t material = 0;
                        for (const auto& [m, amount] : task.materials) {
                            if (m < data_.materials.size() && data_.materials[m].from_pile) {
                                material = static_cast<std::uint8_t>(m);
                                break;
                            }
                        }
                        pile_short_.push_back(PileShort{chosen, data_.works[w.type].tasks[static_cast<std::size_t>(pos)], material});
                    }
                }
            }
            const Fixed before = t.done;
            t.done = std::min(t.required, t.done + effective);
            if (t.done > before) w.advanced = today;  // P1353
            ++taken[(chosen - 1) * kTaskSlots + static_cast<std::size_t>(pos) * 2 + s];
            Assignment a;
            a.person = id;
            a.slot = static_cast<std::uint8_t>(s);
            a.work = chosen;
            a.task = static_cast<std::uint8_t>(pos);
            a.place = place_of(w, static_cast<std::size_t>(pos));
            a.hours = hours;
            a.effective = effective;
            pending.push_back({today_.size(), std::max(0, level - tired_grades)});
            today_.push_back(a);
        }
    }
    // Quality (P312), once we know who worked where today.
    for (const Pending& pd : pending) {
        const Assignment& a = today_[pd.assignment];
        Work& w = works_[a.work - 1];
        const BuildTaskDef& task = data_.tasks[data_.works[w.type].tasks[a.task]];
        std::int32_t level = pd.level;
        const PersonId f = foreman[a.work - 1];
        if (task.difficulty >= 5 && f != kNobody) {
            const bool there = std::any_of(today_.begin(), today_.end(),
                                           [&](const Assignment& o) { return o.person == f && o.work == a.work; });
            if (there) level = std::max(level, level_of(f, task.skill) - 2);
        }
        const std::uint32_t h = house_idx(w.owner);
        const bool hut = data_.works[w.type].cls == kHouse;
        const bool haste = w.priority == kUrgent ||
                           (hut && pct >= 100 && h != kNoHouse && houses_[h].housing < kOwnHabitable);
        TaskState& t = w.tasks[a.task];
        t.hours += a.hours;
        t.quality += a.hours * contribution_quality(level, haste);
        w.real_hours += a.hours;
        if (data_.works[w.type].cls == kRepair) stats_.repair_hours[static_cast<std::size_t>(month)] += a.hours;
        if (task.difficulty >= 5 && h != kNoHouse) {
            const bool someone = std::any_of(houses_[h].members.begin(), houses_[h].members.end(), [&](PersonId m) {
                return level_of(m, task.skill) >= task.difficulty - 2;
            });
            if (someone) {
                stats_.hard_hours += a.hours;
                if (pd.level >= task.difficulty - 2) stats_.hard_hours_able += a.hours;
            }
        }
    }
    // Tasks done today and what follows.
    std::vector<WorkId> touched;
    for (const Assignment& a : today_) {
        if (touched.empty() || touched.back() != a.work) touched.push_back(a.work);
    }
    std::sort(touched.begin(), touched.end());
    touched.erase(std::unique(touched.begin(), touched.end()), touched.end());
    for (const WorkId wid : touched) {
        Work& w = works_[wid - 1];
        const BuildWorkDef& def = data_.works[w.type];
        const std::uint32_t done = done_mask(w);
        const std::uint32_t fresh = done & ~done_start[wid - 1];
        for (std::size_t pos = 0; pos < w.tasks.size(); ++pos) {
            if (((fresh >> pos) & 1U) != 0) {
                world.record_event(event_kind::kWorkTaskDone, wid, foreman[wid - 1], static_cast<std::int64_t>(def.tasks[pos]) + 1);
            }
        }
        const std::uint32_t all_tasks = (1U << w.tasks.size()) - 1U;
        if (def.cls == kRepair) {
            if (done == all_tasks) {
                Work& target = works_[w.target - 1];
                const Fixed restored = Fixed::one() - target.roof;
                Fixed q;
                Fixed hours;
                for (std::size_t pos = 0; pos < w.tasks.size(); ++pos) {
                    q += w.tasks[pos].quality;
                    hours += w.tasks[pos].hours;
                }
                const Fixed repair_quality = hours > Fixed::zero() ? q / hours : target.roof_quality;
                target.roof_quality = target.roof * target.roof_quality + restored * repair_quality;
                target.roof = Fixed::one();
                stats_.roof_restored += restored;
                close(world, w, event_kind::work_close::kFinished);
            }
            continue;
        }
        if (w.status == kBuilding && (def.habitable_mask & ~done) == 0) {
            w.status = kHabitable;
            w.habitable_day = today;
            w.roof = Fixed::one();
            w.posts = Fixed::one();
            const auto component_quality = [&](std::uint32_t mask) {
                Fixed q;
                Fixed hours;
                for (std::size_t pos = 0; pos < w.tasks.size(); ++pos) {
                    if (((mask >> pos) & 1U) == 0) continue;
                    q += w.tasks[pos].quality;
                    hours += w.tasks[pos].hours;
                }
                return hours > Fixed::zero() ? q / hours : Fixed::from_int(p.quality_ordinary);
            };
            w.roof_quality = component_quality(def.roof.task_mask);
            w.posts_quality = component_quality(def.posts.task_mask);
            if (def.cls == kShelter) {
                Rng rng = world.stream(stream_key(kPurposeShelter, wid));
                w.expires = today + rng.uniform_int(def.life_min_days, def.life_max_days);
            }
        }
        if (w.status == kHabitable && done == all_tasks) {
            w.status = kFinished;
            w.finished_day = today;
        }
    }

    // 3b. The roofs the fire of a burn caught yesterday (M1c): the whole cover.
    if (mountain_ != nullptr) {
        std::vector<PersonId> fired;
        mountain_->roof_fires(world, settlement, fired);
        for (const PersonId member : fired) {
            const PersonState* ps = person(member);
            if (ps == nullptr || ps->sleeps_in == kNoWork || ps->sleeps_in > works_.size()) continue;
            Work& w = works_[ps->sleeps_in - 1];
            if (w.settlement != settlement || !is_dwelling(w) || w.status == kClosed || w.roof <= Fixed::zero()) continue;
            const Fixed damage = w.roof;
            w.roof = Fixed::zero();
            world.record_event(event_kind::kWorkDamage, w.id, 0,
                               event_kind::damage_value(static_cast<std::uint32_t>((damage * Fixed::from_int(1000)).floor_int()),
                                                        event_kind::work_damage::kFire));
        }
    }

    // 4. Ageing, storms and repairs (P312).
    bool storm = false;
    for (const Event& e : world.events().between(today, today)) {
        storm = storm || (e.kind == event_kind::kWeather && e.subject == settlement && e.object == food_code::kStorm);
    }
    const Fixed storm_share = food_ != nullptr ? food_->data().climate.storm_house_share : Fixed::zero();
    const Fixed weight = data_.building_skill < data_.skill_weight.size() ? data_.skill_weight[data_.building_skill] : Fixed::zero();
    const auto life_of = [&](const Component& c, Fixed quality, Fixed material) {
        const auto l = static_cast<std::size_t>(std::clamp<std::int64_t>(quality.round_int(), 0, skill_code::kMaxLevel));
        const Fixed durability = Fixed::one() + weight * (data_.durability[l] - Fixed::one());
        return std::clamp(c.years * durability * material, c.min_years, c.max_years);
    };
    const std::uint8_t repair_type = data_.work_index(data_.first_of_class(kRepair));
    for (std::size_t i = 0; i < works_.size(); ++i) {
        if (works_[i].settlement != settlement || !is_dwelling(works_[i])) continue;
        const BuildWorkDef& def = data_.works[works_[i].type];
        if (def.cls == kShelter) {
            if (today >= works_[i].expires) close(world, works_[i], event_kind::work_close::kUndone);
            continue;
        }
        ++stats_.dwelling_days;
        const Fixed material = works_[i].cover < data_.materials.size() ? data_.materials[works_[i].cover].durability : Fixed::one();
        const Fixed year = Fixed::from_int(kDaysPerYear);
        Work& w = works_[i];
        w.roof = std::max(Fixed::zero(), w.roof - Fixed::one() / (life_of(def.roof, w.roof_quality, material) * year));
        w.posts = std::max(Fixed::zero(), w.posts - Fixed::one() / (life_of(def.posts, w.posts_quality, Fixed::one()) * year));
        if (storm && world.stream(stream_key(kPurposeStorm, w.id, static_cast<std::uint64_t>(static_cast<std::int64_t>(date.year))))
                         .chance(storm_share)) {
            Rng rng = world.stream(stream_key(kPurposeStormDamage, w.id, static_cast<std::uint64_t>(static_cast<std::int64_t>(date.year))));
            Fixed damage = p.storm_min + rng.uniform_fixed() * (p.storm_max - p.storm_min);
            if (data_.grade_of(w.roof_quality) >= 2) damage = damage * p.storm_good;
            damage = std::min(damage, w.roof);
            w.roof -= damage;
            world.record_event(event_kind::kWorkDamage, w.id, 0,
                               event_kind::damage_value(static_cast<std::uint32_t>((damage * Fixed::from_int(1000)).floor_int()),
                                                        event_kind::work_damage::kStorm));
        }
        const std::uint8_t condition = w.roof < p.roof_gone        ? kRoofless
                                       : w.posts < p.posts_twisted ? kTwisted
                                       : w.roof < p.roof_leaking   ? kLeaking
                                                                    : kSound;
        if (condition != w.condition) {
            w.condition = condition;
            world.record_event(event_kind::kWorkCondition, w.id, 0, condition);
        }
        if (w.posts <= Fixed::zero()) {
            close(world, w, event_kind::work_close::kRuined);
            continue;
        }
        if (w.roof < p.roof_repair && w.owner != kNobody) {
            const WorkId target = w.id;
            Work* open = nullptr;
            for (Work& r : works_) {
                if (r.status != kClosed && r.target == target && data_.works[r.type].cls == kRepair) open = &r;
            }
            if (open == nullptr) {
                const Fixed missing = Fixed::one() - w.roof;
                const std::int32_t x = w.x_dm;
                const std::int32_t y = w.y_dm;
                const std::int32_t d = w.diameter_dm;
                const std::uint8_t cover = w.cover;
                const PersonId owner = w.owner;
                const WorkId rid = open_work(world, repair_type, settlement, owner, x, y, d, 0, cover);
                Work& r = works_[rid - 1];  // works_ may have grown: no references kept across open_work
                r.target = target;
                r.repair_share = missing;
                for (TaskState& t : r.tasks) t.required = t.required * missing;
                r.urgent_repair = works_[target - 1].roof < p.roof_repair_urgent;
            } else if (w.roof < p.roof_repair_urgent) {
                open->urgent_repair = true;
            }
        }
    }

    // 5. Where each house sleeps (P314) and new huts (P313).
    update_housing(world, settlement, today);

    // 6. The field slots before the spring sowings (P315).
    if (food_ != nullptr) {
        const std::int32_t doy = date.day_of_year;
        for (std::size_t k = 0; k < 2; ++k) {
            const std::int32_t sow = k == 0 ? food_->data().params.day_sow_beans : food_->data().params.day_sow_millets;
            const std::int32_t until = ((sow - doy) % kDaysPerYear + kDaysPerYear) % kDaysPerYear;
            if (until < 1 || until > p.sowing_window_days) continue;
            if (until == p.sowing_window_days) {
                for (PersonState& ps : people_) {
                    ps.field_slots[k] = 0;
                    ps.field_moved[k] = 0;
                }
            }
            for (const PersonId id : people.living()) {
                if (all[id - 1].home != settlement) continue;
                PersonState& ps = people_[id - 1];
                for (std::size_t s = 0; s < agenda_code::kEvening; ++s) {
                    const std::uint8_t moved = agenda_->moved_from(id, s);
                    const SlotPlan* plan = agenda_->plan(id, s);
                    const auto field = [&](std::uint8_t a) { return a < 32 && ((data_.field >> a) & 1U) != 0; };
                    if (moved != agenda_code::kNone && field(moved)) {
                        ps.field_slots[k] = static_cast<std::uint16_t>(std::min(65535, ps.field_slots[k] + 1));
                        ps.field_moved[k] = static_cast<std::uint16_t>(std::min(65535, ps.field_moved[k] + 1));
                    } else if (plan != nullptr && field(plan->activity)) {
                        ps.field_slots[k] = static_cast<std::uint16_t>(std::min(65535, ps.field_slots[k] + 1));
                    }
                }
            }
        }
    }
}

// ------------------------------------------------------------------ orders

OrderResult ConstructionSystem::on_order(World& world, const Order& order) {
    const std::int64_t today = world.days_elapsed();
    if (order.kind == kTestBuildNorm) {
        if (!enabled_for(order.target) || order.params[0] < 0 || order.params[0] > 100 || order.params[1] < 0 ||
            order.params[1] > 365) {
            return OrderResult::rejected(order_reason::kInvalidParams);
        }
        forced_.push_back({today, order.target, {order.params[0], order.params[1]}});
        return OrderResult::applied();
    }
    if (order.kind == kTestBuildOwner) {
        if (order.target == kNoWork || order.target > works_.size()) return OrderResult::rejected(order_reason::kInvalidTarget);
        Work& w = works_[order.target - 1];
        const Person* p = order.params[0] > 0 && order.params[0] <= static_cast<std::int64_t>(world.people().size())
                              ? world.people().find(static_cast<PersonId>(order.params[0]))
                              : nullptr;
        if (w.status == kClosed || !enabled_for(w.settlement)) return OrderResult::rejected(order_reason::kInvalidTarget);
        if (p == nullptr || p->is_dead() || p->home != w.settlement) return OrderResult::rejected(order_reason::kInvalidParams);
        w.owner = static_cast<PersonId>(order.params[0]);
        w.foreman = kNobody;
        return OrderResult::applied();
    }
    if (!order_kind::is_build(order.kind)) return OrderResult::not_mine();
    if (agenda_ == nullptr) return OrderResult::rejected(order_reason::kNotPossible);
    const People& people = world.people();
    const std::span<const Person> all = people.all();
    const std::int32_t month = month_of(world.date().day_of_year);
    const BuildParams& p = data_.params;
    const auto decline = [&](PersonId ref, std::uint32_t why) {
        world.record_event(event_kind::kWorkDeclined, order.id, ref, why);
        return OrderResult::rejected(order_reason::kDeclined);
    };
    // The houses of today (the agenda plans after the orders).
    const auto houses_of = [&](SettlementId settlement, std::vector<House>& out, std::vector<std::uint32_t>& index) {
        const std::vector<PersonId> household = provisional_households(world, agenda_->data().params, demography_, today);
        collect_houses(world, settlement, household, today, out, index);
    };
    std::vector<House> houses;
    std::vector<std::uint32_t> index;

    if (order.kind == order_kind::kSuggestWork) {
        const PersonId target = order.target;
        if (target == kNobody || target > all.size() || all[target - 1].is_dead() || !enabled_for(all[target - 1].home)) {
            return OrderResult::rejected(order_reason::kInvalidTarget);
        }
        const SettlementId settlement = all[target - 1].home;
        const std::int64_t code = order.params[0];
        if (code < 1 || code > static_cast<std::int64_t>(data_.works.size())) return OrderResult::rejected(order_reason::kInvalidParams);
        const auto type = static_cast<std::uint8_t>(code - 1);
        const BuildWorkDef& def = data_.works[type];
        if (def.cls == kCommon) return OrderResult::rejected(order_reason::kInvalidParams);
        bool epoch = false;
        for (const auto& [first, last] : def.epoch_years) {
            epoch = epoch || (world.date().year >= first && world.date().year <= last);
        }
        if (!epoch) return OrderResult::rejected(order_reason::kInvalidParams);
        const auto low = [](std::int64_t v) { return static_cast<std::int32_t>(static_cast<std::uint32_t>(static_cast<std::uint64_t>(v) & 0xFFFFFFFFU)); };
        const auto high = [](std::int64_t v) { return static_cast<std::int32_t>(static_cast<std::uint32_t>(static_cast<std::uint64_t>(v) >> 32)); };
        std::int32_t diameter = low(order.params[2]);
        const std::int32_t door = high(order.params[2]);
        std::uint8_t cover = kNoMaterial;
        if (def.cls == kHouse || def.cls == kShelter) {
            if (diameter == 0) diameter = def.diameter_default_dm;
            if (diameter < def.diameter_min_dm || diameter > def.diameter_max_dm || door < 0 || door > 359) {
                return OrderResult::rejected(order_reason::kInvalidParams);
            }
        }
        if (def.cls == kHouse) {
            const std::int32_t c = low(order.params[3]);
            if (high(order.params[3]) != 0) return OrderResult::rejected(order_reason::kInvalidParams);  // socle: stage 3
            if (c != 0) {
                const auto m = static_cast<std::size_t>(c - 1);
                if (c < 0 || std::find(def.covers.begin(), def.covers.end(), m) == def.covers.end()) {
                    return OrderResult::rejected(order_reason::kInvalidParams);
                }
                cover = static_cast<std::uint8_t>(m);
            }
        } else if (order.params[1] != 0 || order.params[3] != 0 || (def.cls == kRepair && order.params[2] != 0)) {
            return OrderResult::rejected(order_reason::kInvalidParams);
        }
        std::int32_t x = 0;
        std::int32_t y = 0;
        const bool given = order.params[1] != 0;
        if (given) {
            x = low(order.params[1]);
            y = high(order.params[1]);
            const std::int64_t a = p.croa_x_dm;
            const std::int64_t b = p.croa_y_dm;
            if (std::int64_t{x} * x * b * b + std::int64_t{y} * y * a * a > a * a * b * b ||
                !site_free(settlement, x, y, diameter, kNoWork)) {
                return OrderResult::rejected(order_reason::kNotPossible);
            }
        }
        houses_of(settlement, houses, index);
        const std::uint32_t h = target < index.size() ? index[target] : kNoHouse;
        if (h == kNoHouse) return OrderResult::rejected(order_reason::kInvalidTarget);
        const House& house = houses[h];
        const auto owned = [&](const Work& w) {
            return w.settlement == settlement && w.status != kClosed && w.owner < index.size() && index[w.owner] == h;
        };
        const PersonState* ref = person(house.ref);
        const std::uint8_t housing = ref != nullptr ? ref->housing : kNoHousing;
        const Work* dwelling = nullptr;
        for (const Work& w : works_) {
            if (owned(w) && data_.works[w.type].cls == kHouse && is_dwelling(w) &&
                (dwelling == nullptr || w.roof > dwelling->roof)) {
                dwelling = &w;
            }
        }
        for (const Work& w : works_) {
            if (owned(w) && data_.works[w.type].cls == def.cls && (def.cls != kHouse || w.status == kBuilding)) {
                return decline(house.ref, event_kind::work_decline::kBusy);
            }
        }
        if (def.cls == kHouse && dwelling != nullptr && has_roof(*dwelling) && dwelling->condition != kTwisted) {
            return decline(house.ref, event_kind::work_decline::kHasHouse);
        }
        if (def.cls == kShelter && housing >= kWithKin) return decline(house.ref, event_kind::work_decline::kHasRoof);
        if (def.cls == kRepair) {
            if (dwelling == nullptr) return OrderResult::rejected(order_reason::kNotPossible);
            if (dwelling->roof >= p.roof_accept_repair) return decline(house.ref, event_kind::work_decline::kRoofHolds);
            for (const Work& w : works_) {
                if (w.status != kClosed && w.target == dwelling->id) return decline(house.ref, event_kind::work_decline::kBusy);
            }
            const Fixed missing = Fixed::one() - dwelling->roof;
            const WorkId target_work = dwelling->id;
            const WorkId rid = open_work(world, type, settlement, house.ref, dwelling->x_dm, dwelling->y_dm,
                                         dwelling->diameter_dm, 0, dwelling->cover);
            Work& r = works_[rid - 1];
            r.target = target_work;
            r.repair_share = missing;
            for (TaskState& t : r.tasks) t.required = t.required * missing;
            r.urgent_repair = works_[target_work - 1].roof < p.roof_repair_urgent;
            return OrderResult::applied();
        }
        if (!given && !(def.cls == kHouse ? find_house_site(world, settlement, house.ref, diameter, x, y)
                                          : find_site(world, settlement, diameter, x, y, true))) {
            return OrderResult::rejected(order_reason::kNotPossible);
        }
        open_work(world, type, settlement, house.ref, x, y, diameter, door, cover);
        return OrderResult::applied();
    }

    if (order.kind == order_kind::kWorkSite) return site_order(world, order);  // P1487

    // 401-403: the target is a work.
    if (order.target == kNoWork || order.target > works_.size()) return OrderResult::rejected(order_reason::kInvalidTarget);
    Work& w = works_[order.target - 1];
    const BuildWorkDef& def = data_.works[w.type];
    if (w.status == kClosed || w.status == kFinished || def.cls == kCommon || !enabled_for(w.settlement)) {
        return OrderResult::rejected(order_reason::kInvalidTarget);
    }
    houses_of(w.settlement, houses, index);
    const std::uint32_t h = w.owner != kNobody && w.owner < index.size() ? index[w.owner] : kNoHouse;
    const PersonId ref = h != kNoHouse ? houses[h].ref : kNobody;
    switch (order.kind) {
        case order_kind::kWorkPriority: {
            if (order.params[0] < kUrgent || order.params[0] > kCalm) return OrderResult::rejected(order_reason::kInvalidParams);
            if (order.params[0] == kUrgent && def.cls == kRepair && w.target != kNoWork &&
                works_[w.target - 1].roof >= p.roof_repair_urgent && !in_mask(data_.repair_mask, month)) {
                return decline(ref, event_kind::work_decline::kNoHurry);
            }
            w.priority = static_cast<std::uint8_t>(order.params[0]);
            if (def.cls == kRepair && w.priority == kUrgent) w.urgent_repair = true;
            return OrderResult::applied();
        }
        case order_kind::kWorkForeman: {
            const ForemanCheck check = foreman_check(world, w.id, order.params[0], today);
            if (check.reason == order_reason::kDeclined) return decline(check.ref, check.decline);
            if (check.reason != order_reason::kNone) return OrderResult::rejected(check.reason);
            w.foreman = static_cast<PersonId>(order.params[0]);
            return OrderResult::applied();
        }
        case order_kind::kWorkPause: {
            const std::int64_t what = order.params[0];
            if (what < 0 || what > 2) return OrderResult::rejected(order_reason::kInvalidParams);
            if (what == 2) {
                const std::uint32_t done = done_mask(w);
                if (def.cls != kShelter && (done & ~1U) != 0) return OrderResult::rejected(order_reason::kNotPossible);
                close(world, w, event_kind::work_close::kLeft);
                return OrderResult::applied();
            }
            if (what == 0 && def.cls == kHouse && w.status == kBuilding && (month >= 9 || month <= 1)) {
                const PersonState* rs = person(ref);
                if (rs == nullptr || rs->housing < kWithKin) return decline(ref, event_kind::work_decline::kNoPause);
            }
            w.paused = what == 0;
            return OrderResult::applied();
        }
        default:
            break;
    }
    return OrderResult::rejected(order_reason::kInvalidParams);
}

// ------------------------------------------------------------------ persistence

std::uint64_t ConstructionSystem::state_hash() const noexcept {
    std::uint64_t h = hash_mix(kHashSeed, settlements_.size());
    for (const SettlementId s : settlements_) h = hash_mix(h, s);
    h = hash_mix(h, works_.size());
    const auto fx = [&](Fixed f) { h = hash_mix(h, static_cast<std::uint64_t>(f.raw())); };
    const auto i64 = [&](std::int64_t v) { h = hash_mix(h, static_cast<std::uint64_t>(v)); };
    for (const Work& w : works_) {
        h = hash_mix(h, w.type);
        h = hash_mix(h, w.settlement);
        h = hash_mix(h, w.owner);
        h = hash_mix(h, w.target);
        i64(w.opened);
        i64(w.habitable_day);
        i64(w.finished_day);
        i64(w.closed_day);
        h = hash_mix(h, w.status);
        h = hash_mix(h, w.close_reason);
        h = hash_mix(h, w.priority);
        h = hash_mix(h, w.paused ? 1U : 0U);
        h = hash_mix(h, w.urgent_repair ? 1U : 0U);
        h = hash_mix(h, w.foreman);
        i64(w.x_dm);
        i64(w.y_dm);
        i64(w.diameter_dm);
        i64(w.door_deg);
        h = hash_mix(h, w.cover);
        fx(w.initial);
        fx(w.real_hours);
        fx(w.repair_share);
        for (const TaskState& t : w.tasks) {
            fx(t.required);
            fx(t.done);
            fx(t.hours);
            fx(t.quality);
        }
        fx(w.roof);
        fx(w.posts);
        fx(w.roof_quality);
        fx(w.posts_quality);
        i64(w.expires);
        h = hash_mix(h, w.condition);
        i64(w.advanced);  // P1353
    }
    h = hash_mix(h, people_.size());
    for (const PersonState& s : people_) {
        h = hash_mix(h, s.housing);
        h = hash_mix(h, s.sleeps_in);
        i64(s.old_since);
        for (std::size_t k = 0; k < 2; ++k) {
            h = hash_mix(h, s.field_slots[k]);
            h = hash_mix(h, s.field_moved[k]);
        }
    }
    h = hash_mix(h, forced_.size());
    for (const ForcedNorm& f : forced_) {
        i64(f.day);
        h = hash_mix(h, f.settlement);
        i64(f.params[0]);
        i64(f.params[1]);
    }
    return h;
}

void ConstructionSystem::save(Writer& out) const {
    out.u32(static_cast<std::uint32_t>(settlements_.size()));
    if (settlements_.empty()) return;
    for (const SettlementId s : settlements_) out.u32(s);
    out.u64(data_.fingerprint);
    out.u32(static_cast<std::uint32_t>(works_.size()));
    for (const Work& w : works_) {
        out.u8(w.type);
        out.u32(w.settlement);
        out.u32(w.owner);
        out.u32(w.target);
        out.i64(w.opened);
        out.i64(w.habitable_day);
        out.i64(w.finished_day);
        out.i64(w.closed_day);
        out.u8(w.status);
        out.u8(w.close_reason);
        out.u8(w.priority);
        out.boolean(w.paused);
        out.boolean(w.urgent_repair);
        out.u32(w.foreman);
        out.i32(w.x_dm);
        out.i32(w.y_dm);
        out.i32(w.diameter_dm);
        out.i32(w.door_deg);
        out.u8(w.cover);
        out.i64(w.initial.raw());
        out.i64(w.real_hours.raw());
        out.i64(w.repair_share.raw());
        for (const TaskState& t : w.tasks) {
            out.i64(t.required.raw());
            out.i64(t.done.raw());
            out.i64(t.hours.raw());
            out.i64(t.quality.raw());
        }
        out.i64(w.roof.raw());
        out.i64(w.posts.raw());
        out.i64(w.roof_quality.raw());
        out.i64(w.posts_quality.raw());
        out.i64(w.expires);
        out.u8(w.condition);
    }
    out.u32(static_cast<std::uint32_t>(people_.size()));
    for (const PersonState& s : people_) {
        out.u8(s.housing);
        out.u32(s.sleeps_in);
        out.i64(s.old_since);
        for (std::size_t k = 0; k < 2; ++k) {
            out.u16(s.field_slots[k]);
            out.u16(s.field_moved[k]);
        }
    }
    out.u32(static_cast<std::uint32_t>(forced_.size()));
    for (const ForcedNorm& f : forced_) {
        out.i64(f.day);
        out.u32(f.settlement);
        out.i64(f.params[0]);
        out.i64(f.params[1]);
    }
    // P1353: the day each work last advanced, at the end (a block of before loads without it).
    out.u32(static_cast<std::uint32_t>(works_.size()));
    for (const Work& w : works_) out.i64(w.advanced);
}

bool ConstructionSystem::load(Reader& in) {
    const std::uint32_t n_settlements = in.u32();
    if (!in.ok() || n_settlements > in.remaining() / 4) return false;
    std::vector<SettlementId> settlements;
    std::vector<Work> works;
    std::vector<PersonState> people;
    std::vector<ForcedNorm> forced;
    if (n_settlements > 0) {
        for (std::uint32_t i = 0; i < n_settlements; ++i) {
            const SettlementId s = in.u32();
            if (!in.ok() || s == kNoSettlement || (!settlements.empty() && s <= settlements.back())) return false;
            settlements.push_back(s);
        }
        if (in.u64() != data_.fingerprint) return false;
        const std::uint32_t n_works = in.u32();
        if (!in.ok() || n_works > in.remaining() / 64) return false;
        const Fixed one = Fixed::one();
        const Fixed ten = Fixed::from_int(10);
        const auto fixed = [&](Fixed lo, Fixed hi, Fixed& out) {
            out = Fixed::from_raw(in.i64());
            return out >= lo && out <= hi;
        };
        for (std::uint32_t i = 0; i < n_works; ++i) {
            Work w;
            w.id = i + 1;
            w.type = in.u8();
            if (!in.ok() || w.type >= data_.works.size()) return false;
            const BuildWorkDef& def = data_.works[w.type];
            w.settlement = in.u32();
            w.owner = in.u32();
            w.target = in.u32();
            w.opened = in.i64();
            w.habitable_day = in.i64();
            w.finished_day = in.i64();
            w.closed_day = in.i64();
            w.status = in.u8();
            w.close_reason = in.u8();
            w.priority = in.u8();
            w.paused = in.boolean();
            w.urgent_repair = in.boolean();
            w.foreman = in.u32();
            w.x_dm = in.i32();
            w.y_dm = in.i32();
            w.diameter_dm = in.i32();
            w.door_deg = in.i32();
            w.cover = in.u8();
            if (!in.ok() || !std::binary_search(settlements.begin(), settlements.end(), w.settlement) ||
                w.status > kClosed || w.close_reason > event_kind::work_close::kDismantled || w.priority < kUrgent ||
                w.priority > kCalm || w.target > n_works || w.target == w.id || w.diameter_dm < 0 || w.diameter_dm > 10000 ||
                w.door_deg < 0 || w.door_deg > 359 || (w.cover != kNoMaterial && w.cover >= data_.materials.size()) ||
                w.opened < 0 || w.habitable_day < -1 || w.finished_day < -1 || w.closed_day < -1) {
                return false;
            }
            if (!fixed(Fixed::zero(), one, w.initial) || !fixed(Fixed::zero(), Fixed::from_int(1000000), w.real_hours) ||
                !fixed(Fixed::zero(), one, w.repair_share)) {
                return false;
            }
            w.tasks.resize(def.tasks.size());
            for (TaskState& t : w.tasks) {
                if (!fixed(Fixed::zero(), Fixed::from_int(1000000), t.required) || !fixed(Fixed::zero(), t.required, t.done) ||
                    !fixed(Fixed::zero(), Fixed::from_int(1000000), t.hours) ||
                    !fixed(Fixed::zero(), Fixed::from_int(10000000), t.quality)) {
                    return false;
                }
            }
            if (!fixed(Fixed::zero(), one, w.roof) || !fixed(Fixed::zero(), one, w.posts) ||
                !fixed(Fixed::zero(), ten, w.roof_quality) || !fixed(Fixed::zero(), ten, w.posts_quality)) {
                return false;
            }
            w.expires = in.i64();
            w.condition = in.u8();
            if (!in.ok() || w.expires < -1 || w.condition > kTwisted) return false;
            works.push_back(std::move(w));
        }
        for (const Work& w : works) {
            if (w.target != kNoWork && data_.works[works[w.target - 1].type].cls != kHouse) return false;
        }
        const std::uint32_t n_people = in.u32();
        if (!in.ok() || n_people > in.remaining() / 8) return false;
        people.resize(n_people);
        for (PersonState& s : people) {
            s.housing = in.u8();
            s.sleeps_in = in.u32();
            s.old_since = in.i64();
            for (std::size_t k = 0; k < 2; ++k) {
                s.field_slots[k] = in.u16();
                s.field_moved[k] = in.u16();
                if (s.field_moved[k] > s.field_slots[k]) return false;
            }
            if (!in.ok() || s.housing > kOwnFinished || s.sleeps_in > n_works || s.old_since < -1) return false;
        }
        const std::uint32_t n_forced = in.u32();
        if (!in.ok() || n_forced > in.remaining() / 8) return false;
        for (std::uint32_t i = 0; i < n_forced; ++i) {
            ForcedNorm f;
            f.day = in.i64();
            f.settlement = in.u32();
            f.params[0] = in.i64();
            f.params[1] = in.i64();
            if (!in.ok() || f.params[0] < 0 || f.params[0] > 100 || f.params[1] < 0 || f.params[1] > 365) return false;
            forced.push_back(f);
        }
        if (!in.ok()) return false;
        // P1353: a block of before ends here (each work's last advance stays unknown).
        if (!in.at_end()) {
            if (in.u32() != works.size()) return false;
            for (Work& w : works) {
                w.advanced = in.i64();
                if (!in.ok() || w.advanced < -1) return false;
            }
        }
    }
    settlements_ = std::move(settlements);
    works_ = std::move(works);
    people_ = std::move(people);
    forced_ = std::move(forced);
    today_.clear();
    worked_day_ = -1;
    stats_ = Stats{};
    kin_cache_.clear();
    return true;
}

ConstructionSystem::ForemanCheck ConstructionSystem::foreman_check(const World& world, WorkId work, std::int64_t person,
                                                                 std::int64_t day) const {
    ForemanCheck c;
    if (work == kNoWork || work > works_.size() || agenda_ == nullptr) {
        c.reason = order_reason::kInvalidTarget;
        return c;
    }
    const Work& w = works_[work - 1];
    const BuildWorkDef& def = data_.works[w.type];
    if (w.status == kClosed || w.status == kFinished || def.cls == kCommon || !enabled_for(w.settlement)) {
        c.reason = order_reason::kInvalidTarget;
        return c;
    }
    const std::span<const Person> all = world.people().all();
    const std::vector<PersonId> household = provisional_households(world, agenda_->data().params, demography_, day);
    std::vector<House> houses;
    std::vector<std::uint32_t> index;
    collect_houses(world, w.settlement, household, day, houses, index);
    const std::uint32_t h = w.owner != kNobody && w.owner < index.size() ? index[w.owner] : kNoHouse;
    const std::int32_t adult = agenda_->data().params.adult_age;
    if (h != kNoHouse) {
        c.ref = houses[h].ref;
        for (const PersonId m : houses[h].members) {
            if (People::age_years(all[m - 1], day) < adult) continue;
            c.adults.push_back(m);
            if (m == w.foreman) {
                c.current = m;
                break;
            }
            const std::int32_t a = skills_ != nullptr ? skills_->level(m, data_.building_skill) : 0;
            const std::int32_t b = skills_ != nullptr && c.current != kNobody ? skills_->level(c.current, data_.building_skill) : -1;
            if (c.current == kNobody || a > b || (a == b && all[m - 1].birth_day < all[c.current - 1].birth_day)) c.current = m;
        }
        // The loop above stops at the foreman; the list of who may lead is every adult.
        c.adults.clear();
        for (const PersonId m : houses[h].members) {
            if (People::age_years(all[m - 1], day) >= adult) c.adults.push_back(m);
        }
    }
    const auto id = static_cast<PersonId>(person);
    if (h == kNoHouse || person <= 0 || person > static_cast<std::int64_t>(all.size()) || all[id - 1].is_dead() ||
        People::age_years(all[id - 1], day) < adult ||
        std::find(houses[h].members.begin(), houses[h].members.end(), id) == houses[h].members.end()) {
        c.reason = order_reason::kInvalidParams;
        return c;
    }
    if (skills_ != nullptr && c.current != kNobody &&
        skills_->level(id, data_.building_skill) < skills_->level(c.current, data_.building_skill) - 2) {
        c.reason = order_reason::kDeclined;
        c.decline = event_kind::work_decline::kNotSkilled;
    }
    return c;
}

Fixed ConstructionSystem::pile_loads_left(const Work& w) const noexcept {
    const Fixed hours_per_day = Fixed::from_int(data_.params.hours_per_day);
    const std::vector<std::uint8_t>& task_ids = data_.works[w.type].tasks;
    Fixed loads;
    for (std::size_t pos = 0; pos < w.tasks.size() && pos < task_ids.size(); ++pos) {
        const TaskState& t = w.tasks[pos];
        const BuildTaskDef& task = data_.tasks[task_ids[pos]];
        if (task.haul_share <= Fixed::zero() || task.haul_share >= Fixed::one() || task.days <= Fixed::zero()) continue;
        Fixed kg;
        for (const auto& [m, amount] : task.materials) {
            if (m < data_.materials.size() && data_.materials[m].from_pile) kg += amount * data_.materials[m].carry_kg;
        }
        if (kg <= Fixed::zero() || t.required <= t.done) continue;
        loads += (t.required - t.done) * kg / (task.days * hours_per_day * Fixed::from_int(zone_code::kLoadKg));
    }
    return loads;
}

ConstructionSystem::PileDemand ConstructionSystem::pile_demand(SettlementId settlement) const noexcept {
    PileDemand out;
    bool next_found = false;
    for (const Work& w : works_) {
        if (w.settlement != settlement || w.closed_day >= 0 ||
            (w.status != build_code::kBuilding && w.status != build_code::kHabitable)) {
            continue;
        }
        bool begun = w.real_hours > Fixed::zero();
        for (const TaskState& t : w.tasks) begun = begun || t.done > Fixed::zero();
        const Fixed loads = pile_loads_left(w);
        if (begun) {
            out.in_progress += loads;
        } else if (!next_found && loads > Fixed::zero()) {
            out.next = loads;
            next_found = true;
        }
    }
    return out;
}

Fixed ConstructionSystem::loads_beyond_pile(const Work& w) const noexcept {
    const CastroZones* cz = zones_ != nullptr ? zones_->castro(w.settlement) : nullptr;
    const Fixed pile = cz != nullptr ? cz->stone : Fixed::zero();
    const Fixed wanted = pile_loads_left(w);
    return wanted > pile ? wanted - pile : Fixed::zero();
}

ConstructionSystem::Stall ConstructionSystem::stall_reason(const World& world, const Work& w) const {
    Stall s;
    const std::int64_t today = world.days_elapsed();
    // Being built, or lived in with tasks left (a shelter standing is done).
    const bool open = w.status == kBuilding || (w.status == kHabitable && data_.works[w.type].cls != kShelter);
    if (!open || w.advanced < 0 || w.advanced >= today) return s;
    s.days = today - w.advanced;
    const auto done = [&](std::uint8_t why) {
        s.why = why;
        return s;
    };
    if (w.paused) return done(stall_code::kPaused);
    const bool planned = worked_day_ == today;  // today's plan and assignments are the last day processed
    // The pile short today for this work (P923): someone went and found no loads.
    if (planned) {
        for (const PileShort& ps : pile_short_) {
            if (ps.work != w.id) continue;
            s.material = ps.material;
            s.loads = loads_beyond_pile(w);
            return done(stall_code::kMaterial);
        }
    }
    // A «no» of the house to an order on this work since it last advanced (P1353: «la casa dijo que no»).
    for (const Event& e : world.events().between(w.advanced, today)) {
        if (e.kind != event_kind::kWorkDeclined || e.value != event_kind::work_decline::kNoHurry) continue;
        const Order* o = world.orders().find(static_cast<OrderId>(e.subject));
        if (o != nullptr && o->target == w.id) {
            s.detail = static_cast<std::uint8_t>(e.value);
            return done(stall_code::kDeclined);
        }
    }
    // No task in its months: the material of the first task it waits for, or the repair months.
    const std::int32_t month = month_of(date_from_days(world.config().start_year, today).day_of_year);
    if (available(w, month) == 0) {
        const BuildWorkDef& def = data_.works[w.type];
        const std::uint32_t mask = done_mask(w);
        for (std::size_t p = 0; p < w.tasks.size() && s.material == kNoMaterial; ++p) {
            if (((mask >> p) & 1U) != 0 || (def.requires_mask[p] & ~mask) != 0) continue;
            for (const auto& [m, amount] : data_.tasks[def.tasks[p]].materials) {
                const std::uint8_t material = m == kChosenCover ? w.cover : m;
                if (material < data_.materials.size() && !in_mask(data_.materials[material].month_mask, month)) {
                    s.material = material;
                    break;
                }
            }
        }
        return done(stall_code::kSeason);
    }
    if (agenda_ == nullptr || w.owner == kNobody) return done(stall_code::kPeople);
    // The house: who of it went to a work today, and what its adults do.
    const PersonId house = agenda_->household_of(w.owner);
    const std::span<const Person> all = world.people().all();
    const std::int32_t adult_age = agenda_->data().params.adult_age;
    std::vector<std::pair<std::uint8_t, std::uint32_t>> counts;  // (activity, slots)
    std::uint32_t slots = 0;
    bool building = false;
    for (const PersonId id : world.people().living()) {
        if (all[id - 1].home != w.settlement || agenda_->household_of(id) != house) continue;
        if (People::age_years(all[id - 1], today) < adult_age) continue;
        ++s.adults;
        s.adult = s.adults == 1 ? id : kNobody;
        for (std::size_t slot = 0; slot < agenda_code::kEvening; ++slot) {
            const SlotPlan* p = planned ? agenda_->plan(id, slot) : nullptr;
            if (p == nullptr || p->activity == agenda_code::kNone || p->activity == agenda_code::kRest) continue;
            if (p->activity == data_.build_activity) {
                building = true;  // went to a work (another, or none she could take)
                continue;
            }
            ++slots;
            auto it = std::find_if(counts.begin(), counts.end(), [&](const auto& c) { return c.first == p->activity; });
            if (it == counts.end()) {
                counts.emplace_back(p->activity, 1U);
            } else {
                ++it->second;
            }
        }
    }
    if (building) {
        // Someone of the house built today, and not on this work: on which (the first by id).
        for (const Assignment& a : today_) {
            if (a.work == w.id || agenda_->household_of(a.person) != house) continue;
            if (s.other == kNoWork || a.work < s.other) s.other = a.work;
        }
        if (s.other != kNoWork) return done(stall_code::kOtherWork);
    }
    // The most done first (ties: the lowest code), then the second.
    std::stable_sort(counts.begin(), counts.end(), [](const auto& a, const auto& b) {
        return a.second != b.second ? a.second > b.second : a.first < b.first;
    });
    if (!counts.empty()) {
        s.activity = counts[0].first;
        s.all_same = counts[0].second == slots;
    }
    if (counts.size() > 1) s.activity2 = counts[1].first;
    if (counts.empty() && building) s.activity = data_.build_activity;  // went, and found no task she could take
    return done(stall_code::kPeople);
}

Fixed ConstructionSystem::pile_taken(SettlementId settlement) const noexcept {
    for (const auto& [s, loads] : pile_today_) {
        if (s == settlement) return loads;
    }
    return Fixed::zero();
}

}  // namespace galsim
