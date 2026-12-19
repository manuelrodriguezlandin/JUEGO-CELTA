// The mountain that comes back in the text prototype (M1a; monte.md §10.8,
// with Iria's sentences of §10.11.6; ADR 0075): «monte», one word more in each
// row of «zonas», the pasture in «ganado» and the parte's lines of events 82
// and 83. Words, never numbers (P569); --pruebas shows the counters.

#include <algorithm>
#include <cstdio>
#include <optional>
#include <ostream>
#include <string>

#include "galsim/calendar.hpp"
#include "galsim/event_kinds.hpp"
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
        if (count == 1 && !tests) continue;
        for (const MountainPatch& p : mountain_->patches()) {
            if (p.site != s || p.kind != kPatch) continue;
            const std::string name = md.patch_name(p.index, p.count);
            out << "     " << (name.empty() ? "todo" : "el trozo " + name) << ": " << pasture_word(mountain_->patch_stage(world_, p));
            if (tests) {
                out << " [" << p.days << " días sin trabajo; etapa 3 a los "
                    << mountain_->scrub_days(world_, p.kind, p.site, p.index) << "]";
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
