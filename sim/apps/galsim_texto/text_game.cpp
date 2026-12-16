#include "text_game.hpp"

#include <algorithm>
#include <charconv>
#include <cstdio>
#include <fstream>
#include <map>
#include <optional>
#include <ostream>
#include <system_error>
#include <utility>

#include "galsim/agenda.hpp"
#include "galsim/calendar.hpp"
#include "galsim/demography.hpp"
#include "galsim/event_kinds.hpp"
#include "galsim/naming.hpp"

namespace galsim::text {

namespace {

// What the player can send: the contract of un-ano-en-castrolandin.md §4.1.
// Presentation only (words and help); the meaning lives in orders.hpp.
struct KindInfo {
    std::uint32_t kind;
    const char* word;    // what the player types (ASCII)
    const char* title;   // as the design names it
    const char* when;    // season of its assembly, or when it opens
    const char* params;  // what p0..p2 mean (p3 is always "insist")
};

constexpr KindInfo kCatalog[] = {
    {order_kind::kMarker, "marca", "Marca en la crónica", "cuando quieras",
     "sin parámetros; no cambia nada (sirve para probar la cola)"},
    {order_kind::kRoofOrField, "techo", "¿Techo o campo primero?", "primavera",
     "p0 % de los brazos a la cabaña (0-100), p1 plazo en días (0 = hasta tener techo)"},
    {order_kind::kSpringSowing, "siembra-primavera", "Siembra de primavera", "primavera",
     "p0 % de mijo y panizo, p1 % de habas (suman 100), p2 % de la superficie pedida (50-100)"},
    {order_kind::kRationing, "racion", "¿Se raciona hasta la siega?", "primavera e invierno",
     "p0 ración en % (80-100), p1 tirar de la bellota (0 o 1), p2 días (0 = hasta la cosecha)"},
    {order_kind::kBorrowOxen, "yunta", "Pedir una yunta prestada a Alto do Castro", "primavera",
     "p0 número del castro, p1 días (7-30), p2 jornadas a cambio (4-20)"},
    {order_kind::kHarvestEffort, "esfuerzo-siega", "Esfuerzo extra en la siega", "verano",
     "p0 jornada máxima en horas (0, o 10-12), p1 0 todos los días o 1 solo con amenaza de lluvia"},
    {order_kind::kHarvestHelp, "ayuda-siega", "Ayuda con Alto do Castro en la siega", "verano",
     "p0 número del castro, p1 jornadas que se ofrecen (0-40), p2 jornadas que se piden (0-40)"},
    {order_kind::kHarvestStore, "guardar", "¿Cuánto se guarda tras la siega?", "verano",
     "p0 reserva en semanas (0-12), p1 % de simiente de más (0-50), p2 banquete (0 o 1)"},
    {order_kind::kWinterSowing, "siembra-invierno", "Siembra de invierno", "otoño",
     "p0 % de la superficie pedida (40-100), p1 % de escanda; el resto, cebada (30-90)"},
    {order_kind::kAcornStore, "bellota", "Bellota", "otoño", "p0 reserva en semanas de comida (2-10)"},
    {order_kind::kWinteringStock, "ganado-invierno", "Ganado que pasa el invierno", "otoño",
     "p0 cambio en puntos del % del rebaño que se sacrifica (-10 a 10)"},
    {order_kind::kCommonWork, "obra", "La obra común del invierno", "invierno",
     "p0 obra (1 parapeto, 2 fosas para grano, 3 cercado), p1 tramos (1-2), p2 0"},
    {order_kind::kClearLand, "roturar", "Roturar monte en enero", "invierno",
     "p0 superficie en décimas de hectárea (5-20)"},
    {order_kind::kSolsticeFeast, "banquete", "Banquete del solsticio", "invierno",
     "p0 días de comida que aporta cada casa (1-3)"},
    {order_kind::kDilemmaSpringGap, "dilema-hueco", "Dilema 1 · El hueco de primavera", "cuando se abra",
     "sujeto: la casa; p0 número del dilema, p1 opción (1-4), p2 cantidad"},
    {order_kind::kDilemmaRainOnCrop, "dilema-lluvia", "Dilema 2 · Lluvia sobre la mies", "cuando se abra",
     "p0 número del dilema, p1 opción (1-4), p2 jornadas que se piden (opción 4)"},
    {order_kind::kDilemmaDefaulter, "dilema-casa", "Dilema 3 · La casa que no cumple", "cuando se abra",
     "sujeto: la casa; p0 número del dilema, p1 opción (1-4), p2 jornadas o días"},
    {order_kind::kDilemmaMarriage, "dilema-boda", "Reserva · Una boda con Alto do Castro", "cuando se abra",
     "sujeto: la casa; p0 número del dilema, p1 opción (1-3), p2 jornadas de ayuda"},
};

const KindInfo* find_kind(std::uint32_t kind) {
    for (const KindInfo& info : kCatalog) {
        if (info.kind == kind) return &info;
    }
    return nullptr;
}

std::string lower_ascii(std::string_view text) {
    std::string out(text);
    for (char& c : out) {
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
    }
    return out;
}

std::vector<std::string_view> split(std::string_view line) {
    std::vector<std::string_view> words;
    std::size_t i = 0;
    while (i < line.size()) {
        while (i < line.size() && (line[i] == ' ' || line[i] == '\t' || line[i] == '\r' || line[i] == '\n')) ++i;
        const std::size_t begin = i;
        while (i < line.size() && line[i] != ' ' && line[i] != '\t' && line[i] != '\r' && line[i] != '\n') ++i;
        if (i > begin) words.push_back(line.substr(begin, i - begin));
    }
    return words;
}

std::optional<std::int64_t> to_int(std::string_view text) {
    std::int64_t value = 0;
    if (!text.empty() && text.front() == '+') text.remove_prefix(1);
    const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), value);
    if (error != std::errc{} || end != text.data() + text.size() || text.empty()) return std::nullopt;
    return value;
}

