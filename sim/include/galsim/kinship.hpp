#pragma once

#include <array>
#include <cstdint>
#include <optional>

#include "galsim/people.hpp"

namespace galsim {

// Genealogical kinship through the recorded parents; a line ends where a parent
// is unknown (founders and people born before the simulated history).
//
// Two people are linked through their nearest common ancestor, `up_a`
// generations above the first and `up_b` above the second:
//   same person (0, 0) · parent and child (0, 1) · grandparent (0, 2)
//   siblings (1, 1) · aunt or uncle and niece or nephew (1, 2)
//   first cousins (2, 2) · great-aunt or great-uncle (1, 3) · second cousins (3, 3)
// `full` means two ancestors are shared at that link (full siblings, cousins
// through full siblings); half kin share only one.
struct Kinship {
    std::uint8_t up_a = 0;
    std::uint8_t up_b = 0;
    bool full = false;

    // One is an ancestor of the other (or both are the same person).
    bool lineal() const noexcept { return up_a == 0 || up_b == 0; }
    std::uint8_t nearer() const noexcept { return up_a < up_b ? up_a : up_b; }
    std::uint8_t farther() const noexcept { return up_a < up_b ? up_b : up_a; }

    friend bool operator==(const Kinship&, const Kinship&) = default;
};

// A person and their ancestors up to `depth` generations (clamped to
// kMaxDepth), each at the nearest generation it is reached. No heap memory, so
// it is cheap enough to build inside the pairing loop.
class Ancestry {
public:
    static constexpr int kMaxDepth = 4;
    static constexpr std::size_t kCapacity = (std::size_t{2} << kMaxDepth) - 1;  // 1 + 2 + 4 + 8 + 16

    Ancestry(const People& people, PersonId id, int depth);

    // Generation of `id` in this ancestry (0: the person), or nothing.
    std::optional<std::uint8_t> generation_of(PersonId id) const noexcept;
    std::size_t size() const noexcept { return count_; }

    struct Entry {
        PersonId id = kNobody;
        std::uint8_t generation = 0;
    };
    const Entry* begin() const noexcept { return entries_.data(); }
    const Entry* end() const noexcept { return entries_.data() + count_; }

private:
    void add(PersonId id, std::uint8_t generation) noexcept;

    std::array<Entry, kCapacity> entries_{};
    std::size_t count_ = 0;
};

// Nearest link between the two people of these ancestries, or nothing if they
// share no ancestor within the depths used. The nearest link has the fewest
// generations in total; on a tie, the most even one (first cousins before a
// great-uncle), then the one nearer to `a`, so the result does not depend on
// the order of the records.
std::optional<Kinship> kinship(const Ancestry& a, const Ancestry& b) noexcept;
std::optional<Kinship> kinship(const People& people, PersonId a, PersonId b, int depth = 3);

}  // namespace galsim
