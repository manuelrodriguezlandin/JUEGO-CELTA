// The mountain that comes back in the text prototype (M1a, M1b and M1c;
// monte.md §10.8, with Iria's sentences of §10.11.6; ADR 0075): «monte», one
// word more in each row of «zonas», the pasture in «ganado», the parte's lines
// of events 80-85, the eve of a burn, «quemar», «no-quemar», «abrir-senda» and
// «encargo <persona> quemar|rozar». Words, never numbers (P569); --pruebas
// shows the counters and the chance of each link of the fire.

#include <algorithm>
#include <charconv>
#include <cstdio>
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
#include "galsim/event_kinds.hpp"
#include "galsim/life.hpp"
#include "galsim/mountain.hpp"
#include "galsim/needs.hpp"
#include "galsim/neighbours.hpp"
#include "galsim/prestige.hpp"
#include "galsim/zones.hpp"
#include "text_game.hpp"

namespace galsim::text {

namespace {

using namespace mountain_code;

std::string capital(std::string text) {
    if (!text.empty() && text[0] >= 'a' && text[0] <= 'z') text[0] = static_cast<char>(text[0] - 'a' + 'A');
    return text;
}
std::optional<std::int64_t> number(std::string_view text) {
    std::int64_t value = 0;
    const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), value);
    if (error != std::errc{} || end != text.data() + text.size() || text.empty()) return std::nullopt;
    return value;
}

// "de" and "a" with the site's article contracted (Iria §10.11.6): «del collado», «al monte».
std::string of(const std::string& name) { return name.rfind("el ", 0) == 0 ? "del " + name.substr(3) : "de " + name; }
std::string to(const std::string& name) { return name.rfind("el ", 0) == 0 ? "al " + name.substr(3) : "a " + name; }

// The castros the fire can reach in the voice of the game (Iria §10.19):
// Alto do Castro by its name, as told_speech in the conflicts' text.
std::string fire_people(std::uint8_t code) {
    if (code >= kNeighbourIds.size()) return "los de fuera";
    const std::string_view id = kNeighbourIds[code];
    if (id == "alto_do_castro") return "los de Alto do Castro";
    if (id == "meira") return "los de abajo";
    if (id == "xinzo") return "los de más allá de Alto do Castro";
    if (id == "montesandeu") return "los del otro lado del río";
    return "los de fuera";
}

// A site answers to its id, its words and (QM12) each word of its name but
// the articles: «robledal» is both robledales, «río» the vega and the aliseda.
bool site_named(const ZoneSite& site, std::string_view word) {
    const std::string w = folded(word);
    if (w.empty()) return false;
    bool named = folded(site.id) == w;
    for (const std::string& x : site.words) named = named || folded(x) == w;
    if (named || w == "el" || w == "la" || w == "los" || w == "las" || w == "de" || w == "del") return named;
    const std::string name = "_" + folded(site.name) + "_";
    return name.find("_" + w + "_") != std::string::npos;
}

const char* field_word(std::uint8_t stage) {
    switch (stage) {
        case kWorked: return "bien cuidado";
        case kBramble: return "se le mete la zarza";
        case kGorse: return "se le mete el tojo";
        default: return "matorral: hay que rozar antes de arar";
    }
}
const char* pasture_word(std::uint8_t stage) {
    return stage <= kBramble ? "buen pasto" : stage == kGorse ? "se mete el tojo" : "cerrado";
}
const char* path_word(std::uint8_t state) {
    switch (state) {
        case kOpen: return "abierta";
        case kNarrow: return "estrecha";
        case kCovered: return "tapada de hierba";
        default: return "cerrada: se pasa mal";
    }
}

}  // namespace

// {casa} (Iria §10.19): the house as the conflicts name it, by who heads it
// today (the conflict that a fire opens names the same house); «tu casa» in Una vida.
std::string TextGame::mountain_house(PersonId owner) const { return conflict_house(owner); }

std::string TextGame::neighbour_castro(std::uint8_t code) const {
    if (neighbours_ == nullptr || code >= neighbours_->neighbours().neighbours.size()) return {};
    const std::string& name = neighbours_->neighbours().neighbours[code].map_name;
    return name.substr(0, name.find(','));
}

// QM21: «los de abajo (Meira)» the first time on a screen; Alto do Castro already carries its name.
std::string TextGame::mountain_people(std::uint8_t code) const {
    const std::string people = fire_people(code);
    if (code >= kNeighbourIds.size() || kNeighbourIds[code] == "alto_do_castro") return people;
    const std::uint32_t bit = 1U << code;
    const std::string castro = neighbour_castro(code);
    if ((neighbours_named_ & bit) != 0 || castro.empty() || people == "los de fuera") return people;
    neighbours_named_ |= bit;
    return people + " (" + castro + ")";
}

// «el trozo de arriba del collado», or «el monte del castro» for a site of one patch.
std::string TextGame::mountain_patch_place(std::uint8_t site, std::uint8_t index) const {
    const ZonesData& zd = mountain_->zones()->data();
    if (site >= zd.sites.size()) return {};
    std::size_t count = 1;
    for (const MountainPatch& p : mountain_->patches()) {
        if (p.site == site) count = p.count;
    }
    const std::string patch = mountain_->data().patch_name(index, count);
    return patch.empty() ? zd.sites[site].name : "el trozo " + patch + " " + of(zd.sites[site].name);
}

std::optional<std::uint8_t> TextGame::mountain_site(std::string_view word) const {
    if (mountain_ == nullptr) return std::nullopt;
    const ZonesData& zd = mountain_->zones()->data();
    std::optional<std::uint8_t> found;
    for (std::size_t s = 0; s < zd.sites.size(); ++s) {
        if (!site_named(zd.sites[s], word)) continue;
        if (found) return std::nullopt;  // QM12: two sites answer to it (mountain_site_doubt says which)
        found = static_cast<std::uint8_t>(s);
    }
    if (found) return found;
    // «monte» alone: the castro's own mountain (the nearest pasture without a neighbour).
    if (folded(word) == "monte") {
        for (std::size_t s = 0; s < zd.sites.size(); ++s) {
            bool patches = false;
            for (const MountainPatch& p : mountain_->patches()) patches = patches || (p.site == s && p.kind == kPatch);
            if (patches && zd.sites[s].shared_with == 0) return static_cast<std::uint8_t>(s);
        }
    }
    return std::nullopt;
}

