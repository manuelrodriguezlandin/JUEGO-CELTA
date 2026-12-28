// The person mode of the text prototype (contract necesidades-y-persona §11-§15,
// §31, B1; ADR 0050): the player leads one person of Castrolandín slot by slot.
//
// The day is lived ahead in a copy (§11 c): the real world stays at the end of
// yesterday; every view loads it into a second world with the same systems,
// queues the decisions taken so far as orders of today (600-604) and lives the
// day, so what the player sees is exactly what will happen. Closing the day
// sends the same orders to the real world, which then lives the day. The
// agenda puts the led person's slots on top of everyone's plan (P385), so a
// decision never changes what was already lived (V4).

#include <algorithm>
#include <array>
#include <chrono>
#include <cstdio>
#include <optional>
#include <ostream>
#include <sstream>
#include <string>
#include <string_view>
#include <utility>

#include "galsim/agenda.hpp"
#include "galsim/assembly.hpp"
#include "galsim/calendar.hpp"
#include "galsim/demography.hpp"
#include "galsim/event_kinds.hpp"
#include "galsim/food.hpp"
#include "galsim/mountain.hpp"
#include "galsim/needs.hpp"
#include "galsim/neighbours.hpp"
#include "galsim/weddings.hpp"
#include "text_game.hpp"

