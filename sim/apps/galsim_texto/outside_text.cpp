// What the castro gives out in the text (E4a of the economy, ADR 0092;
// economia.md §18.7, §19.2-§19.5 and the words of Iria, §19.16): the proposal
// 115 in the assembly («proponer para_fuera a <vecino> <n> <cosa>», with the
// aliases «regalo» and «convite»), «Lo que pone cada casa» in the probe and
// in the proposal, and the lines of the events 104-107 in the report. The
// organizer says kilos, rounded; in the mouth of the people, never kilos.
// Reviewed by Iria on 26-12 (ADR 0092, «Iria, 26-12»).

#include <algorithm>
#include <cstddef>
#include <iterator>
#include <cstdint>
#include <optional>
#include <ostream>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "galsim/agenda.hpp"
#include "galsim/assembly.hpp"
#include "galsim/calendar.hpp"
#include "galsim/conflict_data.hpp"
#include "galsim/conflicts.hpp"
#include "galsim/event_kinds.hpp"
#include "galsim/food.hpp"
#include "galsim/larder.hpp"
#include "galsim/neighbours.hpp"
#include "galsim/orders.hpp"
#include "galsim/outside.hpp"
#include "galsim/trade.hpp"
#include "galsim/weddings.hpp"
#include "text_game.hpp"