// QM12: «¿Cuál: el robledal de la vaguada o el del valle?» when a word names
// more than one site (empty if it names one or none).
std::string TextGame::mountain_site_doubt(std::string_view word) const {
    if (mountain_ == nullptr) return {};
    const ZonesData& zd = mountain_->zones()->data();
    std::vector<std::string> names;
    for (std::size_t s = 0; s < zd.sites.size(); ++s) {
        if (site_named(zd.sites[s], word)) names.push_back(zd.sites[s].name);
    }
    if (names.size() < 2) return {};
    std::string text = "¿Cuál: " + names[0];
    for (std::size_t i = 1; i < names.size(); ++i) {
        // «el robledal del valle» after «el robledal de la vaguada»: «el del valle».
        std::string name = names[i];
        const std::size_t first = names[0].find(' ', 3);
        if (names[0].rfind("el ", 0) == 0 && first != std::string::npos && name.compare(0, first + 1, names[0], 0, first + 1) == 0) {
            name = "el " + name.substr(first + 1);
        }
        text += (i + 1 == names.size() ? " o " : ", ") + name;
    }
    return text + "?";
}

std::size_t TextGame::mountain_patch_count(std::uint8_t site) const {
    std::size_t count = 0;
    for (const MountainPatch& p : mountain_->patches()) count += p.site == site && p.kind == kPatch ? 1 : 0;
    return count;
}

// P1003: a patch by its number («3») or its name («solana», «de la solana»,
// «peñas»): 1-n; 0 if the words are not a patch of the site.
std::int64_t TextGame::mountain_patch_number(std::uint8_t site, std::span<const std::string_view> words) const {
    const std::size_t count = mountain_patch_count(site);
    if (words.empty() || count == 0) return 0;
    if (words.size() == 1) {
        if (const std::optional<std::int64_t> n = number(words[0])) return *n >= 1 && static_cast<std::size_t>(*n) <= count ? *n : 0;
    }
    std::string typed;
    for (const std::string_view w : words) typed += (typed.empty() ? "" : "_") + folded(w);
    const auto bare = [](std::string name) {
        for (const char* prefix : {"de_la_", "de_las_", "de_los_", "del_", "de_"}) {
            if (name.rfind(prefix, 0) == 0) return name.substr(std::string_view(prefix).size());
        }
        return name;
    };
    for (std::size_t i = 0; i < count; ++i) {
        const std::string name = folded(mountain_->data().patch_name(i, count));
        if (!name.empty() && (typed == name || typed == bare(name) || bare(typed) == bare(name))) return static_cast<std::int64_t>(i) + 1;
    }
    return 0;
}

// «El collado tiene 6 trozos: 1 de abajo, 2 de la fuente, …» (P1003).
std::string TextGame::mountain_patch_list(std::uint8_t site) const {
    const std::size_t count = mountain_patch_count(site);
    std::string text = capital(mountain_->zones()->data().sites[site].name) + " tiene " + std::to_string(count) +
                       (count == 1 ? " trozo" : " trozos") + ":";
    for (std::size_t i = 0; i < count; ++i) {
        const std::string name = mountain_->data().patch_name(i, count);
        text += (i == 0 ? " " : ", ") + std::to_string(i + 1) + (name.empty() ? std::string() : " " + name);
    }
    return text + ".";
}

std::string TextGame::mountain_zone_word(const Zone& z) const {
    if (mountain_ == nullptr || !mountain_->enabled_for(castro_)) return {};
    const std::int64_t today = world_.days_elapsed();
    std::string word;
    if (z.kind == zone_code::kField && z.owner != kNobody) {
        if (const std::optional<std::size_t> i = mountain_->field_of(z.owner)) {
            const MountainField& f = mountain_->fields()[*i];
            word = f.need > Fixed::zero() ? "hay que rozarlo antes de arar" : field_word(mountain_->field_stage(world_, f));
        }
    } else if (z.kind == zone_code::kPasture) {
        std::uint8_t worst = kWorked;
        for (const MountainPatch& p : mountain_->patches()) {
            if (p.site == z.site && p.kind == kPatch) worst = std::max(worst, mountain_->patch_stage(world_, p));
        }
        word = pasture_word(worst);
    }
    if (z.site < mountain_->paths().size()) {
        const std::uint8_t state = mountain_->path_state(mountain_->paths()[z.site], today);
        if (state != kOpen) word += std::string(word.empty() ? "" : " · ") + "senda " + path_word(state);
    }
    return word;
}

std::string TextGame::pasture_line() const {
    if (mountain_ == nullptr || !mountain_->enabled_for(castro_)) return {};
    const Fixed f = mountain_->pasture_factor(castro_);
    if (f >= Fixed::lit(0.95)) return "Pasto: buen pasto.";
    if (f >= Fixed::lit(0.7)) return "Pasto: el tojo le quita pasto.";
    return "Pasto: el pasto está cerrado: dan menos leche.";
}

std::string TextGame::mountain_field_line(const MountainField& f) const {
    std::string line = capital(zones_->data().sites[f.site].name) + " (" + std::to_string(f.index + 1) + "): " +
                       (f.owner != kNobody ? "de " + mountain_house(f.owner) : std::string("libre")) + " · ";
    if (f.need <= Fixed::zero()) return line + field_word(mountain_->field_stage(world_, f));
    const Fixed left = f.need - f.done;
    const std::int64_t days = left.floor_int() + (left > Fixed::from_int(static_cast<std::int32_t>(left.floor_int())) ? 1 : 0);
    return line + "hay que rozarlo antes de arar: " + (f.done > Fixed::zero() ? "van rozando; " : "") + "quedan unas " + std::to_string(days) +
           (days == 1 ? " jornada" : " jornadas");
}

// The word of a site's pasture, that of its most closed patch; empty without patches.
std::string TextGame::mountain_pasture_words(std::size_t s) const {
    std::uint8_t worst = kWorked;
    bool any = false;
    bool all_black = true;
    for (const MountainPatch& p : mountain_->patches()) {
        if (p.site != s || p.kind != kPatch) continue;
        any = true;
        worst = std::max(worst, mountain_->patch_stage(world_, p));
        // QM10: a patch burnt fewer than pasto_desde_dia days ago is black: that word rules.
        all_black = all_black && p.burns[0] != MountainPatch::kNeverBurnt &&
                    world_.days_elapsed() - p.burns[0] < mountain_->data().params.pasture_from_day;
    }
    if (!any) return {};
    std::string words = all_black ? "recién quemado" : pasture_word(worst);
    const MountainSite& site = mountain_->sites()[s];
    if (site.brake == kBrakeStage1) words += " · el ganado lo tiene bajo (las cabras comen hasta el tojo)";
    if (site.brake == kBrakeStage2) words += " · el ganado lo frena";
    return words;
}