namespace galsim::text {

// Lower case without accents, spaces and hyphens as '_': "Río y fuente" -> "rio_y_fuente".
std::string folded(std::string_view text) {
    std::string out;
    for (std::size_t i = 0; i < text.size(); ++i) {
        const auto c = static_cast<unsigned char>(text[i]);
        if (c == 0xC3 && i + 1 < text.size()) {
            const auto d = static_cast<unsigned char>(text[i + 1]);
            ++i;
            switch (d) {
                case 0xA1: case 0x81: out += 'a'; break;
                case 0xA9: case 0x89: out += 'e'; break;
                case 0xAD: case 0x8D: out += 'i'; break;
                case 0xB3: case 0x93: out += 'o'; break;
                case 0xBA: case 0x9A: case 0xBC: case 0x9C: out += 'u'; break;
                case 0xB1: case 0x91: out += 'n'; break;
                default: out += '_'; break;
            }
            continue;
        }
        if (c >= 'A' && c <= 'Z') out += static_cast<char>(c - 'A' + 'a');
        else if (c == '-' || c == ' ') out += '_';
        else out += static_cast<char>(c);
    }
    return out;
}

namespace {

std::string lower(std::string_view text) {
    std::string out(text);
    for (char& c : out) {
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
        if (c == '-') c = '_';
    }
    return out;
}

// Whether `word` is the id, the name or one of their words ("segar" in
// segar_trillar, "monte" in "Pasto y monte").
bool names_it(std::string_view word, std::string_view id, std::string_view name) {
    const std::string w = folded(word);
    if (w.empty()) return false;
    for (const std::string& whole : {folded(id), folded(name)}) {
        if (whole == w) return true;
        std::size_t from = 0;
        while (from <= whole.size()) {
            const std::size_t to = std::min(whole.find('_', from), whole.size());
            const std::string_view token = std::string_view(whole).substr(from, to - from);
            if (token == w && token != "y") return true;
            from = to + 1;
        }
    }
    return false;
}

// A line with its final stop, unless it ends in a quoted phrase, which has its own
// («Bien hiciste en venir.»; QA 1 of M2 Q11, QA 2 Q2-7) or already has one.
std::string with_stop(std::string text) {
    const auto ends = [&](std::string_view tail) {
        return text.size() >= tail.size() && text.compare(text.size() - tail.size(), tail.size(), tail) == 0;
    };
    return ends("»") || ends(".") || ends("?") || ends("!") ? text : text + ".";
}

// The first letter in lower case, for a name in the middle of a sentence ("Estás en casa").
std::string lower_first(std::string text) {
    if (!text.empty() && text[0] >= 'A' && text[0] <= 'Z') text[0] = static_cast<char>(text[0] - 'A' + 'a');
    return text;
}

std::optional<std::int64_t> number(std::string_view text) {
    if (text.empty() || text.size() > 9) return std::nullopt;
    std::int64_t value = 0;
    for (const char c : text) {
        if (c < '0' || c > '9') return std::nullopt;
        value = value * 10 + (c - '0');
    }
    return value;
}

constexpr const char* kSlotTitle[] = {"Mañana", "Tarde", "Velada", "Noche"};

// Reads, just before the needs of the copy's day, what the led person feels at
// the start of each slot (the needs still hold last night's state then).
class CopyWatch final : public SystemObserver {
public:
    CopyWatch(const World& world, const NeedsSystem* needs, std::size_t index, PersonId led, std::array<Fixed, 3>& levels,
              NeedsSystem::Exposure& exposure)
        : world_(world), needs_(needs), index_(index), led_(led), levels_(levels), exposure_(exposure) {}
    void before(std::size_t index) override {
        if (index != index_ || needs_ == nullptr || needs_->person(led_) == nullptr) return;
        for (std::size_t s = 0; s < agenda_code::kSlots; ++s) levels_[s] = needs_->level_at(world_, led_, s);
        exposure_ = needs_->exposure(world_, led_);
    }
    void after(std::size_t /*index*/) override {}

private:
    const World& world_;
    const NeedsSystem* needs_;
    std::size_t index_;
    PersonId led_;
    std::array<Fixed, 3>& levels_;
    NeedsSystem::Exposure& exposure_;
};

}  // namespace

std::string TextGame::rest_words(Fixed level, bool female) const {
    switch (needs_->rest_word(level)) {
        case needs_code::kWordExhausted: return female ? "agotada: rindes la mitad y te equivocas" : "agotado: rindes la mitad y te equivocas";
        case needs_code::kWordVeryTired: return female ? "muy cansada: rindes menos" : "muy cansado: rindes menos";
        case needs_code::kWordTired: return female ? "cansada" : "cansado";
        case needs_code::kWordBitTired: return female ? "algo cansada" : "algo cansado";
        default: return female ? "descansada" : "descansado";
    }
}

PersonId TextGame::house_head(PersonId member) const {
    const PersonId house = agenda_ != nullptr ? agenda_->household_of(member) : kNobody;
    if (house == kNobody || assembly_ == nullptr) return house;
    std::vector<PersonId> members;
    for (const PersonId id : world_.people().living()) {
        if (agenda_->household_of(id) == house) members.push_back(id);
    }
    const PersonId head = assembly_->head_of(world_, members, world_.days_elapsed());
    return head != kNobody ? head : house;
}

// The share of its need the house of `member` ate on the last day it lived: the
// most any of its members ate (someone always eats both meals), 100 if not rationing.
// When a house rations itself to reach the harvest (racion_propia, ADR 0031), this is
// why the led person «ha comido poco» with food still for months (QA 3 of Uxía, 4).
std::int32_t TextGame::house_ration_pct(const FoodSystem* food, const AgendaSystem* agenda, const World& world,
                                        PersonId member) const {
    if (food == nullptr || agenda == nullptr || member == kNobody) return 100;
    const PersonId house = agenda->household_of(member);
    std::int32_t best = 0;
    for (const PersonId id : world.people().living()) {
        if (id == member || (house != kNobody && agenda->household_of(id) == house)) best = std::max<std::int32_t>(best, food->ate_pct(id));
    }
    return best;
}

std::string TextGame::hunger_words(bool female) const {
    if (food_ == nullptr || led_ == kNobody) return {};
    const std::int32_t days = food_->hunger_of(led_);
    const std::int32_t low = food_->data().params.hunger_low_days;
    const std::string n = std::to_string(days);
    if (days >= low) return "Llevas " + n + " días pasando hambre: ya rindes menos y el hambre te quita las fuerzas";
    if (days >= 5) return "Llevas " + n + " días pasando hambre y lo notas en el cuerpo";
    if (days >= 2) return "Pasas hambre: llevas " + n + " días comiendo menos de lo que necesitas";
    if (days == 1) return female ? "Tienes hambre: ayer te quedaste corta de comida" : "Tienes hambre: ayer te quedaste corto de comida";
    const NeedsSystem::PersonNeeds* need = needs_ != nullptr ? needs_->person(led_) : nullptr;
    if (need != nullptr && need->ate_pct == 0) return "Ayer no comiste";
    if (need != nullptr && need->ate_pct < 100) {
        const std::int32_t ration = house_ration_pct(food_, agenda_, world_, led_);
        // The ration is told once, in the night's parte (and in «casa» if asked; QA 4 of Uxía, 2).
        return ration < 100 && need->ate_pct >= ration ? std::string() : std::string("Ayer comiste poco");
    }
    return {};
}

std::string TextGame::activity_list() const {
    std::string text;
    for (const Activity& a : agenda_->data().activities) text += (text.empty() ? "" : ", ") + lower_first(a.name);
    return text;
}

std::string TextGame::place_list() const {
    std::string text;
    for (const AgendaPlace& p : agenda_->data().places) text += (text.empty() ? "" : ", ") + lower_first(p.name);
    return text;
}

// P1099 (Iria §20.11.10): the morning of a party that goes out in the
// afternoon is «Juntar gente» (the core's activity is still perseguir).
std::string TextGame::slot_activity_name(PersonId id, std::size_t slot, std::uint8_t activity) const {
    const AgendaData& data = agenda_->data();
    if (activity >= data.activities.size()) return "nada";
    if (slot == agenda_code::kMorning && activity == chase_activity() && conflicts_ != nullptr) {
        for (const Chase& raw : conflicts_->chases()) {
            const Chase c = decided_chase(raw);  // P1100: what she said at dawn
            if (c.theft_day == world_.days_elapsed() && c.delay >= 2 &&
                std::find(c.members.begin(), c.members.end(), id) != c.members.end()) {
                return "Juntar gente";
            }
        }
    }
    // QA 2 of the theft, point 14: the day she goes to ask (829), from the copy of the day lived.
    if (const std::string ask = asking_words(id); !ask.empty() && data.activities[activity].id == "explorar") return ask;
    return data.activities[activity].name;
}

// E17 (Iria, 20-12): «Juntar gente» is in the castro, though the core's
// perseguir is «fuera».
std::string TextGame::slot_place_words(PersonId id, std::size_t slot, const SlotPlan& plan) const {
    const std::string name = slot_activity_name(id, slot, plan.activity);
    if (name == "Juntar gente") return "en el castro";
    if (name.rfind("Preguntar donde viven", 0) == 0) return {};  // point 14: the words say where
    return place_words(plan.place);
}

bool TextGame::rebuild_copy() {
    const auto start = std::chrono::steady_clock::now();
    if (copy_ == nullptr) {
        copy_ = std::make_unique<World>(WorldConfig{});
        copy_systems_ = setup_castro(*copy_, 0, options_.data_dir);
        if (!copy_systems_) {
            copy_.reset();
            return false;
        }
        // P1163: the replies of the day lived read the light the player sees (the real world's larder).
        if (copy_systems_.life != nullptr) copy_systems_.life->set_larder(larder_);
        // Colocar is not state (P1487): the copy weighs the solars as the real world does.
        copy_systems_.construction->set_sites(options_.founding.sites);
    }
    // The cache is for a day and a queue: an order given after the last copy
    // (the 802 of the theft stop, QA 1 of the 4b in the text, Q1) must be in it.
    if (real_bytes_day_ != world_.days_elapsed() || real_bytes_orders_ != world_.orders().all().size()) {
        real_bytes_ = world_.save();
        real_bytes_day_ = world_.days_elapsed();
        real_bytes_orders_ = world_.orders().all().size();
    }
    if (!copy_->load(real_bytes_)) return false;
    for (const OrderRequest& r : decisions_) (void)copy_->submit_order(r);
    if (forced_wedding_.day == world_.days_elapsed() && copy_systems_.weddings != nullptr) {
        copy_systems_.weddings->force_wedding_for_test(forced_wedding_.person, forced_wedding_.neighbour, forced_wedding_.comes);
    }
    std::size_t needs_index = copy_->system_count();
    for (std::size_t i = 0; i < copy_->system_count(); ++i) {
        if (copy_->system_name(i) == "needs") needs_index = i;
    }
    copy_levels_.fill(Fixed::from_int(100));
    copy_exposure_ = NeedsSystem::Exposure{};
    copy_events_from_ = copy_->events().size();
    CopyWatch watch(*copy_, copy_systems_.needs, needs_index, led_, copy_levels_, copy_exposure_);
    copy_->set_observer(&watch);
    copy_->step_days(1);
    copy_->set_observer(nullptr);
    view_seconds_ = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
    return true;
}

std::uint64_t TextGame::lived_hash(std::size_t slots) {
    if (led_ == kNobody || copy_ == nullptr) return 0;
    std::uint64_t h = hash_mix(kHashSeed, slots);
    const AgendaSystem& agenda = *copy_systems_.agenda;
    for (const PersonId id : copy_->people().living()) {
        for (std::size_t s = 0; s < slots && s < agenda_code::kSlots; ++s) {
            const SlotPlan* plan = agenda.plan(id, s);
            h = hash_mix(h, id);
            h = hash_mix(h, plan == nullptr ? 0xFFFFFFU : (std::uint64_t{plan->activity} << 8) | plan->place);
        }
    }
    for (std::size_t s = 0; s < slots && s < agenda_code::kSlots; ++s) {
        h = hash_mix(h, static_cast<std::uint64_t>(copy_levels_[s].raw()));
    }
    return h;
}

std::string TextGame::slot_refusal_words(std::uint8_t why, std::uint8_t activity, std::uint8_t place) const {
    const AgendaData& data = agenda_->data();
    const std::string what = activity < data.activities.size() ? data.activities[activity].name : "eso";
    const std::string where = place < data.places.size() ? data.places[place].name : "ahí";
    switch (why) {
        case slot_check::kSlot: return what + " no se hace a esta hora del día.";
        case slot_check::kAge: return "Aún eres muy joven para " + what + ".";
        case slot_check::kSeason:
            return "En esta época no toca " + lower_first(what) + " " +
                   (place < data.places.size() ? place_words(place) : "en " + lower_first(where)) + ".";
        case slot_check::kPlace: {
            std::string places;
            if (activity < data.activities.size()) {
                std::vector<std::uint8_t> seen;
                for (const ActivityVariant& v : data.activities[activity].variants) {
                    if (std::find(seen.begin(), seen.end(), v.place) != seen.end() || v.place >= data.places.size()) continue;
                    seen.push_back(v.place);
                }
                for (std::size_t i = 0; i < seen.size(); ++i) {
                    places += (i == 0 ? "" : i + 1 == seen.size() ? " o en " : ", en ") + lower_first(data.places[seen[i]].name);
                }
            }
            return what + " no se hace en " + lower_first(where) + (places.empty() ? "." : ", sino en " + places + ".");
        }
        case slot_check::kNearHome: return "Con la barriga tan crecida o con la criatura, no te alejas de casa.";
        case slot_check::kStrength: return "En tu estado no vas a cargar con " + what + ".";
        default: return "Eso no se puede.";
    }
}

void TextGame::take_person(std::span<const std::string_view> words, std::ostream& out) {
    if (words.empty()) {
        out << "Di a quién: llevar <nombre o número> (alguien de Castrolandín de 12 años o más).\n";
        return;
    }
    if (needs_ == nullptr || agenda_ == nullptr || !needs_->enabled_for(castro_)) {
        out << "En esta partida no hay necesidades: no se puede llevar a nadie.\n";
        return;
    }
    std::vector<PersonId> found = find_people(words[0]);
    // The people of Castrolandín first: a name also used in the mother castro is not «varias» (QA of Uxía, 6).
    std::vector<PersonId> here;
    for (const PersonId id : found) {
        if (world_.people().all()[id - 1].home == castro_) here.push_back(id);
    }
    if (!here.empty()) found = here;
    if (found.size() != 1) {
        if (found.empty()) {
            out << "No encuentro a nadie con ese nombre o número.\n";
        } else {
            out << "Hay " << found.size() << " con ese nombre:";
            for (const PersonId id : found) out << " " << name_of(id);
            out << ". Usa su número.\n";
        }
        return;
    }
    const PersonId id = found.front();
    const Person& p = world_.people().all()[id - 1];
    if (p.is_dead() || p.home != castro_) {
        out << name_of(id) << (p.is_dead() ? " ya no vive." : " no vive en Castrolandín.")
            << " Solo puedes llevar a alguien vivo de Castrolandín de 12 años o más.\n";
        return;
    }
    if (People::age_years(p, world_.days_elapsed()) < 12) {
        out << name_of(id) << " aún no tiene 12 años: no se puede llevar.\n";
        return;
    }
    if (vida() && life_->led() != kNobody) {
        out << "En «Una vida» eres siempre la misma persona.\n";
        return;
    }
    led_ = id;
    slot_ = 0;
    visit_leaving_ = false;
    decisions_.clear();
    shown_expected_.clear();
    relay_.clear();  // P1191: chosen
    if (vida()) {
        // Who the player is, from the day lived (order 606, ADR 0053).
        OrderRequest lead;
        lead.day = world_.days_elapsed() + 1;
        lead.kind = order_kind::kPersonLead;
        lead.target = id;
        decisions_.push_back(lead);
    }
    if (!rebuild_copy()) {
        out << "No puedo preparar el día (no se pueden leer los datos del juego).\n";
        led_ = kNobody;
        return;
    }
    if (vida()) {
        out << "Eres " << name_of(id) << ". Vives tu día franja a franja; «seguir» deja correr el tiempo hasta que pase algo"
            << " (escribe «ayuda»).\n";
    } else {
        out << "Ahora llevas a " << name_of(id) << ". Vives el día de mañana franja a franja (escribe «ayuda»).\n";
    }
    show_slot(out);
}

void TextGame::release_person(std::ostream& out) {
    for (const OrderRequest& r : decisions_) {
        if (world_.submit_order(r) != kNoOrder) record_order(r);
    }
    (void)write_record(out);
    out << "Sueltas a " << name_of(led_) << ". Lo que decidiste para mañana queda dicho; el resto del día sigue la agenda.\n";
    led_ = kNobody;
    slot_ = 0;
    visit_leaving_ = false;
    decisions_.clear();
}

bool TextGame::decide(const OrderRequest& request, std::ostream& out) {
    const auto same = [&](const OrderRequest& r) {
        if (r.kind != request.kind) return false;
        if (r.kind == order_kind::kPersonNight) return true;
        if (r.kind == order_kind::kPersonTalk || r.kind == order_kind::kPersonLead) return false;
        // E3c: each round of the table counts (912, 913, 915 add up); 914 is one answer per house.
        if (order_kind::is_life_trade(r.kind)) return r.kind == order_kind::kLifeTradeAnswer && r.target == request.target;
        // 607: the answer to a chat (p0) and the one to the request for food (p2 = 1) are apart.
        if (r.kind == order_kind::kTalkAnswer && r.params[2] != request.params[2]) return false;
        return r.params[0] == request.params[0];
    };
    std::vector<OrderRequest> before = decisions_;
    // The small children of her house in the slot she changes, and who is
    // with each of them before the change (P505).
    struct Child {
        PersonId id = kNobody;
        PersonId minder = kNobody;
        std::uint8_t place = agenda_code::kHome;
    };
    std::vector<Child> children;
    const bool slot_order = request.kind == order_kind::kPersonSlot && copy_ != nullptr &&
                            copy_systems_.agenda != nullptr && request.params[0] >= 0 &&
                            request.params[0] < static_cast<std::int64_t>(agenda_code::kEvening);
    const auto slot = static_cast<std::size_t>(slot_order ? request.params[0] : 0);
    if (slot_order) {
        const AgendaSystem& agenda = *copy_systems_.agenda;
        const PersonId house = agenda.household_of(led_);
        for (const PersonId id : copy_->people().living()) {
            if (id == led_ || house == kNobody || agenda.household_of(id) != house) continue;
            if (People::age_years(copy_->people().all()[id - 1], copy_->days_elapsed()) >= agenda.data().params.work_age) continue;
            const SlotPlan* plan = agenda.plan(id, slot);
            children.push_back(Child{id, agenda.minder_of(id, slot), plan != nullptr ? plan->place : agenda_code::kHome});
        }
    }
    // Stage 4b (§16.2.4): she goes with the party; staying is for stage 6
    // (Antía's rule, for Roi: until then the core would count her in the party).
    if (slot_order && request.params[1] != static_cast<std::int64_t>(chase_activity()) && in_party(slot)) {
        out << "Sales con los que van tras el ganado: hoy no puedes quedarte para otra cosa.\n";
        return false;
    }
    std::erase_if(decisions_, same);
    decisions_.push_back(request);
    if (!rebuild_copy()) {
        decisions_ = before;
        out << "No puedo rehacer el día.\n";
        return false;
    }
    // The copy says whether the core took it (the same checks as for anyone, V9).
    for (const Order& o : copy_->orders().all()) {
        if (o.submitted_day != world_.days_elapsed() || o.kind != request.kind || o.status != OrderStatus::kRejected) continue;
        const std::uint32_t reason = o.reason;  // the copy is rebuilt below: o goes with it
        decisions_ = before;
        (void)rebuild_copy();
        std::string why = order_reason_text(reason);
        if (!why.empty() && why.back() == '.') why.pop_back();
        out << "No puede ser: " << why << ".\n";
        return false;
    }
    // A small child she was with goes with her, or stays with someone else;
    // if nobody would be with it, she cannot go (P505).
    std::string said;
    for (const Child& c : children) {
        const PersonId now = copy_systems_.agenda->minder_of(c.id, slot);
        if (now == kNobody && c.minder != kNobody) {
            decisions_ = before;
            (void)rebuild_copy();
            out << "No puede ser: " << plain_name(c.id) << " se quedaría " << (copy_->people().all()[c.id - 1].sex == Sex::Female ? "sola" : "solo")
                << ".\n";
            return false;
        }
        const SlotPlan* plan = copy_systems_.agenda->plan(c.id, slot);
        if (now == led_ && c.minder == led_ && plan != nullptr && plan->place != c.place) {
            said += "Te llevas a " + plain_name(c.id) + ". ";
        } else if (c.minder == led_ && now != led_) {
            said += "Dejas a " + plain_name(c.id) + " con " + kin_words(c.id, now) + plain_name(now) + ". ";
        }
    }
    if (!said.empty()) {
        said.pop_back();
        out << said << "\n";
    }
    return true;
}

// "su abuela ", "su hermana "... of `minder` for the child, or nothing (P505).
std::string TextGame::kin_words(PersonId child, PersonId minder) const {
    const std::span<const Person> all = copy_->people().all();
    const Person& c = all[child - 1];
    const Person& m = all[minder - 1];
    const bool female = m.sex == Sex::Female;
    if ((c.mother != kNobody && all[c.mother - 1].mother == minder) || (c.father != kNobody && all[c.father - 1].mother == minder) ||
        (c.mother != kNobody && all[c.mother - 1].father == minder) || (c.father != kNobody && all[c.father - 1].father == minder)) {
        return female ? "su abuela " : "su abuelo ";
    }
    if (c.mother == minder) return "su madre ";
    if (c.father == minder) return "su padre ";
    if (c.mother != kNobody && (m.mother == c.mother || (c.father != kNobody && m.father == c.father))) {
        return female ? "su hermana " : "su hermano ";
    }
    return {};
}

namespace {
constexpr std::size_t kViewUnset = static_cast<std::size_t>(-1);
}  // namespace

void TextGame::show_slot(std::ostream& final_out) {
    if (slot_ >= agenda_code::kSlots) {
        show_night(final_out);
        return;
    }
    if (copy_->people().all()[led_ - 1].is_dead()) {
        // E2 (Uxía's QA 2): she dies at dawn of the day lived; close it, as «dias» does (P439).
        // P1286: a death in childbirth is told as the birth it was (parto_triste 4).
        for (const std::string& line : own_birth_death_lines()) final_out << line << "\n";
        view_cut_ = false;
        close_day(final_out, false);
        return;
    }
    // Block 5 (ADR 0045): written here with the end of each part marked, then copied byte for byte.
    std::ostringstream out;
    ViewText view;
    view.day = copy_->days_elapsed();
    view.slot = slot_;
    view.ends.fill(kViewUnset);
    view.cut = std::exchange(view_cut_, false);
    view.why = view_why_;
    view.cut_words = view.cut ? std::move(view_cut_words_) : std::string();
    view_cut_words_.clear();
    write_slot(out, view);
    view.text = std::move(out).str();
    for (std::size_t p = 0; p < kViewParts; ++p) {
        if (view.ends[p] == kViewUnset) view.ends[p] = p + 1 == kViewParts ? view.text.size() : p == 0 ? 0 : view.ends[p - 1];
    }
    final_out << view.text;
    last_view_ = std::move(view);
    ++views_;
}

void TextGame::write_slot(std::ostream& out, ViewText& view) {
    const auto mark = [&](ViewPart part) { view.ends[static_cast<std::size_t>(part)] = static_cast<std::size_t>(out.tellp()); };
    const AgendaSystem& agenda = *copy_systems_.agenda;
    const AgendaData& data = agenda.data();
    const World& copy = *copy_;
    const Person& me = copy.people().all()[led_ - 1];
    const bool female = me.sex == Sex::Female;
    const PersonId house = agenda.household_of(led_);
    const PersonId head = house_head(led_);
    out << "— " << kSlotTitle[slot_] << " · " << format_date_es(copy.date()) << " · " << plain_name(led_) << " ("
        << People::age_years(me, copy.days_elapsed()) << " años)"
        << (head != kNobody && head != led_ ? ", de la casa de " + plain_name(head) : std::string()) << " —\n";
    mark(ViewPart::kHeader);
    const SlotPlan* mine = agenda.plan(led_, slot_);
    if (mine == nullptr) {
        out << "Hoy no tienes nada que hacer.\n";
        mark(ViewPart::kScene);
        return;
    }
    // P1541 (QA 4, point 9): at dawn, the stop of last night's theft she leads goes before the
    // plan: first what she decides, then «Haces: …».
    const bool stop_first = slot_ == agenda_code::kMorning && vida() && lead_stop().chase != nullptr;
    if (stop_first) {
        if (const std::string line = theft_dawn_line(); !line.empty()) out << line << "\n";
        view.lead_stop = true;
        show_lead_stop(out);
        out << "\n";
    }
    // P1166: the cut before leaving for a visit: where she goes and how to stay; the rest of the
    // evening (who is there, the thanks, the chats) comes with «seguir».
    if (visit_leaving_ && slot_ != agenda_code::kEvening) visit_leaving_ = false;
    if (visit_leaving_) {
        for (const std::string& line : visit_leaving_lines()) out << line << "\n";
        mark(ViewPart::kScene);
        out << "> seguir · hacer <tarea> [en <lugar>] · descansar · casa · yo · sabes\n";
        return;
    }
    // P1046-P1050: the evening of a visit is spent in the visited house (who receives her).
    const LifeSystem::VisitDay* visit = vida() && copy_systems_.life != nullptr &&
                                                copy_systems_.life->visit_today().day == copy.days_elapsed() ? &copy_systems_.life->visit_today()
                                                                                                             : nullptr;
    const bool visiting = slot_ == agenda_code::kEvening && visit != nullptr && visit->went && visit->host != kNobody;
    // A4: at home, the house she is in (the mother's, for who stays with her at a birth).
    const PersonId at_home = mine->place == agenda_code::kHome ? agenda.house_at(led_, slot_) : kNobody;
    const PersonId hosts = visiting ? agenda.household_of(visit->host) : at_home != kNobody ? at_home : house;
    if (slot_ == agenda_code::kEvening && visit != nullptr && visit->went) {
        for (const std::string& line : visit_evening_lines()) out << line << "\n";
    }
    if (slot_ == agenda_code::kEvening && vida()) {
        if (const std::string line = father_line(); !line.empty()) out << line << "\n";  // A4: he comes back in the evening
    }
    // P1286: the afternoon of a birth of her house, told when the pains come (Iria §13.3).
    if (slot_ == agenda_code::kAfternoon && vida()) {
        const std::vector<std::string> births = birth_lines();
        for (const std::string& line : births) out << line << "\n";
        if (const std::string line = father_line(); !line.empty() && !births.empty()) out << line << "\n";  // A4: parto_padre
        if (!births.empty()) {
            births_told_day_ = copy.days_elapsed();
            births_told_.clear();
            for (const Event& e : copy.events().between(copy.days_elapsed(), copy.days_elapsed())) {
                if (e.kind == event_kind::kBirth) births_told_.push_back(static_cast<PersonId>(e.subject));
            }
        }
    }
    // A4: the father of the baby she had today.
    PersonId birth_day_father = kNobody;
    {
        PersonId baby = kNobody;
        if (own_birth_since(&baby) == 0 && baby != kNobody) birth_day_father = copy.people().all()[baby - 1].father;
    }
    // Where, with whom and what they do.
    std::string with;
    std::size_t shown = 0;
    std::size_t others = 0;
    // Her own small children first (QA of Uxía, 8), then by number.
    std::vector<PersonId> around(copy.people().living().begin(), copy.people().living().end());
    const auto own_small = [&](PersonId id) {
        const Person& c = copy.people().all()[id - 1];
        return (c.mother == led_ || c.father == led_) &&
               People::age_years(c, copy.days_elapsed()) < agenda.data().params.work_age;
    };
    std::stable_sort(around.begin(), around.end(), [&](PersonId a, PersonId b) { return own_small(a) && !own_small(b); });
    for (const PersonId id : around) {
        if (id == led_ || copy.people().all()[id - 1].home != me.home) continue;
        // Q4-9: a baby born today is not there yet (the night says «Nace …»), nor without a name.
        if (copy.people().all()[id - 1].birth_day >= copy.days_elapsed()) continue;
        const SlotPlan* theirs = agenda.plan(id, slot_);
        if (theirs == nullptr || theirs->place != mine->place) continue;
        // A4: who stays with a mother is in hers; B4 (calidad 0082 d): the child she minds is with her, also of another house.
        if (mine->place == agenda_code::kHome && agenda.house_at(id, slot_) != hosts && agenda.minder_of(id, slot_) != led_) continue;
        if (shown == 6) {
            ++others;
            continue;
        }
        // P1288: a baby is never «Descansar»: in its mother's arms, or asleep.
        const Person& who = copy.people().all()[id - 1];
        std::string doing = slot_activity_name(id, slot_, theirs->activity);
        if (copy.days_elapsed() - who.birth_day < data.params.nursing_days) {
            const bool arms = who.mother != kNobody && agenda.minder_of(id, slot_) == who.mother;
            doing = !arms ? std::string("duerme") : who.mother == led_ ? std::string("en tus brazos") : "en brazos de " + plain_name(who.mother);
        }
        // A4: the day of her birth the father is home without a task (or out, and not in the list).
        if (birth_day_father == id) doing.clear();
        with += (shown == 0 ? "" : ", ") + name_of(id) + (doing.empty() ? std::string() : " (" + doing + ")");
        ++shown;
    }
    if (others > 0) with += " y " + std::to_string(others) + " más";
    const std::string place = slot_place_words(led_, slot_, *mine);
    const std::string here = visiting ? "en casa de los de " + said_name(house_head(visit->host))
                             : place.empty() ? place_words(mine->place)  // point 14: «preguntar donde viven …» is still out
                                             : place;
    // P1168: her baby goes with her to the visit («, con Cilenus en brazos»).
    std::string baby;
    if (visiting && copy_systems_.life != nullptr && copy_systems_.life->data().talk &&
        !copy_systems_.life->data().talk->rhythm.baby_tag.empty()) {
        if (const PersonId b = copy_systems_.life->baby_with_her(copy, slot_); b != kNobody) {
            baby = copy_systems_.life->data().talk->rhythm.baby_tag[0];
            const std::size_t at = baby.find("{nino}");
            // Q4-12 (P1168, P1172): «… y con tu hija Deocena en brazos» after the others.
            if (at != std::string::npos) baby.replace(at, 6, said_name(b));
            if (!with.empty() && baby.rfind(", con ", 0) == 0) baby.replace(0, 6, " y con ");
        }
    }
    if (const std::string door = wake_scene_line(); !door.empty()) {
        out << door;  // P1592 (Iria): at the door of a house in mourning, or the people at yours
        door_seen_day_ = copy.days_elapsed();  // D1: the night does not say it again
    } else {
        out << tidy_commas("Estás " + here + (with.empty() ? (visiting ? std::string(", sin nadie más") : std::string(", sin nadie de los tuyos")) : ", con " + with) + baby);
    }
    out << ". Haces: " << lower_first(slot_activity_name(led_, slot_, mine->activity));
    if (mine->secondary != agenda_code::kRest) out << " y, a la vez, " << lower_first(data.activities[mine->secondary].name);
    out << ".\n";
    // The weather of this slot.
    const DayWeather& w = copy_systems_.needs->weather_today(copy);
    static constexpr const char* kRain[] = {"", "Orballo.", "Llueve.", "Llueve fuerte."};
    std::string sky = kRain[w.rain[slot_]];
    if (slot_ == agenda_code::kMorning && w.frost) sky += std::string(sky.empty() ? "" : " ") + "Helada al amanecer.";
    if (slot_ == agenda_code::kAfternoon && w.heat) sky += std::string(sky.empty() ? "" : " ") + "Aprieta el calor.";
    if (!sky.empty()) out << sky << "\n";
    mark(ViewPart::kScene);
    // What was expected of her before her decisions (§13).
    const SlotPlan* expected = agenda.expected(led_, slot_);
    if (expected != nullptr && (expected->activity != mine->activity || expected->place != mine->place)) {
        out << "Se esperaba de ti: " << lower_first(data.activities[expected->activity].name) << " "
            << place_words(expected->place) << ".\n";
        shown_expected_.push_back(expected->activity);
    } else {
        out << "Se espera de ti: " << lower_first(slot_activity_name(led_, slot_, mine->activity)) << ".\n";
        shown_expected_.push_back(mine->activity);
    }
    mark(ViewPart::kExpected);
    // P966: at dawn, a promise of today whose task of her house changed since she said yes.
    if (slot_ == agenda_code::kMorning && vida()) {
        for (const std::string& line : dawn_death_lines()) out << line << "\n";  // P1589
        if (const std::string line = rite_dawn_line(); !line.empty()) out << line << "\n";  // P1590
        if (const std::string line = expecting_dawn_line(); !line.empty()) out << line << "\n";  // P1285
        for (const std::string& line : arrival_dawn_lines()) out << line << "\n";  // P1682
        for (const std::string& line : wedding_dawn_lines()) out << line << "\n";  // CF18-b (§18.5)
        for (const std::string& line : dawn_lines()) out << line << "\n";
        // P1050, P1051: the visit of this evening and a work of another house with nothing to do.
        if (const std::string line = visit_plan_line(); !line.empty()) out << line << "\n";
        for (const std::string& line : work_no_task_lines()) out << line << "\n";
        // Stage 4b (ADR 0063 §16.2.4): she goes with the party of last night's theft.
        if (const std::string line = party_dawn_line(); !line.empty()) out << line << "\n";
        if (!stop_first) {
            if (const std::string line = theft_dawn_line(); !line.empty()) out << line << "\n";
        }
    }
    // QA regalo B3: with «llevar» too, who comes to live in her house by a wedding.
    if (slot_ == agenda_code::kMorning && !vida()) {
        for (const std::string& line : wedding_dawn_lines()) out << line << "\n";
    }
    mark(ViewPart::kDawn);
    // How she is: the level at the start of this slot, the meals, last night.
    const NeedsSystem::PersonNeeds* n = needs_->person(led_);
    std::string state = rest_words(copy_levels_[slot_], female);
    if (const std::string body = birth_body_words(); !body.empty()) state = body;  // A4 (§13.6)
    const bool lying_in = own_birth_since() >= 0;
    if (slot_ >= agenda_code::kAfternoon && n != nullptr) {
        std::int64_t lunch = n->flags & needs_code::kSleptAway ? 0 : 100;
        for (const OrderRequest& r : decisions_) {
            if (r.kind == order_kind::kPersonMeal && r.params[0] == 0) lunch = lunch * r.params[1] / 100;
        }
        // A4 (§13.6, parto_comida): in her days of parida she does not go out.
        state += lunch > 0 && lying_in ? ". Te traen de comer"
                 : lunch == 100        ? ". Has comido al salir"
                 : lunch > 0           ? ". Has comido poco al salir"
                                       : ". No has comido";
    }
    const bool out_night = slot_ == agenda_code::kMorning && copy_systems_.needs != nullptr &&
                           copy_systems_.needs->night_out_at_dawn(led_, copy.days_elapsed());
    if (out_night) {
        state += ". No has dormido: pasaste la noche tras ellos";  // P1188 (Iria, 20-12)
    } else if (n != nullptr) {
        state += n->cold == 0 ? ". Anoche no pasaste frío" : n->cold <= 3 ? ". Anoche pasaste algo de frío"
                 : n->cold <= 6                      ? ". Anoche pasaste frío"
                 : n->cold <= 10                     ? ". Anoche pasaste mucho frío"
                                                     : (female ? ". Anoche acabaste aterida" : ". Anoche acabaste aterido");
    }
    if (copy_exposure_.wet_start[slot_]) state += ". Llevas la ropa mojada";
    const std::string hunger = hunger_words(female);
    if (!hunger.empty()) state += ". " + hunger;
    out << "Cómo estás: " << state << ".\n";
    if (n != nullptr && (n->health == needs_code::kFever || n->health == needs_code::kChest)) {
        out << (n->health == needs_code::kChest ? "Tienes mal de pecho: deberías quedarte en cama."
                                                : "Tienes calentura: deberías quedarte en casa.")
            << (needs_->out_of_bed(led_) ? "" : "") << "\n";
    }
    // Where the water comes from (QA 1, 0048: that it is understood why one falls ill).
    if (copy_exposure_.rained_on[slot_]) {
        out << (mine->place == agenda_code::kHome
                    ? "Con este temporal, el abrigo no para el agua: aquí también te mojas.\n"
                    : "Aquí te mojas.\n");
    }
    // P1300: only the first day of a streak (yesterday she was not soaked that long: the world's
    // needs are yesterday's); the catarro it leaves is told at night.
    const NeedsSystem::PersonNeeds* yesterday = needs_ != nullptr ? needs_->person(led_) : nullptr;
    if ((copy_exposure_.rained_on[slot_] || copy_exposure_.wet_start[slot_]) && copy_exposure_.excess_min > 0 &&
        slot_ < agenda_code::kEvening && (yesterday == nullptr || yesterday->wet_excess_min == 0)) {
        out << "Hoy pasas " << (female ? "empapada" : "empapado") << " más de "
            << needs_->data().params.wet_tolerance_min / 60 << " horas: si sigues así, puedes caer "
            << (female ? "enferma" : "enfermo")
            << (mine->place == agenda_code::kHome && copy_exposure_.rained_on[slot_]
                    ? " (bajo el abrigo no hay dónde secarse con este temporal).\n"
                    : " («secarse» para volver a secarte antes de seguir).\n");
    }
    mark(ViewPart::kState);
    // Who comes up to her in this slot (Una vida, P474).
    // A chat after the first of the day is said in passing, without stopping the time (P501).
    if (options_.details && slot_ == agenda_code::kEvening && visit != nullptr) {
        if (const std::string line = visit_state_words(); !line.empty()) out << line << "\n";
    }
    if (vida() && copy_systems_.life != nullptr && copy_systems_.life->today_day() == copy_->days_elapsed()) {
        for (const LifeSystem::Approach& a : copy_systems_.life->today()) {
            if (a.slot != slot_) continue;
            out << approach_line(a) << "\n";
        }
    }
    mark(ViewPart::kPeople);
    if (vida()) {
        out << "> " << lead_prompt() << "seguir · hasta-que-acabe · esperar <quién|lluvia|noche> · hacer <tarea> [en <lugar>] · ir <lugar>"
               " · descansar · hablar <persona> como-esta|ayuda|cuidame · rutina · no-comer · comer-poco · secarse"
               " · aguantar · dormir · casa · yo · dias <N> · ayuda\n";
        return;
    }
    out << "> seguir · hacer <tarea> [en <lugar>] · ir <lugar> · descansar · hablar <persona> como-esta|ayuda|cuidame"
           " · no-comer · comer-poco · secarse · aguantar · dormir · casa · yo · dias <N> · soltar · ayuda\n";
}

void TextGame::show_night(std::ostream& final_out) {
    std::ostringstream out;
    ViewText view;
    view.day = copy_->days_elapsed();
    view.slot = agenda_code::kSlots;
    view.ends.fill(kViewUnset);
    view_cut_ = false;
    view_cut_words_.clear();
    write_night(out, view);
    view.text = std::move(out).str();
    for (std::size_t p = 0; p < kViewParts; ++p) {
        if (view.ends[p] == kViewUnset) view.ends[p] = p + 1 == kViewParts ? view.text.size() : p == 0 ? 0 : view.ends[p - 1];
    }
    final_out << view.text;
    last_view_ = std::move(view);
    ++views_;
}

// The night: what she did, how she sleeps and eats (the scene), what happened today (people).
void TextGame::write_night(std::ostream& out, ViewText& view) {
    const auto mark = [&](ViewPart part) { view.ends[static_cast<std::size_t>(part)] = static_cast<std::size_t>(out.tellp()); };
    const AgendaSystem& agenda = *copy_systems_.agenda;
    const AgendaData& data = agenda.data();
    const World& copy = *copy_;
    const Person& me = copy.people().all()[led_ - 1];
    const bool female = me.sex == Sex::Female;
    out << "— Noche · " << format_date_es(copy.date()) << " · " << plain_name(led_) << " —\n";
    mark(ViewPart::kHeader);
    if (me.is_dead()) {
        out << "Hoy no ves la noche.\n";
        mark(ViewPart::kScene);
        return;
    }
    // A4 (§13.6, parto_noche): the night of her birth names it, not «descansar» three times.
    PersonId born = kNobody;
    if (own_birth_since(&born) == 0 && born != kNobody) {
        const PersonalName* named = copy_systems_.naming != nullptr ? copy_systems_.naming->name_of(born) : nullptr;
        out << "Hoy has dado a luz a " << (named != nullptr ? named->name : plain_name(born)) << ".\n";
        const PersonId quien = agenda.birth_attendant(led_);
        // «(si no se va)»: she is with her in the evening, at the mother's house (house_at says
        // so also for a woman of another house, from the pains until the night).
        if (quien != kNobody && agenda.household_of(led_) != kNobody &&
            agenda.house_at(quien, agenda_code::kEvening) == agenda.household_of(led_)) {
            std::string q = attendant_words(quien);
            if (!q.empty() && q[0] >= 'a' && q[0] <= 'z') q[0] = static_cast<char>(q[0] - 'a' + 'A');
            out << q << " se queda contigo esta noche.\n";
        }
    } else {
        // Iria (A4): three equal slots are said once («Hoy has hecho: descansar.»).
        std::array<std::string, agenda_code::kSlots> did;
        for (std::size_t s = 0; s < agenda_code::kSlots; ++s) {
            const SlotPlan* p = agenda.plan(led_, s);
            did[s] = p != nullptr ? lower_first(slot_activity_name(led_, s, p->activity)) : std::string("nada");
        }
        const bool same = std::all_of(did.begin(), did.end(), [&](const std::string& x) { return x == did[0]; });
        out << "Hoy has hecho:";
        // P1541 (Iria §17.15.7): morning and afternoon the same, once: «… (todo el día)».
        const bool day_long = !same && agenda_code::kSlots >= 2 && did[0] == did[1];
        for (std::size_t s = 0; s < (same ? 1 : agenda_code::kSlots); ++s) {
            if (day_long && s == 1) continue;
            out << (s == 0 ? " " : " · ") << did[s] << (day_long && s == 0 ? " (todo el día)" : "");
        }
        out << ".\n";
        // With parto_casa: another woman of her house gave birth today.
        const std::span<const Person> all = copy.people().all();
        for (const Event& e : copy.events().between(copy.days_elapsed(), copy.days_elapsed())) {
            if (e.kind != event_kind::kBirth || e.subject == kNobody || e.subject > all.size()) continue;
            const PersonId mother = all[e.subject - 1].mother;
            if (mother == kNobody || mother == led_ || agenda_->household_of(mother) == kNobody ||
                agenda_->household_of(mother) != agenda_->household_of(led_) || all[e.subject - 1].is_dead()) {
                continue;
            }
            const PersonalName* named = copy_systems_.naming != nullptr ? copy_systems_.naming->name_of(static_cast<PersonId>(e.subject)) : nullptr;
            out << "Hoy " << name_of(mother) << " ha dado a luz a " << (named != nullptr ? named->name : plain_name(static_cast<PersonId>(e.subject))) << ".\n";
        }
    }
    const NeedsSystem::PersonNeeds* n = copy_systems_.needs->person(led_);
    if (n != nullptr) {
        static constexpr const char* kSite[] = {"bajo tu techo",          "bajo techo, en la cabaña sin acabar",  // P1539 [→ IRIA]
                                                "en casa de parientes",   "en el castro viejo",
                                                "en el abrigo",           "al raso"};
        bool awake = false;
        for (const OrderRequest& r : decisions_) awake = awake || (r.kind == order_kind::kPersonNight && r.params[0] == 2);
        out << (awake ? "Pasas la noche en vela" : std::string("Duermes ") + kSite[std::min<std::size_t>(n->site, 5)])
            << (n->cold == 0 ? ", sin frío" : n->cold <= 6 ? ", con algo de frío" : n->cold <= 10 ? ", con mucho frío" : ", aterida de frío")
            << ". Acabas el día " << (birth_body_words().empty() ? rest_words(n->evening_level, female) : birth_body_words()) << ".\n";
        const std::uint8_t ate = copy_systems_.food != nullptr ? copy_systems_.food->ate_pct(led_) : 100;
        const std::int32_t ration = house_ration_pct(copy_systems_.food, copy_systems_.agenda, copy, led_);
        // P1300: «Has comido bien» only if yesterday was not so (the world's needs are yesterday's).
        const NeedsSystem::PersonNeeds* yesterday = needs_ != nullptr ? needs_->person(led_) : nullptr;
        const bool well_yesterday = yesterday != nullptr && yesterday->ate_pct >= 100;
        if (ate < 100 || !well_yesterday) {
            out << (ate >= 100 ? "Has comido bien."
                    : ate > 0 && ration < 100 && ate >= ration
                        ? "Has comido a ración: en tu casa se come menos para que la comida llegue a la cosecha."
                    : ate > 0 ? "Has comido poco."
                              : "No has comido.")
                << "\n";
        }
    }
    mark(ViewPart::kScene);
    // What happened today in the castro and to her (no slot): hers first and
    // to «tú»; names from the copy (a baby born today has no name in the world
    // yet) and with their number when repeated (QA of Uxía).
    const auto told_name = [&](PersonId id) -> std::string {
        if (id <= world_.people().size()) return unique_name(id);
        const PersonalName* name = copy_systems_.naming != nullptr ? copy_systems_.naming->name_of(id) : nullptr;
        return name != nullptr ? name->name : "Sin nombre [" + std::to_string(id) + "]";
    };
    std::vector<std::string> said;  // each line once (QA of Uxía, 4)
    std::vector<std::string> neglected_tasks;
    std::vector<std::string> mine;
    std::vector<std::string> others;
    const std::span<const Event> events = copy.events().events();
    // C1 (QA 1 of 3b, P806): the conflicts of the day. Those of her house
    // always and first (with «tu casa»); the others like the castro's news.
    std::vector<std::string> house_lines;
    std::vector<std::uint8_t> house_rank;
    std::vector<std::uint32_t> others_story;  // the theft case of each line of `others` (0: none)
    std::vector<std::uint8_t> others_step;
    bool her_chase = false;  // she went with a party today: its wounds go with her lines (E5)
    const auto conflict_kind = [](std::uint32_t kind) {
        return kind == event_kind::kConflictOpened || kind == event_kind::kConflictStep || kind == event_kind::kConflictClosed ||
               kind == event_kind::kCompensationPaid || kind == event_kind::kNeighbourMediation ||
               kind == event_kind::kGrievance || kind == event_kind::kSetAside || kind == event_kind::kLeaveWarning;
    };
    // Stage 4 of C1 (ADR 0063 §16.2.4): the theft, the stance, the chase and the wounds.
    const auto war_kind = [](std::uint32_t kind) {
        return kind == event_kind::kCattleTheft || kind == event_kind::kPenTheft || kind == event_kind::kChase ||
               kind == event_kind::kStanceChange ||
               kind == event_kind::kAskToGo || kind == event_kind::kWound || kind == event_kind::kTheftKnowledge ||
               kind == event_kind::kTheftClue || kind == event_kind::kAccusation || kind == event_kind::kShowHerd ||
               kind == event_kind::kCaseClosed || kind == event_kind::kAskBack || kind == event_kind::kRaidAnswer ||
               kind == event_kind::kRaid;
    };
    for (std::size_t i = copy_events_from_; i < events.size(); ++i) {
        const Event& e = events[i];
        if ((!conflict_kind(e.kind) && !war_kind(e.kind)) || copy_systems_.conflicts == nullptr) continue;
        if (e.kind == event_kind::kStanceChange && static_cast<SettlementId>(e.subject) != castro_) continue;
        // Iria §19.4.1: in Una vida a theft nobody heard is not known tonight (theft_dawn_line).
        if (vida() && e.kind == event_kind::kCattleTheft && !TheftValue::unpack(e.value).heard) continue;
        if (vida() && e.kind == event_kind::kStanceChange && ((e.value >> 8) & 0xFF) == stance_reason::kAuto) {
            bool unknown = false;  // «Atentos sola» after that theft: neither is known tonight
            for (const Event& t : copy.events().between(e.day, e.day)) {
                unknown = unknown || (t.kind == event_kind::kCattleTheft && t.subject != 0 && !TheftValue::unpack(t.value).heard);
            }
            if (unknown) continue;
        }
        last_line_yours_ = false;
        std::string line = war_kind(e.kind) ? war_event_line(e, copy_systems_.conflicts, &copy)
                                            : conflict_event_line(e, copy_systems_.conflicts, &copy);
        std::replace(line.begin(), line.end(), '\n', ' ');  // Q16: the fight and «no se dan por pagados», one line
        if (line.empty() || std::find(said.begin(), said.end(), line) != said.end()) continue;
        // Her house is a party when the line says «tu casa» (conflict_house), or
        // she went with the party or was wounded (second person, P1099).
        const bool ours = line.find("tu casa") != std::string::npos || line.rfind("Tu casa", 0) == 0 ||  // E5
                          (e.kind == event_kind::kChase && last_line_yours_) ||
                          (e.kind == event_kind::kWound && (e.subject == led_ || her_chase));  // E5: the wounds of her party
        her_chase = her_chase || (e.kind == event_kind::kChase && last_line_yours_);
        const bool here = e.kind == event_kind::kStanceChange ||
                          (e.subject >= 1 && e.subject <= copy.people().size() &&
                           copy.people().all()[e.subject - 1].home == castro_) ||
                          (e.kind != event_kind::kCattleTheft && e.kind != event_kind::kChase && e.kind != event_kind::kWound &&
                           e.object >= 1 && e.object <= copy.people().size() &&
                           copy.people().all()[e.object - 1].home == castro_);
        if (!ours && !here) continue;
        // P1151 (M2b): of the other houses, what is talked between houses is known by chatting
        // (10a-10c, 10i, 10h), not at night; the public (a fight, set aside, «se va») still is.
        if (vida() && !ours && night_by_chat(e)) {
            // Her house by the household too (a line may name it without «tu casa»): QC7 counts it.
            const PersonId my_house = agenda_ != nullptr && led_ != kNobody ? agenda_->household_of(led_) : kNobody;
            const auto hers = [&](std::uint64_t q) {
                return my_house != kNobody && q >= 1 && q <= world_.people().size() && agenda_->household_of(static_cast<PersonId>(q)) == my_house;
            };
            if (!hers(e.subject) && !(e.kind != event_kind::kCattleTheft && hers(e.object))) continue;
        }
        said.push_back(line);
        (ours ? house_lines : others).push_back(line);
        if (!ours) {
            // QA 3 of the theft, point 2: another house's theft as El común tells it (NewsLine::step).
            others_story.resize(others.size() - 1, 0);
            others_story.push_back(story_of(e, i, copy_systems_.conflicts, &copy));
            others_step.resize(others.size() - 1, 0);
            others_step.push_back(story_step(e.kind, others_story.back()));
        }
        if (ours) {
            // P1099 (§20.6), E5 of Uxía's QA 2: in order: the theft, the stance,
            // the claim of the theft (it opens in the morning), the chase and what
            // came back, the wounds, the claim closed, and then the new claims
            // (the blows), as in El común.
            const Conflict* opened = e.kind == event_kind::kConflictOpened && copy_systems_.conflicts != nullptr
                                         ? copy_systems_.conflicts->get(conflict_value::id_of(e.value))
                                         : nullptr;
            const bool theft_claim = opened != nullptr && opened->cause == conflict_code::kCauseTheft;
            const std::uint8_t rank = e.kind == event_kind::kCattleTheft      ? 0
                                      : e.kind == event_kind::kStanceChange   ? 1
                                      : theft_claim                           ? 2
                                      : e.kind == event_kind::kChase          ? 3
                                      : e.kind == event_kind::kWound          ? 4
                                      : e.kind == event_kind::kConflictOpened ? 6
                                                                              : 5;
            house_rank.push_back(rank);
        }
    }
    {
        std::vector<std::size_t> order(house_lines.size());
        for (std::size_t i = 0; i < order.size(); ++i) order[i] = i;
        std::stable_sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) { return house_rank[a] < house_rank[b]; });
        std::vector<std::string> sorted;
        for (const std::size_t i : order) sorted.push_back(house_lines[i]);
        house_lines = std::move(sorted);
        merge_claim_lines(house_lines);  // E17
        if (const std::string line = party_night_line(); !line.empty()) house_lines.push_back(line);  // E9
    }
    if (!others_story.empty()) {
        // The lines of one theft together, where its first came, in the order of the story.
        others_story.resize(others.size(), 0);
        others_step.resize(others.size(), 0);
        std::vector<std::size_t> first(others.size());
        for (std::size_t a = 0; a < others.size(); ++a) {
            first[a] = a;
            for (std::size_t b = 0; b < a && others_story[a] != 0; ++b) {
                if (others_story[b] == others_story[a]) {
                    first[a] = first[b];
                    break;
                }
            }
        }
        std::vector<std::size_t> order(others.size());
        for (std::size_t a = 0; a < order.size(); ++a) order[a] = a;
        std::stable_sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) {
            if (first[a] != first[b]) return first[a] < first[b];
            return others_step[a] < others_step[b];
        });
        std::vector<std::string> sorted;
        for (const std::size_t a : order) sorted.push_back(std::move(others[a]));
        others = std::move(sorted);
    }
    for (std::size_t i = copy_events_from_; i < events.size(); ++i) {
        const Event& e = events[i];
        const bool here = e.subject >= 1 && e.subject <= copy.people().size() &&
                          copy.people().all()[e.subject - 1].home == castro_;
        if (!here) {
            // P1628: a first-degree kin of hers in another castro, said tonight as news that came.
            if (const std::string far = far_kin_death_line(e); !far.empty() && std::find(said.begin(), said.end(), far) == said.end()) {
                said.push_back(far);
                mine.push_back(far);
            }
            continue;
        }
        std::string line;
        switch (e.kind) {
            case event_kind::kBirth: {
                // P1286: a birth the afternoon already told is not said again.
                if (births_told_day_ == copy.days_elapsed() &&
                    std::find(births_told_.begin(), births_told_.end(), static_cast<PersonId>(e.subject)) != births_told_.end()) {
                    break;
                }
                // With the number and the mother (QA 3 of Uxía, 3): «Nace Reburra [131], de Fulana [40].»
                std::string baby = told_name(e.subject);
                if (options_.details && baby.find('[') == std::string::npos) baby += " [" + std::to_string(e.subject) + "]";
                const PersonId mother = copy.people().all()[e.subject - 1].mother;
                line = "Nace " + baby + (mother != kNobody && mother <= world_.people().size() ? ", de " + name_of(mother) : "") + ".";
                break;
            }
            case event_kind::kDeath: {
                // P1589: a death of hers told at dawn is not said again at night.
                if (death_told_at_dawn(e)) break;
                line = "Muere " + told_name(e.subject) + ".";
                // P1225 c (Q4-5, Iria): to the mother, father or a sibling of a child, their own words.
                const auto dead = static_cast<PersonId>(e.subject);
                const std::uint8_t kin = vida() ? LifeSystem::child_death_kin(copy, dead, led_) : std::uint8_t{0};
                const TalkRhythm* r = copy_systems_.life != nullptr && copy_systems_.life->data().talk ? &copy_systems_.life->data().talk->rhythm : nullptr;
                if (kin != 0 && r != nullptr && r->child_death_own.size() == 4) {
                    const Person& d = copy.people().all()[dead - 1];
                    const bool small = People::age_years(d, d.death_day) < agenda.data().params.work_age;
                    line = r->child_death_own[(kin == 1 ? 0U : 2U) + (small ? 0U : 1U)];
                    const std::string name = told_name(dead);
                    for (std::size_t at = line.find("{persona}"); at != std::string::npos; at = line.find("{persona}")) line.replace(at, 9, name);
                    const std::string_view o = d.sex == Sex::Female ? "a" : "o";
                    for (std::size_t at = line.find("{o|a}"); at != std::string::npos; at = line.find("{o|a}")) line.replace(at, 5, o);
                }
                break;
            }
            case event_kind::kMourning:
                // P854: the first day of a house's mourning (her own: «En tu casa…»). [→ IRIA] the words.
                if (e.object == kNobody || e.object > copy.people().size()) break;
                line = agenda.household_of(static_cast<PersonId>(e.object)) == agenda.household_of(led_) && led_ != kNobody
                           ? std::string("En tu casa guardáis duelo.")
                           : "La casa de " + told_name(e.object) + " guarda duelo.";
                break;
            case event_kind::kCatarro:
                line = e.subject == led_ ? std::string("Has cogido un catarro.") : told_name(e.subject) + " ha cogido un catarro.";
                break;
            case event_kind::kSlotNeglected:
                // All in one line, in lower case (QA 2 of Uxía): «Hoy has dejado sin hacer: moler · cuidar.»
                if (e.subject == led_) {
                    // P591: only what she was shown as expected (PA1 counts the rest).
                    if (night_told_day_ != copy.days_elapsed() &&
                        std::find(shown_expected_.begin(), shown_expected_.end(), e.value & 0xFF) == shown_expected_.end()) {
                        ++stats_.left_unshown;
                    }
                    // P1173: never «reunirse» nor «descansar» (P1147's definition); P1168: nor «cuidar»
                    // when her own baby went with her to the visit.
                    const auto left = static_cast<std::uint8_t>(e.value & 0xFF);
                    if (copy_systems_.life != nullptr && !copy_systems_.life->counts_as_task(left)) break;
                    // P1219 b: the slot of a promise in vain is not «dejado sin hacer».
                    if (LifeSystem::slot_in_vain(copy.events().between(e.day, e.day), led_, e.object)) break;
                    if (copy_systems_.life != nullptr && e.object == agenda_code::kEvening && copy_systems_.life->visit_today().day == e.day &&
                        copy_systems_.life->visit_today().went && copy_systems_.life->baby_with_her(copy, agenda_code::kEvening) != kNobody &&
                        data.activities[left].id.rfind("cuida", 0) == 0) {
                        break;
                    }
                    const std::string task = lower_first(data.activities[left].name);
                    if (std::find(neglected_tasks.begin(), neglected_tasks.end(), task) == neglected_tasks.end()) {
                        neglected_tasks.push_back(task);
                    }
                }
                break;
            case event_kind::kHelpAsked:
                if (e.subject == led_) {
                    line = unique_name(e.object) + ((e.value & 1) != 0 ? " vino contigo." : " no vino contigo.");
                }
                break;
            case event_kind::kPromise:
                // P952: a promise kept is said («Has cumplido lo que le dijiste a …»); P1171 another
                // house's work, P1167 a visit she did not make, P1164 in vain after dawn.
                if (e.subject == led_) line = promise_night_line(e);
                break;
            case event_kind::kTradeOffer: {
                // M8 (QA mesa-fuera; Iria, 26-12): the trade offered to her house, left without an answer.
                const offer_value::Offer o = offer_value::unpack(e.value);
                if (e.object != led_ || o.how != trade_how::kToYou || o.reply != trade_reply::kUnanswered) break;
                PersonId who = static_cast<PersonId>(e.subject);
                if (const LifeSystem::Approach* a = trade_offered(); a != nullptr) who = a->who;
                const std::string l = said_name(who) + " se fue sin respuesta; probarán con otra casa.";
                if (std::find(said.begin(), said.end(), l) == said.end()) {
                    said.push_back(l);
                    mine.push_back(tidy_commas(l));
                }
                break;
            }
            default: break;
        }
        if (line.empty() || std::find(said.begin(), said.end(), line) != said.end()) continue;
        said.push_back(line);
        (e.subject == led_ ? mine : others).push_back(line);
    }
    night_told_day_ = copy.days_elapsed();
    for (const std::string& line : arrival_night_lines()) mine.push_back(line);  // P1682
    for (const std::string& line : wedding_night_lines()) mine.push_back(line);  // CF18-b (§18.5)
    if (!neglected_tasks.empty()) {
        std::string line = "Hoy has dejado sin hacer: ";
        for (std::size_t k = 0; k < neglected_tasks.size(); ++k) line += (k == 0 ? "" : " · ") + neglected_tasks[k];
        mine.push_back(line + ".");
    }
    std::size_t told = 0;
    for (const std::vector<std::string>* group : {&mine, &house_lines, &others}) {
        for (const std::string& line : *group) {
            if (told >= 8) break;
            out << "  " << line << "\n";
            ++told;
        }
    }
    // «Se escaquea» (P389): with 3 or more slots left in 7 days, the family says so.
    std::int32_t neglected = 0;
    for (std::size_t i = events.size(); i > 0; --i) {
        const Event& e = events[i - 1];
        if (e.day + 7 <= copy.days_elapsed()) break;
        neglected += e.kind == event_kind::kSlotNeglected && e.subject == led_ &&
                             !LifeSystem::slot_in_vain(copy.events().between(e.day, e.day), led_, e.object)
                         ? 1
                         : 0;
    }
    // D1: the people at her door the first evening, if she did not see the evening.
    if (door_seen_day_ != copy.days_elapsed()) {
        if (const std::string door = wake_scene_line(true); !door.empty()) out << door << "\n";
    }
    for (const std::string& line : mourning_night_lines()) out << line << "\n";  // P1590 (Iria)
    if (neglected >= 3 && !neglected_tasks.empty()) {  // «hoy», only if she left something today (QA 3 of Uxía, 5)
        out << "Los tuyos no te dicen nada, pero hoy otros han hecho lo que te tocaba a ti (" << neglected
            << " veces en una semana).\n";
    }
    if (assembly_ != nullptr && assembly_->next_assembly_day(copy, copy.days_elapsed()) == copy.days_elapsed() + 1) {
        // C13: in Una vida there is no «soltar»; her house votes with its head.
        out << (vida() ? "Mañana hay asamblea; tu casa vota con su cabeza.\n" : "Mañana hay asamblea: si quieres proponer algo, «soltar».\n");
    }
    view.lead_stop = lead_stop().chase != nullptr;
    show_lead_stop(out);  // P1100: a theft heard tonight, if she leads the party
    mark(ViewPart::kPeople);  // at night the stop of a theft she leads closes this part
    out << "> " << lead_prompt() << (vida() ? "dormir · dormir-aqui · velar · casa · yo\n" : "dormir · dormir-aqui · velar · casa · yo · soltar\n");
}

