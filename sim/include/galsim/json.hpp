#pragma once

// Minimal JSON reader for the game data in data/ (ADR 0006).
//
// Why our own instead of a library:
//  - numbers are kept as their original text and converted with Fixed::parse or
//    an integer parse, never through double, so data loading is bit-identical on
//    every platform (ADR 0005);
//  - object members keep file order, so iterating them is deterministic;
//  - strict input: duplicate keys, trailing commas, comments, control characters
//    in strings and nesting deeper than kMaxDepth are errors, with line/column.
//
// Read-only by design: the core never writes JSON (reports do it themselves).

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "galsim/fixed.hpp"

namespace galsim::json {

enum class Type : std::uint8_t { Null, Bool, Number, String, Array, Object };

class Value {
public:
    using Member = std::pair<std::string, Value>;

    Value() = default;
    static Value make_bool(bool b);
    static Value make_number(std::string lexeme);
    static Value make_string(std::string text);
    static Value make_array(std::vector<Value> items);
    static Value make_object(std::vector<Member> members);

    Type type() const noexcept { return type_; }
    bool is_null() const noexcept { return type_ == Type::Null; }
    bool is_bool() const noexcept { return type_ == Type::Bool; }
    bool is_number() const noexcept { return type_ == Type::Number; }
    bool is_string() const noexcept { return type_ == Type::String; }
    bool is_array() const noexcept { return type_ == Type::Array; }
    bool is_object() const noexcept { return type_ == Type::Object; }

    std::optional<bool> as_bool() const noexcept;
    // Integers only: "12" works, "12.0" and "1e3" do not.
    std::optional<std::int64_t> as_int() const noexcept;
    // Plain decimals ("0.018", "-3", "25.5"); exponents are rejected.
    std::optional<Fixed> as_fixed() const noexcept;
    std::optional<std::string_view> as_string() const noexcept;
    // Original text of a number, as written in the file.
    std::string_view number_text() const noexcept;

    // Array items (empty for non-arrays) and object members in file order.
    std::span<const Value> items() const noexcept { return items_; }
    std::span<const Member> members() const noexcept { return members_; }
    std::size_t size() const noexcept;

    // Member lookup; nullptr if this is not an object or the key is missing.
    const Value* find(std::string_view key) const noexcept;

private:
    Type type_ = Type::Null;
    bool bool_ = false;
    std::string text_;  // String contents or number lexeme.
    std::vector<Value> items_;
    std::vector<Member> members_;
};

struct Error {
    std::size_t line = 0;    // 1-based
    std::size_t column = 0;  // 1-based, in bytes
    std::string message;
};

struct ParseResult {
    std::optional<Value> value;  // Set on success.
    Error error;                 // Meaningful only on failure.
    explicit operator bool() const noexcept { return value.has_value(); }
};

inline constexpr std::size_t kMaxDepth = 64;

// Parses a complete JSON document (an optional UTF-8 BOM is accepted).
ParseResult parse(std::string_view text);

// Reads and parses a file. A missing or unreadable file is reported as an error
// at line 0.
ParseResult parse_file(const std::string& path);

}  // namespace galsim::json