std::string minutes_text(std::int32_t minutes) {
    std::string text = std::to_string(minutes / 60) + " h";
    if (minutes % 60 != 0) text += " " + std::to_string(minutes % 60) + " min";
    return text;
}

}  // namespace

std::string order_kind_name(std::uint32_t kind) {
    if (const KindInfo* info = find_kind(kind)) return info->title;
    return "tipo " + std::to_string(kind);
}

std::string order_reason_text(std::uint32_t reason) {
    switch (reason) {
        case order_reason::kUnknownKind: return "nadie sabe qué hacer con ese tipo de orden.";
        case order_reason::kInvalidTarget: return "el sujeto no vale para esa orden.";
        case order_reason::kInvalidParams: return "eso no se puede proponer así.";
        case order_reason::kNotPossible: return "hoy no es posible.";
        case order_reason::kDeclined: return "no estuvieron de acuerdo.";
        case order_reason::kPostponed: return "la asamblea lo deja para más adelante.";
        case order_reason::kNoRoom: return "ya llevas tres propuestas a esta asamblea, o esa ya está en ella.";
        case order_reason::kClosed: return "ese asunto ya se cerró.";
        case order_reason::kNoSystemYet:
            return "todavía no se puede tratar: el sistema que la lleva aún no existe.";
        default: return "motivo " + std::to_string(reason) + ".";
    }
}

std::unique_ptr<TextGame> TextGame::create(const GameOptions& options, std::string& error) {
    FoundingSetup setup = create_founding(options.seed, options.start_year, options.data_dir, options.founding);
    if (!setup) {
        error = setup.error;
        return nullptr;
    }
    return std::unique_ptr<TextGame>(new TextGame(options, std::move(setup)));
}

TextGame::TextGame(const GameOptions& options, FoundingSetup&& setup)
    : options_(options),
      world_(std::move(*setup.world)),
      demography_(setup.demography),
      naming_(setup.naming),
      agenda_(setup.agenda),
      mother_(setup.mother),
      castro_(setup.founded),
      start_day_(setup.start_day),
      attempts_(setup.attempts),
      reported_until_(setup.start_day - 1) {}

std::string TextGame::name_of(PersonId id) const {
    const PersonalName* name = naming_ != nullptr ? naming_->name_of(id) : nullptr;
    return (name != nullptr ? name->name : std::string("Sin nombre")) + " [" + std::to_string(id) + "]";
}