void TextGame::show_me(std::ostream& out) {
    const Person& me = world_.people().all()[led_ - 1];
    const bool female = me.sex == Sex::Female;
    out << plain_name(led_) << ", " << (female ? "mujer" : "hombre") << " de "
        << People::age_years(me, world_.days_elapsed() + 1) << " años, "
        << (house_head(led_) == led_ ? std::string("cabeza de tu casa") : "de la casa de " + unique_name(house_head(led_)))
        << ".\n";
    // The morning and last night are two moments (QA 5): both, said as such.
    out << "Al empezar el día estás " << rest_words(copy_levels_[0], female);
    const NeedsSystem::PersonNeeds* n = needs_->person(led_);
    if (n != nullptr) {
        const std::string night = rest_words(n->evening_level, female);
        if (watched_last_night_) {
            out << " (anoche no dormiste)";
        } else if (night != rest_words(copy_levels_[0], female)) {
            out << " (anoche te acostaste " << night << ")";
        }
    }
    out << ".";
    const std::string hunger = hunger_words(female);
    if (!hunger.empty()) out << " " << hunger << ".";
    if (n != nullptr) {
        static constexpr const char* kHealth[] = {"", "Tienes tos.", "Tienes calentura.", "Tienes mal de pecho.",
                                                  "Te recuperas del mal de pecho."};
        if (n->health > 0 && n->health < std::size(kHealth)) out << " " << kHealth[n->health];
        if (n->wet_excess_min > 0) {
            out << " Ayer pasaste " << (female ? "empapada" : "empapado") << " más de "
                << needs_->data().params.wet_tolerance_min / 60 << " horas.";
        }
    }
    // P1285 (Iria, embarazo_yo 1).
    if (life_ != nullptr && expecting_left(led_) >= 0 && expecting_left(led_) <= life_->data().params.expecting_known_days) {
        out << " Esperas una criatura; será hacia " << birth_season(led_) << ".";
    }
    out << "\n";
    show_skill_sheet(led_, out);
}

