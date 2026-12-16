#include "galsim/people.hpp"

#include <algorithm>
#include <utility>

#include "galsim/calendar.hpp"
#include "galsim/world.hpp"  // hash_mix

namespace galsim {

bool People::valid_parents(std::int64_t birth_day, PersonId mother, PersonId father) const noexcept {
    if (mother != kNobody && mother == father) return false;
    if (mother != kNobody) {
        const Person* m = find(mother);
        if (m == nullptr || m->sex != Sex::Female || m->birth_day >= birth_day || m->death_day < birth_day) {
            return false;
        }
    }
    if (father != kNobody) {
        const Person* f = find(father);
        if (f == nullptr || f->sex != Sex::Male || f->birth_day >= birth_day) return false;
        if (f->is_dead() && f->death_day < birth_day - kMaxPosthumousDays) return false;
    }
    return true;
}

PersonId People::add(std::int64_t birth_day, Sex sex, PersonId mother, PersonId father, SettlementId home) {
    if (sex != Sex::Female && sex != Sex::Male) return kNobody;
    if (birth_day == Person::kAlive) return kNobody;
    if (people_.size() >= std::numeric_limits<PersonId>::max() - 1) return kNobody;
    if (!valid_parents(birth_day, mother, father)) return kNobody;
    Person person;
    person.id = static_cast<PersonId>(people_.size() + 1);
    person.sex = sex;
    person.birth_day = birth_day;
    person.mother = mother;
    person.father = father;
    person.home = home;
    people_.push_back(person);
    latest_birth_ = std::max(latest_birth_, birth_day);
    living_.push_back(person.id);  // New ids are the largest: order is kept.
    return person.id;
}

bool People::can_die_on(const Person& person, std::int64_t day) const noexcept {
    if (person.is_dead() || day < person.birth_day || day == Person::kAlive) return false;
    if (day >= latest_birth_) return true;  // Nobody is born after this day.
    // Children always have larger ids than their parents.
    for (std::size_t i = person.id; i < people_.size(); ++i) {
        const Person& child = people_[i];
        if (child.mother == person.id && day < child.birth_day) return false;
        if (child.father == person.id && day < child.birth_day - kMaxPosthumousDays) return false;
    }
    return true;
}

void People::mark_dead(Person& person, std::int64_t day) {
    person.death_day = day;
    const auto it = std::lower_bound(living_.begin(), living_.end(), person.id);
    living_.erase(it);
}

bool People::kill(PersonId id, std::int64_t day) {
    if (id == kNobody || id > people_.size()) return false;
    Person& person = people_[id - 1];
    if (!can_die_on(person, day)) return false;
    mark_dead(person, day);
    return true;
}

bool People::move(PersonId id, SettlementId home) {
    if (id == kNobody || id > people_.size()) return false;
    Person& person = people_[id - 1];
    if (person.is_dead()) return false;
    person.home = home;
    return true;
}

const Person* People::find(PersonId id) const noexcept {
    if (id == kNobody || id > people_.size()) return nullptr;
    return &people_[id - 1];
}

std::vector<PersonId> People::children_of(PersonId id) const {
    std::vector<PersonId> out;
    if (id == kNobody) return out;
    for (const Person& person : people_) {
        if (person.mother == id || person.father == id) out.push_back(person.id);
    }
    return out;
}

std::int64_t People::age_years(const Person& person, std::int64_t day) noexcept {
    const std::int64_t days = day - person.birth_day;
    // Floor division so that the day before birth is age -1, not 0.
    const std::int64_t q = days / kDaysPerYear;
    return (days % kDaysPerYear < 0) ? q - 1 : q;
}

std::uint64_t People::hash() const noexcept {
    std::uint64_t h = kEmptyHash;
    for (const Person& person : people_) {
        h = hash_mix(h, person.id);
        h = hash_mix(h, static_cast<std::uint64_t>(person.sex));
        h = hash_mix(h, static_cast<std::uint64_t>(person.birth_day));
        h = hash_mix(h, static_cast<std::uint64_t>(person.death_day));
        h = hash_mix(h, person.mother);
        h = hash_mix(h, person.father);
        h = hash_mix(h, person.home);
    }
    return h;
}

void People::save(Writer& out) const {
    out.u64(people_.size());
    for (const Person& person : people_) {
        out.u8(static_cast<std::uint8_t>(person.sex));
        out.i64(person.birth_day);
        out.i64(person.death_day);
        out.u32(person.mother);
        out.u32(person.father);
        out.u32(person.home);
    }
}

bool People::load(Reader& in) {
    constexpr std::size_t kRecordBytes = 1 + 8 + 8 + 4 + 4 + 4;
    const std::uint64_t count = in.u64();
    if (!in.ok() || count > in.remaining() / kRecordBytes) return false;

    People loaded;
    loaded.people_.reserve(static_cast<std::size_t>(count));
    std::vector<std::pair<PersonId, std::int64_t>> deaths;
    for (std::uint64_t i = 0; i < count; ++i) {
        const std::uint8_t sex = in.u8();
        const std::int64_t birth = in.i64();
        const std::int64_t death = in.i64();
        const PersonId mother = in.u32();
        const PersonId father = in.u32();
        const SettlementId home = in.u32();
        if (!in.ok() || sex > 1) return false;
        // Parents always have smaller ids, so they are already loaded.
        const PersonId id = loaded.add(birth, static_cast<Sex>(sex), mother, father, home);
        if (id != i + 1) return false;
        if (death != Person::kAlive) deaths.emplace_back(id, death);
    }
    // Apply deaths once every record exists (a parent may die after a child
    // with a larger id is born), then check each birth against the final death
    // dates of the parents. This is O(size()), unlike calling kill() per death.
    for (const auto& [id, day] : deaths) {
        Person& person = loaded.people_[id - 1];
        if (day < person.birth_day || day == Person::kAlive) return false;
        person.death_day = day;
    }
    loaded.living_.clear();
    for (const Person& person : loaded.people_) {
        if (!person.is_dead()) loaded.living_.push_back(person.id);
    }
    for (const Person& person : loaded.people_) {
        if (!loaded.valid_parents(person.birth_day, person.mother, person.father)) return false;
    }
    *this = std::move(loaded);
    return true;
}

}  // namespace galsim
