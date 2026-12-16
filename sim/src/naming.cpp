#include "galsim/naming.hpp"

#include "galsim/calendar.hpp"

#include <algorithm>
#include <utility>
#include <vector>

namespace galsim {

namespace {

// Stream ids of this system: a fixed tag in the high half, the person id in the
// low half. Never renumber: it would change every name of every saved world.
constexpr std::uint64_t kNamingStreamTag = 0x4E414D45ULL << 32;  // "NAME"

constexpr std::uint16_t kNoName = 0;

// Two living people of the same settlement born less than this apart do not get
// the same name when the list allows it: three girls called Albura in one year in
// a castro of thirty people reads as a bug. Older namesakes stay possible, so a
// child can still be named after a grandparent (never after the parent of its
// own sex: see family_names).
constexpr std::int64_t kCohortDays = 15 * kDaysPerYear;

}  // namespace

NamingSystem::NamingSystem(NameTable names, EpochTable epochs)
    : names_(std::move(names)), epochs_(std::move(epochs)) {}

void NamingSystem::index_person(const Person& person) {
    if (children_of_.size() < person.id) children_of_.resize(person.id);
    for (const PersonId parent : {person.mother, person.father}) {
        if (parent != kNobody && parent < person.id) children_of_[parent - 1].push_back(person.id);
    }
    const BirthKey key{person.birth_day, person.id};
    const auto before = [](const BirthKey& a, const BirthKey& b) {
        return a.birth_day != b.birth_day ? a.birth_day < b.birth_day : a.id < b.id;
    };
    // Newborns are the latest born: the insertion is almost always at the end.
    if (by_birth_.empty() || before(by_birth_.back(), key)) {
        by_birth_.push_back(key);
    } else {
        by_birth_.insert(std::upper_bound(by_birth_.begin(), by_birth_.end(), key, before), key);
    }
    ++indexed_;
}

void NamingSystem::name_newcomers(const World& world) {
    const std::span<const Person> people = world.people().all();
    if (assigned_.size() >= people.size()) return;
    // After a load the names are known but the indexes are empty: catch up.
    while (indexed_ < assigned_.size()) index_person(people[indexed_]);
    mark_.assign(names_.all().size(), 0);

    // Most recent epoch containing this year that offers names (epochs overlap at
    // their edges; at_year() lists them oldest first).
    const std::vector<const Epoch*> epochs = epochs_.at_year(world.date().year);
    const auto index_of = [&](const PersonalName* name) {
        return static_cast<std::size_t>(name - names_.all().data());
    };
    // Every indexed person has a lower id than the one being named.
    //
    // Names the person must not get while the pool has any other: those of the
    // living brothers and sisters (older and already named; two living siblings
    // with one name would read as a bug) and that of the parent of the same sex,
    // alive or dead ("Albura, daughter of Albura" reads as a typo and has no
    // documented basis as a custom; Iria, pueblos-y-onomastica.md §4.6, ADR 0030).
    const auto family_names = [&](const Person& person) {
        std::vector<const PersonalName*> taken;
        const PersonId same_sex_parent = person.sex == Sex::Female ? person.mother : person.father;
        if (same_sex_parent != kNobody && same_sex_parent < person.id) {
            if (const PersonalName* name = name_of(same_sex_parent)) taken.push_back(name);
        }
        for (const PersonId parent : {person.mother, person.father}) {
            if (parent == kNobody || parent > children_of_.size()) continue;
            for (const PersonId id : children_of_[parent - 1]) {
                if (people[id - 1].is_dead()) continue;
                if (const PersonalName* name = name_of(id)) taken.push_back(name);
            }
        }
        return taken;
    };
    // Adds to `taken` the names of the living people of the same settlement and
    // sex born within kCohortDays of the person, skipping names already marked.
    // Stops as soon as no name of the pool is left free (`free_in_pool` reaches 0):
    // the rest of the cohort cannot change the draw then.
    const auto add_cohort_names = [&](const Person& person, std::vector<const PersonalName*>& taken,
                                      const std::vector<std::uint8_t>& in_pool, std::size_t& free_in_pool) {
        if (person.home == kNoSettlement || free_in_pool == 0) return;
        const auto first = std::partition_point(by_birth_.begin(), by_birth_.end(), [&](const BirthKey& key) {
            return key.birth_day - person.birth_day <= -kCohortDays;
        });
        for (auto it = first; it != by_birth_.end() && it->birth_day - person.birth_day < kCohortDays; ++it) {
            const Person& other = people[it->id - 1];
            if (other.is_dead() || other.home != person.home || other.sex != person.sex) continue;
            const PersonalName* name = name_of(it->id);
            if (name == nullptr) continue;
            const std::size_t index = index_of(name);
            if (mark_[index] != 0) continue;
            mark_[index] = 1;
            taken.push_back(name);
            if (in_pool[index] != 0 && --free_in_pool == 0) return;
        }
    };
    const auto pick_for = [&](const Person& person) -> std::uint16_t {
        for (auto it = epochs.rbegin(); it != epochs.rend(); ++it) {
            const std::vector<const PersonalName*> pool = names_.candidates(person.sex, (*it)->id);
            if (pool.empty()) continue;
            // Family first; the cohort of the settlement only while some name is left.
            std::vector<std::uint8_t> in_pool(names_.all().size(), 0);
            for (const PersonalName* name : pool) in_pool[index_of(name)] = 1;
            const std::vector<const PersonalName*> family = family_names(person);
            std::vector<const PersonalName*> wider;
            std::size_t free_in_pool = pool.size();
            for (const PersonalName* name : family) {
                const std::size_t index = index_of(name);
                if (mark_[index] != 0) continue;
                mark_[index] = 1;
                wider.push_back(name);
                if (in_pool[index] != 0) --free_in_pool;
            }
            add_cohort_names(person, wider, in_pool, free_in_pool);
            for (const PersonalName* name : wider) mark_[index_of(name)] = 0;
            const std::vector<const PersonalName*>& avoid = free_in_pool > 0 ? wider : family;
            Rng rng = world.stream(kNamingStreamTag | person.id);
            const PersonalName* picked = names_.pick(person.sex, (*it)->id, rng, avoid);
            if (picked == nullptr) return kNoName;
            return static_cast<std::uint16_t>(index_of(picked) + 1);
        }
        return kNoName;
    };

    assigned_.reserve(people.size());
    for (std::size_t i = assigned_.size(); i < people.size(); ++i) {
        assigned_.push_back(pick_for(people[i]));
        index_person(people[i]);
    }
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
    // The derived indexes belong to the registry being replaced: rebuild them
    // from the loaded one on the next day (loading into a world that already ran
    // kept the old sibships and cohorts and changed later names).
    indexed_ = 0;
    children_of_.clear();
    by_birth_.clear();
    return true;
}

}  // namespace galsim
