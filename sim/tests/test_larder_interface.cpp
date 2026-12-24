// Despensa v2, D5 (despensa-v2.md §7.1; ADR 0045 «Bloque 4»): the C interface
// of the larder gives what the mock-up of Xoán paints. The script of the
// mock-up (tools/render/interfaz_kit/guion_despensa.txt) is played through the
// interface (galsim/c_game.h, as FGalSimWorker); at each «despensa exportar»
// every figure and word the mock-up reads from the dump (despensa_volcado_*.json,
// version 5) is read through the interface and must be the same.

#include <doctest.h>

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

#include "galsim/c_frontend.h"
#include "galsim/json.hpp"
#include "temp_dir.hpp"

#ifndef GALSIM_DATA_DIR
#error "GALSIM_DATA_DIR must point to the repository's data/ folder"
#endif

using namespace galsim;

namespace {

const std::filesystem::path kKit = std::filesystem::path(GALSIM_DATA_DIR) / ".." / "tools" / "render" / "interfaz_kit";

std::string larder_text(const galsim_game* game, std::uint32_t what, std::uint32_t category, std::uint32_t index) {
    const std::size_t n = galsim_game_larder_text(game, what, category, index, nullptr, 0);
    std::string out(n + 1, '\0');
    galsim_game_larder_text(game, what, category, index, out.data(), out.size());
    out.resize(n);
    return out;
}

std::string sheet(galsim_game* game, std::uint32_t kind) {
    const std::size_t n = galsim_game_sheet(game, kind, 0, nullptr, 0);
    std::string out(n + 1, '\0');
    galsim_game_sheet(game, kind, 0, out.data(), out.size());
    out.resize(n);
    return out;
}

std::int64_t num(const json::Value& v, std::string_view key) {
    const json::Value* f = v.find(key);
    REQUIRE_MESSAGE(f != nullptr, key);
    REQUIRE_MESSAGE(f->as_int().has_value(), key);
    return *f->as_int();
}

std::string str(const json::Value& v, std::string_view key) {
    const json::Value* f = v.find(key);
    REQUIRE_MESSAGE(f != nullptr, key);
    return std::string(f->as_string().value_or("?"));
}

bool flag(const json::Value& v, std::string_view key) {
    const json::Value* f = v.find(key);
    REQUIRE_MESSAGE(f != nullptr, key);
    return f->as_bool().value_or(false);
}

// The ids of the states in the dump (larder_export.cpp).
std::uint32_t state_of(const std::string& id) {
    static const std::map<std::string, std::uint32_t> kIds = {{"sin_estado", 0}, {"escasez", 1}, {"justo_por_ahora", 2},
                                                              {"suficiente", 3}, {"para_un_ano_malo", 4}, {"sobra", 5}};
    const auto it = kIds.find(id);
    REQUIRE_MESSAGE(it != kIds.end(), id);
    return it->second;
}

void check_counts(const json::Value& counts, const std::int32_t (&houses)[GALSIM_LARDER_STATES]) {
    for (const json::Value::Member& m : counts.members()) CHECK_MESSAGE(houses[state_of(m.first)] == *m.second.as_int(), m.first);
}

void check_rayas(const json::Value& rayas, const std::int64_t (&line)[4]) {
    REQUIRE(rayas.size() == 4);
    for (std::size_t i = 0; i < 4; ++i) CHECK(line[i] == *rayas.items()[i].as_int());
}

// Every key the mock-up's dump has (objects by key, arrays by their items' keys).
void key_paths(const json::Value& v, const std::string& at, std::set<std::string>& out) {
    if (v.is_object()) {
        for (const json::Value::Member& m : v.members()) {
            out.insert(at + "/" + m.first);
            key_paths(m.second, at + "/" + m.first, out);
        }
    } else if (v.is_array()) {
        for (const json::Value& item : v.items()) key_paths(item, at + "[]", out);
    }
}

struct Seen {
    std::uint32_t exports = 0;
    std::uint32_t houses = 0;
    std::uint32_t points = 0;
    std::uint32_t same_as_kit = 0;
};

void check_export(galsim_game* game, const json::Value& doc, Seen& seen) {
    const std::int64_t today = num(doc, "dia_mundo");
    REQUIRE(galsim_world_days_elapsed(galsim_game_world(game)) == today);
    // The words of the text: the table, the commons and the bar.
    {
        const std::string table = str(*doc.find("texto"), "tabla");
        CHECK(sheet(game, GALSIM_PANEL_LARDER) + "\n" == table);
        CHECK(sheet(game, GALSIM_PANEL_COMMONS) + "\n" == str(*doc.find("texto"), "lo_comun"));
    }
    // The houses: chart B (food, seed, herd), their names and their words.
    std::vector<galsim_larder_bar> food(64), seed(64), herd(64);
    const std::uint32_t houses = galsim_game_larder_bars(game, GALSIM_LARDER_FOOD, food.data(), 64);
    REQUIRE(houses == doc.find("casas")->size());
    REQUIRE(galsim_game_larder_bars(game, GALSIM_LARDER_SEED, seed.data(), 64) == houses);
    REQUIRE(galsim_game_larder_bars(game, GALSIM_LARDER_HERD, herd.data(), 64) == houses);
    for (const json::Value& c : doc.find("casas")->items()) {
        const auto id = static_cast<std::uint32_t>(num(c, "id"));
        std::size_t f = houses;
        for (std::size_t i = 0; i < houses; ++i) f = food[i].house == id ? i : f;
        REQUIRE_MESSAGE(f < houses, id);
        const galsim_larder_bar& b = food[f];
        const json::Value& cm = *c.find("comida");
        ++seen.houses;
        CHECK(larder_text(game, GALSIM_LARDER_TEXT_HOUSE, 0, id) == str(c, "nombre"));
        CHECK(larder_text(game, GALSIM_LARDER_TEXT_BAR_NAME, GALSIM_LARDER_FOOD, static_cast<std::uint32_t>(f)) ==
              str(c, "nombre") + " (" + std::to_string(num(c, "personas")) + ")");
        CHECK(b.members == static_cast<std::uint32_t>(num(c, "personas")));
        CHECK(b.amount == num(cm, "kg"));
        CHECK(b.just == num(cm, "lo_justo_kg"));
        CHECK(b.margin == num(cm, "margen_kg"));
        CHECK(b.just == *cm.find("rayas_kg")->items()[1].as_int());   // the marks of the mock-up
        CHECK(b.margin == *cm.find("rayas_kg")->items()[2].as_int());
        CHECK(b.slack == num(cm, "holgura_kg"));
        CHECK(b.state == state_of(str(cm, "estado_visto")));
        CHECK(((b.flags & GALSIM_LARDER_BAR_KNOWN) != 0) == flag(cm, "estado_seguro"));
        CHECK(larder_text(game, GALSIM_LARDER_TEXT_BAR_CELL, GALSIM_LARDER_FOOD, static_cast<std::uint32_t>(f)) == str(cm, "celda"));
        CHECK(larder_text(game, GALSIM_LARDER_TEXT_BAR_SLACK, GALSIM_LARDER_FOOD, static_cast<std::uint32_t>(f)) == str(cm, "holgura_visto"));
        {
            static constexpr const char* kClass[6] = {"escanda", "cebada", "mijo", "panizo", "habas", "carne"};
            for (std::size_t k = 0; k < 6; ++k) CHECK(b.part[k] == num(*cm.find("por_clase_kg"), kClass[k]));
        }
        // Seed and herd: the same order of houses as the table (the dump's).
        std::size_t s = houses;
        for (std::size_t i = 0; i < houses; ++i) s = seed[i].house == id ? i : s;
        REQUIRE(s < houses);
        static constexpr const char* kCrops[5] = {"escanda", "cebada", "mijo", "panizo", "habas"};
        for (const json::Value& sd : c.find("simiente")->items()) {
            std::size_t crop = 5;
            for (std::size_t k = 0; k < 5; ++k) crop = str(sd, "cultivo") == kCrops[k] ? k : crop;
            REQUIRE(crop < 5);
            CHECK(((seed[s].part_flags[crop] & GALSIM_LARDER_PART_SOWN) != 0) == flag(sd, "sembrada"));
            if (flag(sd, "sembrada")) continue;
            CHECK(static_cast<std::uint32_t>(seed[s].part_state[crop]) == state_of(str(sd, "estado_visto")));
            if ((seed[s].part_flags[crop] & GALSIM_LARDER_PART_KNOWN) != 0) CHECK(seed[s].part[crop] == num(sd, "visto_kg"));
        }
        std::size_t h = houses;
        for (std::size_t i = 0; i < houses; ++i) h = herd[i].house == id ? i : h;
        REQUIRE(h < houses);
        std::size_t k = 0;
        for (const json::Value& g : c.find("ganado")->items()) {
            const json::Value& v = *g.find("visto");
            CHECK(static_cast<std::uint32_t>(herd[h].part_state[k]) == state_of(str(g, "estado")));
            if (num(g, "cabezas") > 0 && str(v, "como") != "horquilla") CHECK(herd[h].part[k] == num(v, "valor"));
            if (str(v, "como") == "horquilla") CHECK((herd[h].part[k] == num(v, "bajo") && herd[h].part_hi[k] == num(v, "alto")));
            ++k;
        }
    }
    // The castro: the things exact (the cards' five-step bars of the mock-up) and the food card.
    {
        galsim_larder_thing t{};
        REQUIRE(galsim_game_larder_thing(game, 0, &t) == 1);
        const json::Value& cc = *doc.find("castro_comida");
        CHECK(t.state == state_of(str(cc, "estado")));
        check_rayas(*cc.find("rayas_kcal"), t.line);
        check_counts(*cc.find("casas_por_estado"), t.houses);
        galsim_larder_card card{};
        REQUIRE(galsim_game_larder_card(game, GALSIM_LARDER_FOOD, &card) == 1);
        CHECK(card.state == t.state);
        CHECK(card.runs_out == (flag(cc, "llega_a_la_siega") ? -1 : num(cc, "se_acaba_dia_mundo")));
        static constexpr const char* kCrops[5] = {"escanda", "cebada", "mijo", "panizo", "habas"};
        for (std::uint32_t crop = 0; crop < 5; ++crop) {
            const json::Value& v = *doc.find("castro_simiente")->find(kCrops[crop]);
            REQUIRE(galsim_game_larder_thing(game, 1 + crop, &t) == 1);
            CHECK(t.state == state_of(str(v, "estado")));
            CHECK(t.amount == num(v, "g"));
            check_rayas(*v.find("rayas_g"), t.line);
            check_counts(*v.find("casas_por_estado"), t.houses);
        }
        static constexpr const char* kSpecies[4] = {"vacas", "ovejas", "cabras", "cerdos"};
        for (std::uint32_t k = 0; k < 4; ++k) {
            const json::Value& v = *doc.find("castro_ganado")->find(kSpecies[k]);
            REQUIRE(galsim_game_larder_thing(game, 6 + k, &t) == 1);
            CHECK(t.state == state_of(str(v, "estado")));
            CHECK(t.amount == num(v, "por_mil_del_nivel"));
            check_rayas(*v.find("rayas_por_mil"), t.line);
            check_counts(*v.find("casas_por_estado"), t.houses);
        }
        REQUIRE(galsim_game_larder_card(game, GALSIM_LARDER_HERD, &card) == 1);
        CHECK(card.state == state_of(str(*doc.find("castro_ganado"), "estado")));
    }
    // The commons: the woodpile and the pile, the reserve.
    {
        const json::Value& lena = *doc.find("comunes")->find("lena");
        galsim_larder_item item{};
        REQUIRE(galsim_game_larder_items(game, GALSIM_LARDER_WOOD, &item, 1) == 1);
        CHECK(item.amount == num(lena, "dias"));
        CHECK(item.state == state_of(str(lena, "estado")));
        check_rayas(*lena.find("rayas_dias"), item.line);
        const json::Value& monton = *doc.find("comunes")->find("monton");
        REQUIRE(galsim_game_larder_items(game, GALSIM_LARDER_WORKS, &item, 1) == 1);
        CHECK(item.amount == num(monton, "cargas"));
        CHECK(item.exact == num(monton, "cargas_milesimas"));
        CHECK(item.state == state_of(str(monton, "estado")));
        CHECK(((item.flags & GALSIM_LARDER_ITEM_STOPPED) != 0) == flag(monton, "obra_parada_por_material"));
        std::vector<galsim_larder_item> food_items(32);
        const std::uint32_t n = galsim_game_larder_items(game, GALSIM_LARDER_FOOD, food_items.data(), 32);
        std::int64_t reserve = 0;
        for (std::uint32_t i = 0; i < n; ++i) reserve = food_items[i].item == GALSIM_LARDER_ITEM_RESERVE ? food_items[i].exact : reserve;
        CHECK(reserve == num(*doc.find("comunes"), "reserva_kcal"));
    }
    // Chart A: the castro's history day by day and by weeks.
    for (const auto& [kind, resolution] : {std::pair{"diaria", GALSIM_LARDER_DAILY}, std::pair{"semanal", GALSIM_LARDER_WEEKLY}}) {
        std::vector<galsim_larder_point> points(512);
        const std::uint32_t n = galsim_game_larder_series(game, 0, resolution, GALSIM_LARDER_UNIT_KG, points.data(), 512);
        REQUIRE(n <= 512);
        REQUIRE(n > 0);
        CHECK(points[n - 1].day == today);
        std::map<std::int64_t, const galsim_larder_point*> by_day;
        for (std::uint32_t i = 0; i < n; ++i) by_day[points[i].day] = &points[i];
        for (const json::Value& w : doc.find("historia_castro")->find(kind)->items()) {
            const auto it = by_day.find(num(w, "dia_mundo"));
            REQUIRE_MESSAGE(it != by_day.end(), num(w, "dia_mundo"));
            const galsim_larder_point& p = *it->second;
            ++seen.points;
            CHECK(p.kcal == num(w, "comida_kcal"));
            check_rayas(*w.find("rayas_kcal"), p.line_kcal);
            CHECK(static_cast<std::uint32_t>(p.state) == state_of(str(w, "estado")));
            CHECK(p.wood_days == num(w, "lena_dias"));
            CHECK(static_cast<std::uint32_t>(p.wood_state) == state_of(str(w, "lena_estado")));
            CHECK(p.stone_loads == num(w, "monton_cargas"));
            CHECK(static_cast<std::uint32_t>(p.stone_state) == state_of(str(w, "monton_estado")));
        }
    }
    // Chart A of each house (its line) and chart D (the houses in each state on each point).
    std::map<std::int64_t, std::map<std::uint32_t, std::int32_t>> states;  // day -> state -> houses (the dump's lines)
    for (const json::Value& l : doc.find("lineas")->items()) {
        for (const json::Value& w : l.find("semanal")->items()) ++states[num(w, "dia_mundo")][state_of(str(w, "estado"))];
        if (!flag(l, "sigue")) continue;
        const auto house = static_cast<std::uint32_t>(num(l, "casa"));
        for (const auto& [kind, resolution] : {std::pair{"diaria", GALSIM_LARDER_DAILY}, std::pair{"semanal", GALSIM_LARDER_WEEKLY}}) {
            std::vector<galsim_larder_point> points(512);
            const std::uint32_t n = galsim_game_larder_series(game, house, resolution, GALSIM_LARDER_UNIT_KG, points.data(), 512);
            REQUIRE(n <= 512);
            std::map<std::int64_t, const galsim_larder_point*> by_day;
            for (std::uint32_t i = 0; i < n; ++i) by_day[points[i].day] = &points[i];
            for (const json::Value& w : l.find(kind)->items()) {
                const auto it = by_day.find(num(w, "dia_mundo"));
                REQUIRE_MESSAGE(it != by_day.end(), num(w, "dia_mundo"));
                const galsim_larder_point& p = *it->second;
                ++seen.points;
                CHECK(p.kcal == num(w, "comida_kcal"));
                check_rayas(*w.find("rayas_kcal"), p.line_kcal);
                CHECK(p.need_kcal == num(w, "necesidad_dia_kcal"));
                CHECK(p.people == num(w, "personas"));
                CHECK(((p.flags & GALSIM_LARDER_POINT_HARVEST) != 0) == flag(w, "siega"));
                // Today's word is the one every screen says (DV1); before, the core's.
                if (p.day < today) CHECK(static_cast<std::uint32_t>(p.state) == state_of(str(w, "estado")));
            }
        }
    }
    {
        std::vector<galsim_larder_count> counts(512);
        const std::uint32_t n = galsim_game_larder_counts(game, GALSIM_LARDER_FOOD, GALSIM_LARDER_WEEKLY, counts.data(), 512);
        REQUIRE(n <= 512);
        REQUIRE(n > 0);
        for (std::uint32_t i = 0; i + 1 < n; ++i) {
            const auto it = states.find(counts[i].day);
            REQUIRE(it != states.end());
            for (std::uint32_t st = 0; st < GALSIM_LARDER_STATES; ++st) {
                const auto at = it->second.find(st);
                CHECK(counts[i].houses[st] == (at != it->second.end() ? at->second : 0));
            }
        }
        // Who pulls the total, over the month: lines of the dump, from one of their weekly points.
        std::vector<galsim_larder_pull> pulls(64);
        const std::uint32_t p = galsim_game_larder_pulls(game, GALSIM_LARDER_FOOD, 30, pulls.data(), 64);
        for (std::uint32_t i = 0; i < p && i < 64; ++i) {
            bool found = false;
            for (const json::Value& l : doc.find("lineas")->items()) {
                if (static_cast<std::uint32_t>(num(l, "id")) != pulls[i].line) continue;
                for (const json::Value& w : l.find("semanal")->items()) found = found || num(w, "dia_mundo") == pulls[i].from_day;
            }
            CHECK(found);
            CHECK(pulls[i].from_day >= today - 30);
        }
    }
    ++seen.exports;
}

}  // namespace

