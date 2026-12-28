// Zones and errands in the text prototype (El común; modos-de-juego.md
// §7.5-§7.6, §11.2; ADR 0055): "zona", "zonas" and "encargo", with plain
// words (río, monte, bosque, campo...) besides the site names. Only orders
// 700-711 go to the world; everything shown is read from the core.

#include <array>
#include <algorithm>
#include <charconv>
#include <cstdio>
#include <optional>
#include <ostream>
#include <sstream>
#include <string>
#include <string_view>
#include <tuple>

#include "galsim/agenda.hpp"
#include "galsim/calendar.hpp"
#include "galsim/event_kinds.hpp"
#include "galsim/food.hpp"
#include "galsim/mountain.hpp"
#include "galsim/larder.hpp"
#include "galsim/needs.hpp"
#include "galsim/weather.hpp"
#include "galsim/naming.hpp"
#include "galsim/zones.hpp"
#include "text_game.hpp"

namespace galsim::text {

namespace {

using namespace zone_code;

// Site names are kept in lower case ("el collado"; Iria, R10): capital at the
// start of a line, and "de" + "el" contracted.
std::string capital(std::string text) {
    if (!text.empty() && text[0] >= 'a' && text[0] <= 'z') text[0] = static_cast<char>(text[0] - 'a' + 'A');
    return text;
}
std::string lower_first(std::string text) {
    if (!text.empty() && text[0] >= 'A' && text[0] <= 'Z') text[0] = static_cast<char>(text[0] - 'A' + 'a');
    return text;
}
std::string list_words(const std::vector<std::string>& items) {
    std::string line;
    for (std::size_t i = 0; i < items.size(); ++i) line += (i == 0 ? "" : i + 1 == items.size() ? " y " : ", ") + items[i];
    return line;
}
std::string of(const std::string& name) { return name.rfind("el ", 0) == 0 ? "del " + name.substr(3) : "de " + name; }

constexpr const char* kMonths[12] = {"enero", "febrero", "marzo", "abril", "mayo", "junio",
                                     "julio", "agosto", "septiembre", "octubre", "noviembre", "diciembre"};

// "de abril a agosto": the months a kind is closed, from its mask; empty if open all year.
std::string closed_months(const ZoneKind& k) {
    const std::int32_t open = k.opening_month();
    if (k.in_season((open + 11) % 12)) return {};
    std::int32_t last = (open + 11) % 12;  // the month before it opens
    std::int32_t first = last;
    while (!k.in_season((first + 11) % 12) && first != open) first = (first + 11) % 12;
    return first == last ? std::string("en ") + kMonths[first] : std::string("de ") + kMonths[first] + " a " + kMonths[last];
}

// What is not done when a kind is closed ("no se caza").
const char* closed_verb(std::uint8_t kind) {
    switch (kind) {
        case kHunt: return "no se caza";
        case kFish: return "no se pesca";
        case kGather: return "no hay qué recoger";
        case kStone: return "no se saca piedra ni barro";
        case kWood: return "no se corta leña";
        default: return "no se trabaja";
    }
}

// A kind out of its months, in the player's words (QA 9, Iria's wording); no final stop.
std::string out_of_season_text(const ZoneKind& k, std::uint8_t kind) {
    const std::string closed = closed_months(k);
    const std::string reopens = std::string("vuelve en ") + kMonths[k.opening_month()];
    switch (kind) {
        case kHunt:
            return (closed.empty() ? std::string("Ahora") : capital(closed)) + " no se sale a cazar: hay crías y mucho campo (" + reopens + ")";
        case kFish:
            return std::string("Ahora no se manda a nadie al río; pesca quien quiere (se vuelve a mandar gente en ") +
                   kMonths[k.opening_month()] + ")";
        default:
            return (closed.empty() ? std::string("Ahora") : capital(closed)) + " " + closed_verb(kind) + " (" + reopens + ")";
    }
}

std::string days_text(std::int64_t n) { return std::to_string(n) + (n == 1 ? " día" : " días"); }

// P1315: a figure said with «unos», two significant figures at most (127 → 130); the one
// definition is larder_rules::round_digits (the larder's, also the castro's figures).
std::int64_t two_figures(std::int64_t n) { return larder_rules::round_digits(n, 2); }

std::optional<std::int64_t> number(std::string_view text) {
    std::int64_t value = 0;
    const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), value);
    if (error != std::errc{} || end != text.data() + text.size() || text.empty()) return std::nullopt;
    return value;
}

bool has_word(const std::vector<std::string>& words, std::string_view wanted) {
    return std::any_of(words.begin(), words.end(), [&](const std::string& w) { return folded(w) == wanted; });
}

// P1315 (calidad 0082 d, C3 of Uxía's QA 2): food never in kcal out of --pruebas. What a
// zone brings is said in days of food of a house of the castro (`house_day`, the mean kcal a
// day of its houses at full ration), with two significant figures at most.
std::string amount_text(Fixed value, std::uint8_t unit, std::int64_t house_day) {
    char text[48];
    if (unit == kKcal) {
        const std::int64_t kcal = value.floor_int();
        if (house_day <= 0) {
            std::snprintf(text, sizeof text, "%lld kcal", static_cast<long long>(kcal));  // no houses to measure by
            return text;
        }
        std::int64_t days = (kcal + house_day / 2) / house_day;
        if (days == 0) return kcal > 0 ? "menos de un día de comida de una casa" : "nada";
        const bool round = (days >= 100 || days * house_day != kcal) && days > 1;
        days = two_figures(days);
        return std::string(round ? "unos " : "") + (days == 1 ? std::string("un día") : std::to_string(days) + " días") +
               " de comida de una casa";
    } else if (unit == kLoads) {
        std::snprintf(text, sizeof text, "%.0f cargas", value.to_double());
    } else {
        return jornadas_words(value.floor_int() * 2);
    }
    return text;
}

std::string hours_text(std::int64_t minutes) {
    char text[32];
    std::snprintf(text, sizeof text, "%lld h", static_cast<long long>((minutes + 30) / 60));
    return text;
}

}  // namespace

std::string jornadas_words(std::int64_t halves) {
    if (halves <= 0) return "ninguna jornada";  // [→ IRIA]
    if (halves == 1) return "media jornada";
    const std::int64_t whole = halves / 2;
    if (whole >= 10) {
        const std::int64_t n = larder_rules::round_digits((halves + 1) / 2, 2);
        return (n * 2 == halves ? std::to_string(n) : "unas " + std::to_string(n)) + " jornadas";
    }
    std::string text = whole == 1 ? std::string("una jornada") : std::to_string(whole) + " jornadas";
    if (halves % 2 != 0) text += " y media";
    return text;
}

// Why someone says no to an errand; out of season, in the kind's own words.
std::string errand_no_words(const ZonesData& d, std::uint8_t errand, std::uint8_t reason, bool woman) {
    const std::uint8_t ek = errand < d.errands.size() ? d.errands[errand].zone_kind : kNoKind;
    if (reason == kOutOfSeason && ek != kNoKind && ek < d.kinds.size()) return out_of_season_text(d.kinds[ek], ek);
    return zone_reason_words(reason, woman);
}

// Words of the answers and of why nobody went (fixed codes of zone_code).
std::string zone_reason_words(std::uint8_t reason, bool woman) {
    switch (reason) {
        case kTooYoung: return "Soy muy joven para eso";
        case kTooOld: return "Ya no estoy para eso";
        case kIll: return woman ? "Estoy enferma, en cama" : "Estoy enfermo, en cama";
        case kTired: return woman ? "Estoy agotada" : "Estoy agotado";
        case kBaby: return "Con el niño tan pequeño no me voy";
        case kIllAtHome: return "Con un enfermo en casa no me voy";
        case kAlreadyOut: return "Ya tengo un encargo";
        case kHouseOut: return "Ya hay uno de casa fuera";
        case kEnough: return "Esta estación ya hemos dado bastante";
        case kNoArms: return "Si me voy, en casa no queda quien trabaje";
        case kRather: return "No lo veo";
        case kHarvest: return "Con la siega encima, no";
        case kHasField: return "Ya tenemos campo";
        case kFar: return "Ese campo queda lejos";
        case kOutOfSeason: return "En esta época no hay nada que traer de allí";
        case kMourning: return "Estamos de duelo";  // P855 («de duelo»); [→ IRIA] the words
        default: return "";
    }
}

std::string TextGame::zone_why_words(std::uint8_t why, std::uint8_t busy) const {
    switch (why) {
        case kWhySeason: return "no es su tiempo";
        case kWhyBusy: {
            if (agenda_ == nullptr || busy >= agenda_->data().activities.size()) return "no sobra nadie";
            const std::string& id = agenda_->data().activities[busy].id;
            if (id == "segar_trillar") return "en la siega no sobra nadie";
            if (id == "sembrar_escardar") return "con la siembra y la escarda no sobra nadie";
            if (id == "labrar") return "con la labranza no sobra nadie";
            if (id == "construir") return "están todos en la obra";
            if (id == "pastorear") return "están con el ganado";
            if (id == "cuidar") return "están cuidando";
            if (id == "duelo") return "hay una casa de duelo";  // P855; [→ IRIA] the words
            {
                std::string name = agenda_->data().activities[busy].name;
                if (!name.empty() && name[0] >= 'A' && name[0] <= 'Z') name[0] = static_cast<char>(name[0] - 'A' + 'a');
                return "están con " + name;
            }
        }
        case kWhyNobody: return "no queda nadie libre que pueda";
        case kWhyQuota: return "ya está lo de esta temporada";
        case kWhyCleared: return "el monte está aclarado";
        case kWhyNoHouse: return "ninguna casa lo ha cogido";
        case kWhyFeast: return "es día de fiesta";
        case kWhyNotAsked: return "no has pedido gente (va quien quiere)";
        case kWhyPlenty: return "ya sobra";
        default: return "";
    }
}

