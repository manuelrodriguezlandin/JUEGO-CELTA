#include "galsim/json.hpp"

#include <charconv>
#include <fstream>
#include <iterator>
#include <system_error>

namespace galsim::json {

// ---------------------------------------------------------------- Value

Value Value::make_bool(bool b) {
    Value v;
    v.type_ = Type::Bool;
    v.bool_ = b;
    return v;
}

Value Value::make_number(std::string lexeme) {
    Value v;
    v.type_ = Type::Number;
    v.text_ = std::move(lexeme);
    return v;
}

Value Value::make_string(std::string text) {
    Value v;
    v.type_ = Type::String;
    v.text_ = std::move(text);
    return v;
}

Value Value::make_array(std::vector<Value> items) {
    Value v;
    v.type_ = Type::Array;
    v.items_ = std::move(items);
    return v;
}

Value Value::make_object(std::vector<Member> members) {
    Value v;
    v.type_ = Type::Object;
    v.members_ = std::move(members);
    return v;
}

std::optional<bool> Value::as_bool() const noexcept {
    if (type_ != Type::Bool) {
        return std::nullopt;
    }
    return bool_;
}

std::optional<std::int64_t> Value::as_int() const noexcept {
    if (type_ != Type::Number) {
        return std::nullopt;
    }
    std::int64_t out = 0;
    const char* first = text_.data();
    const char* last = first + text_.size();
    const auto [ptr, ec] = std::from_chars(first, last, out);
    if (ec != std::errc{} || ptr != last) {
        return std::nullopt;
    }
    return out;
}

std::optional<Fixed> Value::as_fixed() const noexcept {
    if (type_ != Type::Number) {
        return std::nullopt;
    }
    return Fixed::parse(text_);
}

std::optional<std::string_view> Value::as_string() const noexcept {
    if (type_ != Type::String) {
        return std::nullopt;
    }
    return std::string_view(text_);
}

std::string_view Value::number_text() const noexcept {
    return type_ == Type::Number ? std::string_view(text_) : std::string_view();
}

std::size_t Value::size() const noexcept {
    switch (type_) {
        case Type::Array:
            return items_.size();
        case Type::Object:
            return members_.size();
        default:
            return 0;
    }
}

const Value* Value::find(std::string_view key) const noexcept {
    for (const Member& m : members_) {
        if (m.first == key) {
            return &m.second;
        }
    }
    return nullptr;
}

// ---------------------------------------------------------------- Parser

namespace {

class Parser {
public:
    explicit Parser(std::string_view text) : text_(text) {}

    ParseResult run() {
        if (text_.substr(0, 3) == "\xEF\xBB\xBF") {
            pos_ = 3;
        }
        skip_ws();
        Value root;
        if (!parse_value(root, 0)) {
            return fail_result();
        }
        skip_ws();
        if (pos_ != text_.size()) {
            set_error("unexpected text after the end of the document");
            return fail_result();
        }
        ParseResult result;
        result.value = std::move(root);
        return result;
    }

private:
    bool at_end() const noexcept { return pos_ >= text_.size(); }
    char peek() const noexcept { return at_end() ? '\0' : text_[pos_]; }

    void skip_ws() noexcept {
        while (!at_end()) {
            const char c = text_[pos_];
            if (c != ' ' && c != '\t' && c != '\n' && c != '\r') {
                break;
            }
            ++pos_;
        }
    }

    bool set_error(std::string message) {
        if (error_.message.empty()) {
            error_.message = std::move(message);
            error_.line = 1;
            error_.column = 1;
            for (std::size_t i = 0; i < pos_ && i < text_.size(); ++i) {
                if (text_[i] == '\n') {
                    ++error_.line;
                    error_.column = 1;
                } else {
                    ++error_.column;
                }
            }
        }
        return false;
    }

    ParseResult fail_result() {
        ParseResult result;
        result.error = error_;
        return result;
    }

