// Zones and errands in the text prototype (El común; modos-de-juego.md
// §7.5-§7.6, §11.2; ADR 0055): "zona", "zonas" and "encargo", with plain
// words (río, monte, bosque, campo...) besides the site names. Only orders
// 700-711 go to the world; everything shown is read from the core.

#include <algorithm>
#include <charconv>
#include <cstdio>
#include <optional>
#include <ostream>
#include <string>
#include <string_view>

#include "galsim/agenda.hpp"
#include "galsim/calendar.hpp"
#include "galsim/event_kinds.hpp"
#include "galsim/food.hpp"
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
std::string of(const std::string& name) { return name.rfind("el ", 0) == 0 ? "del " + name.substr(3) : "de " + name; }

std::optional<std::int64_t> number(std::string_view text) {
    std::int64_t value = 0;
    const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), value);
    if (error != std::errc{} || end != text.data() + text.size() || text.empty()) return std::nullopt;
    return value;
}

bool has_word(const std::vector<std::string>& words, std::string_view wanted) {
    return std::any_of(words.begin(), words.end(), [&](const std::string& w) { return folded(w) == wanted; });
}

std::string amount_text(Fixed value, std::uint8_t unit) {
    char text[48];
    if (unit == kKcal) {
        const std::int64_t kcal = value.floor_int();
        if (kcal >= 10000) {
            std::snprintf(text, sizeof text, "%lld 000 kcal", static_cast<long long>(kcal / 1000));
        } else {
            std::snprintf(text, sizeof text, "%lld kcal", static_cast<long long>(kcal));
        }
    } else if (unit == kLoads) {
        std::snprintf(text, sizeof text, "%.0f cargas", value.to_double());
    } else {
        std::snprintf(text, sizeof text, "%.0f jornadas", value.to_double());
    }
    return text;
}

