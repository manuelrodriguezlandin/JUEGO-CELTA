#include "galsim/serialization.hpp"

namespace galsim {

namespace {
// Upper bound for a single string, to reject corrupted length prefixes early.
constexpr std::uint32_t kMaxStringBytes = 16U * 1024U * 1024U;
}  // namespace

void Writer::put(std::uint64_t v, int width) {
    for (int i = 0; i < width; ++i) {
        bytes_.push_back(static_cast<std::byte>((v >> (8 * i)) & 0xFFU));
    }
}

void Writer::str(std::string_view s) {
    u32(static_cast<std::uint32_t>(s.size()));
    for (char c : s) {
        bytes_.push_back(static_cast<std::byte>(c));
    }
}

void Writer::raw(std::span<const std::byte> data) {
    bytes_.insert(bytes_.end(), data.begin(), data.end());
}

std::uint64_t Reader::get(int width) noexcept {
    const auto w = static_cast<std::size_t>(width);
    if (!ok_ || remaining() < w) {
        ok_ = false;
        return 0;
    }
    std::uint64_t v = 0;
    for (std::size_t i = 0; i < w; ++i) {
        v |= static_cast<std::uint64_t>(std::to_integer<std::uint8_t>(data_[pos_ + i])) << (8 * i);
    }
    pos_ += w;
    return v;
}

bool Reader::boolean() noexcept {
    const std::uint8_t v = u8();
    if (v > 1) {
        ok_ = false;
        return false;
    }
    return v == 1;
}

std::string Reader::str() {
    const std::uint32_t size = u32();
    if (!ok_ || size > kMaxStringBytes || remaining() < size) {
        ok_ = false;
        return {};
    }
    std::string s;
    s.reserve(size);
    for (std::uint32_t i = 0; i < size; ++i) {
        s.push_back(static_cast<char>(std::to_integer<std::uint8_t>(data_[pos_ + i])));
    }
    pos_ += size;
    return s;
}

std::span<const std::byte> Reader::raw(std::size_t size) noexcept {
    if (!ok_ || remaining() < size) {
        ok_ = false;
        return {};
    }
    auto view = data_.subspan(pos_, size);
    pos_ += size;
    return view;
}

}  // namespace galsim