void TextGame::show_mountain(std::ostream& out) const {
    if (mountain_ == nullptr || !mountain_->enabled_for(castro_)) {
        out << "En esta partida no se lleva la cuenta del monte.\n";
        return;
    }
    const ZonesData& zd = mountain_->zones()->data();
    const MountainData& md = mountain_->data();
    const std::int64_t today = world_.days_elapsed();
    const bool tests = options_.details;
    out << "EL MONTE · " << settlement_name(castro_) << " (lo que no se trabaja se cierra; lo que se usa se mantiene)\n";
    out << "Cada monte se quema por trozos: un trozo es lo que una cuadrilla quema en un día.\n";  // P1003 (Iria)
    // QM10: a patch burnt fewer than pasto_desde_dia days ago is black: that word rules.
    const auto black = [&](const MountainPatch& p) {
        return p.burns[0] != MountainPatch::kNeverBurnt && today - p.burns[0] < md.params.pasture_from_day;
    };
    // Pastures and the mountain: each site with the word of its most closed patch.
    for (std::size_t s = 0; s < zd.sites.size(); ++s) {
        std::size_t count = 0;
        for (const MountainPatch& p : mountain_->patches()) count += p.site == s && p.kind == kPatch ? 1U : 0U;
        if (count == 0) continue;
        const MountainSite& site = mountain_->sites()[s];
        out << "  " << capital(zd.sites[s].name) << ": " << mountain_pasture_words(s) << "\n";
        if (count == 1 && !tests) {
            for (const MountainPatch& p : mountain_->patches()) {
                if (p.site != s || p.kind != kPatch || p.burns[0] == MountainPatch::kNeverBurnt) continue;
                if (black(p)) out << "     aún negro\n";
                else if (mountain_->patch_pasture(world_, p, today) > md.params.pasture[mountain_->patch_stage(world_, p)])
                    out << "     rebrota tierno tras la quema\n";
            }
            continue;
        }
        for (const MountainPatch& p : mountain_->patches()) {
            if (p.site != s || p.kind != kPatch) continue;
            const std::string name = md.patch_name(p.index, p.count);
            // P1003: the number first («3 · de la solana»).
            out << "     " << (name.empty() ? std::string("todo") : std::to_string(p.index + 1) + " · " + name) << ": "
                << (black(p) ? "recién quemado, aún negro" : pasture_word(mountain_->patch_stage(world_, p)));
            if (p.burns[0] != MountainPatch::kNeverBurnt && !black(p)) {
                const Fixed tender = mountain_->patch_pasture(world_, p, today);
                if (tender > md.params.pasture[mountain_->patch_stage(world_, p)]) {
                    out << " · rebrota tierno tras la quema";
                }
            }
            if (p.soil > 0) out << " · la tierra se ha quedado pobre";
            if (tests) {
                out << " [" << p.days << " días sin trabajo; etapa 3 a los "
                    << mountain_->scrub_days(world_, p.kind, p.site, p.index) << "; quemado hace "
                    << mountain_->since_burn(p, today) << " días; suelo perdido " << static_cast<int>(p.soil) << "]";
            }
            out << "\n";
        }
        if (tests) {
            char line[160];
            std::snprintf(line, sizeof line, "     [carga %.2f cabezas/ha, cabras %.2f; pastoreo del mes pasado %d medias jornadas]\n",
                          site.load.to_double(), site.goats.to_double(), static_cast<int>(site.herd_last));
            out << line;
        }
    }
    // QM12: the woods, one line each.
    for (std::size_t s = 0; s < zd.sites.size(); ++s) {
        bool wood = false;
        for (const MountainPatch& p : mountain_->patches()) wood = wood || (p.site == s && p.kind == kWood);
        if (wood) out << "  " << capital(zd.sites[s].name) << ": bosque; da leña\n";
    }
    // The fields.
    out << "Campos:\n";
    for (std::size_t i = 0; i < mountain_->fields().size(); ++i) {
        const MountainField& f = mountain_->fields()[i];
        out << "  " << mountain_field_line(f);
        if (tests) {
            out << " [" << f.days << " días sin trabajo; etapa 3 a los " << mountain_->scrub_days(world_, kField, f.site, f.index) << "]";
        }
        out << "\n";
    }
    // The paths that are not open.
    std::string paths;
    for (const MountainPath& p : mountain_->paths()) {
        const std::uint8_t state = mountain_->path_state(p, today);
        if (state == kOpen && !tests) continue;
        paths += "  La senda " + of(zd.sites[p.site].name) + ": " + path_word(state);
        if (tests) paths += " [pisada hace " + std::to_string(today - p.last_walked) + " días; " +
                            std::to_string(p.this_month) + " este mes, " + std::to_string(p.last_month) + " el pasado]";
        paths += "\n";
    }
    out << (paths.empty() ? std::string("Sendas: todas abiertas.\n") : "Sendas:\n" + paths);
    // The burns (M1b): what waits for its day and what will not burn this year.
    std::string burns;
    const auto burn_line = [&](const MountainBurn& b, bool tomorrow) {
        std::string where;
        if (b.kind == kField) {
            where = "el campo de " + (b.house != kNobody ? mountain_house(b.house) : std::string("una casa"));
        } else {
            where = b.index == kMostClosed ? zd.sites[b.site].name + ", el trozo más cerrado" : mountain_patch_place(b.site, b.index);
        }
        const char* who = b.origin == kOriginOrder      ? "lo mandaste tú"
                          : b.origin == kOriginAssembly ? "lo decidió la asamblea"
                          : b.origin == kOriginCustom   ? "es la costumbre"
                          : b.origin == kOriginNeighbour ? "les toca a los de Alto do Castro"
                                                         : "lo quiere la casa";
        // QM14: what you asked for, and when it goes.
        const char* when = tomorrow ? (b.when == kTomorrow ? "mañana, haga el día que haga" : "el primer día bueno: mañana")
                           : b.when == kTomorrow ? "en cuanto se pueda, haga el día que haga"
                                                 : "el primer día bueno";
        burns += "  " + capital(where) + ": " + when + " (" + who + ")\n";
        if (b.origin != kOriginNeighbour) burns += mountain_links_line(b);
    };
    if (const std::optional<MountainBurn> next = mountain_->scheduled(today + 1)) burn_line(*next, true);
    for (const MountainBurn& b : mountain_->pending()) burn_line(b, false);
    // QM11: its own title, with what will not burn this year.
    for (std::size_t s = 0; s < zd.sites.size(); ++s) {
        if (mountain_->blocked(static_cast<std::uint8_t>(s), mountain_->window_year(world_, today))) {
            burns += "  " + capital(zd.sites[s].name) + ": este año no se quema.\n";
        }
    }
    if (!burns.empty()) out << "Quemas (en febrero y marzo):\n" << burns;
    if (tests) {
        char line[120];
        std::snprintf(line, sizeof line, "[pasto del castro %.2f; rozado desde que se cuenta: %.1f jornadas]\n",
                      mountain_->pasture_factor(castro_).to_double(), mountain_->cleared_total().to_double());
        out << line;
    }
}