std::string TextGame::settlement_name(SettlementId id) const {
    for (const Settlement& s : world_.settlements().all()) {
        if (s.id == id) return s.name;
    }
    return "ningún sitio";
}

std::string TextGame::agenda_slot(PersonId id, std::size_t slot) const {
    const SlotPlan* plan = agenda_ != nullptr ? agenda_->plan(id, slot) : nullptr;
    if (plan == nullptr) return "-";
    const AgendaData& data = agenda_->data();
    std::string text = data.activities[plan->activity].name + " (" + data.places[plan->place].name + ")";
    if (plan->secondary != agenda_code::kRest) text += " + " + data.activities[plan->secondary].name;
    return text;
}

void TextGame::intro(std::ostream& out) {
    std::size_t founders = 0;
    std::size_t staying = 0;
    for (const PersonId id : world_.people().living()) {
        const SettlementId home = world_.people().all()[id - 1].home;
        founders += home == castro_;
        staying += home == mother_;
    }
    out << "CASTROLANDÍN · prototipo en texto v0 (etapa 1)\n"
        << "Semilla " << options_.seed << ". Tras " << options_.founding.history_years << " años de historia de "
        << settlement_name(mother_) << " (" << attempts_ << (attempts_ == 1 ? " intento" : " intentos")
        << " hasta que cuadraron los tamaños), " << founders << " personas suben al cerro a fundar "
        << settlement_name(castro_) << "; en " << settlement_name(mother_) << " quedan " << staying << ".\n"
        << "Castros: " << settlement_name(mother_) << " es el número " << mother_ << " y " << settlement_name(castro_)
        << " el " << castro_ << ".\n"
        << "Escribe «ayuda» para ver qué puedes hacer.\n";
    report(out);
}

