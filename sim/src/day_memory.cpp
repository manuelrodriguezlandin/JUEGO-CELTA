// What the last day processed leaves derived, to bytes and back (DU12a, ADR 0033).
//
// The food's groups of the day (FoodSystem::processed_), the construction's
// day (its tasks, the pile taken and the pile short) and the zone and site of
// each person and slot (ZonesSystem::worked_, slot_site_) are derived: they never
// enter the world's save nor its hash, and the next day rebuilds them before
// anyone reads them. But the text reads them between days (the concord in the
// header, «obras», «hoy:» of «zonas», the cover of the larder), so a game loaded at the day it was
// saved lost them. The text game keeps these bytes in its envelope (version 6)
// and gives them back after World::load; nothing here changes the game.

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <span>
#include <utility>
#include <vector>

#include "galsim/agenda.hpp"
#include "galsim/construction.hpp"
#include "galsim/food.hpp"
#include "galsim/serialization.hpp"
#include "galsim/zones.hpp"

namespace galsim {

namespace {

constexpr std::uint32_t kFoodDayMagic = 0x59414446U;   // "FDAY"
constexpr std::uint32_t kBuildDayMagic = 0x59414442U;  // "BDAY"
constexpr std::uint32_t kZoneDayMagic = 0x5941445AU;   // "ZDAY"

bool settlement_exists(const World& world, SettlementId id) {
    const auto all = world.settlements().all();
    return std::any_of(all.begin(), all.end(), [&](const Settlement& s) { return s.id == id; });
}

}  // namespace

std::vector<std::byte> FoodSystem::save_day() const {
    Writer out;
    out.u32(kFoodDayMagic);
    out.u32(static_cast<std::uint32_t>(processed_.size()));
    for (const Processed& c : processed_) {
        out.u32(c.settlement);
        out.i64(c.day);
        out.u32(static_cast<std::uint32_t>(c.groups.size()));
        for (std::size_t g = 0; g < c.groups.size(); ++g) {
            out.u32(static_cast<std::uint32_t>(c.groups[g].size()));
            for (const PersonId id : c.groups[g]) out.u32(id);
            out.i64(g < c.need.size() ? c.need[g] : 0);
            out.i64(g < c.units_x100.size() ? c.units_x100[g] : 0);
        }
    }
    return out.take();
}

bool FoodSystem::load_day(const World& world, std::span<const std::byte> bytes) {
    Reader in(bytes);
    const std::size_t people = world.people().all().size();
    const std::int64_t today = world.days_elapsed();
    std::vector<Processed> loaded;
    if (in.u32() != kFoodDayMagic) return false;
    const std::uint32_t castros = in.u32();
    if (!in.ok() || castros > world.settlements().all().size()) return false;
    for (std::uint32_t i = 0; i < castros; ++i) {
        Processed c;
        c.settlement = in.u32();
        c.day = in.i64();
        const std::uint32_t groups = in.u32();
        if (!in.ok() || !settlement_exists(world, c.settlement) || !enabled_for(c.settlement) || c.day < 0 || c.day > today ||
            groups > people) {
            return false;
        }
        for (const Processed& other : loaded) {
            if (other.settlement == c.settlement) return false;
        }
        for (std::uint32_t g = 0; g < groups; ++g) {
            const std::uint32_t members = in.u32();
            if (!in.ok() || members == 0 || members > people) return false;
            std::vector<PersonId> group(members);
            for (PersonId& id : group) {
                id = in.u32();
                if (!in.ok() || id == kNobody || id > people) return false;
            }
            c.groups.push_back(std::move(group));
            c.need.push_back(in.i64());
            c.units_x100.push_back(in.i64());
            // A house's kcal a day and units are far below 2^32: more would overflow the cover's sums.
            constexpr std::int64_t kMax = std::int64_t{1} << 32;
            if (!in.ok() || c.need.back() < 0 || c.need.back() > kMax || c.units_x100.back() < 0 || c.units_x100.back() > kMax) {
                return false;
            }
        }
        loaded.push_back(std::move(c));
    }
    if (!in.ok() || !in.at_end()) return false;
    processed_ = std::move(loaded);
    return true;
}

std::vector<std::byte> ConstructionSystem::save_day() const {
    Writer out;
    out.u32(kBuildDayMagic);
    out.i64(worked_day_);
    out.u32(static_cast<std::uint32_t>(today_.size()));
    for (const Assignment& a : today_) {
        out.u32(a.person);
        out.u8(a.slot);
        out.u32(a.work);
        out.u8(a.task);
        out.u8(a.place);
        out.i64(a.hours.raw());
        out.i64(a.effective.raw());
    }
    out.u32(static_cast<std::uint32_t>(pile_today_.size()));
    for (const auto& [settlement, loads] : pile_today_) {
        out.u32(settlement);
        out.i64(loads.raw());
    }
    out.u32(static_cast<std::uint32_t>(pile_short_.size()));
    for (const PileShort& ps : pile_short_) {
        out.u32(ps.work);
        out.u8(ps.task);
        out.u8(ps.material);
    }
    return out.take();
}

bool ConstructionSystem::load_day(const World& world, std::span<const std::byte> bytes) {
    Reader in(bytes);
    const std::size_t people = world.people().all().size();
    const auto work_task = [&](WorkId work, std::uint8_t task) {
        return work != kNoWork && work <= works_.size() && task < works_[work - 1].tasks.size();
    };
    if (in.u32() != kBuildDayMagic) return false;
    const std::int64_t day = in.i64();
    if (!in.ok() || day < -1 || day > world.days_elapsed()) return false;
    std::vector<Assignment> today;
    const std::uint32_t tasks = in.u32();
    if (!in.ok() || tasks > people * agenda_code::kSlots) return false;
    for (std::uint32_t i = 0; i < tasks; ++i) {
        Assignment a;
        a.person = in.u32();
        a.slot = in.u8();
        a.work = in.u32();
        a.task = in.u8();
        a.place = in.u8();
        a.hours = Fixed::from_raw(in.i64());
        a.effective = Fixed::from_raw(in.i64());
        const auto hours_ok = [](Fixed h) { return h >= Fixed::zero() && h <= Fixed::from_int(24); };
        if (!in.ok() || a.person == kNobody || a.person > people || a.slot >= agenda_code::kSlots || !work_task(a.work, a.task) ||
            !hours_ok(a.hours) || !hours_ok(a.effective)) {
            return false;
        }
        today.push_back(a);
    }
    std::vector<std::pair<SettlementId, Fixed>> pile_today;
    const std::uint32_t piles = in.u32();
    if (!in.ok() || piles > settlements_.size()) return false;
    for (std::uint32_t i = 0; i < piles; ++i) {
        const SettlementId settlement = in.u32();
        const Fixed loads = Fixed::from_raw(in.i64());
        if (!in.ok() || !enabled_for(settlement) || loads < Fixed::zero() || loads > Fixed::from_int(1 << 20)) return false;
        pile_today.emplace_back(settlement, loads);
    }
    std::vector<PileShort> pile_short;
    const std::uint32_t shorts = in.u32();
    if (!in.ok() || shorts > works_.size()) return false;
    for (std::uint32_t i = 0; i < shorts; ++i) {
        PileShort ps;
        ps.work = in.u32();
        ps.task = in.u8();
        ps.material = in.u8();
        if (!in.ok() || ps.work == kNoWork || ps.work > works_.size() || ps.task >= data_.tasks.size() ||
            ps.material >= data_.materials.size()) return false;
        pile_short.push_back(ps);
    }
    if (!in.ok() || !in.at_end()) return false;
    worked_day_ = day;
    today_ = std::move(today);
    pile_today_ = std::move(pile_today);
    pile_short_ = std::move(pile_short);
    return true;
}

std::vector<std::byte> ZonesSystem::save_day() const {
    Writer out;
    out.u32(kZoneDayMagic);
    out.u32(static_cast<std::uint32_t>(worked_.size()));
    for (const std::array<ZoneId, 2>& w : worked_) {
        for (const ZoneId z : w) out.u32(z);
    }
    out.u32(static_cast<std::uint32_t>(slot_site_.size()));
    for (const std::array<std::uint8_t, 2>& w : slot_site_) {
        for (const std::uint8_t site : w) out.u8(site);
    }
    return out.take();
}

bool ZonesSystem::load_day(const World& world, std::span<const std::byte> bytes) {
    Reader in(bytes);
    const std::size_t people = world.people().all().size();
    if (in.u32() != kZoneDayMagic) return false;
    const std::uint32_t worked_count = in.u32();
    if (!in.ok() || worked_count > people) return false;
    std::vector<std::array<ZoneId, 2>> worked(worked_count);
    for (std::array<ZoneId, 2>& w : worked) {
        for (ZoneId& z : w) {
            z = in.u32();
            if (!in.ok() || z > zones_.size()) return false;
        }
    }
    const std::uint32_t site_count = in.u32();
    if (!in.ok() || site_count > people) return false;
    std::vector<std::array<std::uint8_t, 2>> sites(site_count);
    for (std::array<std::uint8_t, 2>& w : sites) {
        for (std::uint8_t& site : w) {
            site = in.u8();
            if (!in.ok() || (site != 0xFF && site >= data_.sites.size())) return false;
        }
    }
    if (!in.ok() || !in.at_end()) return false;
    worked_ = std::move(worked);
    slot_site_ = std::move(sites);
    return true;
}

}  // namespace galsim