namespace galsim::text {

namespace {

constexpr const char* kCropWord[trade_good::kBean + 1] = {"escanda", "cebada", "mijo", "panizo", "habas"};
constexpr const char* kHeadOne[food_code::kSpecies] = {"una vaca", "una oveja", "una cabra", "un cerdo"};
constexpr const char* kHeadMany[food_code::kSpecies] = {"vacas", "ovejas", "cabras", "cerdos"};
constexpr const char* kNumberF[] = {"", "una", "dos", "tres", "cuatro", "cinco", "seis", "siete", "ocho", "nueve", "diez"};
constexpr const char* kNumberM[] = {"", "un", "dos", "tres", "cuatro", "cinco", "seis", "siete", "ocho", "nueve", "diez"};

std::string lower(std::string_view text) {
    std::string out(text);
    for (char& c : out) c = static_cast<char>(c >= 'A' && c <= 'Z' ? c - 'A' + 'a' : c);
    return out;
}

std::optional<std::int64_t> count_of(std::string_view word) {
    if (word.empty() || word.size() > 6) return std::nullopt;
    std::int64_t n = 0;
    for (const char c : word) {
        if (c < '0' || c > '9') return std::nullopt;
        n = n * 10 + (c - '0');
    }
    return n;
}

// A grain, the beans or a species (one or many).
std::uint8_t good_named(std::string_view word) {
    const std::string w = lower(word);
    for (std::uint8_t g = 0; g <= trade_good::kBean; ++g) {
        if (w == kCropWord[g]) return g;
    }
    static constexpr const char* kOne[food_code::kSpecies] = {"vaca", "oveja", "cabra", "cerdo"};
    for (std::size_t k = 0; k < food_code::kSpecies; ++k) {
        if (w == kOne[k] || w == kHeadMany[k]) return trade_good::of_species(k);
    }
    return trade_good::kNone;
}

// «dos ovejas», «una vaca», «un cerdo» (words up to ten, as the guide §4.2).
std::string heads_said(std::size_t species, std::int64_t n) {
    if (species >= food_code::kSpecies || n <= 0) return {};
    if (n == 1) return kHeadOne[species];
    const bool male = species == food_code::kPig;
    return (n <= 10 ? std::string(male ? kNumberM[n] : kNumberF[n]) : std::to_string(n)) + " " + kHeadMany[species];
}

// The map name without what follows the comma («Meira, «O Castelo»» -> «Meira»).
std::string short_map_name(const std::string& name) {
    const std::size_t at = name.find(',');
    return at == std::string::npos ? name : name.substr(0, at);
}

// People counted: «uno», «cuatro», «veinte».
std::string number_word(std::size_t n, bool) {
    static constexpr const char* kWords[] = {"cero", "uno", "dos", "tres", "cuatro", "cinco", "seis", "siete", "ocho", "nueve", "diez",
                                             "once", "doce", "trece", "catorce", "quince", "dieciséis", "diecisiete", "dieciocho",
                                             "diecinueve", "veinte"};
    return n < std::size(kWords) ? kWords[n] : std::to_string(n);
}

// Remate of the gift [→ IRIA]: «de sobra» and nothing of the thing asked (outside_rules::kWhySpareOther).
std::string spare_other_thing(std::uint8_t good, bool feast) {
    if (!feast && trade_good::is_head(good)) return std::string("le sobra menos de ") + kHeadOne[trade_good::species_of(good)];
    if (feast || good == trade_good::kGrain) return "le sobra comida, pero no grano";
    if (good == trade_good::kBean) return "le sobra comida, pero no habas";
    return good < trade_good::kBean ? std::string("le sobra comida, pero no ") + kCropWord[good] : std::string("le sobra comida, pero no de eso");
}

constexpr const char* kSeasonOf[4] = {"en invierno", "en primavera", "en verano", "en otoño"};  // Season order
constexpr const char* kSeasonNext[4] = {"el invierno", "la primavera", "el verano", "el otoño"};

// {cosa} of «nada: no le sobra {cosa}» (Iria, P1792): mass or heads.
std::string spare_thing(std::uint8_t good, bool feast) {
    if (feast || good == trade_good::kGrain) return "no le sobra grano";
    if (trade_good::is_head(good)) return std::string("no le sobran ") + kHeadMany[trade_good::species_of(good)];
    if (good == trade_good::kBean) return "no le sobran habas";
    return good < trade_good::kBean ? std::string("no le sobra ") + kCropWord[good] : std::string("no le sobra nada de eso");
}

}  // namespace

bool TextGame::give_out_on() const {
    return food_ != nullptr && food_->outside() && food_->enabled_for(castro_) && neighbours_ != nullptr && neighbours_->enabled();
}

std::string TextGame::give_out_menu_lines() const {
    // Iria, 26-12: «proponerla» (not «llevarla», which reads as carrying the gift).
    return "      Para proponerla: «proponer para_fuera a <vecino> <cantidad> <cosa>» (por ejemplo «... a meira 2 ovejas» o\n"
           "      «... a meira 100 cebada», en kilos) o «proponer para_fuera b <vecino>» (el convite, de septiembre a diciembre).\n"
           "      Vecinos: " + give_out_neighbour_list() + ".\n";
}

// QA regalo R10 [→ IRIA]: how a gift or a feast is proposed, without the number of the proposal.
void TextGame::give_out_help(std::ostream& out) const {
    if (!give_out_on()) {
        out << "En esta partida no hay vecinos, así que el castro no da nada fuera.\n";  // Iria, 26-12
        return;
    }
    out << "Lo que se pone para fuera se lleva a la asamblea, como cualquier propuesta, y lo ponen las casas a las que les sobra:\n"
           "  sondear regalo <vecino> <cantidad> <cosa>    qué pondría cada casa y qué votaría, sin cambiar nada\n"
           "  proponer regalo <vecino> <cantidad> <cosa>   un regalo para un vecino: «proponer regalo meira 2 ovejas» o\n"
           "                                               «proponer regalo meira 100 cebada» (el grano, en kilos)\n"
           "  sondear convite <vecino> · proponer convite <vecino>   convidarlos a comer aquí, de septiembre a diciembre\n"
           "  (añade «insistir» al final para empujar la propuesta, a costa de la confianza de las que no la quieren)\n"
           "  Vecinos: " << give_out_neighbour_list() << ".\n";
}

std::string TextGame::give_out_neighbour_list() const {
    std::string out;
    if (neighbours_ == nullptr) return out;
    const NeighbourData& data = neighbours_->neighbours();
    const std::int32_t year = world_.date().year;
    for (std::uint8_t c = 0; c < neighbour_code::kCount; ++c) {
        const Neighbour& n = data.neighbours[c];
        if (n.kind != neighbour_code::kCastro || !neighbours_->exists(world_, c, year)) continue;
        out += (out.empty() ? "" : ", ") + n.id + " (" + n.speech + ")";
    }
    return out;
}

std::optional<std::uint8_t> TextGame::give_out_neighbour(std::string_view word) const {
    if (neighbours_ == nullptr) return std::nullopt;
    const NeighbourData& data = neighbours_->neighbours();
    const std::string w = lower(word);
    if (const std::optional<std::int64_t> n = count_of(w); n && *n < static_cast<std::int64_t>(neighbour_code::kCount)) {
        return static_cast<std::uint8_t>(*n);
    }
    for (std::uint8_t c = 0; c < neighbour_code::kCount; ++c) {
        const Neighbour& n = data.neighbours[c];
        if (w == n.id || w == lower(short_map_name(n.map_name))) return c;
    }
    return std::nullopt;
}

std::string TextGame::give_out_speech(std::uint8_t neighbour, bool with_name) const {
    if (neighbours_ == nullptr || neighbour >= neighbour_code::kCount) return {};
    const Neighbour& n = neighbours_->neighbours().neighbours[neighbour];
    return with_name ? n.speech + " (" + short_map_name(n.map_name) + ")" : n.speech;
}

// How much of a good, as the organizer says it: «unas dos ovejas», «unos 80 kg de cebada».
std::string TextGame::give_out_amount(std::uint8_t good, std::int64_t qty, bool about) const {
    if (trade_good::is_head(good)) {
        const std::string words = heads_said(trade_good::species_of(good), qty);
        if (!about || words.empty()) return words;
        return (qty == 1 ? std::string() : trade_good::species_of(good) == food_code::kPig ? "unos " : "unas ") + words;
    }
    // P1792 (QA regalo R5): always a quantity; under the first step of the rounding, «menos de 5 kg».
    const std::uint8_t crop = good == trade_good::kGrain ? trade_good::kBarley : good;
    if (crop > trade_good::kBean) return {};
    const std::int64_t kg = larder_ != nullptr ? larder_->kg_of_class(crop, qty) : qty / 3380;
    const std::string what = good == trade_good::kGrain ? std::string("grano") : std::string(kCropWord[crop]);
    if (kg < 5) return "menos de 5 kg de " + what;
    return "unos " + std::to_string(larder_rules::round_digits(kg, 1)) + " kg de " + what;
}

std::string TextGame::give_out_missing(std::uint8_t good, std::int64_t target, std::span<const std::int64_t> puts) const {
    if (trade_good::is_head(good)) {
        std::int64_t missing = target;
        for (const std::int64_t p : puts) missing -= std::max<std::int64_t>(0, p);
        missing = std::max<std::int64_t>(1, missing);
        return std::string(missing == 1 ? "faltaría " : "faltarían ") + give_out_amount(good, missing, true);
    }
    // The kilos as give_out_amount says them: one digit (under 5, «menos de 5 kg»).
    const std::uint8_t crop = good == trade_good::kGrain ? trade_good::kBarley : good;
    const auto shown_kg = [&](std::int64_t kcal) {
        const std::int64_t kg = larder_ != nullptr ? larder_->kg_of_class(crop, kcal) : kcal / 3380;
        return larder_rules::round_digits(kg, 1);
    };
    std::int64_t kg = shown_kg(target);
    for (const std::int64_t p : puts) kg -= p > 0 ? shown_kg(p) : 0;
    const std::string what = good == trade_good::kGrain || good > trade_good::kBean ? std::string("grano") : std::string(kCropWord[good]);
    if (kg < 5) return "faltarían menos de 5 kg de " + what;
    return "faltarían unos " + std::to_string(kg) + " kg de " + what;
}

std::string TextGame::give_out_nobody(const FoodSystem::GiveOutPlan& plan) const {
    if (plan.reason != order_reason::kNone || plan.put_total > 0) return {};
    // [→ IRIA] (the probe and «proponer» stop it; the same count as the table)
    if (plan.cls == outside_code::kFeast) return "Nadie puede poner la comida del convite: no hay de dónde.";
    return "Nadie puede poner " + give_out_amount(plan.good, plan.target, false) + ": no hay de dónde.";
}

void TextGame::show_give_out_plan(const FoodSystem::GiveOutPlan& plan, std::ostream& out) const {
    if (plan.reason != order_reason::kNone) return;
    const bool feast = plan.cls == outside_code::kFeast;
    // The line above the table (Iria §19.16). QA regalo R7: what each house puts is what
    // reaches or not (the table below), and what is missing is the difference of what is said.
    out << "  Hace falta: " << give_out_amount(plan.good, plan.target, true) << ".";
    if (plan.put_total >= plan.target) {
        out << " Con lo que sobra: llega.\n";
    } else {
        std::vector<std::int64_t> puts;
        for (const FoodSystem::GiveOutHouse& h : plan.houses) puts.push_back(h.puts);
        out << " Con lo que sobra no llega: " << give_out_missing(plan.good, plan.target, puts) << ".\n";
    }
    if (feast) out << "  Vendrían a comer unos " << number_word(static_cast<std::size_t>(plan.guests), false) << " de ellos.\n";  // Iria, 26-12
    if (!feast && food_ != nullptr) {
        // P1791 (Iria): the size of what is asked, in days of their food.
        const FoodParams& fp = food_->data().params;
        out << "  Para " << give_out_speech(plan.neighbour, false) << " sería "
            << gift_size_words(outside_rules::size(plan.target_days_x10, fp.gift_days_small, fp.gift_days_big)) << ".\n";
    }
    // P1792 (Iria): the scale explained in the header.
    out << "  Lo que pone cada casa (cuánto pone de lo que le sobra · cuánto es):\n";
    const bool heads = !feast && trade_good::is_head(plan.good);
    for (const FoodSystem::GiveOutHouse& h : plan.houses) {
        // P1792: the state of the thing asked (the cattle for heads).
        const std::string state = heads ? (h.state == larder_code::kNoState ? std::string("sin ganado")
                                           : h.state == larder_code::kSpare ? std::string("ganado de sobra")
                                                                            : "ganado " + larder_state_lower(h.state))
                                        : larder_state_lower(h.state);
        std::string row = "    " + head_name(h.head) + " · " + state + " · ";
        switch (h.word) {
            case outside_code::kMuch: row += "mucho · " + give_out_amount(plan.good, h.puts, true); break;
            case outside_code::kSome: row += "algo · " + give_out_amount(plan.good, h.puts, true); break;
            case outside_code::kLittle: row += "poco · " + give_out_amount(plan.good, h.puts, true); break;
            case outside_code::kArms: {
                // Iria §19.16 and 26-12: the load is grain or beans, the cattle walk; in the feast, the food.
                const std::string what = feast ? "a preparar la comida" : trade_good::is_head(plan.good) ? "el ganado" : "la carga";
                const bool one = h.carries == 1;
                row += "brazos · " + (one ? std::string("uno") : number_word(static_cast<std::size_t>(h.carries), false)) +
                       (feast ? (one ? " ayuda " : " ayudan ") : (one ? " lleva " : " llevan ")) + what;
                break;
            }
            default:
                // P1792 (Iria): «nada» always with its why, one of four; never «no se le pide».
                switch (outside_rules::nothing_why(h.state, h.can, h.asked, h.arms, h.carries)) {
                    case outside_rules::kWhyScarce: row += "nada: van escasos"; break;
                    case outside_rules::kWhyTight: row += "nada: van justos"; break;
                    case outside_rules::kWhyNotSpare: row += "nada: " + spare_thing(plan.good, feast); break;
                    case outside_rules::kWhySpareOther: row += "nada: " + spare_other_thing(plan.good, feast); break;
                    case outside_rules::kWhyNoArms: row += "nada: no tiene brazos libres"; break;
                    default: row += "nada: con lo de las demás basta"; break;
                }
                break;
        }
        if (h.leader && h.puts > 0) row += " (la casa que encabeza)";  // Iria, 26-12: apt
        out << row << "\n";
    }
}

bool TextGame::parse_give_out(std::span<const std::string_view> words, std::vector<std::string_view>& rest, std::int64_t& neighbour,
                              std::int64_t& basket, std::ostream& out) const {
    // «para_fuera a <vecino> <n> <cosa> [insistir]», «para_fuera b <vecino> [insistir]»;
    // «regalo <vecino> <n> <cosa>» and «convite <vecino>» say the letter themselves.
    std::string first = lower(words[0]);
    for (char& c : first) c = c == '-' ? '_' : c;
    static constexpr std::string_view kId = "para_fuera";
    std::size_t at = 1;
    std::string_view letter;
    if (first == "regalo") {
        letter = "a";
    } else if (first == "convite") {
        letter = "b";
    } else {
        if (words.size() < 2) return false;
        letter = words[1];
        at = 2;
    }
    rest.assign({kId, letter});
    const bool gift = lower(letter) == "a";
    if (!gift && lower(letter) != "b") return true;  // the general rules answer (an unknown letter, the default)
    if (words.size() <= at) {
        out << "Di a qué vecino: " << give_out_neighbour_list() << ".\n";
        return false;
    }
    std::optional<std::uint8_t> n = give_out_neighbour(words[at]);
    // QA regalo R9: Alto do Castro («alto», «alto do castro», its id) is ours, not a neighbour to give to.
    const std::string alto = lower(short_map_name(neighbours_->neighbours().neighbours[neighbour_code::kAltoDoCastro].map_name));
    if ((n && *n == neighbour_code::kAltoDoCastro) || (!n && lower(words[at]).size() >= 4 && alto.rfind(lower(words[at]), 0) == 0)) {
        out << (gift ? "A los de Alto do Castro no se les lleva regalo: son de los nuestros.\n"  // [→ IRIA]
                     : "A los de Alto do Castro no se les convida: son de los nuestros.\n");  // [→ IRIA]
        return false;
    }
    if (!n) {
        out << "No conozco al vecino «" << words[at] << "». Los vecinos: " << give_out_neighbour_list() << ".\n";
        return false;
    }
    neighbour = *n;
    ++at;
    basket = 0;
    if (gift) {
        const std::optional<std::int64_t> qty = words.size() > at + 1 ? count_of(words[at]) : std::nullopt;
        const std::uint8_t good = words.size() > at + 1 ? good_named(words[at + 1]) : trade_good::kNone;
        if (!qty || *qty <= 0 || good == trade_good::kNone) {
            out << "Di cuánto y qué: «proponer para_fuera a " << words[at - 1]
                << " 2 ovejas» o «... 100 cebada» (en kilos el grano; escanda, cebada, mijo, panizo, habas, vacas, ovejas, cabras o cerdos).\n";
            return false;
        }
        basket = outside_value::basket(good, *qty);
        at += 2;
    }
    if (words.size() > at) {
        if (words.size() != at + 1 || lower(words[at]) != "insistir") {
            out << "Lo último solo puede ser «insistir».\n";
            return false;
        }
        rest.push_back(words[at]);
    }
    return true;
}

// The lines of the report for the events 104-107 of days [from, to].
std::vector<TextGame::TradeNews> TextGame::outside_report_lines(std::int64_t from, std::int64_t to) const {
    std::vector<TradeNews> out;
    if (from > to || !give_out_on()) return out;
    const std::int32_t start_year = world_.config().start_year;
    // The 115 of an order (its decision): the class, the neighbour.
    const auto decision_of = [&](std::uint32_t order) -> const AssemblyDecision* {
        for (const AssemblyDecision& d : assembly_->decisions()) {
            if (d.order == order && d.kind == order_kind::kGiveOut) return &d;
        }
        return nullptr;
    };
    const auto names = [&](const std::vector<std::string>& list) {
        std::string text;
        for (std::size_t i = 0; i < list.size(); ++i) text += (i == 0 ? "" : i + 1 == list.size() ? " y " : ", ") + list[i];
        return text;
    };
    // P1790 (Iria): the delivery's line of what it wins: «Este año les costará más robaros.»
    // (the feast, «…, y se ha hablado de bodas.» only with someone who may marry out);
    // with a conflict open with them, it does not bind.
    std::uint8_t bond_neighbour = 0;
    const auto bond_said = [&](bool feast) -> std::string {
        if (const std::string open = open_conflict_words(bond_neighbour); !open.empty()) {
            return std::string(feast ? "El convite" : "El regalo") + " no os ata mientras siga " + open + ".";
        }
        return feast && someone_may_marry_out() ? "Este año les costará más robaros, y se ha hablado de bodas." : "Este año les costará más robaros.";
    };
    std::uint32_t order = 0;
    std::int64_t day = -1;
    std::vector<std::string> put;     // «Alluquius, dos ovejas»
    std::vector<std::string> putters; // «Alluquius»
    std::vector<std::string> nothing; // «Burnus»
    std::vector<std::string> arms;
    std::vector<std::string> scarce;  // nothing put: «van escasos»
    std::vector<std::string> tight;   // nothing put: «van justos»
    std::vector<std::string> enough;  // nothing put: «no les sobra» (suficiente)
    std::vector<std::string> newcomers;  // put, and nothing in the table of the vote (QA regalo R4)
    bool less = false;
    std::int64_t less_missing = 0;
    std::uint8_t good = trade_good::kNone;
    std::int64_t total = 0;
    std::int32_t carriers = 0;
    const auto flush = [&]() {
        put.clear();
        putters.clear();
        nothing.clear();
        arms.clear();
        scarce.clear();
        tight.clear();
        enough.clear();
        newcomers.clear();
        less = false;
        less_missing = 0;
        total = 0;
        carriers = 0;
        order = 0;
    };
    for (const Event& e : world_.events().between(std::max<std::int64_t>(0, from), to)) {
        if (e.kind < event_kind::kGiveOutShare || e.kind > event_kind::kNeighbourGives) continue;
        if (e.kind != event_kind::kGiveOutShare && e.subject != castro_) continue;
        const AssemblyDecision* d = decision_of(static_cast<std::uint32_t>(e.object));
        if (d == nullptr) continue;
        const std::uint8_t cls = static_cast<std::uint8_t>(d->approved[0]);
        const auto neighbour = static_cast<std::uint8_t>(d->approved[1]);
        const bool feast = cls == outside_code::kFeast;
        bond_neighbour = neighbour;
        if (e.object != order || e.day != day) flush();
        order = static_cast<std::uint32_t>(e.object);
        day = e.day;
        const std::string date = format_date_es(date_from_days(start_year, e.day)) + ": ";
        if (e.kind == event_kind::kGiveOutShare) {
            const std::string who = head_name(house_head(static_cast<PersonId>(e.subject)));
            good = outside_value::share_good(e.value);
            const std::int64_t p = outside_value::share_put(e.value);
            carriers += outside_value::share_arms(e.value);
            if (p > 0) {
                put.push_back(who + ", " + give_out_amount(good, p, false));
                putters.push_back(who);
                total += p;
                if (d->give_plan) {
                    for (const HouseVote& v : d->votes) {
                        if (v.house == e.subject && v.gives <= 0) newcomers.push_back(who);
                    }
                }
            } else {
                nothing.push_back(who);
                if (outside_value::share_arms(e.value) > 0) {
                    arms.push_back(who);
                } else if (const std::uint8_t st = outside_value::share_state(e.value); st == larder_code::kScarce) {
                    scarce.push_back(who);
                } else if (st == larder_code::kTight) {
                    tight.push_back(who);
                } else if (st == larder_code::kEnough) {
                    enough.push_back(who);
                }
            }
            continue;
        }
        if (e.kind == event_kind::kGiveOutShort) {
            const std::uint8_t kind = outside_value::short_kind(e.value);
            const std::int64_t missing = outside_value::short_missing(e.value);
            std::string line;
            if (kind == outside_code::kShortAtVote) {
                // Iria §18.12 («Con lo que sobra no llega: faltarían unas dos ovejas.»); Iria, 26-12: apt.
                // QA regalo R7: the difference of what the table of the vote said (what each house put in it).
                std::vector<std::int64_t> gives;
                std::int64_t target = missing;
                for (const HouseVote& v : d->votes) {
                    gives.push_back(v.gives);
                    target += v.gives;
                }
                line = "Para " + std::string(feast ? "convidar a " : "el regalo a ") + give_out_speech(neighbour, true) +
                       ", con lo que sobra no llega: " + give_out_missing(outside_value::short_good(e.value), target, gives) + ".";
            } else if (kind == outside_code::kNoneOut) {
                line = "No sale lo acordado para " + give_out_speech(neighbour, true) + ": ya no hay de dónde ponerlo. Habrá que avisarles.";  // Iria §19.16
            } else {
                less = true;  // said with the departure, below
                less_missing = missing;
                continue;
            }
            out.push_back(TradeNews{e.day, date + line, kNobody, kind == outside_code::kShortAtVote ? std::uint8_t{2} : std::uint8_t{3}});
            continue;
        }
        if (e.kind == event_kind::kDelivery) {
            const outside_value::Delivery dv = outside_value::delivery_of(e.value);
            std::string line;
            if (feast) {
                // Iria §19.16: «Han venido a comer los de abajo (Meira), unos veinte. Han puesto la comida …; Burnus ha ayudado a prepararla.»
                const FoodParams& fp = food_->data().params;
                const std::int32_t size = neighbours_->state(neighbour).size;
                const std::int32_t guests = std::clamp<std::int32_t>(size / 2, 1, std::max(1, fp.feast_guests_max));
                line = "Han venido a comer " + give_out_speech(neighbour, true) + ", unos " + number_word(static_cast<std::size_t>(guests), false) + ".";
                if (!putters.empty()) line += " Han puesto la comida " + names(putters);
                if (!arms.empty()) line += std::string(putters.empty() ? " " : "; ") + names(arms) + (arms.size() == 1 ? " ha ayudado" : " han ayudado") + " a prepararla";
                line += ".";
                // QA regalo R4 [→ IRIA]: who puts now what was not spare on the day of the vote.
                if (!newcomers.empty()) line += " Los de " + names(newcomers) + " ponen también, aunque el día de la asamblea no les sobraba.";
                // P1790 (Iria): what it wins, in short.
                line += " " + bond_said(true);
            } else {
                // Iria §19.16 (the parte, §18.7).
                // P1826: never «han puesto: .»; with nothing put, it is said.
                if (put.empty()) {
                    line = "Para el regalo a " + give_out_speech(neighbour, true) + " nadie ha puesto nada.";
                } else {
                    line = "Para el regalo a " + give_out_speech(neighbour, true) + " han puesto: ";
                    for (std::size_t i = 0; i < put.size(); ++i) line += (i == 0 ? "" : "; ") + put[i];
                    line += ".";
                }
                // Iria, 26-12: each with the word of its state, as the table.
                if (!scarce.empty()) line += " Los de " + names(scarce) + " no ponen: van escasos.";
                if (!tight.empty()) line += " Los de " + names(tight) + " no ponen: van justos.";
                if (!enough.empty()) line += " Los de " + names(enough) + " no ponen: no les sobra.";
                // Roi §19.2.1; Iria, 26-12: «grano» was wrong with beans or cattle.
                if (!arms.empty()) line += " Los de " + names(arms) + " no ponen: llevan " + (trade_good::is_head(good) ? "el ganado." : "la carga.");
                // QA regalo R4 [→ IRIA]: who puts now what was not spare on the day of the vote.
                if (!newcomers.empty()) line += " Los de " + names(newcomers) + " ponen también, aunque el día de la asamblea no les sobraba.";
                // Iria, 26-12 (her «los de Vecius ya no podían» needs who could at the vote, which the core does not keep)
                if (less) {
                    line += "\n    Sale menos de lo acordado: hoy no sobraba tanto";
                    // P1791 (Iria): the size, if it went down a step.
                    const FoodParams& fp = food_->data().params;
                    const std::int64_t planned = total > 0 ? food_classes::mul_div(dv.days_x10, total + less_missing, total) : dv.days_x10;
                    const std::uint8_t now = outside_rules::size(dv.days_x10, fp.gift_days_small, fp.gift_days_big);
                    if (now < outside_rules::size(planned, fp.gift_days_small, fp.gift_days_big)) {
                        line += "; para " + give_out_speech(neighbour, false) + " es " + gift_size_words(now);
                    }
                    line += ".";
                }
                line += "\n    Sale el regalo para " + give_out_speech(neighbour, false) + ": " + give_out_amount(good, total, false) + ". Lo llevan " +
                        number_word(static_cast<std::size_t>(std::max(carriers, 1)), false) + ".";
                // Iria §19.16, the arrival the same day (escala B; E4b brings the way).
                line += "\n    Los nuestros vuelven de " + short_map_name(neighbours_->neighbours().neighbours[neighbour].map_name) +
                        ". Han dejado el regalo; " + give_out_speech(neighbour, false) + " lo han recibido bien. " + bond_said(false);
            }
            if (options_.details) {
                line += " (--pruebas: " + std::to_string(dv.days_x10 / 10) + "," + std::to_string(dv.days_x10 % 10) + " días de su comida; recelo -" +
                        std::to_string(dv.distrust) + ", fama +" + std::to_string(dv.fame) + (dv.kinship > 0 ? ", parentesco +" + std::to_string(dv.kinship) : "") +
                        (dv.halves > 0 ? ", a la mitad x" + std::to_string(dv.halves) : "") + ")";
            }
            out.push_back(TradeNews{e.day, date + line, kNobody, 3});
            flush();
            continue;
        }
        // 107: the gift given back, or a year without it.
        if (outside_value::gives_what(e.value) == outside_code::kReturned) {
            // Iria §19.16: «Han venido los de abajo con un regalo, por lo del otoño: una vaca. Se reparte entre las casas que pusieron.»
            std::int64_t gift_day = d->day;
            for (const Event& g : world_.events().between(d->day, e.day)) {
                if (g.kind == event_kind::kDelivery && g.object == e.object) gift_day = g.day;
            }
            const Season season = season_of(date_from_days(start_year, gift_day).day_of_year);
            out.push_back(TradeNews{e.day,
                                    date + "Han venido " + give_out_speech(neighbour, true) + " con un regalo, por lo que les llevamos " +
                                        kSeasonOf[static_cast<int>(season)] + ": " +
                                        give_out_amount(outside_value::gives_good(e.value), outside_value::gives_qty(e.value), false) +
                                        ". Se reparte entre las casas que pusieron.",
                                    kNobody, 3});
        } else {
            std::string speech = give_out_speech(neighbour, false);
            if (!speech.empty() && speech[0] >= 'a' && speech[0] <= 'z') speech[0] = static_cast<char>(speech[0] - 'a' + 'A');
            // Iria §19.16; P1790: «Lo del regalo ya no les ata.»
            out.push_back(TradeNews{e.day, date + speech + " no han devuelto el regalo. Los demás castros lo saben. Lo del regalo ya no les ata.", kNobody, 3});
        }
    }
    // P1790: the day the bond ends (block 4, without cutting), and P1794: a few days
    // after a feast, «Se ha hablado de bodas con …» (only with someone who may marry out).
    const std::int64_t span = food_->data().params.gift_back_days;
    const std::span<const Event> log = world_.events().between(std::max<std::int64_t>(0, from - span - 1), to);
    for (std::size_t i = 0; i < log.size(); ++i) {
        const Event& e = log[i];
        if (e.kind != event_kind::kDelivery || e.subject != castro_) continue;
        const outside_value::Delivery dv = outside_value::delivery_of(e.value);
        const bool feast = dv.cls == outside_code::kFeast;
        if (feast) {
            // 3-7 days after, by the order (no draw: the text only).
            const std::int64_t talk = e.day + 3 + static_cast<std::int64_t>(hash_mix(kHashSeed, static_cast<std::uint64_t>(e.object)) % 5);
            if (talk >= from && talk <= to && talk <= world_.days_elapsed() && someone_may_marry_out()) {
                out.push_back(TradeNews{talk, format_date_es(date_from_days(start_year, talk)) + ": Se ha hablado de bodas con " +
                                                  give_out_speech(dv.neighbour, false) + ".",
                                        kNobody, 4});
            }
        }
        const std::int64_t end = e.day + span;
        if (end < from || end > to) continue;
        bool cut = false;  // renewed by another of the same class, or a gift not given back
        for (std::size_t j = i + 1; j < log.size() && log[j].day < end; ++j) {
            const Event& f = log[j];
            if (f.subject != castro_) continue;
            if (f.kind == event_kind::kDelivery) {
                const outside_value::Delivery g = outside_value::delivery_of(f.value);
                cut = cut || (g.neighbour == dv.neighbour && (g.cls == outside_code::kFeast) == feast);
            } else if (f.kind == event_kind::kNeighbourGives && outside_value::gives_what(f.value) == outside_code::kNoReturn) {
                cut = cut || outside_value::gives_neighbour(f.value) == dv.neighbour;
            }
        }
        if (cut) continue;
        out.push_back(TradeNews{end, format_date_es(date_from_days(start_year, end)) + ": Ha pasado un año desde " +
                                         (feast ? "el convite con " : "el regalo a ") + give_out_speech(dv.neighbour, false) +
                                         ": ya no os deben nada.",
                                kNobody, 4});
    }
    return out;
}

std::string TextGame::gift_size_words(std::uint8_t size) {
    return size == outside_rules::kSmall ? "un regalo pequeño" : size == outside_rules::kBig ? "un regalo grande" : "un buen regalo";
}

bool TextGame::someone_may_marry_out() const {
    if (weddings_ == nullptr || !weddings_->enabled() || agenda_ == nullptr || demography_ == nullptr) return false;
    const std::int64_t today = world_.days_elapsed();
    const std::vector<PersonId> houses = provisional_households(world_, agenda_->data().params, demography_, today);
    for (const PersonId id : world_.people().living()) {
        if (world_.people().all()[id - 1].home != castro_) continue;
        if (weddings_->why_not(world_, id, houses) == wedding_code::kMay) return true;
    }
    return false;
}

std::string TextGame::open_conflict_words(std::uint8_t n) const {
    if (conflicts_ == nullptr || !conflicts_->enabled() || conflicts_->open_with(n) <= 0) return {};
    const Conflict* last = nullptr;
    for (const Conflict& c : conflicts_->conflicts()) {
        if (c.open() && c.neighbour == n && c.house != kNobody && !c.inside()) last = &c;
    }
    if (last == nullptr) return "lo de ahora";
    if (last->life) return last->ours_complain && !life_dead_name(*last, world_).empty() ? "lo de la muerte de " + life_dead_name(*last, world_)
                                                                                            : "lo de la muerte de uno de los suyos";
    if (last->cause == conflict_code::kCauseTheft && last->house != kNobody) return "lo del robo a " + conflict_house(last->house);
    return "lo del " + format_date_es(date_from_days(world_.config().start_year, last->opened));
}

// P1790, P1791 (Iria): the line of the bond in `postura` and `robos`, while it lasts.
std::string TextGame::bond_line(std::uint8_t n) const {
    if (!give_out_on() || n >= neighbour_code::kCount) return {};
    const NeighbourSystem::Bond b = neighbours_->bond_of(n, world_.days_elapsed());
    if (b.cls == 0) return {};
    const bool feast = b.cls == outside_code::kFeast;
    if (b.open) {
        const std::string what = open_conflict_words(n);
        return std::string(feast ? "El convite" : "El regalo") + " no os ata mientras siga " + (what.empty() ? std::string("lo de ahora") : what) + ".";
    }
    const auto season = static_cast<int>(season_of(date_from_days(world_.config().start_year, b.day).day_of_year));
    std::string line = feast ? std::string("Vinieron a comer aquí ") + kSeasonOf[season] + ": hasta " + kSeasonNext[season] +
                                   " que viene se lo pensarán todavía más antes de robaros"
                             : "Les llevasteis " + gift_size_words(b.size) + " " + kSeasonOf[season] + ": hasta " + kSeasonNext[season] +
                                   " que viene se lo pensarán antes de robaros";
    if (feast && someone_may_marry_out()) line += ", y se habla de bodas con ellos";
    line += ".";
    if (options_.details) {
        const std::int64_t f = (neighbours_->bond_factor(n, world_.days_elapsed()) * Fixed::from_int(100)).round_int();
        line += " (--pruebas: lazo x " + std::to_string(f / 100) + "," + (f % 100 < 10 ? "0" : "") + std::to_string(f % 100) + ", quedan " +
                std::to_string(b.last - world_.days_elapsed() + 1) + " días)";
    }
    return line;
}

// P1790 (Iria): «Y eso que les llevasteis un regalo.» / «Y eso que vinieron a comer aquí.»,
// on the line that says who stole, if the theft fell in the bond with them.
std::string TextGame::bond_theft_tail(std::uint8_t n, std::int64_t theft_day) const {
    if (!give_out_on() || n >= neighbour_code::kCount) return {};
    const NeighbourSystem::Bond b = neighbours_->bond_of(n, theft_day);
    if (b.cls == 0) return {};
    // Not with a conflict with them open that night (the core's rule, theft_chance): the claim of this theft does not count.
    if (conflicts_ != nullptr && conflicts_->enabled()) {
        for (const Conflict& c : conflicts_->conflicts()) {
            if (c.neighbour == n && c.house != kNobody && !c.inside() && c.opened < theft_day && (c.closed < 0 || c.closed >= theft_day)) return {};
        }
    }
    return b.cls == outside_code::kFeast ? " Y eso que vinieron a comer aquí." : " Y eso que les llevasteis un regalo.";
}

}  // namespace galsim::text