void TextGame::report(std::ostream& out) {
    const Date date = world_.date();
    out << "\n== " << format_date_es(date) << " · " << season_name_es(season_of(date.day_of_year)) << " · día "
        << day() << " de la partida ==\n";

    // Population of each settlement.
    const std::int64_t today = world_.days_elapsed();
    const std::int32_t adult_age = agenda_ != nullptr ? agenda_->data().params.adult_age : 16;
    for (const Settlement& s : world_.settlements().all()) {
        std::size_t total = 0;
        std::size_t women = 0;
        std::size_t minors = 0;
        std::vector<PersonId> houses;
        for (const PersonId id : world_.people().living()) {
            const Person& p = world_.people().all()[id - 1];
            if (p.home != s.id) continue;
            ++total;
            women += p.sex == Sex::Female;
            minors += People::age_years(p, today) < adult_age;
            const PersonId house = agenda_ != nullptr ? agenda_->household_of(id) : kNobody;
            if (house != kNobody) houses.push_back(house);
        }
        std::sort(houses.begin(), houses.end());
        houses.erase(std::unique(houses.begin(), houses.end()), houses.end());
        out << s.name << ": " << total << " personas";
        if (!houses.empty()) out << " en " << houses.size() << (houses.size() == 1 ? " casa" : " casas");
        out << " (" << women << " mujeres y " << total - women << " hombres; " << minors << " menores de "
            << adult_age << " años)\n";
    }

    // What the people of the player's castro do today.
    if (agenda_ != nullptr && agenda_->enabled() && agenda_->planned_day() == today) {
        const AgendaData& data = agenda_->data();
        const std::int32_t month = month_of(date.day_of_year);
        out << "Hoy en " << settlement_name(castro_) << ":\n";
        for (std::size_t slot = 0; slot < agenda_code::kSlots; ++slot) {
            std::vector<std::size_t> primary(data.activities.size(), 0);
            std::vector<std::size_t> extra(data.activities.size(), 0);
            for (const PersonId id : world_.people().living()) {
                if (world_.people().all()[id - 1].home != castro_) continue;
                const SlotPlan* plan = agenda_->plan(id, slot);
                if (plan == nullptr) continue;
                ++primary[plan->activity];
                if (plan->secondary != agenda_code::kRest) ++extra[plan->secondary];
            }
            std::vector<std::size_t> order(data.activities.size());
            for (std::size_t a = 0; a < order.size(); ++a) order[a] = a;
            std::stable_sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) { return primary[a] > primary[b]; });
            out << "  " << data.slots[slot].name << " (" << minutes_text(agenda_->slot_minutes(slot, month)) << "):";
            const char* separator = " ";
            for (const std::size_t a : order) {
                if (primary[a] == 0) continue;
                out << separator << data.activities[a].name << " " << primary[a];
                separator = " · ";
            }
            separator = "; además, ";
            for (std::size_t a = 0; a < extra.size(); ++a) {
                if (extra[a] == 0) continue;
                out << separator << data.activities[a].name << " " << extra[a];
                separator = " · ";
            }
            out << "\n";
        }
    }

    // What happened since the last report.
    std::vector<std::string> lines;
    std::map<std::pair<SettlementId, SettlementId>, std::size_t> founders;  // (from, to) -> people
    for (const Event& e : world_.events().between(reported_until_ + 1, today)) {
        const std::string when = format_date_es(date_from_days(world_.config().start_year, e.day)) + ": ";
        switch (e.kind) {
            case event_kind::kBirth: {
                const Person& child = world_.people().all()[e.subject - 1];
                lines.push_back(when + "nace " + name_of(e.subject) + (child.sex == Sex::Female ? ", hija" : ", hijo") +
                                " de " + name_of(e.object) + ", en " + settlement_name(child.home) + ".");
                break;
            }
            case event_kind::kDeath: {
                const Person& p = world_.people().all()[e.subject - 1];
                std::string line = when + "muere " + name_of(e.subject) + ", de " +
                                   std::to_string(People::age_years(p, e.day)) + " años, en " +
                                   settlement_name(p.home);
                if (e.value == death_cause::kChildbirth) line += ", al dar a luz";
                lines.push_back(line + ".");
                break;
            }
            case event_kind::kUnion:
                lines.push_back(when + name_of(e.subject) + " y " + name_of(e.object) + " forman pareja; viven en " +
                                settlement_name(static_cast<SettlementId>(e.value)) + ".");
                break;
            case event_kind::kSettlementFounded:
                lines.push_back(when + "se funda " + settlement_name(e.subject) + ".");
                break;
            case event_kind::kMove: {
                const std::uint32_t reason = event_kind::move_reason_of(e.value);
                const SettlementId from = event_kind::move_origin(e.value);
                if (reason == event_kind::move_reason::kFounding) {
                    ++founders[{from, e.object}];
                    break;
                }
                std::string why = reason == event_kind::move_reason::kUnion          ? ", con su pareja"
                                  : reason == event_kind::move_reason::kFollowsParent ? ", con su familia"
                                                                                      : "";
                lines.push_back(when + name_of(e.subject) + " deja " + settlement_name(from) + " y se va a vivir a " +
                                settlement_name(e.object) + why + ".");
                break;
            }
            case event_kind::kOrderApplied:
                lines.push_back(when + "orden " + std::to_string(e.subject) + " («" +
                                order_kind_name(static_cast<std::uint32_t>(e.value)) + "»): aplicada.");
                break;
            case event_kind::kOrderRejected:
                lines.push_back(when + "orden " + std::to_string(e.subject) + " («" +
                                order_kind_name(event_kind::order_kind_of(e.value)) + "»): rechazada; " +
                                order_reason_text(event_kind::order_reason_of(e.value)));
                break;
            case event_kind::kOrderCancelled:
                lines.push_back(when + "orden " + std::to_string(e.subject) + " («" +
                                order_kind_name(static_cast<std::uint32_t>(e.value)) + "»): anulada.");
                break;
            default:
                break;
        }
    }
    for (const auto& [route, count] : founders) {
        lines.push_back(std::to_string(count) + " personas dejan " + settlement_name(route.first) + " para fundar " +
                        settlement_name(route.second) + ".");
    }
    reported_until_ = today;
    if (lines.empty()) {
        out << "Sin novedades.\n";
        return;
    }
    out << "Novedades:\n";
    constexpr std::size_t kMaxLines = 40;
    for (std::size_t i = 0; i < lines.size() && i < kMaxLines; ++i) out << "  - " << lines[i] << "\n";
    if (lines.size() > kMaxLines) out << "  … y " << lines.size() - kMaxLines << " más.\n";
}

void TextGame::advance(std::int64_t days, std::ostream& out) {
    world_.step_days(days);
    report(out);
}

