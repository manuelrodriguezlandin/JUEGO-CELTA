#pragma once

// Portable binary serialization for save games and snapshots.
//
// Values are always written little-endian, independent of the host, so a save
// made in the cloud (Linux) loads on the director's PC (Windows) and vice versa.
// Reader never throws: on malformed or truncated input it enters a failed state,
// returns zeros, and ok() becomes false. Callers check ok() once at the end.

#include <bit>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "galsim/random.hpp"

namespace galsim {

class Writer {
public:
    void u8(std::uint8_t v) { bytes_.push_back(static_cast<std::byte>(v)); }
    void u16(std::uint16_t v) { put(v, 2); }
    void u32(std::uint32_t v) { put(v, 4); }
    void u64(std::uint64_t v) { put(v, 8); }
    void i32(std::int32_t v) { u32(static_cast<std::uint32_t>(v)); }
    void i64(std::int64_t v) { u64(static_cast<std::uint64_t>(v)); }
    void f64(double v) { u64(std::bit_cast<std::uint64_t>(v)); }
    void boolean(bool v) { u8(v ? 1 : 0); }
    void str(std::string_view s);
    void raw(std::span<const std::byte> data);

    const std::vector<std::byte>& bytes() const noexcept { return bytes_; }
    std::vector<std::byte> take() noexcept { return std::move(bytes_); }

private:
    void put(std::uint64_t v, int width);
    std::vector<std::byte> bytes_;
};

class Reader {
public:
    explicit Reader(std::span<const std::byte> data) noexcept : data_(data) {}

    std::uint8_t u8() noexcept { return static_cast<std::uint8_t>(get(1)); }
    std::uint16_t u16() noexcept { return static_cast<std::uint16_t>(get(2)); }
    std::uint32_t u32() noexcept { return static_cast<std::uint32_t>(get(4)); }
    std::uint64_t u64() noexcept { return get(8); }
    std::int32_t i32() noexcept { return static_cast<std::int32_t>(u32()); }
    std::int64_t i64() noexcept { return static_cast<std::int64_t>(u64()); }
    double f64() noexcept { return std::bit_cast<double>(u64()); }
    bool boolean() noexcept;
    std::string str();
    // Returns a view into the input of `size` bytes (empty and failed if too short).
    std::span<const std::byte> raw(std::size_t size) noexcept;

    bool ok() const noexcept { return ok_; }
    bool at_end() const noexcept { return pos_ == data_.size(); }
    std::size_t remaining() const noexcept { return data_.size() - pos_; }
    void fail() noexcept { ok_ = false; }

private:
    std::uint64_t get(int width) noexcept;
    std::span<const std::byte> data_;
    std::size_t pos_ = 0;
    bool ok_ = true;
};

// Generator state helpers (the 256-bit xoshiro state, written as four u64).
inline void write_rng(Writer& w, const Rng& rng) {
    for (std::uint64_t word : rng.state()) {
        w.u64(word);
    }
}

inline Rng read_rng(Reader& r) noexcept {
    Rng::State state{};
    for (auto& word : state) {
        word = r.u64();
    }
    return Rng::from_state(state);
}

}  // namespace galsim
