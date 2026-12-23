// Despensa v2, D0 (docs/diseno/despensa-v2.md §7.1): «despensa exportar
// <archivo>» writes the larder of today as JSON, so that the mock-up of the
// panel (Xoán, X2) is drawn with real figures before Unreal. Exact figures of
// the core (kcal, grams, heads) next to what the player sees (the rounding of
// 37a) and the words of the text; the history the larder keeps of each house.
// Read-only: nothing of the game changes (the file is written aside).

#include <array>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <map>
#include <ostream>
#include <sstream>
#include <string>
#include <string_view>
#include <system_error>
#include <vector>

#include "galsim/calendar.hpp"
#include "galsim/food.hpp"
#include "galsim/larder.hpp"
#include "text_game.hpp"

namespace galsim::text {

namespace {

using namespace larder_code;

constexpr const char* kCropId[food_code::kCrops] = {"escanda", "cebada", "mijo", "panizo", "habas"};
constexpr const char* kClassId[food_code::kClasses] = {"escanda", "cebada", "mijo", "panizo", "habas", "carne", "leche", "monte"};
constexpr const char* kSpeciesId[food_code::kSpecies] = {"vacas", "ovejas", "cabras", "cerdos"};
constexpr const char* kGoodId[trade_good::kGoods] = {"escanda", "cebada", "mijo", "panizo", "habas", "carne",
                                                       "vaca", "oveja", "cabra", "cerdo"};

std::string quoted(std::string_view text) {
    std::string out = "\"";
    for (const char c : text) {
        switch (c) {
            case '"': out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\n': out += "\\n"; break;
            case '\t': out += "\\t"; break;
            case '\r': out += "\\r"; break;
            default:
                if (static_cast<unsigned char>(c) < 0x20) {
                    static constexpr char kHex[] = "0123456789abcdef";
                    out += "\\u00";
                    out += kHex[(static_cast<unsigned char>(c) >> 4) & 0xF];
                    out += kHex[static_cast<unsigned char>(c) & 0xF];
                } else {
                    out += c;
                }
        }
    }
    return out + "\"";
}

const char* colour_id(std::uint8_t colour) {
    switch (colour) {
        case kRed: return "rojo";
        case kAmber: return "ambar";
        case kGreen: return "verde";
        default: return "sin_color";
    }
}

// Despensa v2 (P1361): the ids of the five states (the words are the text's).
const char* state_id(std::uint8_t state) {
    static constexpr const char* kId[kStates] = {"sin_estado", "escasez", "justo_por_ahora", "suficiente", "para_un_ano_malo", "sobra"};
    return state < kStates ? kId[state] : "sin_estado";
}

const char* how_id(std::uint8_t how) {
    switch (how) {
        case kExact: return "exacto";
        case kTwoDigits: return "dos_cifras";
        case kOneDigit: return "una_cifra";
        case kRange: return "horquilla";
        default: return "casi_nada";
    }
}

// A tiny writer: objects and arrays with commas in their place.
class Json {
public:
    explicit Json(std::ostream& out) : out_(out) {}
    void open(char c) {
        comma();
        out_ << c;
        first_ = true;
    }
    void close(char c) {
        out_ << c;
        first_ = false;
    }
    void key(std::string_view k) {
        comma();
        out_ << quoted(k) << ':';
        first_ = true;
    }
    void object(std::string_view k) {
        key(k);
        open('{');
    }
    void array(std::string_view k) {
        key(k);
        open('[');
    }
    void value(std::int64_t v) {
        comma();
        out_ << v;
    }
    void value(std::string_view v) {
        comma();
        out_ << quoted(v);
    }
    void value(const char* v) { value(std::string_view(v)); }
    void value(bool v) {
        comma();
        out_ << (v ? "true" : "false");
    }
    template <typename T>
    void field(std::string_view k, const T& v) {
        key(k);
        value(v);
    }

private:
    void comma() {
        if (!first_) out_ << ',';
        first_ = false;
    }
    std::ostream& out_;
    bool first_ = true;
};

void seen_fields(Json& j, std::string_view k, const Seen& s) {
    j.object(k);
    j.field("como", how_id(s.how));
    j.field("valor", s.value);
    j.field("bajo", s.lo);
    j.field("alto", s.hi);
    j.field("color_seguro", s.known_colour);
    j.close('}');
}

void lines_field(Json& j, std::string_view k, const larder_rules::Lines& lines) {
    // C, J, M and S; -1: that raya does not exist or is never reached (kNoLine).
    j.array(k);
    for (const std::int64_t at : lines.at) j.value(at == larder_rules::kNoLine ? std::int64_t{-1} : at);
    j.close(']');
}

// D2 (§4.7): a point of a house's line in time (kcal in hundreds in the
// core, written in kcal here), for the charts of «el último mes» and «el último año».
void house_point(Json& j, const LarderPoint& p) {
    constexpr std::int64_t kK = LarderPoint::kKcal;
    j.open('{');
    j.field("dia_mundo", p.day);
    j.field("personas", static_cast<std::int64_t>(p.people));
    j.field("comida_kcal", p.food() * kK);
    j.field("necesidad_dia_kcal", p.need_day * kK);
    j.field("estado", state_id(p.state[kFood]));
    larder_rules::Lines food = p.food_lines;
    for (std::int64_t& at : food.at) at = at == larder_rules::kNoLine ? at : at * kK;
    lines_field(j, "rayas_kcal", food);
    j.object("ganado_estado");
    for (std::size_t k = 0; k < food_code::kSpecies; ++k) j.field(kSpeciesId[k], state_id(p.state[kHerdFirst + k]));
    j.close('}');
    j.field("siega", p.harvest);
    j.close('}');
}

void castro_point(Json& j, const LarderCastroPoint& p) {
    j.open('{');
    j.field("dia_mundo", p.day);
    j.field("comida_kcal", p.food);
    j.field("estado", state_id(p.state[kFood]));
    lines_field(j, "rayas_kcal", p.food_lines);
    j.field("lena_dias", p.wood_days);
    j.field("lena_estado", state_id(p.wood_state));
    j.field("monton_cargas", larder_rules::pile_loads(p.stone));
    j.field("monton_estado", state_id(p.stone_state));
    j.close('}');
}

void counts_field(Json& j, std::string_view k, const std::array<std::int32_t, kStates>& counts) {
    j.object(k);
    for (std::uint8_t st = kScarce; st < kStates; ++st) j.field(state_id(st), static_cast<std::int64_t>(counts[st]));
    j.close('}');
}

}  // namespace

void TextGame::larder_export(std::span<const std::string_view> words, std::ostream& out) const {
    if (words.size() != 1) {
        out << "Escribe «despensa exportar <archivo>» (sin espacios en el nombre): guarda la despensa de hoy en JSON.\n";
        return;
    }
    if (vida()) {
        out << "En Una vida la despensa no se exporta (solo es tu casa).\n";
        return;
    }
    const LarderCastro* c = larder_->castro(castro_);
    if (c == nullptr) {
        out << "La despensa aún no tiene nada que enseñar: avanza un día.\n";
        return;
    }
    const LarderData& d = larder_->data();
    const std::map<PersonId, std::int32_t> trust = larder_trust();
    const std::int64_t today = world_.days_elapsed();
    std::ostringstream text;
    Json j(text);
    j.open('{');
    j.field("esquema", "despensa_volcado");
    j.field("version", std::int64_t{5});  // 3: the history of D2 (lineas, historia_castro); 4: the seed as seen, a week and the slack in kg (DV1, D5); 5: holgura_visto (P1440)
    j.field("nota", "Volcado de la despensa (D0 de despensa-v2.md). Cifras exactas del núcleo (kcal, g, cabezas) y lo que ve el jugador (redondeo de 37a); las palabras, las del texto.");
    j.field("semilla", static_cast<std::int64_t>(options_.seed));
    j.field("dia_partida", static_cast<std::int64_t>(day()));
    j.field("dia_mundo", today);
    j.field("fecha", format_date_es(world_.date()));
    j.field("castro", settlement_name(castro_));
    j.field("siega_dia_mundo", c->harvest_day);
    j.field("dias_a_la_siega", c->harvest_day - today);
    j.field("siega_palabras", harvest_words(today));
    {
        // The words, exactly as the text shows them.
        j.object("texto");
        j.field("barra", larder_bar());
        j.field("tabla", larder_table_text());
        std::ostringstream commons;
        larder_commons(commons);
        j.field("lo_comun", commons.str());
        j.close('}');
    }
    // The commons (exact).
    j.object("comunes");
    j.object("lena");
    j.field("dias", c->wood_days);
    j.field("lo_justo_dias", c->wood_just);
    j.field("margen_dias", c->wood_margin);
    j.field("color", colour_id(c->wood_colour));
    j.field("estado", state_id(c->wood_state));
    lines_field(j, "rayas_dias", c->wood_lines);
    j.close('}');
    j.object("monton");
    j.field("cargas", larder_rules::pile_loads(c->stone));
    j.field("cargas_milesimas", (c->stone * Fixed::from_int(1000)).floor_int());
    j.field("lo_justo_milesimas", (c->stone_just * Fixed::from_int(1000)).floor_int());
    j.field("margen_milesimas", (c->stone_margin * Fixed::from_int(1000)).floor_int());
    j.field("color", colour_id(c->stone_colour));
    j.field("estado", state_id(c->stone_state));
    j.field("obra_parada_por_material", c->stone_stopped);
    j.close('}');
    j.field("reserva_kcal", c->reserve);
    j.field("necesidad_dia_kcal", c->need_day);
    j.close('}');
    // The castro's food (P1296).
    {
        const CastroFood cf = castro_food(*c);
        j.object("castro_comida");
        j.field("kg", cf.kg);
        j.field("bellota_kg", cf.acorn_kg);
        j.field("kg_al_dia", cf.arrow ? cf.per_day : std::int64_t{0});
        j.field("flecha", cf.arrow);
        j.field("comida_kcal", c->food);
        j.field("previsto_kcal", c->expected);
        j.field("se_acaba_dia_mundo", c->runs_out);
        j.field("llega_a_la_siega", c->reaches_harvest);
        j.field("cuenta_con", cf.counts_on);
        j.field("estado", state_id(c->state[kFood]));
        lines_field(j, "rayas_kcal", c->lines[kFood]);
        counts_field(j, "casas_por_estado", c->houses_in[kFood]);
        j.close('}');
        j.object("castro_ganado");
        j.field("estado", state_id(c->herd_state));
        for (std::size_t k = 0; k < food_code::kSpecies; ++k) {
            j.object(kSpeciesId[k]);
            j.field("estado", state_id(c->state[kHerdFirst + k]));
            j.field("por_mil_del_nivel", c->amount[kHerdFirst + k]);
            lines_field(j, "rayas_por_mil", c->lines[kHerdFirst + k]);
            counts_field(j, "casas_por_estado", c->houses_in[kHerdFirst + k]);
            j.close('}');
        }
        j.close('}');
        j.object("castro_simiente");
        for (std::size_t crop = 0; crop < food_code::kCrops; ++crop) {
            j.object(kCropId[crop]);
            j.field("estado", state_id(c->state[kSeedFirst + crop]));
            j.field("g", c->amount[kSeedFirst + crop]);
            lines_field(j, "rayas_g", c->lines[kSeedFirst + crop]);
            counts_field(j, "casas_por_estado", c->houses_in[kSeedFirst + crop]);
            j.close('}');
        }
        j.close('}');
    }
    // The houses.
    j.array("casas");
    for (const LarderHouse& house : larder_->houses(castro_)) {
        const auto it = trust.find(house.house);
        const std::int32_t t = it != trust.end() ? it->second : 50;
        const Fixed shift = larder_->range_draw(world_, house.house);
        j.open('{');
        j.field("id", static_cast<std::int64_t>(house.house));
        const LarderLine* line = larder_->line_of(castro_, house.house);
        j.field("linea", static_cast<std::int64_t>(line != nullptr ? line->id : 0));  // its line in «lineas» (D2)
        j.field("nombre", larder_house_name(house));
        j.field("personas", static_cast<std::int64_t>(house.members.size()));
        j.field("confianza", static_cast<std::int64_t>(t));
        j.field("necesidad_dia_kcal", house.need_day);
        j.field("racion_pct", static_cast<std::int64_t>(house.ration_pct));
        // Food.
        const FoodVerdict v = food_verdict(house, t, false, true);
        j.object("comida");
        j.field("kcal", house.food);
        j.field("kg", larder_->food_kg(house));
        j.field("lo_justo_kcal", house.food_just);
        j.field("margen_kcal", house.food_margin);
        j.field("lo_justo_kg", larder_->just_kg(house));
        j.field("margen_kg", larder_->margin_kg(house));
        // D5 (Xoán): what the house eats in a week and how far it is above lo justo, in the same real kilos.
        j.field("necesidad_semana_kg", larder_->real_kg(house, house.need_day * 7));
        j.field("holgura_kg", larder_->food_kg(house) - larder_->just_kg(house));  // exact: --pruebas and Xoán only
        {
            // P1440 (despensa-v2 §2.5, 4): the slack in words, with the sign of the state (empty with a range).
            const LarderSystem::SaidFood said = larder_->said_food(world_, house, t, false);
            const std::int64_t slack = larder_->food_kg(house) - larder_->just_kg(house);
            std::string seen;
            if (said.amount.how != kRange) {
                const LarderStep& step = d.steps[kRealistic];
                const std::int64_t size = larder_rules::round_digits(slack < 0 ? -slack : slack, t >= step.two_digits ? 2 : 1);
                const std::string n = (size < 10 ? "" : "unos ") + std::to_string(size) + " kg";
                if (said.state >= kEnough) seen = slack > 0 && size > 0 ? n + " por encima de lo justo" : "justo en lo justo";
                else seen = slack < 0 && size > 0 ? "faltan " + n : "justo en lo justo";
            }
            j.field("holgura_visto", seen);
        }
        j.field("color", colour_id(house.colour[kFood]));
        j.field("color_visto", colour_id(v.colour));
        j.field("celda", v.cell);
        j.field("veredicto", v.colour == kNoColour ? std::string() : food_verdict_words(v));
        j.field("estado", state_id(house.state[kFood]));
        j.field("estado_visto", state_id(v.state));
        j.field("estado_seguro", v.known);
        j.field("escasez_por_racion", house.ration_short);
        j.field("corto_plazo_kcal", house.food_short);
        j.field("sobra_kcal", house.food_spare);
        lines_field(j, "rayas_kcal", house.lines[kFood]);
        lines_field(j, "rayas_kg", food_lines_kg(house));
        seen_fields(j, "visto", larder_rules::see_amount(d, kRealistic, larder_->food_kg(house), t, shift, d.params.almost_nothing_kg));
        j.object("por_clase_kg");
        for (std::size_t k = 0; k <= food_code::kClassMeat; ++k) j.field(kClassId[k], larder_->class_kg(house, k));
        j.close('}');
        j.object("por_clase_kcal");
        for (std::size_t k = 0; k < food_code::kClasses; ++k) j.field(kClassId[k], house.classes[k]);
        j.close('}');
        j.field("bellota_kcal", house.acorns);
        j.field("bellota_kg", larder_->kg_of_acorns(house.acorns));
        j.field("reserva_kcal", house.reserve);
        j.field("lo_sembrado_por_lo_bajo_kcal", house.sown_floor);
        j.field("leche_prevista_kcal", house.expected_milk);
        j.field("carne_prevista_kcal", house.expected_meat);
        j.field("flecha_kcal", house.arrow_kcal);
        j.field("flecha_dias", static_cast<std::int64_t>(house.arrow_days));
        j.close('}');
        // Seed.
        j.array("simiente");
        for (std::size_t crop = 0; crop < food_code::kCrops; ++crop) {
            if (((static_cast<unsigned>(house.seed_planned) >> crop) & 1U) == 0) continue;
            const bool window = ((static_cast<unsigned>(house.seed_window) >> crop) & 1U) != 0;
            j.open('{');
            j.field("cultivo", kCropId[crop]);
            j.field("sembrada", !window);
            j.field("g", house.seed_g[crop]);
            j.field("lo_justo_g", house.seed_just_g[crop]);
            j.field("margen_g", house.seed_margin_g[crop]);
            j.field("falta_g", house.seed_short_g[crop]);
            j.field("sale_de_su_comida", ((static_cast<unsigned>(house.seed_covered) >> crop) & 1U) != 0);
            j.field("color", colour_id(window ? house.colour[kSeedFirst + crop] : kNoColour));
            j.field("estado", state_id(house.state[kSeedFirst + crop]));
            if (window) {
                // DV1: what the table says (the rounded kilos with the house's trust, P1370).
                const SeedSeen seen = seed_seen(house, crop, t);
                j.field("visto_kg", seen.kg);
                j.field("visto", seen.words);
                j.field("estado_visto", state_id(seen.state));
                j.field("estado_seguro", seen.known);
            }
            lines_field(j, "rayas_g", house.lines[kSeedFirst + crop]);
            j.close('}');
        }
        j.close(']');
        // Herd.
        j.array("ganado");
        for (std::size_t k = 0; k < food_code::kSpecies; ++k) {
            j.open('{');
            j.field("especie", kSpeciesId[k]);
            j.field("cabezas", house.heads[k].round_int());
            j.field("por_mil_del_nivel", house.herd_per_mille[k]);
            j.field("color", colour_id(house.colour[kHerdFirst + k]));
            j.field("estado", state_id(house.state[kHerdFirst + k]));
            lines_field(j, "rayas_por_mil", house.lines[kHerdFirst + k]);
            seen_fields(j, "visto", larder_rules::see_heads(d, kRealistic, house.heads[k].round_int(), t));
            j.close('}');
        }
        j.close(']');
        // The history the larder keeps (historia_dias days; D2 makes it longer and saved).
        j.array("historia");
        for (const LarderSystem::DailyFood& day : larder_->daily(castro_, house.house)) {
            j.open('{');
            j.field("dia_mundo", day.day);
            j.field("comida_kcal", day.food);
            j.field("comida_kg_equivalente", larder_->kg_of(day.food));
            j.field("siega", day.harvest);
            j.close('}');
        }
        j.close(']');
        j.close('}');
    }
    j.close(']');
    // D2 (§4.7): every house as a line in time (alive or ended, while it has a
    // weekly point in historia_semanas), day by day and by weeks; and the castro.
    j.array("lineas");
    for (const LarderLine& l : larder_->lines(castro_)) {
        j.open('{');
        j.field("id", static_cast<std::int64_t>(l.id));
        j.field("de_la_linea", static_cast<std::int64_t>(l.parent));
        j.field("casa", static_cast<std::int64_t>(l.house));
        j.field("desde_dia_mundo", l.from);
        j.field("ultimo_dia_mundo", l.last);
        j.field("sigue", l.alive);
        j.array("diaria");
        for (std::size_t i = 0; i < l.daily.size(); ++i) house_point(j, l.daily[i]);
        j.close(']');
        j.array("semanal");
        for (std::size_t i = 0; i < l.weekly.size(); ++i) house_point(j, l.weekly[i]);
        j.close(']');
        j.close('}');
    }
    j.close(']');
    j.object("historia_castro");
    if (const LarderCastroHistory* h = larder_->history(castro_)) {
        j.array("diaria");
        for (std::size_t i = 0; i < h->daily.size(); ++i) castro_point(j, h->daily[i]);
        j.close(']');
        j.array("semanal");
        for (std::size_t i = 0; i < h->weekly.size(); ++i) castro_point(j, h->weekly[i]);
        j.close(']');
    }
    j.close('}');
    // What is usually given (E3b).
    j.array("lo_que_se_suele_dar");
    if (const LarderTradeTable* table = larder_->trade_table(castro_)) {
        for (const LarderQuote& q : table->quotes) {
            if (q.good == trade_good::kMeat || q.good >= trade_good::kGoods) continue;
            j.open('{');
            j.field("cosa", kGoodId[q.good]);
            j.field("se_sabe", q.known);
            j.field("referencia", q.ref < trade_good::kGoods ? kGoodId[q.ref] : "");
            j.field("unidades_x1000", q.rate);
            j.field("flecha", static_cast<std::int64_t>(q.arrow));
            j.field("casas_que_la_tienen", static_cast<std::int64_t>(q.holders));
            j.close('}');
        }
    }
    j.close(']');
    j.close('}');
    text << '\n';

    const std::string path(words[0]);
    const std::string temporary = path + ".tmp";
    {
        std::ofstream file(temporary, std::ios::binary | std::ios::trunc);
        const std::string s = text.str();
        file.write(s.data(), static_cast<std::streamsize>(s.size()));
        file.flush();
        if (!file) {
            out << "No he podido escribir " << path << ".\n";
            std::error_code ignored;
            std::filesystem::remove(temporary, ignored);
            return;
        }
    }
    std::error_code ec;
    std::filesystem::rename(temporary, path, ec);
    if (ec) {
        out << "No he podido escribir " << path << ": " << ec.message() << ".\n";
        std::error_code ignored;
        std::filesystem::remove(temporary, ignored);
        return;
    }
    out << "Despensa de hoy exportada a " << path << " (" << larder_->houses(castro_).size() << " casas).\n";
}

}  // namespace galsim::text