void TextGame::show_home(std::ostream& out) {
    // At night, where the house sleeps tonight: the lived copy (QA 2 of Uxía, 6: «Alto do Castro» on the
    // night the shelter was finished).
    const bool night = slot_ >= agenda_code::kSlots && copy_ != nullptr && copy_systems_.construction != nullptr;
    out << "Tu casa es la de " << plain_name(house_head(led_)) << ". Duerme " << (night ? "esta noche " : "")
        << sleeps_text(led_, night ? copy_systems_.construction : nullptr) << "; "
        << house_state_text(led_, night ? copy_systems_.construction : nullptr) << ".\n";
    // P1592 (Iria): the days of mourning of her house.
    if (const std::string line = own_mourning_line(); !line.empty()) out << line << "\n";
    // Where each of her children under the working age is now, and with whom (QA of Uxía, 8; P505).
    if (copy_ != nullptr && copy_systems_.agenda != nullptr && slot_ < agenda_code::kSlots) {
        const AgendaSystem& agenda = *copy_systems_.agenda;
        for (const PersonId id : copy_->people().living()) {
            const Person& c = copy_->people().all()[id - 1];
            const std::int64_t age = People::age_years(c, copy_->days_elapsed());
            if ((c.mother != led_ && c.father != led_) || age >= agenda.data().params.work_age) continue;
            const SlotPlan* plan = agenda.plan(id, slot_);
            const PersonId minder = agenda.minder_of(id, slot_);
            out << "  " << name_of(id) << " (" << (age == 0 ? std::string("menos de un año") : std::to_string(age) + (age == 1 ? " año" : " años"))
                << "): " << (plan != nullptr ? place_words(plan->place) : std::string("en casa"));
            const SlotPlan* mine = agenda.plan(led_, slot_);
            const bool with_me = minder == kNobody && plan != nullptr && mine != nullptr && plan->place == mine->place;
            if (minder == led_ || with_me) {  // also «contigo» when nobody minds them but she is there (QA 2 of Uxía)
                out << ", contigo";
            } else if (minder != kNobody) {
                out << ", con " << kin_words(id, minder) << unique_name(minder);
            }
            out << ".\n";
        }
    }
    if (food_ != nullptr) {
        for (const HouseFood& h : food_->houses(world_, castro_)) {
            if (std::find(h.members.begin(), h.members.end(), led_) == h.members.end()) continue;
            const std::int64_t weeks = h.weeks_x10();
            out << "Comida: " << (weeks < 20 ? "apenas para un par de semanas" : weeks < 80 ? "para unas semanas"
                                  : weeks < 240                                  ? "para unos meses"
                                                                                 : "para más de medio año");
            // Why one eats less with food for months (QA 3 of Uxía, 4): the house rations itself to the harvest.
            const std::int32_t ration = house_ration_pct(food_, agenda_, world_, led_);
            if (ration < 100) {
                out << " a ración entera, pero no llega a la cosecha: en tu casa se come a ración (unas "
                    << (ration + 5) / 10 << " partes de cada 10)";
            }
            out << ".\n";
        }
    }
}

void TextGame::close_day(std::ostream& out, bool quiet) {
    for (const OrderRequest& r : decisions_) {
        if (world_.submit_order(r) != kNoOrder) record_order(r);
    }
    (void)write_record(out);
    watched_last_night_ = std::any_of(decisions_.begin(), decisions_.end(), [](const OrderRequest& r) {
        return r.kind == order_kind::kPersonNight && r.params[0] == 2;
    });
    decisions_.clear();
    std::vector<PersonId> housemates;  // P1191: her house before the day (for the relay)
    if (vida() && agenda_ != nullptr && agenda_->household_of(led_) != kNobody) {
        for (const PersonId id : world_.people().living()) {
            if (id != led_ && agenda_->household_of(id) == agenda_->household_of(led_)) housemates.push_back(id);
        }
    }
    world_.step_days(1);
    note_parties();  // the party of a theft, as step_checked (no-op without the war; ADR 0063 §19.2)
    reported_until_ = world_.days_elapsed();
    slot_ = 0;
    visit_leaving_ = false;
    shown_expected_.clear();
    const Person& me = world_.people().all()[led_ - 1];
    if (me.is_dead() || me.home != castro_) {
        if (vida()) {
            const PersonId gone = led_;
            led_ = kNobody;
            life_relay(out, gone, housemates);  // P1191 (§5.8)
            return;
        }
        const Wedding* gone = me.is_dead() ? nullptr : wedding_of_person(led_);
        if (gone != nullptr && !gone->comes && gone->person == led_ && neighbours_ != nullptr) {
            // P1796 (Iria): as «soltar».
            out << "Ya no llevas a " << name_of(led_) << ": vive con " << neighbours_->neighbours().neighbours[gone->neighbour].speech << ".\n";
        } else {
            out << (me.is_dead() ? "Ha muerto " + name_of(led_) + "." : name_of(led_) + " ya no vive en Castrolandín.")
                << " Vuelves a la vista de organizador.\n";
        }
        led_ = kNobody;
        report(out);
        return;
    }
    if (!quiet) {
        if (!rebuild_copy()) {
            out << "No puedo preparar el día.\n";
            return;
        }
        show_slot(out);
    }
}