std::string TextGame::mountain_event_line(const Event& e) const {
    if (mountain_ == nullptr) return {};
    const ZonesData& zd = mountain_->zones()->data();
    const std::uint8_t kind = mountain_value::kind_of(e.value);
    const std::uint8_t site = mountain_value::site_of(e.value);
    const std::uint8_t index = mountain_value::index_of(e.value);
    const std::uint8_t stage = mountain_value::stage_of(e.value);
    if (site >= zd.sites.size()) return {};
    const std::string& name = zd.sites[site].name;
    if (e.kind == event_kind::kBurn) {
        // Iria §10.11.6; the field's lines are new (→ Iria).
        const std::uint8_t result = stage;
        const bool field = kind == kField;
        const std::string house = e.subject != kNobody ? mountain_house(e.subject) : std::string("una casa");
        const std::string place = field ? "el campo de " + house : mountain_patch_place(site, index);
        switch (result) {
            case kBurnt:
                if (field) return capital(house) + " quemó el matorral de su campo: lo que queda se roza pronto.";
                return "Se quemó " + place + ". El humo se vio desde todo el valle.";
            case kNoCatch: return "Fueron a quemar " + place + ", pero el monte estaba mojado y no prendió.";
            case kWindowOver: return "Se acabó el tiempo de quemar sin un día bueno: " + place + " se queda como está.";
            case kNoCrew: return "No hubo gente bastante para quemar " + place + "; se deja para otro día.";
            default: return {};
        }
    }
    if (e.kind == event_kind::kFireEscape) {
        // Iria §10.11.6; the wood's line is new (→ Iria).
        switch (kind) {
            case kPatch: return "El fuego se pasó " + to(mountain_patch_place(site, index)) + ": ardió también.";
            case kWood: return "El fuego se metió en " + name + ": ardió parte de la leña y la caza se ha ido lejos.";
            case kField: {
                const std::string house = e.object != kNobody ? mountain_house(static_cast<PersonId>(e.object)) : std::string("una casa");
                if (mountain_value::fire_loss(e.value) > 0) return "El fuego saltó al campo de " + house + " y chamuscó parte de lo sembrado.";
                return "El fuego saltó al campo de " + house + ", que estaba sin sembrar.";
            }
            case kRoof: {
                const std::string house = e.object != kNobody ? mountain_house(static_cast<PersonId>(e.object)) : std::string("una casa");
                return "Una chispa prendió la cubierta de " + house + ". Salieron todos a tiempo, pero se quedan sin techo.";
            }
            case kNeighbour: {
                // P1006 (Iria): no claim promised without the conflicts; with them, who answers.
                const bool land = ((zd.sites[site].kinds >> zone_code::kField) & 1U) != 0;
                const std::string where = "Desde " + name + ", el fuego pasó " + (land ? "a las tierras de " : "al monte de ") +
                                          mountain_people(static_cast<std::uint8_t>(e.object));
                if (conflicts_ == nullptr || !conflicts_->enabled()) return where + "; allí no lo habrán tomado bien.";
                if (e.subject == kNobody) return where + ". Lo reclamarán.";
                const bool crew = mountain_value::fire_origin(e.value) != kOriginHouse && mountain_value::fire_origin(e.value) != kOriginAsked;
                // Iria §10.19: in Una vida, her own house answers.
                if (vida() && led_ != kNobody && agenda_ != nullptr &&
                    agenda_->household_of(e.subject) == agenda_->household_of(led_)) {
                    return where + ". Lo reclamarán, y responderá tu casa" +
                           (crew ? ", que llevaba más gente en la quema." : ", que quemaba vuestro campo.");
                }
                return where + ". Lo reclamarán, y responderá " + mountain_house(e.subject) +
                       (crew ? ", que llevaba más gente en la quema." : ", que quemaba su campo.");
            }
            default: return {};
        }
    }
    if (e.kind == event_kind::kNeighbourBurn) {
        const auto code = static_cast<std::size_t>(e.object);
        // Iria §10.19: in the voice of the game, Alto do Castro by its name.
        const std::string who = code < kNeighbourIds.size() && fire_people(static_cast<std::uint8_t>(code)) != "los de fuera"
                                    ? capital(fire_people(static_cast<std::uint8_t>(code)))
                                    : std::string("Los vecinos");
        return who + " queman en " + name + "; se ve el humo desde aquí.";
    }
    if (e.kind == event_kind::kBurnWarning) return {};  // the eve's line, at the top of the parte
    if (e.kind == event_kind::kSoilLoss) {
        return "Tanto fuego en " + name + ": la tierra se ha quedado pobre y ya solo medra el brezo.";
    }
    if (e.kind == event_kind::kCleared) {
        if (kind == kField && e.subject != kNobody) return capital(mountain_house(e.subject)) + " acabó de rozar su campo: ya se puede arar.";
        if (kind == kPath) return "Ya está abierta la senda " + of(name) + ".";
        return {};
    }
    if (kind == kPath) {
        if (stage == kCovered) return "La senda " + of(name) + " está tapada de hierba.";
        if (stage == kClosed) return "La senda " + of(name) + " se ha cerrado; se pasa mal.";
        return {};
    }
    if (kind == kField) {
        const bool owned = e.subject != kNobody;
        if (stage == kGorse) {
            return owned ? "El campo que dejó " + mountain_house(e.subject) + " se llena de tojo nuevo."
                         : "El campo libre " + of(name) + " se llena de tojo nuevo.";
        }
        if (stage == kScrub) {
            return owned ? "El campo de " + mountain_house(e.subject) + " ya es matorral cerrado: hay que rozarlo antes de arar."
                         : "El campo libre " + of(name) + " ya es matorral cerrado: hay que rozarlo antes de arar.";
        }
        return {};
    }
    if (kind == kPatch) {
        std::size_t count = 1;
        for (const MountainPatch& p : mountain_->patches()) {
            if (p.site == site) count = p.count;
        }
        const std::string patch = mountain_->data().patch_name(index, count);
        const std::string where = patch.empty() ? capital(name) : "En " + name + ", el trozo " + patch;
        if (stage == kGorse) return where + " se llena de tojo nuevo: el ganado encuentra menos pasto.";
        if (stage == kScrub) return where + " ya es matorral cerrado: el ganado apenas encuentra pasto.";
    }
    return {};
}

