// The larder in sight in the text prototype (E1 of the economy; design
// economia.md §15.6, P910-P913; ADR 0076): «despensa», «despensa <casa>»,
// «despensa castro», the bar of the report and the warnings of the parte.
// Everything reads LarderSystem (exact figures) and rounds what the player
// knows of each house with larder_rules and the house's trust (37a).

#include <algorithm>
#include <array>
#include <cstdint>
#include <map>
#include <optional>
#include <ostream>
#include <sstream>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "galsim/assembly.hpp"
#include "galsim/calendar.hpp"
#include "galsim/food.hpp"
#include "galsim/larder.hpp"
#include "galsim/life.hpp"
#include "text_game.hpp"

namespace galsim::text {

namespace {

using namespace larder_code;

constexpr std::size_t kStep = kRealistic;  // the text has no difficulty yet (P908)
constexpr const char* kCrop[food_code::kCrops] = {"escanda", "cebada", "mijo", "panizo", "habas"};
constexpr const char* kMonths[12] = {"enero", "febrero", "marzo", "abril", "mayo", "junio",
                                     "julio", "agosto", "septiembre", "octubre", "noviembre", "diciembre"};
constexpr const char* kMany[food_code::kSpecies] = {"vacas", "ovejas", "cabras", "cerdos"};
constexpr const char* kOne[food_code::kSpecies] = {"vaca", "oveja", "cabra", "cerdo"};

std::string lower(std::string_view text) {
    std::string out(text);
    for (char& c : out) {
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
    }
    return out;
}

// Upper case of the Spanish letters (titles).
std::string upper(std::string_view text) {
    std::string out;
    for (std::size_t i = 0; i < text.size(); ++i) {
        const char c = text[i];
        if (c >= 'a' && c <= 'z') {
            out += static_cast<char>(c - 'a' + 'A');
        } else if (static_cast<unsigned char>(c) == 0xC3 && i + 1 < text.size() &&
                   static_cast<unsigned char>(text[i + 1]) >= 0xA0 && static_cast<unsigned char>(text[i + 1]) <= 0xBF) {
            out += c;
            out += static_cast<char>(static_cast<unsigned char>(text[i + 1]) - 0x20);
            ++i;
        } else {
            out += c;
        }
    }
    return out;
}

std::string pad(std::string text, std::size_t width) {
    // Width in characters (the accented letters take two bytes).
    std::size_t chars = 0;
    for (const char c : text) chars += (static_cast<unsigned char>(c) & 0xC0U) != 0x80U ? 1 : 0;
    while (chars < width) {
        text += ' ';
        ++chars;
    }
    return text;
}

std::string colour_word(std::uint8_t colour, bool known = true) {
    switch (colour) {
        case kRed: return "ROJO";
        case kAmber: return known ? "ámbar" : "ámbar?";
        case kGreen: return "verde";
        default: return "";
    }
}

// Despensa v2 (P1361, Iria §12): the word of a state, upper case in the text
// (Unreal puts the colour); «¿…?» when what the house tells spans two states.
std::string state_word(std::uint8_t state, bool known = true) {
    static constexpr const char* kWord[kStates] = {"", "ESCASEZ", "JUSTO POR AHORA", "SUFICIENTE", "PARA UN AÑO MALO", "SOBRA"};
    if (state == kNoState || state >= kStates) return "";
    return known ? std::string(kWord[state]) : "¿" + std::string(kWord[state]) + "?";
}

std::string state_lower(std::uint8_t state) {
    static constexpr const char* kWord[kStates] = {"", "escasez", "justo por ahora", "suficiente", "para un año malo", "sobra"};
    return state < kStates ? kWord[state] : "";
}

// Iria (22-12): the castro's food after «Despensa: comida …», agreeing with
// «comida» («comida escasa», «comida de sobra»), not the bare state word.
std::string food_state_phrase(std::uint8_t state) {
    static constexpr const char* kWord[kStates] = {"", "escasa", "justa por ahora", "suficiente", "para un año malo", "de sobra"};
    return state < kStates ? kWord[state] : "";
}

// Iria (22-12): «sembrado/a/os/as» agrees with the crops (mijo and panizo are
// masculine; a masculine one among several makes the plural masculine).
bool crop_masculine(std::size_t crop) { return crop == food_code::kMillet || crop == food_code::kFoxtail; }
const char* sown_word(bool masculine, bool plural) {
    return masculine ? (plural ? "sembrados" : "sembrado") : (plural ? "sembradas" : "sembrada");
}

// P1315: a count of days with its unit («un día», «7 días»).
std::string days_count(std::int64_t n) { return n == 1 ? std::string("un día") : std::to_string(n) + " días"; }

std::string kg_text(const Seen& s) {
    switch (s.how) {
        case kAlmostNothing: return "casi nada";
        case kRange: return "entre " + std::to_string(s.lo) + " y " + std::to_string(s.hi) + " kg";
        case kExact: return std::to_string(s.value) + " kg";
        default: return s.value == 1 ? std::string("cerca de 1 kg") : "unos " + std::to_string(s.value) + " kg";  // Iria, E2
    }
}

std::string kg_short(const Seen& s) {
    switch (s.how) {
        case kAlmostNothing: return "casi nada";
        case kRange: return std::to_string(s.lo) + "–" + std::to_string(s.hi) + " kg";
        case kExact: return std::to_string(s.value) + " kg";
        default: return s.value == 1 ? std::string("cerca de 1 kg") : "unos " + std::to_string(s.value) + " kg";  // Iria, E2
    }
}

// P1206 (B1-B3): grams of seed to kilos, rounded to the nearest; whatever is
// there and does not reach a kilo is «menos de 1 kg».
std::int64_t seed_kg(std::int64_t grams) { return (grams + 500) / 1000; }

std::string seed_amount(std::int64_t grams, const Seen& seen, bool short_form) {
    if (grams <= 0) return "nada";
    if (grams < 1000) return "menos de 1 kg";
    return short_form ? kg_short(seen) : kg_text(seen);
}

// «a primeros / a mediados / a finales de {mes}» (§15.5).
std::string part_of_month(const World& world, std::int64_t day) {
    const std::int32_t doy = date_from_days(world.config().start_year, day).day_of_year;
    const std::int32_t d = day_of_month(doy);
    const char* part = d <= 10 ? "a primeros de " : d <= 20 ? "a mediados de " : "a finales de ";
    return std::string(part) + kMonths[month_of(doy)];
}

// The bar of two marks (§15.6, P911): `#` what there is, `|` lo justo, `:` el margen.
std::string bar(std::int64_t amount, std::int64_t just, std::int64_t margin) {
    constexpr std::int64_t kWidth = 30;
    const std::int64_t top = std::max<std::int64_t>({amount, margin + margin / 6, 1});
    const auto at = [&](std::int64_t x) { return std::clamp<std::int64_t>(x * kWidth / top, 0, kWidth - 1); };
    std::string out(static_cast<std::size_t>(kWidth), ' ');
    const std::int64_t filled = std::clamp<std::int64_t>(amount * kWidth / top, 0, kWidth);
    for (std::int64_t i = 0; i < filled; ++i) out[static_cast<std::size_t>(i)] = '#';
    out[static_cast<std::size_t>(at(just))] = '|';
    out[static_cast<std::size_t>(at(margin))] = ':';
    return "[" + out + "]";
}

std::string precision_words(std::int32_t trust, const LarderData& data) {
    const LarderStep& s = data.steps[kStep];
    if (trust >= s.two_digits) return "sus kilos, bastante afinados";
    if (trust >= s.one_digit) return "sus kilos, a ojo";
    return "sus kilos, solo entre cuánto y cuánto";
}

// The crops of a mask, short names joined with «y» («escanda y cebada»).
std::string crop_list(std::uint8_t mask) {
    std::vector<const char*> names;
    for (std::size_t c = 0; c < food_code::kCrops; ++c) {
        if ((static_cast<unsigned>(mask) >> c) & 1U) names.push_back(kCrop[c]);
    }
    std::string out;
    for (std::size_t i = 0; i < names.size(); ++i) out += std::string(i == 0 ? "" : i + 1 == names.size() ? " y " : ", ") + names[i];
    return out;
}

// The crops of the sown floor with their article (Iria, §15.16: «las habas y el mijo»).
std::string crop_list_article(std::uint8_t mask) {
    constexpr const char* kArticle[food_code::kCrops] = {"la escanda", "la cebada", "el mijo", "el panizo", "las habas"};
    std::vector<const char*> names;
    for (const std::size_t c : {food_code::kBean, food_code::kMillet, food_code::kFoxtail, food_code::kSpelt, food_code::kBarley}) {
        if ((static_cast<unsigned>(mask) >> c) & 1U) names.push_back(kArticle[c]);
    }
    std::string out;
    for (std::size_t i = 0; i < names.size(); ++i) out += std::string(i == 0 ? "" : i + 1 == names.size() ? " y " : ", ") + names[i];
    return out;
}

// Despensa v2 (P1363): the state of the seed of a crop, four states (no «sobra»):
// the core's exact one when the figures are exact or below a kilo; otherwise
// that of the rounded kilos against the rayas in kilos (C is 0 when its food covers it).
std::uint8_t seed_state(const LarderHouse& house, std::size_t crop, Seen& seen, bool exact, Fixed hysteresis) {
    const std::size_t t = kSeedFirst + crop;
    if (exact || house.seed_g[crop] < 1000 || house.seed_just_g[crop] < 1000) {
        seen.known_colour = true;
        return house.state[t];
    }
    const bool covered = ((static_cast<unsigned>(house.seed_covered) >> crop) & 1U) != 0;
    const std::int64_t just = seed_kg(house.seed_just_g[crop]);
    const larder_rules::Lines lines{{covered ? 0 : just, just, seed_kg(house.seed_margin_g[crop]), larder_rules::kNoLine}};
    const std::uint8_t st = larder_rules::seen_state(seen, lines, house.previous_state[t], hysteresis);
    if (seen.how == kRange) {
        // P1402: while the core holds the seed below, what is seen does not rise either.
        return ((static_cast<unsigned>(house.seed_held) >> crop) & 1U) != 0 ? std::min(st, house.state[t]) : st;
    }
    // P1440 (§2.5, 1): with figures, the word is the exact state.
    return house.state[t];
}

// The worst state of the herd of a house, with whether every species is told exactly.
std::uint8_t herd_worst(const LarderHouse& house) {
    std::uint8_t worst = kNoState;
    for (std::size_t k = 0; k < food_code::kSpecies; ++k) {
        const std::uint8_t st = house.state[kHerdFirst + k];
        if (st != kNoState && (worst == kNoState || st < worst)) worst = st;
    }
    return worst;
}

}  // namespace

std::string TextGame::larder_house_name(const LarderHouse& house) const {
    if (assembly_ != nullptr) {
        const PersonId head = assembly_->head_of(world_, house.members, world_.days_elapsed());
        if (head != kNobody) return head_name(head);
    }
    return head_name(house.house);
}

std::map<PersonId, std::int32_t> TextGame::larder_trust() const {
    std::map<PersonId, std::int32_t> trust;
    for (const auto& [house, t] : larder_->trusts(world_)) trust[house] = t;
    return trust;
}

std::string TextGame::harvest_words(std::int64_t day) const {
    // P1295: from the day of the harvest (included) to the end of the year,
    // the next harvest is the one of the year that comes.
    const std::int32_t doy = date_from_days(world_.config().start_year, day).day_of_year;
    return food_ != nullptr && doy >= food_->data().params.day_harvest_winter ? "la siega del año que viene" : "la siega";
}

TextGame::FoodVerdict TextGame::food_verdict(const LarderHouse& house, std::int32_t trust, bool exact, bool card) const {
    const LarderData& d = larder_->data();
    const Fixed shift = larder_->range_draw(world_, house.house);
    exact = exact || options_.details;
    FoodVerdict v;
    // P1200: what is shown is the food in real kilos (without acorns or
    // seed); the table's light is still that of the kcal against lo justo,
    // the card's that of the real kilos against lo justo in them (P1211).
    Seen food = larder_rules::see_amount(d, kStep, larder_->food_kg(house), trust, shift, d.params.almost_nothing_kg);
    Seen food_k = larder_rules::see_amount(d, kStep, larder_->kg_of(house.food), trust, shift, d.params.almost_nothing_kg);
    if (exact) {
        // As the card sees it exactly: below casi_nada_kg, «casi nada» (counted as 0).
        const std::int64_t almost = d.params.almost_nothing_kg;
        food.value = larder_->food_kg(house);
        food.how = food.value < almost ? kAlmostNothing : kExact;
        food_k.value = larder_->kg_of(house.food);
        food_k.how = food_k.value < almost ? kAlmostNothing : kExact;
    }
    // Despensa v2 (DV1): one state for every screen, the real kilos against
    // the rayas in the same kilos (P1211); the old light is its colour.
    (void)card;
    (void)food_k;
    // P1440 (§2.5): the word is the exact state (with its hysteresis and the
    // hold of P1404); with a range, the centre's with «?». One definition.
    const LarderSystem::SaidFood said = larder_->said_food(world_, house, trust, exact);
    food.known_colour = said.amount.known_colour;
    v.state = said.state;
    v.still = said.still;
    v.colour = larder_rules::colour_of(v.state);
    v.known = food.known_colour;
    v.almost = food.how == kAlmostNothing;
    // What keeps a house going with almost nothing stored (P1293).
    std::vector<std::string> covers;
    if (house.need_day > 0 && (house.classes[food_code::kClassMilk] * 2 >= house.need_day || house.expected_milk > 0)) {
        covers.emplace_back("la leche");
    }
    if (house.acorns > 0 && larder_->kg_of_acorns(house.acorns) >= 1) covers.emplace_back("la bellota");
    if (house.need_day > 0 && house.classes[food_code::kClassWild] * 2 >= house.need_day) covers.emplace_back("lo del monte");
    for (std::size_t i = 0; i < covers.size(); ++i) {
        v.covers += (i == 0 ? "" : i + 1 == covers.size() ? " y " : ", ") + covers[i];
    }
    if (v.colour == kRed && house.need_day > 0) {
        // The same count as the light (P1292): what is stored, the milk and
        // the meat expected and the floor of what is sown, at full ration.
        const std::int64_t today = world_.days_elapsed();
        v.runs_out = today + (house.food + house.sown_floor + house.expected_milk + house.expected_meat) / house.need_day;
        v.tight = v.runs_out >= today + house.days_to_harvest;
    }
    if (v.almost && v.colour != kRed) {
        v.cell = "vive al día" + (v.covers.empty() ? std::string() : " (" + v.covers + ")");
    } else {
        v.cell = kg_short(food);
    }
    return v;
}

larder_rules::Lines TextGame::food_lines_kg(const LarderHouse& house) const { return larder_->food_lines_kg(house); }

std::string TextGame::food_verdict_words(const FoodVerdict& v) const {
    const std::int64_t today = world_.days_elapsed();
    if (v.colour != kRed) {
        if (v.almost) return "vive al día" + (v.covers.empty() ? std::string() : " (" + v.covers + ")");
        return "llega a " + harvest_words(today);
    }
    if (v.tight) return "justo para " + harvest_words(today);
    if (v.runs_out <= today + 3) return "se acaba ya";
    return "se acaba " + part_of_month(world_, v.runs_out);
}

bool TextGame::larder_header(std::ostream& out) const {
    if (larder_ == nullptr || !larder_->enabled_for(castro_) || vida()) return false;
    const std::span<const LarderHouse> houses = larder_->houses(castro_);
    if (houses.empty() || larder_->castro(castro_) == nullptr) return false;
    const std::map<PersonId, std::int32_t> trust = larder_trust();
    std::vector<std::pair<std::int64_t, std::string>> short_of;
    std::vector<std::string> tight;
    std::vector<std::string> reach;
    for (const LarderHouse& house : houses) {
        const auto it = trust.find(house.house);
        const FoodVerdict v = food_verdict(house, options_.details ? 100 : it != trust.end() ? it->second : 50);
        if (v.colour != kRed) {
            reach.push_back(larder_house_name(house));
        } else if (v.tight) {
            tight.push_back(larder_house_name(house));
        } else {
            const bool now = v.runs_out <= world_.days_elapsed() + 3;
            short_of.emplace_back(v.runs_out, larder_house_name(house) + " (" + (now ? std::string("ya") : part_of_month(world_, v.runs_out)) + ")");
        }
    }
    std::stable_sort(short_of.begin(), short_of.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
    const auto list = [](const std::vector<std::string>& names) {
        std::string text;
        for (std::size_t i = 0; i < names.size(); ++i) text += (i == 0 ? "" : i + 1 == names.size() ? " y " : ", ") + names[i];
        return text;
    };
    const std::string harvest = harvest_words(world_.days_elapsed());
    out << "Comida de las casas de " << settlement_name(castro_) << ": ";
    if (short_of.empty() && tight.empty()) {
        out << "todas llegan a " << harvest << ".\n";
        return true;
    }
    std::vector<std::string> parts;
    if (!short_of.empty()) {
        std::vector<std::string> names;
        for (const auto& [day, name] : short_of) names.push_back(name);
        parts.push_back("se acaba antes de " + harvest + ": " + list(names));
    }
    if (!tight.empty()) parts.push_back((tight.size() == 1 ? "muy justa para " : "muy justas para ") + harvest + ": " + list(tight));
    if (reach.size() == 1) parts.push_back("llega a " + harvest + ": " + reach.front());
    if (reach.size() > 1) parts.push_back("llegan a " + harvest + ": las demás");
    std::string line;
    for (const std::string& p : parts) line += (line.empty() ? "" : " · ") + p;
    out << line << ".\n";
    return true;
}

std::string TextGame::food_header_text() const {
    std::ostringstream out;
    show_food(out);
    return out.str();
}

std::string TextGame::larder_table_text() const {
    std::ostringstream out;
    if (larder_ != nullptr && larder_->enabled_for(castro_) && larder_->castro(castro_) != nullptr) larder_table(out);
    return out.str();
}


std::string TextGame::larder_bar() const {
    if (larder_ == nullptr || !larder_->enabled_for(castro_) || vida()) return {};
    const LarderCastro* c = larder_->castro(castro_);
    const std::span<const LarderHouse> houses = larder_->houses(castro_);
    if (c == nullptr || houses.empty()) return {};
    const LarderData& d = larder_->data();
    const Fixed h = d.params.hysteresis;
    const std::map<PersonId, std::int32_t> trust = larder_trust();
    // Despensa v2 (P1369, P1294): the state of the castro's food in its word,
    // the houses in «escasez» and «justo por ahora» of food (each counted from
    // the column the table shows, DS1) and of seed, the woodpile below «suficiente».
    std::vector<std::string> scarce;
    std::size_t tight = 0;
    std::size_t seed_scarce = 0;
    std::uint8_t seed_crops = 0;
    for (const LarderHouse& house : houses) {
        const auto it = trust.find(house.house);
        const std::int32_t t = options_.details ? 100 : it != trust.end() ? it->second : 50;
        const Fixed shift = larder_->range_draw(world_, house.house);
        const FoodVerdict v = food_verdict(house, t);
        if (v.state == kScarce) scarce.push_back(larder_house_name(house));
        tight += v.state == kTight ? 1 : 0;
        bool house_seed = false;
        for (std::size_t crop = 0; crop < food_code::kCrops; ++crop) {
            if (((static_cast<unsigned>(house.seed_window) >> crop) & 1U) == 0) continue;
            if (((static_cast<unsigned>(house.seed_planned) >> crop) & 1U) == 0) continue;
            Seen seed = larder_rules::see_amount(d, kStep, seed_kg(house.seed_g[crop]), t, shift, d.params.almost_nothing_seed_kg);
            if (options_.details) {
                seed.how = kExact;
                seed.value = seed_kg(house.seed_g[crop]);
            }
            if (seed_state(house, crop, seed, options_.details, h) != kScarce) continue;
            house_seed = true;
            seed_crops = static_cast<std::uint8_t>(seed_crops | (1U << crop));
        }
        seed_scarce += house_seed ? 1 : 0;
    }
    const std::int64_t today = world_.days_elapsed();
    std::vector<std::string> parts;
    const auto houses_word = [](std::size_t n) { return std::to_string(n) + (n == 1 ? " casa" : " casas"); };
    const auto list = [](const std::vector<std::string>& names) {
        std::string text;
        for (std::size_t i = 0; i < names.size(); ++i) text += (i == 0 ? "" : i + 1 == names.size() ? " y " : ", ") + names[i];
        return text;
    };
    // The castro's food: its state and its date (P1296).
    const CastroFood castro = castro_food(*c);
    std::string food = "comida " + food_state_phrase(c->state[kFood]);  // «Comida: suficiente» (§2.4) after «Despensa: » [→ IRIA]
    if (castro.runs_out >= 0 && !castro.reaches) {
        food += " · se acaba " + part_of_month(world_, castro.runs_out) + "; " + harvest_words(today) + ", " + part_of_month(world_, c->harvest_day);
    } else {
        food += " · llega a " + harvest_words(today);
    }
    parts.push_back(food);
    if (!scarce.empty()) parts.push_back(houses_word(scarce.size()) + " en escasez (" + list(scarce) + ")");
    if (tight > 0) parts.push_back(houses_word(tight) + (tight == 1 ? " va justa por ahora" : " van justas por ahora"));  // Iria
    if (seed_scarce > 0) parts.push_back(houses_word(seed_scarce) + " sin simiente bastante de " + crop_list(seed_crops));
    // The woodpile, below «suficiente» (P1294, §2.4).
    if (c->wood_state != kNoState && c->wood_state <= kTight && c->wood_days >= 0) {
        parts.push_back(c->wood_days == 0 ? std::string("la leñera, vacía")
                                          : "la leñera, para " + (c->wood_days == 1 ? std::string("un día") : std::to_string(c->wood_days) + " días"));
    }
    std::string out = "Despensa: ";
    for (std::size_t i = 0; i < parts.size(); ++i) out += (i == 0 ? "" : " · ") + parts[i];
    return out + ".";
}

TextGame::SeedSeen TextGame::seed_seen(const LarderHouse& house, std::size_t crop, std::int32_t trust) const {
    const LarderData& d = larder_->data();
    const Fixed shift = larder_->range_draw(world_, house.house);
    Seen seed = larder_rules::see_amount(d, kStep, seed_kg(house.seed_g[crop]), trust, shift, d.params.almost_nothing_seed_kg);
    if (options_.details) {
        seed.how = kExact;
        seed.value = seed_kg(house.seed_g[crop]);
    }
    SeedSeen out;
    out.state = seed_state(house, crop, seed, options_.details, d.params.hysteresis);
    out.kg = seed.shown();
    out.known = seed.known_colour;
    out.words = seed_amount(house.seed_g[crop], seed, true);
    return out;
}

std::int64_t TextGame::larder_seen_kg(bool& all_exact) const {
    const LarderData& d = larder_->data();
    const std::map<PersonId, std::int32_t> trust = larder_trust();
    std::int64_t total = 0;
    all_exact = true;
    for (const LarderHouse& house : larder_->houses(castro_)) {
        const auto it = trust.find(house.house);
        const std::int32_t t = options_.details ? 100 : it != trust.end() ? it->second : 50;
        const Fixed shift = larder_->range_draw(world_, house.house);
        Seen food = larder_rules::see_amount(d, kStep, larder_->food_kg(house), t, shift, d.params.almost_nothing_kg);
        if (options_.details) {
            food.how = kExact;
            food.value = larder_->food_kg(house);
        }
        total += food.shown();
        all_exact = all_exact && food.how == kExact;
    }
    return total;
}

TextGame::CastroFood TextGame::castro_food(const LarderCastro& c) const {
    // P1296: the row says the date of its own amount over its own arrow. The
    // amount is the food the houses see with their acorns (LarderCastro::food,
    // what the core's date counts), in real kilos with the castro's factor;
    // the arrow, in the same kilos.
    CastroFood out;
    const std::span<const LarderHouse> houses = larder_->houses(castro_);
    std::int64_t kcal = 0;
    for (const LarderHouse& house : houses) {
        out.kg += larder_->food_kg(house);
        out.acorn_kg += house.acorns > 0 ? larder_->kg_of_acorns(house.acorns) : 0;
        kcal += house.food;
    }
    const std::int64_t all_kg = out.kg + out.acorn_kg;
    if (c.arrow_days > 0) {
        const std::int64_t net = (c.in_kcal - c.out_kcal) / c.arrow_days;
        out.per_day = kcal > 0 ? net * all_kg / kcal : larder_->kg_of(net);
        out.arrow = true;
    }
    out.runs_out = c.runs_out;
    out.reaches = c.reaches_harvest;
    // What the date counts on that the row does not show (P1296).
    std::int64_t milk = 0;
    std::int64_t meat = 0;
    std::int64_t sown = 0;
    for (const LarderHouse& house : houses) {
        milk += house.expected_milk;
        meat += house.expected_meat;
        sown += house.sown_floor;
    }
    std::vector<std::string> also;
    if (sown > 0 && larder_->kg_of(sown) >= 1) also.emplace_back("lo sembrado");
    if (milk > 0 && larder_->kg_of(milk) >= 1) also.emplace_back("la leche");
    if (meat > 0 && larder_->kg_of(meat) >= 1) also.emplace_back("la carne");
    for (std::size_t i = 0; i < also.size(); ++i) out.counts_on += (i == 0 ? "" : i + 1 == also.size() ? " y " : ", ") + also[i];
    return out;
}

std::vector<std::pair<std::int64_t, std::string>> TextGame::larder_lines(std::int64_t from, std::int64_t to) const {
    std::vector<std::pair<std::int64_t, std::string>> out;
    for (LarderNews& n : larder_news(from, to)) out.emplace_back(n.day, std::move(n.text));
    return out;
}

std::vector<TextGame::LarderNews> TextGame::larder_news(std::int64_t from, std::int64_t to) const {
    std::vector<LarderNews> out;
    if (larder_ == nullptr || !larder_->enabled_for(castro_)) return out;
    const PersonId mine = vida() && life_ != nullptr && life_->led() != kNobody && agenda_ != nullptr
                              ? agenda_->household_of(life_->led())
                              : kNobody;
    const std::vector<LarderWarning> warnings = larder_->warnings(castro_, from, to);
    std::vector<char> done(warnings.size(), 0);
    for (std::size_t i = 0; i < warnings.size(); ++i) {
        const LarderWarning& w = warnings[i];
        const std::string harvest = harvest_words(w.day);  // P1295
        if (vida()) {
            // Only her own house, in her voice (Iria, §15.13 1d).
            if (w.kind == kWarnCastro || mine == kNobody || w.house != mine) continue;
            if (w.kind == kWarnFood) out.push_back({w.day, "En casa no llegamos a " + harvest + " con lo que queda.", w.house});
            if (w.kind == kWarnScarce) out.push_back({w.day, "En casa la comida no dura ni una luna.", w.house});  // §2.6; her voice counts by moons (guia-de-habla §3.3, Iria 22-12)
            if (w.kind == kWarnSeed) {
                out.push_back({w.day, "En casa no hay simiente bastante de " + crop_list(w.crops) + " para la siembra.", w.house});
            }
            if (w.kind == kWarnBoth) {
                out.push_back({w.day, "En casa no llegamos a " + harvest + " con lo que queda, ni hay simiente bastante de " +
                                          crop_list(w.crops) + ".", w.house});
            }
            continue;
        }
        if (w.kind == kWarnCastro) {
            out.push_back({w.day, "La comida del castro ya no llega a " + harvest + ": al ritmo de ahora, se acaba " +
                                      part_of_month(world_, w.runs_out) + ".", kNobody});
            continue;
        }
        if (done[i] != 0) continue;
        // P1298: the houses with the same warning the same day, one line («A las casas de … no les llega …»).
        std::vector<PersonId> houses{w.house};
        for (std::size_t k = i + 1; k < warnings.size(); ++k) {
            const LarderWarning& o = warnings[k];
            if (done[k] == 0 && o.day == w.day && o.kind == w.kind && o.crops == w.crops && o.rumour == w.rumour && o.kind != kWarnCastro) {
                houses.push_back(o.house);
                done[k] = 1;
            }
        }
        std::string names;
        for (std::size_t k = 0; k < houses.size(); ++k) {
            names += (k == 0 ? "" : k + 1 == houses.size() ? " y " : ", ") + head_name(house_head(houses[k]));
        }
        const bool many = houses.size() > 1;
        if (w.kind == kWarnScarce) {
            // Despensa v2 (§2.6; the plural [→ IRIA]).
            out.push_back({w.day, std::string(w.rumour ? "Se dice que a " : "A ") + (many ? "las casas de " : "la casa de ") + names +
                                      (many ? " se les acaba" : " se le acaba") + " la comida en unas semanas.", w.house});
            continue;
        }
        // P1021: a house that trusts you little does not tell you; you hear it.
        const std::string start = std::string(w.rumour ? "Se dice que a " : "A ") + (many ? "las casas de " : "la casa de ") + names +
                                  (many ? " no les llega " : " no le llega ");
        if (w.kind == kWarnFood) out.push_back({w.day, start + "la comida hasta " + harvest + ".", w.house});
        if (w.kind == kWarnSeed) out.push_back({w.day, start + "la simiente de " + crop_list(w.crops) + " para la siembra.", w.house});
        if (w.kind == kWarnBoth) {
            out.push_back({w.day, start + "la comida hasta " + harvest + ", ni la simiente de " + crop_list(w.crops) + " para la siembra.",
                           w.house});
        }
    }
    return out;
}

void TextGame::show_larder(std::span<const std::string_view> words, std::ostream& out) const {
    if (larder_ == nullptr || food_ == nullptr || !food_->enabled_for(castro_)) {
        out << "La despensa no se lleva en esta partida (sin comida).\n";
        return;
    }
    if (!larder_->enabled_for(castro_) || larder_->castro(castro_) == nullptr) {
        out << "La despensa aún no tiene nada que enseñar: avanza un día.\n";
        return;
    }
    const std::span<const LarderHouse> houses = larder_->houses(castro_);
    if (vida()) {
        // In Una vida, «despensa» is the card of her own house, exact.
        const PersonId mine = life_ != nullptr && life_->led() != kNobody && agenda_ != nullptr
                                  ? agenda_->household_of(life_->led())
                                  : kNobody;
        for (const LarderHouse& h : houses) {
            if (h.house == mine || std::find(h.members.begin(), h.members.end(), life_->led()) != h.members.end()) {
                larder_card(h, out);
                return;
            }
        }
        out << "Aún no sabes qué hay en casa.\n";
        return;
    }
    if (words.empty()) {
        larder_cards(out);  // despensa v2 (§5.1): the cards of the castro
        return;
    }
    const std::string wanted = lower(words[0]);
    if (wanted == "castro") {
        larder_commons(out);
        return;
    }
    if (wanted == "tabla") {
        larder_table(out);
        return;
    }
    if (words.size() == 1 && larder_category(wanted, out)) return;
    if (wanted == "exportar") {
        larder_export(words.subspan(1), out);
        return;
    }
    // A house by its head's name (as in «gente»), or by anyone's name or number.
    // Iria (E2d-2): «despensa Aucalus, el de Clutamus» when two heads share a name.
    std::string typed;
    for (const std::string_view w : words) typed += (typed.empty() ? "" : " ") + std::string(w);
    for (const LarderHouse& h : houses) {
        const PersonId head = assembly_ != nullptr ? assembly_->head_of(world_, h.members, world_.days_elapsed()) : kNobody;
        if (head_name_matches(head != kNobody ? head : h.house, typed)) {
            larder_card(h, out);
            return;
        }
    }
    for (const LarderHouse& h : houses) {
        if (lower(larder_house_name(h)) == wanted) {
            larder_card(h, out);
            return;
        }
    }
    for (const LarderHouse& h : houses) {
        for (const PersonId id : h.members) {
            if (lower(plain_name(id)) == wanted || std::to_string(id) == wanted) {
                larder_card(h, out);
                return;
            }
        }
    }
    out << "No encuentro esa casa. Escribe «despensa tabla» para ver las casas, o «despensa castro» para lo común.\n";
}

void TextGame::larder_table(std::ostream& out) const {
    const LarderCastro& c = *larder_->castro(castro_);
    const LarderData& d = larder_->data();
    const Date date = world_.date();
    std::map<PersonId, std::int32_t> trust;
    for (const auto& [house, t] : larder_->trusts(world_)) trust[house] = t;

    const std::string title = "DESPENSA DE " + upper(settlement_name(castro_));
    out << pad(title + " · " + season_name_es(season_of(date.day_of_year)) + ", día " + std::to_string(day()), 60)
        << harvest_words(world_.days_elapsed()) << ": " << part_of_month(world_, c.harvest_day) << "\n";
    out << " Comunes:  " << larder_commons_line(c) << "\n";
    // The name column widens for «Aucalus, el de Burnus» (Iria, E2d-2).
    std::size_t name_w = 18;
    for (const LarderHouse& row : larder_->houses(castro_)) {
        const std::string label = larder_house_name(row) + " (" + std::to_string(row.members.size()) + ")";
        std::size_t chars = 0;
        for (const char ch : label) chars += (static_cast<unsigned char>(ch) & 0xC0U) != 0x80U ? 1 : 0;
        name_w = std::max(name_w, chars + 2);
    }
    // The cells first and then the widths: a column widens for its longest
    // cell («unos 1 200 kg  bajo la norma»), never under the old width.
    struct Row {
        std::string name, food, herd, acorns, seed;
    };
    std::vector<Row> rows;
    bool all_exact = true;
    const std::int64_t total = larder_seen_kg(all_exact);
    for (const LarderHouse& house : larder_->houses(castro_)) {
        const auto it = trust.find(house.house);
        const std::int32_t t = options_.details ? 100 : it != trust.end() ? it->second : 50;
        const Fixed shift = larder_->range_draw(world_, house.house);
        // P1200: what is shown is the food in real kilos (without acorns or
        // seed); the light is still that of the kcal against lo justo. The
        // cell and its light are the verdict every screen says (P1292, P1293).
        const FoodVerdict verdict = food_verdict(house, t);
        // Seed: the crops in their window with their light; the sown ones, «sembrada».
        std::vector<std::string> seeds;
        std::vector<std::string> sown;
        bool sown_masculine = false;
        for (std::size_t crop = 0; crop < food_code::kCrops; ++crop) {
            if (((static_cast<unsigned>(house.seed_planned) >> crop) & 1U) == 0) continue;
            if (((static_cast<unsigned>(house.seed_window) >> crop) & 1U) == 0) {
                sown.emplace_back(kCrop[crop]);
                sown_masculine = sown_masculine || crop_masculine(crop);
                continue;
            }
            const SeedSeen seed = seed_seen(house, crop, t);
            seeds.push_back(std::string(kCrop[crop]) + " " + seed.words + " " + state_word(seed.state, seed.known));
        }
        std::string seed_text;
        for (const std::string& s : seeds) seed_text += (seed_text.empty() ? "" : "; ") + s;
        if (!sown.empty()) {
            std::string names;
            for (std::size_t i = 0; i < sown.size(); ++i) names += (i == 0 ? "" : i + 1 == sown.size() ? " y " : ", ") + sown[i];
            const bool plural = sown.size() > 1 || sown.front() == kCrop[food_code::kBean];
            seed_text += (seed_text.empty() ? "" : "; ") + names + ": " + sown_word(sown_masculine, plural);
        }
        if (seed_text.empty()) seed_text = "—";
        // Herd: whole heads (a range with little trust) and the worst light.
        std::string herd;
        bool known = true;
        for (std::size_t k = 0; k < food_code::kSpecies; ++k) {
            const Seen heads = larder_rules::see_heads(d, kStep, house.heads[k].round_int(), t);
            herd += std::string(k == 0 ? "" : "·") +
                    (house.heads[k].raw() == 0 ? std::string("—")
                     : heads.how == kRange   ? std::to_string(heads.lo) + "–" + std::to_string(heads.hi)
                                             : std::to_string(heads.value));
            known = known && heads.how != kRange;
        }
        // Acorns: in kilos (E2a, §16.7; kcal_por_kg_bellota), lit only with the norm 108.
        std::string acorns = "—";
        if (house.acorns > 0 && house.need_day > 0) {
            Seen kg = larder_rules::see_amount(d, kStep, larder_->kg_of_acorns(house.acorns), t, shift, 1);
            if (options_.details) {
                kg.how = kg.value < 1 ? kAlmostNothing : kExact;
                kg.value = larder_->kg_of_acorns(house.acorns);
            }
            acorns = kg_short(kg);
            if (house.acorn_weeks > 0) {
                acorns += house.acorns >= house.acorn_weeks * 7 * house.need_day ? "  cumple la norma" : "  bajo la norma";  // [→ IRIA]
            }
        } else if (house.acorn_weeks > 0) {
            acorns = "casi nada  bajo la norma";  // B5: as the card says [→ IRIA]
        }
        const std::uint8_t worst = herd_worst(house);
        rows.push_back({larder_house_name(house) + " (" + std::to_string(house.members.size()) + ")",
                        verdict.cell + "  " + state_word(verdict.state, verdict.known), herd + "  " + state_word(worst, known), acorns,
                        seed_text});
    }
    const auto width = [](const std::string& text) {
        std::size_t chars = 0;
        for (const char ch : text) chars += (static_cast<unsigned char>(ch) & 0xC0U) != 0x80U ? 1 : 0;
        return chars;
    };
    std::size_t food_w = 32;
    std::size_t herd_w = 30;
    std::size_t acorn_w = 28;
    for (const Row& r : rows) {
        food_w = std::max(food_w, width(r.food) + 2);
        herd_w = std::max(herd_w, width(r.herd) + 2);
        acorn_w = std::max(acorn_w, width(r.acorns) + 2);
    }
    out << " " << pad("Casa", name_w) << pad("Comida", food_w) << pad("Ganado (v·o·c·p)", herd_w) << pad("Bellota", acorn_w) << "Simiente\n";
    for (const Row& r : rows) {
        out << " " << pad(r.name, name_w) << pad(r.food, food_w) << pad(r.herd, herd_w) << pad(r.acorns, acorn_w) << r.seed << "\n";
    }
    // P1296: the row's date is its own amount (with the acorns, as the
    // lights count them) over its own arrow, in the same kilos.
    const CastroFood castro = castro_food(c);
    // P1315: «unos» with two significant figures, as the bar says it.
    std::string row = all_exact ? std::to_string(total) + " kg" : "unos " + std::to_string(larder_rules::round_digits(total, 2)) + " kg";
    if (castro.acorn_kg > 0) row += " y " + std::to_string(castro.acorn_kg) + " kg de bellota";
    if (castro.arrow) {
        const std::int64_t per_day = castro.per_day;
        row += "  (" + std::string(per_day < 0 ? "−" : per_day > 0 ? "+" : "") + std::to_string(per_day < 0 ? -per_day : per_day) +
               " kg/día)";
    }
    if (castro.runs_out >= 0) {
        // The same count as the houses' lights: at full ration, with what
        // will come before the harvest, said (P1296).
        const std::string harvest = harvest_words(world_.days_elapsed());
        row += castro.reaches ? "   llega a " + harvest : "   se acaba " + part_of_month(world_, castro.runs_out);
        row += castro.counts_on.empty() ? " a ración entera" : " a ración entera y con lo que darán " + castro.counts_on;
        if (!castro.reaches) row += " (" + harvest + ", " + part_of_month(world_, c.harvest_day) + ")";
    }
    out << " " << pad("Castro", name_w) << row << "\n";
    if (options_.details) out << " (--pruebas: cifras exactas; «despensa <casa>» da las cuentas)\n";
}

std::string TextGame::larder_commons_line(const LarderCastro& c) const {
    std::string out;
    if (c.wood_days >= 0) {
        out += "Leñera: para " + (c.wood_days == 1 ? std::string("un día") : std::to_string(c.wood_days) + " días");
        if (c.wood_state != kNoState) out += "  " + state_word(c.wood_state);
    } else {
        out += "Leñera: —";
    }
    const std::int64_t loads = larder_rules::pile_loads(c.stone);
    out += "   Montón: " + std::to_string(loads) + (loads == 1 ? " carga" : " cargas");
    out += c.stone_state == kNoState ? std::string(" (ninguna obra pide piedra)") : "  " + state_word(c.stone_state);
    if (c.reserve > 0 && c.need_day > 0) {
        out += "   Reserva apartada: " + std::to_string(c.reserve / c.need_day) + " días";
    }
    return out;
}

void TextGame::larder_commons(std::ostream& out) const {
    const LarderCastro& c = *larder_->castro(castro_);
    const std::string harvest = harvest_words(world_.days_elapsed());
    out << "LO COMÚN DE " << upper(settlement_name(castro_)) << " · " << harvest << ": " << part_of_month(world_, c.harvest_day) << "\n";
    if (c.wood_days >= 0) {
        out << " Leñera: para " << (c.wood_days == 1 ? std::string("un día") : std::to_string(c.wood_days) + " días") << " (lo justo: " << days_count(c.wood_just) << "; el margen: " << days_count(c.wood_margin) << ")  "
            << (c.wood_state == kSpare ? std::string("SOBRA: nadie tiene que ir a por leña") : state_word(c.wood_state)) << "\n";
    }
    const std::int64_t loads = larder_rules::pile_loads(c.stone);
    out << " Montón: " << loads << (loads == 1 ? " carga" : " cargas");
    if (c.stone_state == kNoState) {
        out << " (ninguna obra pide piedra)\n";
    } else {
        out << " · las obras en curso piden unas " << larder_rules::round_digits(c.stone_just.floor_int(), 2);
        const std::int64_t next = (c.stone_margin - c.stone_just).floor_int();
        if (next > 0) out << " y la siguiente, unas " << larder_rules::round_digits(next, 2);
        out << "  " << state_word(c.stone_state);
        if (c.stone_stopped) out << " (hay obra parada por falta de material)";
        // Iria (D1): «justo por ahora» with an empty pile and nothing stopped:
        // what the works do now does not take stone yet (the raya C of P1366).
        else if (loads == 0 && c.stone_state == kTight) out << " (lo que hacen ahora aún no pide piedra)";
        out << "\n";
    }
    if (c.need_day > 0 && c.reserve > 0) {
        out << " Reserva apartada: " << c.reserve / c.need_day << " días (" << larder_->kg_of(c.reserve) << " kg)\n";
    }
    if (c.arrow_days == 0) {
        out << " La semana: aún sin cuentas (hacen falta " << larder_->data().params.arrow_min_days << " días).\n";
        return;
    }
    const FoodLedger& w = c.week;
    // P1296: in the kilos of the table's row (the castro's factor), so that
    // what enters, what leaves and «al día» add up to its date.
    const CastroFood castro = castro_food(c);
    std::int64_t food_kcal = 0;
    for (const LarderHouse& house : larder_->houses(castro_)) food_kcal += house.food;
    const std::int64_t all_kg = castro.kg + castro.acorn_kg;
    const auto kg = [&](std::int64_t kcal) {
        return std::to_string(food_kcal > 0 ? kcal * all_kg / food_kcal : larder_->kg_of(kcal));
    };
    out << " Los últimos " << c.arrow_days << " días: entró " << kg(c.in_kcal) << " kg (leche " << kg(w.milk) << ", carne "
        << kg(w.meat) << ", del monte " << kg(w.wild) << ", bellota " << kg(w.acorns_gathered) << ", de quien llegó "
        << kg(w.arrived) << ") · salió " << kg(c.out_kcal) << " kg (comido " << kg(w.eaten) << ", echado a perder "
        << kg(w.lost_storage) << ", fiestas " << kg(w.feasts) << ", con quien se fue " << kg(w.departed) << ")\n";
    if (w.harvested > 0) out << " Siega: +" << kg(w.harvested) << " kg (no entra en lo que baja o sube al día)\n";
    const std::int64_t per_day = castro.per_day;
    out << " Al día: " << (per_day < 0 ? "−" : per_day > 0 ? "+" : "") << (per_day < 0 ? -per_day : per_day) << " kg · ";
    if (c.runs_out < 0) {
        out << "no baja.\n";
    } else if (c.reaches_harvest) {
        out << "la comida llega a " << harvest << ".\n";
    } else {
        out << "la comida se acaba " << part_of_month(world_, c.runs_out) << "; " << harvest << ", "
            << part_of_month(world_, c.harvest_day) << ".\n";
    }
    if (options_.details) {
        out << " (--pruebas) almacenes " << c.stores << " kcal; entró " << c.in_kcal << ", salió " << c.out_kcal
            << " kcal en " << c.arrow_days << " días; se acaba el día " << c.runs_out << " (hoy " << world_.days_elapsed()
            << ", la siega el " << c.harvest_day << ")\n";
    }
}

void TextGame::larder_card(const LarderHouse& house, std::ostream& out) const {
    const LarderData& d = larder_->data();
    const Fixed hy = d.params.hysteresis;
    const bool exact = vida() || options_.details;
    std::int32_t trust = 100;
    if (!exact) {
        trust = 50;
        for (const auto& [id, t] : larder_->trusts(world_)) {
            if (id == house.house) trust = t;
        }
    }
    const Fixed shift = larder_->range_draw(world_, house.house);
    const auto see = [&](std::int64_t kg, std::int64_t almost) {
        Seen s = larder_rules::see_amount(d, kStep, kg, trust, shift, almost);
        if (exact) {
            s.how = kg < almost ? kAlmostNothing : kExact;
            s.value = kg;
        }
        return s;
    };
    const std::string title = "CASA DE " + upper(larder_house_name(house));
    out << title << " · " << house.members.size() << (house.members.size() == 1 ? " persona" : " personas");
    if (vida()) {
        out << " · tu casa\n";
    } else if (options_.details) {
        out << " · (--pruebas: exacto; confía en ti " << trust << ")\n";
    } else {
        const char* word = assembly_ != nullptr ? assembly_->data().trust_word(trust) : "";
        out << " · confía en ti: " << word << " (" << precision_words(trust, d) << ")\n";
    }

    // Food. P1200: «Comida» is the food in real kilos, without acorns or seed
    // (the sum of «de qué»); P1211: lo justo, el margen, the bar and the
    // arrow in the same kilos, with the house's factor (what the acorns do
    // not cover), so that comparing what is seen says what the light says.
    const std::int64_t q = larder_->food_kg(house);
    const std::int64_t just = larder_->just_kg(house);
    const std::int64_t margin = larder_->margin_kg(house);
    Seen food = see(q, d.params.almost_nothing_kg);
    // P1293: with almost nothing stored, «vive al día» unless it is red.
    const FoodVerdict verdict = food_verdict(house, trust, exact, true);
    const std::uint8_t fc = verdict.colour;
    food.known_colour = verdict.known;
    out << " Comida     " << pad(verdict.almost && verdict.colour != kRed ? verdict.cell : kg_text(food), 22);
    if (food.how != kRange) out << bar(food.how == kAlmostNothing ? 0 : food.value, just, margin) << "  ";
    out << state_word(verdict.state, verdict.known);
    // P1440 (§2.5, 3): a word the figures said already pass, kept by the
    // hysteresis or the hold, says so (it replaces the «(aún justo)» of P1228).
    if (verdict.still) out << " (aún " << state_lower(verdict.state) << ")";
    (void)fc;
    if (house.arrow_days > 0) {
        const std::int64_t per_day_kcal = house.arrow_kcal / house.arrow_days;
        const std::int64_t size = larder_->real_kg(house, per_day_kcal < 0 ? -per_day_kcal : per_day_kcal);
        const LarderStep& step = d.steps[kStep];
        std::string arrow;
        if (size < 1) {
            arrow = "se mantiene";
        } else if (!exact && trust < step.one_digit) {
            arrow = per_day_kcal < 0 ? "baja" : "sube";
        } else {
            const std::int64_t shown = exact ? size : larder_rules::round_digits(size, trust >= step.two_digits ? 2 : 1);
            arrow = std::string(per_day_kcal < 0 ? "baja " : "sube ") + (exact || shown < 10 ? "" : "unos ") + std::to_string(shown) +
                    " kg al día";
        }
        out << "   " << arrow;
    } else {
        out << "   (aún no se sabe si baja o sube: " << house.history << (house.history == 1 ? " día" : " días") << " de cuentas)";
    }
    // P1292: the one measure of every screen, not the days of the arrow.
    if (verdict.colour != kNoColour && !(verdict.almost && verdict.colour != kRed)) out << " · " << food_verdict_words(verdict);
    out << "\n";
    // P1440 (§2.5, 2): the rayas said keep the order of the exact ones.
    const LarderSystem::SaidFood said = larder_->said_food(world_, house, trust, exact);
    Seen sj = said.lines[1];
    Seen sm = said.lines[2];
    (void)just;
    // P1015 (Iria, §15.16): what the beans and millets in the ground give by
    // the low count, with the rounding of lo justo; not when the card hides
    // the kilos with «?» or when it is below «casi nada». In the house's kilos (P1211).
    const std::int64_t floor_kg = larder_->real_kg(house, house.sown_floor);
    // E2b (P1065): the milk and the meat to come, by the low count; without
    // kilos (P1215: they are not kilos of grain nor of milk).
    const std::int64_t herd_kg = larder_->real_kg(house, house.expected_milk + house.expected_meat);
    const bool crops_said = house.sown_crops != 0 && floor_kg >= d.params.almost_nothing_kg && food.known_colour;
    const bool herd_said = herd_kg >= d.params.almost_nothing_kg && food.known_colour;
    // Iria (E2c-1): what covers lo justo outside «Comida» is named, the milk too.
    std::vector<std::string> covers;
    if (house.acorns > 0 && larder_->kg_of_acorns(house.acorns) >= 1) covers.emplace_back("la bellota");
    if (house.need_day > 0 && house.classes[food_code::kClassMilk] * 2 >= house.need_day) covers.emplace_back("la leche");
    if (house.need_day > 0 && house.classes[food_code::kClassWild] * 2 >= house.need_day) covers.emplace_back("lo del monte");
    std::string acorn_note;
    for (std::size_t i = 0; i < covers.size(); ++i) {
        acorn_note += (i == 0 ? " (" : i + 1 == covers.size() ? " y " : ", ") + covers[i];
    }
    if (!covers.empty()) acorn_note += covers.size() == 1 ? " ya cuenta)" : " ya cuentan)";
    if (crops_said || herd_said) {
        out << "            lo justo: " << kg_text(sj) << acorn_note << " hasta " << harvest_words(world_.days_elapsed()) << ", ya "
            << (crops_said ? "descontados " : "descontado ");
        if (crops_said) {
            Seen sf = see(floor_kg, 0);
            const unsigned crops = house.sown_crops;
            const bool one = (crops & (crops - 1U)) == 0 && crops != (1U << food_code::kBean);
            out << kg_text(sf) << " que " << (one ? "dará" : "darán") << " por lo bajo " << crop_list_article(house.sown_crops)
                << " del campo";
        }
        if (herd_said) {
            const bool milk = larder_->kg_of(house.expected_milk) >= 1;
            const bool meat = larder_->kg_of(house.expected_meat) >= 1;
            const char* what = milk && meat ? "la leche y la carne" : milk ? "la leche" : "la carne";
            out << (crops_said ? " y " : "") << "lo que " << (milk && meat ? "darán " : "dará ") << what;
        }
        out << " · el margen: " << kg_text(sm) << "\n";
    } else {
        out << "            lo justo: " << kg_text(sj) << acorn_note << " (hasta " << harvest_words(world_.days_elapsed()) << ", en " << house.days_to_harvest
            << " días) · el margen: " << kg_text(sm) << "\n";
    }

    // E2a (§16.5): what the food is, one class after another, in kilos; the
    // milk and the wild food together, in days of the house.
    {
        static constexpr const char* kClassName[food_code::kClassMeat + 1] = {"escanda", "cebada", "mijo", "panizo", "habas", "carne"};
        std::string kinds;
        for (std::size_t k = 0; k <= food_code::kClassMeat; ++k) {
            const std::int64_t kg = larder_->class_kg(house, k);
            if (kg < 1) continue;
            kinds += std::string(kinds.empty() ? "" : " · ") + kClassName[k] + " " + kg_text(see(kg, 1));
        }
        const std::int64_t fresh = house.classes[food_code::kClassMilk] + house.classes[food_code::kClassWild];
        if (house.need_day > 0 && fresh >= house.need_day) {
            const bool milk = house.classes[food_code::kClassMilk] >= house.need_day;
            const bool wild = house.classes[food_code::kClassWild] >= house.need_day;
            const char* what = milk && wild ? "leche y lo del monte" : milk ? "leche" : wild ? "lo del monte" : "leche y lo del monte";
            const std::int64_t days = fresh / house.need_day;
            // B4: «para un día».
            kinds += std::string(kinds.empty() ? "" : " · ") + what + ": para " +
                     (days == 1 ? std::string("un día") : (exact ? "" : "unos ") + std::to_string(days) + " días");
        }
        if (!kinds.empty()) out << "            de qué: " << kinds << "\n";
    }
    // E2b (§16.3, P1063): each crop in the ground, its range and its word.
    for (std::size_t crop = 0; crop < food_code::kCrops; ++crop) {
        if (house.area_m2[crop] <= 0) continue;
        const HarvestForecast f = food_->harvest_forecast(world_, castro_, house.members, house.area_m2[crop], crop);
        if (!f.on) continue;
        static constexpr const char* kWord[4] = {"buena", "normal", "floja", "mala"};
        std::int64_t lo = f.kg_lo;
        std::int64_t hi = f.kg_hi;
        std::string word = kWord[std::min<std::uint8_t>(f.word, 3)];
        bool single = lo == hi;
        if (!exact) {
            const larder_rules::Range r = larder_rules::see_range(d, kStep, lo, hi, trust);
            lo = r.lo;
            hi = r.hi;
            single = r.single;
            if (!r.known_word) word = "?";
        }
        std::string name = kCrop[crop];
        name[0] = static_cast<char>(name[0] - 'a' + 'A');
        out << " " << name << " en el campo: se espera ";
        // P1203: a range that closes on one figure is «unos N kg».
        if (single) out << (exact ? "" : "unos ") << lo << " kg";
        else out << "entre " << lo << " y " << hi << " kg";
        out << " (si se siega a tiempo) · " << word << "\n";
    }

    // Seed.
    bool first = true;
    for (std::size_t crop = 0; crop < food_code::kCrops; ++crop) {
        if (((static_cast<unsigned>(house.seed_planned) >> crop) & 1U) == 0) continue;
        out << (first ? " Simiente   " : "            ") << kCrop[crop] << ": ";
        first = false;
        if (((static_cast<unsigned>(house.seed_window) >> crop) & 1U) == 0) {
            out << sown_word(crop_masculine(crop), crop == food_code::kBean) << "\n";
            continue;
        }
        // P1206 (B1-B3): kilos rounded to the nearest, «menos de 1 kg» for
        // what does not reach a kilo, and the core's light when exact.
        const std::int64_t sq = seed_kg(house.seed_g[crop]);
        const std::int64_t sjust = seed_kg(house.seed_just_g[crop]);
        const std::int64_t smargin = seed_kg(house.seed_margin_g[crop]);
        Seen seed = see(sq, d.params.almost_nothing_seed_kg);
        const std::uint8_t ss = seed_state(house, crop, seed, exact, hy);
        out << seed_amount(house.seed_g[crop], seed, false) << " ";
        if (seed.how != kRange && house.seed_g[crop] >= 1000 && house.seed_just_g[crop] >= 1000) {
            out << bar(seed.how == kAlmostNothing ? 0 : seed.value, sjust, smargin) << " ";
        }
        const FoodParams& fp = food_->data().params;
        const std::int32_t sow = crop == food_code::kBean ? fp.day_sow_beans
                                 : crop == food_code::kMillet || crop == food_code::kFoxtail ? fp.day_sow_millets
                                                                                             : fp.day_sow_winter;
        const std::int32_t today_doy = world_.date().day_of_year;
        const std::int64_t sow_day = world_.days_elapsed() + (sow - today_doy + kDaysPerYear) % kDaysPerYear;
        out << state_word(ss, seed.known_colour);
        // P1017 (Iria, §15.16) and P1204: the seed that comes out of the house's food.
        if ((static_cast<unsigned>(house.seed_covered) >> crop) & 1U) {
            const std::int64_t short_g = house.seed_short_g[crop];
            const std::int64_t kg = seed_kg(short_g);
            if (short_g < 1000) {
                out << " · falta menos de un kilo; saldrá de su comida";
            } else if (!exact && kg < 10) {
                // Iria, E1c final: a few kilos told exactly under rounded
                // figures («unos 30 … lo justo: unos 40 … falta 1 kg») reads
                // as a contradiction and is more precise than the card.
                out << " · falta poco; saldrá de su comida";
            } else if (kg == 1) {
                out << " · falta 1 kg; saldrá de su comida";
            } else {
                const LarderStep& step = d.steps[kStep];
                const std::int64_t shown = exact ? kg : larder_rules::round_digits(kg, trust >= step.two_digits ? 2 : 1);
                out << " · faltan " << (exact ? "" : "unos ") << shown << " kg; saldrán de su comida";
            }
        }
        // B2: lo justo below a kilo is «menos de 1 kg».
        Seen just_seen = see(sjust, 0);
        // Iria (D1) and P1440 (§2.5, 2): never the same figure below it, never above the amount it passes.
        larder_rules::line_in_order(just_seen, seed, ss >= kEnough);
        const std::string just_text = house.seed_just_g[crop] > 0 && house.seed_just_g[crop] < 1000 ? std::string("menos de 1 kg")
                                                                                                       : kg_text(just_seen);
        out << "  (lo justo: " << just_text << "; siembra: " << part_of_month(world_, sow_day) << ")\n";
    }

    // Herd.
    std::vector<std::string> herd;
    for (std::size_t k = 0; k < food_code::kSpecies; ++k) {
        if (house.heads[k].raw() == 0) continue;
        const std::int64_t n = house.heads[k].round_int();
        const Seen heads = exact ? Seen{kExact, n, 0, 0, true} : larder_rules::see_heads(d, kStep, n, trust);
        std::string item = std::string(heads.how == kRange || n != 1 ? kMany[k] : kOne[k]) + " " +
                           (heads.how == kRange ? std::to_string(heads.lo) + "–" + std::to_string(heads.hi) : std::to_string(n));
        // Despensa v2 (P1364): the state of the species, in its word.
        const std::uint8_t st = house.state[kHerdFirst + k];
        if (st != kNoState) item += " (" + state_lower(st) + ")";
        herd.push_back(item);
    }
    if (!herd.empty()) {
        out << " Ganado     ";
        for (std::size_t i = 0; i < herd.size(); ++i) out << (i == 0 ? "" : " · ") << herd[i];
        out << "\n";
    }

    // Acorns, in kilos (E2a, §16.7) and in days or weeks of the house (§15.4).
    if (house.need_day > 0 && (house.acorns > 0 || house.acorn_weeks > 0)) {
        const std::int64_t days = house.acorns / house.need_day;
        out << " Bellota    ";
        if (days == 0) {
            out << "casi nada";
        } else {
            // P1292: in days, as the report.
            out << kg_text(see(larder_->kg_of_acorns(house.acorns), 1)) << ", para "
                << (days == 1 ? std::string("un día") : (exact ? "" : "unos ") + std::to_string(exact ? days : larder_rules::round_digits(days, 2)) + " días");
        }
        if (house.acorn_weeks > 0) out << " (la norma pide " << house.acorn_weeks * 7 << " días)";
        out << "\n";
    }
    if (house.reserve > 0 && house.need_day > 0) {
        out << " Reserva apartada: " << house.reserve / house.need_day << " días de la casa (" << larder_->kg_of(house.reserve)
            << " kg)\n";
    }

    // The last weeks (§15.6) and the harvest apart (§15.5).
    const LarderSystem::Timeline line = larder_->timeline(castro_, house.house);
    if (line.weeks.size() > 1) {
        out << " Últimas " << line.weeks.size() << " semanas: ";
        for (std::size_t i = 0; i < line.weeks.size(); ++i) {
            const Seen w = see(larder_->kg_of(line.weeks[i]), 0);
            out << (i == 0 ? "" : " · ") << (w.how == kRange ? std::to_string(w.lo) + "–" + std::to_string(w.hi) : std::to_string(w.value));
        }
        out << " kg\n";
    }
    if (line.harvest_in > 0) out << " Siega: +" << see(larder_->kg_of(line.harvest_in), 0).shown() << " kg (no entra en lo que baja o sube al día)\n";
    // E2d (§16.5): what it owes and what it is owed, as the house tells it.
    for (const std::string& l : debt_card_lines(house.members, trust)) out << " " << l << "\n";
    // E3b (§17.6): what it gave this year by trade.
    for (const std::string& l : trade_card_lines(house.members, trust)) out << " " << l << "\n";

    if (options_.details) {
        out << " (--pruebas) por clase (kcal):";
        for (std::size_t k = 0; k < food_code::kClasses; ++k) out << " " << house.classes[k];
        out << " (escanda, cebada, mijo, panizo, habas, carne, leche, del monte)\n";
        out << " (--pruebas) comida " << house.food << " kcal (bellota " << house.acorns << "); lo justo " << house.food_just
            << ", el margen " << house.food_margin << " kcal; necesidad " << house.need_day << " kcal/día; ración "
            << house.ration_pct << " %; días hasta la siega " << house.days_to_harvest << "\n";
        out << " (--pruebas) leche y carne previstas hasta la siega, por lo bajo: " << house.expected_milk << " y "
            << house.expected_meat << " kcal\n";
        out << " (--pruebas) lo sembrado por lo bajo, descontado de lo justo: " << house.sown_floor << " kcal ("
            << larder_->kg_of(house.sown_floor) << " kg"
            << (house.sown_crops != 0 ? ", " + crop_list(house.sown_crops) : std::string()) << ")\n";
        out << " (--pruebas) rayas de la comida (kcal): C " << house.food_short << (house.ration_short ? " (escasez por ración)" : "")
            << ", J " << house.food_just << ", M " << house.food_margin << ", S " << house.food_spare << "; estado "
            << state_lower(house.state[kFood]) << ", sin histéresis "
            << state_lower(larder_rules::state(house.food, house.lines[kFood], kNoState, hy)) << ", ayer "
            << state_lower(house.previous_state[kFood]) << "\n";
        out << " (--pruebas) color comida con histéresis " << colour_word(house.colour[kFood]) << ", sin ella "
            << colour_word(larder_rules::colour(house.food, house.food_just, house.food_margin, kNoColour, hy)) << ", ayer "
            << colour_word(house.previous[kFood]) << "; flecha " << house.arrow_kcal << " kcal en " << house.arrow_days
            << " días; horquilla: desvío " << shift.to_double() << " (centro × " << (Fixed::one() + d.params.range_shift * shift).to_double()
            << ")\n";
        for (std::size_t crop = 0; crop < food_code::kCrops; ++crop) {
            if (((static_cast<unsigned>(house.seed_window) >> crop) & 1U) == 0) continue;
            out << " (--pruebas) simiente de " << kCrop[crop] << ": " << house.seed_g[crop] << " g, lo justo " << house.seed_just_g[crop]
                << " g (" << house.planned_ha[crop].to_double() << " ha), el margen " << house.seed_margin_g[crop] << " g; falta "
                << house.seed_short_g[crop] << " g"
                << (((static_cast<unsigned>(house.seed_covered) >> crop) & 1U) != 0 ? " (sale de su comida: ámbar como mucho)" : "")
                << "\n";
        }
        for (std::size_t k = 0; k < food_code::kSpecies; ++k) {
            if (house.herd_per_mille[k] >= 0) {
                out << " (--pruebas) " << kMany[k] << ": " << house.herd_per_mille[k] << " ‰ del nivel del castro por boca\n";
            }
        }
    }
}

// ---- Despensa v2, D3-D4 (despensa-v2.md §3-§5.1, P1374-P1381): the cards of
// the castro, a category open, the charts in the text (A, B as the category's
// bars, D the castro in conjunction) and the month that comes.

namespace {

// The categories by the word typed (the ids of despensa.json; «leña» with or without the tilde).
std::optional<std::uint8_t> category_of(std::string_view word) {
    const std::string w = lower(word);
    if (w == "comida") return kCatFood;
    if (w == "simiente") return kCatSeed;
    if (w == "ganado") return kCatHerd;
    if (w == "lena" || w == "leña" || w == "leñera" || w == "lenera") return kCatWood;
    if (w == "obra") return kCatWorks;
    return std::nullopt;
}

constexpr const char* kRoman[12] = {"I", "II", "III", "IV", "V", "VI", "VII", "VIII", "IX", "X", "XI", "XII"};

// «7-III»: the day and the month of a world day (the charts' left column).
std::string short_date(const World& world, std::int64_t day) {
    const std::int32_t doy = date_from_days(world.config().start_year, day).day_of_year;
    return std::to_string(day_of_month(doy)) + "-" + kRoman[month_of(doy)];
}

// The first letter of a state in the castro's chart (§4.3 bis; provisional).
char state_letter(std::uint8_t state) {
    static constexpr char kLetter[kStates] = {'.', 'E', 'J', 'S', 'A', 'O'};
    return state < kStates ? kLetter[state] : '.';
}

// The worst state of the things [first, last) of a point (kNoState: none has one).
std::uint8_t worst_of(const std::array<std::uint8_t, kThings>& states, std::size_t first, std::size_t last) {
    std::uint8_t worst = kNoState;
    for (std::size_t t = first; t < last; ++t) {
        if (states[t] != kNoState && (worst == kNoState || states[t] < worst)) worst = states[t];
    }
    return worst;
}

std::uint8_t category_state(const std::array<std::uint8_t, kThings>& states, std::uint8_t cat) {
    if (cat == kCatSeed) return worst_of(states, kSeedFirst, kHerdFirst);
    if (cat == kCatHerd) return worst_of(states, kHerdFirst, kThings);
    return states[kFood];
}

// A bar of `width` characters: '#' up to `value`, '~' from there up to `upto` (the month that comes).
std::string chart_bar(std::int64_t value, std::int64_t upto, std::int64_t top, std::size_t width) {
    const auto cells = [&](std::int64_t v) {
        return top > 0 ? static_cast<std::size_t>(std::clamp<std::int64_t>(v * static_cast<std::int64_t>(width) / top, 0,
                                                                            static_cast<std::int64_t>(width)))
                       : std::size_t{0};
    };
    const std::size_t a = cells(value);
    const std::size_t b = std::max(a, cells(upto));
    return std::string(a, '#') + std::string(b - a, '~') + std::string(width - b, ' ');
}

}  // namespace

// The kilos of a point of a house's history: its food in real kilos (P1200)
// and its acorns, from that day's classes (P1212); the kcal they stand for.
TextGame::PointKg TextGame::point_kg(const LarderPoint& p) const {
    PointKg out;
    const LarderData& d = larder_->data();
    std::int64_t grams = 0;
    std::int64_t kcal = 0;
    for (std::size_t c = 0; c <= food_code::kClassMeat; ++c) {
        const std::int64_t per = larder_->kcal_per_kg(c);
        const std::int64_t k = std::max<std::int64_t>(0, p.classes[c]) * LarderPoint::kKcal;
        if (per > 0) grams += k * 1000 / per;
        kcal += k;
    }
    if (d.params.kcal_kg_acorn > 0) grams += p.acorns * LarderPoint::kKcal * 1000 / d.params.kcal_kg_acorn;
    kcal += p.acorns * LarderPoint::kKcal;
    out.grams = grams;
    out.kcal = kcal;
    return out;
}

// kcal to kilos with a factor of grams over kcal (the grain's kcal_por_kg without one).
std::int64_t TextGame::kg_by(std::int64_t kcal, const PointKg& factor) const {
    if (kcal <= 0) return 0;
    if (factor.kcal <= 0 || factor.grams <= 0) return larder_->kg_of(kcal);
    return (food_classes::mul_div(kcal, factor.grams, factor.kcal) + 500) / 1000;
}

// The house-days that make the castro's chart: every line's points by day
// (the weekly ones, and today's from the daily history).
std::map<std::int64_t, std::vector<std::pair<const LarderLine*, const LarderPoint*>>> TextGame::larder_points(
    std::int64_t from) const {
    std::map<std::int64_t, std::vector<std::pair<const LarderLine*, const LarderPoint*>>> by_day;
    const std::int64_t today = world_.days_elapsed();
    for (const LarderLine& line : larder_->lines(castro_)) {
        for (std::size_t i = 0; i < line.weekly.size(); ++i) {
            const LarderPoint& p = line.weekly[i];
            if (p.day >= from && p.day < today) by_day[p.day].emplace_back(&line, &p);
        }
        if (!line.daily.empty() && line.daily.back().day == today) by_day[today].emplace_back(&line, &line.daily.back());
    }
    return by_day;
}

void TextGame::larder_cards(std::ostream& out) const {
    const LarderCastro& c = *larder_->castro(castro_);
    const LarderData& d = larder_->data();
    const Date date = world_.date();
    const std::map<PersonId, std::int32_t> trust = larder_trust();
    const std::string title = "DESPENSA DE " + upper(settlement_name(castro_));
    out << pad(title + " · " + season_name_es(season_of(date.day_of_year)) + ", día " + std::to_string(day()), 60)
        << harvest_words(world_.days_elapsed()) << ": " << part_of_month(world_, c.harvest_day) << "\n";
    // Comida: the castro's state (of the sum, §2.4), its date, its kilos and the
    // arrow; under it, the houses in each state as the table counts them (DV1).
    std::array<std::int32_t, kStates> in_state{};
    for (const LarderHouse& house : larder_->houses(castro_)) {
        const auto it = trust.find(house.house);
        ++in_state[food_verdict(house, options_.details ? 100 : it != trust.end() ? it->second : 50).state];
    }
    const CastroFood food = castro_food(c);
    std::string line = food.runs_out >= 0 && !food.reaches ? "se acaba " + part_of_month(world_, food.runs_out)
                                                          : "llega a " + harvest_words(world_.days_elapsed());
    // Iria (23-12): the kilos of the table's row (what the houses' cells show, and their acorns).
    bool seen_exact = true;
    const std::int64_t seen_kg = larder_seen_kg(seen_exact) + food.acorn_kg;
    line += seen_exact ? " · " + std::to_string(seen_kg) + " kg" : " · unos " + std::to_string(larder_rules::round_digits(seen_kg, 2)) + " kg";
    if (food.arrow) {
        const std::int64_t per = food.per_day < 0 ? -food.per_day : food.per_day;
        line += per < 1 ? std::string(" · se mantiene")
                        : std::string(food.per_day < 0 ? " · baja " : " · sube ") + (per < 10 ? "" : "unos ") +
                              std::to_string(larder_rules::round_digits(per, 2)) + " kg al día";
    }
    out << " " << pad("Comida", 11) << pad(state_word(c.state[kFood]), 18) << line << "\n";
    out << " " << pad("", 11) << "casas:";
    for (std::uint8_t st = kScarce; st < kStates; ++st) out << (st == kScarce ? " " : " · ") << state_lower(st) << " " << in_state[st];
    out << "\n";
    // Simiente: the worst crop in its window, and each crop with its houses short.
    {
        const std::uint8_t worst = worst_of(c.state, kSeedFirst, kHerdFirst);
        std::vector<std::string> parts;
        for (std::size_t crop = 0; crop < food_code::kCrops; ++crop) {
            const std::size_t t = kSeedFirst + crop;
            if (c.state[t] == kNoState) continue;
            std::int32_t covered = 0;
            std::int32_t short_of = 0;
            for (const LarderHouse& house : larder_->houses(castro_)) {
                if (((static_cast<unsigned>(house.seed_window) >> crop) & 1U) == 0) continue;
                covered += ((static_cast<unsigned>(house.seed_covered) >> crop) & 1U) != 0 ? 1 : 0;
                short_of += house.state[t] == kScarce ? 1 : 0;
            }
            std::string part = std::string(kCrop[crop]) + " " + state_lower(c.state[t]);
            if (short_of > 0) part += " (" + std::to_string(short_of) + (short_of == 1 ? " casa sin bastante)" : " casas sin bastante)");
            else if (covered > 0) {
                part += " (" + std::to_string(covered) + (covered == 1 ? " casa sacará lo que falta de su comida)"
                                                                       : " casas sacarán lo que falta de su comida)");
            }
            parts.push_back(part);
        }
        std::string text;
        for (const std::string& p : parts) text += (text.empty() ? "" : " · ") + p;
        out << " " << pad("Simiente", 11) << pad(worst == kNoState ? "—" : state_word(worst), 18)
            << (text.empty() ? std::string("sembrada; la siguiente, tras la siega") : text) << "\n";
    }
    // Ganado: the worst species of the castro and the heads of each.
    {
        std::array<Fixed, food_code::kSpecies> heads{};
        for (const LarderHouse& house : larder_->houses(castro_)) {
            for (std::size_t k = 0; k < food_code::kSpecies; ++k) heads[k] += house.heads[k];
        }
        std::string text;
        for (std::size_t k = 0; k < food_code::kSpecies; ++k) {
            const std::int64_t n = heads[k].round_int();
            if (n <= 0) continue;
            text += std::string(text.empty() ? "" : " · ") + std::to_string(n) + " " + (n == 1 ? kOne[k] : kMany[k]);
        }
        out << " " << pad("Ganado", 11) << pad(c.herd_state == kNoState ? "—" : state_word(c.herd_state), 18)
            << (text.empty() ? std::string("ninguno") : text) << "\n";
    }
    // Leña and Obra, the commons (P1365, P1366).
    if (c.wood_days >= 0) {
        out << " " << pad("Leña", 11) << pad(state_word(c.wood_state), 18)
            << (c.wood_state == kSpare ? std::string("nadie tiene que ir a por leña · ") : std::string())
            << (c.wood_days == 0 ? std::string("la leñera, vacía")
                                 : "para " + (c.wood_days == 1 ? std::string("un día") : std::to_string(c.wood_days) + " días"))
            << "\n";
    }
    {
        const std::int64_t loads = larder_rules::pile_loads(c.stone);
        std::string text = "piedra y barro: " + std::to_string(loads) + (loads == 1 ? " carga" : " cargas");
        if (c.stone_state == kNoState) text += " · ninguna obra pide piedra";
        else if (c.stone_stopped) text += " · hay obra parada por falta de material";
        out << " " << pad("Obra", 11) << pad(c.stone_state == kNoState ? "—" : state_word(c.stone_state), 18) << text << "\n";
    }
    (void)d;
    out << " «despensa comida» para abrirla · «despensa <casa>» para una casa · «despensa tabla» para verlo todo · «grafica comida» para ver "
           "cómo va\n";
}

bool TextGame::larder_category(std::string_view word, std::ostream& out) const {
    const std::optional<std::uint8_t> cat = category_of(word);
    if (!cat) return false;
    const LarderCastro& c = *larder_->castro(castro_);
    const LarderData& d = larder_->data();
    const Fixed h = d.params.hysteresis;
    const std::map<PersonId, std::int32_t> trust = larder_trust();
    const auto trust_of = [&](PersonId house) {
        const auto it = trust.find(house);
        return options_.details ? 100 : it != trust.end() ? it->second : 50;
    };
    std::string label = std::string(word);
    for (const LarderCategory& lc : d.categories) {
        if (lc.code == *cat) label = lc.label;
    }
    out << pad(upper(label) + " · " + upper(settlement_name(castro_)) + " · día " + std::to_string(day()), 60)
        << harvest_words(world_.days_elapsed()) << ": " << part_of_month(world_, c.harvest_day) << "\n";
    if (*cat == kCatWood || *cat == kCatWorks) {
        larder_commons(out);
        return true;
    }
    const std::span<const LarderHouse> houses = larder_->houses(castro_);
    if (*cat == kCatFood) {
        // What there is (§5.1): each class of the castro in kilos and how it went the last 7 days.
        std::array<std::int64_t, food_code::kClasses> now{};
        std::int64_t acorns = 0;
        std::int64_t need = 0;
        for (const LarderHouse& house : houses) {
            for (std::size_t k = 0; k < food_code::kClasses; ++k) now[k] += house.classes[k];
            acorns += house.acorns;
            need += house.need_day;
        }
        std::array<std::int64_t, food_code::kClasses> before{};
        bool have_before = false;
        const std::int64_t week_ago = world_.days_elapsed() - 7;
        for (const LarderLine& line : larder_->lines(castro_)) {
            for (std::size_t i = 0; i < line.daily.size(); ++i) {
                const LarderPoint& p = line.daily[i];
                if (p.day != week_ago) continue;
                have_before = true;
                for (std::size_t k = 0; k < food_code::kClasses; ++k) before[k] += p.classes[k] * LarderPoint::kKcal;
            }
        }
        static constexpr const char* kClassName[food_code::kClassMeat + 1] = {"escanda", "cebada", "mijo", "panizo", "habas", "carne"};
        out << " " << pad("Qué hay", 20) << pad("Cantidad", 16) << "Va\n";
        for (std::size_t k = 0; k <= food_code::kClassMeat; ++k) {
            const std::int64_t kg = larder_->kg_of_class(k, now[k]);
            if (kg < 1) continue;
            std::string goes;
            if (have_before) {
                const std::int64_t per = larder_->kg_of_class(k, (now[k] > before[k] ? now[k] - before[k] : before[k] - now[k]) / 7);
                goes = per < 1 ? std::string("se mantiene")
                               : std::string(now[k] < before[k] ? "baja " : "sube ") + (per < 10 ? "" : "unos ") +
                                     std::to_string(larder_rules::round_digits(per, 2)) + " kg al día";
            }
            out << " " << pad(kClassName[k], 20) << pad("unos " + std::to_string(larder_rules::round_digits(kg, 2)) + " kg", 16) << goes << "\n";
        }
        if (need > 0) {
            const std::int64_t milk = now[food_code::kClassMilk] / need;
            const std::int64_t wild = now[food_code::kClassWild] / need;
            if (milk > 0 || wild > 0) {
                out << " " << pad("leche · del monte", 20)
                    << (milk == 1 ? std::string("un día") : std::to_string(milk) + " días") << " · "
                    << (wild == 1 ? std::string("un día") : std::to_string(wild) + " días") << "\n";
            }
            if (acorns > 0) {
                const std::int64_t weeks = acorns / (need * 7);
                out << " " << pad("bellota", 20) << "unos " << larder_rules::round_digits(larder_->kg_of_acorns(acorns), 2) << " kg";
                out << (weeks >= 1 ? ", para " + (weeks == 1 ? std::string("una semana") : std::to_string(weeks) + " semanas") : std::string());
                if (!houses.empty() && houses.front().acorn_weeks > 0) {
                    const auto norm = houses.front().acorn_weeks;
                    out << "  (la norma pide " << (norm == 1 ? std::string("una semana") : std::to_string(norm) + " semanas") << ")";
                }
                out << "\n";
            }
            if (c.reserve > 0) out << " " << pad("reserva apartada", 20) << c.reserve / need << " días  (solo con la asamblea)\n";
        }
        // By house (§4.3): the bar at the same scale of kilos for all, with its two marks.
        out << " Por casa, en kg            | lo justo   : el margen\n";
        struct Row {
            std::uint8_t state;
            std::int64_t kg;
            std::string text;
        };
        std::vector<Row> rows;
        std::int64_t top = 1;
        for (const LarderHouse& house : houses) top = std::max({top, larder_->food_kg(house), larder_->margin_kg(house)});
        for (const LarderHouse& house : houses) {
            const std::int32_t t = trust_of(house.house);
            const FoodVerdict v = food_verdict(house, t);
            const std::string name = larder_house_name(house) + " (" + std::to_string(house.members.size()) + ")";
            std::string text = " " + pad(name, 18) + pad(state_word(v.state, v.known), 19) + pad(v.cell, 24);
            if (v.known && !v.almost) {
                const std::int64_t kg = larder_->food_kg(house);
                constexpr std::size_t kWidth = 30;
                std::string b = chart_bar(kg, kg, top, kWidth);
                const auto mark = [&](std::int64_t at, char ch) {
                    const auto i = static_cast<std::size_t>(std::clamp<std::int64_t>(at * static_cast<std::int64_t>(kWidth) / top, 0,
                                                                                     static_cast<std::int64_t>(kWidth) - 1));
                    b[i] = ch;
                };
                mark(larder_->just_kg(house), '|');
                mark(larder_->margin_kg(house), ':');
                text += b;
            } else if (!v.known) {
                text += "(no te lo cuentan todo)";
            }
            rows.push_back(Row{v.state, larder_->food_kg(house), text});
        }
        std::stable_sort(rows.begin(), rows.end(), [](const Row& a, const Row& b) { return a.state != b.state ? a.state < b.state : a.kg < b.kg; });
        for (const Row& r : rows) out << r.text << "\n";
        out << " «grafica comida» para ver cómo va · «grafica castro» para el castro en conjunto\n";
        return true;
    }
    if (*cat == kCatSeed) {
        out << " " << pad("Qué hay", 20) << pad("Cantidad", 16) << "Estado del castro\n";
        for (std::size_t crop = 0; crop < food_code::kCrops; ++crop) {
            const std::size_t t = kSeedFirst + crop;
            std::int64_t g = 0;
            for (const LarderHouse& house : houses) g += house.seed_g[crop];
            bool sown = false;
            for (const LarderHouse& house : houses) sown = sown || house.area_m2[crop] > 0;
            if (c.state[t] == kNoState && g <= 0 && !sown) continue;
            out << " " << pad(kCrop[crop], 20) << pad(g > 0 ? "unos " + std::to_string(larder_rules::round_digits(seed_kg(g), 2)) + " kg" : std::string("—"), 16)
                << (c.state[t] == kNoState ? std::string(sown_word(crop_masculine(crop), crop == food_code::kBean)) : state_word(c.state[t]))
                << "\n";
        }
        out << " Por casa\n";
        for (const LarderHouse& house : houses) {
            const std::int32_t t = trust_of(house.house);
            const Fixed shift = larder_->range_draw(world_, house.house);
            std::string text;
            for (std::size_t crop = 0; crop < food_code::kCrops; ++crop) {
                if (((static_cast<unsigned>(house.seed_planned) >> crop) & 1U) == 0) continue;
                if (((static_cast<unsigned>(house.seed_window) >> crop) & 1U) == 0) {
                    text += (text.empty() ? "" : " · ") + std::string(kCrop[crop]) + " " +
                            sown_word(crop_masculine(crop), crop == food_code::kBean);
                    continue;
                }
                Seen seed = larder_rules::see_amount(d, kStep, seed_kg(house.seed_g[crop]), t, shift, d.params.almost_nothing_seed_kg);
                if (options_.details) {
                    seed.how = kExact;
                    seed.value = seed_kg(house.seed_g[crop]);
                }
                const std::uint8_t ss = seed_state(house, crop, seed, options_.details, h);
                text += (text.empty() ? "" : " · ") + std::string(kCrop[crop]) + " " + seed_amount(house.seed_g[crop], seed, true) + " " +
                        state_word(ss, seed.known_colour);
            }
            out << " " << pad(larder_house_name(house) + " (" + std::to_string(house.members.size()) + ")", 18)
                << (text.empty() ? std::string("—") : text) << "\n";
        }
        return true;
    }
    // Ganado.
    out << " Por casa (vacas · ovejas · cabras · cerdos)\n";
    for (const LarderHouse& house : houses) {
        const std::int32_t t = trust_of(house.house);
        std::string text;
        bool known = true;
        for (std::size_t k = 0; k < food_code::kSpecies; ++k) {
            const Seen heads = larder_rules::see_heads(d, kStep, house.heads[k].round_int(), t);
            text += std::string(k == 0 ? "" : " · ") +
                    (house.heads[k].raw() == 0 ? std::string("—")
                     : heads.how == kRange   ? std::to_string(heads.lo) + "–" + std::to_string(heads.hi)
                                             : std::to_string(heads.value));
            known = known && heads.how != kRange;
        }
        out << " " << pad(larder_house_name(house) + " (" + std::to_string(house.members.size()) + ")", 18) << pad(text, 24)
            << state_word(herd_worst(house), known) << "\n";
    }
    return true;
}

void TextGame::larder_chart(std::span<const std::string_view> words, std::ostream& out) const {
    if (larder_ == nullptr || food_ == nullptr || !food_->enabled_for(castro_) || !larder_->enabled_for(castro_) ||
        larder_->castro(castro_) == nullptr || vida()) {
        out << "La despensa aún no tiene nada que enseñar.\n";
        return;
    }
    // grafica <comida|castro> [casa] [mes|estacion|anio] [sin-prevision] [por-persona|dias]
    std::string what = words.empty() ? std::string("comida") : lower(words[0]);
    std::int64_t span = 30;
    std::string span_words = "el último mes";
    bool forecast = true;
    std::uint8_t unit = 0;  // 0 kg, 1 per person, 2 days of food
    std::optional<std::uint8_t> cat;
    std::string typed;
    for (std::size_t i = 1; i < words.size(); ++i) {
        const std::string w = lower(words[i]);
        if (w == "mes") {
            span = 30;
            span_words = "el último mes";
        } else if (w == "estacion" || w == "estación") {
            span = 91;
            span_words = "la última estación";
        } else if (w == "anio" || w == "año") {
            span = 365;
            span_words = "el último año";
        } else if (w == "sin-prevision" || w == "sin-previsión") {
            forecast = false;
        } else if (w == "por-persona") {
            unit = 1;
        } else if (w == "dias" || w == "días") {
            unit = 2;
        } else if (what == "castro" && !cat && category_of(w)) {
            cat = category_of(w);
        } else {
            typed += (typed.empty() ? "" : " ") + std::string(words[i]);
        }
    }
    const std::int64_t today = world_.days_elapsed();
    const std::int64_t from = today - span;
    if (what == "castro") {
        larder_castro_chart(cat.value_or(kCatFood), from, span_words, out);
        return;
    }
    if (what != "comida") {
        out << "Por ahora hay gráfica de «comida» (del castro o de una casa) y del castro en conjunto («grafica castro»).\n";
        return;
    }
    // One house, or the castro (the sum of its houses).
    const LarderHouse* house = nullptr;
    if (!typed.empty()) {
        for (const LarderHouse& h : larder_->houses(castro_)) {
            const PersonId head = assembly_ != nullptr ? assembly_->head_of(world_, h.members, today) : kNobody;
            if (head_name_matches(head != kNobody ? head : h.house, typed) || lower(larder_house_name(h)) == lower(typed)) house = &h;
        }
        if (house == nullptr) {
            out << "No encuentro esa casa. «grafica comida» es la del castro; «grafica comida <casa>», la de una casa.\n";
            return;
        }
    }
    const LarderLine* line = house != nullptr ? larder_->line_of(castro_, house->house) : nullptr;
    // The points: (day, kilos, rayas in kilos, state, people, need).
    struct Point {
        std::int64_t day = 0;
        std::int64_t kg = 0;
        std::array<std::int64_t, 4> lines{};
        std::uint8_t state = kNoState;
        std::int64_t people = 0;
        std::int64_t need = 0;
        bool harvest = false;
    };
    std::vector<Point> points;
    const auto sampled = [&](std::int64_t day) {
        if (day == today) return true;
        if (span <= 91) return true;  // weekly points
        // The last year: one a month (the last weekly point of each month).
        const std::int32_t m = month_of(date_from_days(world_.config().start_year, day).day_of_year);
        const std::int32_t next = month_of(date_from_days(world_.config().start_year, day + 7).day_of_year);
        return m != next && m != month_of(world_.date().day_of_year);
    };
    const auto add_points = [&](const std::vector<std::pair<const LarderLine*, const LarderPoint*>>& at, std::int64_t day) {
        Point pt;
        pt.day = day;
        PointKg sum;
        std::array<std::int64_t, 4> line_kcal{};
        for (const auto& [l, p] : at) {
            const PointKg k = point_kg(*p);
            sum.grams += k.grams;
            sum.kcal += k.kcal;
            for (std::size_t i = 0; i < 4; ++i) {
                line_kcal[i] += p->food_lines.at[i] == larder_rules::kNoLine ? 0 : p->food_lines.at[i] * LarderPoint::kKcal;
            }
            pt.people += p->people;
            pt.need += p->need_day * LarderPoint::kKcal;
            pt.harvest = pt.harvest || p->harvest;
            pt.state = p->state[kFood];
        }
        pt.kg = (sum.grams + 500) / 1000;
        for (std::size_t i = 0; i < 4; ++i) pt.lines[i] = kg_by(line_kcal[i], sum);
        points.push_back(pt);
    };
    if (line != nullptr) {
        for (std::size_t i = 0; i < line->weekly.size(); ++i) {
            const LarderPoint& p = line->weekly[i];
            if (p.day >= from && p.day < today && sampled(p.day)) add_points({{line, &p}}, p.day);
        }
        if (!line->daily.empty() && line->daily.back().day == today) add_points({{line, &line->daily.back()}}, today);
    } else {
        for (const auto& [day, at] : larder_points(from)) {
            if (sampled(day)) add_points(at, day);
        }
        // The castro's state is the one of the sum (§2.4), from its own history.
        if (const LarderCastroHistory* hist = larder_->history(castro_)) {
            for (Point& pt : points) {
                for (std::size_t i = 0; i < hist->weekly.size(); ++i) pt.state = hist->weekly[i].day == pt.day ? hist->weekly[i].state[kFood] : pt.state;
                if (!hist->daily.empty() && hist->daily.back().day == pt.day) pt.state = hist->daily.back().state[kFood];
            }
        }
    }
    if (points.empty() || points.back().day != today) {
        out << "Aún no hay cuentas de hoy: avanza un día.\n";
        return;
    }
    // What the player is told of a house (37a): its trust rounds every figure; DV1: today's word is the table's.
    const std::int32_t t = house != nullptr ? [&] {
        const std::map<PersonId, std::int32_t> tr = larder_trust();
        const auto it = tr.find(house->house);
        return options_.details ? 100 : it != tr.end() ? it->second : 50;
    }()
                                            : 100;
    if (house != nullptr) points.back().state = food_verdict(*house, t).state;
    // P1315: what is not exact goes with two significant figures at most (the
    // castro's sum too, as the cards say it); a house below two figures of
    // trust, as the table says it (one figure, or between how much and how much).
    const bool exact = options_.details;
    const bool two = house == nullptr || t >= larder_->data().steps[kStep].two_digits;
    const LarderProjection proj = forecast ? larder_->projection(world_, castro_, house != nullptr ? house->house : kNobody, kFood, 30)
                                           : LarderProjection{};
    PointKg factor;
    if (line != nullptr) {
        factor = point_kg(line->daily.back());
    } else {
        const auto today_points = larder_points(today);
        const auto at = today_points.find(today);
        for (const auto& [l, p] : at != today_points.end() ? at->second : std::vector<std::pair<const LarderLine*, const LarderPoint*>>{}) {
            const PointKg k = point_kg(*p);
            factor.grams += k.grams;
            factor.kcal += k.kcal;
        }
    }
    const auto in_unit = [&](std::int64_t kg, std::int64_t people, std::int64_t need) {
        if (unit == 1) return people > 0 ? kg / people : 0;
        if (unit == 2) {
            const std::int64_t per = need > 0 ? kg_by(need, factor) : 0;
            return per > 0 ? kg / per : 0;
        }
        return kg;
    };
    const char* unit_words = unit == 1 ? "en kg por persona" : unit == 2 ? "en días de comida" : "en kg";
    std::int64_t top = 1;
    for (const Point& pt : points) top = std::max(top, in_unit(pt.kg, pt.people, pt.need));
    std::vector<std::pair<std::int64_t, std::pair<std::int64_t, std::int64_t>>> ahead;
    if (proj.on) {
        for (const std::size_t k : {std::size_t{6}, std::size_t{13}, std::size_t{20}, std::size_t{29}}) {
            if (k >= proj.lo.size()) continue;
            const std::int64_t lo = in_unit(kg_by(proj.lo[k], factor), points.back().people, points.back().need);
            const std::int64_t hi = in_unit(kg_by(proj.hi[k], factor), points.back().people, points.back().need);
            ahead.push_back({today + static_cast<std::int64_t>(k) + 1, {lo, hi}});
            top = std::max(top, hi);
        }
    }
    const std::string who = house != nullptr ? "COMIDA DE LA CASA DE " + upper(larder_house_name(*house)) : "COMIDA DEL CASTRO";
    out << who << " · " << span_words << (proj.on ? " y el que viene" : "") << " · " << unit_words << " (con la bellota)\n";
    const auto pow10 = [](std::int64_t v) {
        std::int64_t p = 1;
        while (v >= 100) {
            v /= 10;
            p *= 10;
        }
        return p;
    };
    const auto figure = [&](std::int64_t v) {
        if (exact) return std::to_string(v);
        if (two) return std::to_string(larder_rules::round_digits(v, 2));
        const Seen s = larder_rules::see_amount(larder_->data(), kStep, v, t, larder_->range_draw(world_, house->house), 0);
        return s.how == kRange ? std::to_string(s.lo) + "–" + std::to_string(s.hi) : std::to_string(s.value);
    };
    constexpr std::size_t kWidth = 36;
    for (const Point& pt : points) {
        const std::int64_t v = in_unit(pt.kg, pt.people, pt.need);
        out << " " << pad(short_date(world_, pt.day), 8) << chart_bar(v, v, top, kWidth) << " " << pad(figure(v), 19)
            << pad(pt.day == today ? "← hoy" : pt.harvest ? "← siega" : "", 9) << state_lower(pt.state) << "\n";
    }
    if (proj.on && !ahead.empty()) {
        out << " · el mes que viene (sin contar robos, fuegos, tratos ni lo que decida la asamblea) ·\n";
        for (std::size_t i = 0; i < ahead.size(); ++i) {
            const auto& [day, band] = ahead[i];
            std::int64_t lo = band.first;
            std::int64_t hi = band.second;
            bool known = true;
            if (!exact && two) {
                // Two figures, the low end down and the high end up (it holds the exact band, P1203).
                lo = lo / pow10(lo) * pow10(lo);
                hi = (hi + pow10(hi) - 1) / pow10(hi) * pow10(hi);
            } else if (!exact) {
                const larder_rules::Range r = larder_rules::see_range(larder_->data(), kStep, lo, hi, t);
                lo = r.lo;
                hi = r.hi;
                known = r.known_word;
            }
            out << " " << pad(short_date(world_, day), 8) << chart_bar(lo, hi, top, kWidth) << " "
                << pad(std::to_string(lo) + "–" + std::to_string(hi) + (known ? "" : " ?"), 19);
            if (i + 1 == ahead.size()) {
                out << "en un mes: "
                    << (proj.state_lo == proj.state_hi ? state_lower(proj.state_lo)
                                                       : "entre " + state_lower(proj.state_lo) + " y " + state_lower(proj.state_hi));
            }
            out << "\n";
        }
    }
    const Point& now = points.back();
    if (unit == 0 && now.lines[1] > 0) {
        out << " lo justo hoy: " << (exact ? "" : "unos ") << figure(now.lines[1]) << " kg · el margen: " << (exact ? "" : "unos ")
            << figure(now.lines[2]) << " kg · sobra desde " << (exact ? "" : "unos ") << figure(now.lines[3]) << " kg\n";
    }
    if (options_.details && proj.on) {
        out << " (--pruebas) la franja a 30 días en kcal: " << proj.lo.back() << "–" << proj.hi.back() << "; rayas al final C "
            << proj.lines.at[0] << ", J " << proj.lines.at[1] << ", M " << proj.lines.at[2] << ", S " << proj.lines.at[3] << "\n";
    }
}

void TextGame::larder_castro_chart(std::uint8_t cat, std::int64_t from, const std::string& span_words, std::ostream& out) const {
    const std::int64_t today = world_.days_elapsed();
    static constexpr const char* kCatWord[3] = {"comida", "simiente", "ganado"};
    if (cat > kCatHerd) {
        out << "El castro en conjunto se ve por comida, simiente o ganado (la leña y la obra son de todos).\n";
        return;
    }
    const auto by_day = larder_points(from);
    if (by_day.empty() || by_day.rbegin()->first != today) {
        out << "Aún no hay cuentas de hoy: avanza un día.\n";
        return;
    }
    const LarderCastroHistory* hist = larder_->history(castro_);
    out << "EL CASTRO EN CONJUNTO · " << kCatWord[cat] << " · " << span_words << " · casas por estado\n";
    // Today's houses as every screen says them (DV1, DV11): the table's words.
    const std::map<PersonId, std::int32_t> trust = larder_trust();
    std::map<std::uint32_t, std::uint8_t> today_state;
    for (const LarderHouse& house : larder_->houses(castro_)) {
        const LarderLine* l = larder_->line_of(castro_, house.house);
        if (l == nullptr) continue;
        const auto it = trust.find(house.house);
        today_state[l->id] = cat == kCatFood ? food_verdict(house, options_.details ? 100 : it != trust.end() ? it->second : 50).state
                                             : category_state(house.state, cat);
    }
    const std::int64_t span = today - from;
    for (const auto& [day, at] : by_day) {
        if (span > 91 && day != today) {
            const std::int32_t m = month_of(date_from_days(world_.config().start_year, day).day_of_year);
            if (m == month_of(date_from_days(world_.config().start_year, day + 7).day_of_year) || m == month_of(world_.date().day_of_year)) continue;
        }
        std::string letters;
        for (const auto& [l, p] : at) {
            const std::uint8_t st = day == today ? today_state[l->id] : category_state(p->state, cat);
            if (st != kNoState) letters += state_letter(st);
        }
        std::sort(letters.begin(), letters.end(), [](char a, char b) {
            static constexpr std::string_view kOrder = "EJSAO";
            return kOrder.find(a) < kOrder.find(b);
        });
        std::uint8_t castro_state = kNoState;
        if (hist != nullptr) {
            for (std::size_t i = 0; i < hist->weekly.size(); ++i) {
                if (hist->weekly[i].day == day) castro_state = category_state(hist->weekly[i].state, cat);
            }
            if (!hist->daily.empty() && hist->daily.back().day == day) castro_state = category_state(hist->daily.back().state, cat);
        }
        if (cat == kCatHerd && day == today) castro_state = larder_->castro(castro_)->herd_state;
        out << " " << pad(short_date(world_, day), 9) << pad(letters, 16) << pad(state_lower(castro_state), 18)
            << (day == today ? "← hoy" : "") << "\n";
    }
    out << " (E escasez · J justo por ahora · S suficiente · A para un año malo · O sobra)\n";
    // Who pulls the total (§4.3 bis): the change of each house's holgura (what it
    // has less its lo justo) from the first day of the period to today, in kilos
    // (the food) or kilos of seed; the herd, in heads.
    const auto& first = by_day.begin()->second;
    const auto& last = by_day.rbegin()->second;
    const auto holgura = [&](const LarderPoint& p) -> std::int64_t {
        if (cat == kCatFood) {
            const PointKg k = point_kg(p);
            return (k.grams + 500) / 1000 - kg_by(p.food_lines.at[1] * LarderPoint::kKcal, k);
        }
        if (cat == kCatSeed) {
            std::int64_t g = 0;
            for (std::size_t c = 0; c < food_code::kCrops; ++c) g += p.seed_g[c] - p.seed_just_g[c];
            return g / 1000;
        }
        std::int64_t heads = 0;
        for (const std::int64_t h : p.heads_256) heads += h;
        return heads / 256;
    };
    struct Pull {
        std::string name;
        std::int64_t change;
    };
    std::vector<Pull> pulls;
    std::int64_t total = 0;
    for (const auto& [l, p] : last) {
        const LarderPoint* start = nullptr;
        for (const auto& [l0, p0] : first) start = l0 == l ? p0 : start;
        if (start == nullptr || start == p) continue;
        const std::int64_t change = holgura(*p) - holgura(*start);
        total += change;
        std::string name = "casa " + std::to_string(l->house);
        for (const LarderHouse& house : larder_->houses(castro_)) {
            if (house.house == l->house) name = larder_house_name(house);
        }
        pulls.push_back(Pull{name, change});
    }
    if (pulls.empty()) return;
    std::stable_sort(pulls.begin(), pulls.end(), [](const Pull& a, const Pull& b) { return a.change < b.change; });
    std::int64_t biggest = 1;
    for (const Pull& p : pulls) biggest = std::max(biggest, p.change < 0 ? -p.change : p.change);
    const char* unit = cat == kCatHerd ? " cabezas" : " kg";
    out << " Quién tira del total (" << (cat == kCatHerd ? "cabezas ganadas o perdidas" : "lo que ha ganado o perdido por encima de lo justo")
        << " en este tiempo; el castro, "
        << (total < 0 ? "−" : "+") << (total < 0 ? -total : total) << unit << "):\n";
    constexpr std::int64_t kHalf = 12;
    for (const Pull& p : pulls) {
        const std::int64_t cells = (p.change < 0 ? -p.change : p.change) * kHalf / biggest;
        const std::string left = p.change < 0 ? std::string(static_cast<std::size_t>(kHalf - cells), ' ') + std::string(static_cast<std::size_t>(cells), '#')
                                              : std::string(static_cast<std::size_t>(kHalf), ' ');
        const std::string right = p.change > 0 ? std::string(static_cast<std::size_t>(cells), '#') : std::string();
        out << "   " << pad(p.name, 18) << pad(std::string(p.change < 0 ? "−" : "+") + std::to_string(p.change < 0 ? -p.change : p.change) + unit, 14)
            << left << "|" << right << "\n";
    }
}

}  // namespace galsim::text