bool TextGame::execute_person(std::string_view command_view, std::span<const std::string_view> rest,
                              std::ostream& out) {
    const std::string command(command_view);
    const AgendaData& data = agenda_->data();
    const std::int64_t tomorrow = world_.days_elapsed() + 1;
    const auto request = [&](std::uint32_t kind, std::int64_t p0, std::int64_t p1, std::int64_t p2) {
        OrderRequest r;
        r.day = tomorrow;
        r.kind = kind;
        r.target = led_;
        r.params = {p0, p1, p2, 0};
        return r;
    };
    // Ids, names or one of their words, without accents (QA 4: "segar", "pescar", "río", "monte").
    const auto find_activity = [&](std::string_view word) -> std::optional<std::uint8_t> {
        std::optional<std::uint8_t> found;
        for (std::size_t a = 0; a < data.activities.size(); ++a) {
            if (!names_it(word, data.activities[a].id, data.activities[a].name)) continue;
            if (found) return std::nullopt;  // two match: not this way
            found = static_cast<std::uint8_t>(a);
        }
        return found;
    };
    const auto find_place = [&](std::string_view word) -> std::optional<std::uint8_t> {
        std::optional<std::uint8_t> found;
        for (std::size_t p = 0; p < data.places.size(); ++p) {
            if (!names_it(word, data.places[p].id, data.places[p].name)) continue;
            if (found) return std::nullopt;
            found = static_cast<std::uint8_t>(p);
        }
        return found;
    };
    const auto in_slot = [&]() {
        if (slot_ < agenda_code::kSlots) return true;
        out << "Ya es de noche: dormir, dormir-aqui o velar.\n";
        return false;
    };
    const auto set_slot = [&](std::uint8_t activity, std::uint8_t place) {
        const std::uint8_t why = copy_systems_.agenda->check_slot(*copy_, led_, slot_, activity, place);
        if (why != slot_check::kOk) {
            out << slot_refusal_words(why, activity, place) << "\n";
            return;
        }
        const NeedsSystem::PersonNeeds* n = needs_->person(led_);
        if (n != nullptr && (n->health == needs_code::kFever || n->health == needs_code::kChest) &&
            activity != agenda_code::kRest) {
            out << "Sales con calentura: hoy rindes la mitad y la calentura te durará más.\n";
        }
        // Decided while living this slot (Q15): what came at its start stays. P1166: at the cut
        // before leaving for a visit she has not left yet: the evening starts at home.
        OrderRequest r = request(order_kind::kPersonSlot, static_cast<std::int64_t>(slot_), activity, place);
        const bool leaving = visit_leaving_ && slot_ == agenda_code::kEvening;
        r.params[3] = leaving ? 0 : order_kind::kPersonSlotInSlot;
        if (decide(r, out)) {
            visit_leaving_ = false;
            show_slot(out);
        }
    };

    if ((command == "ayuda" || command == "?") && vida() && !rest.empty() && folded(rest[0]) == "robos") {
        theft_help(out);  // P1475
        return true;
    }
    if ((command == "ayuda" || command == "?") && vida()) {
        out << "Una vida: eres " << plain_name(led_) << ". Vives el día franja a franja.\n"
               "  seguir                 haces lo que tu casa espera y el tiempo corre hasta que pasa algo\n"
               "                         (alguien viene, tu cuerpo, un temporal, tu casa, la asamblea, una tarea acabada)\n"
               "                         o hasta la noche; una línea dice qué cortó el tiempo\n"
               "  hasta-que-acabe        sigues con la tarea que tienes entre manos hasta que acabe, anochezca o pase algo\n"
               "  esperar <persona>|lluvia|noche   sigues con lo tuyo hasta que llegue, pare de llover o anochezca;\n"
               "                         solo te para lo que pide respuesta (cuídame, ayuda, la asamblea, tu cuerpo, tu casa)\n"
               "  rutina <mañana|tarde|velada> <tarea> [en <lugar>]   algo tuyo que haces cada día a esa hora\n"
               "  rutina quitar <franja> · rutina   la quitas, o ves las que tienes\n"
               "  hacer <tarea> [en <lugar>]   cambias de tarea: " << activity_list() << "\n"
               "  ir <lugar>             vas a otro sitio y descansas allí: " << place_list() << "\n"
               "  descansar              descansas esta franja donde estás\n"
               "  hablar <persona> como-esta|ayuda|cuidame   con alguien que está contigo\n"
               "  no-comer · comer-poco  te saltas la comida siguiente o comes la mitad\n"
               "  secarse · aguantar     con la ropa mojada: volver a secarte antes de seguir, o aguantar\n"
               "  dormir · dormir-aqui · velar   cierra el día: donde duerme tu casa, al raso donde estás, o en vela\n"
               "                         (de día, «dormir» es echarte hasta mañana: primero te dice qué dejas)\n"
               "  casa · yo              lo que sabes de tu casa y de ti\n"
               "  dias <N>               vives N días siguiendo a tu casa, una línea por día\n"
               "  perseguir · encuentro  solo si encabezas la partida de un robo: salir ya, juntar gente o dejarlo,\n"
               "                         y qué haréis si los alcanzáis (P1100)\n"
               "  robos · acusar · ver-ganado · preguntar <robo> <vecino> · dejarlo   solo si encabezas la casa robada\n"
               "                         («ayuda robos»: los tres caminos para averiguar quién fue)\n"
               "  pedir <casa> [semanas] · pedir <casa> simiente <cultivo>   tu casa pide a una casa pariente\n"
               "  devolver <casa> [porcentaje] · perdonar <casa>   lo que tu casa debe a otra, o lo que otra le debe\n"
               "  mesa [<casa>]          las casas con las que puedes tratar, o lo tuyo y lo que vale para ellos\n"
               "  ofrecer <casa> <cuánto> <cosa> por <cuánto> <cosa> · tantear <casa> <cuánto> <cosa> por <cosa>\n"
               "                         cambiar con otra casa (kilos de grano o cabezas); «tantear» pregunta qué os darían\n"
               "  aceptar · rechazar     la contraoferta que te han hecho hoy\n"
               "  trueque                lo que se suele dar en el castro\n"  // M4 [→ IRIA]
            << (options_.details ? "  guardar · cargar · huella · fin\n" : "  guardar · cargar · fin\n");  // QA 0082 (6)
        return true;
    }
    if (command == "ayuda" || command == "?") {
        out << "Modo persona: vives el día de " << plain_name(led_) << " franja a franja.\n"
               "  seguir                 haces lo que se espera de ti y pasas a la franja siguiente\n"
               "  hacer <tarea> [en <lugar>]   cambias de tarea: " << activity_list() << "\n"
               "  ir <lugar>             vas a otro sitio y descansas allí: " << place_list() << "\n"
               "  descansar              descansas esta franja donde estás\n"
               "  hablar <persona> como-esta|ayuda|cuidame   con alguien que está contigo\n"
               "  no-comer · comer-poco  te saltas la comida siguiente o comes la mitad\n"
               "  secarse · aguantar     con la ropa mojada: volver a secarte antes de seguir, o aguantar\n"
               "  dormir · dormir-aqui · velar   cierra el día: donde duerme tu casa, al raso donde estás, o en vela\n"
               "  casa · yo              lo que sabes de tu casa y de ti\n"
               "  dias <N>               vives N días siguiendo la agenda, una línea por día\n"
               "  soltar                 vuelves al organizador (lo decidido para mañana queda dicho)\n"
            << (options_.details ? "  guardar · cargar · huella · fin   como en el organizador\n"
                                 : "  guardar · cargar · fin   como en el organizador\n");
        return true;
    }
    if (command == "seguir" && vida()) {
        // P1300: at night, «seguir» is «dormir» (the most used order does not stay in nothing).
        if (slot_ >= agenda_code::kSlots) return execute_person("dormir", rest, out);
        run(Run::kFollow, kNobody, out);
        return true;
    }
    if (command == "hasta-que-acabe" && vida()) {
        if (!in_slot()) return true;
        run(Run::kUntilDone, kNobody, out);
        return true;
    }
    if (command == "esperar" && vida()) {
        if (!in_slot()) return true;
        const std::string what = rest.empty() ? std::string() : folded(rest[0]);
        if (what == "lluvia") {
            run(Run::kWaitRain, kNobody, out);
        } else if (what == "noche") {
            run(Run::kWaitNight, kNobody, out);
        } else {
            std::vector<PersonId> found = rest.empty() ? std::vector<PersonId>{} : find_people(rest[0]);
            std::erase_if(found, [&](PersonId id) { return world_.people().all()[id - 1].home != castro_; });
            if (rest.empty()) {
                out << "Di a qué esperas: esperar <persona>, esperar lluvia (a que pare) o esperar noche.\n";
                return true;
            }
            if (found.empty()) {
                out << "No conozco a nadie que se llame «" << rest[0] << "» en Castrolandín.\n";
                return true;
            }
            if (found.size() > 1) {
                out << "Hay " << found.size() << " con ese nombre:";
                for (const PersonId id : found) out << " " << name_of(id);
                out << ". Di el número: esperar " << found.front() << ".\n";
                return true;
            }
            run(Run::kWaitPerson, found.front(), out);
        }
        return true;
    }
    if (command == "rutina" && vida()) {
        routine_command(rest, out);
        return true;
    }
    if (command == "soltar" && vida()) {
        out << "En «Una vida» no hay organizador: eres " << plain_name(led_) << " hasta el final.\n";
        return true;
    }
    if (command == "seguir") {
        // QA regalo B6: at night «seguir» is «dormir», as in Una vida (P1300), not the same night again.
        if (slot_ >= agenda_code::kSlots) return execute_person("dormir", rest, out);
        ++slot_;
        show_slot(out);
        return true;
    }
    if (command == "hacer") {
        if (!in_slot()) return true;
        if (rest.empty()) {
            out << "Di qué: hacer <tarea> [en <lugar>].\n";
            return true;
        }
        // Words for a task that the data names otherwise (QA of Uxía, 6): the
        // firewood and the water come with «acarrear»; fishing is at the river.
        const std::string word = folded(rest[0]);
        const std::string_view alias = word == "lena" || word == "agua" ? std::string_view("acarrear") : std::string_view(rest[0]);
        const std::optional<std::uint8_t> activity = find_activity(alias);
        if (!activity) {
            out << "No conozco la tarea «" << rest[0] << "». Las tareas: " << activity_list() << ".\n";
            return true;
        }
        std::optional<std::uint8_t> place;
        if (rest.size() < 3 && (word == "pescar" || word == "pesca")) place = find_place("rio");
        if (place) {
        } else if (rest.size() >= 3 && lower(rest[1]) == "en") {
            place = find_place(rest[2]);
            if (!place) {
                out << "No conozco el lugar «" << rest[2] << "». Los lugares: " << place_list() << ".\n";
                return true;
            }
        } else {
            // Where it is done this month, the place of the expected task first.
            const std::int32_t month = month_of(copy_->date().day_of_year);
            const SlotPlan* expected = copy_systems_.agenda->expected(led_, slot_);
            for (const ActivityVariant& v : data.activities[*activity].variants) {
                if (!v.active_in(month)) continue;
                if (!place || (expected != nullptr && v.place == expected->place)) place = v.place;
            }
            // Out of season: its usual place, so that the refusal says «en esta época no».
            if (!place && !data.activities[*activity].variants.empty()) place = data.activities[*activity].variants.front().place;
            if (!place) place = agenda_code::kHome;
        }
        set_slot(*activity, *place);
        return true;
    }
    if (command == "ir") {
        if (!in_slot()) return true;
        const std::optional<std::uint8_t> place = rest.empty() ? std::nullopt : find_place(rest[0]);
        if (!place) {
            out << "Di adónde: ir <lugar> (" << place_list() << ").\n";
            return true;
        }
        set_slot(agenda_code::kRest, *place);
        return true;
    }
    if (command == "descansar") {
        if (!in_slot()) return true;
        const SlotPlan* mine = copy_systems_.agenda->plan(led_, slot_);
        set_slot(agenda_code::kRest, mine != nullptr ? mine->place : agenda_code::kHome);
        return true;
    }
    if (command == "hablar") {
        if (!in_slot()) return true;
        if (rest.size() < 2) {
            out << "Di con quién y de qué: hablar <persona> como-esta|ayuda|cuidame.\n";
            return true;
        }
        // The name as the screen shows it is fine too (QA 3 of Uxía, 2): «hablar Albura [7] ayuda», «Albura[7]».
        std::string who_word(rest[0]);
        std::size_t topic_at = 1;
        const auto bracketed = [](std::string_view w) -> std::string {
            if (w.size() < 3 || w.front() != '[' || w.back() != ']') return {};
            const std::string_view inside = w.substr(1, w.size() - 2);
            return std::all_of(inside.begin(), inside.end(), [](char c) { return c >= '0' && c <= '9'; }) ? std::string(inside)
                                                                                                         : std::string();
        };
        if (const std::size_t open = who_word.find('['); open != std::string::npos && open > 0) {
            const std::string number = bracketed(std::string_view(who_word).substr(open));
            if (!number.empty()) who_word = number;
        } else if (rest.size() >= 3 && !bracketed(rest[1]).empty()) {
            who_word = bracketed(rest[1]);
            topic_at = 2;
        }
        if (rest.size() <= topic_at) {
            out << "Di con quién y de qué: hablar <persona> como-esta|ayuda|cuidame.\n";
            return true;
        }
        std::vector<PersonId> found = find_people(who_word);
        std::erase_if(found, [&](PersonId id) { return world_.people().all()[id - 1].home != castro_; });
        const std::string topic_word = lower(rest[topic_at]);
        const std::int64_t topic = topic_word == "como_esta" ? talk_code::kHowAreYou
                                   : topic_word == "ayuda"   ? talk_code::kHelp
                                   : topic_word == "cuidame" ? talk_code::kCareForMe
                                                             : 0;
        if (found.empty()) {
            out << "No conozco a nadie que se llame «" << who_word << "» en Castrolandín.\n";
            return true;
        }
        if (found.size() > 1) {
            out << "Hay " << found.size() << " con ese nombre:";
            for (const PersonId id : found) out << " " << name_of(id);
            out << ". Di el número: hablar " << found.front() << " " << rest[topic_at] << ".\n";
            return true;
        }
        if (topic == 0) {
            out << "De qué: como-esta, ayuda o cuidame.\n";
            return true;
        }
        const PersonId with = found.front();
        {
            // Only with someone who is with her now: said before spending the slot (QA 2 of Uxía).
            // The same as «Estás … con …»: same castro and place, and at home the same house (QA 3 of Uxía, 2).
            const SlotPlan* mine = copy_systems_.agenda->plan(led_, slot_);
            const SlotPlan* theirs = with != led_ ? copy_systems_.agenda->plan(with, slot_) : nullptr;
            const bool other_house = mine != nullptr && mine->place == agenda_code::kHome &&
                                     copy_systems_.agenda->household_of(with) != copy_systems_.agenda->household_of(led_);
            if (mine == nullptr || theirs == nullptr || mine->place != theirs->place || other_house) {
                out << plain_name(with) << " no está contigo ahora"
                    << (theirs != nullptr ? " (está " + place_words(theirs->place) + ")" : std::string()) << ".\n";
                return true;
            }
        }
        if (topic == talk_code::kHelp && slot_ + 1 < agenda_code::kSlots) {
            // Already doing the same thing, at the same place, in the slot the help is for (QA of Uxía, 6).
            const SlotPlan* mine = copy_systems_.agenda->plan(led_, slot_ + 1);
            const SlotPlan* theirs = copy_systems_.agenda->plan(with, slot_ + 1);
            if (mine != nullptr && theirs != nullptr && mine->activity == theirs->activity && mine->place == theirs->place &&
                mine->activity != agenda_code::kRest) {
                out << plain_name(with) << ": «Ya estamos en ello.»\n";
                return true;
            }
        }
        if (!decide(request(order_kind::kPersonTalk, with, topic, static_cast<std::int64_t>(slot_)), out)) return true;
        // The answer, as the copy lived it (§14: what is seen is what happens).
        const std::span<const Event> events = copy_->events().events();
        for (std::size_t i = events.size(); i > copy_events_from_; --i) {
            const Event& e = events[i - 1];
            if (e.subject != led_ || e.object != with) continue;
            if (e.kind == event_kind::kConversation) {
                const auto reaction = static_cast<std::uint8_t>(e.value >> 8);
                const NeedsSystem::PersonNeeds* n = needs_->person(with);
                const bool female = world_.people().all()[with - 1].sex == Sex::Female;
                if (reaction == talk_code::kAbsent) {
                    out << plain_name(with) << " no está contigo ahora.\n";
                } else {
                    out << plain_name(with) << ": «"
                        << (reaction == talk_code::kIll ? "No me encuentro bien."
                            : reaction == talk_code::kTired ? (female ? "Estoy cansada." : "Estoy cansado.")
                                                            : "Bien, aquí andamos.")
                        << "»";
                    if (n != nullptr) out << " (" << rest_words(n->rest, female) << ")";
                    out << "\n";
                }
                break;
            }
            if (e.kind == event_kind::kHelpAsked) {
                const auto why = static_cast<std::uint8_t>(e.value >> 8);
                static constexpr const char* kWhy[] = {"",
                                                       ": «No puedo: me toca una tarea de casa.»",
                                                       ": «No puedo más, de verdad.»",
                                                       " es demasiado joven para eso.",
                                                       " no está contigo ahora.",
                                                       ": «Hoy no, otro día.»",
                                                       ": «Ya es de noche; mañana será.»"};
                out << plain_name(with)
                    << ((e.value & 1) != 0 ? (topic == talk_code::kCareForMe ? ": «Me quedo contigo.»" : ": «Voy contigo.»")
                                           : kWhy[std::min<std::size_t>(why, 6)])
                    << "\n";
                break;
            }
        }
        return true;
    }
    if (command == "no-comer" || command == "comer-poco") {
        if (slot_ >= agenda_code::kSlots) {  // both meals of the day are over (QA of Uxía, 9)
            out << "Ya has cenado; mañana decides qué comes.\n";
            return true;
        }
        const std::int64_t meal = slot_ == agenda_code::kMorning ? 0 : 1;
        if (decide(request(order_kind::kPersonMeal, meal, command == "no-comer" ? 0 : 50, 0), out)) {
            out << (meal == 0 ? "El almuerzo" : "La cena") << (command == "no-comer" ? ": no comes." : ": comes la mitad.")
                << "\n";
        }
        return true;
    }
    if (command == "secarse" || command == "aguantar") {
        if (!in_slot()) return true;
        if (copy_systems_.needs->weather_today(*copy_).rain[slot_] == weather_code::kDry &&
            !copy_exposure_.wet_start[slot_]) {
            out << "Ahora no llueve y llevas la ropa seca: no hay nada que secar ni que aguantar.\n";
            return true;
        }
        if (decide(request(order_kind::kPersonWet, static_cast<std::int64_t>(slot_), command == "secarse" ? 0 : 1, 0), out)) {
            out << (command == "secarse" ? "Si llevas la ropa mojada, primero a secarte." : "Aguantas la ropa mojada.") << "\n";
        }
        return true;
    }
    if (command == "dormir" && vida() && slot_ < agenda_code::kSlots) {
        // In the day, «dormir» is lying down for the rest of the day (P589): the
        // first time it says what she leaves, the second it does it; only what
        // asks for an answer stops it.
        std::string left;
        std::vector<std::uint8_t> tasks;
        for (std::size_t s = slot_; s < agenda_code::kSlots; ++s) {
            const SlotPlan* p = copy_systems_.agenda->plan(led_, s);
            if (p == nullptr || p->activity == agenda_code::kRest) continue;
            // Q4-15: the evening of a visit is the visit, not «reunirse en casa».
            const LifeSystem::VisitDay& v = copy_systems_.life != nullptr ? copy_systems_.life->visit_today() : LifeSystem::VisitDay{};
            if (s == agenda_code::kEvening && v.day == copy_->days_elapsed() && v.target != kNobody && p->place == agenda_code::kHome &&
                data.activities[p->activity].id == "reunirse") {
                const PersonId head = house_head(v.target);
                left += std::string(left.empty() ? "" : " · ") +
                        (v.words == visit_words::kOne ? "ir a ver a " + said_name(v.target)
                         : head != kNobody            ? "ir a casa de los de " + said_name(head)
                                                      : std::string("ir a otra casa"));
                tasks.push_back(p->activity);
                continue;
            }
            left += (left.empty() ? "" : " · ") + lower_first(data.activities[p->activity].name) + " " + place_words(p->place);
            tasks.push_back(p->activity);
        }
        // QA 2 of the theft, point 2: with the party out, she cannot lie down (and nothing is said as done).
        for (std::size_t s = slot_; s < agenda_code::kSlots; ++s) {
            if (in_party(s)) {
                out << "Sales con los que van tras el ganado: hoy no puedes echarte.\n";
                return true;
            }
        }
        const std::int64_t mark = world_.days_elapsed() * 4 + static_cast<std::int64_t>(slot_);
        if (!left.empty() && sleep_warned_ != mark) {
            sleep_warned_ = mark;
            shown_expected_.insert(shown_expected_.end(), tasks.begin(), tasks.end());
            out << "Si te echas ahora, dejas: " << left << ". Repite «dormir» para echarte.\n";
            return true;
        }
        out << "Te echas a descansar hasta mañana.\n";
        run(Run::kSleep, kNobody, out);
        return true;
    }
    if (command == "dormir" || command == "dormir-aqui" || command == "velar") {
        const bool seen = slot_ == agenda_code::kSlots;
        if (command != "dormir") {
            if (!decide(request(order_kind::kPersonNight, command == "velar" ? 2 : 1, 0, 0), out)) return true;
        }
        slot_ = agenda_code::kSlots;
        visit_leaving_ = false;
        if (!seen) {
            show_night(out);
        } else if (command == "velar") {
            out << "Pasas la noche en vela.\n";  // the night was already told (QA of Uxía, 4)
        } else if (command == "dormir-aqui") {
            out << "Duermes al raso, donde estás.\n";
        }
        close_day(out, false);
        return true;
    }
    if (command == "casa") {
        show_home(out);
        return true;
    }
    if (command == "yo") {
        show_me(out);
        return true;
    }
    if (command == "responder") return talk_command(rest, out);
    if (vida() && (command == "pedir" || command == "devolver" || command == "perdonar")) {
        life_debt_command(command, rest, out);  // E2d (§16.6): 903, 904, 906
        return true;
    }
    if (vida() && (command == "ofrecer" || command == "tantear" || command == "aceptar" || command == "rechazar")) {
        table_command(command, rest, out);  // E3c (§17.7): 912, 913, 915
        return true;
    }
    if (vida() && command == "mesa") {
        show_table(rest, out);
        return true;
    }
    if (vida() && command == "trueque") {
        show_trade(out);  // M4 (QA mesa-fuera, §17.7): what is usually given, read only, as in El común
        return true;
    }
    if (vida() && (command == "perseguir" || command == "encuentro")) {
        lead_command(command, rest, out);  // P1100: only if she leads the party
        return true;
    }
    if (vida() && (command == "robos" || command == "acusar" || command == "ver-ganado" || command == "ver_ganado" ||
                   command == "preguntar" || command == "dejarlo")) {
        theft_command(command == "ver_ganado" ? std::string("ver-ganado") : command, rest, out);  // P1449
        return true;
    }
    if (vida() && (command == "ir-a-por" || command == "ir_a_por")) {
        raid_command(rest, out);  // P1412: not of Una vida (it says why)
        return true;
    }
    if (vida() && command == "robo-forzado" && options_.details) {
        theft_test_hook(rest, out);  // P1438, also in Una vida (P1449: the case of your house)
        return true;
    }
    if (command == "sabes") {
        show_known(out);
        return true;
    }
    if (command == "dias") {
        const std::optional<std::int64_t> n = rest.empty() ? std::optional<std::int64_t>(1) : number(rest[0]);
        if (!n || *n < 1 || *n > kMaxStep) {
            out << "Di cuántos días: de 1 a " << kMaxStep << ".\n";
            return true;
        }
        for (std::int64_t d = 0; d < *n && led_ != kNobody; ++d) {
            const NeedsSystem::PersonNeeds* before = needs_->person(led_);
            const bool female = world_.people().all()[led_ - 1].sex == Sex::Female;
            const std::string date = format_date_es(date_from_days(world_.config().start_year, world_.days_elapsed() + 1));
            const PersonId house_before = agenda_->household_of(led_);  // a wedding can split it (QA regalo B3)
            close_day(out, true);
            if (led_ == kNobody) break;
            out << "  " << date << ": " << agenda_slot(led_, 0) << " | " << agenda_slot(led_, 1) << " | "
                << agenda_slot(led_, 2) << "; acabas " << rest_words(needs_->person(led_)->evening_level, female) << "\n";
            (void)before;
            if (lead_stop_today()) {  // P1100: a theft tonight whose party she leads
                out << lead_cut_words() << "\n";
                break;
            }
            // QA regalo B3: the night of the day not lived says who of hers left by a wedding.
            if (night_told_day_ != world_.days_elapsed()) {
                for (const std::string& line : wedding_night_lines(world_, weddings_, agenda_, house_before)) out << "  " << line << "\n";
            }
            if (d + 1 < *n) {  // P1627: the dawn of a death of hers stops the days
                const std::string cut = dawn_death_cut();
                if (!cut.empty()) {
                    out << "(Se corta el tiempo: " << cut << ".)\n";
                    break;
                }
                // QA regalo B3: and the dawn of a wedding of her house (also with «llevar»).
                if (const std::string wedding = wedding_dawn_cut(); !wedding.empty()) {
                    out << "(Se corta el tiempo: " << wedding << ".)\n";
                    break;
                }
            }
        }
        if (led_ != kNobody && rebuild_copy()) show_slot(out);
        return true;
    }
    if (command == "soltar") {
        release_person(out);
        return true;
    }
    if (vida()) {
        static constexpr const char* kOrganiser[] = {"proponer", "sondear", "orden", "ordenes", "mis-ordenes", "asamblea",
                                                     "gente", "agenda", "oficios", "obras", "obra", "hoy", "parte",
                                                     "sugerir-obra", "prioridad", "dirige", "pausar", "seguir-obra",
                                                     "dejar", "llevar", "dia", "semana", "estacion", "zona", "zonas", "encargo",
                                                     "quemar", "no-quemar", "abrir-senda"};  // P1012
        if (command == "monte") {  // P1012 (Iria): until M2b
            out << "Cómo está el monte, lo sabrás cuando vayas.\n";
            return true;
        }
        for (const char* word : kOrganiser) {
            if (command == word) {
                out << "En «Una vida» no hay organizador: solo ves y haces lo que " << plain_name(led_)
                    << " («casa», «yo», o hablar con la gente). Para pasar días, «dias <N>».\n";
                return true;
            }
        }
    }
    out << "No entiendo «" << command << "» en el modo persona. Escribe «ayuda».\n";
    return true;
}

