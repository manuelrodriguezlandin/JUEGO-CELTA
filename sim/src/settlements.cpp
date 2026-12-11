#include "galsim/settlements.hpp"

#include <limits>
#include <utility>

#include "galsim/world.hpp"  // hash_mix

namespace galsim {

SettlementId Settlements::add(std::string_view name, std::int64_t founded_day, SettlementId parent) {
    if (name.empty() || name.size() > kMaxNameBytes) return kNoSettlement;
    if (settlements_.size() >= kMaxSettlements) return kNoSettlement;
    if (founded_day == std::numeric_limits<std::int64_t>::max()) return kNoSettlement;
    if (parent != kNoSettlement) {
        const Settlement* origin = find(parent);
        if (origin == nullptr || origin->founded_day > founded_day) return kNoSettlement;
    }
    Settlement settlement;
    settlement.id = static_cast<SettlementId>(settlements_.size() + 1);
    settlement.name = std::string(name);
    settlement.founded_day = founded_day;
    settlement.parent = parent;
    settlements_.push_back(std::move(settlement));
    return settlements_.back().id;
}

const Settlement* Settlements::find(SettlementId id) const noexcept {
    if (!contains(id)) return nullptr;
    return &settlements_[id - 1];
}

std::uint64_t Settlements::hash() const noexcept {
    std::uint64_t h = hash_mix(kHashSeed, settlements_.size());
    for (const Settlement& s : settlements_) {
        h = hash_mix(h, s.id);
        h = hash_mix(h, static_cast<std::uint64_t>(s.founded_day));
        h = hash_mix(h, s.parent);
        h = hash_mix(h, s.name.size());
        for (const char c : s.name) h = hash_mix(h, static_cast<unsigned char>(c));
    }
    return h;
}

void Settlements::save(Writer& out) const {
    out.u32(static_cast<std::uint32_t>(settlements_.size()));
    for (const Settlement& s : settlements_) {
        out.str(s.name);
        out.i64(s.founded_day);
        out.u32(s.parent);
    }
}

bool Settlements::load(Reader& in) {
    constexpr std::size_t kMinRecordBytes = 4 + 1 + 8 + 4;  // a name has at least one byte
    const std::uint32_t count = in.u32();
    if (!in.ok() || count > kMaxSettlements || count > in.remaining() / kMinRecordBytes) return false;
    Settlements loaded;
    loaded.settlements_.reserve(count);
    for (std::uint32_t i = 0; i < count; ++i) {
        const std::string name = in.str();
        const std::int64_t founded = in.i64();
        const SettlementId parent = in.u32();
        // A parent always has a smaller id, so it is already loaded.
        if (!in.ok() || loaded.add(name, founded, parent) != i + 1) return false;
    }
    *this = std::move(loaded);
    return true;
}

}  // namespace galsim