// Days from today to the end of the next run of months of high wood use
// (the winter still to burn; 0 if no month is of high use).
std::int64_t TextGame::winter_left_days(std::uint16_t high_mask) const {
    const auto high = [&](std::int64_t day) {
        const std::int32_t m = month_of(date_from_days(world_.config().start_year, day).day_of_year);
        return ((static_cast<unsigned>(high_mask) >> m) & 1U) != 0;
    };
    const std::int64_t today = world_.days_elapsed();
    bool seen = false;
    for (std::int64_t d = 0; d <= kDaysPerYear; ++d) {
        if (high(today + d)) {
            seen = true;
        } else if (seen) {
            return d;
        }
    }
    return 0;
}

std::string TextGame::zone_label(const Zone& z) const {
    const ZonesData& d = zones_->data();
    return lower_first(d.kinds[z.kind].name) + " en " + d.sites[z.site].name + " (zona " + std::to_string(z.id) + ")";
}

// The site for a kind from the player's word: a site's own words, or a place
// word (río, monte...) and then the help's best site of that place.
std::optional<std::uint8_t> TextGame::zone_site(std::uint8_t kind, std::string_view word) const {
    const ZonesData& d = zones_->data();
    const std::string w = folded(word);
    for (std::size_t s = 0; s < d.sites.size(); ++s) {
        if (((d.sites[s].kinds >> kind) & 1U) == 0) continue;
        if (folded(d.sites[s].id) == w || has_word(d.sites[s].words, w)) return static_cast<std::uint8_t>(s);
    }
    std::optional<std::uint8_t> best;
    for (std::size_t s = 0; s < d.sites.size(); ++s) {
        const ZoneSite& site = d.sites[s];
        if (((site.kinds >> kind) & 1U) == 0) continue;
        const ZonePlace* place = d.place(site.place);
        const bool named = (place != nullptr && has_word(place->words, w)) ||
                           (agenda_ != nullptr && folded(agenda_->data().places[site.place].id) == w);
        if (!named) continue;
        // A site of that place (Uxía: «zona leña bosque» is the robledal de la vaguada).
        const std::optional<std::uint8_t> pick = static_cast<std::uint8_t>(s);
        if (!pick) continue;
        if (!best) {
            best = pick;
            continue;
        }
        // The player's word: the nearest site that is valid (QA 15), the better one if as near; the
        // help's own choice (P545) is ZonesSystem::help_site.
        const auto key = [&](std::uint8_t x) { return std::tuple(-d.sites[x].minutes, d.sites[x].quality); };
        if (key(*pick) > key(*best)) best = pick;
    }
    return best;
}

std::optional<std::uint8_t> TextGame::zone_place(std::string_view word) const {
    const ZonesData& d = zones_->data();
    const std::string w = folded(word);
    for (const ZonePlace& p : d.places) {
        if (has_word(p.words, w) || folded(agenda_->data().places[p.place].id) == w) return p.place;
    }
    for (const ZoneSite& s : d.sites) {
        if (folded(s.id) == w || has_word(s.words, w)) return s.place;
    }
    return std::nullopt;
}

// «encargo <qué> <lugar>»: who could go, with the sure «no» in grey (P518); also the long text of the card T5.1.
void TextGame::show_errand_who(std::uint8_t errand, std::uint8_t place, std::ostream& out) const {
    const ZonesData& d = zones_->data();
    out << "Quién podría ir a " << lower_first(d.errands[errand].name) << " (entre paréntesis, quien ya sabes que dirá que no):\n";
    std::string open;
    std::string grey;
    for (const PersonId id : world_.people().living()) {
        const Person& p = world_.people().all()[id - 1];
        const std::int64_t age = People::age_years(p, world_.days_elapsed());
        if (p.home != castro_ || age < d.errands[errand].min_age || age > d.params.errand_max_age) continue;
        const std::uint8_t no = zones_->foreseen_no(world_, id, errand, place);
        if (no == kOk) {
            open += (open.empty() ? "  " : ", ") + name_of(id);
        } else {
            grey += "\n  (" + name_of(id) + ": «" + errand_no_words(d, errand, no, p.sex == Sex::Female) + "»)";
        }
    }
    out << (open.empty() ? "  nadie" : open) << grey << "\n";
}

