// The weddings with the neighbours of records in the text, CF18-b (ADR 0094;
// conflictos.md §18.5 with Iria's phrases of §18.12). Never the word «dote»
// in what the people read («se lleva dos cabras»), and nothing of the rite:
// «se casa» and no more (C7, P1737). Phrases not in §18.12 carry [→ IRIA]
// and are listed in ADR 0094.
#include <algorithm>
#include <cstddef>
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
#include "galsim/demography.hpp"
#include "galsim/event_kinds.hpp"
#include "galsim/food.hpp"
#include "galsim/neighbours.hpp"
#include "galsim/weddings.hpp"
#include "text_game.hpp"

namespace galsim::text {

namespace {

using namespace wedding_code;

// «dos cabras», «una vaca y tres ovejas» (the guide of speech: words, not figures).
std::string heads_words(std::int64_t value) {
    static constexpr const char* kOne[food_code::kSpecies] = {"una vaca", "una oveja", "una cabra", "un cerdo"};
    static constexpr const char* kMany[food_code::kSpecies] = {"vacas", "ovejas", "cabras", "cerdos"};
    static constexpr const char* kNumbers[] = {"", "", "dos", "tres", "cuatro", "cinco", "seis", "siete", "ocho", "nueve", "diez"};
    std::vector<std::string> parts;
    for (std::size_t k = 0; k < food_code::kSpecies; ++k) {
        const std::int64_t n = herd_value::heads(value, k);
        if (n == 1) parts.emplace_back(kOne[k]);
        if (n >= 2) parts.push_back((n <= 10 ? std::string(kNumbers[n]) : std::to_string(n)) + " " + kMany[k]);
    }
    std::string out;
    for (std::size_t i = 0; i < parts.size(); ++i) out += (i == 0 ? "" : i + 1 == parts.size() ? " y " : ", ") + parts[i];
    return out;
}

// QA regalo B7: the decimal comma (display only).
std::string comma(std::string text) {
    for (char& c : text) c = c == '.' ? ',' : c;
    return text;
}

const char* count_word(std::int64_t n) {
    static constexpr const char* kWords[] = {"cero", "un", "dos", "tres", "cuatro", "cinco", "seis", "siete", "ocho", "nueve", "diez"};
    return n >= 0 && n <= 10 ? kWords[n] : nullptr;
}

}  // namespace

const Wedding* TextGame::wedding_of_person(PersonId id) const {
    return weddings_ != nullptr && weddings_->enabled() ? weddings_->wedding_of(id) : nullptr;
}

// An event of a wedding's day the line of the 60 already tells: the move, the union and the heads.
bool TextGame::wedding_told(const Event& e) const {
    if (weddings_ == nullptr || !weddings_->enabled() || weddings_->weddings().empty()) return false;
    const auto of = [&](std::uint64_t id) {
        const Wedding* w = id == 0 ? nullptr : weddings_->wedding_of(static_cast<PersonId>(id));
        return w != nullptr && w->day == e.day;
    };
    switch (e.kind) {
        case event_kind::kMove: return event_kind::move_reason_of(e.value) == event_kind::move_reason::kUnion && of(e.subject);
        case event_kind::kUnion: return of(e.subject) || of(e.object);
        case event_kind::kHerdDowry: return of(e.subject);
        default: return false;
    }
}

// {grupo} of Iria (§18.12): «los de abajo»; with the name on the map the first
// wedding with that neighbour (P1578), and always in a card.
std::string TextGame::wedding_place(std::uint8_t n, const Wedding* w, bool map) const {
    const Neighbour& nb = neighbours_->neighbours().neighbours[n];
    std::string words = nb.speech;
    bool first = map;
    if (!map && w != nullptr) {
        for (const Wedding& x : weddings_->weddings()) {
            if (x.neighbour != n) continue;
            first = &x == w;
            break;
        }
    }
    if (first) words += " (" + nb.map_name + ")";
    return words;
}

// «Viene ella, porque él cuida de su madre.» (Iria §18.12, cuarta tanda): the practical reason that changed the rule.
std::string TextGame::wedding_reason_words(const Wedding& w, bool past) const {
    if (!w.overrode || w.reason == kReasonNone || w.partner == kNobody) return {};  // only if it changed the rule
    const std::span<const Person> all = world_.people().all();
    const bool she_comes = all[w.partner - 1].sex == Sex::Female;
    // The card is in the past: «Vino ella, porque él cuidaba de su madre.» (Iria, 27-12: good)
    const std::string comes = std::string(past ? "Vino " : "Viene ") + (she_comes ? "ella" : "él") + ", porque ";
    const std::string ours = she_comes ? "él" : "ella";
    switch (w.reason) {
        case kReasonHead: return comes + ours + (past ? " llevaba la casa." : " lleva la casa.");
        case kReasonChildren: return comes + ours + (past ? " tenía a sus hijos aquí." : " tiene a sus hijos aquí.");
        case kReasonParents: {
            const char* whom = w.cares == kCaresBoth ? "de sus padres" : w.cares == kCaresFather ? "de su padre" : "de su madre";
            return comes + ours + (past ? " cuidaba " : " cuida ") + whom + ".";
        }
        default: return {};
    }
}

// The heads of the wedding's day (the dowry out of ours, or in of who came).
std::string TextGame::wedding_heads(const Wedding& w) const {
    const PersonId who = w.comes ? w.partner : w.person;
    for (const Event& e : world_.events().between(w.day, w.day)) {
        if (e.kind == event_kind::kHerdDowry && static_cast<PersonId>(e.subject) == who) return heads_words(e.value);
    }
    return {};
}

// The house of ours that day: its head, if it is not ours (who went is no longer in any house).
PersonId TextGame::wedding_house_head(const Wedding& w) const {
    const std::span<const Person> all = world_.people().all();
    PersonId member = w.house != w.person ? w.house : kNobody;
    for (const PersonId p : {all[w.person - 1].mother, all[w.person - 1].father}) {
        if (member == kNobody && p != kNobody && !all[p - 1].is_dead() && all[p - 1].home == castro_) member = p;
    }
    if (w.comes) member = w.person;
    if (member == kNobody || member > all.size() || all[member - 1].is_dead() || all[member - 1].home != castro_) return kNobody;
    PersonId head = house_head(member);
    // QA regalo B1: the house as it was before the wedding, so never named by who came
    // (without him, as the assembly would have seen it that day).
    if (w.comes && agenda_ != nullptr && assembly_ != nullptr) {
        const PersonId house = agenda_->household_of(member);
        std::vector<PersonId> members;
        for (const PersonId id : world_.people().living()) {
            if (id != w.partner && house != kNobody && agenda_->household_of(id) == house) members.push_back(id);
        }
        if (members.empty()) members.push_back(member);
        head = assembly_->head_of(world_, members, w.day);
        if (head == kNobody) head = member;
    }
    return head == w.person || head == w.partner ? kNobody : head;
}

// The news of the event 60 (Iria §18.12): block 3 one of ours, block 4 between two neighbours.
std::string TextGame::wedding_line(const Event& e) const {
    if (weddings_ == nullptr || !weddings_->enabled() || neighbours_ == nullptr) return {};
    const NeighbourData& nd = neighbours_->neighbours();
    if (wedding_value::between_of(e.value)) {
        const std::uint8_t a = wedding_value::neighbour_of(e.value);
        const std::uint8_t b = wedding_value::groom_of(e.value);
        if (a >= neighbour_code::kCount || b >= neighbour_code::kCount) return {};
        // P1797 (Iria): three forms, chosen by the day (no draw); a is hers, b his.
        const std::string& hers = nd.neighbours[a].speech;
        const std::string& his = nd.neighbours[b].speech;
        switch (e.day % 3) {
            case 1: return "Se ha casado uno de " + his + " con una de " + hers + ": se va a vivir allí.";
            case 2: return "Hay boda entre " + hers + " y " + his + ": una de " + hers + " se va con ellos.";
            default: return "Dicen que una de " + hers + " se casa con uno de " + his + ".";
        }
    }
    const Wedding* w = nullptr;
    for (const Wedding& x : weddings_->weddings()) {
        if (x.person == static_cast<PersonId>(e.subject) && x.day == e.day) w = &x;
    }
    if (w == nullptr) return {};
    const std::span<const Person> all = world_.people().all();
    const std::string place = wedding_place(w->neighbour, w, false);
    const PersonId head = wedding_house_head(*w);
    const std::string house = head != kNobody ? ", de la casa de " + name_of(head) : std::string();
    const std::string heads = wedding_heads(*w);
    // P1794, P1798 (Iria): «Desde el convite se hablaba de ello.» before «Ya tenemos parientes allí.» (the first with them).
    std::string tails;
    if (w->feast) tails += " Desde el convite se hablaba de ello.";
    bool first = true;
    for (const Wedding& x : weddings_->weddings()) {
        if (x.neighbour != w->neighbour) continue;
        first = &x == w;
        break;
    }
    if (first) tails += " Ya tenemos parientes allí.";
    if (w->comes) {
        const bool she = all[w->partner - 1].sex == Sex::Female;
        std::string line;
        if (!she) {
            // P1795 (Iria): him coming, the house as it was before the wedding, each name once.
            line = "Se casan " + name_of(w->person) + (head == kNobody ? ", que lleva su casa," : house + ",") + " y " +
                   name_of(w->partner) + ", de " + place + ": él viene a vivir con " + (head == kNobody ? "ella." : "ellos.");
        } else {
            // Without «de la casa de …» when ours heads the house (Iria, 27-12: good).
            line = "Se casan " + name_of(w->person) + house + (house.empty() ? " y " : ", y ") + name_of(w->partner) + ", de " + place +
                   ". Ella viene a vivir aquí.";
        }
        if (!heads.empty()) line += " Trae " + heads + " para la casa.";
        line += tails;
        if (options_.details) {
            if (const std::string why = wedding_reason_words(*w, false); !why.empty()) line += " " + why;
        }
        return line;
    }
    const bool she = all[w->person - 1].sex == Sex::Female;
    return "Se casa " + name_of(w->person) + house + ", con " + (she ? "uno" : "una") + " de " + place + ". Se va a vivir allí" +
           (heads.empty() ? std::string(".") : " y se lleva " + heads + ".") + tails;
}

// The card (Iria §18.12): «Vino de {grupo} (Meira) al casarse con {Aucalus}, hace {n} años.»
std::string TextGame::wedding_card_line(PersonId id) const {
    const Wedding* w = wedding_of_person(id);
    if (w == nullptr || neighbours_ == nullptr) return {};
    const std::int64_t years = (world_.days_elapsed() - w->day) / kDaysPerYear;
    const char* n = count_word(years);
    const std::string when = years == 0 ? "este año"
                             : years == 1 ? "hace un año"
                                          : "hace " + (n != nullptr ? std::string(n) : std::to_string(years)) + " años";
    const std::string place = wedding_place(w->neighbour, w, true);
    if (w->comes && w->partner == id) {
        std::string line = "Vino de " + place + " al casarse con " + name_of(w->person) + ", " + when + ".";
        if (const std::string why = wedding_reason_words(*w, true); !why.empty()) line += " " + why;
        return line;
    }
    if (w->comes) {
        // P1798 (Iria): ours, who stayed: with whom.
        if (w->partner == kNobody) return {};
        const Person& them = world_.people().all()[w->partner - 1];
        return "Se casó con " + name_of(w->partner) + ", de " + place + (them.is_dead() ? std::string(", que ya murió.") : ", " + when + ".");
    }
    return "Se fue a vivir con " + place + " al casarse, " + when + ".";
}

// «Tenemos parientes allí: {Toutona} se casó allí; {Cloutia} vino de allí.» (Iria §18.12): who went there and is
// under lazo_edad_max (always in the past: it does not lie if they died), and who came from there and lives here;
// three names at most and, after a semicolon, «y {n} más» (Iria, 27-12: never glued to the last clause).
std::string TextGame::wedding_kin_line(std::uint8_t n) const {
    if (weddings_ == nullptr || !weddings_->enabled() || neighbours_ == nullptr) return {};
    const std::span<const Person> all = world_.people().all();
    const std::int64_t today = world_.days_elapsed();
    const std::int32_t age_max = neighbours_->neighbours().params.tie_age_max;
    std::vector<PersonId> went;
    std::vector<PersonId> came;
    for (const Wedding& w : weddings_->weddings()) {
        if (w.neighbour != n) continue;
        if (!w.comes && People::age_years(all[w.person - 1], today) < age_max) went.push_back(w.person);
        if (w.comes && w.partner != kNobody && !all[w.partner - 1].is_dead() && all[w.partner - 1].home == castro_) {
            came.push_back(w.partner);
        }
    }
    if (went.empty() && came.empty()) return {};
    const std::size_t total = went.size() + came.size();
    const std::size_t shown_went = std::min<std::size_t>(went.size(), 3);
    const std::size_t shown_came = std::min<std::size_t>(came.size(), 3 - shown_went);
    const auto names = [&](const std::vector<PersonId>& ids, std::size_t k) {
        std::string out;
        for (std::size_t i = 0; i < k; ++i) out += (i == 0 ? "" : i + 1 == k ? " y " : ", ") + name_of(ids[i]);
        return out;
    };
    std::string line = "Tenemos parientes allí: ";
    if (shown_went > 0) line += names(went, shown_went) + (shown_went == 1 ? " se casó allí" : " se casaron allí");
    if (shown_came > 0) line += std::string(shown_went > 0 ? "; " : "") + names(came, shown_came) + (shown_came == 1 ? " vino de allí" : " vinieron de allí");
    const std::size_t more = total - shown_went - shown_came;
    if (more > 0) {
        const char* m = count_word(static_cast<std::int64_t>(more));
        line += "; y " + (m != nullptr ? std::string(m) : std::to_string(more)) + " más";
    }
    return line + ".";
}

// Una vida and «llevar» (§18.5, CF18-b): at dawn, who comes to live in her house by a wedding.
std::vector<std::string> TextGame::wedding_dawn_lines() const {
    if (copy_ == nullptr) return {};
    return wedding_dawn_lines(*copy_, copy_systems_.weddings, copy_systems_.agenda, agenda_ != nullptr ? agenda_->household_of(led_) : kNobody);
}

// `before`: her house the day before (a wedding can split it: QA regalo B3).
std::vector<std::string> TextGame::wedding_dawn_lines(const World& w, const WeddingsSystem* wd, const AgendaSystem* agenda,
                                                      PersonId before) const {
    std::vector<std::string> lines;
    if (wd == nullptr || !wd->enabled() || agenda == nullptr || led_ == kNobody || neighbours_ == nullptr) return lines;
    const PersonId mine = agenda->household_of(led_);
    for (const Wedding& x : wd->weddings()) {
        if (x.day != w.days_elapsed() || !x.comes || x.partner == kNobody) continue;
        if (x.person == led_) {
            // P1796 (Iria): the one led marries, and the other comes.
            lines.push_back("Hoy viene a vivir contigo " + name_of(x.partner) + ", de " + neighbours_->neighbours().neighbours[x.neighbour].speech +
                            ": os casáis.");
            continue;
        }
        if (mine == kNobody) continue;
        if (agenda->household_of(x.person) != mine && x.house != mine && (before == kNobody || x.house != before)) continue;
        const std::string kin = herd_kin(led_, x.person);
        const std::string with = kin.empty() || kin == "pariente" || kin == "parienta" ? name_of(x.person) : "tu " + kin;
        lines.push_back("Hoy viene a vivir con vosotros " + name_of(x.partner) + ", de " +
                        neighbours_->neighbours().neighbours[x.neighbour].speech + ": se casa con " + with + ".");
    }
    return lines;
}

// Una vida and «llevar» (§18.5, CF18-b): at night, who of her house left today by a wedding.
std::vector<std::string> TextGame::wedding_night_lines() const {
    if (copy_ == nullptr) return {};
    return wedding_night_lines(*copy_, copy_systems_.weddings, copy_systems_.agenda, agenda_ != nullptr ? agenda_->household_of(led_) : kNobody);
}

std::vector<std::string> TextGame::wedding_night_lines(const World& w, const WeddingsSystem* wd, const AgendaSystem* agenda,
                                                       PersonId before) const {
    std::vector<std::string> lines;
    if (wd == nullptr || !wd->enabled() || agenda == nullptr || led_ == kNobody || neighbours_ == nullptr) return lines;
    const PersonId mine = agenda->household_of(led_);
    const std::span<const Person> all = w.people().all();
    for (const Wedding& x : wd->weddings()) {
        if (x.day != w.days_elapsed() || x.comes) continue;
        if (x.person == led_) {
            // P1796 (Iria): the one led leaves.
            std::string line = "Hoy te vas con " + neighbours_->neighbours().neighbours[x.neighbour].speech + ": te has casado allí.";
            for (const Event& e : w.events().between(x.day, x.day)) {
                if (e.kind == event_kind::kHerdDowry && static_cast<PersonId>(e.subject) == x.person) {
                    if (const std::string heads = heads_words(e.value); !heads.empty()) line += " Te llevas " + heads + ".";
                }
            }
            lines.push_back(line);
            continue;
        }
        const Person& p = all[x.person - 1];
        const Person& me = all[led_ - 1];
        const bool kin = p.mother == led_ || p.father == led_ || me.mother == x.person || me.father == x.person ||
                         (p.mother != kNobody && p.mother == me.mother) || (p.father != kNobody && p.father == me.father);
        if (x.house != mine && (before == kNobody || x.house != before) && !kin) continue;
        std::string line = name_of(x.person) + " se ha ido hoy con " + neighbours_->neighbours().neighbours[x.neighbour].speech +
                           ": se ha casado allí.";
        for (const Event& e : w.events().between(x.day, x.day)) {
            if (e.kind == event_kind::kHerdDowry && static_cast<PersonId>(e.subject) == x.person) {
                if (const std::string heads = heads_words(e.value); !heads.empty()) line += " Se ha llevado " + heads + ".";
            }
        }
        lines.push_back(line);
    }
    return lines;
}

// QA regalo B3: «dias» stops at the dawn of a wedding of her house (as a death, P1627): who comes
// to live with her, or who of hers leaves today. Empty: no wedding of hers today. Rebuilds the copy.
std::string TextGame::wedding_dawn_cut() {
    if (led_ == kNobody || !rebuild_copy() || copy_ == nullptr || neighbours_ == nullptr) return {};
    const WeddingsSystem* wd = copy_systems_.weddings;
    const AgendaSystem* agenda = copy_systems_.agenda;
    if (wd == nullptr || !wd->enabled() || agenda == nullptr) return {};
    const World& w = *copy_;
    const PersonId mine = agenda->household_of(led_);
    const PersonId before = agenda_ != nullptr ? agenda_->household_of(led_) : kNobody;  // a wedding can split her house
    const std::span<const Person> all = w.people().all();
    const Person& me = all[led_ - 1];
    const auto ours = [&](const Wedding& x) {
        return agenda->household_of(x.person) == mine || x.house == mine || (before != kNobody && x.house == before);
    };
    for (const Wedding& x : wd->weddings()) {
        if (x.day != w.days_elapsed() || x.person == led_) continue;
        const std::string speech = neighbours_->neighbours().neighbours[x.neighbour].speech;
        if (x.comes) {
            if (x.partner == kNobody || mine == kNobody || !ours(x)) continue;
            return "se casa " + name_of(x.person) + " con alguien de " + speech + ", que viene a vivir con vosotros";  // [→ IRIA]
        }
        const Person& p = all[x.person - 1];
        const bool kin = p.mother == led_ || p.father == led_ || me.mother == x.person || me.father == x.person ||
                         (p.mother != kNobody && p.mother == me.mother) || (p.father != kNobody && p.father == me.father);
        if (!ours(x) && !kin) continue;
        return "se casa " + name_of(x.person) + " y se va a vivir con " + speech;  // [→ IRIA]
    }
    return {};
}

// --pruebas «bodas» (§18.5): the weddings, who may this month and why not each single of the ages.
void TextGame::show_weddings_test(std::ostream& out) const {
    if (weddings_ == nullptr || !weddings_->enabled() || neighbours_ == nullptr || agenda_ == nullptr || demography_ == nullptr) {
        out << "En esta partida no hay bodas con los vecinos.\n";  // only --pruebas (Iria, 27-12: good)
        return;
    }
    static constexpr const char* kWhy[kWhyCount] = {"puede",        "edad",          "tiene pareja",       "no busca pareja",
                                                    "tiene con quién dentro", "es de fuera", "en cama o con heridas", "de duelo",
                                                    "su casa ya perdió a alguien", "es tu persona", "en su casa no hay con qué"};
    const std::int64_t today = world_.days_elapsed();
    const std::vector<PersonId> houses = provisional_households(world_, agenda_->data().params, demography_, today);
    out << "Bodas con los vecinos (" << weddings_->weddings().size() << "):\n";
    for (const Wedding& w : weddings_->weddings()) {
        // QA regalo B7: the date with its year (not the agricultural year).
        const std::string date = format_date_es(date_from_days(world_.config().start_year, w.day));
        out << "  " << date << " · " << name_of(w.person) << (w.comes ? " y " + name_of(w.partner) + " (viene)" : " (se va)")
            << " · " << neighbours_->neighbours().neighbours[w.neighbour].map_name;
        if (w.overrode) out << " · " << wedding_reason_words(w, false);
        if (w.hungry) out << " · su castro con hambre";
        if (w.feast) out << " · tras un convite";
        out << "\n";
    }
    const auto feasts = weddings_->feast_days(world_);
    out << "Peso de cada vecino hoy:";
    for (std::uint8_t c = 0; c < neighbour_code::kCount; ++c) {
        const Fixed p = weddings_->weight_of(world_, c, feasts[c]);
        if (neighbours_->neighbours().neighbours[c].kind != neighbour_code::kCastro) continue;
        out << " " << neighbours_->neighbours().neighbours[c].map_name << " " << comma(p.to_string(2)) << " (recelo "
            << weddings_->distrust_of(c) << (weddings_->life_open(c) ? ", agravio de una vida" : "") << ");";
    }
    out << "\nSolteros y viudos de la edad (este mes):\n";
    bool any = false;
    for (const PersonId id : world_.people().living()) {
        const Person& p = world_.people().all()[id - 1];
        if (p.home != castro_ || demography_->partner_of(id) != kNobody) continue;
        const std::uint8_t why = weddings_->why_not(world_, id, houses);
        if (why == kWhyAge || why == kWhyPaired) continue;
        any = true;
        out << "  " << name_of(id) << " (" << People::age_years(p, today) << "): " << kWhy[why] << "\n";
    }
    if (!any) out << "  nadie\n";
}

// --pruebas «boda-forzada <persona> <vecino> [viene|va]»: on the next dawn, out of the draw, if they may.
void TextGame::wedding_test_hook(std::span<const std::string_view> words, std::ostream& out) {
    if (weddings_ == nullptr || !weddings_->enabled() || words.size() < 2) {
        out << "(pruebas) «boda-forzada <persona> <vecino> [viene|va]»: mañana al alba se casa con alguien de ese vecino, si puede.\n";
        return;
    }
    const std::vector<PersonId> found = find_people(words[0]);
    const std::optional<std::uint8_t> n = give_out_neighbour(words[1]);
    if (found.size() != 1 || !n) {
        out << "(pruebas) No sé a quién o con qué vecino.\n";
        return;
    }
    std::uint8_t comes = 0;
    if (words.size() > 2) comes = words[2] == "viene" ? 1 : words[2] == "va" ? 2 : 0;
    weddings_->force_wedding_for_test(found.front(), *n, comes);
    forced_wedding_ = ForcedWedding{world_.days_elapsed(), found.front(), *n, comes};
    out << "(pruebas) Mañana al alba se casa " << name_of(found.front()) << " con alguien de " << give_out_speech(*n, false)
        << ", si puede (no se guarda ni se repite).\n";
}

}  // namespace galsim::text
