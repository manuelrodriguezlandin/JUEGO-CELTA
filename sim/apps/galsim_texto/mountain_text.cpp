// The mountain that comes back in the text prototype (M1a and M1b; monte.md
// §10.8, with Iria's sentences of §10.11.6; ADR 0075): «monte», one word more
// in each row of «zonas», the pasture in «ganado», the parte's lines of events
// 80 and 82-85, the eve of a burn, «quemar», «no-quemar», «abrir-senda» and
// «encargo <persona> quemar|rozar». Words, never numbers (P569); --pruebas
// shows the counters.

#include <algorithm>
#include <charconv>
#include <cstdio>
#include <optional>
#include <ostream>
#include <string>

#include "galsim/assembly.hpp"
#include "galsim/calendar.hpp"
#include "galsim/conflict_data.hpp"
#include "galsim/event_kinds.hpp"
#include "galsim/needs.hpp"
#include "galsim/mountain.hpp"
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

const char* field_word(std::uint8_t stage) {
    switch (stage) {
        case kWorked: return "bien cuidado";
        case kBramble: return "se le mete la zarza";
        case kGorse: return "se cierra de tojo";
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

std::string TextGame::mountain_house(PersonId owner) const { return "la casa de " + plain_name(owner); }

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
    const std::string w = folded(word);
    for (std::size_t s = 0; s < zd.sites.size(); ++s) {
        bool named = folded(zd.sites[s].id) == w;
        for (const std::string& x : zd.sites[s].words) named = named || folded(x) == w;
        if (named) return static_cast<std::uint8_t>(s);
    }
    // «monte» alone: the castro's own mountain (the nearest pasture without a neighbour).
    if (w == "monte") {
        for (std::size_t s = 0; s < zd.sites.size(); ++s) {
            bool patches = false;
            for (const MountainPatch& p : mountain_->patches()) patches = patches || (p.site == s && p.kind == kPatch);
            if (patches && zd.sites[s].shared_with == 0) return static_cast<std::uint8_t>(s);
        }
    }
    return std::nullopt;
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
    // Pastures and the mountain: each site with the word of its most closed patch.
    for (std::size_t s = 0; s < zd.sites.size(); ++s) {
        std::uint8_t worst = kWorked;
        std::size_t count = 0;
        for (const MountainPatch& p : mountain_->patches()) {
            if (p.site != s || p.kind != kPatch) continue;
            worst = std::max(worst, mountain_->patch_stage(world_, p));
            ++count;
        }
        if (count == 0) continue;
        const MountainSite& site = mountain_->sites()[s];
        out << "  " << capital(zd.sites[s].name) << ": " << pasture_word(worst);
        if (site.brake == kBrakeStage1) out << " · el ganado lo tiene bajo (las cabras comen hasta el tojo)";
        if (site.brake == kBrakeStage2) out << " · el ganado lo frena";
        out << "\n";
        if (count == 1 && !tests) {
            for (const MountainPatch& p : mountain_->patches()) {
                if (p.site != s || p.kind != kPatch || p.burns[0] == MountainPatch::kNeverBurnt) continue;
                if (today - p.burns[0] < md.params.pasture_from_day) out << "     quemado: aún negro\n";
                else if (mountain_->patch_pasture(world_, p, today) > md.params.pasture[mountain_->patch_stage(world_, p)])
                    out << "     rebrota tierno tras la quema\n";
            }
            continue;
        }
        for (const MountainPatch& p : mountain_->patches()) {
            if (p.site != s || p.kind != kPatch) continue;
            const std::string name = md.patch_name(p.index, p.count);
            out << "     " << (name.empty() ? "todo" : "el trozo " + name) << ": " << pasture_word(mountain_->patch_stage(world_, p));
            if (p.burns[0] != MountainPatch::kNeverBurnt) {
                const std::int64_t since = today - p.burns[0];
                const Fixed tender = mountain_->patch_pasture(world_, p, today);
                if (since < md.params.pasture_from_day) {
                    out << " · quemado: aún negro";
                } else if (tender > md.params.pasture[mountain_->patch_stage(world_, p)]) {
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
    // The fields.
    out << "Campos:\n";
    for (std::size_t i = 0; i < mountain_->fields().size(); ++i) {
        const MountainField& f = mountain_->fields()[i];
        out << "  " << capital(zd.sites[f.site].name) << " (" << (f.index + 1) << "): ";
        out << (f.owner != kNobody ? "de " + mountain_house(f.owner) : std::string("libre")) << " · ";
        if (f.need > Fixed::zero()) {
            const Fixed left = f.need - f.done;
            const std::int64_t days = left.floor_int() + (left > Fixed::from_int(static_cast<std::int32_t>(left.floor_int())) ? 1 : 0);
            out << "hay que rozarlo antes de arar: " << (f.done > Fixed::zero() ? "van rozando; " : "") << "quedan unas "
                << days << (days == 1 ? " jornada" : " jornadas");
        } else {
            out << field_word(mountain_->field_stage(world_, f));
        }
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
                          : b.origin == kOriginNeighbour ? "les toca a los del castro viejo"
                                                         : "lo quiere la casa";
        const char* when = tomorrow ? "mañana" : b.when == kTomorrow ? "en cuanto se pueda, haga el día que haga" : "el primer día bueno";
        burns += "  " + capital(where) + ": " + when + " (" + who + ")\n";
    };
    if (const std::optional<MountainBurn> next = mountain_->scheduled(today + 1)) burn_line(*next, true);
    for (const MountainBurn& b : mountain_->pending()) burn_line(b, false);
    if (!burns.empty()) out << "Quemas previstas (en febrero y marzo):\n" << burns;
    for (std::size_t s = 0; s < zd.sites.size(); ++s) {
        if (mountain_->blocked(static_cast<std::uint8_t>(s), mountain_->window_year(world_, today))) {
            out << "  " << capital(zd.sites[s].name) << ": este año no se quema.\n";
        }
    }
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
    if (e.kind == event_kind::kNeighbourBurn) {
        const auto code = static_cast<std::size_t>(e.object);
        const std::string who = code < kNeighbourIds.size() && kNeighbourIds[code] == "alto_do_castro" ? "Los del castro viejo"
                                                                                                      : "Los vecinos";
        return who + " queman en " + name + "; se ve el humo desde aquí.";
    }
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
            return owned ? "El campo que dejó " + mountain_house(e.subject) + " se cierra de tojo."
                         : "El campo libre " + of(name) + " se cierra de tojo.";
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
        if (stage == kGorse) return where + " se cierra de tojo: el ganado encuentra menos pasto.";
        if (stage == kScrub) return where + " ya es matorral cerrado: el ganado apenas encuentra pasto.";
    }
    return {};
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
std::string TextGame::mountain_eve_line() const {
    if (mountain_ == nullptr || !mountain_->enabled_for(castro_) || needs_ == nullptr || vida()) return {};
    const std::int64_t today = world_.days_elapsed();
    const std::int32_t tomorrow = (world_.date().day_of_year + 1) % kDaysPerYear;
    if (!mountain_->in_window(tomorrow)) return {};
    const std::int32_t year = mountain_->window_year(world_, today + 1);
    bool waiting = mountain_->scheduled(today + 1).has_value();
    for (const MountainBurn& b : mountain_->pending()) {
        waiting = waiting || (b.year == year && b.origin != kOriginNeighbour);
    }
    if (!waiting) return {};
    const MountainParams& p = mountain_->data().params;
    const DayWeather& now = needs_->weather_today(world_);
    if (needs_->weather_tomorrow(world_).wind) return "Mañana viene viento: no es día de quemar.";
    if (now.dry_run >= p.drought_days || now.heat) return "Mañana, sin viento, pero el monte está muy seco.";
    if (now.dry_run >= p.dry_days_min) return "Mañana, sin viento; la tierra lleva días seca. Lo más probable: buen día.";
    return {};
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
    const std::optional<std::uint8_t> site = words.empty() ? std::nullopt : mountain_site(words[0]);
    if (!site) {
        out << "Di qué sitio: «" << command << " <sitio>»" << (command == "quemar" ? " [trozo] [mañana]" : "")
            << " (el monte, la braña, el collado...; mira «monte»).\n";
        return;
    }
    const ZoneSite& z = zd.sites[*site];
    OrderRequest r;
    r.target = castro_;
    if (command == "abrir-senda") {
        if (mountain_->path_state(mountain_->paths()[*site], world_.days_elapsed()) == kOpen) {
            out << "La senda " << of(z.name) << " ya está abierta.\n";
            return;
        }
        r.kind = order_kind::kOpenPath;
        r.params = {*site, 0, 0, 0};
        send_build(r, out);
        return;
    }
    std::int64_t count = 0;
    for (const MountainPatch& p : mountain_->patches()) count += p.site == *site && p.kind == kPatch ? 1 : 0;
    if (count == 0) {
        out << "En " << z.name << " no hay monte que quemar.\n";
        return;
    }
    if (z.shared_with != 0) {
        out << "Eso se lleva a la asamblea.\n";
        return;
    }
    std::int64_t patch = 0;
    std::int64_t when = command == "no-quemar" ? kNotThisYear : kFirstGoodDay;
    for (std::size_t i = 1; i < words.size(); ++i) {
        if (const std::optional<std::int64_t> n = number(words[i]); n && *n >= 1 && *n <= count) {
            patch = *n;
        } else if (folded(words[i]) == "manana" && command == "quemar") {
            when = kTomorrow;
        } else {
            out << "No entiendo «" << words[i] << "»: el trozo va con su número (1 a " << count << ") y «mañana» al final.\n";
            return;
        }
    }
    r.kind = order_kind::kBurn;
    r.params = {*site, patch, when, 0};
    if (when != kNotThisYear) {
        const bool wood = std::any_of(mountain_->zones()->zones().begin(), mountain_->zones()->zones().end(), [&](const Zone& zone) {
            return zone.open && zone.settlement == castro_ && zone.kind == zone_code::kWood && zone.site == *site;
        });
        if (wood) out << "Aquí cortáis la leña: se quema con el monte.\n";
    }
    send_build(r, out);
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

}  // namespace galsim::text