// A node of the fire in words (M1c).
std::string TextGame::mountain_fire_node(std::uint8_t kind, std::uint8_t site, std::uint8_t index) const {
    const ZonesData& zd = mountain_->zones()->data();
    if (site >= zd.sites.size()) return {};
    switch (kind) {
        case kPatch:
        case kWood: return mountain_patch_place(site, index);
        case kField:
            for (const MountainField& f : mountain_->fields()) {
                if (f.site == site && f.index == index && f.owner != kNobody) return "el campo de " + mountain_house(f.owner);
            }
            return "un campo " + of(zd.sites[site].name);
        case kRoof: return "las cubiertas de las casas";
        case kNeighbour: return std::string(((zd.sites[site].kinds >> zone_code::kField) & 1U) != 0 ? "las tierras de " : "el monte de ") +
                                mountain_people(index);
        default: return {};
    }
}

// «Linda con: el campo de la casa de Burnus, el collado» of a burn waiting
// (the tarjeta of §3.6); with --pruebas, the chance of each link without wind
// nor drought and a crew of gente_buena, and the factors.
std::string TextGame::mountain_links_line(const MountainBurn& b) const {
    std::size_t node = 0;
    std::uint8_t kind = b.kind;
    if (b.kind == kField) {
        if (b.index >= mountain_->fields().size()) return {};
        node = b.index;
    } else {
        bool found = false;
        std::int32_t most = -1;
        const std::span<const MountainPatch> patches = mountain_->patches();
        for (std::size_t i = 0; i < patches.size(); ++i) {
            if (patches[i].site != b.site || patches[i].kind != kPatch) continue;
            if (b.index == kMostClosed ? patches[i].days > most : patches[i].index == b.index) {
                node = i;
                most = patches[i].days;
                found = true;
            }
        }
        if (!found) return {};
    }
    const MountainParams& p = mountain_->data().params;
    std::vector<MountainSystem::FireLink> links;
    mountain_->fire_links(world_, kind, node, false, false, p.crew_good, false, links);
    if (links.empty()) return {};
    std::string line = "    Linda con: ";
    for (std::size_t k = 0; k < links.size(); ++k) {
        const MountainSystem::FireLink& l = links[k];
        line += (k == 0 ? "" : ", ") + mountain_fire_node(l.kind, l.site, l.index);
        if (options_.details) {
            char chance[48];
            std::snprintf(chance, sizeof chance, " [%.1f %%%s]", 100.0 * l.chance.to_double(), l.own ? ", sin faja" : "");
            line += chance;
        }
    }
    line += ".";
    if (options_.details) {
        char factors[200];
        std::snprintf(factors, sizeof factors,
                      " [con %d en la quema; con viento x%.1f, con sequía x%.1f, con menos de %d en vez de esos x%.1f; segunda vuelta x%.1f]",
                      static_cast<int>(p.crew_good), p.escape_wind.to_double(), p.escape_drought.to_double(),
                      static_cast<int>(p.crew_few), (p.escape_few / p.escape_many).to_double(), p.escape_second.to_double());
        line += factors;
    }
    return line + "\n";
}

// A burn you ordered that escaped (event 48, kBurnEscaped; M1c, → Iria).
std::string TextGame::mountain_prestige_line(const Event& e) const {
    if (static_cast<SettlementId>(e.subject) != castro_) return {};
    const std::string house = e.object != kNobody ? mountain_house(static_cast<PersonId>(e.object)) : std::string();
    if (event_kind::prestige_amount(e.value) > 0) {
        return house.empty() ? "La quema que mandaste se salió de vuestro monte: pierdes prestigio."
                             : "La quema que mandaste se salió de vuestro monte: pierdes prestigio y " + house +
                                   " se fía menos de ti.";
    }
    return house.empty() ? std::string() : capital(house) + " también se fía menos de ti por la quema que mandaste.";
}

// P1011 (Iria): «En el collado, los trozos de abajo y de la fuente ya son
// matorral cerrado: el ganado apenas encuentra pasto.»
std::string TextGame::mountain_scrub_line(std::uint8_t site, std::span<const std::uint8_t> indices) const {
    if (mountain_ == nullptr || indices.empty()) return {};
    const ZonesData& zd = mountain_->zones()->data();
    if (site >= zd.sites.size()) return {};
    if (indices.size() == 1) {
        Event e;
        e.kind = event_kind::kMountainStage;
        e.value = mountain_value::pack(kPatch, site, indices.front(), kScrub);
        return mountain_event_line(e);
    }
    const std::size_t count = mountain_patch_count(site);
    std::string names;
    for (std::size_t k = 0; k < indices.size(); ++k) {
        names += (k == 0 ? "" : k + 1 == indices.size() ? " y " : ", ") + mountain_->data().patch_name(indices[k], count);
    }
    return "En " + zd.sites[site].name + ", los trozos " + names + " ya son matorral cerrado: el ganado apenas encuentra pasto.";
}

// QM9: an approved 114 with its site and patch, «hecho el 12 de marzo» once
// burnt; empty once its window is over (it expires).
std::string TextGame::mountain_norm_words(const AssemblyDecision& d) const {
    if (d.kind != order_kind::kBurnShared || mountain_ == nullptr || !mountain_->enabled_for(castro_)) return {};
    const std::int64_t today = world_.days_elapsed();
    const std::int32_t year = mountain_->window_year(world_, d.day);
    if (mountain_->window_year(world_, today) != year) return {};
    std::int64_t site = d.approved[0];
    if (d.order != kNoOrder) {
        if (const Order* o = world_.orders().find(d.order)) site = o->params[0];
    }
    std::string words = mountain_decision_words(d);
    for (const Event& e : world_.events().between(d.day, today)) {
        if (e.kind == event_kind::kBurn && mountain_value::stage_of(e.value) == kBurnt && mountain_value::site_of(e.value) == site &&
            mountain_value::origin_of(e.value) == kOriginAssembly) {
            return words + "; hecho el " + format_date_es(date_from_days(world_.config().start_year, e.day));
        }
    }
    return words.empty() ? std::string(" ·") : words;
}

std::string TextGame::mountain_paths_line(std::uint8_t state, std::span<const std::uint8_t> sites) const {
    if (mountain_ == nullptr || sites.empty()) return {};
    const ZonesData& zd = mountain_->zones()->data();
    if (sites.size() == 1) {
        Event e;
        e.kind = state == kOpen ? event_kind::kCleared : event_kind::kMountainStage;
        e.value = mountain_value::pack(kPath, sites.front(), 0, state);
        return mountain_event_line(e);
    }
    // Every name with its article (Iria): «de la vega, del monte de arriba y del regato».
    std::string names;
    std::size_t n = 0;
    for (const std::uint8_t site : sites) {
        if (site >= zd.sites.size()) continue;
        names += (n == 0 ? "" : n + 1 == sites.size() ? " y " : ", ") + of(zd.sites[site].name);
        ++n;
    }
    if (n == 0) return {};
    if (state == kCovered) return "Se han tapado de hierba las sendas " + names + ".";
    if (state == kClosed) return "Se han cerrado las sendas " + names + "; se pasa mal.";
    if (state == kOpen) return "Vuelven a estar abiertas las sendas " + names + ".";
    return {};
}

}  // namespace galsim::text

