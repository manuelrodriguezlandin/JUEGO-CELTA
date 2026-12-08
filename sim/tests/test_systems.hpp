#pragma once

// Small systems used only by the tests to exercise the World guarantees
// (scheduling, determinism, save/load).

#include <memory>

#include "galsim/world.hpp"

namespace galsim::testing {

class RandomWalkSystem final : public System {
public:
    explicit RandomWalkSystem(const World& world) : rng_(world.stream(1)) {}
    std::string_view name() const noexcept override { return "random_walk"; }
    void on_day(World& /*world*/) override {
        ++days_seen_;
        position_ += rng_.uniform_int(-1, 1);
    }
    std::uint64_t state_hash() const noexcept override {
        return hash_mix(hash_mix(kHashSeed, static_cast<std::uint64_t>(position_)),
                        static_cast<std::uint64_t>(days_seen_));
    }
    void save(Writer& out) const override {
        write_rng(out, rng_);
        out.i64(position_);
        out.i64(days_seen_);
    }
    bool load(Reader& in) override {
        rng_ = read_rng(in);
        position_ = in.i64();
        days_seen_ = in.i64();
        return in.ok() && days_seen_ >= 0;
    }
    std::int64_t days_seen() const noexcept { return days_seen_; }

private:
    Rng rng_;
    std::int64_t position_ = 0;
    std::int64_t days_seen_ = 0;
};

inline World make_test_world(std::uint64_t seed) {
    WorldConfig config;
    config.seed = seed;
    config.start_year = from_bce(500);
    World world(config);
    world.add_system(std::make_unique<RandomWalkSystem>(world));
    return world;
}

}  // namespace galsim::testing