void TextGame::zone_command(const std::string& command, std::span<const std::string_view> words, std::ostream& out) {
    if (zones_ == nullptr || agenda_ == nullptr || !agenda_->enabled()) {
        out << "En esta partida no hay zonas.\n";
        return;
    }
    const ZonesData& d = zones_->data();
    if (command == "zonas") {
        show_zones(out);
        return;
    }
    if (command == "encargo") {
        if (!words.empty() && folded(words[0]) == "volver") {
            const std::vector<PersonId> who = words.size() > 1 ? find_people(words[1]) : std::vector<PersonId>{};
            if (who.size() != 1) {
                out << "Di a quién llamas de vuelta (nombre o número).\n";
                return;
            }
            OrderRequest r;
            r.kind = order_kind::kErrandRecall;
            r.target = who[0];
            send_build(r, out);
            return;
        }
        // «encargo <persona> quemar|rozar»: the house's closed field (order 721, M1b).
        if (mountain_ask(words, out)) return;
        // «encargo <qué> <lugar>»: who could go, with the sure "no" in grey (P518).
        if (words.size() == 2) {
            std::optional<std::uint8_t> errand;
            for (std::size_t e = 0; e < d.errands.size(); ++e) {
                if (folded(d.errands[e].id) == folded(words[0]) || has_word(d.errands[e].words, folded(words[0]))) {
                    errand = static_cast<std::uint8_t>(e);
                }
            }
            const std::optional<std::uint8_t> place = zone_place(words[1]);
            if (errand && place && ((d.errands[*errand].places >> *place) & 1U) != 0) {
                show_errand_who(*errand, *place, out);
                return;
            }
        }
        // ADR 0099, third part (T5.1): «encargo <qué> <lugar> <días>», who could go and, in the card view, its card.
        if (words.size() == 3) {
            std::optional<std::uint8_t> errand;
            for (std::size_t e = 0; e < d.errands.size(); ++e) {
                if (folded(d.errands[e].id) == folded(words[0]) || has_word(d.errands[e].words, folded(words[0]))) {
                    errand = static_cast<std::uint8_t>(e);
                }
            }
            const std::optional<std::uint8_t> place = zone_place(words[1]);
            const std::optional<std::int64_t> days = number(words[2]);
            if (errand && place && days && ((d.errands[*errand].places >> *place) & 1U) != 0) {
                if (*days < 1 || *days > d.params.max_errand_days) {
                    out << "Los días van de 1 a " << d.params.max_errand_days << ".\n";
                    return;
                }
                show_errand_who(*errand, *place, out);
                (void)open_errand_card(*errand, *place, *days, out);
                return;
            }
        }
        if (words.size() < 4) {
            out << "Escribe «encargo <qué> <lugar>» para ver quién podría ir, o «encargo <persona> <qué> <lugar> <días>»: qué es explorar, cazar, pescar, recoger, piedra o\n"
                   "vigilar; el lugar, río, monte, bosque, barrero o fuera (o el nombre de un sitio; mira «zona»).\n";
            return;
        }
        const std::vector<PersonId> who = find_people(words[0]);
        if (who.size() != 1) {
            out << (who.empty() ? "No encuentro a «" : "Hay varias personas llamadas «") << words[0]
                << "»; usa su número (lo ves en «gente»).\n";
            return;
        }
        std::optional<std::uint8_t> errand;
        for (std::size_t e = 0; e < d.errands.size(); ++e) {
            if (folded(d.errands[e].id) == folded(words[1]) || has_word(d.errands[e].words, folded(words[1]))) {
                errand = static_cast<std::uint8_t>(e);
            }
        }
        if (!errand) {
            out << "No sé qué es «" << words[1] << "»: explorar, cazar, pescar, recoger, piedra o vigilar.\n";
            return;
        }
        const std::optional<std::uint8_t> place = zone_place(words[2]);
        if (!place || ((d.errands[*errand].places >> *place) & 1U) == 0) {
            out << "A " << lower_first(d.errands[*errand].name) << " se va a:";
            bool first = true;
            for (std::uint8_t p = 0; p < 32; ++p) {
                if (((d.errands[*errand].places >> p) & 1U) != 0 && p < agenda_->data().places.size()) {
                    out << (first ? " " : ", ") << lower_first(agenda_->data().places[p].name);
                    first = false;
                }
            }
            out << ".\n";
            return;
        }
        const std::optional<std::int64_t> days = number(words[3]);
        if (!days || *days < 1 || *days > d.params.max_errand_days) {
            out << "Los días van de 1 a " << d.params.max_errand_days << ".\n";
            return;
        }
        OrderRequest r;
        r.kind = order_kind::kErrand;
        r.target = who[0];
        r.params = {*errand, *place, *days, 0};
        const std::uint8_t no = zones_->foreseen_no(world_, who[0], *errand, *place);
        send_build(r, out);
        if (*errand == kErrandStone && zones_->plenty(castro_, kStone)) {
            // P1352: what you send goes; the text only says the pile is over its line.
            const CastroZones* c = zones_->castro(castro_);
            const std::int64_t loads = c != nullptr ? larder_rules::pile_loads(c->stone) : 0;
            const bool asked = zones_->pile_asked(castro_) > Fixed::zero();
            out << "Ya sobra piedra (unas " << loads << " cargas, " << (asked ? "más de lo que piden las obras" : "sin obra que la pida")
                << "); va igual, porque lo mandas tú.\n";
        }
        if (no != kOk) {
            out << "Ya sabes lo que dirá: «" << errand_no_words(zones_->data(), static_cast<std::uint8_t>(*errand), no, world_.people().all()[who[0] - 1].sex == Sex::Female)
                << "». Se lo pides igual.\n";
        } else {
            out << "Mañana te dirá si va (en el parte).\n";
        }
        return;
    }
    // zona ...
    if (words.empty()) {
        out << "Zonas: «zona <tipo> <lugar o sitio> [casa] [gente N]». Tipos: campo, pasto, leña, caza, pesca,\n"
               "recolección, piedra. También: «zona sugerir» (la ayuda pinta una zona de cada y un campo por casa),\n"
               "«zona gente <n.º> <N>», «zona ofrecer <n.º> <casa>», «zona quitar <n.º>» y «zonas» (cómo van).\n";
        if (const std::string hint = wood_hint(); !hint.empty()) out << hint << "\n";  // P1552
        out << "Sitios del valle (minutos a pie, tamaño, para qué valen):\n";
        for (std::size_t s = 0; s < d.sites.size(); ++s) out << "  " << zone_site_line(s) << "\n";
        return;
    }
    const std::string sub = folded(words[0]);
    if (sub == "sugerir") {
        const std::vector<OrderRequest> orders = zones_->suggested(world_, castro_, world_.days_elapsed() + 1);
        if (options_.details) {
            for (const OrderRequest& r : orders) send_build(r, out);
            return;
        }
        // QA 0082 (9): one line, not one «Orden N enviada» per zone.
        std::ostringstream each;
        std::size_t zones = 0, fields = 0;
        for (const OrderRequest& r : orders) {
            const std::size_t before = world_.orders().all().size();
            send_build(r, each);
            if (world_.orders().all().size() == before) continue;
            (r.params[0] == zone_code::kField ? fields : zones) += 1;
        }
        const auto many = [](std::size_t n, const char* one, const char* more) {
            return std::to_string(n) + " " + (n == 1 ? one : more);
        };
        if (zones + fields == 0) {
            out << (orders.empty() ? "La ayuda no ve nada más que marcar: cada trabajo ya tiene su zona y cada casa su campo.\n"
                                   : "La cola no admite más órdenes.\n");
            return;
        }
        out << "La ayuda marca " << (zones > 0 ? many(zones, "zona", "zonas") : std::string())
            << (zones > 0 && fields > 0 ? " y " : "") << (fields > 0 ? many(fields, "campo", "campos") : std::string())
            << "; se marcan mañana, antes del trabajo («zonas» para verlas).\n";
        return;
    }
    if (sub == "quitar" || sub == "gente" || sub == "ofrecer") {
        const std::optional<std::int64_t> n = words.size() > 1 ? number(words[1]) : std::nullopt;
        if (!n || *n < 1) {
            out << "Di el número de la zona (lo ves en «zonas»).\n";
            return;
        }
        // Checked here, in words (Uxía, QA 5), before the core says it in codes.
        const Zone* zone = zones_->zone(static_cast<ZoneId>(*n));
        if (zone == nullptr || !zone->open || zone->settlement != castro_) {
            bool coming = false;
            for (const Order& o : world_.orders().all()) {
                coming = coming || (o.status == OrderStatus::kPending && o.kind == order_kind::kZoneMark && o.target == castro_);
            }
            out << "No hay zona " << *n << (coming ? " todavía: las que has marcado salen mañana; vuelve a pedirlo entonces.\n" : " (mira «zonas»).\n");
            return;
        }
        if (sub == "gente" && zone->kind == kPasture) {
            out << "El pasto es de quien quiera: ahí no se manda gente.\n";
            return;
        }
        if (sub == "gente" && d.kinds[zone->kind].command == kHouse) {
            out << "Al campo va la casa que lo tiene; no se manda gente.\n";
            return;
        }
        if (sub == "ofrecer" && zone->kind != kField) {
            out << "Solo los campos se ofrecen a una casa; " << zone_label(*zone) << " la trabaja quien mande la agenda.\n";
            return;
        }
        OrderRequest r;
        r.target = static_cast<std::uint32_t>(*n);
        if (sub == "quitar") {
            r.kind = order_kind::kZoneRemove;
        } else if (sub == "gente") {
            const std::optional<std::int64_t> people = words.size() > 2 ? number(words[2]) : std::nullopt;
            if (!people || *people < 0 || *people > d.kinds[zone->kind].max_people) {
                out << "Di cuánta gente pides por franja: de 0 (va quien quiera) a " << d.kinds[zone->kind].max_people << ".\n";
                return;
            }
            r.kind = order_kind::kZonePeople;
            r.params[0] = *people;
        } else {
            const std::vector<PersonId> who = words.size() > 2 ? find_people(words[2]) : std::vector<PersonId>{};
            if (who.size() != 1) {
                out << "Di la casa: una persona de ella (nombre o número).\n";
                return;
            }
            r.kind = order_kind::kZoneOffer;
            r.params[0] = who[0];
        }
        send_build(r, out);
        return;
    }
    std::optional<std::uint8_t> kind;
    for (std::size_t k = 0; k < d.kinds.size(); ++k) {
        if (folded(d.kinds[k].id) == sub || has_word(d.kinds[k].words, sub)) kind = static_cast<std::uint8_t>(k);
    }
    if (!kind) {
        out << "No sé qué zona es «" << words[0] << "»: campo, pasto, leña, caza, pesca, recolección o piedra.\n";
        return;
    }
    if (words.size() < 2) {
        out << "Di dónde: un lugar (río, monte, bosque, campo, barrero) o un sitio (mira «zona»).\n";
        return;
    }
    // A site of several words («tierras de abajo», «la vega del río»): the longest that names one.
    std::optional<std::uint8_t> site;
    std::size_t used = 2;
    for (std::size_t j = std::min<std::size_t>(words.size(), 6); j > 2 && !site; --j) {
        std::string joined;
        for (std::size_t w = 1; w < j; ++w) joined += (w > 1 ? " " : "") + std::string(words[w]);
        const std::string f = folded(joined);
        for (std::size_t sx = 0; sx < d.sites.size(); ++sx) {
            if (((d.sites[sx].kinds >> *kind) & 1U) == 0) continue;
            const std::string name = folded(d.sites[sx].name);
            const std::size_t space = name.find('_');
            if (name == f || (space != std::string::npos && name.substr(space + 1) == f)) {
                site = static_cast<std::uint8_t>(sx);
                used = j;
                break;
            }
        }
    }
    if (!site) site = zone_site(*kind, words[1]);
    if (!site) {
        out << "Allí no se puede marcar " << lower_first(d.kinds[*kind].name) << ". Sitios que valen:";
        bool first = true;
        for (const ZoneSite& s : d.sites) {
            if (((s.kinds >> *kind) & 1U) == 0) continue;
            out << (first ? " " : ", ") << s.name;
            first = false;
        }
        out << ".\n";
        return;
    }
    OrderRequest r;
    r.kind = order_kind::kZoneMark;
    r.target = castro_;
    r.params = {*kind, *site, 0, 0};
    for (std::size_t i = used; i < words.size(); ++i) {
        if (folded(words[i]) == "gente" && i + 1 < words.size()) {
            const std::optional<std::int64_t> people = number(words[i + 1]);
            if (!people || *people < 1 || *people > d.kinds[*kind].max_people) {
                out << "La gente por franja va de 1 a " << d.kinds[*kind].max_people << ".\n";
                return;
            }
            r.params[3] = *people;
            ++i;
            continue;
        }
        if (*kind != kField) {
            out << "Solo un campo se ofrece a una casa; las zonas comunales las trabaja quien mande la agenda.\n";
            return;
        }
        // A house by a person's name (QA 15): only the living of this castro count.
        std::vector<PersonId> who;
        for (const PersonId id : find_people(words[i])) {
            const Person& p = world_.people().all()[id - 1];
            if (p.alive_on(world_.days_elapsed()) && p.home == castro_) who.push_back(id);
        }
        if (who.size() != 1) {
            if (who.empty()) {
                out << "No encuentro a «" << words[i] << "» en " << settlement_name(castro_)
                    << "; usa el número de una persona de la casa (lo ves en «gente»).\n";
            } else {
                out << "Hay " << who.size() << " personas llamadas «" << words[i] << "» aquí:";
                for (std::size_t j = 0; j < who.size(); ++j) {
                    out << (j == 0 ? " " : j + 1 == who.size() ? " y " : ", ") << name_of(who[j]);
                }
                out << "; usa el número.\n";
            }
            return;
        }
        r.params[2] = who[0];
    }
    // The same zone again, or a field where no more fit (Uxía, QA 1 and 5).
    const std::int32_t pending_here = zones_coming(*kind, *site);
    if (*kind != kField) {
        const Zone* same = nullptr;
        for (const Zone& z : zones_->zones()) {
            if (z.open && z.settlement == castro_ && z.kind == *kind && z.site == *site) same = &z;
        }
        if (same != nullptr || pending_here > 0) {
            out << "Ya hay una zona de " << lower_first(d.kinds[*kind].name) << " en " << d.sites[*site].name
                << (same != nullptr ? " (zona " + std::to_string(same->id) + ")" : std::string(" (sale mañana)")) << ".\n";
            return;
        }
    } else if (zones_->fields_on(castro_, *site) + pending_here >= zones_->fields_fit(*site)) {
        out << "En " << d.sites[*site].name << " ya no cabe otro campo (caben " << zones_->fields_fit(*site)
            << "); prueba en otro sitio (mira «zona»).\n";
        return;
    }
    send_build(r, out);
    if (*kind == kField && r.params[2] != 0) out << "Mañana sabrás si la casa lo coge.\n";
    // Most adults on a common work: the zone will get few people until it ends (P516).
    if (*kind != kField && agenda_ != nullptr) {
        std::size_t adults = 0;
        std::size_t building = 0;
        for (const PersonId id : world_.people().living()) {
            const Person& p = world_.people().all()[id - 1];
            if (p.home != castro_ || People::age_years(p, world_.days_elapsed()) < 16) continue;
            ++adults;
            for (std::size_t s = 0; s < 2; ++s) {
                const SlotPlan* plan = agenda_->plan(id, s);
                if (plan != nullptr && agenda_->data().activities[plan->activity].id == "construir") {
                    ++building;
                    break;
                }
            }
        }
        if (adults > 0 && building * 2 > adults) out << "Ahora casi todos están en la obra: aquí irá poca gente hasta que acabe.\n";
    }
}