    bool consume_literal(std::string_view word) {
        if (text_.substr(pos_, word.size()) != word) {
            return set_error("invalid literal");
        }
        pos_ += word.size();
        return true;
    }

    bool parse_value(Value& out, std::size_t depth) {
        if (depth >= kMaxDepth) {
            return set_error("nesting too deep");
        }
        switch (peek()) {
            case '{':
                return parse_object(out, depth);
            case '[':
                return parse_array(out, depth);
            case '"': {
                std::string s;
                if (!parse_string(s)) {
                    return false;
                }
                out = Value::make_string(std::move(s));
                return true;
            }
            case 't':
                if (!consume_literal("true")) return false;
                out = Value::make_bool(true);
                return true;
            case 'f':
                if (!consume_literal("false")) return false;
                out = Value::make_bool(false);
                return true;
            case 'n':
                if (!consume_literal("null")) return false;
                out = Value();
                return true;
            default:
                if (peek() == '-' || (peek() >= '0' && peek() <= '9')) {
                    return parse_number(out);
                }
                return set_error(at_end() ? "unexpected end of input" : "unexpected character");
        }
    }

    static bool is_digit(char c) noexcept { return c >= '0' && c <= '9'; }

    bool parse_number(Value& out) {
        const std::size_t start = pos_;
        if (peek() == '-') {
            ++pos_;
        }
        if (peek() == '0') {
            ++pos_;
        } else if (is_digit(peek())) {
            while (is_digit(peek())) ++pos_;
        } else {
            return set_error("invalid number");
        }
        if (peek() == '.') {
            ++pos_;
            if (!is_digit(peek())) {
                return set_error("invalid number: digits expected after '.'");
            }
            while (is_digit(peek())) ++pos_;
        }
        if (peek() == 'e' || peek() == 'E') {
            ++pos_;
            if (peek() == '+' || peek() == '-') {
                ++pos_;
            }
            if (!is_digit(peek())) {
                return set_error("invalid number: digits expected in exponent");
            }
            while (is_digit(peek())) ++pos_;
        }
        out = Value::make_number(std::string(text_.substr(start, pos_ - start)));
        return true;
    }

    static int hex_value(char c) noexcept {
        if (c >= '0' && c <= '9') return c - '0';
        if (c >= 'a' && c <= 'f') return c - 'a' + 10;
        if (c >= 'A' && c <= 'F') return c - 'A' + 10;
        return -1;
    }

    bool parse_hex4(std::uint32_t& code) {
        code = 0;
        for (int i = 0; i < 4; ++i) {
            const int h = at_end() ? -1 : hex_value(text_[pos_]);
            if (h < 0) {
                return set_error("invalid \\u escape");
            }
            code = (code << 4) | static_cast<std::uint32_t>(h);
            ++pos_;
        }
        return true;
    }

    static void append_utf8(std::string& s, std::uint32_t cp) {
        if (cp < 0x80) {
            s.push_back(static_cast<char>(cp));
        } else if (cp < 0x800) {
            s.push_back(static_cast<char>(0xC0 | (cp >> 6)));
            s.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
        } else if (cp < 0x10000) {
            s.push_back(static_cast<char>(0xE0 | (cp >> 12)));
            s.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
            s.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
        } else {
            s.push_back(static_cast<char>(0xF0 | (cp >> 18)));
            s.push_back(static_cast<char>(0x80 | ((cp >> 12) & 0x3F)));
            s.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
            s.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
        }
    }