void TextGame::show_agenda(std::string_view who, std::ostream& out) const {
    if (agenda_ == nullptr || !agenda_->enabled()) {
        out << "La agenda está apagada en esta partida.\n";
        return;
    }
    const AgendaData& data = agenda_->data();
    std::vector<PersonId> people;
    if (who.empty()) {
        for (const PersonId id : world_.people().living()) {
            if (world_.people().all()[id - 1].home == castro_) people.push_back(id);
        }
        // Grouped by provisional household (ADR 0026 §3), then by id.
        std::stable_sort(people.begin(), people.end(),
                         [&](PersonId a, PersonId b) { return agenda_->household_of(a) < agenda_->household_of(b); });
    } else if (const std::optional<std::int64_t> number = to_int(who)) {
        if (*number >= 1 && static_cast<std::uint64_t>(*number) <= world_.people().size()) {
            people.push_back(static_cast<PersonId>(*number));
        }
    } else {
        const std::string wanted = lower_ascii(who);
        for (const PersonId id : world_.people().living()) {
            const PersonalName* name = naming_ != nullptr ? naming_->name_of(id) : nullptr;
            if (name != nullptr && lower_ascii(name->name) == wanted) people.push_back(id);
        }
    }
    if (people.empty()) {
        out << "No encuentro a nadie con ese nombre o número. Escribe «gente» para ver la lista.\n";
        return;
    }
    out << "Agenda del " << format_date_es(world_.date()) << " (" << data.slots[0].name << " | " << data.slots[1].name
        << " | " << data.slots[2].name << "):\n";
    PersonId last_house = kNobody;
    for (const PersonId id : people) {
        const Person& p = world_.people().all()[id - 1];
        const PersonId house = agenda_->household_of(id);
        if (who.empty() && house != last_house) {
            out << "  Casa de " << name_of(house) << "\n";
            last_house = house;
        }
        out << "    " << name_of(id) << ", " << (p.sex == Sex::Female ? "mujer" : "hombre") << " de "
            << People::age_years(p, world_.days_elapsed()) << ", " << settlement_name(p.home) << ": ";
        if (p.is_dead()) {
            out << "murió.\n";
            continue;
        }
        out << agenda_slot(id, 0) << " | " << agenda_slot(id, 1) << " | " << agenda_slot(id, 2) << "\n";
    }
}

void TextGame::show_people(std::ostream& out) const {
    for (const Settlement& s : world_.settlements().all()) {
        out << s.name << " (castro " << s.id << "):\n";
        for (const PersonId id : world_.people().living()) {
            const Person& p = world_.people().all()[id - 1];
            if (p.home != s.id) continue;
            out << "  " << name_of(id) << ", " << (p.sex == Sex::Female ? "mujer" : "hombre") << " de "
                << People::age_years(p, world_.days_elapsed());
            const PersonId partner = demography_ != nullptr ? demography_->partner_of(id) : kNobody;
            if (partner != kNobody) out << "; pareja de " << name_of(partner);
            out << "\n";
        }
    }
}

void TextGame::show_catalog(std::ostream& out) const {
    out << "Órdenes (contrato de diseño §4.1). Se escriben «orden <tipo> [p0 p1 p2 p3] [sujeto=N] [en=N]»;\n"
           "p3 es siempre «insistir» (0 o 1) y «en=N» es dentro de cuántos días se trata (1 = mañana).\n"
           "Hoy el núcleo solo aplica «marca»; las de la asamblea y los dilemas se aceptan y el núcleo\n"
           "las rechaza con su motivo, porque su sistema aún no existe.\n";
    for (const KindInfo& info : kCatalog) {
        out << "  " << info.word << " (" << info.kind << ") · " << info.title << " · " << info.when << "\n      "
            << info.params << "\n";
    }
}

void TextGame::show_orders(std::ostream& out) const {
    if (world_.orders().empty()) {
        out << "No has dado ninguna orden.\n";
        return;
    }
    for (const Order& o : world_.orders().all()) {
        out << "  " << o.id << ". «" << order_kind_name(o.kind) << "» para el "
            << format_date_es(date_from_days(world_.config().start_year, o.day)) << " (día " << o.day - start_day_
            << "): ";
        switch (o.status) {
            case OrderStatus::kPending: out << "pendiente.\n"; break;
            case OrderStatus::kApplied: out << "aplicada.\n"; break;
            case OrderStatus::kRejected: out << "rechazada; " << order_reason_text(o.reason) << "\n"; break;
            case OrderStatus::kCancelled: out << "anulada.\n"; break;
        }
    }
}

