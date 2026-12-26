// Colocar (construccion.md §5.8, P1480-P1489; decision 0085, 46a): where each house raises its
// hut. The card of the year 1 in the report, «sitios», «sitio», «ayuda sitios», the sheet of a
// solar for a house and the stop of «seguir hasta aviso». Everything is read from the core
// (ConstructionSystem::site_values, the one valuation); the only order is 404. The words are
// Iria's (§5.8.2): on screen «sitio», never «solar».

#include <algorithm>
#include <optional>
#include <ostream>
#include <sstream>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "galsim/agenda.hpp"
#include "galsim/construction.hpp"
#include "galsim/demography.hpp"
#include "text_game.hpp"

namespace galsim::text {

namespace {

using SiteValue = ConstructionSystem::SiteValue;

std::optional<std::int64_t> to_int(std::string_view text) {
    if (text.empty() || text.size() > 9) return std::nullopt;
    std::int64_t value = 0;
    for (const char c : text) {
        if (c < '0' || c > '9') return std::nullopt;
        value = value * 10 + (c - '0');
    }
    return value;
}

std::string lower_first(std::string text) {
    if (!text.empty() && text[0] >= 'A' && text[0] <= 'Z') text[0] = static_cast<char>(text[0] - 'A' + 'a');
    return text;
}

std::string number_word(std::int32_t n) {
    static constexpr const char* kWords[] = {"cero", "una", "dos", "tres", "cuatro", "cinco", "seis",
                                             "siete", "ocho", "nueve", "diez", "once", "doce"};
    if (n >= 0 && n <= 12) return kWords[n];
    return std::to_string(n);
}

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

// {el suyo} (Iria §5.8.2, 4): by the main reason of its first marked one.
std::string theirs_words(std::uint8_t reason) {
    switch (reason) {
        case solar_code::kNoteSlope: return "el llano";
        case solar_code::kNoteShelter: return "el del abrigo";
        case solar_code::kNoteWater: return "el de junto al agua";
        case solar_code::kNoteStone: return "el de junto a la piedra";
        default: return "otro sitio";
    }
}

// «→ junto al agua · bueno» (§5.8.2, 5).
std::string chosen_words(std::uint8_t reason) {
    switch (reason) {
        case solar_code::kNoteSlope: return "en llano";
        case solar_code::kNoteShelter: return "al abrigo";
        case solar_code::kNoteWater: return "junto al agua";
        case solar_code::kNoteStone: return "cerca de la piedra";
        default: return "lo que queda";
    }
}

// The lines of the sheet (§5.8.2, 4), by criterion, in favour or against.
std::string note_line(std::uint8_t k, std::int32_t note, std::uint8_t by, bool many) {
    const bool favour = note > 0;
    switch (k) {
        case solar_code::kNoteSlope:
            return favour ? "Suelo llano: se empieza a levantar enseguida." : "En cuesta: hay que allanar antes de levantar.";
        case solar_code::kNoteShelter: {
            const bool strong = note >= 2 || note <= -2;
            // Where the shelter comes from (the baked "abrigo_por"), with the tail of its strength.
            const std::string tail = favour ? (strong ? "menos leña en invierno." : "algo menos de leña en invierno.")
                                            : (strong ? "mucha más leña en invierno." : "más leña en invierno.");
            switch (by) {
                case solar_code::kByWall: return "Al abrigo del parapeto: " + tail;
                case solar_code::kBySun: return "De cara al sol: " + tail;
                case solar_code::kByRain: return "Resguardado de donde viene la lluvia: " + tail;
                case solar_code::kByEdge: return "En el borde, de cara a la lluvia: " + tail;
                case solar_code::kByShade: return "A la sombra del parapeto en invierno: " + tail;
                default: break;
            }
            if (favour) return strong ? "Abrigado y de cara al sol: menos leña en invierno." : "Abrigado: algo menos de leña en invierno.";
            return strong ? "Al viento y sin sol: mucha más leña en invierno." : "Da al viento o a la sombra: más leña en invierno.";
        }
        case solar_code::kNoteWater:
            if (many) {
                return favour ? "Cerca del agua, y son muchos en casa: menos camino con los cántaros."
                              : "Lejos del agua, y son muchos en casa: mucho camino con los cántaros.";
            }
            return favour ? "Cerca del agua: menos camino con los cántaros." : "Lejos del agua: más camino con los cántaros.";
        default:
            return favour ? "La piedra a mano: menos acarreo para la obra." : "Lejos de la piedra: más acarreo para la obra.";
    }
}

}  // namespace

std::string TextGame::site_reason_word(std::uint8_t reason) {
    static constexpr const char* kWords[solar_code::kCriteria] = {"llano", "abrigo", "agua", "piedra"};
    return reason < solar_code::kCriteria ? kWords[reason] : "lo que queda";
}

std::string TextGame::site_state_word(std::uint8_t state) {
    return state == solar_code::kGood ? "bueno" : state == solar_code::kBad ? "malo" : "sirve";
}

bool TextGame::sites_on() const noexcept {
    return !vida() && construction_ != nullptr && construction_->enabled_for(castro_) && agenda_ != nullptr;
}

std::vector<std::pair<WorkId, std::size_t>> TextGame::sites_sent() const {
    std::vector<std::pair<WorkId, std::size_t>> sent;
    for (const ScriptedOrder& o : recorded_) {
        if (o.kind != order_kind::kWorkSite || o.day != day() + 1 || o.params[0] < 1) continue;
        const auto site = static_cast<std::size_t>(o.params[0] - 1);
        const auto it = std::find_if(sent.begin(), sent.end(), [&](const auto& s) { return s.first == o.target; });
        if (it != sent.end()) it->second = site;  // the last one given for that hut
        else sent.emplace_back(o.target, site);
    }
    return sent;
}

std::string TextGame::site_house_words(PersonId house) const {
    const PersonId head = house_head(house);
    return "Casa de " + unique_name(head != kNobody ? head : house);
}

std::vector<ConstructionSystem::SiteValue> TextGame::site_view(PersonId house, std::vector<PersonId>* chosen_by) const {
    if (!sites_on() || house == kNobody) return {};
    const std::int64_t tomorrow = world_.days_elapsed() + 1;
    const ConstructionSystem::Work* own = construction_->window_hut(world_, house, tomorrow);
    const BuildWorkDef* hut = construction_->data().first_of_class(build_code::kHouse);
    const std::int32_t diameter = own != nullptr ? own->diameter_dm : hut != nullptr ? hut->diameter_default_dm : 0;
    std::vector<std::size_t> taken;
    std::vector<std::pair<std::size_t, PersonId>> by;
    for (const auto& [work, site] : sites_sent()) {
        if (own != nullptr && work == own->id) continue;
        const ConstructionSystem::Work* w = construction_->find(work);
        taken.push_back(site);
        by.emplace_back(site, w != nullptr ? agenda_->household_of(w->owner) : kNobody);
    }
    std::vector<ConstructionSystem::SiteValue> values = construction_->site_values(world_, castro_, house, diameter, true, taken);
    if (chosen_by != nullptr) {
        chosen_by->assign(values.size(), kNobody);
        for (std::size_t i = 0; i < values.size(); ++i) {
            for (const auto& [site, h] : by) {
                if (site == values[i].site) (*chosen_by)[i] = h;
            }
        }
    }
    return values;
}

PersonId TextGame::site_begun_by(PersonId house, std::size_t site) const {
    if (!sites_on() || house == kNobody || site == solar_code::kNoSite) return kNobody;
    const std::int64_t tomorrow = world_.days_elapsed() + 1;
    const std::vector<std::pair<WorkId, std::size_t>> sent = sites_sent();
    for (const ConstructionSystem::Work& w : construction_->works()) {
        if (w.settlement != castro_ || w.owner == kNobody || !construction_->in_site_window(w, tomorrow)) continue;
        const PersonId other = agenda_->household_of(w.owner) != kNobody ? agenda_->household_of(w.owner) : w.owner;
        if (other == house || !ConstructionSystem::begun(w) || construction_->site_of(w) != site) continue;
        // Sent elsewhere today: it leaves the solar of its own accord.
        if (std::any_of(sent.begin(), sent.end(), [&](const auto& s) { return s.first == w.id && s.second != site; })) continue;
        return other;
    }
    return kNobody;
}

// QA 6 C6: a hut already standing (habitable or finished) is a house; one still going up, «otra».
std::string TextGame::site_taken_words(const ConstructionSystem::SiteValue& v) const {
    const ConstructionSystem::Work* w = v.work != kNoWork ? construction_->find(v.work) : nullptr;
    if (w != nullptr && w->status != build_code::kBuilding) return "Aquí ya hay una casa.";
    return "Aquí ya se va a levantar otra.";
}

std::string TextGame::site_order_line(OrderId number) const {
    const Order* o = world_.orders().find(number);
    const ConstructionSystem::Work* w = o != nullptr && construction_ != nullptr ? construction_->find(o->target) : nullptr;
    if (w == nullptr || o->params[0] < 1) return {};
    const PersonId house = agenda_->household_of(w->owner) != kNobody ? agenda_->household_of(w->owner) : w->owner;
    return "La " + lower_first(site_house_words(house)) + " levanta su cabaña en el sitio " + std::to_string(o->params[0]) +
           (options_.details ? " (orden " + std::to_string(number) + ")." : ".");
}

std::string TextGame::site_begun_words(PersonId other) const {
    const PersonId head = house_head(other);
    return "Aquí tiene empezada su cabaña la casa de " + unique_name(head != kNobody ? head : other) +
           ": tendrá que volver a empezarla en otro sitio.";
}

std::vector<TextGame::SiteCardLine> TextGame::site_card() const {
    std::vector<SiteCardLine> card;
    if (!sites_on()) return card;
    const std::int64_t tomorrow = world_.days_elapsed() + 1;
    const std::span<const Person> all = world_.people().all();
    const std::vector<std::pair<WorkId, std::size_t>> sent = sites_sent();
    const std::int32_t work_age = agenda_->data().params.work_age;
    for (const ConstructionSystem::Work& w : construction_->works()) {
        if (w.settlement != castro_ || !construction_->in_site_window(w, tomorrow) || w.owner == kNobody) continue;
        SiteCardLine line;
        line.work = w.id;
        line.house = agenda_->household_of(w.owner) != kNobody ? agenda_->household_of(w.owner) : w.owner;
        for (const PersonId id : world_.people().living()) {
            if (agenda_->household_of(id) != line.house || all[id - 1].home != castro_) continue;
            ++line.members;
            line.children += People::age_years(all[id - 1], world_.days_elapsed()) < work_age ? 1 : 0;
        }
        // Its favourite without the choices of today (provisional: the other huts of the card do not count).
        for (const ConstructionSystem::SiteValue& v :
             construction_->site_values(world_, castro_, line.house, w.diameter_dm, true)) {
            if (v.rank == 1) line.prefers = v.site;
        }
        std::vector<PersonId> by;
        for (const ConstructionSystem::SiteValue& v : site_view(line.house, &by)) {
            if (v.rank == 1) line.next = v.site;
        }
        for (const auto& [work, site] : sent) {
            const ConstructionSystem::Work* other = construction_->find(work);
            if (work == w.id) {
                line.chosen = site;
            } else if (site == line.prefers && other != nullptr) {
                line.taken_by = agenda_->household_of(other->owner);
            }
        }
        if (line.chosen != solar_code::kNoSite) {
            for (const ConstructionSystem::SiteValue& v :
                 construction_->site_values(world_, castro_, line.house, w.diameter_dm, true)) {
                if (v.site != line.chosen) continue;
                line.chosen_state = v.state;
                line.chosen_reason = v.reason;
            }
        }
        // «({A} y {B} querían el mismo.)»: once for each favourite, under the second house that wants it.
        std::size_t wanting = 0;
        PersonId first = kNobody;
        for (const SiteCardLine& before : card) {
            if (line.prefers == solar_code::kNoSite || before.prefers != line.prefers) continue;
            if (first == kNobody) first = before.house;
            ++wanting;
        }
        if (wanting == 1) line.same_as = first;
        if (line.chosen == solar_code::kNoSite) {
            line.displaces = site_begun_by(line.house, line.taken_by != kNobody ? line.next : line.prefers);
        }
        card.push_back(line);
    }
    return card;
}

bool TextGame::site_card_founding() const {
    const std::vector<SiteCardLine> card = site_card();
    if (card.empty()) return false;
    for (const SiteCardLine& line : card) {
        const ConstructionSystem::Work* w = construction_->find(line.work);
        if (w == nullptr || w->opened != start_day_) return false;
    }
    return true;
}

// The card of the huts to place (§5.8.2, 5), at the end of the report with the stops.
void TextGame::show_site_card(std::ostream& out) const {
    const std::vector<SiteCardLine> card = site_card();
    if (card.empty()) return;
    const auto reason_of = [&](const SiteCardLine& line, std::size_t site) {
        for (const ConstructionSystem::SiteValue& v :
             construction_->site_values(world_, castro_, line.house, construction_->find(line.work)->diameter_dm, true)) {
            if (v.site == site) return v.reason;
        }
        return solar_code::kNoReason;
    };
    if (site_card_founding()) {
        out << "LAS CABAÑAS DEL CERRO NUEVO\n"
               "Cada casa levanta la suya. Hay sitio para todas, pero no todos los sitios son iguales:\n"
               "lo que das a una casa, se lo quitas a otra.\n";
        // P1604: the huts of the founding are begun where they stand and do not travel (before the click).
        if (std::any_of(card.begin(), card.end(), [&](const SiteCardLine& line) {
                const ConstructionSystem::Work* w = construction_->find(line.work);
                return w != nullptr && ConstructionSystem::begun(*w);
            })) {
            out << "Las cabañas ya están empezadas: la que cambies de sitio vuelve a empezar, y de la madera y el barro\n"
                   "juntados solo se aprovecha la mitad.\n";
        }
        for (const SiteCardLine& line : card) {
            out << "  " << site_house_words(line.house) << " · " << number_word(line.members) << " en casa";
            if (line.children > 0) out << ", " << number_word(line.children) << (line.children == 1 ? " criatura" : " criaturas");
            if (line.taken_by != kNobody && line.chosen == solar_code::kNoSite) {
                out << " · prefiere " << theirs_words(reason_of(line, line.next)) << " (el suyo ya es de "
                    << plain_name(house_head(line.taken_by)) << ")";
            } else {
                out << " · prefiere " << theirs_words(reason_of(line, line.prefers));
            }
            if (line.chosen != solar_code::kNoSite) {
                out << " → " << chosen_words(line.chosen_reason) << " · " << site_state_word(line.chosen_state) << "\n";
            } else {
                out << " → sin elegir\n";
            }
            if (line.same_as != kNobody) {
                out << "    (" << plain_name(house_head(line.same_as)) << " y " << plain_name(house_head(line.house))
                    << " querían el mismo.)\n";
            }
            // P1612: once for each begun hut, under the first house whose favourite it stands on.
            if (line.displaces != kNobody &&
                std::none_of(card.begin(), card.begin() + (&line - card.data()),
                             [&](const SiteCardLine& before) { return before.displaces == line.displaces; })) {
                out << "    " << site_begun_words(line.displaces) << "\n";
            }
        }
        out << "Si no eliges, mañana cada casa irá al sitio que prefiere.\n";
    } else {
        const std::span<const Person> all = world_.people().all();
        const auto couple_of = [&](const SiteCardLine& line) {
            const PersonId head = house_head(line.house);
            const PersonId partner = head != kNobody && demography_ != nullptr ? demography_->partner_of(head) : kNobody;
            return line.members == 2 && partner != kNobody && agenda_->household_of(partner) == line.house ? partner : kNobody;
        };
        // QA 6 C8: one way of naming for the whole card (the couple only if every line is one).
        const bool couples = std::all_of(card.begin(), card.end(), [&](const SiteCardLine& l) { return couple_of(l) != kNobody; });
        for (const SiteCardLine& line : card) {
            // «{ella} y {él} van a levantar su cabaña»: a couple without children; else the house.
            const PersonId head = house_head(line.house);
            const PersonId partner = couple_of(line);
            if (couples) {
                const PersonId she = all[head - 1].sex == Sex::Female ? head : partner;
                const PersonId he = she == head ? partner : head;
                out << unique_name(she) << " y " << unique_name(he) << " van a levantar su cabaña: ¿dónde?\n";
                out << "  Prefieren " << theirs_words(reason_of(line, line.prefers));
            } else {
                out << "La casa de " << unique_name(head != kNobody ? head : line.house) << " va a levantar su cabaña: ¿dónde?\n";
                out << "  Prefieren " << theirs_words(reason_of(line, line.prefers));
            }
            if (line.chosen != solar_code::kNoSite) {
                out << " → " << chosen_words(line.chosen_reason) << " · " << site_state_word(line.chosen_state) << ".\n";
            } else {
                out << ". Si no eliges, irán mañana.\n";
            }
            if (line.displaces != kNobody) out << "  " << site_begun_words(line.displaces) << "\n";
        }
    }
    out << "«sitios <casa>» enseña sus sitios y «sitio <casa> <n.º>» le da uno.\n";
}

bool TextGame::site_sheet(PersonId house, std::size_t site, std::ostream& out) const {
    std::vector<PersonId> by;
    const std::vector<ConstructionSystem::SiteValue> values = site_view(house, &by);
    std::size_t at = values.size();
    std::size_t first = values.size();
    for (std::size_t i = 0; i < values.size(); ++i) {
        if (values[i].site == site) at = i;
        if (values[i].rank == 1) first = i;
    }
    if (at == values.size()) return false;
    const ConstructionSystem::SiteValue& v = values[at];
    // Lo imposible (§4.2): one line, no state.
    if (v.free == solar_code::kTooSmall) {
        out << "Aquí no cabe la cabaña.\n";
        return true;
    }
    if (v.free == solar_code::kTaken) {
        out << site_taken_words(v) << "\n";
        return true;
    }
    const PersonId head = house_head(house);
    out << "SITIO PARA LA CASA DE " << upper(unique_name(head != kNobody ? head : house)) << " · " << site_state_word(v.state) << "\n";
    // Two reasons (§5.8.2, 4): bueno, two in favour (or one and one against, if there is one);
    // sirve, one and one; malo, two against (or one against and one in favour, if there is one).
    std::vector<std::uint8_t> favour;
    std::vector<std::uint8_t> against;
    for (std::uint8_t k = 0; k < solar_code::kCriteria; ++k) {
        if (v.notes[k] > 0) favour.push_back(k);
        if (v.notes[k] < 0) against.push_back(k);
    }
    std::stable_sort(favour.begin(), favour.end(), [&](std::uint8_t a, std::uint8_t b) { return v.notes[a] > v.notes[b]; });
    std::stable_sort(against.begin(), against.end(), [&](std::uint8_t a, std::uint8_t b) { return v.notes[a] < v.notes[b]; });
    std::vector<std::uint8_t> shown;
    if (v.state == solar_code::kGood) {
        if (!favour.empty()) shown.push_back(favour[0]);
        if (!against.empty()) shown.push_back(against[0]);
        else if (favour.size() > 1) shown.push_back(favour[1]);
    } else if (v.state == solar_code::kBad) {
        if (!against.empty()) shown.push_back(against[0]);
        if (!favour.empty()) shown.push_back(favour[0]);
        else if (against.size() > 1) shown.push_back(against[1]);
    } else {
        if (!favour.empty()) shown.push_back(favour[0]);
        if (!against.empty()) shown.push_back(against[0]);
    }
    const BuildParams& p = construction_->data().params;
    std::int32_t members = 0;
    for (const PersonId id : world_.people().living()) members += agenda_->household_of(id) == house ? 1 : 0;
    const BuildSite& s = construction_->data().sites[v.site];
    // P1604: its own begun hut stands here, a reason in favour without icon (it takes the first place).
    const ConstructionSystem::Work* own = construction_->window_hut(world_, house, world_.days_elapsed() + 1);
    if (own != nullptr && ConstructionSystem::begun(*own) && construction_->site_of(*own) == v.site) {
        out << "  Ya está empezada aquí.\n";
        if (shown.size() > 1) shown.pop_back();
    }
    // P1612: another house's begun hut stands here; it goes before the reasons (before the click).
    if (const PersonId other = site_begun_by(house, v.site); other != kNobody) {
        out << "  " << site_begun_words(other) << "\n";
        if (shown.size() > 1) shown.pop_back();
    }
    for (const std::uint8_t k : shown) {
        out << "  [" << site_reason_word(k) << "] " << note_line(k, v.notes[k], s.shelter_by, members >= p.site_many_mouths) << "\n";
    }
    // What the house says (never a threat nor a reproach).
    std::string says;
    if (v.rank == 1) {
        says = v.reason == solar_code::kNoReason || v.state == solar_code::kBad ? "Si no hay otro, aquí."
               : v.state == solar_code::kGood                                 ? "Aquí estaremos bien."
                                                                              : "No es gran cosa, pero es lo mejor que queda.";
    } else {
        const std::string theirs = first < values.size() ? theirs_words(values[first].reason) : std::string("otro sitio");
        says = v.state == solar_code::kBad ? "Aquí lo pasaremos mal. Preferiríamos " + theirs + "."
                                           : "Preferiríamos " + theirs + ".";
    }
    out << "  La casa: «" << says << "»\n";
    if (options_.details) {
        out << "  (pruebas) notas llano " << v.notes[solar_code::kNoteSlope] << ", abrigo " << v.notes[solar_code::kNoteShelter]
            << ", agua " << v.notes[solar_code::kNoteWater] << ", piedra " << v.notes[solar_code::kNoteStone] << "; suma "
            << v.value << "; puesto " << static_cast<int>(v.rank) << "; jornadas de allanar "
            << construction_->site_level_days(v.site).to_double() << " y de acarreo "
            << construction_->site_haul_days(v.site).to_double() << "\n";
    }
    return true;
}

// «sitios [<casa>] [<n.º>]»: the card; a house's sites; the sheet of one.
void TextGame::show_sites(std::span<const std::string_view> words, std::ostream& out) const {
    if (!sites_on()) {
        out << "En esta partida no hay obras.\n";
        return;
    }
    if (words.empty()) {
        if (site_card().empty()) {
            out << "Ninguna casa va a levantar su cabaña ahora. «sitios <casa>» enseña los sitios de una casa.\n";
            return;
        }
        show_site_card(out);
        return;
    }
    const std::vector<PersonId> who = find_people(words[0]);
    if (who.size() != 1) {
        out << (who.empty() ? "No encuentro a «" : "Hay varias personas llamadas «") << words[0]
            << "»; usa su número (lo ves en «gente»).\n";
        return;
    }
    const PersonId house = agenda_->household_of(who[0]) != kNobody ? agenda_->household_of(who[0]) : who[0];
    std::vector<PersonId> by;
    const std::vector<SiteValue> values = site_view(house, &by);
    if (words.size() >= 2) {
        const std::optional<std::int64_t> n = to_int(words[1]);
        if (!n || *n < 1 || *n > static_cast<std::int64_t>(construction_->data().sites.size()) ||
            !site_sheet(house, static_cast<std::size_t>(*n - 1), out)) {
            out << "No hay ningún sitio con ese número para esa casa.\n";
        }
        return;
    }
    const PersonId head = house_head(house);
    out << "SITIOS PARA LA CASA DE " << upper(unique_name(head != kNobody ? head : house)) << "\n";
    std::vector<std::size_t> order;
    for (std::size_t i = 0; i < values.size(); ++i) {
        if (values[i].free == solar_code::kFree) order.push_back(i);
    }
    std::stable_sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) {
        const std::uint8_t ra = values[a].rank == 0 ? 9 : values[a].rank;
        const std::uint8_t rb = values[b].rank == 0 ? 9 : values[b].rank;
        return ra != rb ? ra < rb : values[a].value > values[b].value;
    });
    for (const std::size_t i : order) {
        const SiteValue& v = values[i];
        out << "  " << (v.rank > 0 ? "* " : "  ") << (v.site + 1 < 10 ? " " : "") << v.site + 1 << "  " << site_state_word(v.state) << " · "
            << site_reason_word(v.reason) << "\n";
    }
    for (std::size_t i = 0; i < values.size(); ++i) {
        if (by[i] != kNobody) out << "  " << values[i].site + 1 << "  ya es de la casa de " << plain_name(house_head(by[i])) << "\n";
    }
    out << "  (* lo que marca la ayuda; «sitios <casa> <n.º>» enseña la ficha y «sitio <casa> <n.º>» le da el sitio)\n";
}