std::int32_t TextGame::zones_coming(std::uint8_t kind, std::uint8_t site) const {
    std::int32_t n = 0;
    for (const Order& o : world_.orders().all()) {
        if (o.status == OrderStatus::kPending && o.kind == order_kind::kZoneMark && o.target == castro_ && o.params[0] == kind &&
            o.params[1] == site) {
            ++n;
        }
    }
    return n;
}

// A site of the valley as «zona» lists it: the walk, its size and what it is good for.
std::string TextGame::zone_site_line(std::size_t site) const {
    const ZonesData& d = zones_->data();
    const ZoneSite& s = d.sites[site];
    std::string line = capital(s.name) + ": " + std::to_string(s.minutes) + " min, ";
    if (((s.kinds >> kFish) & 1U) != 0) {
        // A stretch of river: its water in m2, not "0 ha" (P516).
        const std::int64_t m2 = (s.hectares * Fixed::from_int(10000)).floor_int();
        line += "un tramo de unos " + std::to_string(m2 >= 1000 ? ((m2 + 500) / 1000) * 1000 : ((m2 + 50) / 100) * 100) + " m² de agua;";
    } else {
        line += std::to_string(s.hectares.floor_int()) + " ha;";
    }
    std::vector<std::string> uses;
    for (std::size_t k = 0; k < d.kinds.size(); ++k) {
        if (((s.kinds >> k) & 1U) != 0) uses.push_back(lower_first(d.kinds[k].name));
    }
    for (std::size_t j = 0; j < uses.size(); ++j) line += (j == 0 ? " " : j + 1 == uses.size() ? " y " : ", ") + uses[j];
    return line + ".";
}

// The first line of a zone in «zonas», without its margin.
std::string TextGame::zone_head_line(const Zone& z) const {
    const ZonesData& d = zones_->data();
    const ZoneKind& k = d.kinds[z.kind];
    const std::int32_t walk = zones_->walk_minutes(z);
    std::string line = std::to_string(z.id) + ". " + k.name + " en " + d.sites[z.site].name + " · " + std::to_string(walk) + " min a pie" +
                       (walk > d.params.far_minutes ? " (lejos)" : "");
    if (k.command == kHouse) {
        // QA 0082 (9): a field zone nobody took is not a field without a house: every house has
        // its field (the mountain's, «monte»); nobody works this zone.
        // P1540: the house by its head; Iria's words for the field of each house (§17.15 5).
        line += " · " + (z.owner != kNobody ? "de la casa de " + head_name(house_head(z.owner))
                                            : std::string("ninguna casa la ha cogido (cada casa trabaja su campo; dónde está, en «monte»)"));
    } else if (z.people == 0 || z.kind == kPasture) {
        line += " · va quien quiera";
    } else {
        // What is asked, not a cap (QA 13): who goes on their own comes too.
        const bool morning = (k.slot_mask & 1U) != 0;
        const bool afternoon = (k.slot_mask & 2U) != 0;
        line += " · pides al menos " + std::to_string(z.people) +
                (morning && afternoon ? " por la mañana y otros tantos por la tarde" : morning ? " por la mañana" : " por la tarde");
    }
    // P1306, P1352: the zone stays marked; the agenda sends nobody while it is over its line.
    if (zones_->limit(z) == kWhyPlenty) line += " (parada: sobra)";
    return line;
}

// What tomorrow's orders mark, as «zonas» says it («campo en la vega del río (para la casa de ...)»).
std::vector<std::string> TextGame::zones_coming_words(std::optional<std::uint8_t> site) const {
    const ZonesData& d = zones_->data();
    std::vector<std::string> coming;
    for (const Order& o : world_.orders().all()) {
        if (o.status != OrderStatus::kPending || o.kind != order_kind::kZoneMark || o.target != castro_) continue;
        if (o.params[0] < 0 || static_cast<std::size_t>(o.params[0]) >= d.kinds.size() || o.params[1] < 0 ||
            static_cast<std::size_t>(o.params[1]) >= d.sites.size() || (site && o.params[1] != *site)) {
            continue;
        }
        std::string item = lower_first(d.kinds[static_cast<std::size_t>(o.params[0])].name) + " en " + d.sites[static_cast<std::size_t>(o.params[1])].name;
        if (o.params[2] != 0) item += " (para la casa de " + head_name(house_head(static_cast<PersonId>(o.params[2]))) + ")";
        coming.push_back(item);
    }
    return coming;
}

std::vector<TextGame::ZoneMark> TextGame::zone_marks() const {
    std::vector<ZoneMark> marks;
    if (zones_ == nullptr || agenda_ == nullptr || vida() || castro_ == kNoSettlement) return marks;
    for (const Zone& z : zones_->zones()) {
        if (!z.open || z.settlement != castro_) continue;
        marks.push_back({z.id, z.owner != kNobody ? agenda_->household_of(z.owner) : kNobody, z.kind, z.site, z.people, zones_->limit(z) == kWhyPlenty});
    }
    for (const Order& o : world_.orders().all()) {
        if (o.status != OrderStatus::kPending || o.kind != order_kind::kZoneMark || o.target != castro_) continue;
        const PersonId house = static_cast<PersonId>(o.params[2]);
        marks.push_back({kNoZone, house != kNobody ? agenda_->household_of(house) : kNobody, static_cast<std::uint8_t>(o.params[0]),
                         static_cast<std::uint8_t>(o.params[1]), static_cast<std::uint8_t>(o.params[3]), false});
    }
    return marks;
}

std::uint32_t TextGame::zone_kinds_open(std::uint8_t site) const {
    if (zones_ == nullptr || vida() || castro_ == kNoSettlement || site >= zones_->data().sites.size()) return 0;
    std::uint32_t kinds = zones_->data().sites[site].kinds;
    if (((kinds >> kField) & 1U) != 0 && zones_->fields_on(castro_, site) + zones_coming(kField, site) >= zones_->fields_fit(site)) {
        kinds &= ~(1U << kField);
    }
    for (const ZoneMark& m : zone_marks()) {
        if (m.site == site && m.kind != kField) kinds &= ~(1U << m.kind);
    }
    return kinds;
}

std::vector<std::uint32_t> TextGame::errand_codes(std::uint32_t site) const {
    std::vector<std::uint32_t> codes;
    if (zones_ == nullptr || agenda_ == nullptr || !agenda_->enabled() || vida() || castro_ == kNoSettlement) return codes;
    const ZonesData& d = zones_->data();
    for (std::size_t e = 0; e < d.errands.size(); ++e) {
        for (const ZonePlace& p : d.places) {
            if (p.place >= 32 || ((d.errands[e].places >> p.place) & 1U) == 0) continue;
            if (site < d.sites.size() && d.sites[site].place != p.place) continue;
            codes.push_back(static_cast<std::uint32_t>(e) | static_cast<std::uint32_t>(p.place) << 8);
        }
    }
    return codes;
}