    bool parse_string(std::string& out) {
        ++pos_;  // opening quote
        while (true) {
            if (at_end()) {
                return set_error("unterminated string");
            }
            const char c = text_[pos_];
            if (c == '"') {
                ++pos_;
                return true;
            }
            if (static_cast<unsigned char>(c) < 0x20) {
                return set_error("control character in string");
            }
            if (c != '\\') {
                out.push_back(c);
                ++pos_;
                continue;
            }
            ++pos_;
            if (at_end()) {
                return set_error("unterminated string");
            }
            const char e = text_[pos_++];
            switch (e) {
                case '"': out.push_back('"'); break;
                case '\\': out.push_back('\\'); break;
                case '/': out.push_back('/'); break;
                case 'b': out.push_back('\b'); break;
                case 'f': out.push_back('\f'); break;
                case 'n': out.push_back('\n'); break;
                case 'r': out.push_back('\r'); break;
                case 't': out.push_back('\t'); break;
                case 'u': {
                    std::uint32_t cp = 0;
                    if (!parse_hex4(cp)) return false;
                    if (cp >= 0xD800 && cp <= 0xDBFF) {
                        std::uint32_t low = 0;
                        if (text_.substr(pos_, 2) != "\\u") {
                            return set_error("unpaired surrogate in \\u escape");
                        }
                        pos_ += 2;
                        if (!parse_hex4(low)) return false;
                        if (low < 0xDC00 || low > 0xDFFF) {
                            return set_error("unpaired surrogate in \\u escape");
                        }
                        cp = 0x10000 + ((cp - 0xD800) << 10) + (low - 0xDC00);
                    } else if (cp >= 0xDC00 && cp <= 0xDFFF) {
                        return set_error("unpaired surrogate in \\u escape");
                    }
                    append_utf8(out, cp);
                    break;
                }
                default:
                    --pos_;
                    return set_error("invalid escape sequence");
            }
        }
    }

    bool parse_array(Value& out, std::size_t depth) {
        ++pos_;  // [
        std::vector<Value> items;
        skip_ws();
        if (peek() == ']') {
            ++pos_;
            out = Value::make_array(std::move(items));
            return true;
        }
        while (true) {
            skip_ws();
            Value item;
            if (!parse_value(item, depth + 1)) {
                return false;
            }
            items.push_back(std::move(item));
            skip_ws();
            if (peek() == ',') {
                ++pos_;
                skip_ws();
                if (peek() == ']') {
                    return set_error("trailing comma in array");
                }
                continue;
            }
            if (peek() == ']') {
                ++pos_;
                out = Value::make_array(std::move(items));
                return true;
            }
            return set_error("expected ',' or ']' in array");
        }
    }

    bool parse_object(Value& out, std::size_t depth) {
        ++pos_;  // {
        std::vector<Value::Member> members;
        skip_ws();
        if (peek() == '}') {
            ++pos_;
            out = Value::make_object(std::move(members));
            return true;
        }
        while (true) {
            skip_ws();
            if (peek() != '"') {
                return set_error(peek() == '}' ? "trailing comma in object" : "expected a key string");
            }
            const std::size_t key_pos = pos_;
            std::string key;
            if (!parse_string(key)) {
                return false;
            }
            for (const auto& m : members) {
                if (m.first == key) {
                    pos_ = key_pos;
                    return set_error("duplicate key \"" + key + "\"");
                }
            }
            skip_ws();
            if (peek() != ':') {
                return set_error("expected ':' after key");
            }
            ++pos_;
            skip_ws();
            Value value;
            if (!parse_value(value, depth + 1)) {
                return false;
            }
            members.emplace_back(std::move(key), std::move(value));
            skip_ws();
            if (peek() == ',') {
                ++pos_;
                continue;
            }
            if (peek() == '}') {
                ++pos_;
                out = Value::make_object(std::move(members));
                return true;
            }
            return set_error("expected ',' or '}' in object");
        }
    }

    std::string_view text_;
    std::size_t pos_ = 0;
    Error error_;
};

}  // namespace

ParseResult parse(std::string_view text) { return Parser(text).run(); }

ParseResult parse_file(const std::string& path) {
    std::ifstream file(path, std::ios::binary);
    if (!file) {
        ParseResult result;
        result.error.message = "cannot open file: " + path;
        return result;
    }
    const std::string text((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    if (file.bad()) {
        ParseResult result;
        result.error.message = "cannot read file: " + path;
        return result;
    }
    return parse(text);
}

}  // namespace galsim::json