void TextGame::submit(std::span<const std::string_view> words, std::ostream& out) {
    if (words.empty()) {
        out << "Falta el tipo de orden. Escribe «ordenes» para ver la lista.\n";
        return;
    }
    const KindInfo* info = nullptr;
    const std::string word = lower_ascii(words[0]);
    for (const KindInfo& candidate : kCatalog) {
        if (word == candidate.word) info = &candidate;
    }
    if (info == nullptr) {
        if (const std::optional<std::int64_t> number = to_int(word)) {
            if (*number > 0 && *number <= 0xFFFFFFFFLL) info = find_kind(static_cast<std::uint32_t>(*number));
        }
    }
    if (info == nullptr) {
        out << "No conozco la orden «" << words[0] << "». Escribe «ordenes» para ver la lista.\n";
        return;
    }
    OrderRequest request;
    request.kind = info->kind;
    request.target = info->kind == order_kind::kMarker ? 0U : castro_;
    std::int64_t in_days = 1;
    std::size_t params = 0;
    for (std::size_t i = 1; i < words.size(); ++i) {
        const std::string_view w = words[i];
        const bool is_target = w.substr(0, 7) == "sujeto=";
        const bool is_when = w.substr(0, 3) == "en=";
        const std::optional<std::int64_t> value = to_int(is_target ? w.substr(7) : is_when ? w.substr(3) : w);
        if (!value) {
            out << "«" << w << "» no es un número.\n";
            return;
        }
        if (is_target) {
            if (*value < 0 || *value > 0xFFFFFFFFLL) {
                out << "El sujeto tiene que ser un número de persona o de castro.\n";
                return;
            }
            request.target = static_cast<std::uint32_t>(*value);
        } else if (is_when) {
            if (*value < 1 || *value > kMaxStep) {
                out << "«en=» va de 1 (mañana) a " << kMaxStep << " días.\n";
                return;
            }
            in_days = *value;
        } else {
            if (params == kOrderParams) {
                out << "Una orden lleva como mucho " << kOrderParams << " parámetros.\n";
                return;
            }
            request.params[params++] = *value;
        }
    }
    request.day = world_.days_elapsed() + in_days;
    const OrderId id = world_.submit_order(request);
    if (id == kNoOrder) {
        out << "La cola no admite esa orden.\n";
        return;
    }
    ScriptedOrder scripted;
    static_cast<OrderRequest&>(scripted) = request;
    scripted.day = request.day - start_day_;
    scripted.sent = day();
    recorded_.push_back(scripted);
    out << "Orden " << id << " enviada: «" << info->title << "», para el "
        << format_date_es(date_from_days(world_.config().start_year, request.day)) << " (día " << scripted.day
        << "). Se resuelve ese día, antes de que empiece el trabajo.\n";
    (void)write_record(out);
}

bool TextGame::write_record(std::ostream& out) {
    if (options_.record_path.empty()) return true;
    std::ofstream file(options_.record_path, std::ios::binary | std::ios::trunc);
    file << format_order_script(recorded_);
    file.flush();
    if (!file) {
        if (!record_failed_) out << "Aviso: no puedo escribir las órdenes en " << options_.record_path << ".\n";
        record_failed_ = true;
        return false;
    }
    return true;
}