std::string TextGame::errand_words(std::uint32_t what, std::uint32_t code, PersonId person) const {
    const std::vector<std::uint32_t> codes = errand_codes(0xFFFFFFFFU);
    if (std::find(codes.begin(), codes.end(), code) == codes.end()) return {};
    const ZonesData& d = zones_->data();
    const auto errand = static_cast<std::uint8_t>(code & 0xFF);
    const auto place = static_cast<std::uint8_t>(code >> 8);
    if (what == 0) {
        for (const ZonePlace& p : d.places) {
            if (p.place == place) return d.errands[errand].name + " " + p.in;
        }
    }
    if (what == 1) return d.errands[errand].id + " " + agenda_->data().places[place].id;
    if (what != 2 || person == kNobody || person > world_.people().all().size()) return {};
    const Person& p = world_.people().all()[person - 1];
    if (!p.alive_on(world_.days_elapsed()) || p.home != castro_) return {};
    const std::uint8_t no = zones_->foreseen_no(world_, person, errand, place);
    return no == kOk ? std::string() : errand_no_words(d, errand, no, p.sex == Sex::Female);
}

std::string TextGame::zone_house_words(PersonId house) const {
    if (house == kNobody || agenda_ == nullptr || house > world_.people().all().size() || agenda_->household_of(house) != house) return {};
    return "la casa de " + head_name(house_head(house));
}

// What the game says of a site on the ground (Unreal, galsim_game_zone_text): its line of «zona», what
// tomorrow marks there, its fields as «monte» has them and its zones as «zonas» does.
std::string TextGame::zone_site_sheet(std::uint8_t site) const {
    if (zones_ == nullptr || vida() || castro_ == kNoSettlement || site >= zones_->data().sites.size()) return {};
    std::string sheet = zone_site_line(site);
    const std::vector<std::string> coming = zones_coming_words(site);
    if (!coming.empty()) sheet += "\nMañana se marcan: " + list_words(coming) + ".";
    if (mountain_ != nullptr && mountain_->enabled_for(castro_)) {
        if (const std::string words = mountain_pasture_words(site); !words.empty()) sheet += "\n" + capital(words) + ".";
        for (const MountainField& f : mountain_->fields()) {
            if (f.site == site) sheet += "\n" + mountain_field_line(f);
        }
    }
    for (const Zone& z : zones_->zones()) {
        if (!z.open || z.settlement != castro_ || z.site != site) continue;
        sheet += "\n" + zone_head_line(z);
    }
    return sheet;
}

std::int64_t TextGame::house_day_kcal() const {
    if (food_ == nullptr || !food_->enabled_for(castro_)) return 0;
    std::int64_t sum = 0;
    std::int64_t n = 0;
    for (const HouseFood& h : food_->houses(world_, castro_)) {
        sum += h.need_day;
        ++n;
    }
    return n > 0 ? sum / n : 0;
}

std::string TextGame::field_offer_hint(const Zone& z, PersonId refused) const {
    const PersonId next = zones_->house_to_offer(world_, z, refused);
    if (next == kNobody) {
        // Iria (tarjetas-frases.md §6, 5): no order sends a field, so the text does not offer it (0098: no new mechanics).
        return "Nadie más quiere ese campo. Déjalo o quítalo («zona quitar " + std::to_string(z.id) + "»).";
    }
    // The name typed finds the person (find_people), or the number when it is not unique.
    const PersonId head = house_head(next);
    const bool unique = find_people(plain_name(head)).size() == 1;
    const std::string word = unique ? plain_name(head) : std::to_string(next);
    return "Ofréceselo a la casa de " + head_name(head) + ": «zona ofrecer " + std::to_string(z.id) + " " + word + "».";
}

// P1552 (demo-unreal.md §17.2, §17.3 point 5): the line that sends the player to mark where the
// firewood is cut, while El común has no wood zone (open, or marked for tomorrow). The third card
// of day 1 in Unreal (galsim_game_wood_hint); empty with one. [→ IRIA] the words.
std::string TextGame::wood_hint() const {
    if (zones_ == nullptr || vida() || castro_ == kNoSettlement) return {};
    for (const Zone& z : zones_->zones()) {
        if (z.open && z.settlement == castro_ && z.kind == kWood) return {};
    }
    for (const Order& o : world_.orders().all()) {
        if (o.status == OrderStatus::kPending && o.kind == order_kind::kZoneMark && o.params[0] == kWood) return {};
    }
    return "Nadie corta leña para el castro: marca dónde se corta («zona leña monte»).";
}

