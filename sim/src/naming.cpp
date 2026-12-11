#include "galsim/naming.hpp"

#include <algorithm>
#include <utility>
#include <vector>

namespace galsim {

namespace {

// Stream ids of this system: a fixed tag in the high half, the person id in the
// low half. Never renumber: it would change every name of every saved world.
constexpr std::uint64_t kNamingStreamTag = 0x4E414D45ULL << 32;  // "NAME"

constexpr std::uint16_t kNoName = 0;

}  // namespace

NamingSystem::NamingSystem(NameTable names, EpochTable epochs)
    : names_(std::move(names)), epochs_(std::move(epochs)) {}

void NamingSystem::name_newcomers(const World& world) {
    const std::span<const Person> people = world.people().all();
    if (assigned_.size() >= people.size()) return;

    // Most recent epoch containing this year that offers names (epochs overlap at
    // their edges; at_year() lists them oldest first).
    const std::vector<const Epoch*> epochs = epochs_.at_year(world.date().year);
    // Names of the living brothers and sisters, who are older and already named.
    // Parents and children may share a name (filiations such as "Camalus, son of
    // Camalus" are attested); two living siblings with one name would read as a bug.
    const auto sibling_names = [&](const Person& person) {
        std::vector<const PersonalName*> taken;
        if (person.mother == kNobody && person.father == kNobody) return taken;
        // Siblings are born after their parents: start the search there.
        PersonId first = person.id;
        if (person.mother != kNobody) first = std::min(first, person.mother);
        if (person.father != kNobody) first = std::min(first, person.father);
        for (PersonId id = first + 1; id < person.id; ++id) {
            const Person& other = people[id - 1];
            if (other.is_dead()) continue;
            if ((person.mother != kNobody && other.mother == person.mother) ||
                (person.father != kNobody && other.father == person.father)) {
                if (const PersonalName* name = name_of(id)) taken.push_back(name);
            }
        }
        return taken;
    };
    const auto pick_for = [&](const Person& person) -> std::uint16_t {
        for (auto it = epochs.rbegin(); it != epochs.rend(); ++it) {
            if (names_.candidates(person.sex, (*it)->id).empty()) continue;
            Rng rng = world.stream(kNamingStreamTag | person.id);
            const PersonalName* picked = names_.pick(person.sex, (*it)->id, rng, sibling_names(person));
            if (picked == nullptr) return kNoName;
            return static_cast<std::uint16_t>(picked - names_.all().data() + 1);
        }
        return kNoName;
    };

    assigned_.reserve(people.size());
    for (std::size_t i = assigned_.size(); i < people.size(); ++i) assigned_.push_back(pick_for(people[i]));
}

const PersonalName* NamingSystem::name_of(PersonId id) const noexcept {
    if (id == kNobody || id > assigned_.size()) return nullptr;
    const std::uint16_t index = assigned_[id - 1];
    if (index == kNoName || index > names_.all().size()) return nullptr;
    return &names_.all()[index - 1];
}

std::uint64_t NamingSystem::table_fingerprint() const noexcept {
    std::uint64_t h = kHashSeed;
    for (const PersonalName& entry : names_.all()) {
        for (const char c : entry.id) h = hash_mix(h, static_cast<unsigned char>(c));
        h = hash_mix(h, static_cast<std::uint64_t>(entry.sex));
    }
    return h;
}

std::uint64_t NamingSystem::state_hash() const noexcept {
    std::uint64_t h = hash_mix(kHashSeed, assigned_.size());
    for (const std::uint16_t index : assigned_) h = hash_mix(h, index);
    return h;
}

void NamingSystem::save(Writer& out) const {
    out.u64(table_fingerprint());
    out.u32(static_cast<std::uint32_t>(assigned_.size()));
    for (const std::uint16_t index : assigned_) out.u16(index);
}

bool NamingSystem::load(Reader& in) {
    const std::uint64_t fingerprint = in.u64();
    const std::uint32_t count = in.u32();
    if (!in.ok() || fingerprint != table_fingerprint() || count > in.remaining() / 2) return false;
    std::vector<std::uint16_t> assigned(count);
    for (std::uint16_t& index : assigned) {
        index = in.u16();
        if (index > names_.all().size()) return false;
    }
    if (!in.ok()) return false;
    assigned_ = std::move(assigned);
    return true;
}

}  // namespace galsim