bool TextGame::execute(std::string_view line, std::ostream& out) {
    const std::vector<std::string_view> words = split(line);
    if (words.empty() || words[0].front() == '#') return true;
    const std::string command = lower_ascii(words[0]);
    const std::span<const std::string_view> rest = std::span<const std::string_view>(words).subspan(1);

    const auto count = [&](std::int64_t fallback) -> std::optional<std::int64_t> {
        if (rest.empty()) return fallback;
        return to_int(rest[0]);
    };
    if (command == "ayuda" || command == "?") {
        out << "Qué puedes hacer:\n"
               "  dia [N]        avanza N días (1 si no dices nada) y da el parte\n"
               "  semana [N]     avanza N semanas\n"
               "  estacion       avanza hasta la víspera de la siguiente estación\n"
               "  parte          repite el parte de hoy\n"
               "  agenda [quién] qué hace hoy cada persona de Castrolandín, o una (nombre o número)\n"
               "  gente          quién vive en cada castro\n"
               "  ordenes        las órdenes que puedes dar\n"
               "  orden <tipo> [p0 p1 p2 p3] [sujeto=N] [en=N]   da una orden (mañana, si no dices «en=»)\n"
               "  mis-ordenes    las órdenes dadas y qué fue de ellas\n"
               "  huella         la huella del estado (para comprobar que una repetición sale igual)\n"
               "  fin            termina la partida\n"
               "Las líneas que empiezan por # no se leen.\n";
        return true;
    }
    if (command == "dia" || command == "semana") {
        const std::optional<std::int64_t> n = count(1);
        const std::int64_t per = command == "dia" ? 1 : 7;
        if (!n || *n < 1 || *n * per > kMaxStep) {
            out << "Di cuántos: de 1 a " << kMaxStep / per << ".\n";
            return true;
        }
        advance(*n * per, out);
        return true;
    }
    if (command == "estacion") {
        // To the eve of the next season: the assemblies meet on its first day.
        const auto season_after = [&](std::int64_t offset) {
            return season_of(date_from_days(world_.config().start_year, world_.days_elapsed() + offset).day_of_year);
        };
        std::int64_t days = 1;
        while (days < kDaysPerYear && season_after(days) == season_after(days + 1)) ++days;
        advance(days, out);
        return true;
    }
    if (command == "parte") {
        reported_until_ = std::min(reported_until_, world_.days_elapsed() - 1);
        report(out);
        return true;
    }
    if (command == "agenda") {
        show_agenda(rest.empty() ? std::string_view{} : rest[0], out);
        return true;
    }
    if (command == "gente") {
        show_people(out);
        return true;
    }
    if (command == "ordenes") {
        show_catalog(out);
        return true;
    }
    if (command == "orden") {
        submit(rest, out);
        return true;
    }
    if (command == "mis-ordenes") {
        show_orders(out);
        return true;
    }
    if (command == "huella") {
        char hex[17];
        std::snprintf(hex, sizeof hex, "%016llx", static_cast<unsigned long long>(world_.state_hash()));
        out << "Huella del estado: " << hex << " (día " << day() << ")\n";
        return true;
    }
    if (command == "fin" || command == "salir") return false;
    out << "No entiendo «" << words[0] << "». Escribe «ayuda».\n";
    return true;
}

void TextGame::finish(std::ostream& out) {
    char hex[17];
    std::snprintf(hex, sizeof hex, "%016llx", static_cast<unsigned long long>(world_.state_hash()));
    out << "\nFin de la partida: " << format_date_es(world_.date()) << "\n"
        << "Días jugados: " << day() << "\n"
        << "Órdenes dadas: " << recorded_.size() << "\n"
        << "Huella final: " << hex << "\n";
    if (!options_.record_path.empty() && write_record(out)) {
        out << "Las órdenes están en " << options_.record_path << ". Para repetir la partida:\n"
            << "  galsim_texto --seed " << options_.seed << " --start-year " << options_.start_year << " --alto "
            << options_.founding.mother_size << " --grupo " << options_.founding.group_size << " --historia "
            << options_.founding.history_years << " --repetir " << options_.record_path << " --dias " << day()
            << "\n";
    }
}

bool TextGame::replay(const OrderScript& script, std::int64_t days, std::ostream& out, std::string& error) {
    if (!play_order_script(world_, script, days, error)) return false;
    recorded_.assign(script.orders.begin(), script.orders.end());
    // Orders sent after the last day were not given.
    recorded_.erase(std::remove_if(recorded_.begin(), recorded_.end(),
                                   [&](const ScriptedOrder& o) { return o.sent > days; }),
                    recorded_.end());
    reported_until_ = world_.days_elapsed() - 1;  // the report covers only the last day
    report(out);
    out << "Órdenes del guion:\n";
    show_orders(out);
    const std::string path = std::exchange(options_.record_path, std::string());
    finish(out);
    options_.record_path = path;
    return true;
}

}  // namespace galsim::text