void TextGame::show_zones(std::ostream& out) const {
    const ZonesData& d = zones_->data();
    const std::int64_t hd = house_day_kcal();
    const CastroZones* c = zones_->castro(castro_);
    const auto named = [&](PersonId id) { return name_of(id); };
    if (const std::string hint = wood_hint(); !hint.empty()) out << hint << "\n";  // P1552
    // P1540 (Iria, calidad-0082 §17.15 5): what tomorrow's orders mark (the text already counts them, P686).
    const std::string coming_line = list_words(zones_coming_words(std::nullopt));
    if (c == nullptr) {
        out << (!coming_line.empty() ? "Todavía no hay zonas. Mañana se marcan: " + coming_line + ".\n"
                                : "Todavía no hay zonas: márcalas con «zona» (o «zona sugerir»).\n");
        return;
    }
    const std::int32_t month = month_of(world_.date().day_of_year);
    out << "Zonas de Castrolandín (" << season_name_es(season_of(world_.date().day_of_year))
        << "; lo de «esta estación» empieza a contar con ella):\n";
    if (!coming_line.empty()) out << "  Mañana se marcan: " << coming_line << ".\n";
    for (const Zone& z : zones_->zones()) {
        if (!z.open || z.settlement != castro_) continue;
        const ZoneKind& k = d.kinds[z.kind];
        out << "  " << zone_head_line(z) << "\n";
        if (k.command == kHouse && z.owner == kNobody) {
            // A field nobody took (QA 14): offer it again or let it go.
            // Skip the house that said no last (scanning back the log is cheap: one call per field shown).
            PersonId last_no = kNobody;
            const std::span<const Event> log = world_.events().events();
            for (auto it = log.rbegin(); it != log.rend(); ++it) {
                if (it->kind == event_kind::kZoneOffered && it->subject == z.id && (it->value & 0xFF) != kYes) {
                    last_no = it->object;
                    break;
                }
            }
            out << "     " << field_offer_hint(z, last_no) << "\n";
        }
        // Today: who went, or why not.
        std::string who;
        std::size_t count = 0;
        std::array<std::int32_t, 2> in_slot{0, 0};  // who worked here in each slot, sent or on their own
        for (const PersonId id : world_.people().living()) {
            bool listed = false;
            for (std::size_t s = 0; s < 2; ++s) {
                if (zones_->worked_zone(id, s) != z.id) continue;
                ++in_slot[s];
                if (listed) continue;
                listed = true;
                if (count < 4) who += (count == 0 ? "" : ", ") + named(id);
                ++count;
            }
        }
        out << "     hoy: " << (count == 0 ? std::string("nadie") : who + (count > 4 ? " y " + std::to_string(count - 4) + " más" : ""));
        for (std::size_t s = 0; s < 2; ++s) {
            if (((k.slot_mask >> s) & 1U) == 0 || z.why[s] == kWhyOk || z.why[s] == kWhyNotAsked) continue;
            if (k.command == kDirect && z.people == 0) continue;  // "va quien quiera": nothing asked (P516)
            if (in_slot[s] >= z.asked[s]) continue;  // those on their own already make what was asked
            out << " · " << (s == 0 ? "por la mañana " : "por la tarde ") << std::to_string(z.got[s]) << " de "
                << std::to_string(z.asked[s]) << ": " << zone_why_words(z.why[s], z.busy[s]);
        }
        out << "\n";
        const auto range = zones_->season_range(z, month, *agenda_);
        out << "     esta estación: " << jornadas_words(z.season_slots) << ", " << hours_text(z.season_minutes)
            << " de trabajo y " << hours_text(z.season_walk) << " de camino";
        if (k.unit != kDays) out << "; trae " << amount_text(z.season_yield, k.unit, hd);
        const std::string reopens = std::string("vuelve en ") + kMonths[k.opening_month()];
        if (k.unit == kDays) {
            // Fields and pastures ask for work; they do not yield it (P516).
            out << "\n     pide unas " << two_figures(range.first.floor_int()) << " horas de trabajo por estación";
        } else if (!k.in_season(month) || range.second <= Fixed::zero()) {
            // Out of its time (QA 9), not "0 kcal a 0 kcal".
            out << "\n     " << out_of_season_text(k, z.kind);
        } else {
            out << "\n     rinde por estación (con " << std::max(1, static_cast<int>(z.people)) << " por franja): ";
            std::string low = amount_text(range.first, k.unit, hd);
            const std::string high = amount_text(range.second, k.unit, hd);
            // «de unos 12 a unos 40 días de comida de una casa» (P1315), the unit said once.
            const std::string unit = " de comida de una casa";
            if (low.size() > unit.size() && low.ends_with(unit) && high.ends_with(unit)) {
                low.resize(low.size() - unit.size());
                if (const std::string days = " días"; low.ends_with(days)) low.resize(low.size() - days.size());
                out << "de " << low << " a " << high;
            } else {
                out << amount_text(range.first, k.unit, hd) << " a " << amount_text(range.second, k.unit, hd);
            }
        }
        if (k.model != kNoStock) {
            const char* word = z.word == kHolds ? (k.model == kRegrowth ? "el monte da leña" : z.kind == kFish ? "el río aguanta" : "el monte aguanta")
                               : z.word == kQuotaDone ? "ya está lo de esta temporada"
                               : z.word == kStrained ? (k.model == kRegrowth ? "se va aclarando" : "se resiente")
                                                     : (k.model == kRegrowth ? "aclarado" : "agotado");
            out << " · " << word;
            if (z.word == kQuotaDone) out << " (" << reopens << ")";
            if (k.model == kLogistic) {
                // What the quota counts (QA 11): everything taken here this season, not only the zone's turns.
                out << "\n     esta temporada se ha sacado de aquí " << amount_text(z.year_taken, k.unit, hd)
                    << " (la zona, quien va por su cuenta y los encargos); el cupo es el "
                    << (k.quota * Fixed::from_int(100)).floor_int() << " % de lo que hay";
            }
        }
        // The mountain (ADR 0075): the field, the pasture, the path.
        if (const std::string m = mountain_zone_word(z); !m.empty()) out << "\n     el sitio: " << m;
        out << "\n";
        // What the zone saved against going where it falls (QA 3, the director's «más eficaces»).
        if (z.season_slots > 0) {
            const ZonePlace* zp = d.place(d.sites[z.site].place);
            const double unzoned_walk = c->slots[z.kind] > 0 ? static_cast<double>(c->walk[z.kind]) / static_cast<double>(c->slots[z.kind])
                                                            : (zp != nullptr ? 2.0 * zp->minutes : 0.0);
            const double saved_h = (unzoned_walk * static_cast<double>(z.season_slots) - static_cast<double>(z.season_walk)) / 60.0;
            char line[200];
            if (saved_h >= 0.5) {
                std::snprintf(line, sizeof line, "     esta estación os ha ahorrado %.0f h de camino frente a ir donde caiga", saved_h);
            } else if (saved_h <= -0.5) {
                std::snprintf(line, sizeof line, "     esta estación os ha costado %.0f h más de camino que ir donde caiga (queda más lejos)", -saved_h);
            } else {
                std::snprintf(line, sizeof line, "     esta estación, el mismo camino que ir donde caiga");
            }
            out << line;
            const double zone_hours = static_cast<double>(z.season_minutes + z.season_walk) / 60.0;
            const double free_hours = static_cast<double>(c->minutes[z.kind] + c->walk[z.kind]) / 60.0;
            if (k.unit != kDays && zone_hours > 0 && free_hours > 0 && c->yield[z.kind] > Fixed::zero()) {
                const double here = z.season_yield.to_double() / zone_hours;
                const double there = c->yield[z.kind].to_double() / free_hours;
                const char* unit = "cargas";
                const double diff = here - there;
                const char* more = diff >= 0 ? "más" : "menos";
                if (k.unit == kKcal) {
                    // P1315: the food, without kcal: how much more (or less) an hour, in a share.
                    std::snprintf(line, sizeof line, "; rinde un %.0f %% %s por hora que donde caiga",
                                  100.0 * (diff >= 0 ? diff : -diff) / there, more);
                } else {
                    std::snprintf(line, sizeof line, "; %.2f %s %s por hora que donde caiga (%.2f frente a %.2f)",
                                  diff >= 0 ? diff : -diff, unit, more, here, there);
                }
                std::string text = line;
                if (k.unit != kKcal) std::replace(text.begin(), text.end(), '.', ',');  // Spanish decimals
                out << text;
            }
            out << "\n";
        }
    }
    // Where it falls: the work without zone.
    out << "  Sin zona (donde caiga), esta estación:";
    bool any = false;
    for (std::size_t k = 0; k < kKinds; ++k) {
        if (c->slots[k] == 0) continue;
        any = true;
        out << "\n     " << d.kinds[k].name << ": " << hours_text(c->minutes[k]) << " de trabajo y " << hours_text(c->walk[k])
            << " de camino";
        if (d.kinds[k].unit != kDays) out << "; trae " << amount_text(c->yield[k], d.kinds[k].unit, hd);
    }
    if (!any) out << " nada";
    out << "\n";
    std::int64_t houses = 0;
    for (const PersonId id : world_.people().living()) {
        if (world_.people().all()[id - 1].home == castro_ && agenda_->household_of(id) == id) ++houses;
    }
    const ZoneKind& wood = d.kinds[kWood];
    const bool high = ((static_cast<unsigned>(wood.high_use_mask) >> month) & 1U) != 0;
    const Fixed per_day = (high ? wood.use_high : wood.use_low) * Fixed::from_int(static_cast<std::int32_t>(houses));
    // The woodpile burns every day (wood_burnt: use_high/use_low per house, ADR 0055 §2): QA 4 and 16.
    const std::int64_t wood_days = per_day > Fixed::zero() ? (c->wood / per_day).floor_int() : -1;
    if (c->wood < Fixed::one()) {
        out << "  Leñera vacía";
    } else {
        out << "  Leñera: " << amount_text(c->wood, kLoads, hd);
        if (wood_days >= 0) out << " (para unos " << days_text(two_figures(wood_days)) << ")";
    }
    std::string wood_line;  // P1352: why they still cut with a big woodpile (Iria, §13.5)
    bool wood_zone_open = false;
    for (const Zone& z : zones_->zones()) wood_zone_open = wood_zone_open || (z.open && z.settlement == castro_ && z.kind == kWood);
    if (wood_zone_open && wood_days >= 0 && !zones_->plenty(castro_, kWood) && wood_days >= winter_left_days(wood.high_use_mask)) {
        // Iria (0082 e): no second count of days next to the «Leñera» one; say where they stop.
        wood_line = "  Leña: ya cortan la del invierno que viene; paran cuando haya para unos " +
                    days_text(d.params.wood_plenty_days) + ".\n";
    }
    const std::int64_t loads = larder_rules::pile_loads(c->stone);  // QA 0082 (9): as the despensa
    out << " · montón de piedra y barro: " << loads << (loads == 1 ? " carga" : " cargas") << " · comida del monte y del río desde "
        << "que se cuenta: " << amount_text(Fixed::from_int(static_cast<std::int32_t>(std::min<std::int64_t>(c->kcal_brought, 2000000000))), kKcal, hd)
        << "\n" << wood_line;
    // Winter coming with little wood: say what to do (QA 4).
    const bool winter_ahead = month >= 8 || month <= 1;  // September to February
    if (winter_ahead && wood_days >= 0 && wood_days < 30) {
        const Zone* wood_zone = nullptr;
        for (const Zone& z : zones_->zones()) {
            if (z.open && z.settlement == castro_ && z.kind == kWood && wood_zone == nullptr) wood_zone = &z;
        }
        out << "  La leña no llega al invierno: ";
        if (wood_zone != nullptr) {
            out << "sube la gente de la zona " << wood_zone->id << " («zona gente " << wood_zone->id << " "
                << std::min<int>(wood.max_people, wood_zone->people + 2) << "»).\n";
        } else {
            out << "marca una zona de leña («zona leña monte»).\n";
        }
    }
    bool header = false;
    for (const Errand& e : zones_->errands()) {
        if (!header) out << "  Encargos:\n";
        header = true;
        const std::int64_t today = world_.days_elapsed();
        const ZonePlace* zp = d.place(e.place);
        out << "     " << named(e.person) << ": " << lower_first(d.errands[e.kind].name) << " "
            << (zp != nullptr ? zp->in : "en " + lower_first(agenda_->data().places[e.place].name));
        if (e.start_day > today) {
            out << ", sale dentro de " << days_text(e.start_day - today);
        } else {
            const std::int64_t left = e.start_day + e.days - 1 - today;
            out << (left <= 0 ? std::string(", vuelve esta noche") : ", vuelve dentro de " + days_text(left));
        }
        out << "\n";
    }
}