// ---------------------------------------------------------------- Una vida (ADR 0053)

std::vector<PersonId> TextGame::who_cards() const {
    if (!relay_.empty()) return relay_;  // P1191: the circle of the relay
    // Three people of different houses (P476, provisional): the head of the
    // largest house, a grown woman who is not a head, and a youth.
    std::vector<PersonId> pool;
    for (const PersonId id : world_.people().living()) {
        if (life_->can_lead(world_, id)) pool.push_back(id);
    }
    std::vector<PersonId> chosen;
    std::vector<PersonId> houses;
    const auto age = [&](PersonId id) { return People::age_years(world_.people().all()[id - 1], world_.days_elapsed()); };
    const auto house = [&](PersonId id) { return agenda_->household_of(id); };
    const auto free_house = [&](PersonId id) { return std::find(houses.begin(), houses.end(), house(id)) == houses.end(); };
    const auto take = [&](PersonId id) {
        chosen.push_back(id);
        houses.push_back(house(id));
    };
    // 1. The head of the largest house.
    PersonId best = kNobody;
    std::size_t best_size = 0;
    for (const PersonId id : pool) {
        if (house_head(id) != id) continue;
        std::size_t size = 0;
        for (const PersonId other : world_.people().living()) size += house(other) == house(id) ? 1U : 0U;
        if (size > best_size) {
            best = id;
            best_size = size;
        }
    }
    if (best != kNobody) take(best);
    // 2. The oldest woman of 16 to 45 who is not a head, of another house.
    best = kNobody;
    for (const PersonId id : pool) {
        const Person& p = world_.people().all()[id - 1];
        if (p.sex != Sex::Female || house_head(id) == id || !free_house(id) || age(id) < 16 || age(id) > 45) continue;
        if (best == kNobody || age(id) > age(best)) best = id;
    }
    if (best != kNobody) take(best);
    // 3. The oldest youth of 12 to 19, of a third house.
    best = kNobody;
    for (const PersonId id : pool) {
        if (!free_house(id) || age(id) > 19) continue;
        if (best == kNobody || age(id) > age(best)) best = id;
    }
    if (best != kNobody) take(best);
    // Whoever is left, if a castro is too small for three different houses.
    for (const PersonId id : pool) {
        if (chosen.size() >= 3) break;
        if (std::find(chosen.begin(), chosen.end(), id) == chosen.end()) take(id);
    }
    return chosen;
}

void TextGame::show_cards(std::ostream& out, bool all) {
    if (all) {
        out << "Toda la gente de " << settlement_name(castro_) << ", casa por casa (eliges con «llevar <nombre o número>»):\n";
        std::vector<PersonId> heads;
        for (const PersonId id : world_.people().living()) {
            if (world_.people().all()[id - 1].home != castro_) continue;
            const PersonId head = house_head(id);
            if (std::find(heads.begin(), heads.end(), head) == heads.end()) heads.push_back(head);
        }
        for (const PersonId head : heads) {
            std::string grown;
            std::string young;
            for (const PersonId id : world_.people().living()) {
                if (world_.people().all()[id - 1].home != castro_ || house_head(id) != head) continue;
                const std::int64_t age = People::age_years(world_.people().all()[id - 1], world_.days_elapsed());
                std::string& list = life_->can_lead(world_, id) ? grown : young;
                list += (list.empty() ? "" : ", ") + name_of(id) + " " + std::to_string(age);
            }
            out << "  Casa de " << plain_name(head) << ": " << (grown.empty() ? "nadie de 12 años o más" : grown)
                << (young.empty() ? "" : "  · menores de 12, aún no: " + young) << "\n";
        }
        return;
    }
    out << "¿QUIÉN ERES?\n";
    const std::size_t count = who_cards().size();
    for (std::size_t i = 0; i < count; ++i) out << card_text(i) << "\n";
    out << "No se elige: su edad, su familia, su salud ni su casa.\n"
           "> elegir 1|2|3 · ver-todos · llevar <nombre o número> · fin\n";
}

// One card of «¿QUIÉN ERES?» (P476): its two lines, without the last newline (block 5 reads it).
std::string TextGame::card_text(std::size_t index) const {
    const std::vector<PersonId> chosen = who_cards();
    if (index >= chosen.size()) return {};
    const PersonId id = chosen[index];
    const Person& p = world_.people().all()[id - 1];
    const bool female = p.sex == Sex::Female;
    std::string skill;
    if (skills_ != nullptr && skills_->enabled_for(castro_)) {
        // P1313: what she stands out in against the other cards (her level minus the best of
        // theirs), not the same skill for all three; a tie goes to her own higher level.
        std::int32_t best_gap = 0;
        std::int32_t best_level = 0;
        for (std::size_t k = 0; k < skills_->data().skills.size(); ++k) {
            const std::int32_t level = skills_->level(id, k);
            if (level <= 0) continue;
            std::int32_t others = 0;
            for (const PersonId o : chosen) {
                if (o != id) others = std::max(others, skills_->level(o, k));
            }
            const std::int32_t gap = level - others;
            if (skill.empty() || gap > best_gap || (gap == best_gap && level > best_level)) {
                best_gap = gap;
                best_level = level;
                skill = lower_first(skills_->data().skills[k].name);
            }
        }
    }
    const PersonId head = house_head(id);
    return "  " + std::to_string(index + 1) + ". " + name_of(id) + ", " + (female ? "mujer" : "hombre") + " de " +
           std::to_string(People::age_years(p, world_.days_elapsed())) + " años · " +
           (head == id ? std::string("cabeza de su casa") : "de la casa de " + plain_name(head)) +
           (skill.empty() ? std::string() : " · destaca en " + skill) + "\n" + "     " + "Su casa duerme " + sleeps_text(id) +
           "; " + house_state_text(id) + ".";
}

// Who came up in a slot, as the slot says it (P474, P501, P547).
std::string TextGame::approach_line(const LifeSystem::Approach& a) const {
    return a.cuts                                   ? approach_words(a)
           : a.motive == approach_code::kHowAreYou ? "Al pasar, " + name_of(a.who) + " te pregunta cómo estás."
           : a.motive == approach_code::kChat      ? with_stop(chat_phrase(a))
                                                   : approach_words(a);
}

bool TextGame::execute_choose(const std::string& command, std::span<const std::string_view> rest, std::ostream& out) {
    if (command == "ver-todos" || command == "todos") {
        show_cards(out, true);
        return true;
    }
    if (command == "llevar") {
        take_person(rest, out);
        return true;
    }
    std::optional<std::int64_t> pick = number(command);
    if (command == "elegir") pick = rest.empty() ? std::nullopt : number(rest[0]);
    if (pick) {
        const std::vector<PersonId> chosen = who_cards();
        if (*pick < 1 || static_cast<std::size_t>(*pick) > chosen.size()) {
            out << "Elige una de las tarjetas: 1 a " << chosen.size() << ".\n";
            return true;
        }
        const std::string who = std::to_string(chosen[static_cast<std::size_t>(*pick) - 1]);
        const std::string_view word = who;
        take_person(std::span<const std::string_view>(&word, 1), out);
        return true;
    }
    if (command == "ayuda" || command == "?") {
        out << "Primero, quién eres: «elegir 1», «elegir 2» o «elegir 3» (las tarjetas), «ver-todos» para ver a toda la"
               " gente por casas, o «llevar <nombre o número>» para alguien de 12 años o más.\n";
        return true;
    }
    out << "Primero elige quién eres: elegir 1|2|3, ver-todos o llevar <nombre o número>.\n";
    return true;
}

std::vector<TimeCut> TextGame::cuts_in(std::size_t slot) const {
    std::vector<TimeCut> cuts;
    if (!vida() || copy_ == nullptr || copy_systems_.life == nullptr || led_ == kNobody) return cuts;
    DayStart start;
    start.levels = copy_levels_;
    start.exposure = copy_exposure_;
    start.hunger_days = food_ != nullptr ? food_->hunger_of(led_) : 0;
    const NeedsSystem::PersonNeeds* n = needs_ != nullptr ? needs_->person(led_) : nullptr;
    start.health = n != nullptr ? n->health : needs_code::kHealthy;
    const PersonId house = agenda_->household_of(led_);
    for (const PersonId id : world_.people().living()) {
        if (id != led_ && house != kNobody && agenda_->household_of(id) == house) start.housemates.push_back(id);
    }
    for (const TimeCut& c : copy_systems_.life->life_cuts(*copy_, start)) {
        if (c.slot == slot) cuts.push_back(c);
    }
    // P946 (ADR 0063 §18.9): a house that talks of leaving because of hers
    // cuts the night, like a fight of her house (P806).
    if (slot == agenda_code::kSlots - 1 && copy_systems_.conflicts != nullptr) {
        for (const LeaveWarning& w : copy_systems_.conflicts->leave_warnings()) {
            if (w.day != copy_->days_elapsed()) continue;
            bool hers = std::binary_search(w.others.begin(), w.others.end(), led_);
            for (const PersonId q : start.housemates) hers = hers || std::binary_search(w.others.begin(), w.others.end(), q);
            if (!hers) continue;
            TimeCut& t = cuts.emplace_back();
            t.slot = static_cast<std::uint8_t>(slot);
            t.kind = cut_code::kConflict;
            t.detail = cut_conflict::kLeaveWarning;
            t.who = w.members.front();
        }
    }
    // P1449 (P1441): what is known of the theft against her house cuts the night, as in El común.
    if (slot == agenda_code::kSlots - 1 && copy_systems_.conflicts != nullptr && copy_systems_.conflicts->defence_on() && house != kNobody) {
        for (const CaseStop& stop : case_stops(*copy_systems_.conflicts, *copy_, copy_->days_elapsed())) {
            const TheftCase* k = copy_systems_.conflicts->theft_case(stop.number);
            if (k == nullptr || agenda_->household_of(k->house) != house) continue;
            TimeCut& t = cuts.emplace_back();
            t.slot = static_cast<std::uint8_t>(slot);
            t.kind = cut_code::kConflict;
            t.detail = cut_conflict::kTheftCase;
            t.who = stop.number;
        }
    }
    // M1c (ADR 0075, §10.8): the fire of a burn of her castro escaped, the night it is told.
    if (slot == agenda_code::kSlots - 1) {
        const std::int64_t day = copy_->days_elapsed();
        const std::span<const Person> all = copy_->people().all();
        for (const Event& e : copy_->events().between(day, day)) {
            if (e.kind != event_kind::kFireEscape || e.subject == kNobody || e.subject > all.size() || all[e.subject - 1].home != castro_) continue;
            TimeCut& t = cuts.emplace_back();
            t.slot = static_cast<std::uint8_t>(slot);
            t.kind = cut_code::kFireEscape;
            t.who = e.subject;
            break;
        }
    }
    return cuts;
}

std::string TextGame::cut_words(const TimeCut& c) const {
    const bool female = led_ != kNobody && world_.people().all()[led_ - 1].sex == Sex::Female;
    const auto who = [&]() { return plain_name(static_cast<PersonId>(c.who)); };
    switch (c.kind) {
        case cut_code::kApproach: return name_of(static_cast<PersonId>(c.who)) + " viene a hablarte";
        case cut_code::kBody:
            switch (c.detail) {
                case cut_body::kVeryTired: return female ? "estás muy cansada" : "estás muy cansado";
                case cut_body::kExhausted: return female ? "estás agotada" : "estás agotado";
                case cut_body::kHungry: return "el hambre aprieta";
                case cut_body::kSoaked: return female ? "te estás empapando" : "te estás empapando";
                case cut_body::kIll: return female ? "amaneces enferma" : "amaneces enfermo";
                default: return "tu cuerpo";
            }
        case cut_code::kStorm: return "empieza a llover fuerte";
        case cut_code::kHouse:
            if (c.detail == cut_house::kBirth) {
                // P1286 (Iria §13.3): the cut is when the pains come.
                const World& w = copy_ != nullptr ? *copy_ : world_;
                const PersonId mother = c.who >= 1 && c.who <= w.people().size() ? w.people().all()[c.who - 1].mother : kNobody;
                if (mother == led_) return "te vienen los dolores";
                if (mother != kNobody) return plain_name(mother) + " se pone de parto";
            }
            return c.detail == cut_house::kBirth ? "en tu casa nace " + who()
                   : c.detail == cut_house::kDeath ? own_death_cut_words(static_cast<PersonId>(c.who))  // P1594 (Iria, 26-12)
                   : c.detail == cut_house::kKinDeath ? "ha muerto " + mourned_name(static_cast<PersonId>(c.who))  // P1627
                                                   : "en tu casa, " + who() + " ha caído con calentura";
        case cut_code::kAssembly: return "hoy es la asamblea: suena el cuerno";
        case cut_code::kTaskDone: {
            const std::string work = work_label(static_cast<WorkId>(c.who));
            return work.rfind("el ", 0) == 0 ? "se acaba una tarea del " + work.substr(3) : "se acaba una tarea de " + work;
        }
        case cut_code::kDeath: return "ha muerto " + name_of(static_cast<PersonId>(c.who));
        case cut_code::kChestIll: return name_of(static_cast<PersonId>(c.who)) + " tiene mal de pecho";
        case cut_code::kAssemblyEve: return "mañana es la asamblea";
        // P806 (Antía's words, for Iria): a fight of her house, her house set aside.
        case cut_code::kConflict:
            if (c.detail == cut_conflict::kTheftCase) return "se sabe más del robo de tu casa";  // P1449 (Iria §21.9.2)
            if (c.detail == cut_conflict::kLeaveWarning) {  // P946 (Antía's words, for Iria)
                return "en " + conflict_house(static_cast<PersonId>(c.who)) + " hablan de irse por lo de tu casa";
            }
            return c.detail == cut_conflict::kFight ? "tu casa ha acabado a golpes con otra"
                                                    : "las demás casas dejan aparte a tu casa";
        // P966: the dawn of a promise whose task of her house changed (the line itself, dawn_lines).
        case cut_code::kPromiseTask: return "tu casa cuenta hoy contigo para otra cosa";
        case cut_code::kVisit: return "vas a casa de los de " + said_name(house_head(static_cast<PersonId>(c.who)));
        case cut_code::kFireEscape:  // M1c, P1004, P1005 (Iria §10.19)
        case cut_code::kBurnEve: return mountain_cut_words(c);
        case cut_code::kFoodLow: {
            // P1536, P1531 ([→ IRIA]): in «escasez» and it does not reach the harvest, with the order beside it.
            const auto house = static_cast<PersonId>(c.who);
            if (c.detail == 3) return tidy_commas(hunger_cut_words(house));  // P1861: the long hunger
            const std::string hint = food_hint(house);
            return tidy_commas("la casa de " + head_name_mid(house_head(house)) + " está en escasez y no le llega la comida hasta " +
                               harvest_words(world_.days_elapsed()) + (hint.empty() ? std::string() : ": " + hint));
        }
        case cut_code::kSeedLow: {
            // P1538 (Iria, §17.15 3).
            static constexpr const char* kCropWord[food_code::kCrops] = {"escanda", "cebada", "mijo", "panizo", "habas"};
            const auto house = static_cast<PersonId>(c.who);
            const std::size_t crop = c.detail < food_code::kCrops ? c.detail : 0;
            const std::string hint = food_hint(house, crop);
            std::string words = "a la casa de " + head_name_mid(house_head(house)) + " no le llega la simiente de " + kCropWord[crop] + ".";
            if (!hint.empty()) words += " " + hint;
            if (!words.empty() && words.back() == '.') words.pop_back();  // the cut puts its own stop
            return words;
        }
        default: return "algo pasa";
    }
}