namespace galsim::text {

// The eve of a burn (§10.8, only with one pending for tomorrow's window).
// P1004, P1008, P1009 (Iria): with wind, the burn that goes anyway names its
// site; the warnings of the eve (event 86) give the two ways out.
bool TextGame::mountain_eve_pending() const {
    if (mountain_ == nullptr || !mountain_->enabled_for(castro_) || vida()) return false;
    const std::int64_t today = world_.days_elapsed();
    const std::int32_t tomorrow = (world_.date().day_of_year + 1) % kDaysPerYear;
    if (!mountain_->in_window(tomorrow)) return false;
    const std::int32_t year = mountain_->window_year(world_, today + 1);
    bool waiting = mountain_->scheduled(today + 1).has_value();
    for (const MountainBurn& b : mountain_->pending()) {
        waiting = waiting || (b.year == year && b.origin != kOriginNeighbour);
    }
    return waiting;
}

std::string TextGame::mountain_eve_line() const {
    if (needs_ == nullptr || !mountain_eve_pending()) return {};
    const std::int64_t today = world_.days_elapsed();
    const ZonesData& zd = mountain_->zones()->data();
    const MountainParams& p = mountain_->data().params;
    const DayWeather& now = needs_->weather_today(world_);
    const auto place = [&](std::uint8_t site, std::uint8_t index) {
        return index == kMostClosed ? zd.sites[site].name : mountain_patch_place(site, index);
    };
    // The ways out of the warnings of today (a site we burn on our own).
    std::string outs;
    std::string late;
    for (const Event& e : world_.events().between(today, today)) {
        if (e.kind != event_kind::kBurnWarning) continue;
        const std::uint8_t site = mountain_value::site_of(e.value);
        if (site >= zd.sites.size()) continue;
        if (mountain_value::stage_of(e.value) == kWarnLate) {  // Iria §10.19: what happens if it does not burn
            late += (late.empty() ? "" : "\n") + std::string("Quedan siete días para quemar y ") +
                    place(site, mountain_value::index_of(e.value)) + " sigue sin quemarse: si no arde antes, " +
                    (zd.sites[site].shared_with != 0 ? "no se quemará hasta que os vuelva a tocar." : "se queda para el año que viene.");
        }
        if (zd.sites[site].shared_with != 0) continue;
        const std::string word = zd.sites[site].words.empty() ? zd.sites[site].id : zd.sites[site].words.front();
        outs += "\n  (Para quemar igual: «quemar " + word + " mañana»; para dejarlo este año: «no-quemar " + word + "».)";
    }
    std::string line;
    if (needs_->weather_tomorrow(world_).wind) {
        const std::optional<MountainBurn> next = mountain_->scheduled(today + 1);
        if (next && next->when == kTomorrow && next->kind == kPatch) {
            line = "Mañana viene viento, y vais a quemar " + place(next->site, next->index) + " igual.";
        } else {
            line = "Mañana viene viento: no es día de quemar.";
            // Iria §10.19: with one burn of a patch waiting, which one waits.
            std::vector<const MountainBurn*> waiting;
            const std::int32_t year = mountain_->window_year(world_, today + 1);
            for (const MountainBurn& b : mountain_->pending()) {
                if (b.year == year && b.origin != kOriginNeighbour) waiting.push_back(&b);
            }
            if (next) waiting.push_back(&*next);
            if (waiting.size() == 1 && waiting.front()->kind == kPatch) {
                line.pop_back();
                line += "; " + place(waiting.front()->site, waiting.front()->index) + " espera a un día sin viento.";
            }
        }
    } else if (now.dry_run >= p.drought_days || now.heat) {
        line = "Mañana, sin viento, pero el monte está muy seco.";
    } else if (now.dry_run >= p.dry_days_min) {
        line = "Mañana, sin viento; la tierra lleva días seca. Lo más probable es que sea buen día.";
    }
    if (!late.empty()) line += (line.empty() ? "" : "\n") + late;
    if (line.empty()) return {};
    return line + outs;
}

// P1026 (Iria §10.19): the words of a cut of the mountain. El común reads
// the world of today; Una vida (the fire, at night) the copy of the lived day.
std::string TextGame::mountain_cut_words(const TimeCut& c) const {
    if (mountain_ == nullptr) return "el monte";
    const ZonesData& zd = mountain_->zones()->data();
    const World& w = vida() && copy_ != nullptr ? *copy_ : world_;
    const std::int64_t today = w.days_elapsed();
    const auto place = [&](std::uint8_t site, std::uint8_t index) {
        return index == kMostClosed ? zd.sites[site].name : mountain_patch_place(site, index);
    };
    if (c.kind == cut_code::kBurnEve) {
        const auto value = static_cast<std::int64_t>(c.who);
        const std::uint8_t site = mountain_value::site_of(value);
        if (site >= zd.sites.size()) return "mañana viene viento";
        const std::string where = place(site, mountain_value::index_of(value));
        if (c.detail == kCutLate) {
            return "quedan siete días para quemar " + where +
                   (zd.sites[site].shared_with != 0 ? "; si no, hasta que os vuelva a tocar" : "; si no, se queda para el año que viene");
        }
        const std::optional<MountainBurn> next = mountain_->scheduled(today + 1);
        if (next && next->site == site && next->kind == kPatch && next->when == kTomorrow) {
            return "mañana viene viento, y vais a quemar " + where + " igual";
        }
        return "mañana viene viento: " + where + " espera a un día sin viento";
    }
    const std::span<const Person> all = w.people().all();
    const auto ours = [&](std::uint64_t id) { return id >= 1 && id <= all.size() && all[id - 1].home == castro_; };
    const auto mine = [&](std::uint64_t id) {
        return vida() && led_ != kNobody && agenda_ != nullptr && id >= 1 && id <= all.size() &&
               agenda_->household_of(static_cast<PersonId>(id)) == agenda_->household_of(led_);
    };
    std::vector<const Event*> fires;
    const Event* soil = nullptr;
    for (const Event& e : w.events().between(today, today)) {
        const std::uint8_t cut = MountainSystem::cut_of(e);
        if (cut == kCutSoil && soil == nullptr) soil = &e;
        if (cut != kCutEscape) continue;
        const std::uint8_t kind = mountain_value::kind_of(e.value);
        if (ours(e.subject) || (kind != kNeighbour && ours(e.object))) fires.push_back(&e);
    }
    if (c.detail == kCutSoil && soil != nullptr) {
        const std::uint8_t site = mountain_value::site_of(soil->value);
        if (site < zd.sites.size()) return "en " + place(site, mountain_value::index_of(soil->value)) + ", la tierra se ha quedado pobre de tanto fuego";
    }
    if (fires.size() != 1) return "el fuego de la quema se ha escapado";  // more than one place: the parte tells each
    const Event& e = *fires.front();
    const std::uint8_t site = mountain_value::site_of(e.value);
    switch (mountain_value::kind_of(e.value)) {
        case kField:
            return "el fuego de la quema ha saltado " +
                   (mine(e.object) ? std::string("a vuestro campo") : "al campo de " + mountain_house(static_cast<PersonId>(e.object)));
        case kRoof:
            return "el fuego de la quema ha prendido la cubierta " +
                   (mine(e.object) ? std::string("de vuestra casa") : "de " + mountain_house(static_cast<PersonId>(e.object)));
        case kNeighbour: {
            const bool land = site < zd.sites.size() && ((zd.sites[site].kinds >> zone_code::kField) & 1U) != 0;
            return std::string("el fuego de la quema ha pasado ") + (land ? "a las tierras de " : "al monte de ") +
                   mountain_people(static_cast<std::uint8_t>(e.object));
        }
        default: return "el fuego de la quema se ha escapado";
    }
}

// The custom's 114 in the menu of the winter assembly (P860).
std::string TextGame::mountain_assembly_lines(std::int64_t day) const {
    if (mountain_ == nullptr || !mountain_->enabled_for(castro_)) return {};
    const ZonesData& zd = mountain_->zones()->data();
    std::string lines;
    bool shared = false;
    for (std::size_t s = 0; s < zd.sites.size(); ++s) {
        if (zd.sites[s].shared_with == 0) continue;
        shared = true;
        const std::optional<std::uint8_t> patch = mountain_->custom_shared(world_, day, static_cast<std::uint8_t>(s));
        if (!patch) continue;
        lines += "      Este año os toca quemar " + mountain_patch_place(static_cast<std::uint8_t>(s), *patch) +
                 " con los del castro viejo: si nadie dice lo contrario, se quema el primer día bueno.\n";
    }
    if (!shared) return {};
    if (lines.empty() && !MountainSystem::ours(mountain_->window_year(world_, day))) {
        lines = "      Este año les toca quemar a los del castro viejo.\n";
    } else if (lines.empty()) {
        // QM17 (Iria): nor the custom of the common mountain will burn.
        bool custom = false;
        const std::span<const MountainPatch> patches = mountain_->patches();
        for (std::size_t i = 0; i < patches.size(); ++i) {
            custom = custom || (patches[i].site < zd.sites.size() && zd.sites[patches[i].site].shared_with == 0 &&
                                mountain_->custom_candidate(world_, i, day));
        }
        if (!custom) lines = "      Este año ningún monte pide fuego.\n";
    }
    return lines + "      (Para pararla o quemar otro trozo: «proponer quema_compartida b <sitio>» o «... a <sitio> <trozo>».)\n";
}

// What a 114 decided, in words: the custom's or the player's, which mountain.
std::string TextGame::mountain_decision_words(const AssemblyDecision& d) const {
    if (d.kind != order_kind::kBurnShared || mountain_ == nullptr) return {};
    std::int64_t site = d.approved[0];
    std::int64_t patch = d.approved[1];
    if (d.order != kNoOrder) {
        if (const Order* o = world_.orders().find(d.order)) {
            site = o->params[0];
            patch = o->params[1];
        }
    }
    if (site < 0 || site > 255) return {};
    const std::string where = patch > 0 ? mountain_patch_place(static_cast<std::uint8_t>(site), static_cast<std::uint8_t>(patch - 1))
                                        : mountain_->zones()->data().sites[static_cast<std::size_t>(site)].name;
    return " · " + where + (d.order == kNoOrder ? " (la lleva la costumbre: os toca este año)" : "");
}

void TextGame::mountain_command(const std::string& command, std::span<const std::string_view> words, std::ostream& out) {
    if (mountain_ == nullptr || !mountain_->enabled_for(castro_)) {
        out << "En esta partida no se lleva la cuenta del monte.\n";
        return;
    }
    const ZonesData& zd = mountain_->zones()->data();
    const std::int64_t today = world_.days_elapsed();
    const std::optional<std::uint8_t> site = words.empty() ? std::nullopt : mountain_site(words[0]);
    if (!site) {
        if (const std::string doubt = words.empty() ? std::string() : mountain_site_doubt(words[0]); !doubt.empty()) {
            out << doubt << "\n";  // QM12
            return;
        }
        out << "Di qué sitio: «" << command << " <sitio>»" << (command == "quemar" ? " [trozo] [mañana]" : "")
            << " (el monte, la braña, el collado...; mira «monte»).\n";
        return;
    }
    const ZoneSite& z = zd.sites[*site];
    OrderRequest r;
    r.target = castro_;
    if (command == "abrir-senda") {
        // QM18: only a covered or closed path is opened (a narrow one opens with the walking).
        if (mountain_->path_state(mountain_->paths()[*site], today) < kCovered) {
            out << "La senda " << of(z.name) << " está abierta: no hace falta abrirla.\n";
            return;
        }
        if (mountain_->paths()[*site].open_need > Fixed::zero()) {
            out << "La senda " << of(z.name) << " ya se está abriendo.\n";
            return;
        }
        r.kind = order_kind::kOpenPath;
        r.params = {*site, 0, 0, 0};
        send_build(r, out);
        return;
    }
    const std::size_t count = mountain_patch_count(*site);
    if (count == 0) {
        out << "En " << z.name << " no hay monte que quemar.\n";
        return;
    }
    if (z.shared_with != 0) {
        // P1828: the help said «quemar» burns any patch; a monte shared with a neighbour is burnt by
        // agreement, through the assembly (the proposal 114), and this says with whom and how.
        std::vector<std::string> with;
        for (std::uint8_t n = 0; n < neighbour_code::kCount; ++n) {
            if ((z.shared_with >> n) & 1U) {
                if (std::string w = give_out_speech(n, true); !w.empty()) with.push_back(std::move(w));
            }
        }
        std::string who;
        for (std::size_t i = 0; i < with.size(); ++i) who += (i == 0 ? "" : i + 1 == with.size() ? " y " : ", ") + with[i];
        out << capital(z.name) << (who.empty() ? std::string(" es de lo común con los vecinos") : " lo compartís con " + who)
            << ": su quema se acuerda en la asamblea, con «proponer quema_compartida a " << words[0]
            << " [trozo]». «quemar» es para el monte que es solo vuestro.\n";
        return;
    }
    std::int64_t patch = 0;
    std::int64_t when = command == "no-quemar" ? kNotThisYear : kFirstGoodDay;
    std::vector<std::string_view> patch_words(words.begin() + 1, words.end());
    if (!patch_words.empty() && folded(patch_words.back()) == "manana" && command == "quemar") {
        when = kTomorrow;
        patch_words.pop_back();
    }
    if (!patch_words.empty()) {
        patch = mountain_patch_number(*site, patch_words);
        if (patch == 0) {
            out << "No entiendo «";
            for (std::size_t i = 0; i < patch_words.size(); ++i) out << (i == 0 ? "" : " ") << patch_words[i];
            out << "». " << mountain_patch_list(*site) << (command == "quemar" ? " «Mañana» va al final." : "") << "\n";
            return;
        }
    }
    r.kind = order_kind::kBurn;
    r.params = {*site, patch, when, 0};
    if (when != kNotThisYear) {
        // P1000 (Iria): what is black has nothing to burn; the core checks the same.
        if (mountain_->burn_reason(world_, *site, patch) != order_reason::kNone) {
            if (patch > 0) {
                const std::string name = mountain_->data().patch_name(static_cast<std::size_t>(patch - 1), count);
                out << capital(z.name) << (name.empty() ? std::string() : ", el trozo " + name)
                    << ": se quemó hace nada; aún está negro y no queda qué quemar.\n";
            } else {
                out << capital(z.name) << ": se quemó hace nada; aún está negro y no queda qué quemar.\n";
            }
            return;
        }
        const bool wood = std::any_of(mountain_->zones()->zones().begin(), mountain_->zones()->zones().end(), [&](const Zone& zone) {
            return zone.open && zone.settlement == castro_ && zone.kind == zone_code::kWood && zone.site == *site;
        });
        if (wood) out << "Aquí cortáis la leña: se quema con el monte.\n";
        // P1002 (Iria): the third burn of a patch on a slope.
        if (const std::optional<std::size_t> i = mountain_->burn_target(world_, *site, patch); i && mountain_->soil_at_risk(*i, today + 1)) {
            out << "Es la tercera quema de este trozo en pocos años, y está en cuesta: la tierra se puede quedar pobre.\n";
        }
        // P1008 (Iria): out of the window «mañana» waits for February.
        const std::int32_t applies = (world_.date().day_of_year + 1) % kDaysPerYear;
        if (when == kTomorrow && !mountain_->in_window(applies)) {
            out << "Fuera de febrero y marzo no se quema: queda para el primer día bueno de febrero.\n";
        }
    }
    // P1001 (Iria): one burn waiting per site; the new one replaces it.
    bool waiting = false;
    if (const std::optional<MountainBurn> next = mountain_->scheduled(today + 1)) waiting = next->kind == kPatch && next->site == *site;
    for (const MountainBurn& b : mountain_->pending()) {
        waiting = waiting || (b.kind == kPatch && b.site == *site && b.origin != kOriginNeighbour &&
                              b.year == mountain_->window_year(world_, today + 1));
    }
    if (waiting) out << "Sustituye a la quema que estaba prevista en " << z.name << ".\n";
    // QM13: the order in words.
    send_build(r, out, when == kNotThisYear ? "No quemar este año " + z.name : std::string());
}

bool TextGame::mountain_ask(std::span<const std::string_view> words, std::ostream& out) {
    if (mountain_ == nullptr || words.size() != 2) return false;
    const std::string what = folded(words[1]);
    if (what != "quemar" && what != "rozar") return false;
    const std::vector<PersonId> who = find_people(words[0]);
    if (who.size() != 1) {
        out << (who.empty() ? "No encuentro a «" : "Hay varias personas llamadas «") << words[0]
            << "»; usa su número (lo ves en «gente»).\n";
        return true;
    }
    const std::optional<std::size_t> field = mountain_->field_of(who[0]);
    if (!field || mountain_->fields()[*field].need <= Fixed::zero()) {
        out << capital(mountain_house(who[0])) << " no tiene campo cerrado que abrir.\n";
        return true;
    }
    OrderRequest r;
    r.kind = order_kind::kAskHouseField;
    r.target = who[0];
    r.params = {what == "quemar" ? 0 : 1, 0, 0, 0};
    send_build(r, out);
    out << "Mañana te dirá si " << (what == "quemar" ? "lo quema en febrero o marzo" : "se pone a rozarlo ya") << " (en el parte).\n";
    return true;
}

void TextGame::mountain_test_hook(const std::string& command, std::span<const std::string_view> words, std::ostream& out) {
    if (mountain_ == nullptr || !mountain_->enabled_for(castro_)) {
        out << "En esta partida no se lleva la cuenta del monte.\n";
        return;
    }
    if (command == "fuego") {
        const std::optional<std::int64_t> factor = words.empty() ? std::nullopt : number(words[0]);
        if (!factor || *factor < 1 || *factor > 1000) {
            out << "(pruebas) «fuego <factor>», de 1 a 1000: multiplica la probabilidad de que el fuego salte.\n";
            return;
        }
        mountain_->set_fire_for_test(static_cast<std::int32_t>(*factor));
        out << "(pruebas) El fuego salta " << *factor << " veces más de lo normal (no se guarda ni se repite).\n";
        return;
    }
    const std::vector<PersonId> who = words.empty() ? std::vector<PersonId>{} : find_people(words[0]);
    if (who.size() != 1) {
        out << "(pruebas) «cerrar-campo <persona> [días sin trabajo]» (por defecto 1100: se le mete el tojo).\n";
        return;
    }
    const std::optional<std::int64_t> days = words.size() >= 2 ? number(words[1]) : std::optional<std::int64_t>(1100);
    const std::optional<std::size_t> field = mountain_->field_of(who[0]);
    if (!days || *days < 0 || *days > 4000 || !field) {
        out << "(pruebas) " << capital(mountain_house(who[0])) << " no tiene campo, o los días no valen (0 a 4000).\n";
        return;
    }
    mountain_->set_field_for_test(world_, *field, who[0], static_cast<std::int32_t>(*days));
    real_bytes_day_ = -1;  // the world changed outside the queue: the next copy is taken again
    out << "(pruebas) El campo de " << mountain_house(who[0]) << " lleva " << *days
        << " días sin trabajo: " << field_word(mountain_->field_stage(world_, mountain_->fields()[*field]))
        << " (cambia el mundo fuera de las órdenes: la partida no se repite desde ellas).\n";
}

}  // namespace galsim::text