std::string TextGame::zone_event_line(const Event& e) const {
    if (zones_ == nullptr) return {};
    const ZonesData& d = zones_->data();
    const std::int64_t hd = e.kind == event_kind::kErrandBack ? house_day_kcal() : 0;
    const std::span<const Person> all = world_.people().all();
    const auto named = [&](PersonId id) { return name_of(id); };
    // «No lo veo» says why (QA 8): it is the trust of the house (0055 §4).
    const auto trust_words = [&](PersonId id) -> std::string {
        if (assembly_ == nullptr) return {};
        const std::optional<std::int32_t> trust = assembly_->trust_of(id);
        // No trust yet (nothing voted): the core counts it as "bastante" (ZonesSystem::yes_chance).
        if (!trust) return " (aún no sabe si fiarse de ti: no le has llevado nada a la asamblea; esta vez no lo ve claro)";
        const AssemblyParams& ap = assembly_->data().params;
        if (*trust >= ap.trust_much) return " (se fía de ti, pero esta vez no lo ve claro)";
        if (*trust >= ap.trust_enough) return " (se fía de ti, pero no del todo)";
        if (*trust >= ap.trust_little) return " (te escucha poco y no se fía)";
        return " (no se fía de ti)";
    };
    switch (e.kind) {
        case event_kind::kZoneMarked: {
            const Zone* z = zones_->zone(e.subject);
            return z != nullptr ? "se marca la zona de " + zone_label(*z) + "." : std::string();
        }
        case event_kind::kZoneOffered: {
            const Zone* z = zones_->zone(e.subject);
            if (z == nullptr || e.object == kNobody || e.object > all.size()) return {};
            const auto answer = static_cast<std::uint8_t>(e.value & 0xFF);
            const auto reason = static_cast<std::uint8_t>((e.value >> 8) & 0xFF);
            // P1540: one name per house, its head's (head_name(house_head)), as every screen.
            const std::string house = "la casa de " + head_name(house_head(static_cast<PersonId>(e.object)));
            if (answer == kYes) return house + " coge el campo " + of(d.sites[z->site].name) + ".";
            // P1540 (Iria, calidad-0082 §17.15 5): what it costs, and the house to offer it to (never
            // one that said no to that site, nor a sure «no»), with names, as it is typed.
            const std::string why = reason == kFar ? std::string("le queda lejos")
                                                   : "«" + zone_reason_words(reason, all[e.object - 1].sex == Sex::Female) + "»" +
                                                         (reason == kRather ? trust_words(e.object) : std::string());
            std::string line = house + " no quiere el campo " + std::to_string(z->id) + " " + of(d.sites[z->site].name) + ": " + why +
                               ". Sin campo propio, su gente trabaja donde caiga, con más camino.";
            // The next house to ask (P514), if the field is still free.
            if (z->open && z->owner == kNobody) line += " " + field_offer_hint(*z, static_cast<PersonId>(e.object));
            return line;
        }
        case event_kind::kZoneChanged: {
            const Zone* z = zones_->zone(e.subject);
            if (z == nullptr) return {};
            const auto change = static_cast<std::uint8_t>(e.value & 0xFF);
            const auto detail = static_cast<std::uint8_t>((e.value >> 8) & 0xFF);
            const ZoneKind& k = d.kinds[z->kind];
            switch (change) {
                case kChangeRemoved: return "se deja la zona de " + zone_label(*z) + ".";
                case kChangeOwnerGone: return "la casa del campo " + of(d.sites[z->site].name) + " ya no está: queda sin casa.";
                case kChangePeople: return zone_label(*z) + ": " + std::to_string(detail) + " por franja.";
                case kChangeWord:
                    if (k.model == kRegrowth) {
                        return detail == kCleared ? "el monte de leña " + of(d.sites[z->site].name) + " está aclarado."
                               : detail == kStrained ? "el monte de leña " + of(d.sites[z->site].name) + " se va aclarando."
                                                     : "el monte de leña " + of(d.sites[z->site].name) + " se ha recuperado.";
                    }
                    return detail == kHolds ? zone_label(*z) + (z->kind == kFish ? ": el río aguanta otra vez." : ": el monte aguanta otra vez.")
                           : detail == kQuotaDone ? zone_label(*z) + ": ya está lo de esta temporada; lo que queda, para la que viene (vuelve en " +
                                                        kMonths[k.opening_month()] + ")."
                           : detail == kStrained ? zone_label(*z) + (z->kind == kFish ? ": se resiente; se ven menos peces." : ": se resiente; se ven menos rastros.")
                                                 : zone_label(*z) + ": casi no queda nada.";
                default: return {};
            }
        }
        case event_kind::kStockpile: {
            // P1306, P1352: one line for each open zone of the kind.
            if (e.subject != castro_) return {};
            const auto kind = static_cast<std::uint8_t>(e.object);
            std::string line;
            for (const Zone& z : zones_->zones()) {
                if (!z.open || z.settlement != castro_ || z.kind != kind) continue;
                std::string label = zone_label(z);
                if (!label.empty() && label[0] >= 'a' && label[0] <= 'z') label[0] = static_cast<char>(label[0] - 'a' + 'A');
                if (!line.empty()) line += " ";
                if (event_kind::stockpile_stops(e.value)) {
                    line += label + (kind == kWood ? ": la leñera ya da para más de un año" : ": ya sobra piedra") +
                            "; la gente vuelve a lo suyo (la zona sigue marcada).";
                } else {
                    line += label + (kind == kWood ? ": la leñera ha bajado; vuelve la gente." : ": el montón ha bajado; vuelve la gente.");
                }
            }
            if (!line.empty() && line[0] >= 'A' && line[0] <= 'Z') line[0] = static_cast<char>(line[0] - 'A' + 'a');
            return line;
        }
        case event_kind::kErrandAnswer: {
            if (e.subject == kNobody || e.subject > all.size()) return {};
            const auto errand = static_cast<std::uint8_t>(e.object & 0xFF);
            const auto place = static_cast<std::uint8_t>((e.object >> 8) & 0xFF);
            const auto days = static_cast<std::int64_t>(e.object >> 16);
            const auto answer = static_cast<std::uint8_t>(e.value & 0xFF);
            const auto reason = static_cast<std::uint8_t>((e.value >> 8) & 0xFF);
            const std::int64_t delay = e.value >> 16;
            if (errand >= d.errands.size() || place >= agenda_->data().places.size()) return {};
            const ZonePlace* zp = d.place(place);
            const std::string what = lower_first(d.errands[errand].name) + " " +
                                     (zp != nullptr ? zp->in : "en " + lower_first(agenda_->data().places[place].name)) + " " +
                                     days_text(days);
            const bool woman = all[e.subject - 1].sex == Sex::Female;
            if (answer == kYes) return named(e.subject) + " dice que sí: sale a " + what + ".";
            if (answer == kCommanded) {
                return named(e.subject) + " sale a " + what + commanded_line(e) + ". Ayer te dijo: «" +
                       errand_no_words(d, errand, reason, woman) + "».";
            }
            if (answer == kLater) {
                return named(e.subject) + " dice «sí, pero después de la siega»: sale a " + what + " dentro de " + days_text(delay) + ".";
            }
            return named(e.subject) + " no va a " + what + ": «" + errand_no_words(d, errand, reason, woman) + "»" +
                   (reason == kRather ? trust_words(e.subject) : std::string()) + "." +
                   (e.day == world_.days_elapsed() ? refusal_options(e.subject, errand, place, days, reason) : std::string());
        }
        case event_kind::kErrandBack: {
            if (e.subject == kNobody || e.subject > all.size()) return {};
            const auto errand = static_cast<std::uint8_t>(e.object & 0xFF);
            const auto line = static_cast<std::uint32_t>(e.object >> 16);
            const auto how = static_cast<std::uint8_t>(e.value % 4);
            const std::int64_t amount = e.value / 4;
            if (errand >= d.errands.size()) return {};
            if (how == kBackGone) return named(e.subject) + " no volverá del encargo.";
            std::string text = named(e.subject) + (how == kBackIll ? " vuelve antes, enfermo" : how == kBackRecalled ? (all[e.subject - 1].sex == Sex::Female ? " vuelve porque la llamaste" : " vuelve porque lo llamaste") : " vuelve");
            if (how == kBackIll && all[e.subject - 1].sex == Sex::Female) text = named(e.subject) + " vuelve antes, enferma";
            const std::uint8_t zk = d.errands[errand].zone_kind;
            if (zk != kNoKind && d.kinds[zk].unit == kKcal) {
                text += amount > 0 ? " con " + amount_text(Fixed::from_int(static_cast<std::int32_t>(std::min<std::int64_t>(amount, 2000000000))), kKcal, hd)
                                   : " sin nada";
            } else if (zk != kNoKind && d.kinds[zk].unit == kLoads) {
                const std::int64_t loads = (amount + 50) / 100;
                text += loads > 0 ? " con " + std::to_string(loads) + (loads == 1 ? " carga" : " cargas") : std::string(" sin cargas");
            }
            if (line < d.seen.size()) {
                std::string seen = d.seen[line].text;
                if (!seen.empty() && seen.back() == '.') seen.pop_back();
                text += ". Cuenta: «" + seen + "»";
            }
            return text + ".";
        }
        default:
            return {};
    }
}

// ------------------------------------------------------------------ the woodpile (P510, P517)

