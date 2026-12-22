// The herd in the text prototype (QA 1 of the herd, P740-P746; ADR 0067 §7):
// the order «ganado» (the herd card), its line in «gente», the exact figures
// of --pruebas, the one line of a slaughter day in the parte and what the
// autumn assembly tells about the herd. Everything reads one view of the
// core, FoodSystem::herd_view, the same reckoning as the slaughter.

#include <algorithm>
#include <array>
#include <cstdint>
#include <ostream>
#include <string>
#include <vector>

#include "galsim/assembly.hpp"
#include "galsim/calendar.hpp"
#include "galsim/event_kinds.hpp"
#include "galsim/food.hpp"
#include "galsim/mountain.hpp"
#include "galsim/orders.hpp"
#include "text_game.hpp"

namespace galsim::text {

namespace {

constexpr std::size_t kS = food_code::kSpecies;
constexpr const char* kOne[kS] = {"vaca", "oveja", "cabra", "cerdo"};
constexpr const char* kMany[kS] = {"vacas", "ovejas", "cabras", "cerdos"};
constexpr const char* kTitle[kS] = {"Vacas", "Ovejas", "Cabras", "Cerdos"};
// The young females kept to rebuild (P694, Iria's words). Not «lechonas»: a
// lechona is still suckling, and the gilts kept in autumn are months old (Iria, 18-12).
constexpr const char* kYoung[kS] = {"las terneras", "las corderas", "las cabritas", "las cerdas jóvenes"};
constexpr const char* kYoungBare[kS] = {"terneras", "corderas", "cabritas", "cerdas jóvenes"};
constexpr const char* kManyThe[kS] = {"las vacas", "las ovejas", "las cabras", "los cerdos"};

bool has(std::uint8_t mask, std::size_t k) { return ((static_cast<unsigned>(mask) >> k) & 1U) != 0; }

std::string join(const std::vector<std::string>& parts) {
    std::string out;
    for (std::size_t i = 0; i < parts.size(); ++i) out += (i == 0 ? "" : i + 1 == parts.size() ? " y " : ", ") + parts[i];
    return out;
}

std::string words(std::uint8_t mask, const char* const (&list)[kS]) {
    std::vector<std::string> parts;
    for (std::size_t k = 0; k < kS; ++k) {
        if (has(mask, k)) parts.emplace_back(list[k]);
    }
    return join(parts);
}

// «pocas vacas y ovejas», «pocos cerdos».
std::string few(std::uint8_t mask) {
    std::vector<std::string> parts;
    const auto females = static_cast<std::uint8_t>(mask & ~(1U << food_code::kPig));
    if (females != 0) parts.push_back("pocas " + words(females, kMany));
    if (has(mask, food_code::kPig)) parts.emplace_back("pocos cerdos");
    return join(parts);
}

std::string count(std::int64_t n, std::size_t k) { return std::to_string(n) + " " + (n == 1 ? kOne[k] : kMany[k]); }

// «16 vacas y 27 ovejas» from a castro event (P744).
std::string left_text(std::int64_t value, std::uint8_t mask) {
    std::vector<std::string> parts;
    for (std::size_t k = 0; k < kS; ++k) {
        if (has(mask, k)) parts.push_back(count(herd_value::left_of(value, k), k));
    }
    return join(parts);
}

// «21 y 18» (after «sobran vacas y cabras»).
std::string left_numbers(std::int64_t value, std::uint8_t mask) {
    std::vector<std::string> parts;
    for (std::size_t k = 0; k < kS; ++k) {
        if (has(mask, k)) parts.push_back(std::to_string(herd_value::left_of(value, k)));
    }
    return join(parts);
}

std::string whole_heads(const std::array<Fixed, kS>& heads, bool all) {
    std::vector<std::string> parts;
    for (std::size_t k = 0; k < kS; ++k) {
        const std::int64_t n = heads[k].round_int();
        if (n > 0 || all) parts.push_back(count(n, k));
    }
    return parts.empty() ? std::string("ninguna cabeza") : join(parts);
}

// B8 (calidad 0082 d): the castro's heads as seen, the sum of each house's whole heads
// (one reckoning: the total is what the houses show), or the castro's own without houses.
std::array<Fixed, kS> seen_heads(const HerdView& v) {
    if (v.houses.empty()) return v.heads;
    std::array<std::int64_t, kS> sum{};
    for (const HerdView::House& h : v.houses) {
        for (std::size_t k = 0; k < kS; ++k) sum[k] += h.heads[k].round_int();
    }
    std::array<Fixed, kS> out{};
    for (std::size_t k = 0; k < kS; ++k) out[k] = Fixed::from_int(static_cast<std::int32_t>(std::min<std::int64_t>(sum[k], INT32_MAX)));
    return out;
}

std::string tenths(Fixed value) {
    const std::int64_t t = (value * Fixed::from_int(10)).round_int();
    return std::to_string(t / 10) + "," + std::to_string((t < 0 ? -t : t) % 10);
}

std::string percent(Fixed share) {
    return tenths(share * Fixed::from_int(100)) + " %";
}

std::string signed_points(std::int64_t n) { return (n > 0 ? "+" : "") + std::to_string(n); }

// The word of the state (P740): P704's thresholds.
std::string state_word(const HerdView& v, std::size_t k) {
    const bool pig = k == food_code::kPig;
    if (has(v.rebuilding, k)) return pig ? "pocos para tanta gente" : "pocas para tanta gente";
    if (has(v.surplus, k)) return "sobran";
    return pig ? "los justos" : "las justas";
}

// «15 de octubre»: a slaughter day (P754), written out as in the rest of the
// report (zones_text.cpp) instead of the design notes' «15-X».
std::string short_date(std::int32_t day_of_year) {
    constexpr const char* kMonths[12] = {"enero", "febrero", "marzo",      "abril",   "mayo",      "junio",
                                         "julio", "agosto",  "septiembre", "octubre", "noviembre", "diciembre"};
    return std::to_string(day_of_month(day_of_year)) + " de " + kMonths[month_of(day_of_year)];
}

// «Las vacas y las ovejas» (P754): the plural article agrees with each species.
std::string subject(std::uint8_t mask) {
    std::string out = words(mask, kManyThe);
    if (!out.empty() && out[0] >= 'a' && out[0] <= 'z') out[0] = static_cast<char>(out[0] - 'a' + 'A');
    return out;
}

// The short name of an option of the 109: «Sacrificar más (carne…)» → «Sacrificar más».
std::string option_name(const std::string& text) {
    const std::size_t paren = text.find(" (");
    return paren == std::string::npos ? text : text.substr(0, paren);
}

}  // namespace

std::string TextGame::herd_day_line(std::int64_t day, std::int64_t kept, std::int64_t surplus) const {
    const std::uint8_t km = kept != 0 ? herd_value::species_of(kept) : 0;
    const std::uint8_t sm = surplus != 0 ? herd_value::species_of(surplus) : 0;
    if (km == 0 && sm == 0) return {};
    // Is it last year's again (same species, same sense, same 109)? Read from
    // the log, without state of its own (P744).
    std::int64_t last_kept = 0;
    std::int64_t last_surplus = 0;
    if (day >= kDaysPerYear) {
        for (const Event& e : world_.events().between(day - kDaysPerYear, day - kDaysPerYear)) {
            if (e.subject != kNobody || static_cast<SettlementId>(e.object) != castro_) continue;
            if (e.kind == event_kind::kHerdRebuild) last_kept = e.value;
            if (e.kind == event_kind::kHerdSurplus) last_surplus = e.value;
        }
    }
    constexpr std::int64_t kKey = 0xFFFFFF;  // species, rates above s, detail and the 109 (not the heads)
    const auto same = [&](std::int64_t now, std::int64_t then) {
        return (now == 0) == (then == 0) && (now == 0 || (herd_value::has_detail(then) && (now & kKey) == (then & kKey)));
    };
    const bool repeated = same(kept, last_kept) && same(surplus, last_surplus);
    std::vector<std::string> clauses;
    if (km != 0) {
        const std::int64_t d = herd_value::norm_of(kept);
        const std::string left = "(quedan " + left_text(kept, km) + (repeated ? "; más en «ganado»)" : ")");
        if (repeated) {
            if (d == 0) {
                clauses.push_back("otro otoño guardando crías de " + words(km, kMany) + ": el rebaño aún no se ha rehecho " +
                                  left);
            } else if (d > 0) {
                clauses.push_back("otro otoño en que se sacrifica más, como acordó la asamblea, aunque hay " + few(km) +
                                  " para tanta gente " + left);
            } else {
                clauses.push_back("otro otoño guardando crías de " + words(km, kMany) +
                                  " y sacrificando aún menos, como acordó la asamblea " + left);
            }
        } else if (d == 0) {
            clauses.push_back("el castro guarda " + words(km, kYoung) + ", porque hay " + few(km) + " para tanta gente " +
                              left + ": este invierno, menos carne");
        } else if (d > 0) {
            // P741 (a) and (b): above s or still below it.
            const auto above = static_cast<std::uint8_t>(km & herd_value::above_usual_of(kept));
            const auto below = static_cast<std::uint8_t>(km & ~above);
            if (above != 0) {
                clauses.push_back("se sacrifica más, como acordó la asamblea, aunque hay " + few(above) +
                                  " para tanta gente (quedan " + left_text(kept, above) +
                                  "): más carne este invierno, y el rebaño no se rehace este año");
            }
            if (below != 0) {
                clauses.push_back("el castro guarda menos " + words(below, kYoungBare) +
                                  " de las que haría falta, como acordó la asamblea: el rebaño se rehará más despacio (quedan " +
                                  left_text(kept, below) + ")");
            }
        } else {
            // P741 (c).
            clauses.push_back("el castro guarda " + words(km, kYoung) + " y sacrifica aún menos, como acordó la asamblea: hay " +
                              few(km) + " para tanta gente " + left);
        }
    }
    if (sm != 0) {
        const std::int64_t d = herd_value::norm_of(surplus);
        const std::string left = "(quedan " + left_numbers(surplus, sm) + (repeated ? "; más en «ganado»)" : ")");
        if (repeated) {
            clauses.push_back("otra vez sobran " + words(sm, kMany) +
                              (d == 0  ? " para la gente que hay "
                               : d < 0 ? ", y la asamblea sigue guardando más "
                                       : ", y la asamblea sigue sacrificando más ") +
                              left);
        } else if (d == 0) {
            clauses.push_back("sobran " + words(sm, kMany) + " " + left + ": este otoño se sacrifica más, habrá más carne");
        } else if (d < 0) {
            // P741 (d).
            clauses.push_back("sobran " + words(sm, kMany) +
                              ", pero la asamblea acordó guardar más: se sacrifica menos de lo que sobra " + left);
        } else {
            // P741 (e).
            clauses.push_back("sobran " + words(sm, kMany) + " y la asamblea acordó sacrificar más: otoño de carne " + left);
        }
    }
    std::string line;
    for (std::size_t i = 0; i < clauses.size(); ++i) line += (i == 0 ? "" : "; ") + clauses[i];
    if (!repeated) {
        const bool pigs = ((km | sm) & ~(1U << food_code::kPig)) == 0;
        line = (pigs ? "matanza del cerdo: " : "selección de otoño: ") + line;
    }
    return line + ".";
}

// P1302 (calidad 0082 e): «Matanza de otoño: 4 ovejas y 2 cabras.», every slaughter day; when
// the castro keeps or kills more than usual, the line of herd_day_line says why, after it.
std::string TextGame::herd_slaughter_line(const Event& e) const {
    std::vector<std::string> parts;
    for (std::size_t k = 0; k < kS; ++k) {
        const std::int64_t n = herd_value::heads(e.value, k);
        if (n > 0) parts.push_back(count(n, k));
    }
    bool usual = true;
    for (const Event& o : world_.events().between(e.day, e.day)) {
        if ((o.kind == event_kind::kHerdRebuild || o.kind == event_kind::kHerdSurplus) && o.subject == kNobody &&
            static_cast<SettlementId>(o.object) == castro_) {
            usual = false;
        }
    }
    const HerdView v = food_ != nullptr ? food_->herd_view(world_, castro_) : HerdView{};
    return "Matanza de otoño: " + join(parts) + "." +
           (usual && v.on && v.norm109 == 0 ? " El rebaño pasa el invierno como el año pasado." : std::string());
}

// The castro's lines of «ganado» (its title, each species with its plan and the pasture) and one house's line:
// the same for the panel and for the sheet of a house's herd (galsim_game_sheet, GALSIM_SHEET_HERD).
void TextGame::herd_castro_lines(const HerdView& v, std::ostream& out) const {
    out << "EL GANADO · " << settlement_name(castro_) << " (cabezas; lo que toca por boca es lo que había al fundar el castro)\n";
    const std::array<Fixed, kS> seen = seen_heads(v);
    for (std::size_t k = 0; k < kS; ++k) {
        const std::string when = "el " + format_date_es(date_from_days(world_.config().start_year, v.next_day[k]));
        const std::int64_t d = v.norm109;
        std::string plan;
        if (has(v.rebuilding, k)) {
            if (d == 0) {
                plan = "el rebaño se rehace (guarda " + std::string(kYoung[k]) + " " + when + ")";
            } else if (d > 0 && has(v.above_usual, k)) {
                plan = "se sacrifica más, como acordó la asamblea, y no se rehace este año (" + when + ")";
            } else if (d > 0) {
                plan = "guarda menos " + std::string(kYoungBare[k]) + " de las que haría falta, como acordó la asamblea (" + when + ")";
            } else {
                plan = "guarda " + std::string(kYoung[k]) + " y sacrifica aún menos, como acordó la asamblea (" + when + ")";
            }
        } else if (has(v.surplus, k)) {
            plan = d == 0  ? when + " se sacrifica más: habrá más carne"
                   : d < 0 ? "la asamblea acordó guardar más: " + when + " se sacrifica menos de lo que sobra"
                           : "otoño de carne " + when + ", como acordó la asamblea";
        } else {
            plan = d == 0  ? when + " se sacrifica lo de siempre"
                   : d > 0 ? when + " se sacrifica más, como acordó la asamblea"
                           : when + " se guardan más animales, como acordó la asamblea";
        }
        out << "  " << kTitle[k] << ": " << seen[k].round_int() << " · " << state_word(v, k) << " · " << plan << "\n";
    }
    if (const std::string pasture = pasture_line(); !pasture.empty()) out << pasture << "\n";
}

void TextGame::herd_house_line(const HerdView& v, const HerdView::House& h, std::ostream& out) const {
    const PersonId head = assembly_ != nullptr ? assembly_->head_of(world_, h.members, world_.days_elapsed()) : kNobody;
    out << "  Casa de " << name_of(head != kNobody ? head : h.house) << ": " << whole_heads(h.heads, false);
    if (h.short_of_food && v.rebuilding != 0) out << " · pasa hambre: este otoño sacrifica como siempre";
    out << "\n";
}

void TextGame::show_herd(std::ostream& out) const {
    const HerdView v = food_ != nullptr ? food_->herd_view(world_, castro_) : HerdView{};
    if (!v.on) {
        out << "En esta partida no se lleva la cuenta del ganado.\n";
        return;
    }
    herd_castro_lines(v, out);
    out << "Casas:\n";
    for (const HerdView::House& h : v.houses) herd_house_line(v, h, out);
    if (options_.details) herd_test_view(out);
}

bool TextGame::herd_sheet(PersonId house, std::ostream& out) const {
    const HerdView v = food_ != nullptr ? food_->herd_view(world_, castro_) : HerdView{};
    if (!v.on || house == kNobody) return false;
    for (const HerdView::House& h : v.houses) {
        if (h.house != house && std::find(h.members.begin(), h.members.end(), house) == h.members.end()) continue;
        herd_castro_lines(v, out);
        out << "Casas:\n";
        herd_house_line(v, h, out);
        return true;
    }
    return false;
}

std::string TextGame::herd_people_line() const {
    const HerdView v = food_ != nullptr ? food_->herd_view(world_, castro_) : HerdView{};
    if (!v.on) return {};
    std::string line = "Ganado: " + whole_heads(seen_heads(v), true);
    // «pocas vacas y pocos cerdos»: a mixed list never takes «pocas» for the pigs (Iria, 18-12).
    if (v.rebuilding != 0) line += "; " + few(v.rebuilding) + " para tanta gente";
    if (v.surplus != 0) line += "; sobran " + words(v.surplus, kMany);
    return line + "; más en «ganado»";
}

std::string TextGame::herd_house_heads(PersonId house) const {
    if (food_ == nullptr || !food_->enabled_for(castro_)) return {};
    for (const HouseFood& h : food_->houses(world_, castro_)) {
        if (h.house == house) return whole_heads(h.heads, false);
    }
    return {};
}

void TextGame::herd_test_view(std::ostream& out) const {
    const HerdView v = food_ != nullptr ? food_->herd_view(world_, castro_) : HerdView{};
    if (!v.on) return;
    out << "[pruebas] Ganado: unidades de consumo " << tenths(Fixed::ratio(v.units_x100, 100)) << " · norma 109 "
        << signed_points(v.norm109) << " puntos · rehaciéndose " << static_cast<int>(v.rebuilding) << " · sobra "
        << static_cast<int>(v.surplus) << " · al límite " << static_cast<int>(v.at_limit())
        << " (bits: vacas 1, ovejas 2, cabras 4, cerdos 8)\n";
    for (std::size_t k = 0; k < kS; ++k) {
        out << "[pruebas]   " << kTitle[k] << ": " << tenths(v.heads[k]) << " cabezas · "
            << (v.per_mille[k] < 0 ? std::string("nivel desconocido")
                                   : std::to_string(v.per_mille[k] / 10) + "," + std::to_string(v.per_mille[k] % 10) +
                                         " % del nivel por boca")
            << " (nivel " << tenths(v.level[k] * Fixed::from_int(10)) << " por 10 unidades) · tasa " << percent(v.rate[k])
            << " (de siempre " << percent(v.usual[k]) << "; sin la 109, " << percent(v.base[k]) << ") · "
            << format_date_es(date_from_days(world_.config().start_year, v.next_day[k])) << "\n";
    }
    for (const HerdView::House& h : v.houses) {
        out << "[pruebas]   casa " << h.house << ": ";
        for (std::size_t k = 0; k < kS; ++k) out << (k == 0 ? "" : " · ") << tenths(h.heads[k]) << " " << kMany[k];
        out << " · " << tenths(Fixed::ratio(h.units_x100, 100)) << " unidades" << (h.short_of_food ? " · pasa hambre" : "")
            << "\n";
    }
}

// P1302, second half (calidad 0082 e): with food and pasture to spare, the autumn assembly puts the
// 109 in front as a question: «Hay pasto y comida: ¿pasa más ganado el invierno?». Every house above
// its margin, no species at or near the limit of sobrar, and the pasture not short (mountain).
std::string TextGame::herd_more_question() const {
    const HerdView v = food_ != nullptr ? food_->herd_view(world_, castro_) : HerdView{};
    if (!v.on || v.surplus != 0 || v.near_surplus != 0 || assembly_ == nullptr) return {};
    const CastroCover cover = food_->cover_today(world_, castro_, false);
    if (cover.size() == 0) return {};
    for (std::size_t g = 0; g < cover.size(); ++g) {
        if (cover.free[g] + cover.reserve[g] < cover.margin[g]) return {};
    }
    if (mountain_ != nullptr && mountain_->pasture_factor(castro_) < Fixed::one()) return {};
    const Proposal* proposal = assembly_->data().find(order_kind::kWinteringStock);
    if (proposal == nullptr) return {};
    for (const ProposalOption& o : proposal->options) {
        if (!o.has_params || o.params[0] >= 0) continue;
        return "Hay pasto y comida: ¿pasa más ganado el invierno? («proponer " + proposal->id + " " + o.id + "»: " +
               option_name(o.text) + ")";
    }
    return {};
}

std::string TextGame::herd_assembly_text() const {
    const HerdView v = food_ != nullptr ? food_->herd_view(world_, castro_) : HerdView{};
    if (!v.on) return {};
    const Proposal* proposal = assembly_ != nullptr ? assembly_->data().find(order_kind::kWinteringStock) : nullptr;
    std::vector<std::string> sentences;
    // P754: the species at the limit are told apart and the options count only for the others.
    const std::uint8_t r = v.said_rebuilding();
    const std::uint8_t sur = v.said_surplus();
    if (r == 0 && sur == 0 && v.at_limit() == 0) return "El ganado del castro alcanza para su gente.";
    // One sentence per slaughter day (the pigs have their own, P704).
    const auto by_day = [&](std::uint8_t mask, auto&& sentence) {
        std::uint8_t left = mask;
        for (std::size_t k = 0; k < kS && left != 0; ++k) {
            if (!has(left, k)) continue;
            std::uint8_t same = 0;
            for (std::size_t j = k; j < kS; ++j) {
                if (has(left, j) && v.next_day[j] == v.next_day[k]) same = static_cast<std::uint8_t>(same | (1U << j));
            }
            left = static_cast<std::uint8_t>(left & ~same);
            const std::string day = short_date(date_from_days(world_.config().start_year, v.next_day[k]).day_of_year);
            sentences.push_back(sentence(same, day));
        }
    };
    if (r != 0) {
        sentences.push_back("El castro tiene " + few(r) + " para su gente.");
        sentences.push_back("Sin norma, guardará " + words(r, kYoung) + " (menos carne; el rebaño se rehace).");
        if (proposal != nullptr) {
            for (const ProposalOption& o : proposal->options) {
                if (!o.has_params || o.params[0] == 0) continue;
                const std::string name = "Con «" + option_name(o.text) + "», ";
                if (o.params[0] < 0) {
                    sentences.push_back(name + "aún menos carne.");
                    continue;
                }
                std::uint8_t stops = 0;
                for (std::size_t k = 0; k < kS; ++k) {
                    if (has(r, k) && v.base[k] + Fixed::ratio(o.params[0], 100) > v.usual[k]) {
                        stops = static_cast<std::uint8_t>(stops | (1U << k));
                    }
                }
                const auto slower = static_cast<std::uint8_t>(r & ~stops);
                sentences.push_back(name + "más carne este invierno, y " +
                                    (slower == 0  ? std::string("el rebaño no se rehace este año.")
                                     : stops == 0 ? std::string("el rebaño se rehace más despacio.")
                                                  : words(stops, kManyThe) + " no se rehacen este año; " + words(slower, kManyThe) +
                                                        ", más despacio."));
            }
        }
    }
    by_day(v.near_rebuild, [](std::uint8_t mask, const std::string& day) {
        return subject(mask) + " están al límite para tanta gente: si de aquí al " + day +
               " nace, se casa o muere alguien, puede que haya que guardar crías.";
    });
    if (sur != 0) {
        sentences.push_back("Al castro le sobran " + words(sur, kMany) + ". Sin norma, se sacrifica más (más carne).");
        if (proposal != nullptr) {
            for (const ProposalOption& o : proposal->options) {
                if (!o.has_params || o.params[0] == 0) continue;
                sentences.push_back("Con «" + option_name(o.text) + "», " +
                                    (o.params[0] < 0 ? "se sacrifica menos de lo que sobra." : "otoño de carne."));
            }
        }
    }
    by_day(v.near_surplus, [](std::uint8_t mask, const std::string& day) {
        return subject(mask) + " están al límite de sobrar: el " + day + " se verá si se sacrifica más.";
    });
    std::string text;
    for (std::size_t i = 0; i < sentences.size(); ++i) text += (i == 0 ? "" : " ") + sentences[i];
    return text;
}

}  // namespace galsim::text
