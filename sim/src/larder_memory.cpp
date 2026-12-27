// The larder's derived memory to bytes and back (despensa v2, D2; §4.7 of
// docs/diseno/despensa-v2.md, P1184, P1212). The larder has no state of the
// game (has_state() == false): these bytes never enter the world's save nor
// its hash. The text game keeps them in its envelope, so that a loaded game
// shows and goes on byte for byte as without cutting (DV7).
//
// One list of fields serves both ways (LarderSystem::io with Out or In).
// Integers go as LEB128 varints, signed ones zigzagged; the points of the
// history as differences with the point before them (most fields do not move
// from one day to the next), so a castro of 30 at 20 years stays small (DV8).

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

#include "galsim/larder.hpp"
#include "galsim/serialization.hpp"
#include "galsim/trade.hpp"

namespace galsim {

using namespace larder_code;

namespace {

constexpr std::uint32_t kMemoryMagic = 0x4D44524CU;  // "LRDM"
constexpr std::uint32_t kMemoryVersion = 7;  // 7: what each house holds to sow (P1772); 2: the points in groups of 8 with a mask (DV8); 3: the seed's run (P1402); 4: the food's hold (P1404); 5: its run up (P1458); 6: J0 of each house (P1535)
// Bounds of what a sane memory holds (a damaged one is refused before allocating).
constexpr std::size_t kMaxCastros = 64;
constexpr std::size_t kMaxHouses = 4096;
constexpr std::size_t kMaxMembers = 4096;
constexpr std::size_t kMaxLines = 65536;
constexpr std::size_t kMaxWarnings = 65536;

std::uint64_t zig(std::int64_t v) noexcept {
    return (static_cast<std::uint64_t>(v) << 1) ^ (v < 0 ? ~std::uint64_t{0} : std::uint64_t{0});
}
std::int64_t unzig(std::uint64_t u) noexcept {
    return static_cast<std::int64_t>((u >> 1) ^ ((u & 1U) != 0 ? ~std::uint64_t{0} : std::uint64_t{0}));
}
// v - base and base + d in two's complement (no overflow with kNoLine).
std::int64_t minus(std::int64_t v, std::int64_t base) noexcept {
    return static_cast<std::int64_t>(static_cast<std::uint64_t>(v) - static_cast<std::uint64_t>(base));
}
std::int64_t plus(std::int64_t base, std::int64_t d) noexcept {
    return static_cast<std::int64_t>(static_cast<std::uint64_t>(base) + static_cast<std::uint64_t>(d));
}

class Out {
public:
    static constexpr bool kReading = false;
    explicit Out(Writer& w) : w_(w) {}
    void var(std::uint64_t v) {
        while (v >= 0x80U) {
            w_.u8(static_cast<std::uint8_t>(v | 0x80U));
            v >>= 7;
        }
        w_.u8(static_cast<std::uint8_t>(v));
    }
    void operator()(std::int64_t& v) { var(zig(v)); }
    void operator()(std::int32_t& v) { var(zig(v)); }
    void operator()(std::int8_t& v) { var(zig(v)); }
    void operator()(std::uint64_t& v) { var(v); }
    void operator()(std::uint32_t& v) { var(v); }
    void operator()(std::uint16_t& v) { var(v); }
    void operator()(std::uint8_t& v) { w_.u8(v); }
    void operator()(bool& v) { w_.u8(v ? 1 : 0); }
    void operator()(Fixed& v) { var(zig(v.raw())); }
    template <class T, std::size_t N>
    void operator()(std::array<T, N>& a) {
        for (T& x : a) (*this)(x);
    }
    void operator()(larder_rules::Lines& l) { (*this)(l.at); }
    // A field as the difference with the same field of the point before.
    // Inside a point, the differences go in groups of 8: a byte with a bit
    // for each one that is not zero, then those (most fields do not move
    // from one point to the next: DV8).
    void delta(std::int64_t& v, std::int64_t base) {
        const std::uint64_t z = zig(minus(v, base));
        if (!in_point_) {
            var(z);
            return;
        }
        group_[n_++] = z;
        if (n_ == group_.size()) flush();
    }
    void begin_point() {
        in_point_ = true;
        n_ = 0;
    }
    void end_point() {
        if (n_ > 0) flush();
        in_point_ = false;
    }
    // A count: written as is; false never (the reader checks `max`).
    bool count(std::size_t& n, std::size_t /*max*/) {
        var(n);
        return true;
    }
    bool ok() const noexcept { return true; }

private:
    void flush() {
        std::uint8_t mask = 0;
        for (std::size_t i = 0; i < n_; ++i) {
            if (group_[i] != 0) mask = static_cast<std::uint8_t>(mask | (1U << i));
        }
        w_.u8(mask);
        for (std::size_t i = 0; i < n_; ++i) {
            if (group_[i] != 0) var(group_[i]);
        }
        n_ = 0;
    }
    Writer& w_;
    bool in_point_ = false;
    std::array<std::uint64_t, 8> group_{};
    std::size_t n_ = 0;
};

class In {
public:
    static constexpr bool kReading = true;
    explicit In(Reader& r) : r_(r) {}
    std::uint64_t var() {
        std::uint64_t v = 0;
        for (int shift = 0; shift < 64; shift += 7) {
            const std::uint8_t b = r_.u8();
            if (!r_.ok()) return 0;
            v |= static_cast<std::uint64_t>(b & 0x7FU) << shift;
            if ((b & 0x80U) == 0) return v;
        }
        r_.fail();
        return 0;
    }
    void operator()(std::int64_t& v) { v = unzig(var()); }
    void operator()(std::int32_t& v) { v = static_cast<std::int32_t>(unzig(var())); }
    void operator()(std::int8_t& v) { v = static_cast<std::int8_t>(unzig(var())); }
    void operator()(std::uint64_t& v) { v = var(); }
    void operator()(std::uint32_t& v) { v = static_cast<std::uint32_t>(var()); }
    void operator()(std::uint16_t& v) { v = static_cast<std::uint16_t>(var()); }
    void operator()(std::uint8_t& v) { v = r_.u8(); }
    void operator()(bool& v) {
        const std::uint8_t b = r_.u8();
        if (b > 1) r_.fail();
        v = b == 1;
    }
    void operator()(Fixed& v) { v = Fixed::from_raw(unzig(var())); }
    template <class T, std::size_t N>
    void operator()(std::array<T, N>& a) {
        for (T& x : a) (*this)(x);
    }
    void operator()(larder_rules::Lines& l) { (*this)(l.at); }
    void delta(std::int64_t& v, std::int64_t base) {
        if (!in_point_) {
            v = plus(base, unzig(var()));
            return;
        }
        if (n_ % 8 == 0) mask_ = r_.u8();
        const bool moved = ((static_cast<unsigned>(mask_) >> (n_ % 8)) & 1U) != 0;
        ++n_;
        std::uint64_t z = 0;
        if (moved) {
            z = var();
            if (z == 0) r_.fail();  // the writer never marks a zero
        }
        v = plus(base, unzig(z));
    }
    void begin_point() {
        in_point_ = true;
        n_ = 0;
    }
    void end_point() {
        // The bits of the last group beyond its fields are never set.
        if (n_ % 8 != 0 && (static_cast<unsigned>(mask_) >> (n_ % 8)) != 0) r_.fail();
        in_point_ = false;
    }
    bool count(std::size_t& n, std::size_t max) {
        const std::uint64_t v = var();
        if (!r_.ok() || v > max) {
            r_.fail();
            n = 0;
            return false;
        }
        n = static_cast<std::size_t>(v);
        return true;
    }
    bool ok() const noexcept { return r_.ok(); }
    void fail() noexcept { r_.fail(); }

private:
    Reader& r_;
    bool in_point_ = false;
    std::uint8_t mask_ = 0;
    std::size_t n_ = 0;
};

template <class A, class T, class F>
void vec(A& a, std::vector<T>& v, std::size_t max, F&& each) {
    std::size_t n = v.size();
    if (!a.count(n, max)) return;
    if constexpr (A::kReading) v.assign(n, T{});
    for (T& x : v) {
        each(x);
        if (!a.ok()) return;
    }
}

template <class A>
void ids(A& a, std::vector<PersonId>& v) {
    vec(a, v, kMaxMembers, [&](PersonId& id) { a(id); });
}

// A small integer field of a point as a difference (through an int64).
template <class A, class T>
void d(A& a, T& v, const T& base) {
    std::int64_t x = static_cast<std::int64_t>(v);
    a.delta(x, static_cast<std::int64_t>(base));
    if constexpr (A::kReading) v = static_cast<T>(x);
}
template <class A>
void d(A& a, Fixed& v, const Fixed& base) {
    std::int64_t x = v.raw();
    a.delta(x, base.raw());
    if constexpr (A::kReading) v = Fixed::from_raw(x);
}
template <class A, class T, std::size_t N>
void d(A& a, std::array<T, N>& v, const std::array<T, N>& base) {
    for (std::size_t i = 0; i < N; ++i) d(a, v[i], base[i]);
}

template <class A>
void io_ledger(A& a, FoodLedger& l) {
    a(l.initial);
    a(l.harvested);
    a(l.milk);
    a(l.meat);
    a(l.acorns_gathered);
    a(l.seed_to_food);
    a(l.eaten);
    a(l.eaten_acorns);
    a(l.eaten_seed);
    a(l.lost_storage);
    a(l.feasts);
    a(l.seed_from_food);
    a(l.departed);
    a(l.need);
    a(l.person_days);
    a(l.hunger_deaths);
    a(l.arrived);
    a(l.wild);
}

template <class A>
void d_ledger(A& a, FoodLedger& l, const FoodLedger& b) {
    d(a, l.initial, b.initial);
    d(a, l.harvested, b.harvested);
    d(a, l.milk, b.milk);
    d(a, l.meat, b.meat);
    d(a, l.acorns_gathered, b.acorns_gathered);
    d(a, l.seed_to_food, b.seed_to_food);
    d(a, l.eaten, b.eaten);
    d(a, l.eaten_acorns, b.eaten_acorns);
    d(a, l.eaten_seed, b.eaten_seed);
    d(a, l.lost_storage, b.lost_storage);
    d(a, l.feasts, b.feasts);
    d(a, l.seed_from_food, b.seed_from_food);
    d(a, l.departed, b.departed);
    d(a, l.need, b.need);
    d(a, l.person_days, b.person_days);
    d(a, l.hunger_deaths, b.hunger_deaths);
    d(a, l.arrived, b.arrived);
    d(a, l.wild, b.wild);
}

template <class A>
void io_house(A& a, LarderHouse& h) {
    a(h.house);
    ids(a, h.members);
    a(h.need_day);
    a(h.units_x100);
    a(h.ration_pct);
    a(h.max_hunger);
    a(h.food);
    a(h.classes);
    a(h.acorns);
    a(h.reserve);
    a(h.food_just);
    a(h.food_margin);
    a(h.food_reach);  // P1535 (memory 6)
    a(h.days_to_harvest);
    a(h.sown_floor);
    a(h.sown_crops);
    a(h.expected_milk);
    a(h.expected_meat);
    a(h.area_m2);
    a(h.acorn_weeks);
    a(h.reserve_weeks);
    a(h.seed_g);
    a(h.seed_just_g);
    a(h.seed_margin_g);
    a(h.planned_ha);
    a(h.seed_window);
    a(h.seed_planned);
    a(h.seed_have_g);  // P1772 (memory 7)
    a(h.seed_covered);
    a(h.seed_held);
    a(h.food_held);
    a(h.seed_short_g);
    a(h.heads);
    a(h.herd_per_mille);
    a(h.colour);
    a(h.previous);
    a(h.food_short);
    a(h.food_spare);
    a(h.ration_short);
    a(h.lines);
    a(h.state);
    a(h.previous_state);
    a(h.arrow_kcal);
    a(h.arrow_days);
    a(h.history);
}

template <class A>
void io_view(A& a, LarderCastro& v) {
    a(v.id);
    a(v.day);
    a(v.harvest_day);
    a(v.wood_days);
    a(v.wood_just);
    a(v.wood_margin);
    a(v.wood_colour);
    a(v.stone);
    a(v.stone_just);
    a(v.stone_margin);
    a(v.stone_colour);
    a(v.stores);
    a(v.food);
    a(v.expected);
    a(v.reserve);
    a(v.need_day);
    a(v.arrow_days);
    a(v.in_kcal);
    a(v.out_kcal);
    io_ledger(a, v.week);
    a(v.runs_out);
    a(v.reaches_harvest);
    a(v.state);
    a(v.lines);
    a(v.amount);
    a(v.houses_in);
    a(v.herd_state);
    a(v.wood_lines);
    a(v.wood_state);
    a(v.stone_lines);
    a(v.stone_state);
    a(v.stone_stopped);
}

template <class A>
void io_warning(A& a, LarderWarning& w) {
    a(w.day);
    a(w.kind);
    a(w.house);
    a(w.crop);
    a(w.crops);
    a(w.rumour);
    a(w.runs_out);
}

template <class A>
void io_table(A& a, LarderTradeTable& t) {
    a(t.day);
    a(t.ref);
    for (LarderQuote& q : t.quotes) {
        a(q.good);
        a(q.known);
        a(q.ref);
        a(q.rate);
        a(q.rate_kcal);
        a(q.also);
        a(q.also_rate);
        a(q.arrow);
        a(q.arrow_known);
        a(q.why);
        a(q.holders);
        a(q.offer);
        a(q.demand);
        a(q.seed_demand);
        a(q.offer_median);
        a(q.demand_median);
    }
}

template <class A>
void io_herd(A& a, HerdView& h) {
    a(h.on);
    a(h.units_x100);
    a(h.heads);
    a(h.level);
    a(h.per_mille);
    a(h.rebuilding);
    a(h.surplus);
    a(h.above_usual);
    a(h.near_rebuild);
    a(h.near_surplus);
    a(h.norm109);
    a(h.base);
    a(h.rate);
    a(h.usual);
    a(h.next_day);
    vec(a, h.houses, kMaxHouses, [&](HerdView::House& x) {
        a(x.house);
        ids(a, x.members);
        a(x.heads);
        a(x.units_x100);
        a(x.short_of_food);
    });
}

template <class A>
void io_floor(A& a, FoodSystem::SownFloor& f) {
    a(f.kcal);
    a(f.crops);
    a(f.milk);
    a(f.meat);
    a(f.milk_day);
}

// A point: every field as a difference with the point before (the day with
// the step of its ring), in the groups of 8 of begin_point.
template <class A>
void io_point(A& a, LarderPoint& p, const LarderPoint& b, std::int64_t step) {
    a.begin_point();
    d(a, p.day, b.day + step);
    d(a, p.people, b.people);
    d(a, p.need_day, b.need_day);
    d(a, p.classes, b.classes);
    d(a, p.acorns, b.acorns);
    d(a, p.reserve, b.reserve);
    d(a, p.seed_g, b.seed_g);
    d(a, p.heads_256, b.heads_256);
    d(a, p.state, b.state);
    d(a, p.food_lines.at, b.food_lines.at);
    d(a, p.seed_just_g, b.seed_just_g);
    d(a, p.seed_covered, b.seed_covered);
    d(a, p.harvest, b.harvest);
    a.end_point();
}

template <class A>
void io_castro_point(A& a, LarderCastroPoint& p, const LarderCastroPoint& b, std::int64_t step) {
    a.begin_point();
    d(a, p.day, b.day + step);
    d(a, p.wood_days, b.wood_days);
    d(a, p.wood_state, b.wood_state);
    d(a, p.stone, b.stone);
    d(a, p.stone_just, b.stone_just);
    d(a, p.stone_margin, b.stone_margin);
    d(a, p.stone_state, b.stone_state);
    d(a, p.state, b.state);
    d(a, p.food, b.food);
    d(a, p.food_lines.at, b.food_lines.at);
    d_ledger(a, p.ledger, b.ledger);
    d(a, p.quote_ref, b.quote_ref);
    d(a, p.quoted, b.quoted);
    d(a, p.rate, b.rate);
    a.end_point();
}

// A ring as its points oldest first, each as differences with the one before.
template <class A, class T, class F>
void io_ring(A& a, LarderRing<T>& ring, std::size_t capacity, F&& point) {
    std::size_t n = ring.size();
    if (!a.count(n, capacity)) return;
    T before{};
    if constexpr (A::kReading) {
        ring.reset(capacity);
        for (std::size_t i = 0; i < n && a.ok(); ++i) {
            T p{};
            point(p, before);
            ring.push(p);
            before = p;
        }
    } else {
        for (std::size_t i = 0; i < n; ++i) {
            T p = ring[i];
            point(p, before);
            before = p;
        }
    }
}

template <std::size_t N>
bool states_ok(const std::array<std::uint8_t, N>& a) {
    return std::all_of(a.begin(), a.end(), [](std::uint8_t v) { return v <= larder_code::kSpare; });
}
template <std::size_t N>
bool colours_ok(const std::array<std::uint8_t, N>& a) {
    return std::all_of(a.begin(), a.end(), [](std::uint8_t v) { return v <= larder_code::kNoColour; });
}

}  // namespace

template <class A>
void LarderSystem::io(A& a, Memory& m) {
    a(m.house);
    ids(a, m.members);
    a(m.since);
    a(m.last);
    vec(a, m.food, kMaxLines, [&](std::int64_t& v) { a(v); });
    vec(a, m.harvest, kMaxLines, [&](std::uint8_t& v) { a(v); });
    a(m.colour);
    a(m.warned);
    a(m.out_since);
    a(m.seen);
    a(m.planned);
    a(m.planned_mask);
    a(m.planned_day);
    a(m.floor_area);
    std::uint64_t people = m.floor_people;
    a(people);
    m.floor_people = static_cast<std::size_t>(people);
    a(m.floor_harvest);
    a(m.floor_day);
    io_floor(a, m.floor);
    a(m.floor_heads);
    io_floor(a, m.floor_short);
    a(m.state);
    a(m.ration_short);
    a(m.full_run);
    a(m.seed_up_run);
    a(m.food_before);
    a(m.food_since);
    a(m.food_warned);
    a(m.food_up_run);
}

template <class A>
void LarderSystem::io(A& a, Castro& c) const {
    io_view(a, c.view);
    vec(a, c.houses, kMaxHouses, [&](LarderHouse& h) { io_house(a, h); });
    vec(a, c.memory, kMaxHouses, [&](Memory& m) { io(a, m); });
    vec(a, c.ledger, kMaxLines, [&](FoodLedger& l) { io_ledger(a, l); });
    vec(a, c.ledger_day, kMaxLines, [&](std::int64_t& v) { a(v); });
    vec(a, c.warnings, kMaxWarnings, [&](LarderWarning& w) { io_warning(a, w); });
    a(c.castro_warned);
    a(c.castro_out_since);
    a(c.wood_previous);
    a(c.stone_previous);
    a(c.state);
    a(c.wood_state);
    a(c.stone_state);
    io_herd(a, c.herd);
    a(c.herd_day);
    io_table(a, c.table);
    io_table(a, c.previous_table);
    a(c.table_harvest);
    a(c.table_grain);
    a(c.next_line);
    // Despensa v2, D2: the lines and the castro's history.
    const auto daily = static_cast<std::size_t>(data_.params.daily_days);
    const auto weekly = static_cast<std::size_t>(data_.params.weekly_weeks);
    const auto point = [&](LarderPoint& p, const LarderPoint& b) { io_point(a, p, b, 1); };
    const auto week_point = [&](LarderPoint& p, const LarderPoint& b) { io_point(a, p, b, 7); };
    vec(a, c.lines, kMaxLines, [&](LarderLine& l) {
        a(l.id);
        a(l.parent);
        a(l.house);
        ids(a, l.members);
        a(l.from);
        a(l.last);
        a(l.alive);
        io_ring(a, l.daily, daily, point);
        io_ring(a, l.weekly, weekly, week_point);
    });
    const auto castro_point = [&](LarderCastroPoint& p, const LarderCastroPoint& b) { io_castro_point(a, p, b, 1); };
    const auto castro_week = [&](LarderCastroPoint& p, const LarderCastroPoint& b) { io_castro_point(a, p, b, 7); };
    io_ring(a, c.history.daily, daily, castro_point);
    io_ring(a, c.history.weekly, weekly, castro_week);
}

std::vector<std::byte> LarderSystem::save_memory() const {
    Writer w;
    w.u32(kMemoryMagic);
    w.u32(kMemoryVersion);
    w.u64(data_.fingerprint);
    Out out(w);
    std::size_t n = castros_.size();
    out.count(n, kMaxCastros);
    for (const Castro& c : castros_) {
        Castro copy = c;  // the list of fields takes references both ways
        io(out, copy);
    }
    return w.take();
}

bool LarderSystem::load_memory(const World& world, std::span<const std::byte> bytes) {
    Reader r(bytes);
    const std::uint32_t magic = r.u32();
    const std::uint32_t version = r.u32();
    const std::uint64_t fingerprint = r.u64();
    std::vector<Castro> loaded;
    if (r.ok() && magic == kMemoryMagic && version == kMemoryVersion && fingerprint == data_.fingerprint) {
        In in(r);
        std::size_t n = 0;
        if (in.count(n, kMaxCastros)) {
            loaded.resize(n);
            for (Castro& c : loaded) {
                io(in, c);
                if (!in.ok()) break;
            }
        }
    }
    // What the larder indexes by these sizes must be whole (process and record read them).
    const auto history = static_cast<std::size_t>(data_.params.history_days);
    const auto people = static_cast<PersonId>(world.people().all().size());
    bool sane = r.ok() && r.at_end();
    for (std::size_t i = 0; sane && i < loaded.size(); ++i) {
        const Castro& c = loaded[i];
        sane = c.ledger.size() == c.ledger_day.size() && (i == 0 || loaded[i - 1].view.id < c.view.id) &&
               c.view.day <= world.days_elapsed();
        // Every person it names exists in the loaded world (the text looks them up).
        const auto person = [&](PersonId id) { return id >= 1 && id <= people; };
        const auto all = [&](const std::vector<PersonId>& v) { return std::all_of(v.begin(), v.end(), person); };
        for (const LarderHouse& h : c.houses) sane = sane && person(h.house) && all(h.members);
        for (const Memory& m : c.memory) sane = sane && person(m.house) && all(m.members);
        for (const LarderLine& l : c.lines) sane = sane && person(l.house) && all(l.members);
        for (const HerdView::House& h : c.herd.houses) sane = sane && all(h.members);
        for (const LarderWarning& w : c.warnings) sane = sane && (w.house == kNobody || person(w.house));
        for (const Memory& m : c.memory) {
            sane = sane && m.food.size() == history && m.harvest.size() == history && states_ok(m.state) && colours_ok(m.colour);
        }
        for (const LarderHouse& h : c.houses) {
            sane = sane && states_ok(h.state) && states_ok(h.previous_state) && colours_ok(h.colour) && colours_ok(h.previous);
        }
        sane = sane && states_ok(c.state) && states_ok(c.view.state) && c.wood_state <= kSpare && c.stone_state <= kSpare &&
               c.view.wood_state <= kSpare && c.view.stone_state <= kSpare && c.view.herd_state <= kSpare &&
               c.wood_previous <= kNoColour && c.stone_previous <= kNoColour && c.view.wood_colour <= kNoColour &&
               c.view.stone_colour <= kNoColour;
        for (const LarderWarning& w : c.warnings) sane = sane && w.kind >= kWarnFood && w.kind <= kWarnScarce && w.crop < food_code::kCrops;
        for (const LarderTradeTable* t : {&c.table, &c.previous_table}) {
            sane = sane && t->ref < trade_good::kGoods;
            for (const LarderQuote& q : t->quotes) {
                sane = sane && q.good < trade_good::kGoods && q.ref < trade_good::kGoods &&
                       (q.also < trade_good::kGoods || q.also == trade_good::kNone) && q.why <= kWhyHarvest;
            }
        }
        const auto points_ok = [&](const LarderRing<LarderPoint>& ring) {
            for (std::size_t j = 0; j < ring.size(); ++j) sane = sane && states_ok(ring[j].state);
        };
        for (const LarderLine& l : c.lines) {
            points_ok(l.daily);
            points_ok(l.weekly);
        }
        for (const LarderRing<LarderCastroPoint>* ring : {&c.history.daily, &c.history.weekly}) {
            for (std::size_t j = 0; j < ring->size(); ++j) {
                const LarderCastroPoint& p = (*ring)[j];
                sane = sane && states_ok(p.state) && p.wood_state <= kSpare && p.stone_state <= kSpare && p.quote_ref < trade_good::kGoods;
            }
        }
        for (std::size_t k = 0; sane && k < c.lines.size(); ++k) {
            const LarderLine& l = c.lines[k];
            sane = l.id > 0 && l.id < c.next_line && (k == 0 || c.lines[k - 1].id < l.id) && l.daily.capacity() > 0 &&
                   l.weekly.capacity() > 0;
        }
    }
    if (!sane) {
        castros_.clear();
        return false;
    }
    castros_ = std::move(loaded);
    return true;
}

}  // namespace galsim