// «sitio <casa> <n.º>»: the order 404, checked as the core checks it (P686).
void TextGame::site_command(std::span<const std::string_view> words, std::ostream& out) {
    if (!sites_on()) {
        out << "En esta partida no hay obras.\n";
        return;
    }
    if (words.size() < 2) {
        out << "Di la casa (una persona, por nombre o número) y el número del sitio («sitios <casa>» los enseña).\n";
        return;
    }
    const std::vector<PersonId> who = find_people(words[0]);
    if (who.size() != 1) {
        out << (who.empty() ? "No encuentro a «" : "Hay varias personas llamadas «") << words[0]
            << "»; usa su número (lo ves en «gente»).\n";
        return;
    }
    const PersonId house = agenda_->household_of(who[0]) != kNobody ? agenda_->household_of(who[0]) : who[0];
    const ConstructionSystem::Work* hut = construction_->window_hut(world_, house, world_.days_elapsed() + 1);
    if (hut == nullptr) {
        out << "Esa casa no tiene ahora ninguna cabaña por colocar.\n";
        return;
    }
    const std::optional<std::int64_t> n = to_int(words[1]);
    std::vector<PersonId> by;
    const std::vector<SiteValue> values = site_view(house, &by);
    std::size_t at = values.size();
    for (std::size_t i = 0; i < values.size() && n; ++i) {
        if (static_cast<std::int64_t>(values[i].site) + 1 == *n) at = i;
    }
    if (at == values.size()) {
        out << "No hay ningún sitio con ese número para esa casa.\n";
        return;
    }
    if (by[at] != kNobody) {
        out << "Ese sitio ya es de la casa de " << plain_name(house_head(by[at])) << ".\n";
        return;
    }
    if (values[at].free == solar_code::kTooSmall) {
        out << "Aquí no cabe la cabaña.\n";
        return;
    }
    if (values[at].free == solar_code::kTaken) {
        out << site_taken_words(values[at]) << "\n";
        return;
    }
    OrderRequest request;
    request.kind = order_kind::kWorkSite;
    request.target = hut->id;
    request.params[0] = *n;
    send_build(request, out, "sitio " + std::to_string(*n) + " para la " + lower_first(site_house_words(house)) + " (" +
                                 site_state_word(values[at].state) + " · " + site_reason_word(values[at].reason) + ")");
}