TEST_CASE("Despensa v2 D5: what the mock-up paints (despensa_volcado_*.json, version 5) is what the C interface gives") {
    char error[512] = {0};
    galsim_game* game = galsim_fe_start_game(42u, GALSIM_DATA_DIR, error, sizeof error);
    REQUIRE_MESSAGE(game != nullptr, error);
    std::ifstream script(kKit / "guion_despensa.txt");
    REQUIRE(script.good());
    const std::filesystem::path dir = test::unique_temp_dir("galsim_larder_d5");
    Seen seen;
    std::string line;
    while (std::getline(script, line)) {
        while (!line.empty() && (line.back() == '\r' || line.back() == '\n')) line.pop_back();
        if (line.empty() || line[0] == '#') continue;
        const std::string exporting = "despensa exportar ";
        if (line.rfind(exporting, 0) != 0) {
            REQUIRE(galsim_game_execute(game, line.c_str()) == 1);
            continue;
        }
        const std::string name = line.substr(exporting.size());
        const std::filesystem::path fresh = dir / name;
        REQUIRE(galsim_game_execute(game, (exporting + fresh.string()).c_str()) == 1);
        const json::ParseResult parsed = json::parse_file(fresh.string());
        REQUIRE_MESSAGE(parsed.value.has_value(), parsed.error.message);
        CHECK(*parsed.value->find("version")->as_int() == 5);
        check_export(game, *parsed.value, seen);
        // The mock-up's own dump: version 5, and every field it may read is in the export compared above.
        const json::ParseResult kit = json::parse_file((kKit / name).string());
        REQUIRE_MESSAGE(kit.value.has_value(), name);
        CHECK(*kit.value->find("version")->as_int() == 5);
        std::set<std::string> fresh_keys;
        std::set<std::string> kit_keys;
        key_paths(*parsed.value, "", fresh_keys);
        key_paths(*kit.value, "", kit_keys);
        for (const std::string& k : kit_keys) CHECK_MESSAGE(fresh_keys.count(k) == 1, k);
        // Byte for byte with the core of today: if not, the mock-up shows an older game (regenerate it with the script).
        std::ifstream a(fresh, std::ios::binary);
        std::ifstream b(kKit / name, std::ios::binary);
        std::stringstream sa;
        std::stringstream sb;
        sa << a.rdbuf();
        sb << b.rdbuf();
        std::string kit_text = sb.str();
        std::string out;
        for (const char c : kit_text) {
            if (c != '\r') out += c;
        }
        if (sa.str() == out) ++seen.same_as_kit;
        else MESSAGE("el volcado de la maqueta " << name << " ya no es el de hoy: rehazlo con guion_despensa.txt");
    }
    CHECK(seen.exports == 4);
    CHECK(seen.houses > 20);
    CHECK(seen.points > 500);
    MESSAGE("D5: " << seen.exports << " volcados, " << seen.houses << " casas, " << seen.points << " puntos; " << seen.same_as_kit
                   << " iguales byte a byte a los de la maqueta");
    galsim_game_destroy(game);
    std::error_code ignored;
    std::filesystem::remove_all(dir, ignored);
}