std::string TextGame::wood_bar() const {
    if (zones_ == nullptr || !zones_->enabled_for(castro_)) return {};
    const std::int32_t month = month_of(world_.date().day_of_year);
    const std::int64_t days = zones_->wood_days(castro_, month);
    if (days < 0) return {};
    const ZoneKind& wood = zones_->data().kinds[kWood];
    const bool winter = ((static_cast<unsigned>(wood.high_use_mask) >> month) & 1U) != 0;
    if (!winter && days >= 14) return {};
    std::string line = days == 0 ? "Leña: la leñera está vacía" : days == 1 ? "Leña: para un día" : "Leña: para unos " + days_text(two_figures(days));
    if (days < 5) line += " (¡poca! van a por ella por su cuenta; una zona de leña lo evita)";
    // P593: the afternoon before a storm (the world stands at the end of the
    // day lived) with the woodpile under 2 days: tomorrow night some houses
    // may have no fire, and an order given now still arrives in time.
    if (needs_ != nullptr && days < 2 &&
        needs_->weather_tomorrow(world_).rain[agenda_code::kAfternoon] == weather_code::kStorm) {
        line += "\nViene temporal y no hay leña seca: mañana por la noche puede haber casas sin fuego (sube la gente de la zona de leña o marca una).";
    }
    return line;
}

std::vector<TextGame::ColdLine> TextGame::cold_lines() const {
    std::vector<ColdLine> out;
    std::vector<std::string> frosty;
    std::vector<std::string> chilly;
    const auto names = [](const std::vector<std::string>& v) {
        std::string text;
        for (std::size_t i = 0; i < v.size(); ++i) text += (i == 0 ? "" : i + 1 == v.size() ? " y " : ", ") + v[i];
        return text;
    };
    if (needs_ == nullptr || food_ == nullptr || !needs_->enabled_for(castro_) || !food_->enabled_for(castro_)) return out;
    const NeedsParams& p = needs_->data().params;
    const std::int32_t month = month_of(world_.date().day_of_year);
    for (const HouseFood& h : food_->houses(world_, castro_)) {
        std::int32_t run = 0;
        bool shelter = false;
        bool frost = false;
        for (const PersonId m : h.members) {
            const NeedsSystem::PersonNeeds* n = needs_->person(m);
            if (n == nullptr || n->cold < p.cold_night) continue;
            run = std::max(run, n->cold_nights);
            shelter = shelter || n->site == needs_code::kShelter || n->site == needs_code::kOpenAir;
            frost = frost || n->cold >= p.very_cold_night;
        }
        if (run <= 0 || (run - 1) % 7 != 0) continue;
        const std::uint8_t hearth = zones_ != nullptr && zones_->enabled_for(castro_) ? zones_->hearth(castro_, h.house) : zone_code::kFireFull;
        std::string line = "Frío en la casa de " + house_label(h) + ": ";
        if (shelter) {
            line += "duermen en el abrigo, sin cabaña · Dar prisa a su cabaña";
        } else if (hearth != zone_code::kFireFull) {
            const std::int64_t days = zones_->wood_days(castro_, month);
            line += std::string(hearth == zone_code::kFireNone ? "sin fuego" : "el fuego no calienta (leña mojada o tojo)") +
                    (days <= 0 ? std::string("; la leñera está vacía") : "; la leñera da para " + (days == 1 ? std::string("1 día") : std::to_string(days) + " días")) +
                    " · Marcar leña";
        } else {
            (frost ? frosty : chilly).push_back(house_label(h));  // nothing to do: one line for all, below
            continue;
        }
        out.push_back({line + ".", true});
    }
    // With a whole fire there is nothing to decide: one line for every house, in what is usual (block 4).
    if (!frosty.empty() || !chilly.empty()) {
        std::vector<std::string> all = frosty;
        all.insert(all.end(), chilly.begin(), chilly.end());
        out.push_back({std::string(frosty.empty() ? "Noche fría" : "Noche de helada") + ": pasa" + (all.size() == 1 ? " frío la casa de " : "n frío las casas de ") +
                           names(all) + ", aun con fuego entero.",
                       false});
    }
    return out;
}

std::vector<std::pair<std::int64_t, std::string>> TextGame::firewood_lines(std::span<const Event* const> events) const {
    std::vector<std::pair<std::int64_t, std::string>> out;
    if (events.empty()) return out;
    const auto names = [](const std::vector<std::string>& v) {
        std::string text;
        for (std::size_t i = 0; i < v.size(); ++i) text += (i == 0 ? "" : i + 1 == v.size() ? " y " : ", ") + v[i];
        return text;
    };
    // Whoever went for wood: the first day with names, and how many afternoons in all.
    std::int64_t run_first = -1;
    std::int64_t run_days = 0;
    std::string run_names;
    // Poor fire by house (nights), from its first night; nights without fire, one by one.
    std::vector<std::pair<PersonId, std::int64_t>> poor;  // house, nights
    std::int64_t poor_first = -1;
    struct NoFire {
        std::int64_t day;
        std::uint8_t cause;
        std::vector<std::string> houses;
    };
    std::vector<NoFire> none;
    for (const Event* e : events) {
        const auto what = static_cast<std::uint8_t>(e->value & 0xFF);
        if (what == kWoodRun) {
            ++run_days;
            if (run_first >= 0) continue;
            run_first = e->day;
            std::vector<std::string> who{plain_name(e->subject)};
            if (e->object != kNobody) who.push_back(plain_name(e->object));
            const std::int64_t more = (e->value >> 8) - static_cast<std::int64_t>(who.size());
            if (more > 0) who.push_back(more == 1 ? std::string("otra persona") : std::to_string(more) + " más");
            run_names = names(who);
        } else if (what == kWoodPoor) {
            if (poor_first < 0) poor_first = e->day;
            auto it = std::find_if(poor.begin(), poor.end(), [&](const auto& p) { return p.first == e->subject; });
            if (it == poor.end()) {
                poor.emplace_back(e->subject, 1);
            } else {
                ++it->second;
            }
        } else if (what == kWoodNone) {
            const auto cause = static_cast<std::uint8_t>((e->value >> 8) & 0xFF);
            auto it = std::find_if(none.begin(), none.end(), [&](const auto& n) { return n.day == e->day && n.cause == cause; });
            if (it == none.end()) {
                none.push_back({e->day, cause, {}});
                it = none.end() - 1;
            }
            it->houses.push_back(plain_name(e->subject));
        }
    }
    // Nights without fire: one line a day and cause.
    for (const NoFire& n : none) {
        const std::string who = std::string(n.houses.size() == 1 ? "la casa de " : "las casas de ") + names(n.houses) +
                                (n.houses.size() == 1 ? " pasa" : " pasan") + " la noche sin fuego";
        out.emplace_back(n.day, n.cause == kNoFireStorm ? "el temporal os pilla sin leña seca: " + who + "."
                                                        : who + " (no queda nadie sano en casa para traer tojo).");
    }
    if (run_first >= 0) {
        out.emplace_back(run_first, "falta leña: van a por ella " + run_names +
                                        (run_days > 1 ? " (y así " + std::to_string(run_days) + " tardes hasta hoy)" : "") + ".");
    }
    if (!poor.empty()) {
        std::vector<std::string> houses;
        std::int64_t nights = 0;
        for (const auto& [house, n] : poor) {
            houses.push_back(plain_name(house) + (n > 1 ? " (" + std::to_string(n) + " noches)" : ""));
            nights += n;
        }
        out.emplace_back(poor_first, std::string(poor.size() == 1 ? "en casa de " : "en las casas de ") + names(houses) +
                                         (nights == 1 ? " arde" : " arde a veces") + " leña verde o tojo, que se va en nada: humo y poco calor.");
    }
    return out;
}

std::string TextGame::acorn_bar() const {
    if (zones_ == nullptr || food_ == nullptr || !zones_->enabled_for(castro_) || !food_->enabled_for(castro_)) return {};
    const std::int32_t month = month_of(world_.date().day_of_year);
    if (month > 2 && month < 9) return {};  // October to March
    std::int64_t acorns = 0;
    std::int64_t need = 0;
    for (const HouseFood& h : food_->houses(world_, castro_)) {
        acorns += h.acorns;
        need += h.need_day;
    }
    if (acorns <= 0 || need <= 0) return {};
    const std::int64_t weeks = acorns / (need * 7);
    // P1023 (Iria, §15.16): «guardada», without the building.
    if (weeks < 1) return "Bellota guardada: menos de una semana";
    if (weeks == 1) return "Bellota guardada: una semana";
    return "Bellota guardada: unas " + std::to_string(weeks) + " semanas";
}

std::string TextGame::acorn_full_line(const Event& e) const {
    // P1023 (Iria, §15.16), the second variant: a player's order can still
    // send someone of the house to gather in the oak wood (a «recoger»
    // errand, a zone, the person mode), although nothing of it goes to the
    // acorn store (zones.cpp: no acorns on an errand nor for a full house),
    // so «nadie de la casa sale» would not always be true.
    return "la casa de " + plain_name(e.subject) +
           " ya tiene toda la bellota que puede guardar: este otoño ya no hace falta salir a cogerla.";
}

std::string TextGame::acorn_year_line(const Event& e) const {
    const std::int64_t f = e.value;  // hundredths
    if (f >= 130) return "este año los robles vienen cargados de bellota.";
    if (f < 30) return "este año apenas hay bellota en los robles.";
    if (f < 70) return "este año hay poca bellota.";
    return "este año hay bellota como otros años.";
}

}  // namespace galsim::text
