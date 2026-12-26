// The people from outside in the text (decision 0087 §1, ADR 0091;
// gente-de-fuera.md §7.1 with Iria's words of §15.1). Phrases not in §15
// carry [→ IRIA] and are listed in ADR 0091.
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <ostream>
#include <string>
#include <string_view>
#include <vector>

#include "galsim/arrivals.hpp"
#include "galsim/assembly.hpp"
#include "galsim/calendar.hpp"
#include "galsim/event_kinds.hpp"
#include "galsim/neighbours.hpp"
#include "text_game.hpp"

namespace galsim::text {

namespace {

using namespace arrival_code;

const char* season_of_word(Season season) {
    switch (season) {
        case Season::Spring: return "primavera";
        case Season::Summer: return "verano";
        case Season::Autumn: return "otoño";
        case Season::Winter: return "invierno";
    }
    return "";
}

// Presentation only (doubles are allowed here, never in the logic).
std::string decimal_of(Fixed value, int decimals) {
    const double v = static_cast<double>(value.raw()) / static_cast<double>(std::int64_t{1} << Fixed::kFracBits);
    char buffer[64];
    std::snprintf(buffer, sizeof buffer, "%.*f", decimals, v);
    std::string text(buffer);
    std::replace(text.begin(), text.end(), '.', ',');
    return text;
}

std::string lower_word(std::string_view text) {
    std::string out(text);
    for (char& c : out) {
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
    }
    return out;
}

const char* number_words(std::size_t n) {
    static const char* const kWords[] = {"cero", "un", "dos", "tres", "cuatro", "cinco", "seis", "siete", "ocho", "nueve", "diez"};
    return n < std::size(kWords) ? kWords[n] : "muchos";
}

}  // namespace

const Arrival* TextGame::arrival_of_person(PersonId id) const {
    return arrivals_ != nullptr && arrivals_->enabled() ? arrivals_->arrival_of(id) : nullptr;
}

std::string TextGame::foreign_mark(PersonId id) const {
    // §15.1: «(de fuera)» next to the name while they are.
    if (arrivals_ == nullptr || !arrivals_->enabled() || !arrivals_->foreign(id, world_.days_elapsed())) return {};
    return " (de fuera)";
}

// {de_donde}: «de abajo»; in the game's voice, the first arrival from that
// castro adds its name on the map: «de abajo (Meira)» (Iria §15, H8).
std::string TextGame::arrival_from(const Arrival& a, bool game_voice) const {
    const ArrivalPlace& place = arrivals_->data().places[a.origin];
    std::string words = place.from;
    if (!game_voice || neighbours_ == nullptr) return words;
    for (const Arrival& b : arrivals_->arrivals()) {
        if (b.origin != a.origin || b.cause == kOrphan) continue;
        if (b.number == a.number) words += " (" + neighbours_->neighbours().neighbours[a.origin].map_name + ")";
        break;
    }
    return words;
}

std::string TextGame::arrival_house(PersonId host) const {
    if (host == kNobody) return "una casa";
    const PersonId head = house_head(host);
    return "la casa de " + name_of(head != kNobody ? head : host);  // F3 (QA mesa-fuera): with the number if repeated
}

std::string TextGame::arrival_cause_words(const Arrival& a) const {
    switch (a.cause) {
        case kHunger: return "Allí pasan hambre.";
        case kRuinedTheft: return "Les robaron el ganado y dicen que no les queda con qué pasar el año.";
        case kRuinedFire: return "El fuego del monte llegó a sus tierras y dicen que lo han perdido casi todo.";
        case kDispute: return "Cuentan que ha roto con los suyos y no puede volver.";
        case kKin:
            if (a.host != kNobody) return "Aquí vive su " + herd_kin(a.members.front(), a.host) + ", " + name_of(a.host) + ".";
            return "Busca dónde quedarse.";
        default: {
            const std::string motive = arrival_motive(a, false);  // P1688
            return motive.empty() ? "Busca dónde quedarse." : motive;
        }
    }
}

// P1688 (Roi; Iria, segunda tanda, [RECONSTRUCCIÓN]): the first that holds of who leads them, on the
// day they came: widowed in the last 3 years; three or more living siblings of the same sex not here;
// 25 or more with no partner and no living parent. No draw: it is true of their life.
std::string TextGame::arrival_motive(const Arrival& a, bool past) const {
    if (a.members.empty() || a.cause != kNone) return {};
    const std::span<const Person> all = world_.people().all();
    const PersonId id = a.members.front();
    if (id == kNobody || id > all.size()) return {};
    const Person& p = all[id - 1];
    const bool woman = p.sex == Sex::Female;
    const auto alive_then = [&](PersonId q) { return q != kNobody && q <= all.size() && (!all[q - 1].is_dead() || all[q - 1].death_day > a.day); };
    // 1. Widowed in the last 3 years (the unions of the demography).
    if (demography_ != nullptr) {
        for (const PersonId partner : demography_->partners_of(id)) {
            if (partner == kNobody || partner > all.size() || !all[partner - 1].is_dead()) continue;
            const std::int64_t died = all[partner - 1].death_day;
            if (died <= a.day && died + 3 * kDaysPerYear >= a.day) {
                if (past) return woman ? "Llegó viuda: allí no tenía casa." : "Llegó viudo: allí ya no tenía casa propia.";
                return woman ? "Se quedó viuda y allí no tiene casa." : "Se quedó viudo y allí ya no tiene casa propia.";
            }
        }
    }
    // 2. Three or more living siblings of the same sex, not in this castro.
    std::int32_t siblings = 0;
    if (p.mother != kNobody || p.father != kNobody) {
        std::vector<PersonId> kin = world_.people().children_of(p.mother != kNobody ? p.mother : p.father);
        for (const PersonId s : kin) {
            if (s == id || all[s - 1].sex != p.sex || !alive_then(s) || all[s - 1].home == castro_) continue;
            ++siblings;
        }
    }
    if (siblings >= 3) {
        if (past) return woman ? "Eran muchas hermanas y allí no había sitio para todas." : "Eran muchos hermanos y allí no había tierra para todos.";
        return woman ? "Son muchas hermanas y allí no hay sitio para todas." : "Son muchos hermanos y allí no hay tierra para todos.";
    }
    // 3. 25 or more, no partner and no living parent.
    const bool partnered = demography_ != nullptr && demography_->partner_of(id) != kNobody && alive_then(demography_->partner_of(id));
    const bool parents = alive_then(p.mother) || alive_then(p.father);
    // Only with a life simulated before (Alto do Castro): of a castro of records nothing is known of
    // its parents, and «no le queda nadie» would be made up (Antía; to Roi).
    if (a.origin == neighbour_code::kAltoDoCastro && People::age_years(p, a.day) >= 25 && !partnered && !parents && a.members.size() == 1) {
        return past ? "Allí ya no le quedaba nadie." : "Ya no le queda nadie allí.";
    }
    return {};
}

// «Aetura y sus dos hijos», «Triteus y Deocena», «Deocena y los suyos» (in the world `w`).
std::string TextGame::arrival_people(const Arrival& a, const World& w, bool count) const {
    if (a.members.empty()) return {};
    const std::span<const Person> all = w.people().all();
    const PersonId lead = a.members.front();
    const std::string first = name_of(lead);
    if (a.members.size() == 1) return first;
    if (a.group == kHouse) return first + " y los suyos";
    std::vector<PersonId> children;
    PersonId partner = kNobody;
    for (std::size_t i = 1; i < a.members.size(); ++i) {
        const PersonId m = a.members[i];
        if (m > all.size()) continue;
        const Person& q = all[m - 1];
        if (q.mother == lead || q.father == lead || (partner != kNobody && (q.mother == partner || q.father == partner))) children.push_back(m);
        else if (partner == kNobody) partner = m;
    }
    if (partner != kNobody && children.empty()) return first + " y " + name_of(partner);
    if (partner != kNobody) return first + " y los suyos";
    if (children.size() == 1) {
        const bool girl = all[children[0] - 1].sex == Sex::Female;
        return first + (girl ? " y su hija" : " y su hijo");
    }
    return first + (count ? std::string(" y sus ") + number_words(children.size()) + " hijos" : std::string(" y sus hijos"));
}

// P1687 (Iria, segunda tanda): «Come con ellos: Aetura y sus dos hijos (de fuera, desde la primavera).»,
// while they are guests of that house, and the first year after a place in it.
std::string TextGame::guests_line(std::span<const PersonId> members) const {
    if (arrivals_ == nullptr || !arrivals_->enabled()) return {};
    const std::int64_t today = world_.days_elapsed();
    std::string out;
    for (const Arrival& a : arrivals_->arrivals()) {
        const bool lodged = a.state == kWaiting ||
                            (a.state == kStays && (a.group == kAlone || a.group == kMother) && a.end_day >= 0 && today - a.end_day < kDaysPerYear);
        if (!lodged || a.host == kNobody || std::find(members.begin(), members.end(), a.host) == members.end()) continue;
        const bool anyone = std::any_of(a.members.begin(), a.members.end(), [&](PersonId id) {
            return id <= world_.people().size() && !world_.people().all()[id - 1].is_dead() && world_.people().all()[id - 1].home == castro_;
        });
        if (!anyone) continue;
        const Date came = date_from_days(world_.config().start_year, a.day);
        const bool last_year = (today - start_day_) / kDaysPerYear > (a.day - start_day_) / kDaysPerYear;
        out += std::string(out.empty() ? "Come con ellos: " : "; ") + arrival_people(a, world_, true) + " (de fuera, desde la " +
               season_of_word(season_of(came.day_of_year)) + (last_year ? " pasada" : "") + ")";
    }
    return out.empty() ? out : out + ".";
}

// P1682 (Roi; Iria, segunda tanda): at dawn of the day they come, if they sleep in her house.
std::vector<std::string> TextGame::arrival_dawn_lines() const {
    std::vector<std::string> lines;
    const ArrivalsSystem* arr = copy_systems_.arrivals;
    const AgendaSystem* agenda = copy_systems_.agenda;
    if (arr == nullptr || !arr->enabled() || agenda == nullptr || copy_ == nullptr || led_ == kNobody) return lines;
    const World& w = *copy_;
    const PersonId mine = agenda->household_of(led_);
    for (const Event& e : w.events().between(w.days_elapsed(), w.days_elapsed())) {
        if (e.kind != event_kind::kArrival) continue;
        const Arrival* a = arr->find(arrival_value::number_of(e.value));
        if (a == nullptr || a->members.empty() || a->cause == kOrphan || mine == kNobody ||
            agenda->household_of(static_cast<PersonId>(e.object)) != mine) {
            continue;
        }
        const bool one = a->members.size() == 1;
        std::string line = std::string(one ? "Esta noche duerme en tu casa " : "Esta noche duermen en tu casa ") + arrival_people(*a, w, false) +
                           (one ? ", que viene " : ", que vienen ") + arrivals_->data().places[a->origin].from + ".";
        switch (a->cause) {
            case kHunger: line += " Allí pasan hambre."; break;
            case kDispute: line += one ? " Ha roto con los suyos." : " Han roto con los suyos."; break;  // [→ IRIA] the singular
            case kRuinedTheft:
            case kRuinedFire: line += one ? " Se quedó sin nada." : " Se quedaron sin nada."; break;  // [→ IRIA] the singular
            default: break;
        }
        lines.push_back(line);
    }
    return lines;
}

// P1682: the night of the assembly that voted on them, if they are of her house.
std::vector<std::string> TextGame::arrival_night_lines() const {
    std::vector<std::string> lines;
    const ArrivalsSystem* arr = copy_systems_.arrivals;
    const AgendaSystem* agenda = copy_systems_.agenda;
    if (arr == nullptr || !arr->enabled() || agenda == nullptr || copy_ == nullptr || led_ == kNobody) return lines;
    const World& w = *copy_;
    const PersonId mine = agenda->household_of(led_);
    for (const Event& e : w.events().between(w.days_elapsed(), w.days_elapsed())) {
        if (e.kind != event_kind::kArrivalDecided) continue;
        const std::uint8_t what = arrival_value::what_of(e.value);
        if (what != kDecidedYes && what != kDecidedNo) continue;
        const Arrival* a = arr->find(arrival_value::number_of(e.value));
        if (a == nullptr || a->members.empty() || mine == kNobody || agenda->household_of(static_cast<PersonId>(e.object)) != mine) continue;
        const bool one = a->members.size() == 1;
        const bool own_house = a->group == kCouple || a->group == kHouse;
        if (what == kDecidedYes) {
            lines.push_back(own_house ? "La asamblea les da sitio: tendrán casa propia."  // [→ IRIA]
                            : one     ? "La asamblea le da sitio: se queda en tu casa."   // [→ IRIA] the singular
                                      : "La asamblea les da sitio: se quedan en tu casa.");
        } else {
            lines.push_back(one ? "La asamblea no le da sitio: mañana se va." : "La asamblea no les da sitio: mañana se van.");  // singular [→ IRIA]
        }
    }
    return lines;
}

// {, grupo} of §15.1: «, con su mujer, Ama, y sus hijos», «, con sus dos hijos», «, con toda su casa, 5 personas».
std::string TextGame::arrival_group_words(const Arrival& a) const {
    const std::span<const Person> all = world_.people().all();
    const PersonId lead = a.members.front();
    std::vector<PersonId> children;
    PersonId partner = kNobody;
    for (std::size_t i = 1; i < a.members.size(); ++i) {
        const PersonId m = a.members[i];
        const Person& p = all[m - 1];
        if (p.mother == lead || p.father == lead || (partner != kNobody && (p.mother == partner || p.father == partner))) {
            children.push_back(m);
        } else if (partner == kNobody) {
            partner = m;
        }
    }
    switch (a.group) {
        case kCouple: {
            if (partner == kNobody) return {};
            const bool wife = all[partner - 1].sex == Sex::Female;
            return std::string(wife ? ", con su mujer, " : ", con su marido, ") + name_of(partner) +
                   (children.empty() ? std::string() : std::string(", y sus hijos"));
        }
        case kMother: {
            if (children.empty()) return {};
            if (children.size() == 1) {
                const Person& c = all[children[0] - 1];
                const bool small = People::age_years(c, a.day) < arrivals_->data().params.local_age;
                const bool girl = c.sex == Sex::Female;
                return std::string(girl ? ", con su hija" : ", con su hijo") + (small ? (girl ? " pequeña" : " pequeño") : "");
            }
            return std::string(", con sus ") + number_words(children.size()) + " hijos";
        }
        case kHouse: return ", con toda su casa, " + std::to_string(a.members.size()) + " personas";
        default: return {};
    }
}

std::string TextGame::arrival_who(const Arrival& a) const {
    return name_of(a.members.front());  // F3: «Aetura [152]» while another Aetura lives here
}

std::string TextGame::arrival_line(const Event& e) const {
    if (arrivals_ == nullptr || !arrivals_->enabled()) return {};
    const std::uint32_t number = e.kind == event_kind::kOrphanArrives ? static_cast<std::uint32_t>(e.value)
                                                                      : arrival_value::number_of(e.value);
    const Arrival* a = arrivals_->find(number);
    if (a == nullptr || a->members.empty()) return {};
    const ArrivalPlace& place = arrivals_->data().places[a->origin];
    const std::string who = arrival_who(*a);
    switch (e.kind) {
        case event_kind::kArrival: {
            if (a->cause == kOrphan) return {};  // told by kOrphanArrives
            // §15.1: «Ha llegado {quien}, {de_donde}{, grupo}. {causa} Duerme en {casa}, que pedirá sitio para
            // {él/ella/ellos} en la asamblea de {estacion}. · acoger N si|no»
            const bool one = a->members.size() == 1;
            const bool woman = world_.people().all()[a->members.front() - 1].sex == Sex::Female;
            const std::string pronoun = one ? (woman ? "ella" : "él") : "ellos";
            const Season season = season_of(date_from_days(world_.config().start_year, a->vote_day).day_of_year);
            return "Ha llegado " + who + ", " + arrival_from(*a, true) + arrival_group_words(*a) + ". " + arrival_cause_words(*a) +
                   " Duerme en " + arrival_house(static_cast<PersonId>(e.object)) + ", que pedirá sitio para " + pronoun +
                   " en la asamblea de " + season_of_word(season) + ". · acoger " + std::to_string(a->number) + " si|no";
        }
        case event_kind::kOrphanArrives: {
            // §15.1: only the first orphan's event tells it (the siblings come with it).
            if (static_cast<PersonId>(e.subject) != a->members.front()) return {};
            const PersonId kin = static_cast<PersonId>(e.object);
            const std::string relation = "su " + herd_kin(a->members.front(), kin);
            if (a->members.size() == 1) {
                return who + ", que se ha quedado sin padre ni madre en el castro viejo, viene a vivir con " + relation + ", " +
                       name_of(kin) + ", a " + arrival_house(kin) + ".";
            }
            return who + " y sus hermanos, que se han quedado sin padre ni madre en el castro viejo, vienen a vivir con " +
                   relation + ", " + name_of(kin) + ", a " + arrival_house(kin) + ".";
        }
        case event_kind::kArrivalDecided: {
            const std::uint8_t what = arrival_value::what_of(e.value);
            // The yes and the no are in the assembly's lines; the early leaving, in its departure.
            if (what != kDecidedMoved) return {};
            // §15.1 (H5): «{quien} deja {casa}, que ya va corta, y pasa a {casa2}.» The house left is the
            // one before: the host of the event before this one (or of the arrival).
            PersonId before = kNobody;
            for (const Event& f : world_.events().between(a->day, e.day)) {
                if (&f == &e) break;
                if ((f.kind == event_kind::kArrival || f.kind == event_kind::kArrivalDecided) &&
                    arrival_value::number_of(f.value) == number) {
                    before = static_cast<PersonId>(f.object);
                }
            }
            return who + " deja " + arrival_house(before) + ", que ya va corta, y pasa a " +
                   arrival_house(static_cast<PersonId>(e.object)) + ".";
        }
        case event_kind::kArrivalProvision: {
            // P1658: what the house that took them in gives the new house (Iria, 26-12, ADR 0091).
            // F4 (Iria, 26-12): to whom («Triteus y Deocena», «Triteus y los suyos»), and the seed with the food; the
            // words of P1658 (Iria's later revision, ADR 0091), with {quienes}.
            const std::string host = arrival_house(static_cast<PersonId>(e.object));
            const std::string cap = host.empty() ? host : std::string(1, static_cast<char>(host[0] - 'a' + 'A')) + host.substr(1);
            std::string whom = name_of(a->members.front());
            if (a->members.size() == 2) whom += " y " + name_of(a->members[1]);
            else if (a->members.size() > 2) whom += " y los suyos";
            const std::string seed = arrival_value::provision_seed_of(e.value) ? " y la simiente para su primer campo" : "";
            if (arrival_value::provision_gift_of(e.value) > 0) {
                if (arrival_value::provision_full_of(e.value)) return cap + " les da a " + whom + " para pasar hasta la siega" + seed + ".";
                return cap + " les da a " + whom + " lo que puede, pero no les llega hasta la siega" + seed + ".";  // P1658
            }
            if (arrival_value::provision_days_of(e.value) > 0) {
                return cap + " no puede darles nada a " + whom + ": empiezan con lo que les queda de lo que traían.";  // P1658
            }
            return cap + " no puede darles nada a " + whom + ": empiezan sin nada.";
        }
        case event_kind::kArrivalLeft: {
            const std::uint8_t why = arrival_value::what_of(e.value);
            // P1681 (Iria, segunda tanda): who fled a quarrel goes far, out of the game.
            if (a->cause == kDispute && why != kLeftBack) {
                const bool more = arrival_value::left_people_of(e.value) > 1;
                return who + (more ? " se va lejos con los suyos." : " se va lejos.") + " Aquí no le han dado sitio, y a su castro no puede volver.";
            }
            if (why == kLeftEarly) {
                return who + " se va antes de la asamblea: no quiere comerse lo poco que queda en " + arrival_house(a->host) + ".";
            }
            if (why == kLeftBack) return who + " vuelve " + place.to + ". Dicen que allí ya hay comida.";
            // §15.1, the departure the day after the «no» (never «sin techo», H6).
            if (a->has_kin) return who + " se va " + place.to + ". Tenía aquí a los suyos, y eso no se olvida.";
            if (a->cause == kHunger) return who + " se va " + place.to + ". Vino con hambre y se va con ella.";
            return who + " se va " + place.to + ". Aquí no le han dado sitio.";
        }
        default: return {};
    }
}

// P1658 (Iria, 26-12): the seed of the first field given without food, a line before the food's.
std::string TextGame::arrival_seed_line(const Event& e) const {
    if (e.kind != event_kind::kArrivalProvision || arrivals_ == nullptr || !arrivals_->enabled()) return {};
    if (!arrival_value::provision_seed_of(e.value) || arrival_value::provision_gift_of(e.value) > 0) return {};
    const std::string host = arrival_house(static_cast<PersonId>(e.object));
    if (host.empty()) return {};
    return std::string(1, static_cast<char>(host[0] - 'a' + 'A')) + host.substr(1) + " les da la simiente de su primer campo.";
}

// The ficha (§15.1): «Vino {de_donde} {cuando}. {causa} Lo acogió {casa}.»
std::string TextGame::arrival_card_line(PersonId id) const {
    const Arrival* a = arrival_of_person(id);
    if (a == nullptr) return {};
    const Date when = date_from_days(world_.config().start_year, a->day);
    const std::int64_t year = (a->day - start_day_) / kDaysPerYear + 1;
    const std::string cuando = std::string("en ") + season_of_word(season_of(when.day_of_year)) + " del año " + std::to_string(year);
    const bool woman = world_.people().all()[id - 1].sex == Sex::Female;
    if (a->cause == kOrphan) {
        return "Vino " + arrival_from(*a, true) + " " + cuando + ": se había quedado sin padre ni madre. " + (woman ? "La" : "Lo") +
               " acogió " + arrival_house(a->host) + ".";  // [→ IRIA] the orphan's card
    }
    // H-F3 (Iria, ADR 0091): who does not lead the group, with whom they came
    // (the card of who leads them tells the rest).
    const PersonId lead = a->members.front();
    // F7 (Iria, 26-12): who came small. «Llegó pequeña con su madre, de abajo.»
    if (id != lead && People::age_years(world_.people().all()[id - 1], a->day) < arrivals_->data().params.local_age) {
        const std::string kin = herd_kin(id, lead);
        const std::string with = kin == "madre" ? "su madre" : kin == "padre" ? "su padre" : "los suyos";
        return std::string(woman ? "Llegó pequeña con " : "Llegó pequeño con ") + with + ", " + arrival_from(*a, true) + ".";
    }
    if (id != lead) {
        const std::string kin = herd_kin(id, lead);
        return "Vino " + arrival_from(*a, true) + " " + cuando + " con " + (kin.empty() ? std::string() : "su " + kin + ", ") +
               name_of(lead) + ".";
    }
    // Who leads them: the cause in the past.
    std::string cause;
    switch (a->cause) {
        case kHunger: cause = "Allí pasaban hambre."; break;
        case kRuinedTheft: cause = "Les habían robado el ganado."; break;
        case kRuinedFire: cause = "El fuego del monte les había quemado casi todo."; break;
        case kDispute: cause = "Contaban que había roto con los suyos."; break;
        case kKin:
            cause = a->host != kNobody ? "Aquí vivía su " + herd_kin(lead, a->host) + ", " + name_of(a->host) + "."
                                       : "Buscaba dónde quedarse.";
            break;
        default: {
            const std::string motive = arrival_motive(*a, true);  // P1688
            cause = motive.empty() ? "Buscaba dónde quedarse." : motive;
            break;
        }
    }
    return "Vino " + arrival_from(*a, true) + " " + cuando + ". " + cause + " " + (woman ? "La" : "Lo") + " acogió " +
           arrival_house(a->host) + ".";
}

// The 116 in the assembly's lines: the outcome in Iria's words, then the houses.
void TextGame::show_take_in(const AssemblyDecision& d, bool probe, std::ostream& out) const {
    const Arrival* a = arrivals_ != nullptr ? arrivals_->find(static_cast<std::uint32_t>(d.approved[0])) : nullptr;
    if (a == nullptr || a->members.empty()) return;
    const std::string who = arrival_who(*a);
    // §15.1: «Darle sitio a {quien}» (with a group: «… y los suyos»).
    out << "  «Darle sitio a " << who << (a->members.size() > 1 ? " y los suyos" : "") << "» (lo pide "
        << arrival_house(a->host) << ")\n";  // Iria (ADR 0091): «(lo pide la casa de …)»
    if (!probe) {
        out << "  → ";
        if (d.outcome == assembly_outcome::kPassed) {
            out << "La asamblea le da sitio a " << who << ". Se queda en " << arrival_house(a->host) << ".\n";
        } else {
            out << "La asamblea no le da sitio a " << who << ".\n";
        }
    }
    show_votes(d, probe, out);
}

// The eve: the 116 of tomorrow, with what each house would vote (probe, as the others).
void TextGame::show_take_in_eve(std::int64_t day, std::ostream& out) const {
    if (arrivals_ == nullptr || !arrivals_->enabled() || assembly_ == nullptr) return;
    for (const Arrival& a : arrivals_->arrivals()) {
        if (a.state != kWaiting || a.vote_day != day) continue;
        const std::optional<AssemblyDecision> d = assembly_->vote_take_in(world_, day, *arrivals_, a);
        if (!d) continue;
        show_take_in(*d, true, out);
        // [→ IRIA] the order beside it.
        out << "      Para hablar: «acoger " << a.number << " si» (a favor) o «acoger " << a.number
            << " no» (en contra); «acoger " << a.number << " dejar», para callar.\n";
    }
}

// «llegadas»: who waits for the assembly and who is «de fuera» (§7.1). [→ IRIA] the headings and the rows.
void TextGame::show_arrivals(std::ostream& out) const {
    if (arrivals_ == nullptr || !arrivals_->enabled()) {
        out << "En esta partida no llega gente de fuera.\n";  // [→ IRIA]
        return;
    }
    const std::int64_t today = world_.days_elapsed();
    bool any = false;
    for (const Arrival& a : arrivals_->arrivals()) {
        if (a.state != kWaiting) continue;
        if (!any) out << "Esperan la asamblea:\n";
        any = true;
        const Season season = season_of(date_from_days(world_.config().start_year, a.vote_day).day_of_year);
        out << "  " << a.number << " · " << arrival_who(a) << ", " << arrival_from(a, true) << arrival_group_words(a) << ". "
            << arrival_cause_words(a) << " Duerme en " << arrival_house(a.host) << "; la asamblea de " << season_of_word(season)
            << " ("  << format_date_es(date_from_days(world_.config().start_year, a.vote_day)) << ")";
        if (a.stance == kStanceFor) out << "; hablarás a favor";
        if (a.stance == kStanceAgainst) out << "; hablarás en contra";
        out << ".\n";
    }
    if (!any) out << "Nadie espera la asamblea para pedir sitio.\n";
    std::vector<PersonId> foreign;
    for (const Newcomer& n : arrivals_->newcomers()) {
        const Person& p = world_.people().all()[n.person - 1];
        // F6 (QA mesa-fuera): until the assembly votes, only under «Esperan la asamblea».
        const Arrival* a = arrivals_->arrival_of(n.person);
        if (a != nullptr && a->state == kWaiting) continue;
        if (!p.is_dead() && p.home == castro_ && arrivals_->foreign(n.person, today)) foreign.push_back(n.person);
    }
    // F7 (Iria, 26-12): who came small and is «de aquí» already, the first year.
    std::vector<PersonId> small;
    for (const Newcomer& n : arrivals_->newcomers()) {
        const Person& p = world_.people().all()[n.person - 1];
        const Arrival* a = arrivals_->arrival_of(n.person);
        if (a == nullptr || a->state == kWaiting || p.is_dead() || p.home != castro_ || arrivals_->foreign(n.person, today)) continue;
        if (n.person == a->members.front() || today - a->day >= kDaysPerYear) continue;
        if (People::age_years(p, a->day) < arrivals_->data().params.local_age) small.push_back(n.person);
    }
    if (!foreign.empty() || !small.empty()) {
        out << "De fuera:\n";
        for (const PersonId id : foreign) out << "  " << name_of(id) << ". " << arrival_card_line(id) << "\n";
        for (const PersonId id : small) {
            const bool girl = world_.people().all()[id - 1].sex == Sex::Female;
            out << "  " << name_of(id) << (girl ? ", que llegó pequeña, ya es de aquí." : ", que llegó pequeño, ya es de aquí.") << "\n";
        }
    }
    if (options_.details) {
        out << "(pruebas) Sorteo del mes por vecino: empuje × cuota → probabilidad\n";
        for (std::uint8_t code = 0; code <= neighbour_code::kCastrovite; ++code) {
            const ArrivalDraw d = arrivals_->draw_of(world_, code);
            if (!d.exists) continue;
            out << "  " << neighbours_->neighbours().neighbours[code].map_name << ": " << decimal_of(d.push, 2) << " × "
                << decimal_of(d.share, 3) << " → " << decimal_of(d.chance * Fixed::from_int(1000), 2) << " ‰\n";
        }
    }
}

// «acoger <n.º> si|no|dejar» (order 940).
void TextGame::arrival_command(std::span<const std::string_view> words, std::ostream& out) {
    if (arrivals_ == nullptr || !arrivals_->enabled()) {
        out << "En esta partida no llega gente de fuera.\n";  // [→ IRIA]
        return;
    }
    if (life_ != nullptr && life_->mode() == play_mode::kLife) {
        out << "En Una vida solo hablas por tu casa, no por todo el castro.\n";  // [→ IRIA]
        return;
    }
    if (words.size() != 2) {
        out << "Di el número de la llegada («llegadas») y «si», «no» o «dejar».\n";  // [→ IRIA]
        return;
    }
    const std::string n(words[0]);
    const bool digits = !n.empty() && n.size() < 6 && std::all_of(n.begin(), n.end(), [](char c) { return c >= '0' && c <= '9'; });
    const Arrival* a = digits ? arrivals_->find(static_cast<std::uint32_t>(std::stoul(n))) : nullptr;
    if (a == nullptr || a->state != kWaiting) {
        out << "No hay nadie esperando con ese número («llegadas»).\n";  // [→ IRIA]
        return;
    }
    const std::string w = lower_word(words[1]);
    const std::int64_t stance = w == "si" || w == "sí" ? kStanceFor : w == "no" ? kStanceAgainst : w == "dejar" ? kStanceNone : -1;
    if (stance < 0) {
        out << "Di «si», «no» o «dejar».\n";  // [→ IRIA]
        return;
    }
    OrderRequest r;
    r.kind = order_kind::kSpeakForArrival;
    r.target = castro_;
    r.params[0] = a->number;
    r.params[1] = stance;
    const std::string who = arrival_who(*a);
    send_build(r, out,
               stance == kStanceFor       ? "hablarás a favor de darle sitio a " + who
               : stance == kStanceAgainst ? "hablarás en contra de darle sitio a " + who
                                          : "lo dejas a las casas");  // [→ IRIA]
}

}  // namespace galsim::text