// The words of a chat without a topic (P588; chat_code, drawn by the core), without the final stop.
std::string TextGame::chat_phrase(const LifeSystem::Approach& a) const {
    const std::string n = name_of(a.who);
    if (a.detail == chat_code::kTopic && copy_systems_.life != nullptr) {
        // M2: the chat with a topic, with its answers if it cuts.
        const std::span<const LifeSystem::TalkLine> talks = copy_systems_.life->talks();
        for (std::size_t i = 0; i < talks.size(); ++i) {
            if (talks[i].slot == a.slot) {
                std::string words = talk_words(talks[i], i, a.cuts);
                if (!words.empty() && words.back() == '.') words.pop_back();
                return words;
            }
        }
    }
    if (a.detail == chat_code::kVisitThanks) {
        if (std::string words = visit_thanks_words(a); !words.empty()) return words;  // P1049
    }
    if (a.detail == chat_code::kVisitor) {  // P1175: the arrival and their company line
        std::string words;
        for (const std::string& line : visitor_lines()) words += (words.empty() ? "" : " ") + line;
        if (!words.empty()) return words;
        return n + " viene a verte";
    }
    if (a.detail >= chat_code::kRepaid) {  // E2d (§20): what is given back or forgiven
        if (std::string words = debt_company_words(a); !words.empty()) return words;
    }
    if (a.detail == chat_code::kThanks && copy_systems_.life != nullptr && copy_systems_.life->data().talk) {
        // P952: the thanks for a promise kept, a company line.
        const std::vector<std::string>& thanks = copy_systems_.life->data().talk->rhythm.thanks;
        if (!thanks.empty()) {
            return "Al pasar, " + n + " te dice: «" + thanks[(static_cast<std::size_t>(copy_->days_elapsed()) + a.who) % thanks.size()] + "»";
        }
    }
    switch (a.detail) {
        case chat_code::kWorking: return n + " se pone a tu lado y charláis mientras trabajáis";
        case chat_code::kWeather: return n + " se para contigo a hablar del tiempo";
        case chat_code::kRoad: return n + " te cuenta lo que ha visto por el camino";
        case chat_code::kYours: return n + " te pregunta por los tuyos";
        case chat_code::kStays: return n + " se queda un rato contigo";
        case chat_code::kHearth: return n + " se sienta contigo junto al fuego";
        case chat_code::kPokes: return n + " te habla mientras atiza el fuego";
        case chat_code::kBedtime: return n + " se queda contigo un rato antes de dormir";
        default: return "Se te acerca " + n + " a charlar un rato";
    }
}

std::string TextGame::approach_words(const LifeSystem::Approach& a) const {
    const AgendaData& data = agenda_->data();
    const PersonId who = a.who;
    std::string text = "Se te acerca " + name_of(who);
    switch (a.motive) {
        case approach_code::kCareForMe: {
            // P590: at dawn, before going out; nobody in bed «se te acerca».
            std::string far;
            const SlotPlan* expected = copy_systems_.agenda->expected(led_, agenda_code::kMorning);
            if (expected != nullptr && expected->place < data.places.size() && !data.places[expected->place].near_home) {
                std::string where = place_words(expected->place);
                if (where.rfind("en ", 0) == 0) where = where.substr(3);
                far = "dejarías " + where + "; ";
            }
            return "Antes de salir, " + name_of(who) + " te llama desde el lecho: «Quédate hoy conmigo.» (" + far +
                   "para quedarte: hacer cuidar en casa)";
        }
        case approach_code::kAssembly: return text + ": «Mañana se juntan las casas; no faltes.»";
        case approach_code::kHowAreYou: {
            // P1285: her pregnancy (Iria, como_esta_embarazo_casa and _fuera).
            if (a.detail == how_code::kExpecting) return text + ": " + expecting_how_line(a);
            // P547: ill or a recent catarro, or only very tired.
            if (a.detail != how_code::kWornOut) return text + ": «¿Cómo estás? Te hemos visto mal.»";
            const bool female = world_.people().all()[led_ - 1].sex == Sex::Female;
            return text + (female ? ": «¿Cómo estás? Se te ve rendida.»" : ": «¿Cómo estás? Se te ve rendido.»");
        }
        case approach_code::kFood: {
            // P972: three answers, none promises grain (giving food from house to house comes with trade).
            const std::string answers = food_answers_words();
            return text + ", de la casa de " + plain_name(house_head(who)) + ": «Nos queda poca comida. ¿Podéis darnos algo?»" +
                   (answers.empty() ? std::string(" (dar comida de casa a casa llegará con el comercio)") : "\n " + answers);
        }
        case approach_code::kLend: return lend_words(a);  // E2d (§16.6, P1279)
        case approach_code::kTrade: return trade_offer_words(a);  // E3c (§17.7, P1133)
        case approach_code::kHelp: {
            // P546: whoever is with her asks her to change to their task here, now.
            const SlotPlan* theirs = copy_systems_.agenda->plan(who, a.slot);
            if (theirs == nullptr || a.detail >= data.activities.size()) return text + ": «¿Me echas una mano?»";
            const Activity& act = data.activities[a.detail];
            return text + ": «¿Me echas una mano con " + lower_first(act.name) + "?» (hacer " + typed_word(act.id, act.name) +
                   " en " + typed_word(data.places[theirs->place].id, data.places[theirs->place].name) + ")";
        }
        case approach_code::kChat: {
            // A quoted phrase already ends in its own stop («…cabeza.»), QA 1 of M2 Q11.
            return with_stop(chat_phrase(a));
        }
        default: return text + ".";
    }
}

void TextGame::run(Run how, PersonId whom, std::ostream& out) {
    const AgendaData& data = agenda_->data();
    const SlotPlan* now = copy_systems_.agenda->plan(led_, slot_);
    if (now == nullptr) {
        if (copy_->people().all()[led_ - 1].is_dead()) {
            close_day(out, false);  // E2: the day of her death
            return;
        }
        out << "Hoy no tienes nada que hacer.\n";
        return;
    }
    const std::uint8_t activity = now->activity;
    const std::uint8_t place = now->place;
    const auto order = [&](std::size_t slot, std::uint8_t a, std::uint8_t p) {
        OrderRequest r;
        r.day = world_.days_elapsed() + 1;
        r.kind = order_kind::kPersonSlot;
        r.target = led_;
        r.params = {static_cast<std::int64_t>(slot), a, p, 0};
        return r;
    };
    const bool waiting = how == Run::kWaitPerson || how == Run::kWaitRain || how == Run::kWaitNight || how == Run::kSleep;
    // P1166: at the cut before leaving for a visit, going on is leaving: the evening in the visited
    // house (who is there, the thanks, the chats) comes now and the time stops there. Lying down
    // is staying at home (she never left).
    const bool leaving = visit_leaving_ && slot_ == agenda_code::kEvening;
    visit_leaving_ = false;
    if (leaving && how != Run::kSleep) {
        show_slot(out);
        return;
    }
    stats_.waits += waiting ? 1 : 0;
    if (how == Run::kWaitRain && copy_systems_.needs->weather_today(*copy_).rain[slot_] == weather_code::kDry) {
        out << "Ahora no llueve.\n";  // nothing to wait for: the slot is not spent (QA of Uxía, 2)
        return;
    }
    if (how == Run::kUntilDone && activity == agenda_code::kRest) {
        out << "No tienes ninguna tarea entre manos («seguir» hace lo que espera tu casa).\n";
        return;
    }
    // P589: waiting is letting the time pass doing what is yours (nothing turns
    // into «descansar»); lying down («dormir» by day) is resting at home from now.
    if (how == Run::kSleep && (activity != agenda_code::kRest || place != agenda_code::kHome)) {
        OrderRequest lie = order(slot_, agenda_code::kRest, agenda_code::kHome);
        lie.params[3] = leaving ? 0 : order_kind::kPersonSlotInSlot;  // Q15: this slot is being lived (P1166: not yet left)
        if (!decide(lie, out)) return;
    }
    // While waiting or lying down, only what asks for an answer stops the time
    // (cuídame, ayuda, the assembly, her body, her house); the rest is said in passing.
    const auto answers = [&](const TimeCut& c) {
        if (!waiting) return true;
        if (c.kind == cut_code::kApproach) {
            return c.detail == approach_code::kCareForMe || c.detail == approach_code::kHelp ||
                   c.detail == approach_code::kAssembly;
        }
        return c.kind == cut_code::kBody || c.kind == cut_code::kHouse || c.kind == cut_code::kAssembly ||
               c.kind == cut_code::kConflict || c.kind == cut_code::kVisit;  // P1166: leaving asks
    };
    if (how == Run::kWaitPerson) {
        const SlotPlan* theirs = copy_systems_.agenda->plan(whom, slot_);
        if (theirs != nullptr && theirs->place == place) {
            out << plain_name(whom) << " ya está contigo.\n";
            show_slot(out);
            return;
        }
    }
    while (true) {
        const std::size_t next = slot_ + 1;
        if (next >= agenda_code::kSlots) {
            slot_ = agenda_code::kSlots;
            visit_leaving_ = false;
            out << "(Anochece.)\n";
            show_night(out);
            return;
        }
        if (how == Run::kUntilDone) {
            const std::uint8_t why = copy_systems_.agenda->check_slot(*copy_, led_, next, activity, place);
            if (why != slot_check::kOk) {
                slot_ = next;
                out << "(Se acaba lo de " << lower_first(data.activities[activity].name) << ": "
                    << lower_first(slot_refusal_words(why, activity, place)) << ")\n";
                show_slot(out);
                return;
            }
            const SlotPlan* expected = copy_systems_.agenda->plan(led_, next);
            if ((expected == nullptr || expected->activity != activity || expected->place != place) &&
                !decide(order(next, activity, place), out)) {
                return;
            }
        } else if (how == Run::kSleep) {
            const SlotPlan* expected = copy_systems_.agenda->plan(led_, next);
            if ((expected == nullptr || expected->activity != agenda_code::kRest || expected->place != agenda_code::kHome) &&
                !decide(order(next, agenda_code::kRest, agenda_code::kHome), out)) {
                return;
            }
        }
        slot_ = next;
        std::vector<TimeCut> cuts = cuts_in(slot_);
        std::erase_if(cuts, [&](const TimeCut& c) { return !answers(c); });
        if (!cuts.empty()) {
            if (waiting && cuts.front().kind == cut_code::kApproach && cuts.front().detail == approach_code::kChat) {
                ++stats_.chat_cuts_waiting;
            }
            // P1166: the evening of a visit stops before leaving (the cut is its own line).
            if (slot_ == agenda_code::kEvening &&
                std::any_of(cuts.begin(), cuts.end(), [](const TimeCut& c) { return c.kind == cut_code::kVisit; })) {
                visit_leaving_ = true;
                view_cut_ = true;  // block 5: a cut without words of its own (the view says where she goes)
                view_why_ = *std::find_if(cuts.begin(), cuts.end(), [](const TimeCut& c) { return c.kind == cut_code::kVisit; });
                show_slot(out);
                return;
            }
            view_cut_words_ = cut_words(cuts.front());
            out << "(Se corta el tiempo: " << view_cut_words_ << ".)\n";
            view_cut_ = true;
            view_why_ = cuts.front();
            show_slot(out);
            return;
        }
        const DayWeather& w = copy_systems_.needs->weather_today(*copy_);
        const SlotPlan* mine = copy_systems_.agenda->plan(led_, slot_);
        if (how == Run::kWaitPerson) {
            const SlotPlan* theirs = copy_systems_.agenda->plan(whom, slot_);
            if (theirs != nullptr && mine != nullptr && theirs->place == mine->place) {
                out << "(Llega " << plain_name(whom) << ".)\n";
                show_slot(out);
                return;
            }
        }
        if (how == Run::kWaitRain && w.rain[slot_] == weather_code::kDry) {
            out << "(Ha dejado de llover.)\n";
            show_slot(out);
            return;
        }
        // Whoever does not cut is said in passing, in the same line (P501, P589).
        std::string passing;
        if (copy_systems_.life != nullptr && copy_systems_.life->today_day() == copy_->days_elapsed()) {
            for (const LifeSystem::Approach& a : copy_systems_.life->today()) {
                if (a.slot != slot_) continue;
                if (how == Run::kSleep && a.motive == approach_code::kChat) continue;  // she is lying down (QA 4 of Uxía, 3)
                // «; al pasar» in lower case after the semicolon (QA 1 of M2, Q11).
                const std::string chat = a.motive == approach_code::kChat ? chat_phrase(a) : std::string();
                // Q4-13: «; viene Toutonus…» too (the visit that comes).
                // Never a name: «; deocena viene a verte» (the visitor's own line starts with her name).
                const std::string who_name = name_of(a.who);
                const bool starts_name = !who_name.empty() && chat.rfind(who_name, 0) == 0;
                const bool lower =
                    !starts_name && (a.detail <= chat_code::kComes || a.detail == chat_code::kVisitor || chat.rfind("Al pasar", 0) == 0);
                passing += a.motive == approach_code::kChat      ? "; " + (lower ? lower_first(chat) : chat)
                           : a.motive == approach_code::kHowAreYou ? "; al pasar, " + name_of(a.who) + " te pregunta cómo estás"
                           : a.motive == approach_code::kFood ? "; " + name_of(a.who) + " viene a pedir comida para su casa"
                                                                : std::string();
            }
        }
        // What was expected of her in this slot and she leaves (P591): said, so the night's parte is no surprise.
        std::string leaves;
        const SlotPlan* expected = copy_systems_.agenda->expected(led_, slot_);
        if (expected != nullptr && mine != nullptr && expected->activity != agenda_code::kRest &&
            (expected->activity != mine->activity || expected->place != mine->place)) {
            leaves = " (dejas " + lower_first(data.activities[expected->activity].name) + ")";
            shown_expected_.push_back(expected->activity);
        }
        static constexpr const char* kRainWords[] = {"", ", con orballo", ", con lluvia", ", con lluvia fuerte"};
        // P1300: «Velada: …, sin novedad.» does not come (the night says what she did).
        if (slot_ == agenda_code::kEvening && passing.empty() && leaves.empty() && mine != nullptr &&
            mine->activity != chase_activity()) {
            continue;
        }
        out << "  " << kSlotTitle[slot_] << ": "
            << (mine != nullptr ? lower_first(slot_activity_name(led_, slot_, mine->activity)) +
                                      (slot_place_words(led_, slot_, *mine).empty() ? "" : " " + slot_place_words(led_, slot_, *mine))
                                : std::string("nada"))
            << leaves << kRainWords[w.rain[slot_]]
            << (!passing.empty() ? with_stop(passing) + "\n"
                : (mine != nullptr && mine->activity == chase_activity()) || slot_ == agenda_code::kEvening || birth_quiet()
                    ? std::string(".\n")  // E17: what happens is told at night; P1300: the evening, without «sin novedad»
                    : std::string(", sin novedad.\n"));
    }
}

void TextGame::routine_command(std::span<const std::string_view> rest, std::ostream& out) {
    const AgendaData& data = agenda_->data();
    static constexpr const char* kSlotWords[] = {"manana", "tarde", "velada"};
    const auto slot_of = [&](std::string_view word) -> std::optional<std::size_t> {
        const std::string w = folded(word);
        for (std::size_t s = 0; s < agenda_code::kSlots; ++s) {
            if (w == kSlotWords[s]) return s;
        }
        return std::nullopt;
    };
    const auto request = [&](std::int64_t slot, std::int64_t activity, std::int64_t place, std::int64_t remove) {
        OrderRequest r;
        r.day = world_.days_elapsed() + 1;
        r.kind = order_kind::kPersonRoutine;
        r.target = led_;
        r.params = {slot, activity, place, remove};
        return r;
    };
    if (rest.empty()) {
        std::string list;
        for (std::size_t s = 0; s < agenda_code::kSlots; ++s) {
            const LifeSystem::Routine& r = copy_systems_.life->routines()[s];
            if (r.activity == agenda_code::kNone) continue;
            list += std::string(list.empty() ? "" : "; ") + "cada " + (s == 0 ? "mañana" : kSlotWords[s]) + ", " +
                    lower_first(data.activities[r.activity].name) + " " + place_words(r.place);
        }
        out << (list.empty() ? "No tienes rutinas. Pon una con: rutina <mañana|tarde|velada> <tarea> [en <lugar>]."
                             : "Tus rutinas: " + list + ".")
            << "\n";
        return;
    }
    if (folded(rest[0]) == "quitar") {
        const std::optional<std::size_t> slot = rest.size() >= 2 ? slot_of(rest[1]) : std::nullopt;
        if (!slot) {
            out << "Di cuál: rutina quitar mañana|tarde|velada.\n";
            return;
        }
        if (decide(request(static_cast<std::int64_t>(*slot), 0, 0, 1), out)) out << "Quitada desde mañana.\n";
        return;
    }
    const std::optional<std::size_t> slot = slot_of(rest[0]);
    if (!slot || rest.size() < 2) {
        out << "Así: rutina <mañana|tarde|velada> <tarea> [en <lugar>] (o «rutina quitar <franja>»).\n";
        return;
    }
    std::optional<std::uint8_t> activity;
    for (std::size_t a = 0; a < data.activities.size(); ++a) {
        if (names_it(rest[1], data.activities[a].id, data.activities[a].name)) {
            activity = activity ? std::nullopt : std::optional<std::uint8_t>(static_cast<std::uint8_t>(a));
            if (!activity) break;
        }
    }
    if (!activity) {
        out << "No conozco la tarea «" << rest[1] << "». Las tareas: " << activity_list() << ".\n";
        return;
    }
    std::optional<std::uint8_t> place;
    if (rest.size() >= 4 && folded(rest[2]) == "en") {
        for (std::size_t p = 0; p < data.places.size(); ++p) {
            if (names_it(rest[3], data.places[p].id, data.places[p].name)) place = static_cast<std::uint8_t>(p);
        }
        if (!place) {
            out << "No conozco el lugar «" << rest[3] << "». Los lugares: " << place_list() << ".\n";
            return;
        }
    } else if (!data.activities[*activity].variants.empty()) {
        place = data.activities[*activity].variants.front().place;
    } else {
        place = agenda_code::kHome;
    }
    if (!decide(request(static_cast<std::int64_t>(*slot), *activity, *place, 0), out)) return;
    out << "Desde mañana, cada " << (*slot == 0 ? "mañana" : kSlotWords[*slot]) << ": "
        << lower_first(data.activities[*activity].name) << " " << place_words(*place)
        << ". Los días que no se pueda (la época, tu estado), haces lo de tu casa; si choca con lo que tu casa espera,"
           " cuenta como dejar su tarea.\n";
}