std::string hours_text(std::int64_t minutes) {
    char text[32];
    std::snprintf(text, sizeof text, "%lld h", static_cast<long long>((minutes + 30) / 60));
    return text;
}

}  // namespace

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
            {
                std::string name = agenda_->data().activities[busy].name;
                if (!name.empty() && name[0] >= 'A' && name[0] <= 'Z') name[0] = static_cast<char>(name[0] - 'A' + 'a');
                return "están con " + name;
            }
        }
        case kWhyNobody: return "no queda nadie libre que pueda";
        case kWhyQuota: return "ya está lo de este año";
        case kWhyCleared: return "el monte está aclarado";
        case kWhyNoHouse: return "ninguna casa lo ha cogido";
        case kWhyFeast: return "es día de fiesta";
        case kWhyNotAsked: return "no has pedido gente (va quien quiere)";
        default: return "";
    }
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
    std::int64_t best_score = -1;
    for (std::size_t s = 0; s < d.sites.size(); ++s) {
        const ZoneSite& site = d.sites[s];
        if (((site.kinds >> kind) & 1U) == 0) continue;
        const ZonePlace* place = d.place(site.place);
        const bool named = (place != nullptr && has_word(place->words, w)) ||
                           (agenda_ != nullptr && folded(agenda_->data().places[site.place].id) == w);
        if (!named) continue;
        const std::int64_t score = (site.quality * Fixed::from_int(std::max(0, 300 - 2 * site.minutes))).floor_int();
        if (score > best_score) {
            best = static_cast<std::uint8_t>(s);
            best_score = score;
        }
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
                out << "Quién podría ir a " << folded(d.errands[*errand].name) << " (entre paréntesis, quien ya sabes que dirá que no):\n";
                std::string open;
                std::string grey;
                for (const PersonId id : world_.people().living()) {
                    const Person& p = world_.people().all()[id - 1];
                    const std::int64_t age = People::age_years(p, world_.days_elapsed());
                    if (p.home != castro_ || age < d.errands[*errand].min_age || age > d.params.errand_max_age) continue;
                    const std::uint8_t no = zones_->foreseen_no(world_, id, *errand, *place);
                    if (no == kOk) {
                        open += (open.empty() ? "  " : ", ") + plain_name(id) + " [" + std::to_string(id) + "]";
                    } else {
                        grey += "\n  (" + plain_name(id) + " [" + std::to_string(id) + "]: «" +
                                zone_reason_words(no, p.sex == Sex::Female) + "»)";
                    }
                }
                out << (open.empty() ? "  nadie" : open) << grey << "\n";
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
            out << "A " << folded(d.errands[*errand].name) << " se va a:";
            for (std::uint8_t p = 0; p < 32; ++p) {
                if (((d.errands[*errand].places >> p) & 1U) != 0 && p < agenda_->data().places.size()) {
                    out << " " << folded(agenda_->data().places[p].name);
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
        if (no != kOk) {
            out << "Ya sabes lo que dirá: «" << zone_reason_words(no, world_.people().all()[who[0] - 1].sex == Sex::Female)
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
               "«zona gente <n.º> <N>», «zona ofrecer <n.º> <casa>», «zona quitar <n.º>» y «zonas» (cómo van).\n"
               "Sitios del valle (minutos a pie, tamaño, para qué valen):\n";
        for (const ZoneSite& s : d.sites) {
            out << "  " << capital(s.name) << " (" << s.id << "): " << s.minutes << " min, ";
            if (((s.kinds >> kFish) & 1U) != 0) {
                // A stretch of river: its water in m2, not "0 ha" (P516).
                const std::int64_t m2 = (s.hectares * Fixed::from_int(10000)).floor_int();
                out << "un tramo de unos " << (m2 >= 1000 ? ((m2 + 500) / 1000) * 1000 : ((m2 + 50) / 100) * 100) << " m² de agua;";
            } else {
                out << s.hectares.floor_int() << " ha;";
            }
            for (std::size_t k = 0; k < d.kinds.size(); ++k) {
                if (((s.kinds >> k) & 1U) != 0) out << " " << d.kinds[k].name;
            }
            out << ".\n";
        }
        return;
    }
    const std::string sub = folded(words[0]);
    if (sub == "sugerir") {
        const std::vector<OrderRequest> orders = zones_->suggested(world_, castro_, world_.days_elapsed() + 1);
        for (const OrderRequest& r : orders) send_build(r, out);
        return;
    }
    if (sub == "quitar" || sub == "gente" || sub == "ofrecer") {
        const std::optional<std::int64_t> n = words.size() > 1 ? number(words[1]) : std::nullopt;
        if (!n || *n < 1) {
            out << "Di el número de la zona (lo ves en «zonas»).\n";
            return;
        }
        OrderRequest r;
        r.target = static_cast<std::uint32_t>(*n);
        if (sub == "quitar") {
            r.kind = order_kind::kZoneRemove;
        } else if (sub == "gente") {
            const std::optional<std::int64_t> people = words.size() > 2 ? number(words[2]) : std::nullopt;
            if (!people || *people < 0) {
                out << "Di cuánta gente por franja (0 = va quien quiera).\n";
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
    const std::optional<std::uint8_t> site = zone_site(*kind, words[1]);
    if (!site) {
        out << "Allí no se puede marcar " << folded(d.kinds[*kind].name) << ". Sitios que valen:";
        for (const ZoneSite& s : d.sites) {
            if (((s.kinds >> *kind) & 1U) != 0) out << " " << s.name << " (" << s.id << ");";
        }
        out << "\n";
        return;
    }
    OrderRequest r;
    r.kind = order_kind::kZoneMark;
    r.target = castro_;
    r.params = {*kind, *site, 0, 0};
    for (std::size_t i = 2; i < words.size(); ++i) {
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
        const std::vector<PersonId> who = find_people(words[i]);
        if (who.size() != 1) {
            out << "No encuentro la casa de «" << words[i] << "»; usa el número de una persona de ella.\n";
            return;
        }
        r.params[2] = who[0];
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

void TextGame::show_zones(std::ostream& out) const {
    const ZonesData& d = zones_->data();
    const CastroZones* c = zones_->castro(castro_);
    if (c == nullptr) {
        out << "Todavía no hay zonas: márcalas con «zona» (o «zona sugerir»).\n";
        return;
    }
    const std::int32_t month = month_of(world_.date().day_of_year);
    out << "Zonas de Castrolandín (" << season_name_es(season_of(world_.date().day_of_year))
        << "; lo de «esta estación» empieza a contar con ella):\n";
    for (const Zone& z : zones_->zones()) {
        if (!z.open || z.settlement != castro_) continue;
        const ZoneKind& k = d.kinds[z.kind];
        const std::int32_t walk = zones_->walk_minutes(z);
        out << "  " << z.id << ". " << k.name << " en " << d.sites[z.site].name << " · " << walk << " min a pie"
            << (walk > d.params.far_minutes ? " (lejos)" : "");
        if (k.command == kHouse) {
            out << " · " << (z.owner != kNobody ? "de la casa de " + plain_name(z.owner) : std::string("sin casa"));
        } else {
            out << " · " << (z.people > 0 ? std::to_string(z.people) + " por franja" : std::string("va quien quiera"));
        }
        out << "\n";
        // Today: who went, or why not.
        std::string who;
        std::size_t count = 0;
        for (const PersonId id : world_.people().living()) {
            for (std::size_t s = 0; s < 2; ++s) {
                if (zones_->worked_zone(id, s) != z.id) continue;
                if (count < 4) who += (count == 0 ? "" : ", ") + plain_name(id);
                ++count;
                break;
            }
        }
        out << "     hoy: " << (count == 0 ? std::string("nadie") : who + (count > 4 ? " y " + std::to_string(count - 4) + " más" : ""));
        for (std::size_t s = 0; s < 2; ++s) {
            if (((k.slot_mask >> s) & 1U) == 0 || z.why[s] == kWhyOk || z.why[s] == kWhyNotAsked) continue;
            if (k.command == kDirect && z.people == 0) continue;  // "va quien quiera": nothing asked (P516)
            out << " · " << (s == 0 ? "por la mañana " : "por la tarde ") << std::to_string(z.got[s]) << " de "
                << std::to_string(z.asked[s]) << ": " << zone_why_words(z.why[s], z.busy[s]);
        }
        out << "\n";
        const auto range = zones_->season_range(z, month, *agenda_);
        out << "     esta estación: " << z.season_slots << " medias jornadas, " << hours_text(z.season_minutes)
            << " de trabajo y " << hours_text(z.season_walk) << " de camino";
        if (k.unit != kDays) out << "; trae " << amount_text(z.season_yield, k.unit);
        if (k.unit == kDays) {
            // Fields and pastures ask for work; they do not yield it (P516).
            out << "\n     pide unas " << range.first.floor_int() << " horas de trabajo por estación";
        } else {
            out << "\n     rinde por estación (" << std::max(1, static_cast<int>(z.people)) << " por franja): ";
            out << amount_text(range.first, k.unit) << " a " << amount_text(range.second, k.unit);
        }
        if (k.model != kNoStock) {
            const char* word = z.word == kHolds ? (k.model == kRegrowth ? "el monte da leña" : z.kind == kFish ? "el río aguanta" : "el monte aguanta")
                               : z.word == kQuotaDone ? "ya está lo de este año"
                               : z.word == kStrained ? (k.model == kRegrowth ? "se va aclarando" : "se resiente")
                                                     : (k.model == kRegrowth ? "aclarado" : "agotado");
            out << " · " << word;
            if (k.model == kLogistic) out << " (este año lleva " << amount_text(z.year_taken, k.unit) << ")";
        }
        out << "\n";
    }
    // Where it falls: the work without zone.
    out << "  Sin zona (donde caiga), esta estación:";
    bool any = false;
    for (std::size_t k = 0; k < kKinds; ++k) {
        if (c->slots[k] == 0) continue;
        any = true;
        out << "\n     " << d.kinds[k].name << ": " << hours_text(c->minutes[k]) << " de trabajo y " << hours_text(c->walk[k])
            << " de camino";
        if (d.kinds[k].unit != kDays) out << "; trae " << amount_text(c->yield[k], d.kinds[k].unit);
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
    out << "  Leñera: " << amount_text(c->wood, kLoads);
    if (per_day > Fixed::zero()) out << " (para unos " << (c->wood / per_day).floor_int() << " días)";
    out << " · montón de piedra y barro: " << amount_text(c->stone, kLoads) << " · comida del monte y del río desde "
        << "que se cuenta: " << amount_text(Fixed::from_int(static_cast<std::int32_t>(std::min<std::int64_t>(c->kcal_brought, 2000000000))), kKcal)
        << "\n";
    bool header = false;
    for (const Errand& e : zones_->errands()) {
        if (!header) out << "  Encargos:\n";
        header = true;
        const std::int64_t today = world_.days_elapsed();
        const ZonePlace* zp = d.place(e.place);
        out << "     " << plain_name(e.person) << ": " << folded(d.errands[e.kind].name) << " "
            << (zp != nullptr ? zp->in : folded(agenda_->data().places[e.place].name));
        if (e.start_day > today) {
            out << ", sale dentro de " << (e.start_day - today) << " días";
        } else {
            out << ", vuelve dentro de " << (e.start_day + e.days - 1 - today) << " días";
        }
        out << "\n";
    }
}

std::string TextGame::zone_event_line(const Event& e) const {
    if (zones_ == nullptr) return {};
    const ZonesData& d = zones_->data();
    const std::span<const Person> all = world_.people().all();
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
            if (answer == kYes) return "la casa de " + plain_name(e.object) + " coge el campo " + of(d.sites[z->site].name) + ".";
            std::string line = "la casa de " + plain_name(e.object) + " no coge el campo " + of(d.sites[z->site].name) + ": «" +
                               zone_reason_words(reason, all[e.object - 1].sex == Sex::Female) + "».";
            // The next house to ask (P514), if the field is still free.
            if (z->open && z->owner == kNobody) {
                const PersonId next = zones_->house_to_offer(world_, *z, e.object);
                if (next != kNobody) {
                    line += " Ofrécelo a la casa de " + plain_name(next) + ": «zona ofrecer " + std::to_string(z->id) + " " +
                            std::to_string(next) + "».";
                }
            }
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
                           : detail == kQuotaDone ? zone_label(*z) + ": ya está lo de este año; lo que queda, para el que viene."
                           : detail == kStrained ? zone_label(*z) + (z->kind == kFish ? ": se resiente; se ven menos peces." : ": se resiente; se ven menos rastros.")
                                                 : zone_label(*z) + ": casi no queda nada.";
                default: return {};
            }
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
            const std::string what = folded(d.errands[errand].name) + " " +
                                     (zp != nullptr ? zp->in : "en " + folded(agenda_->data().places[place].name)) + " " +
                                     std::to_string(days) + (days == 1 ? " día" : " días");
            const bool woman = all[e.subject - 1].sex == Sex::Female;
            if (answer == kYes) return plain_name(e.subject) + " dice que sí: sale a " + what + ".";
            if (answer == kLater) {
                return plain_name(e.subject) + " dice «sí, pero después de la siega»: sale a " + what + " dentro de " +
                       std::to_string(delay) + " días.";
            }
            return plain_name(e.subject) + " no va a " + what + ": «" + zone_reason_words(reason, woman) + "».";
        }
        case event_kind::kErrandBack: {
            if (e.subject == kNobody || e.subject > all.size()) return {};
            const auto errand = static_cast<std::uint8_t>(e.object & 0xFF);
            const auto line = static_cast<std::uint32_t>(e.object >> 16);
            const auto how = static_cast<std::uint8_t>(e.value % 4);
            const std::int64_t amount = e.value / 4;
            if (errand >= d.errands.size()) return {};
            if (how == kBackGone) return plain_name(e.subject) + " no volverá del encargo.";
            std::string text = plain_name(e.subject) + (how == kBackIll ? " vuelve antes, enfermo" : how == kBackRecalled ? (all[e.subject - 1].sex == Sex::Female ? " vuelve porque la llamaste" : " vuelve porque lo llamaste") : " vuelve");
            if (how == kBackIll && all[e.subject - 1].sex == Sex::Female) text = plain_name(e.subject) + " vuelve antes, enferma";
            const std::uint8_t zk = d.errands[errand].zone_kind;
            if (zk != kNoKind && d.kinds[zk].unit == kKcal) {
                text += amount > 0 ? " con " + amount_text(Fixed::from_int(static_cast<std::int32_t>(std::min<std::int64_t>(amount, 2000000000))), kKcal)
                                   : " sin nada";
            } else if (zk != kNoKind && d.kinds[zk].unit == kLoads) {
                text += " con " + std::to_string((amount + 50) / 100) + " cargas";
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

}  // namespace galsim::text
