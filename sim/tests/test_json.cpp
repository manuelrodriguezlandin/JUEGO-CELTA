#include <doctest.h>

// doctest prints std::string_view operands through operator<<, which MSVC only
// declares once <ostream> is complete.
#include <ostream>
#include <string>
#include <string_view>

#include "galsim/fixed.hpp"
#include "galsim/json.hpp"

using namespace galsim;

TEST_CASE("JSON parses a typical data file") {
    const auto r = json::parse(R"({
        "esquema": "epoca",
        "version": 1,
        "registros": [
            {"id": "hierro_ii", "inicio": -400, "q": 0.018, "activo": true, "nota": null}
        ]
    })");
    REQUIRE(r);
    const json::Value& root = *r.value;
    CHECK(root.is_object());
    CHECK(root.size() == 3);
    CHECK(root.find("esquema")->as_string() == "epoca");
    CHECK(root.find("version")->as_int() == 1);
    CHECK(root.find("nope") == nullptr);

    const json::Value& recs = *root.find("registros");
    REQUIRE(recs.is_array());
    REQUIRE(recs.items().size() == 1);
    const json::Value& rec = recs.items()[0];
    CHECK(rec.find("inicio")->as_int() == -400);
    CHECK(rec.find("q")->as_fixed() == Fixed::parse("0.018"));
    CHECK(rec.find("q")->number_text() == "0.018");
    CHECK(rec.find("activo")->as_bool() == true);
    CHECK(rec.find("nota")->is_null());
}

TEST_CASE("JSON keeps object members in file order") {
    const auto r = json::parse(R"({"z": 1, "a": 2, "m": 3})");
    REQUIRE(r);
    const auto members = r.value->members();
    REQUIRE(members.size() == 3);
    CHECK(members[0].first == "z");
    CHECK(members[1].first == "a");
    CHECK(members[2].first == "m");
}

TEST_CASE("JSON numbers are converted without floating point") {
    const auto r = json::parse(R"([0, -0, 12, -7, 0.1, 25.5, 1e3, 1.5E-2, 9223372036854775807, 12.0])");
    REQUIRE(r);
    const auto items = r.value->items();
    CHECK(items[0].as_int() == 0);
    CHECK(items[1].as_int() == 0);
    CHECK(items[2].as_fixed() == Fixed::from_int(12));
    CHECK(items[3].as_int() == -7);
    CHECK(items[4].as_fixed() == Fixed::parse("0.1"));
    CHECK_FALSE(items[4].as_int().has_value());
    CHECK(items[5].as_fixed() == Fixed::parse("25.5"));
    // Exponents are valid JSON but not accepted as game values.
    CHECK(items[6].is_number());
    CHECK_FALSE(items[6].as_int().has_value());
    CHECK_FALSE(items[6].as_fixed().has_value());
    CHECK(items[7].number_text() == "1.5E-2");
    CHECK(items[8].as_int() == 9223372036854775807LL);
    CHECK_FALSE(items[8].as_fixed().has_value());  // Out of Fixed range.
    CHECK_FALSE(items[9].as_int().has_value());
    CHECK(items[9].as_fixed() == Fixed::from_int(12));
}

TEST_CASE("JSON strings: escapes, unicode and UTF-8 pass-through") {
    const auto r = json::parse(R"(["a\"b\\c\/d\n\t", "\u00e1\u00F1", "\ud83d\ude00", "Ↄ Letiobri a. C."])");
    REQUIRE(r);
    const auto items = r.value->items();
    CHECK(items[0].as_string() == "a\"b\\c/d\n\t");
    CHECK(items[1].as_string() == "\xC3\xA1\xC3\xB1");      // "áñ"
    CHECK(items[2].as_string() == "\xF0\x9F\x98\x80");      // U+1F600
    CHECK(items[3].as_string() == "Ↄ Letiobri a. C.");
}

TEST_CASE("JSON accepts a UTF-8 byte order mark and surrounding whitespace") {
    const auto r = json::parse("\xEF\xBB\xBF \n {\"a\": []} \r\n");
    REQUIRE(r);
    CHECK(r.value->find("a")->is_array());
    CHECK(r.value->find("a")->size() == 0);
}

TEST_CASE("JSON rejects malformed input with line and column") {
    struct Case {
        const char* text;
        std::size_t line;
    };
    const Case cases[] = {
        {"", 1},
        {"{", 1},
        {"{\"a\": 1,}", 1},
        {"[1, 2,]", 1},
        {"{\"a\" 1}", 1},
        {"{\"a\": 1 \"b\": 2}", 1},
        {"[01]", 1},
        {"[1.]", 1},
        {"[.5]", 1},
        {"[1e]", 1},
        {"[+1]", 1},
        {"[tru]", 1},
        {"[\"abc]", 1},
        {"[\"a\\x\"]", 1},
        {"[\"\\ud800\"]", 1},
        {"[\"\\udc00\"]", 1},
        {"[\"\\u12G4\"]", 1},
        {"[\"tab\there\"]", 1},
        {"// comment\n{}", 1},
        {"{}\n{}", 2},
        {"{\n  \"a\": 1,\n  \"a\": 2\n}", 3},
    };
    for (const Case& c : cases) {
        INFO("input: " << c.text);
        const auto r = json::parse(c.text);
        CHECK_FALSE(r);
        CHECK_FALSE(r.error.message.empty());
        CHECK(r.error.line == c.line);
    }
    const auto dup = json::parse("{\n  \"a\": 1,\n  \"a\": 2\n}");
    CHECK(dup.error.column == 3);
    CHECK(dup.error.message.find("duplicate") != std::string::npos);
}

TEST_CASE("JSON limits nesting depth") {
    std::string ok(json::kMaxDepth - 1, '[');
    ok += std::string(json::kMaxDepth - 1, ']');
    CHECK(json::parse(ok));

    std::string deep(json::kMaxDepth + 1, '[');
    deep += std::string(json::kMaxDepth + 1, ']');
    const auto r = json::parse(deep);
    CHECK_FALSE(r);
    CHECK(r.error.message.find("deep") != std::string::npos);
}

TEST_CASE("JSON type-checked accessors return nothing on the wrong type") {
    const auto r = json::parse(R"({"s": "x", "n": 3, "b": false, "a": [1]})");
    REQUIRE(r);
    const json::Value& v = *r.value;
    CHECK_FALSE(v.find("s")->as_int().has_value());
    CHECK_FALSE(v.find("n")->as_string().has_value());
    CHECK_FALSE(v.find("n")->as_bool().has_value());
    CHECK(v.find("b")->as_bool() == false);
    CHECK(v.find("s")->number_text().empty());
    CHECK(v.find("a")->find("x") == nullptr);
    CHECK(v.find("s")->items().empty());
}

TEST_CASE("JSON parse_file reports missing files") {
    const auto r = json::parse_file("this/file/does/not/exist.json");
    CHECK_FALSE(r);
    CHECK(r.error.line == 0);
    CHECK(r.error.message.find("cannot open") != std::string::npos);
}