void TextGame::sites_help(std::ostream& out) const {
    out << "SITIOS PARA LAS CABAÑAS\n"
           "  llano   El suelo no pide allanar.\n"
           "  abrigo  Resguardado del viento de la lluvia y del frío, y con sol en invierno: menos leña.\n"
           "  agua    Cerca de la fuente o del arroyo: menos camino con los cántaros.\n"
           "  piedra  Cerca de donde sale la piedra: menos acarreo para la obra.\n"
           "Sobre cada estaca, lo mejor de ese sitio. El remate dice cómo es: ramo, bueno; madeja, sirve; aspa, malo.\n"
           "Un sitio malo también se puede elegir: costará más leña, más camino o más trabajo.\n"
           "  sitios [<casa>] [<n.º>]   las casas que van a levantar su cabaña; los sitios de una casa; la ficha de uno\n"
           "  sitio <casa> <n.º>        le da ese sitio (el día que abre su cabaña; si no, va al que prefiere)\n";
}

std::vector<TextGame::Warning> TextGame::site_warnings() const {
    std::vector<Warning> found;
    if (!sites_on()) return found;
    const std::int64_t today = world_.days_elapsed();
    for (const SiteCardLine& line : site_card()) {
        const ConstructionSystem::Work* w = construction_->find(line.work);
        if (w == nullptr || w->opened != today || w->opened == start_day_) continue;
        const PersonId head = house_head(line.house);
        Warning warning{TimeCut{}, false, "la casa de " + unique_name(head != kNobody ? head : line.house) + " va a levantar su cabaña", 0};
        warning.cause = kWarningSite;
        warning.cut.who = line.house;
        found.push_back(std::move(warning));
    }
    return found;
}

}  // namespace galsim::text