// P1004, P1005: «seguir» stops with the fire and the eve of a common burn
// (the cuts of the mountain of common_cuts), day by day while the mountain counts.
void TextGame::follow_to(std::int64_t day, std::ostream& out) {
    const bool mountain = life_ != nullptr && mountain_ != nullptr && mountain_->enabled_for(castro_);
    if (!mountain && !war_on()) {
        advance(day - world_.days_elapsed(), out);
        return;
    }
    for (std::int64_t d = 0; world_.days_elapsed() < day; ++d) {
        world_.step_days(1);
        note_parties();
        std::string why;
        for (const Warning& w : warnings(true)) {
            why += (why.empty() ? "" : "; ") + w.words;
            count_stop(w);
        }
        if (why.empty()) continue;
        out << "(Se corta el tiempo tras " << d + 1 << (d == 0 ? " día" : " días") << ": " << why << ".)\n";
        break;
    }
    forced_stop_ = true;
    report(out);
    forced_stop_ = false;
}

void TextGame::follow_until_warning(std::ostream& out) {
    if (life_ == nullptr) {
        advance(next_stop() - world_.days_elapsed(), out);
        return;
    }
    for (std::int64_t d = 0; d < kDaysPerYear; ++d) {
        world_.step_days(1);
        note_parties();
        const std::vector<Warning> found = warnings(false);
        if (found.empty()) continue;
        std::string why;
        for (const Warning& w : found) {
            why += (why.empty() ? "" : "; ") + w.words;
            count_stop(w);
        }
        out << "(Se corta el tiempo tras " << d + 1 << (d == 0 ? " día" : " días") << ": " << why << ".)\n";
        forced_stop_ = true;
        report(out);
        forced_stop_ = false;
        return;
    }
    out << "(Un año entero sin nada grave.)\n";
    report(out);
}

// Where, with its article (QA of Uxía, 5): «en casa», «en el bosque», «fuera».
std::string TextGame::place_words(std::uint8_t place) const {
    const AgendaData& data = agenda_->data();
    if (place >= data.places.size()) return "por ahí";
    const std::string& id = data.places[place].id;
    if (id == "casa") return "en casa";
    if (id == "croa") return "en el castro";
    if (id == "campos") return "en los campos";
    if (id == "pasto_monte") return "en el pasto y el monte";
    if (id == "bosque") return "en el bosque";
    if (id == "rio_fuente") return "en el río y la fuente";
    if (id == "fuera") return "fuera";
    if (id == "barrero") return "en el barrero";
    return "en " + lower_first(data.places[place].name);
}

// A word the player can type for a task or a place (the name if it is one
// word, else the first word of its id: «sembrar», «pasto», «castro»).
std::string TextGame::typed_word(std::string_view id, std::string_view name) const {
    const std::string n = folded(name);
    if (n.find(' ') == std::string::npos && n.find('_') == std::string::npos) return n;
    return std::string(id.substr(0, std::min(id.find('_'), id.size())));
}

// A name with its number only if someone else of the castro has the same one (QA of Uxía, 4).
std::string TextGame::unique_name(PersonId id) const {
    const std::string mine = plain_name(id);
    for (const PersonId other : world_.people().living()) {
        if (other != id && world_.people().all()[other - 1].home == castro_ && plain_name(other) == mine) return name_of(id);
    }
    return mine;
}

// ---- P1285-P1288 (calidad 0082 §13.2-§13.3): the pregnancy and the birth in
// sight. Iria's words; a draw «se sortea» is a pure function of the day and the
// person (the text draws from nobody's stream).

namespace {
std::size_t pick_of(std::uint64_t a, std::uint64_t b, std::size_t n) {
    return n == 0 ? 0 : static_cast<std::size_t>(hash_mix(hash_mix(kHashSeed, a), b) % n);
}
std::string upper_first(std::string text) {
    if (!text.empty() && text[0] >= 'a' && text[0] <= 'z') text[0] = static_cast<char>(text[0] - 'a' + 'A');
    return text;
}
}  // namespace

std::int64_t TextGame::expecting_left(PersonId id) const {
    const bool lived = vida() && copy_ != nullptr && copy_systems_.agenda != nullptr;
    const DemographySystem* d = lived ? copy_systems_.agenda->demography() : demography_;
    if (d == nullptr || id == kNobody || id > world_.people().size()) return -1;
    return d->days_to_birth(id, lived ? copy_->days_elapsed() : world_.days_elapsed());
}

bool TextGame::expecting_shows(PersonId id) const {
    if (life_ == nullptr) return false;
    const std::int64_t left = expecting_left(id);
    if (left < 0) return false;
    const LifeParams& p = life_->data().params;
    if (left <= p.expecting_seen_days) return true;
    if (left > p.expecting_known_days || !vida() || led_ == kNobody) return false;
    if (id == led_ || (demography_ != nullptr && demography_->partner_of(id) == led_)) return true;
    return agenda_ != nullptr && agenda_->household_of(id) != kNobody && agenda_->household_of(id) == agenda_->household_of(led_);
}

std::string TextGame::birth_season(PersonId id) const {
    const std::int64_t left = expecting_left(id);
    const std::int64_t today = vida() && copy_ != nullptr ? copy_->days_elapsed() : world_.days_elapsed();
    const Season season = season_of(date_from_days(world_.config().start_year, today + std::max<std::int64_t>(left, 0)).day_of_year);
    switch (season) {
        case Season::Spring: return "la primavera";
        case Season::Summer: return "el verano";
        case Season::Autumn: return "el otoño";
        case Season::Winter: return "el invierno";
    }
    return "la primavera";
}

std::string TextGame::expecting_dawn_line() const {
    if (!vida() || copy_ == nullptr || led_ == kNobody) return {};
    const std::int64_t left = expecting_left(led_);
    if (left < 0 || left > agenda_->data().params.late_pregnancy_days) return {};
    // Once in each 7 days at most: one day of each week, drawn by the week.
    const std::int64_t day = copy_->days_elapsed();
    if (static_cast<std::int64_t>(pick_of(led_, static_cast<std::uint64_t>(day / 7), 7)) != day % 7) return {};
    static constexpr const char* kDawn[] = {
        "Te pesa el vientre. Hoy, nada de fuerza ni lejos de casa.",
        "Te cuesta levantarte: la criatura ya pesa. En casa no te dejan cargar ni alejarte.",
        "La criatura se mueve mucho esta mañana. Hoy, cerca de casa y sin cargar.",
        "Te duelen los riñones al levantarte. Lo de hoy, cerca de casa y sin fuerza."};
    return kDawn[pick_of(led_ + 1000, static_cast<std::uint64_t>(day), std::size(kDawn))];
}

std::string TextGame::expecting_how_line(const LifeSystem::Approach& a) const {
    const std::int64_t left = expecting_left(led_);
    const LifeParams& p = life_->data().params;
    const std::int64_t late = agenda_->data().params.late_pregnancy_days;
    const bool own = agenda_->household_of(a.who) != kNobody && agenda_->household_of(a.who) == agenda_->household_of(led_);
    std::vector<const char*> said;
    if (own) {
        said = {"¿Cómo te encuentras? Si te cansas, siéntate un rato.", "¿Cómo vas? Si hay que cargar algo, dímelo."};
        if (left >= 0 && left <= p.expecting_moves_days) said.push_back("¿Te mueve mucho la criatura?");
        if (left >= 0 && left <= late) said.push_back("¿Cómo vas? Ya te queda menos.");
        said.push_back("¿Cómo te encuentras hoy?");
    } else {
        said = {"Ya se te nota. ¿Cómo lo llevas?", "¿Cómo lo llevas? Que todo vaya bien."};
        if (left >= 0 && left <= late) said.push_back("¿Cómo estás? Cuídate, que ya te queda poco.");
    }
    const std::int64_t day = copy_ != nullptr ? copy_->days_elapsed() : world_.days_elapsed();
    return std::string("«") + said[pick_of(a.who, static_cast<std::uint64_t>(day), said.size())] + "»";
}

// parto_propio 1-2 and Iria's veto (22-12, calidad-0082.md §14): who stays with her when the pains
// come. Of her house, «{quien} se queda contigo» (and the women of the house if there are more);
// from another house (her kinswoman or a neighbour, the agenda's rule), «Avisan a {quien}, que viene y
// se queda contigo.». Nobody at all only if no grown woman is left in the castro.
std::string TextGame::pains_line(PersonId quien, bool others) const {
    if (quien == kNobody) return "Te vienen los dolores.";
    const PersonId mine = copy_systems_.agenda != nullptr ? copy_systems_.agenda->household_of(led_) : kNobody;
    const bool her_house = mine != kNobody && copy_systems_.agenda->household_of(quien) == mine;
    if (!her_house) return "Te vienen los dolores. Avisan a " + attendant_words(quien) + ", que viene y se queda contigo.";
    return "Te vienen los dolores. " + upper_first(attendant_words(quien)) +
           (others ? " y las mujeres de la casa se quedan contigo." : " se queda contigo.");
}

std::vector<std::string> TextGame::birth_lines() const {
    std::vector<std::string> lines;
    if (!vida() || copy_ == nullptr || led_ == kNobody || slot_ != agenda_code::kAfternoon) return lines;
    const World& copy = *copy_;
    const AgendaSystem& agenda = *copy_systems_.agenda;
    const std::span<const Person> all = copy.people().all();
    const std::int64_t today = copy.days_elapsed();
    const PersonId house = agenda.household_of(led_);
    const auto died_today = [&](PersonId id) { return id != kNobody && all[id - 1].is_dead() && all[id - 1].death_day == today; };
    for (const Event& e : copy.events().between(today, today)) {
        if (e.kind != event_kind::kBirth || e.subject == kNobody || e.subject > all.size()) continue;
        const auto baby = static_cast<PersonId>(e.subject);
        const PersonId mother = all[baby - 1].mother;
        if (mother == kNobody || mother > all.size()) continue;
        const bool mine = mother == led_;
        // Of her house: by yesterday's houses (a mother dead in childbirth has none today).
        if (!mine && (agenda_->household_of(mother) == kNobody || agenda_->household_of(mother) != agenda_->household_of(led_))) continue;
        const bool girl = all[baby - 1].sex == Sex::Female;
        const std::string criatura = girl ? "una niña" : "un niño";
        // A baby born today has no name in the world yet: the copy's (as the night says it).
        const PersonalName* named = copy_systems_.naming != nullptr ? copy_systems_.naming->name_of(baby) : nullptr;
        const std::string nombre = named != nullptr ? named->name : plain_name(baby);
        const PersonId quien = agenda.birth_attendant(mother);
        if (mine) {
            // parto_propio 1-2: «las mujeres de la casa» only if another grown woman of the house is there.
            bool others = false;
            for (const PersonId m : copy.people().living()) {
                if (m == led_ || m == quien || agenda.household_of(m) != house || all[m - 1].sex != Sex::Female) continue;
                others = others || People::age_years(all[m - 1], today) >= agenda.data().params.adult_age;
            }
            lines.push_back(pains_line(quien, others));
            lines.emplace_back("…");
            if (died_today(baby)) {
                lines.push_back("Das a luz a " + criatura + ", pero no vive.");
            } else {
                const std::size_t k = pick_of(baby, static_cast<std::uint64_t>(today), quien == kNobody ? 2 : 3);
                if (k == 0) lines.push_back("Das a luz a " + criatura + ". Se llamará " + nombre + ".");
                if (k == 1) lines.push_back("Ha sido largo, pero ya tienes a " + criatura + " contigo: " + nombre + ".");
                if (k == 2) {
                    lines.push_back(upper_first(attendant_words(quien)) + " te " + (girl ? "la" : "lo") + " pone en brazos: " + criatura +
                                    ". Se llamará " + nombre + ".");
                }
            }
            continue;
        }
        const std::string madre = name_of(mother);
        lines.push_back(quien == led_ ? madre + " se pone de parto. Te quedas con ella, con las demás mujeres de la casa."
                                      : madre + " se pone de parto. Las mujeres de la casa se quedan con ella.");
        lines.emplace_back("…");
        if (died_today(mother)) {
            lines.push_back("El parto se complica. " + madre + " no sale de él.");
        } else if (died_today(baby)) {
            lines.push_back(madre + " da a luz a " + criatura + ", pero no vive.");
        } else {
            lines.push_back(madre + " da a luz a " + criatura + ". Se llamará " + nombre + ".");
        }
    }
    return lines;
}

std::int64_t TextGame::own_birth_since(PersonId* baby) const {
    if (!vida() || copy_ == nullptr || led_ == kNobody || copy_systems_.agenda == nullptr) return -1;
    const World& copy = *copy_;
    const std::span<const Person> all = copy.people().all();
    const std::int64_t today = copy.days_elapsed();
    const std::int32_t parida = copy_systems_.agenda->lying_in_days_of(copy, led_);  // P1637
    std::int64_t since = -1;
    for (const Event& e : copy.events().between(std::max<std::int64_t>(0, today - parida), today)) {
        if (e.kind != event_kind::kBirth || e.subject == kNobody || e.subject > all.size() || all[e.subject - 1].mother != led_) continue;
        since = today - e.day;
        if (baby != nullptr) *baby = static_cast<PersonId>(e.subject);
    }
    return since;
}

bool TextGame::birth_quiet() const {
    if (!vida() || copy_ == nullptr || led_ == kNobody || copy_systems_.agenda == nullptr) return false;
    const World& copy = *copy_;
    const std::span<const Person> all = copy.people().all();
    const std::int64_t today = copy.days_elapsed();
    const PersonId house = copy_systems_.agenda->household_of(led_);
    for (const Event& e : copy.events().between(std::max<std::int64_t>(0, today - 3), today)) {
        if (e.kind != event_kind::kBirth || e.subject == kNobody || e.subject > all.size()) continue;
        const PersonId mother = all[e.subject - 1].mother;
        if (mother == led_ || (mother != kNobody && house != kNobody && copy_systems_.agenda->household_of(mother) == house)) return true;
    }
    return false;
}

// parto_propio_estado (§13.6): the day of the birth, from the pains on, and the 3 days after.
std::string TextGame::birth_body_words() const {
    const std::int64_t since = own_birth_since();
    if (since == 0 && slot_ >= agenda_code::kAfternoon) return "agotada, tras el parto";
    if (since >= 1 && since <= 3) return "dolorida; aún te cuesta levantarte";
    return {};
}

// parto_padre (§13.6): the first line of the father the day of her birth, when he is at home with
// her: in the afternoon (after the birth) or, if he comes back later, in the evening.
std::string TextGame::father_line() const {
    PersonId baby = kNobody;
    if (own_birth_since(&baby) != 0 || baby == kNobody || copy_ == nullptr) return {};
    const World& copy = *copy_;
    const std::span<const Person> all = copy.people().all();
    const PersonId father = all[baby - 1].father;
    if (father == kNobody || father > all.size() || all[father - 1].is_dead() || all[baby - 1].is_dead()) return {};
    const AgendaSystem& agenda = *copy_systems_.agenda;
    const PersonId house = agenda.house_at(led_, agenda_code::kAfternoon);
    const auto home_in = [&](std::size_t s) { return house != kNobody && agenda.house_at(father, s) == house; };
    const bool now = slot_ == agenda_code::kAfternoon ? home_in(agenda_code::kAfternoon)
                     : slot_ == agenda_code::kEvening ? home_in(agenda_code::kEvening) && !home_in(agenda_code::kAfternoon)
                                                      : false;
    if (!now) return {};
    const bool girl = all[baby - 1].sex == Sex::Female;
    const PersonalName* named = copy_systems_.naming != nullptr ? copy_systems_.naming->name_of(baby) : nullptr;
    const std::string nombre = named != nullptr ? named->name : plain_name(baby);
    const std::string padre = name_of(father);
    return pick_of(baby, static_cast<std::uint64_t>(copy.days_elapsed()) + 1, 2) == 0
               ? padre + " vuelve y " + (girl ? "la" : "lo") + " mira un buen rato, sin decir nada."
               : padre + " vuelve a casa y pregunta por ti antes que por " + nombre + ".";
}

std::vector<std::string> TextGame::own_birth_death_lines() const {
    std::vector<std::string> lines;
    if (!vida() || copy_ == nullptr || led_ == kNobody) return lines;
    const World& copy = *copy_;
    const std::span<const Person> all = copy.people().all();
    const std::int64_t today = copy.days_elapsed();
    if (!all[led_ - 1].is_dead() || all[led_ - 1].death_day != today) return lines;
    bool childbirth = false;
    for (const Event& e : copy.events().between(today, today)) {
        childbirth = childbirth || (e.kind == event_kind::kDeath && e.subject == led_ && e.value == death_cause::kChildbirth);
    }
    if (!childbirth) return lines;
    lines.push_back(pains_line(copy_systems_.agenda->birth_attendant(led_), false));
    lines.emplace_back("…");
    lines.emplace_back("El parto se complica. No sales de él.");
    return lines;
}

}  // namespace galsim::text
