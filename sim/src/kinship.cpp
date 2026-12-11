#include "galsim/kinship.hpp"

#include <algorithm>

namespace galsim {

Ancestry::Ancestry(const People& people, PersonId id, int depth) {
    if (people.find(id) == nullptr) return;
    depth = std::clamp(depth, 0, kMaxDepth);
    add(id, 0);
    // Breadth first: generation g only reads entries added for g - 1, so every
    // ancestor keeps the nearest generation it is reached at.
    std::size_t level_begin = 0;
    for (int generation = 1; generation <= depth; ++generation) {
        const std::size_t level_end = count_;
        for (std::size_t i = level_begin; i < level_end; ++i) {
            const Person* person = people.find(entries_[i].id);
            if (person == nullptr) continue;
            add(person->mother, static_cast<std::uint8_t>(generation));
            add(person->father, static_cast<std::uint8_t>(generation));
        }
        level_begin = level_end;
    }
}

void Ancestry::add(PersonId id, std::uint8_t generation) noexcept {
    if (id == kNobody || generation_of(id) || count_ == entries_.size()) return;
    entries_[count_++] = Entry{id, generation};
}

std::optional<std::uint8_t> Ancestry::generation_of(PersonId id) const noexcept {
    for (std::size_t i = 0; i < count_; ++i) {
        if (entries_[i].id == id) return entries_[i].generation;
    }
    return std::nullopt;
}

std::optional<Kinship> kinship(const Ancestry& a, const Ancestry& b) noexcept {
    std::optional<Kinship> best;
    int shared = 0;  // common ancestors at exactly the best link
    for (const Ancestry::Entry& entry : a) {
        const auto other = b.generation_of(entry.id);
        if (!other) continue;
        const Kinship link{entry.generation, *other, false};
        if (best && link.up_a == best->up_a && link.up_b == best->up_b) {
            ++shared;
            continue;
        }
        const int total = link.up_a + link.up_b;
        const int best_total = best ? best->up_a + best->up_b : 0;
        const bool better = !best || total < best_total ||
                            (total == best_total && (link.farther() < best->farther() ||
                                                     (link.farther() == best->farther() && link.up_a < best->up_a)));
        if (better) {
            best = link;
            shared = 1;
        }
    }
    if (best) best->full = shared >= 2;
    return best;
}

std::optional<Kinship> kinship(const People& people, PersonId a, PersonId b, int depth) {
    return kinship(Ancestry(people, a, depth), Ancestry(people, b, depth));
}

}  // namespace galsim
