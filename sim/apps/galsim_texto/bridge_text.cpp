// What the C bridge of block 3 reads of the text game (c_game.cpp; ADR 0045,
// P1034): the warnings of the day lived and the sheets of the gestor, built
// from the same functions the commands use, so that Unreal and galsim_texto
// say the same words.
#include <algorithm>
#include <ostream>
#include <string>
#include <vector>

#include "galsim/agenda.hpp"
#include "galsim/assembly.hpp"
#include "galsim/larder.hpp"
#include "galsim/life.hpp"
#include "galsim/mountain.hpp"
#include "text_game.hpp"

namespace galsim::text {

std::vector<TextGame::Warning> TextGame::warnings(bool mountain_only) const {
    std::vector<Warning> found;
    const bool mountain = mountain_ != nullptr && mountain_->enabled_for(castro_);
    if (life_ != nullptr && (!mountain_only || mountain)) {
        for (const TimeCut& c : life_->common_cuts(world_, castro_)) {
            if (mountain_only && c.kind != cut_code::kFireEscape && c.kind != cut_code::kBurnEve) continue;
            if (c.kind == cut_code::kDeath && violent_today(static_cast<PersonId>(c.who))) continue;  // P1448 says it
            found.push_back(Warning{c, false, cut_words(c)});
        }
    }
    // W15 (ADR 0063 §16.2.4): a theft stops the time at the end of its day; also a forced «dejar» (P1084);
    // what is known of a theft (P1441) and the fights not decided (P1448).
    for (Warning& w : war_warnings(true)) found.push_back(std::move(w));
    // P1480: a house opened its hut today (after the year 1): «seguir hasta aviso» stops once.
    if (!mountain_only) {
        for (Warning& w : site_warnings()) found.push_back(std::move(w));
        for (Warning& w : plea_warnings()) found.push_back(std::move(w));  // ADR 0104 (P1850)
    }
    return found;
}

bool TextGame::person_sheet(PersonId id, std::ostream& out) const {
    const std::span<const Person> all = world_.people().all();
    if (id < 1 || id > all.size() || all[id - 1].is_dead()) return false;
    out << people_person_line(id) << "\n";
    // P1285 (Iria, embarazo_yo 2): the sheet of another.
    if (id != led_ && expecting_shows(id)) out << "Espera una criatura; será hacia " << birth_season(id) << ".\n";
    show_agenda(std::to_string(id), out);
    show_skill_sheet(id, out);
    return true;
}

bool TextGame::house_sheet(PersonId house, std::ostream& out) const {
    if (agenda_ == nullptr || house == kNobody) return false;
    std::vector<PersonId> members;
    for (const PersonId id : world_.people().living()) {
        if (agenda_->household_of(id) == house) members.push_back(id);
    }
    if (members.empty()) return false;
    const SettlementId settlement = world_.people().all()[members.front() - 1].home;
    std::vector<AssemblyHouse> voting;
    if (assembly_ != nullptr) voting = assembly_->houses(world_, world_.days_elapsed());
    out << people_house_line(house, settlement, voting) << "\n";
    if (settlement == castro_) {
        if (const std::string line = hut_site_line(house); !line.empty()) out << line << "\n";  // P1615
    }
    for (const PersonId id : members) out << people_person_line(id) << "\n";
    if (settlement == castro_) (void)larder_sheet(house, out);
    return true;
}

bool TextGame::larder_sheet(PersonId house, std::ostream& out) const {
    if (larder_ == nullptr || house == kNobody || !larder_->enabled_for(castro_) || larder_->castro(castro_) == nullptr) return false;
    for (const LarderHouse& h : larder_->houses(castro_)) {
        if (h.house == house || std::find(h.members.begin(), h.members.end(), house) != h.members.end()) {
            larder_card(h, out);
            return true;
        }
    }
    return false;
}

CastroSetup TextGame::bridge_systems() const {
    // The text keeps const pointers; the view of galsim_game_world only reads.
    CastroSetup s;
    s.demography = const_cast<DemographySystem*>(demography_);
    s.naming = const_cast<NamingSystem*>(naming_);
    s.agenda = const_cast<AgendaSystem*>(agenda_);
    s.assembly = const_cast<AssemblySystem*>(assembly_);
    s.food = const_cast<FoodSystem*>(food_);
    s.skills = const_cast<SkillsSystem*>(skills_);
    s.construction = const_cast<ConstructionSystem*>(construction_);
    s.needs = const_cast<NeedsSystem*>(needs_);
    s.zones = const_cast<ZonesSystem*>(zones_);
    s.mountain = mountain_;
    s.prestige = const_cast<PrestigeSystem*>(prestige_);
    s.larder = larder_;
    s.conflicts = conflicts_;
    s.settlement = castro_;
    return s;
}

}  // namespace galsim::text
