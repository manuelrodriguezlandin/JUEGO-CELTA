#include "text_game.hpp"

#include <algorithm>
#include <array>
#include <charconv>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <map>
#include <optional>
#include <ostream>
#include <sstream>
#include <system_error>
#include <utility>

#include "galsim/agenda.hpp"
#include "galsim/assembly.hpp"
#include "galsim/calendar.hpp"
#include "galsim/demography.hpp"
#include "galsim/event_kinds.hpp"
#include "galsim/food.hpp"
#include "galsim/kinship.hpp"
#include "galsim/mountain.hpp"
#include "galsim/naming.hpp"
#include "galsim/neighbours.hpp"
#include "galsim/serialization.hpp"
#include "galsim/skills.hpp"
#include "galsim/weddings.hpp"

namespace galsim::text {

namespace {

// The heads of a herd event in words (P692, P693): "2 vacas y 6 ovejas".
// Empty when every species rounds to none.
std::string heads_text(std::int64_t value) {
    static constexpr const char* kOne[food_code::kSpecies] = {"vaca", "oveja", "cabra", "cerdo"};
    static constexpr const char* kMany[food_code::kSpecies] = {"vacas", "ovejas", "cabras", "cerdos"};
    std::vector<std::string> parts;
    for (std::size_t k = 0; k < food_code::kSpecies; ++k) {
        const std::int64_t n = herd_value::heads(value, k);
        if (n > 0) parts.push_back(std::to_string(n) + " " + (n == 1 ? kOne[k] : kMany[k]));
    }
    std::string out;
    for (std::size_t i = 0; i < parts.size(); ++i) out += (i == 0 ? "" : i + 1 == parts.size() ? " y " : ", ") + parts[i];
    return out;
}

// What `heir` is to `dead` (P692), from their nearest link; "pariente" if
// the words run out.
std::string kin_word(const People& people, PersonId dead, PersonId heir) {
    const std::optional<Kinship> k = kinship(people, dead, heir, Ancestry::kMaxDepth);
    const bool woman = heir >= 1 && heir <= people.size() && people.all()[heir - 1].sex == Sex::Female;
    if (!k) return woman ? "parienta" : "pariente";
    const auto pick = [woman](const char* he, const char* she) { return std::string(woman ? she : he); };
    switch (k->up_a * 10 + k->up_b) {
        case 1: return pick("hijo", "hija");
        case 10: return pick("padre", "madre");
        case 2: return pick("nieto", "nieta");
        case 20: return pick("abuelo", "abuela");
        case 3: return pick("bisnieto", "bisnieta");
        case 30: return pick("bisabuelo", "bisabuela");
        case 11: {
            // P747: a half sibling is «hermana de padre» or «de madre».
            const Person& a = people.all()[dead - 1];
            const Person& b = people.all()[heir - 1];
            const bool mother = a.mother != kNobody && a.mother == b.mother;
            const bool father = a.father != kNobody && a.father == b.father;
            if (mother && father) return pick("hermano", "hermana");
            return pick("hermano", "hermana") + (father ? " de padre" : " de madre");
        }
        case 12: return pick("sobrino", "sobrina");
        case 21: return pick("tío", "tía");
        case 13: return pick("sobrino nieto", "sobrina nieta");
        case 31: return pick("tío abuelo", "tía abuela");
        case 22: return pick("primo", "prima");
        default: return woman ? "parienta" : "pariente";
    }
}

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
    {order_kind::kBurnShared, "quema-compartida", "Quemar el monte que compartís con el castro viejo", "invierno",
     "p0 sitio (compartido), p1 trozo (0 = el de la costumbre, 1-6), p2 1 quemar el primer día bueno / 0 no este año"},
    {order_kind::kDilemmaSpringGap, "dilema-hueco", "Dilema 1 · El hueco de primavera", "cuando se abra",
     "sujeto: la casa; p0 número del dilema, p1 opción (1-4), p2 cantidad"},
    {order_kind::kDilemmaRainOnCrop, "dilema-lluvia", "Dilema 2 · Lluvia sobre la mies", "cuando se abra",
     "p0 número del dilema, p1 opción (1-4), p2 jornadas que se piden (opción 4)"},
    {order_kind::kDilemmaDefaulter, "dilema-casa", "Dilema 3 · La casa que no cumple", "cuando se abra",
     "sujeto: la casa; p0 número del dilema, p1 opción (1-4), p2 jornadas o días"},
    {order_kind::kSuggestWork, "sugerir-obra", "Sugerir una obra a una casa", "cuando quieras",
     "sujeto: una persona de la casa; p0 obra (1 cabaña, 2 abrigo, 3 reparar la cubierta), p1 sitio, p2 diámetro en dm, p3 cubierta"},
    {order_kind::kWorkPriority, "prioridad", "Prioridad de una obra", "cuando quieras",
     "sujeto: la obra; p0 1 urgente, 2 normal, 3 con calma"},
    {order_kind::kWorkForeman, "dirige", "Quién dirige una obra", "cuando quieras", "sujeto: la obra; p0 la persona"},
    {order_kind::kWorkPause, "pausa-obra", "Pausar, seguir o dejar una obra", "cuando quieras",
     "sujeto: la obra; p0 0 pausar, 1 seguir, 2 dejar"},
    {order_kind::kWorkSite, "sitio", "El sitio de la cabaña de una casa", "el día que abre su cabaña",
     "sujeto: la cabaña (obra); p0 el número del sitio"},
    {order_kind::kPersonSlot, "franja", "Lo que hizo la persona que llevas en una franja", "modo persona",
     "sujeto: la persona; p0 franja (0-2), p1 actividad, p2 lugar, p3 minutos (0 = toda)"},
    {order_kind::kPersonMeal, "comida", "Lo que come la persona que llevas", "modo persona",
     "sujeto: la persona; p0 0 almuerzo, 1 cena; p1 % (0, 50, 100)"},
    {order_kind::kPersonNight, "noche", "Dónde pasa la noche la persona que llevas", "modo persona",
     "sujeto: la persona; p0 0 donde su casa, 1 al raso donde está, 2 en vela"},
    {order_kind::kPersonTalk, "hablar", "La persona que llevas habla con alguien", "modo persona",
     "sujeto: quien habla; p0 con quién, p1 tema (1 cómo está, 2 ayuda, 5 cuídame), p2 franja"},
    {order_kind::kPersonWet, "mojado", "Secarse o aguantar mojada", "modo persona",
     "sujeto: la persona; p0 franja, p1 0 secarse primero, 1 aguantar"},
    {order_kind::kTalkAnswer, "responder", "La respuesta a una charla de Una vida", "modo persona",
     "sujeto: la persona; p0 n.º de la charla del día (0 la primera), p1 respuesta 1-3"},
    {order_kind::kZoneMark, "zona", "Marcar una zona de trabajo", "cuando quieras",
     "sujeto: el castro; p0 tipo (0 campo ... 6 piedra), p1 sitio, p2 persona de la casa (campo), p3 gente"},
    {order_kind::kZoneOffer, "ofrecer-zona", "Ofrecer un campo a una casa", "cuando quieras",
     "sujeto: la zona; p0 persona de la casa"},
    {order_kind::kZonePeople, "gente-zona", "Gente por franja en una zona", "cuando quieras",
     "sujeto: la zona; p0 personas por franja (0 = va quien quiera)"},
    {order_kind::kZoneRemove, "quitar-zona", "Dejar una zona", "cuando quieras", "sujeto: la zona"},
    {order_kind::kErrand, "encargo", "Mandar a alguien de encargo", "cuando quieras",
     "sujeto: la persona; p0 encargo (0 explorar ... 5 vigilar), p1 lugar, p2 días"},
    {order_kind::kErrandRecall, "volver", "Llamar de vuelta a quien está de encargo", "cuando quieras",
     "sujeto: la persona"},
    {order_kind::kBurn, "quemar", "Quemar un trozo del monte de lo común", "cuando quieras (se quema en febrero y marzo)",
     "sujeto: el castro; p0 sitio, p1 trozo (0 = el más cerrado, 1-6), p2 0 el primer día bueno, 1 mañana, 2 no quemar este año"},
    {order_kind::kAskHouseField, "quemar-campo", "Pedir a una casa que queme o roce su campo cerrado", "cuando quieras",
     "sujeto: una persona de la casa; p0 0 quemarlo en la ventana, 1 rozarlo ya"},
    {order_kind::kOpenPath, "abrir-senda", "Abrir una senda tapada o cerrada", "cuando quieras", "sujeto: el castro; p0 sitio"},
    {order_kind::kCommandErrand, "mandar", "Mandar un encargo rechazado (con prestigio)", "cuando quieras",
     "sujeto: la persona; p0 encargo, p1 lugar, p2 días (como «encargo»)"},
    {order_kind::kImpose, "imponer", "Imponer una votación perdida (con «Mandas»)", "hasta la próxima asamblea",
     "sujeto: el número de la orden de la propuesta perdida"},
    {order_kind::kChooseGoal, "meta", "Elegir la meta del año", "de la asamblea de primavera a la siguiente",
     "sujeto: el castro; p0 meta (0 techo, 1 siega, 2 leña, 3 paz, 4 año malo, 5 ganado, 6 saber; 255 ninguna)"},
    {order_kind::kDilemmaMarriage, "dilema-boda", "Reserva · Una boda con Alto do Castro", "cuando se abra",
     "sujeto: la casa; p0 número del dilema, p1 opción (1-3), p2 jornadas de ayuda"},
};

const KindInfo* find_kind(std::uint32_t kind) {
    for (const KindInfo& info : kCatalog) {
        if (info.kind == kind) return &info;
    }
    return nullptr;
}

// `text` padded with spaces to `width` characters (UTF-8 aware: accents count once).
std::string padded(const std::string& text, std::size_t width) {
    std::size_t chars = 0;
    for (const char c : text) chars += (static_cast<unsigned char>(c) & 0xC0U) != 0x80U ? 1U : 0U;
    return chars >= width ? text + " " : text + std::string(width - chars, ' ');
}

const char* decline_phrase(std::int64_t reason) {
    switch (reason) {
        case event_kind::work_decline::kHasHouse: return "Ya tenemos casa";
        case event_kind::work_decline::kBusy: return "Ya estamos con la nuestra";
        case event_kind::work_decline::kRoofHolds: return "Nuestra cubierta aguanta";
        case event_kind::work_decline::kNoHurry: return "No vemos la prisa";
        case event_kind::work_decline::kNotSkilled: return "No sabe lo bastante";
        case event_kind::work_decline::kNoPause: return "Sin techo y con el invierno encima, no paramos";
        case event_kind::work_decline::kHasRoof: return "Ya dormimos bajo techo";
        default: return "No";
    }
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

// Decimal text with a comma, for display only (never fed back to the logic).
std::string decimal(Fixed value, int decimals = 1) {
    char text[32];
    std::snprintf(text, sizeof text, "%.*f", decimals, value.to_double());
    std::string out(text);
    for (char& c : out) {
        if (c == '.') c = ',';
    }
    return out;
}

const char* season_upper(Season season) {
    switch (season) {
        case Season::Winter: return "INVIERNO";
        case Season::Spring: return "PRIMAVERA";
        case Season::Summer: return "VERANO";
        case Season::Autumn: return "OTOÑO";
    }
    return "";
}

const char* season_word(Season season) {
    switch (season) {
        case Season::Winter: return "invierno";
        case Season::Spring: return "primavera";
        case Season::Summer: return "verano";
        case Season::Autumn: return "otoño";
    }
    return "";
}

// The system that will carry out each norm (contract §4.1), for the P92 mark.
const char* carried_out_by(std::uint32_t kind) {
    switch (kind) {
        case order_kind::kRoofOrField:
        case order_kind::kHarvestEffort: return "el trabajo";
        case order_kind::kSpringSowing:
        case order_kind::kWinterSowing:
        case order_kind::kClearLand: return "los campos";
        case order_kind::kRationing:
        case order_kind::kHarvestStore:
        case order_kind::kAcornStore: return "la comida";
        case order_kind::kBorrowOxen:
        case order_kind::kHarvestHelp: return "las relaciones entre castros";
        case order_kind::kWinteringStock: return "el ganado";
        case order_kind::kCommonWork: return "las obras";
        case order_kind::kSolsticeFeast: return "las fiestas";
        default: return "su sistema";
    }
}

// Days of food in a range, never more precise than it is (§3.7: "en
// horquilla, no kilos"; calidad 0082, P1292: in days, as the report).
std::string days_band(std::int64_t days) {
    if (days < 7) return "menos de 7 días";
    if (days < 14) return "unos 7–14 días";
    if (days < 30) return "unos 14–30 días";
    if (days < 40) return "unos 30–40 días";
    if (days < 60) return "unos 40–60 días";
    if (days < 80) return "unos 60–80 días";
    if (days < 110) return "unos 80–110 días";
    if (days < 170) return "unos 110–170 días";
    return "más de medio año";
}

// How the weather events are told (tiempo-anual-y-cosechas.md, A-G and T).
const char* weather_text(std::uint32_t code) {
    switch (code) {
        case food_code::kAutumnRain: return "otoño de siembra muy lluvioso: el cereal de invierno nace mal";
        case food_code::kColdSpell: return "ola de frío: hiela días seguidos sobre el cereal";
        case food_code::kLateFrost: return "helada tardía con el cereal espigando";
        case food_code::kSpringRain: return "final de primavera muy lluvioso";
        case food_code::kHarvestRain: return "llueve en la siega: la mies se moja en el campo";
        case food_code::kDrySummer: return "verano muy seco";
        case food_code::kLateRain: return "lluvias de fin de verano sobre el mijo";
        case food_code::kStorm: return "tormenta con granizo sobre parte de los campos";
        default: return "tiempo raro";
    }
}

const char* crop_group(std::uint32_t crop) {
    switch (crop) {
        case food_code::kSpelt:
        case food_code::kBarley: return "se trilla y se guarda el cereal de invierno";
        case food_code::kBean: return "se recogen las habas";
        default: return "se recogen el mijo y el panizo";
    }
}

// Verb of a secondary activity, for "(y 7 hilan mientras tanto)" (P95), in
// singular for one person.
std::string doing_too(const Activity& activity, std::size_t people) {
    const bool one = people == 1;
    if (activity.id == "hilar_tejer") return one ? "hila" : "hilan";
    return std::string(one ? "hace" : "hacen") + " además «" + activity.name + "»";
}

// Number of houses in words, for "Las nueve casas" (P98).
std::string number_word(std::size_t n, bool capital) {
    static constexpr const char* kWords[] = {"cero", "una", "dos", "tres", "cuatro", "cinco", "seis", "siete",
                                             "ocho", "nueve", "diez", "once", "doce", "trece", "catorce",
                                             "quince", "dieciséis", "diecisiete", "dieciocho", "diecinueve",
                                             "veinte"};
    std::string word = n < std::size(kWords) ? kWords[n] : std::to_string(n);
    if (capital && !word.empty() && word[0] >= 'a' && word[0] <= 'z') word[0] = static_cast<char>(word[0] - 'a' + 'A');
    return word;
}

// Children of the working age up to this age "play" when they rest (P95, text only).
constexpr std::int64_t kPlayUntilAge = 12;

}  // namespace

std::string order_kind_name(std::uint32_t kind) {
    if (const KindInfo* info = find_kind(kind)) return info->title;
    if (kind == order_kind::kAskLend) return "Pedir a una casa que preste a otra";  // E2d
    if (kind == order_kind::kAskForgive) return "Pedir a una casa que perdone a otra";
    if (kind == order_kind::kOpenReserve) return "Abrir la reserva a una casa";
    if (kind == order_kind::kLifeAskLoan) return "Tu casa pide a una casa pariente";  // E2d, Una vida
    if (kind == order_kind::kLifeRepay) return "Tu casa devuelve ya lo que debe";
    if (kind == order_kind::kLifeLendAnswer) return "Tu respuesta a una casa pariente que pide";
    if (kind == order_kind::kLifeForgive) return "Tu casa perdona lo que le deben";
    if (kind == order_kind::kAskTrade) return "Proponer a una casa que cambie con otra";  // E3c
    if (kind == order_kind::kLifeOffer) return "Tu casa ofrece un trato";
    if (kind == order_kind::kLifeCounterAnswer) return "Tu respuesta a una contraoferta";
    if (kind == order_kind::kLifeTradeAnswer) return "Tu respuesta a un trato que ofrecen a tu casa";
    if (kind == order_kind::kLifeAskOffer) return "Preguntar qué os darían";
    if (kind == order_kind::kAskAround) return "Preguntar en otro castro por un robo";  // 0085
    if (kind == order_kind::kRaid) return "Ir a por lo robado a su castro";  // P1412
    // C2 (QA mesa-fuera) [→ IRIA]
    if (kind == order_kind::kSpeakForArrival) return "Hablar en la asamblea por quien llega";
    if (kind == order_kind::kArrivalHost) return "Pedir a otra casa que acoja a quien llega";
    if (kind == order_kind::kLifeSpeakFor) return "Dar tu palabra sobre quien llega";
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
        case order_reason::kNoBond: return "no son parientes: entre ellas no se presta, se cambia.";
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
    DeathCauseLoadResult causes = load_death_causes(options.data_dir + "/causas_muerte.json");
    if (!causes) {
        error = causes.error;
        return nullptr;
    }
    CardDataLoadResult card_words = load_card_data(options.data_dir + "/tarjetas.json");
    if (!card_words) {
        error = card_words.error;
        return nullptr;
    }
    std::unique_ptr<TextGame> game(new TextGame(options, std::move(setup)));
    game->causes_ = std::move(causes.table);
    game->card_data_ = std::move(card_words.data);
    return game;
}

std::uint64_t TextGame::checksum(std::span<const std::byte> bytes) noexcept {
    std::uint64_t h = 0xCBF29CE484222325ULL;
    for (const std::byte b : bytes) {
        h ^= static_cast<std::uint64_t>(b);
        h *= 0x100000001B3ULL;
    }
    return h;
}

std::string TextGame::save_path(std::string_view name) {
    if (name.empty()) return "castrolandin.partida";
    std::string path(name);
    const std::size_t slash = path.find_last_of("/\\");
    const std::size_t dot = path.find_last_of('.');
    if (dot == std::string::npos || (slash != std::string::npos && dot < slash) ||
        dot == (slash == std::string::npos ? 0 : slash + 1)) {
        path += ".partida";
    }
    return path;
}

std::vector<std::byte> TextGame::save() const {
    Writer out;
    out.u32(kSaveMagic);
    out.u32(kSaveVersion);
    out.u64(options_.seed);
    out.i32(options_.start_year);
    out.u32(options_.founding.mother_size);
    out.u32(options_.founding.group_size);
    out.i32(options_.founding.history_years);
    out.u32(attempts_);
    out.u32(mother_);
    out.u32(castro_);
    out.i64(start_day_);
    // Version 2: the person mode (P390).
    out.u32(led_);
    out.u8(static_cast<std::uint8_t>(slot_));
    out.u8(visit_leaving_ ? 1 : 0);  // version 3 (P1166)
    out.i64(old_castro_day_);        // version 4 (P1316)
    out.u32(static_cast<std::uint32_t>(decisions_.size()));
    for (const OrderRequest& r : decisions_) {
        out.i64(r.day);
        out.u32(r.kind);
        out.u32(r.target);
        for (const std::int64_t q : r.params) out.i64(q);
    }
    const std::vector<std::byte> core = world_.save();
    out.u64(core.size());
    out.raw(core);
    // Version 5 (despensa v2, D2; P1184, P1212): the larder's derived memory,
    // out of the world's save and hash (empty without larder).
    const std::vector<std::byte> larder = larder_ != nullptr ? larder_->save_memory() : std::vector<std::byte>{};
    out.u64(larder.size());
    out.raw(larder);
    out.u8(options_.founding.sites ? 1 : 0);  // version 6: colocar (P1487; off only for the tests of before)
    // Version 7 (DU12a): the last day as the text reads it, out of the world's
    // save and hash (the food's groups, the construction's day and the zone of
    // each person and slot, empty without them), and the start of the last report and the table «Hoy» compared with.
    const std::vector<std::byte> food_day = food_ != nullptr ? food_->save_day() : std::vector<std::byte>{};
    out.u64(food_day.size());
    out.raw(food_day);
    const std::vector<std::byte> build_day = construction_ != nullptr ? construction_->save_day() : std::vector<std::byte>{};
    out.u64(build_day.size());
    out.raw(build_day);
    const std::vector<std::byte> zone_day = zones_ != nullptr ? zones_->save_day() : std::vector<std::byte>{};
    out.u64(zone_day.size());
    out.raw(zone_day);
    out.i64(report_from_);
    out.u32(static_cast<std::uint32_t>(report_shown_before_.size()));
    for (const std::uint8_t a : report_shown_before_) out.u8(a);
    // Version 8 (ADR 0099): what was chosen on the cards today (presentation, out of the world's save and hash).
    out.u32(static_cast<std::uint32_t>(cards_done_.size()));
    for (const std::uint64_t k : cards_done_) out.u64(k);
    out.u32(static_cast<std::uint32_t>(cards_open_.size()));
    for (const CardOpen& o : cards_open_) {
        out.u64(o.key);
        out.u32(o.arg);
    }
    out.u64(checksum(out.bytes()));
    return out.take();
}

std::unique_ptr<TextGame> TextGame::load(const GameOptions& options, std::span<const std::byte> data,
                                         std::string& error) {
    constexpr const char* kDamaged = "el archivo está dañado";
    Reader head(data);
    if (head.u32() != kSaveMagic || !head.ok()) {
        error = "no es una partida guardada de Castrolandín";
        return nullptr;
    }
    const std::uint32_t version = head.u32();
    if (!head.ok()) {
        error = kDamaged;
        return nullptr;
    }
    if (version < kOldestSaveVersion || version > kSaveVersion) {
        error = "es de otra versión del juego (archivo de formato " + std::to_string(version) +
                "; esta versión lee el formato " + std::to_string(kSaveVersion) + ")";
        return nullptr;
    }
    constexpr std::size_t kTail = 8;
    if (data.size() < 8 + kTail) {
        error = kDamaged;
        return nullptr;
    }
    Reader tail(data.subspan(data.size() - kTail));
    if (tail.u64() != checksum(data.first(data.size() - kTail))) {
        error = std::string(kDamaged) + " (no cuadra su suma de control)";
        return nullptr;
    }

    Reader in(data.subspan(8, data.size() - 8 - kTail));
    GameOptions loaded = options;
    loaded.seed = in.u64();
    loaded.start_year = in.i32();
    loaded.founding.mother_size = in.u32();
    loaded.founding.group_size = in.u32();
    loaded.founding.history_years = in.i32();
    const std::uint32_t attempts = in.u32();
    const SettlementId mother = in.u32();
    const SettlementId castro = in.u32();
    const std::int64_t start_day = in.i64();
    PersonId led = kNobody;
    std::uint8_t slot = 0;
    std::uint8_t leaving = 0;
    std::int64_t old_castro_day = -1;
    std::vector<OrderRequest> decisions;
    if (version >= 2) {
        led = in.u32();
        slot = in.u8();
        if (version >= 3) leaving = in.u8();
        if (version >= 4) old_castro_day = in.i64();
        const std::uint32_t count = in.u32();
        if (!in.ok() || count > 64) {
            error = kDamaged;
            return nullptr;
        }
        for (std::uint32_t i = 0; i < count && in.ok(); ++i) {
            OrderRequest r;
            r.day = in.i64();
            r.kind = in.u32();
            r.target = in.u32();
            for (std::int64_t& q : r.params) q = in.i64();
            decisions.push_back(r);
        }
    }
    const std::uint64_t core_size = in.u64();
    const std::span<const std::byte> core =
        in.ok() && core_size <= in.remaining() ? in.raw(static_cast<std::size_t>(core_size)) : std::span<const std::byte>{};
    std::span<const std::byte> larder_memory;
    if (version >= 5) {
        const std::uint64_t larder_size = in.u64();
        larder_memory = in.ok() && larder_size <= in.remaining() ? in.raw(static_cast<std::size_t>(larder_size))
                                                                 : std::span<const std::byte>{};
    }
    if (version >= 6) {
        const std::uint8_t sites = in.u8();
        if (sites > 1) {
            error = kDamaged;
            return nullptr;
        }
        loaded.founding.sites = sites == 1;
    } else {
        loaded.founding.sites = true;
    }
    std::span<const std::byte> food_day;
    std::span<const std::byte> build_day;
    std::span<const std::byte> zone_day;
    std::int64_t report_from = -1;
    std::vector<std::uint8_t> shown_before;
    if (version >= 7) {
        const auto block = [&in]() {
            const std::uint64_t size = in.u64();
            if (!in.ok() || size > in.remaining()) {
                in.fail();
                return std::span<const std::byte>{};
            }
            return in.raw(static_cast<std::size_t>(size));
        };
        food_day = block();
        build_day = block();
        zone_day = block();
        report_from = in.i64();
        const std::uint32_t shown = in.u32();
        if (!in.ok() || shown > 256) {
            error = kDamaged;
            return nullptr;
        }
        for (std::uint32_t i = 0; i < shown && in.ok(); ++i) shown_before.push_back(in.u8());
    }
    std::vector<std::uint64_t> cards_done;
    std::vector<CardOpen> cards_open;
    if (version >= 8) {
        constexpr std::uint32_t kMaxChosen = 1024;
        const std::uint32_t done = in.u32();
        if (!in.ok() || done > kMaxChosen) {
            error = kDamaged;
            return nullptr;
        }
        for (std::uint32_t i = 0; i < done && in.ok(); ++i) cards_done.push_back(in.u64());
        const std::uint32_t open = in.u32();
        if (!in.ok() || open > kMaxChosen) {
            error = kDamaged;
            return nullptr;
        }
        for (std::uint32_t i = 0; i < open && in.ok(); ++i) {
            CardOpen o;
            o.key = in.u64();
            o.arg = in.u32();
            cards_open.push_back(o);
        }
    }
    if (!in.ok() || !in.at_end() || core.empty() || loaded.founding.group_size == 0 ||
        loaded.founding.mother_size <= loaded.founding.group_size || loaded.founding.mother_size > 100000 ||
        loaded.founding.history_years < 1 || loaded.founding.history_years > 200 || mother == castro) {
        error = kDamaged;
        return nullptr;
    }
    Reader core_head(core);
    if (core_head.u32() != World::kSaveMagic) {
        error = kDamaged;
        return nullptr;
    }
    const std::uint32_t core_version = core_head.u32();
    if (core_version < World::kOldestSaveFormatVersion || core_version > World::kSaveFormatVersion) {
        error = "es de otra versión del juego (mundo de formato " + std::to_string(core_version) +
                "; esta versión lee del " + std::to_string(World::kOldestSaveFormatVersion) + " al " +
                std::to_string(World::kSaveFormatVersion) + ")";
        return nullptr;
    }

    World world{WorldConfig{}};
    const CastroSetup systems = setup_castro(world, 0, options.data_dir);
    if (!systems) {
        error = "no puedo leer los datos del juego: " + systems.error;
        return nullptr;
    }
    systems.construction->set_sites(loaded.founding.sites);  // before loading: the zones read it after (P1484)
    if (!world.load(core)) {
        error = "no se puede cargar: el archivo está dañado o se guardó con otros datos del juego (data/)";
        return nullptr;
    }
    systems.agenda->rebuild_households(world);  // derived, not in the save («de la casa de …» after loading)
    // Version 7 (DU12a): the last day as the text read it, given back to the food
    // the construction and the zones (the concord in the header, the cause in «obras», «hoy:» in «zonas»).
    if ((!food_day.empty() && (systems.food == nullptr || !systems.food->load_day(world, food_day))) ||
        (!build_day.empty() && (systems.construction == nullptr || !systems.construction->load_day(world, build_day))) ||
        (!zone_day.empty() && (systems.zones == nullptr || !systems.zones->load_day(world, zone_day)))) {
        error = kDamaged;
        return nullptr;
    }
    const auto exists = [&](SettlementId id) {
        const auto all = world.settlements().all();
        return std::any_of(all.begin(), all.end(), [&](const Settlement& s) { return s.id == id; });
    };
    if (!exists(mother) || !exists(castro) || systems.assembly->player_settlement() != castro || start_day < 0 ||
        start_day > world.days_elapsed() || world.days_elapsed() - start_day > kMaxGameDays) {
        error = kDamaged;
        return nullptr;
    }
    DeathCauseLoadResult causes = load_death_causes(options.data_dir + "/causas_muerte.json");
    if (!causes) {
        error = "no puedo leer los datos del juego: " + causes.error;
        return nullptr;
    }
    CardDataLoadResult card_words = load_card_data(options.data_dir + "/tarjetas.json");
    if (!card_words) {
        error = "no puedo leer los datos del juego: " + card_words.error;
        return nullptr;
    }

    FoundingSetup setup;
    setup.world.emplace(std::move(world));
    setup.demography = systems.demography;
    setup.naming = systems.naming;
    setup.agenda = systems.agenda;
    setup.assembly = systems.assembly;
    setup.food = systems.food;
    setup.skills = systems.skills;
    setup.construction = systems.construction;
    setup.needs = systems.needs;
    setup.life = systems.life;
    setup.zones = systems.zones;
    setup.prestige = systems.prestige;
    setup.neighbours = systems.neighbours;
    setup.conflicts = systems.conflicts;
    setup.mountain = systems.mountain;
    setup.larder = systems.larder;
    setup.arrivals = systems.arrivals;
    setup.weddings = systems.weddings;
    setup.mother = mother;
    setup.founded = castro;
    setup.start_day = start_day;
    setup.attempts = attempts;
    std::unique_ptr<TextGame> game(new TextGame(loaded, std::move(setup)));
    game->from_save_ = true;  // no opening for a loaded game (P1550)
    game->causes_ = std::move(causes.table);
    game->card_data_ = std::move(card_words.data);
    // A save is made after the report of its day: the loaded game shows that
    // day's news again (Q9, P1101: the line of a theft saved at its stop).
    game->reported_until_ = game->world_.days_elapsed() - 1;
    // Version 7 (DU12a): the last report written again from its first day, with
    // the table «Hoy» compared with (the food's and construction's day, above).
    // Kept as read, so that saving a loaded game gives the same bytes.
    game->report_from_ = report_from;
    game->report_shown_before_ = shown_before;
    game->cards_done_ = std::move(cards_done);  // version 8: what was chosen on the cards today
    game->cards_open_ = std::move(cards_open);
    if (report_from >= start_day && report_from <= game->world_.days_elapsed() && !game->vida()) {
        game->reported_until_ = report_from - 1;
        game->today_shown_ = std::move(shown_before);
    }
    // The larder has no state of the game (ADR 0076): its memory comes from the
    // envelope (version 5, P1184: the same view, arrow, warnings and history as
    // without cutting); from an older save it starts here, with today's view,
    // and no warning of that day again.
    if (game->larder_ != nullptr && game->food_ != nullptr && game->food_->enabled_for(castro)) {
        if (!larder_memory.empty() && !game->larder_->load_memory(game->world_, larder_memory)) {
            error = kDamaged;
            return nullptr;
        }
        if (!game->larder_->enabled_for(castro)) {
            game->larder_quiet_until_ = game->world_.days_elapsed();
            game->larder_->enable(castro);
        }
        game->larder_->observe(game->world_);
    }
    game->note_parties();  // the party of a theft saved at its stop (derived, not in the save)
    // The orders given, as they were recorded: every order of the queue was
    // accepted by submit_order during play.
    for (const Order& o : game->world_.orders().all()) {
        if (o.submitted_day < start_day) continue;
        if (game->life_ != nullptr && game->life_->by_community(o.id)) continue;  // P594: not the player's
        ScriptedOrder scripted;
        scripted.kind = o.kind;
        scripted.target = o.target;
        scripted.params = o.params;
        scripted.day = o.day - start_day;
        scripted.sent = o.submitted_day - start_day;
        game->recorded_.push_back(scripted);
    }
    // P1316 (version 4): the day «el castro viejo» was first named in a chat (-1: not yet).
    if (old_castro_day < -1 || old_castro_day > game->world_.days_elapsed() + 1) {
        error = kDamaged;
        return nullptr;
    }
    game->old_castro_day_ = old_castro_day;
    // The person mode (version 2): who is led, the slot and the decisions of the day.
    if (led != kNobody) {
        const std::span<const Person> all = game->world_.people().all();
        bool fits = led <= all.size() && !all[led - 1].is_dead() && all[led - 1].home == castro &&
                    slot <= agenda_code::kSlots && leaving <= 1 && (leaving == 0 || slot == agenda_code::kEvening);
        const std::int64_t today = game->world_.days_elapsed();
        for (const OrderRequest& r : decisions) {
            // P1100 (E1 of Uxía's QA 2): her 802 and 803 go with her decisions,
            // for the day of the party: tomorrow (said at dawn) or the day
            // after (said the night of the theft); the target is the house robbed.
            // P1449: those of the case of her house (826-829) if she heads it, for tomorrow.
            const bool chase = r.kind == order_kind::kChase || r.kind == order_kind::kEncounter || order_kind::is_theft(r.kind);
            // E2d (§16.6): her 903-906 go with her decisions too.
            const bool economy = r.kind >= order_kind::kLifeAskLoan && r.kind <= order_kind::kLifeForgive;
            // E3c: her table (912-915) goes with them, aimed at a person of the other house.
            const bool table = order_kind::is_life_trade(r.kind);
            fits = fits && (chase   ? (r.day == today + 1 || r.day == today + 2) && r.target >= 1 && r.target <= all.size()
                            : table ? r.day == today + 1 && r.target >= 1 && r.target <= all.size()
                                    : r.day == today + 1 && (order_kind::is_person(r.kind) || economy) && r.target == led);
        }
        if (!fits) {
            error = kDamaged;
            return nullptr;
        }
        game->led_ = led;
        game->slot_ = slot;
        game->visit_leaving_ = leaving != 0;
        game->decisions_ = std::move(decisions);
        if (!game->rebuild_copy()) {
            error = "no se puede rehacer el día de la persona que llevabas";
            return nullptr;
        }
        // The slots before the one saved were shown before saving (P591).
        for (std::size_t k = 0; k < std::min<std::size_t>(slot, agenda_code::kSlots); ++k) {
            const SlotPlan* e = game->copy_systems_.agenda->expected(led, k);
            if (e != nullptr) game->shown_expected_.push_back(e->activity);
        }
    } else if (slot != 0 || leaving != 0 || !decisions.empty()) {
        error = kDamaged;
        return nullptr;
    }
    return game;
}

std::unique_ptr<TextGame> TextGame::load_file(const GameOptions& options, const std::string& given,
                                              std::string& error) {
    constexpr std::uintmax_t kMaxSize = std::uintmax_t{1} << 30;
    std::error_code ec;
    // DU12a (4): the name as «guardar» took it, with or without «.partida».
    std::string path = given;
    if (!std::filesystem::is_regular_file(path, ec)) {
        const std::string named = save_path(given);
        if (named == given || !std::filesystem::is_regular_file(named, ec)) {
            error = "no existe el archivo " + named;
            return nullptr;
        }
        path = named;
    }
    const std::uintmax_t size = std::filesystem::file_size(path, ec);
    if (ec || size > kMaxSize) {
        error = "no puedo leer " + path;
        return nullptr;
    }
    std::ifstream file(path, std::ios::binary);
    std::vector<char> bytes(static_cast<std::size_t>(size));
    if (!file || !file.read(bytes.data(), static_cast<std::streamsize>(bytes.size()))) {
        error = "no puedo leer " + path;
        return nullptr;
    }
    std::unique_ptr<TextGame> game =
        load(options, std::as_bytes(std::span<const char>(bytes)), error);
    if (game == nullptr) {
        error = path + ": " + error;
        return nullptr;
    }
    game->loaded_from_ = path;
    return game;
}

void TextGame::save_game(std::span<const std::string_view> words, std::ostream& out) {
    if (words.size() > 1) {
        out << "El nombre de la partida va sin espacios (por ejemplo: guardar otono).\n";
        return;
    }
    const std::string path = save_path(words.empty() ? std::string_view{} : words[0]);
    const std::vector<std::byte> bytes = save();
    // Written aside and then renamed: a failed save never spoils an older one.
    const std::string temporary = path + ".tmp";
    {
        std::ofstream file(temporary, std::ios::binary | std::ios::trunc);
        file.write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
        file.flush();
        if (!file) {
            out << "No he podido guardar la partida en " << path << ": no puedo escribir ahí.\n";
            std::error_code ignored;
            std::filesystem::remove(temporary, ignored);
            return;
        }
    }
    std::error_code ec;
    std::filesystem::rename(temporary, path, ec);
    if (ec) {
        out << "No he podido guardar la partida en " << path << ": " << ec.message() << ".\n";
        std::error_code ignored;
        std::filesystem::remove(temporary, ignored);
        return;
    }
    (void)write_record(out);
    const std::string again = words.empty() ? std::string("cargar") : "cargar " + std::string(words[0]);
    out << "Partida guardada en " << path << " (" << when_words()
        << "). Para seguirla: «" << again << "» dentro del juego, o galsim_texto --cargar " << path
        << "\n";
}

void TextGame::load_game(std::span<const std::string_view> words, std::ostream& out) {
    if (words.size() > 1) {
        out << "El nombre de la partida va sin espacios (por ejemplo: cargar otono).\n";
        return;
    }
    // DU12a (4): «cargar du12» finds du12.partida first (what «guardar du12» wrote),
    // and else a file of that very name (load_file).
    const std::string named = save_path(words.empty() ? std::string_view{} : words[0]);
    std::error_code ec;
    const std::string given = words.empty() || std::filesystem::is_regular_file(named, ec) ? named : std::string(words[0]);
    std::string error;
    std::unique_ptr<TextGame> loaded = load_file(options_, given, error);
    if (loaded == nullptr) {
        out << "No puedo cargar la partida: " << error << ". Sigues en la partida de antes.\n";
        return;
    }
    const std::string path = loaded->loaded_from_;
    const std::uint64_t reports = reports_;  // the C bridge counts the reports across a load
    *this = std::move(*loaded);
    reports_ = reports;
    out << "Partida cargada de " << path << ": " << when_words() << ".\n";
    (void)write_record(out);
    report(out);
    if (led_ != kNobody) show_slot(out);
}

TextGame::TextGame(const GameOptions& options, FoundingSetup&& setup)
    : options_(options),
      world_(std::move(*setup.world)),
      demography_(setup.demography),
      naming_(setup.naming),
      agenda_(setup.agenda),
      assembly_(setup.assembly),
      food_(setup.food),
      skills_(setup.skills),
      construction_(setup.construction),
      needs_(setup.needs),
      life_(setup.life),
      zones_(setup.zones),
      prestige_(setup.prestige),
      neighbours_(setup.neighbours),
      conflicts_(setup.conflicts),
      mountain_(setup.mountain),
      larder_(setup.larder),
      arrivals_(setup.arrivals),
      weddings_(setup.weddings),
      mother_(setup.mother),
      castro_(setup.founded),
      start_day_(setup.start_day),
      attempts_(setup.attempts),
      reported_until_(setup.start_day - 1) {
    // The sentence of the departure (demo-unreal.md §17.3, 4): who goes up and who stays, as the day 0 has them.
    std::size_t founders = 0;
    std::size_t staying = 0;
    for (const PersonId id : world_.people().living()) {
        const SettlementId home = world_.people().all()[id - 1].home;
        founders += home == castro_;
        staying += home == mother_;
    }
    departure_history_ = "Tras " + std::to_string(options_.founding.history_years) + " años de historia de " + settlement_name(mother_);
    departure_rest_ = ", " + std::to_string(founders) + " personas suben al cerro a fundar " + settlement_name(castro_) + "; en " +
                      settlement_name(mother_) + " quedan " + std::to_string(staying) + ".";
}

std::string TextGame::departure_line() const {
    return from_save_ ? std::string() : departure_history_ + departure_rest_;
}

// QA 0082 (6): the number only with --pruebas or when someone else alive in the same castro
// has the same name (then the commands need it: «encargo 18 ...»; a name alone picks the one
// of Castrolandín). The same rule as unique_name and said_name (P978).
// F1 (QA mesa-fuera): whoever arrives at dawn of the day lived (Una vida, «llevar») is only in the
// copy: the real world names them when it steps that day. The copy names them as the world will (same
// save, same orders, the naming's own stream), so a name the real world does not have yet comes from
// the copy, with the copy's people, houses and partners.
std::string TextGame::name_of(PersonId id) const {
    const PersonalName* name = naming_ != nullptr ? naming_->name_of(id) : nullptr;
    const World* w = &world_;
    const NamingSystem* naming = naming_;
    const DemographySystem* demography = demography_;
    const AgendaSystem* agenda = agenda_;
    if (name == nullptr && copy_ != nullptr && copy_systems_.naming != nullptr) {
        name = copy_systems_.naming->name_of(id);
        w = copy_.get();
        naming = copy_systems_.naming;
        demography = copy_systems_.demography;
        agenda = copy_systems_.agenda;
    }
    if (name == nullptr) return "Sin nombre [" + std::to_string(id) + "]";
    const std::span<const Person> all = w->people().all();
    bool twin = options_.details || id > all.size();
    // P1594: in Una vida her own (her house and first-degree family) never carry the number.
    if (!twin && vida() && led_ != kNobody && id != led_ && id <= all.size() && led_ <= all.size()) {
        const Person& q = all[id - 1];
        const Person& me = all[led_ - 1];
        const bool kin = q.mother == led_ || q.father == led_ || me.mother == id || me.father == id ||
                         (q.mother != kNobody && q.mother == me.mother) || (q.father != kNobody && q.father == me.father) ||
                         (demography != nullptr && demography->partner_of(led_) == id) ||
                         (agenda != nullptr && agenda->household_of(id) != kNobody && agenda->household_of(id) == agenda->household_of(led_));
        if (kin) return name->name;
    }
    // QA regalo B2: who went away by a wedding (out of the world, no castro of his own) carries the
    // number if any living person has his name: he is no longer in any castro to tell them apart.
    bool anywhere = false;
    if (id <= all.size() && all[id - 1].home == kNoSettlement && w == &world_) {
        const Wedding* went = wedding_of_person(id);
        anywhere = went != nullptr && !went->comes;
    }
    for (const PersonId other : w->people().living()) {
        if (twin) break;
        if (other == id || (!anywhere && all[other - 1].home != all[id - 1].home)) continue;
        const PersonalName* theirs = naming->name_of(other);
        twin = theirs != nullptr && theirs->name == name->name;
    }
    return twin ? name->name + " [" + std::to_string(id) + "]" : name->name;
}

std::string TextGame::herd_kin(PersonId dead, PersonId heir) const {
    // P742: the partner first («su mujer», «su marido»); the blood link after.
    if (demography_ != nullptr) {
        const std::span<const PersonId> partners = demography_->partners_of(dead);
        if (!partners.empty() && partners.back() == heir) {
            return world_.people().all()[heir - 1].sex == Sex::Female ? "mujer" : "marido";
        }
    }
    return kin_word(world_.people(), dead, heir);
}

std::string TextGame::looked_at(PersonId id) const {
    const People& people = (copy_ != nullptr ? *copy_ : world_).people();
    if (led_ == kNobody || id == led_ || id < 1 || id > people.size() || led_ > people.size()) return {};
    std::string line = plain_name(id);
    const DemographySystem* families = copy_ != nullptr && copy_systems_.demography != nullptr ? copy_systems_.demography : demography_;
    if (families != nullptr && families->partner_of(led_) == id) {
        line += people.all()[id - 1].sex == Sex::Female ? ", tu mujer" : ", tu marido";
    } else if (kinship(people, led_, id, Ancestry::kMaxDepth)) {
        line += ", tu " + kin_word(people, led_, id);
    }
    return line;
}

std::string TextGame::plain_name(PersonId id) const {
    const PersonalName* name = naming_ != nullptr ? naming_->name_of(id) : nullptr;
    // F1: the arrivals of the day lived are named in the copy only.
    if (name == nullptr && copy_ != nullptr && copy_systems_.naming != nullptr) name = copy_systems_.naming->name_of(id);
    return name != nullptr ? name->name : "Sin nombre [" + std::to_string(id) + "]";
}

std::string TextGame::settlement_name(SettlementId id) const {
    for (const Settlement& s : world_.settlements().all()) {
        if (s.id == id) return s.name;
    }
    return "ningún sitio";
}

// The mourning in words (Iria, ADR 0026 «Frases del duelo tras la QA 5»): «por Ambatus»; a baby
// at the breast, «por la criatura de Clutamo» (its mother), without its name.
std::string TextGame::mourned_words(PersonId dead) const {
    const std::span<const Person> all = world_.people().all();
    if (dead == kNobody || dead > all.size()) return {};
    const Person& d = all[dead - 1];
    const std::int64_t days_old = (d.is_dead() ? d.death_day : world_.days_elapsed()) - d.birth_day;
    if (agenda_ != nullptr && days_old < agenda_->data().params.nursing_days && d.mother != kNobody) {
        return "por la criatura de " + name_of(d.mother);
    }
    return "por " + name_of(dead);
}

// «hasta el 15 de junio»: the last day of a house's mourning (P1592, P1593).
std::string TextGame::mourning_until_words(std::int64_t last) const {
    constexpr const char* kMonths[12] = {"enero", "febrero", "marzo",      "abril",   "mayo",      "junio",
                                         "julio", "agosto",  "septiembre", "octubre", "noviembre", "diciembre"};
    const std::int32_t doy = date_from_days(world_.config().start_year, last).day_of_year;
    return "hasta el " + std::to_string(day_of_month(doy)) + " de " + kMonths[month_of(doy)];
}

std::string TextGame::mourning_days_words(const Event& e) const {
    static const char* const kNumbers[] = {"", "un día", "dos días", "tres días", "cuatro días", "cinco días", "seis días", "siete días"};
    const std::int64_t days = std::max<std::int64_t>(1, e.value - e.day + 1);
    std::string words = days < 8 ? kNumbers[days] : std::to_string(days) + " días";
    if (agenda_ != nullptr && agenda_->harvest_day(date_from_days(world_.config().start_year, e.day).day_of_year) &&
        days < agenda_->data().params.mourning_days) {
        words += ", por la siega";
    }
    return words;
}

std::string TextGame::agenda_slot(PersonId id, std::size_t slot) const {
    const SlotPlan* plan = agenda_ != nullptr ? agenda_->plan(id, slot) : nullptr;
    if (plan == nullptr) return "-";
    const AgendaData& data = agenda_->data();
    // P1546: the evening at the door of a house in mourning, instead of «(Casa)». [→ IRIA] the words.
    // P1548: the evening after a birth, in the house of the child. [→ IRIA] the words.
    const bool today = slot == agenda_code::kEvening && agenda_->planned_day() == world_.days_elapsed();
    const bool wake = today && agenda_->wake_of(id) != kNobody;
    const bool birth = today && !wake && agenda_->birth_visit_of(id) != kNobody;
    // E2 (Iria): the rite, «Duelo (fuera del castro)», without a place.
    const bool rite = data.activities[plan->activity].id == "duelo" && data.places[plan->place].id == "fuera";
    std::string text = data.activities[plan->activity].name +
                       (wake    ? " (ante la casa de " + name_of(house_head(agenda_->wake_of(id))) + ")"
                        : birth ? " (en casa de " + name_of(house_head(agenda_->birth_visit_of(id))) + ")"
                        : rite  ? std::string(" (fuera del castro)")
                                : " (" + data.places[plan->place].name + ")");
    if (plan->secondary != agenda_code::kRest) text += " + " + data.activities[plan->secondary].name;
    return text;
}

// The date of a save: a day being lived by the led person is that day, with
// its slot (QA of Uxía, 7; as «Fin de la partida»).
std::string TextGame::when_words() const {
    if (led_ != kNobody && copy_ != nullptr) {
        static constexpr const char* kWhen[] = {"por la mañana", "por la tarde", "en la velada", "de noche"};
        return format_date_es(copy_->date()) + ", " + kWhen[std::min<std::size_t>(slot_, agenda_code::kSlots)] + ", día " +
               std::to_string(day() + 1) + " de la partida";
    }
    return format_date_es(world_.date()) + ", día " + std::to_string(day()) + " de la partida";
}

void TextGame::intro(std::ostream& out) {
    if (!loaded_from_.empty()) {
        out << "CASTROLANDÍN\n"
            << "Partida cargada de " << loaded_from_ << " (semilla " << options_.seed << "): " << when_words() << ".\n"
            << "Escribe «ayuda» para ver qué puedes hacer.\n";
        // With someone led, straight to the slot being lived: the organiser's
        // report is of the day before (QA 2 of Uxía, 5).
        if (led_ != kNobody) {
            show_slot(out);
            return;
        }
        report(out);
        if (vida()) {
            show_cards(out, false);
        }
        return;
    }
    // QA 0082 (6): no version nor milestone in the title; the tries of the history and the
    // castros' numbers only with --pruebas. The sentence of the departure is departure_line().
    out << "CASTROLANDÍN\n"
        << "Semilla " << options_.seed << ". " << departure_history_;
    if (options_.details) out << " (" << attempts_ << (attempts_ == 1 ? " intento" : " intentos") << " hasta que cuadraron los tamaños)";
    out << departure_rest_ << "\n";
    if (options_.details) {
        out << "Castros: " << settlement_name(mother_) << " es el número " << mother_ << " y " << settlement_name(castro_) << " el "
            << castro_ << ".\n";
    }
    // ADR 0099 (decision 0098, 65a): the card view opens with «Lo que toca» and the queue of cards,
    // the report written (for «parte», «novedades» and the interface) but folded.
    if (options_.cards && !vida() && !cards().empty()) {
        std::ostringstream folded;
        report(folded);
        const std::string& text = last_report_.text;
        out << text.substr(0, last_report_.ends[static_cast<std::size_t>(ReportPart::kHeader)]);
        show_card_queue(out, true);
        return;
    }
    out << "Escribe «ayuda» para ver qué puedes hacer.\n";
    if (vida()) {
        // Una vida: no organiser's report; first, who you are (§3, P476).
        out << "Juegas «Una vida»: eres una persona de " << settlement_name(castro_)
            << ". No mandas en el castro: vives, trabajas y hablas con los tuyos.\n";
        show_cards(out, false);
        return;
    }
    report(out);
}

void TextGame::report(std::ostream& final_out) {
    // The C bridge of block 3 (ADR 0045, P1034): the report is written here, the
    // end of each part marked, and then copied to `final_out` byte for byte.
    std::ostringstream out;
    ReportText parts;
    parts.day = world_.days_elapsed();
    parts.from_day = reported_until_ + 1;
    const auto mark = [&](ReportPart part) { parts.ends[static_cast<std::size_t>(part)] = static_cast<std::size_t>(out.tellp()); };
    const Date date = world_.date();
    out << "\n== " << format_date_es(date) << " · " << season_name_es(season_of(date.day_of_year)) << " · día "
        << day() << " de la partida ==\n";
    mark(ReportPart::kHeader);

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
    mark(ReportPart::kPopulation);

    show_food(out);
    if (const std::string bar = larder_bar(); !bar.empty()) out << bar << "\n";
    if (const std::string bar = wood_bar(); !bar.empty()) out << bar << "\n";
    if (const std::string bar = acorn_bar(); !bar.empty()) out << bar << "\n";
    if (const std::string bar = prestige_bar(); !bar.empty()) out << bar << "\n";
    if (const std::string bar = concord_bar(); !bar.empty()) out << bar << "\n";  // P1350
    if (const std::string bar = goal_bar(); !bar.empty()) out << bar << "\n";     // P1349
    const std::string weather = weather_line();
    if (!weather.empty()) out << weather << "\n";
    if (const std::string eve = mountain_eve_line(); !eve.empty()) out << eve << "\n";
    // The houses that sleep with much cold (P382), one line.
    if (needs_ != nullptr) {
        std::vector<PersonId> cold;
        for (const PersonId id : world_.people().living()) {
            const NeedsSystem::PersonNeeds* n = needs_->person(id);
            if (n == nullptr || world_.people().all()[id - 1].home != castro_ || n->cold <= 6) continue;
            const PersonId house = agenda_ != nullptr ? agenda_->household_of(id) : kNobody;
            if (house != kNobody && std::find(cold.begin(), cold.end(), house) == cold.end()) cold.push_back(house);
        }
        if (!cold.empty()) {
            std::string names;
            for (std::size_t i = 0; i < cold.size(); ++i) {
                names += (i == 0 ? "" : i + 1 == cold.size() ? " y " : ", ") + plain_name(cold[i]);
            }
            out << "Duermen con mucho frío en " << (cold.size() == 1 ? "la casa de " : "las casas de ") << names << ".\n";
        }
    }
    mark(ReportPart::kBar);
    report_from_ = parts.from_day;  // DU12a: what a save needs to write this report again
    report_shown_before_ = today_shown_;
    show_today(out, false);
    mark(ReportPart::kToday);

    // What happened since the last report.
    std::vector<std::string> lines;
    std::map<std::pair<SettlementId, SettlementId>, std::size_t> founders;  // (from, to) -> people
    // New catarros, grouped by day and house (§30: a house with two ill or more, one line).
    std::map<std::pair<std::int64_t, PersonId>, std::vector<const Event*>> colds;
    // The day of each line, to put the news in date order at the end (QA of Uxía:
    // the colds are gathered after the other events).
    std::vector<std::int64_t> line_day;
    // P1098 (Q6): the lines of the war and the deaths of the castro are never cut by «… y N más».
    std::vector<char> keep_line;
    const auto keep_last = [&]() {
        keep_line.resize(lines.size(), 0);
        if (!lines.empty()) keep_line.back() = 1;
    };
    // P1297, P1298: the block of each line, the kind that joins 3 or more in blocks 3 and 4, and who
    // it is about (a person or a house, for the camera; c_game.h, galsim_line).
    std::vector<NewsInfo> info;
    const auto tag_from = [&](std::size_t from, const NewsInfo& li) {
        info.resize(lines.size());
        for (std::size_t i = from; i < lines.size(); ++i) info[i] = li;
    };
    std::vector<const Event*> firewood;  // gathered after the loop (P510)
    // P986: the paths that change to the same state the same day, one line: (day, state) -> sites.
    std::map<std::pair<std::int64_t, std::uint8_t>, std::vector<std::uint8_t>> mountain_paths;
    // P1011: the patches of a site that reach closed scrub the same day: (day, site) -> indices.
    std::map<std::pair<std::int64_t, std::uint8_t>, std::vector<std::uint8_t>> mountain_scrub;
    // The houses that rebuild their herd, by (day, value), gathered after the loop (P694).
    std::map<std::pair<std::int64_t, std::int64_t>, std::vector<PersonId>> rebuilds;
    // P746: today's move lines, to join the herd's lines to them.
    struct MoveLine {
        std::size_t line = 0;
        SettlementId to = kNoSettlement;
        std::uint32_t reason = 0;
        bool dowry = false;
    };
    std::map<std::pair<std::int64_t, PersonId>, MoveLine> moves;
    std::map<std::int64_t, std::pair<std::int64_t, std::int64_t>> herd_days;  // P744: castro's (75, 76) by day
    std::int64_t line_of = reported_until_ + 1;
    const auto tag_lines = [&](std::int64_t next) {
        while (line_day.size() < lines.size()) line_day.push_back(line_of);
        line_of = next;
    };
    std::vector<std::uint32_t> story;
    std::vector<std::uint8_t> step;  // QA 2 of the theft, point 10
    std::vector<char> child_line;    // P1620: of a conflict born of the case's claim
    std::vector<std::uint64_t> same;  // P1622: the same voice
    const auto story_resize = [&]() {
        story.resize(lines.size(), 0);
        step.resize(lines.size(), 0);
        child_line.resize(lines.size(), 0);
        same.resize(lines.size(), 0);
    };
    // Q16: the second part of a line («…\n…») waits for the wounds that follow it
    // (P1620: in its story, under them).
    std::string deferred;
    std::int64_t deferred_day = -1;
    std::uint32_t deferred_story = 0;
    bool deferred_child = false;
    bool deferred_fresh = false;
    const auto flush_deferred = [&]() {
        if (deferred.empty()) return;
        lines.push_back(deferred);
        keep_last();
        story_resize();
        story.back() = deferred_story;
        step.back() = deferred_story != 0 ? kPlaceDeferred : std::uint8_t{0};
        child_line.back() = deferred_child ? 1 : 0;
        deferred.clear();
    };
    // P1441: the case's events of a stop of today are told in the stop, not here.
    std::vector<std::size_t> in_stop;
    if (war_on()) {
        for (const CaseStop& stop : case_stops(*conflicts_, world_, today)) in_stop.insert(in_stop.end(), stop.events.begin(), stop.events.end());
    }
    const Event* const log_base = world_.events().events().data();
    for (const Event& e : world_.events().between(reported_until_ + 1, today)) {
        if (!deferred.empty() && (e.kind != event_kind::kWound || e.day != deferred_day)) flush_deferred();
        tag_lines(e.day);
        const std::size_t lines_before = lines.size();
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
                // Babies in weeks (P95); the cause only when the core knows it.
                const std::int64_t days_old = e.day - p.birth_day;
                const std::int64_t years = People::age_years(p, e.day);
                const std::string age = days_old < 7     ? "a los " + std::to_string(days_old) + " días de nacer"
                                        : years < 1      ? "a las " + std::to_string(days_old / 7) + " semanas de nacer"
                                        : years == 1     ? "de 1 año"
                                                         : "de " + std::to_string(years) + " años";
                if (e.value == death_cause::kViolence && p.home == castro_) {
                    lines.push_back(when + violent_death_line(e));  // stage 4a (§16.5, P783)
                    keep_last();
                    break;
                }
                if (e.value == death_cause::kHunger && p.home == castro_) {
                    lines.push_back(when + hunger_death_line(e, age));  // P1861: with its chain of causes
                    keep_last();
                    break;
                }
                std::string line = when + "muere " + name_of(e.subject) + ", " + age + ", en " + settlement_name(p.home);
                if (e.value == death_cause::kChildbirth) {
                    line += ", al dar a luz";
                } else if (e.value == death_cause::kHunger) {
                    line += ", de hambre";
                } else if (e.value == death_cause::kRespiratory) {
                    line += ", del mal de pecho";
                } else if (e.value == death_cause::kBackground && causes_) {
                    // How people would tell a child's death (P104): not a diagnosis.
                    const DeathCause* cause = causes_->told_cause(world_, p);
                    if (cause != nullptr && !cause->phrase.empty()) line += ", " + cause->phrase;
                }
                lines.push_back(line + ".");
                if (p.home == castro_) keep_last();  // the deaths of the castro, never cut (P1098)
                break;
            }
            case event_kind::kArrival:
            case event_kind::kArrivalDecided:
            case event_kind::kArrivalLeft:
            case event_kind::kOrphanArrives:
            case event_kind::kArrivalProvision:
                // ADR 0091 (§7.1, Iria §15.1).
                if (const std::string seed = arrival_seed_line(e); !seed.empty()) lines.push_back(when + seed);
                if (const std::string line = arrival_line(e); !line.empty()) lines.push_back(when + line);
                break;
            case event_kind::kNeighbourMarriage:
                // CF18-b (ADR 0094, Iria §18.12).
                if (const std::string line = wedding_line(e); !line.empty()) lines.push_back(when + line);
                break;
            case event_kind::kMourning: {
                // P854, P1549, E1 (Iria): the first day of a house's mourning, by whom and how long;
                // nothing of the rite. «(un día, por la siega)» when the harvest leaves one day.
                if (e.object == kNobody || e.object > world_.people().size()) break;
                lines.push_back(when + "la casa de " + name_of(e.object) + " guarda duelo " +
                                mourned_words(static_cast<PersonId>(e.subject)) + " (" + mourning_days_words(e) + ").");
                keep_last();
                break;
            }
            case event_kind::kUnion:
                if (wedding_told(e)) break;  // CF18-b: the wedding's line tells it
                lines.push_back(when + name_of(e.subject) + " y " + name_of(e.object) + " forman pareja; viven en " +
                                settlement_name(static_cast<SettlementId>(e.value)) + ".");
                break;
            case event_kind::kSettlementFounded:
                lines.push_back(when + "se funda " + settlement_name(e.subject) + ".");
                break;
            case event_kind::kMove: {
                if (wedding_told(e)) break;  // CF18-b: the wedding's line tells it
                const std::uint32_t reason = event_kind::move_reason_of(e.value);
                moves[{e.day, e.subject}] = MoveLine{lines.size(), static_cast<SettlementId>(e.object), reason, false};
                const SettlementId from = event_kind::move_origin(e.value);
                if (reason == event_kind::move_reason::kFounding) {
                    ++founders[{from, e.object}];
                    break;
                }
                // ADR 0091: who comes to ask, goes back or comes as an orphan has its own line.
                if (reason == event_kind::move_reason::kArrival || reason == event_kind::move_reason::kReturn ||
                    reason == event_kind::move_reason::kOrphan) {
                    break;
                }
                std::string why = reason == event_kind::move_reason::kUnion          ? ", con su pareja"
                                  : reason == event_kind::move_reason::kFollowsParent ? ", con su familia"
                                                                                      : "";
                lines.push_back(when + name_of(e.subject) + " deja " + settlement_name(from) + " y se va a vivir a " +
                                settlement_name(e.object) + why + ".");
                break;
            }
            case event_kind::kWeather:
                if (e.subject != 0 && e.subject != castro_) break;
                lines.push_back(when + weather_text(e.object) + ".");
                break;
            case event_kind::kHarvest: {
                // One line per harvest day and group of crops, without kilos (§3.7).
                const std::string line = when + crop_group(e.object) + " en " + settlement_name(castro_) + ".";
                if (std::find(lines.begin(), lines.end(), line) == lines.end()) {
                    lines.push_back(line);
                    // P1862: the winter harvest after a bad year closes it in «Lo importante» (block 1).
                    if (e.object == food_code::kSpelt || e.object == food_code::kBarley) {
                        if (const std::string year = year_end_line(e.day); !year.empty()) {
                            tag_from(lines_before, news_info(e));
                            lines.push_back(when + year);
                            tag_from(lines.size() - 1, NewsInfo{1});
                            keep_last();
                        }
                    }
                }
                break;
            }
            case event_kind::kHungerHouse:  // P1861
                if (const std::string line = hunger_house_line(e); !line.empty()) lines.push_back(when + line);
                break;
            case event_kind::kWeddingPostponed:  // P1861
                if (const std::string line = wedding_put_off_line(e); !line.empty()) lines.push_back(when + line);
                break;
            case event_kind::kFoodShortage:
                if (static_cast<SettlementId>(e.object) != castro_) break;
                // P1535: the house's caution, never «no llega» against the larder's rule ([→ IRIA]).
                lines.push_back(when + "en la casa de " + plain_name(e.subject) + " racionan y comen bellota, por si no llegan a " +
                                harvest_words(e.day) + ".");
                break;
            case event_kind::kSeedEaten:
                if (static_cast<SettlementId>(e.object) != castro_) break;
                {
                    const std::string line = "en la casa de " + plain_name(e.subject) + " se comen parte de la simiente.";
                    bool seen = false;
                    for (const std::string& l : lines) seen = seen || l.ends_with(line);
                    if (!seen) lines.push_back(when + line);
                }
                break;
            case event_kind::kSownLess: {
                // P1231 (Iria): without cutting the time.
                static constexpr const char* kSownCrop[food_code::kCrops] = {"escanda", "cebada", "mijo", "panizo", "habas"};
                const std::span<const Person> all = world_.people().all();
                if (e.subject < 1 || e.subject > all.size() || all[e.subject - 1].home != castro_ || e.object >= food_code::kCrops) break;
                lines.push_back(when + "la casa de " + plain_name(e.subject) + " sembró menos " + kSownCrop[e.object] +
                                ": no le quedaba simiente.");
                break;
            }
            case event_kind::kLoan:
            case event_kind::kLoanRefused:
            case event_kind::kRepaid:
            case event_kind::kDebtOverdue:
            case event_kind::kDebtForgiven:
                if (std::string line = debt_event_line(e); !line.empty()) {
                    line[0] = static_cast<char>(line[0] - 'A' + 'a');  // after «fecha: »
                    line = when + line;
                    if (std::find(lines.begin(), lines.end(), line) == lines.end()) lines.push_back(line);
                }
                break;
            case event_kind::kFoodHelp:
                lines.push_back(when + "la casa de " + plain_name(e.subject) + " ayuda con comida a la de " +
                                plain_name(e.object) + ", que se había quedado sin nada.");
                break;
            case event_kind::kFeast: {
                if (e.object == food_code::kFirstPasturesFeast) {
                    const std::string line =
                        when + "se saca el ganado a los pastos bajos; por la noche, comida juntos en el castro.";
                    if (std::find(lines.begin(), lines.end(), line) == lines.end()) {
                        lines.push_back(line);
                        tag_from(lines.size() - 1, NewsInfo{4});  // P1643: the calendar, the usual
                    }
                    if (e.value == 0) {
                        lines.push_back(when + "la casa de " + plain_name(e.subject) +
                                        " la celebra con lo de cada día: no está para gastar.");
                        tag_from(lines.size() - 1, house_news(static_cast<PersonId>(e.subject), 3, news_group::kPlainFeast));
                    }
                    break;
                }
                const std::string line = when + (e.object == food_code::kHarvestFeast ? "banquete de fin de siega"
                                                                                        : "banquete del solsticio") +
                                         ": cada casa pone su parte.";
                if (std::find(lines.begin(), lines.end(), line) == lines.end()) lines.push_back(line);
                break;
            }
            case event_kind::kWorkOpened: {
                if (e.object == 0) break;
                // P1616: a hut with colocar is not begun the day of its card: the house «va a levantar su cabaña».
                const ConstructionSystem::Work* w = construction_ != nullptr ? construction_->find(e.subject) : nullptr;
                if (w != nullptr && sites_on() && construction_->sites() && construction_->data().works[w->type].cls == build_code::kHouse) {
                    lines.push_back(when + "la casa de " + plain_name(e.object) + " va a levantar su cabaña.");
                    tag_from(lines.size() - 1, house_news(static_cast<PersonId>(e.object), 3, news_group::kHutOpened));
                    break;
                }
                lines.push_back(when + "la casa de " + plain_name(e.object) + " empieza " + work_label(e.subject) + ".");
                break;
            }
            case event_kind::kHousing: {
                const std::string house = "la casa de " + plain_name(e.subject);
                switch (e.value) {
                    case build_code::kOldCastro: lines.push_back(when + house + " duerme en " + settlement_name(mother_) + "."); break;
                    case build_code::kInShelter: lines.push_back(when + house + " duerme en un abrigo."); break;
                    case build_code::kWithKin: {
                        const ConstructionSystem::Work* w = construction_ != nullptr ? construction_->find(e.object) : nullptr;
                        lines.push_back(when + house + " duerme con " +
                                        (w != nullptr && w->owner != kNobody ? "la de " + plain_name(w->owner) : std::string("parientes")) +
                                        ".");
                        break;
                    }
                    case build_code::kOwnHabitable: lines.push_back(when + house + " ya duerme bajo su techo."); break;
                    default: break;  // own and finished: told by the last task
                }
                break;
            }
            case event_kind::kWorkDamage:
                // The fire's (M1c) was told the day before by the mountain («Una chispa prendió la cubierta…»).
                if ((static_cast<std::uint64_t>(e.value) >> 32) == event_kind::work_damage::kFire) break;
                lines.push_back(when + "un temporal se lleva parte de la cubierta de " + work_label(e.subject) + ".");
                break;
            case event_kind::kWorkCondition: {
                const std::string work = work_label(e.subject);
                if (e.value == build_code::kLeaking) lines.push_back(when + "la cubierta de " + work + " gotea.");
                if (e.value == build_code::kRoofless) lines.push_back(when + work + " se queda sin cubierta.");
                if (e.value == build_code::kTwisted) {
                    lines.push_back(when + "los postes de " + work + " se pudren por el pie y la casa se ladea.");
                }
                break;
            }
            case event_kind::kWorkClosed:
                if (e.value == event_kind::work_close::kRuined) lines.push_back(when + work_label(e.subject) + " se viene abajo.");
                if (e.value == event_kind::work_close::kLeft) lines.push_back(when + "se deja " + work_label(e.subject) + ".");
                if (e.value == event_kind::work_close::kFinished) lines.push_back(when + "queda arreglada la cubierta: " + work_label(e.subject) + ".");
                if (e.value == event_kind::work_close::kDismantled) {  // P1618 ([→ IRIA])
                    lines.push_back(when + "desmontan " + work_label(e.subject) + ": la nueva se levanta en el mismo sitio.");
                }
                break;
            case event_kind::kCatarro: {
                if (world_.people().all()[e.subject - 1].home != castro_) break;
                const PersonId house = agenda_ != nullptr ? agenda_->household_of(e.subject) : kNobody;
                colds[{e.day, house != kNobody ? house : e.subject}].push_back(&e);
                break;
            }
            case event_kind::kChestIllness:
                if (world_.people().all()[e.subject - 1].home != castro_) break;
                lines.push_back(when + "a " + name_of(e.subject) + " se le complica la calentura: mal de pecho, grave.");
                break;
            case event_kind::kExhaustion: {
                const Person& p = world_.people().all()[e.subject - 1];
                if (p.home != castro_) break;
                lines.push_back(when + name_of(e.subject) + (p.sex == Sex::Female ? " acaba el día agotada" : " acaba el día agotado") +
                                ": rendirá la mitad y se equivocará más mientras no descanse.");
                break;
            }
            case event_kind::kWorkHandedOver:
                lines.push_back(when + "la casa de " + plain_name(static_cast<PersonId>(e.value)) +
                                " ya tiene otra cabaña a medias y pasa esta (obra " + std::to_string(e.subject) +
                                ") a la de " + plain_name(e.object) + ", pariente suya.");
                break;
            case event_kind::kWorkDeclined:
                lines.push_back(when + "orden " + std::to_string(e.subject) + ": " +
                                (e.object != 0 ? "en la casa de " + plain_name(e.object) + " dicen" : std::string("dicen")) +
                                " «" + decline_phrase(e.value) + "».");
                break;
            case event_kind::kGoal:
                if (const std::string line = goal_event_line(e); !line.empty()) lines.push_back(when + line);
                break;
            case event_kind::kConcord:
                if (const std::string line = concord_event_line(e); !line.empty()) lines.push_back(when + line);
                break;
            case event_kind::kPrestigeSeason:
            case event_kind::kRankChange:
            case event_kind::kRivalVoice:
            case event_kind::kPrestigeSpent:
            case event_kind::kSeasonClose:
            case event_kind::kCommandFailed:
                if (const std::string line = command_event_line(e); !line.empty()) lines.push_back(when + line);
                break;
            case event_kind::kBurn:
            case event_kind::kFireEscape:
            case event_kind::kNeighbourBurn:
            case event_kind::kSoilLoss:
                if (const std::string line = mountain_event_line(e); !line.empty()) lines.push_back(when + line);
                break;
            case event_kind::kMountainStage:
            case event_kind::kCleared:
                if (mountain_value::kind_of(e.value) == mountain_code::kPath) {
                    const std::uint8_t state =
                        e.kind == event_kind::kCleared ? mountain_code::kOpen : mountain_value::stage_of(e.value);
                    mountain_paths[{e.day, state}].push_back(mountain_value::site_of(e.value));
                    break;
                }
                if (e.kind == event_kind::kMountainStage && mountain_value::kind_of(e.value) == mountain_code::kPatch &&
                    mountain_value::stage_of(e.value) == mountain_code::kScrub) {
                    mountain_scrub[{e.day, mountain_value::site_of(e.value)}].push_back(mountain_value::index_of(e.value));
                    break;
                }
                if (const std::string line = mountain_event_line(e); !line.empty()) lines.push_back(when + line);
                break;
            case event_kind::kZoneMarked:
            case event_kind::kZoneOffered:
            case event_kind::kZoneChanged:
            case event_kind::kErrandAnswer:
            case event_kind::kErrandBack:
            case event_kind::kStockpile:
                if (const std::string line = zone_event_line(e); !line.empty()) lines.push_back(when + line);
                break;
            case event_kind::kConflictOpened:
            case event_kind::kConflictClosed:
            case event_kind::kNeighbourMediation:
            case event_kind::kSetAside:
            case event_kind::kLeaveWarning:
                if (const std::string line = conflict_event_line(e); !line.empty()) {
                    const std::size_t cut = line.find('\n');
                    lines.push_back(when + line.substr(0, cut));
                    if (cut != std::string::npos) {
                        keep_last();
                        deferred = when + line.substr(cut + 1);
                        deferred_day = e.day;
                        deferred_fresh = true;
                    }
                }
                break;
            case event_kind::kCattleTheft:
            case event_kind::kPenTheft:  // P1411: the enclosure's line replaces the theft heard
            case event_kind::kChase:
            case event_kind::kStanceChange:
            case event_kind::kAskToGo:
            case event_kind::kWound:
            case event_kind::kTheftKnowledge:  // 0085 (P1413-P1417)
            case event_kind::kTheftClue:
            case event_kind::kAccusation:
            case event_kind::kShowHerd:
            case event_kind::kCaseClosed:
            case event_kind::kAskBack:  // P1443
            case event_kind::kRaidAnswer:  // P1412
            case event_kind::kRaid:
                if (std::find(in_stop.begin(), in_stop.end(), static_cast<std::size_t>(&e - log_base)) != in_stop.end()) break;
                // Stage 4 of C1 (§16.5): each line once a day (two of theirs wounded say it once).
                if (const std::string line = war_event_line(e); !line.empty() &&
                                                                std::find(lines.begin(), lines.end(), when + line) == lines.end()) {
                    lines.push_back(when + line);
                    // P1297: a theft between others (subject 0, heard) is news of what changes, not of the castro.
                    if (e.kind == event_kind::kCattleTheft && e.subject == 0) {
                        tag_from(lines.size() - 1, NewsInfo{3, news_group::kTheftAway});
                    } else if (e.kind == event_kind::kWound && (chase_code::wound_phase_of(e.value) == chase_code::kPhaseCured ||
                                                                chase_code::wound_phase_of(e.value) == chase_code::kPhaseSequel)) {
                        // P1622: a cure is a health line (news_info), cut like the usual.
                    } else {
                        keep_last();
                    }
                }
                break;
            case event_kind::kFirewood:
                firewood.push_back(&e);
                break;
            case event_kind::kHerdInherited: {
                // P692, P742, P743, P746. After a death, joined to its line: «muere
                // Burnus [43], …: su ganado (2 vacas y 6 ovejas) queda en su casa, con
                // Deocena [44], su mujer». After a move, joined to the move's line
                // (one line with where, with whom, what goes and what stays).
                // ADR 0091 (P1574): who came asking to stay and goes leaves the share of the house
                // that took them in with it; nothing to tell (it was never theirs).
                if (const auto gone = moves.find({e.day, e.subject});
                    gone != moves.end() && gone->second.reason == event_kind::move_reason::kReturn) {
                    break;
                }
                const std::string heads = heads_text(e.value);
                if (heads.empty()) break;
                const std::uint8_t how = herd_value::how(e.value);
                const bool same_house = how == herd_value::kToFamily && (e.value & herd_value::kSameHouse) != 0;
                std::string heir;
                if (how == herd_value::kToCastro) {
                    heir = "la casa de " + name_of(house_head(e.object)) + ", la que menos tenía";
                } else {
                    heir = name_of(e.object) + ", su " + herd_kin(e.subject, e.object);
                    if (how == herd_value::kToFamily && !same_house) {
                        const PersonId head = house_head(e.object);
                        if (head != kNobody && head != e.object) heir += ", de la casa de " + name_of(head);
                    }
                }
                // Where what is left stays: «queda en su casa, con …», «queda para …».
                const std::string stays = how == herd_value::kToCastro ? "queda en el castro, para " + heir
                                          : same_house                 ? "queda en su casa, con " + heir
                                                                       : "queda para " + heir;
                const std::string death = when + "muere " + name_of(e.subject) + ",";
                bool joined = false;
                for (auto it = lines.rbegin(); it != lines.rend(); ++it) {
                    if (!it->starts_with(death) || !it->ends_with(".")) continue;
                    it->pop_back();
                    *it += how == herd_value::kToCastro ? "; no tenía parientes aquí: el castro da su ganado (" + heads + ") a " + heir + "."
                           : same_house                 ? ": su ganado (" + heads + ") queda en su casa, con " + heir + "."
                                                        : ": su ganado (" + heads + ") pasa a " + heir + ".";
                    joined = true;
                    break;
                }
                if (joined) break;
                const auto move = moves.find({e.day, e.subject});
                if (move != moves.end() && move->second.line < lines.size()) {
                    std::string& line = lines[move->second.line];
                    if (move->second.dowry) {
                        line.pop_back();
                        line += "; lo demás (" + heads + ") " + stays + ".";
                    } else if (move->second.reason == event_kind::move_reason::kUnion) {
                        const PersonId partner = demography_ != nullptr ? demography_->partner_of(e.subject) : kNobody;
                        line = when + name_of(e.subject) + " se va a " + settlement_name(move->second.to) +
                               (partner != kNobody ? " con " + name_of(partner) : std::string()) +
                               " sin llevarse ganado (lo que le toca al casarse no llega a una cabeza); lo suyo (" + heads +
                               ") " + stays + ".";
                    } else {
                        line.pop_back();
                        line += ": lo que no se lleva (" + heads + ") " + stays + ".";
                    }
                    break;
                }
                lines.push_back(when + (how == herd_value::kToCastro
                                            ? name_of(e.subject) + " no deja parientes aquí: el castro da lo que no se lleva (" +
                                                  heads + ") a " + heir
                                            : "lo que " + name_of(e.subject) + " no se lleva (" + heads + ") " + stays) +
                                ".");
                break;
            }
            case event_kind::kHerdDowry: {
                // P693, P746.
                if (wedding_told(e)) break;  // CF18-b: «se lleva dos cabras» in the wedding's line
                const std::string heads = heads_text(e.value);
                if (heads.empty()) break;
                if (herd_value::how(e.value) == herd_value::kIn) {
                    lines.push_back(when + name_of(e.subject) + " llega de " + settlement_name(e.object) + " y trae " +
                                    heads + ".");
                    break;
                }
                // kLeft (ADR 0063 §12.1.7): object is the castro it goes to, not a partner.
                const std::string with = e.object != 0 && herd_value::how(e.value) != herd_value::kLeft
                                             ? " con " + name_of(e.object)
                                             : std::string();
                const auto move = moves.find({e.day, e.subject});
                if (move != moves.end() && move->second.line < lines.size()) {
                    lines[move->second.line] = when + name_of(e.subject) + " se va a " + settlement_name(move->second.to) +
                                               with + " y lleva " + heads + ".";
                    move->second.dowry = true;
                } else {
                    lines.push_back(when + name_of(e.subject) + " se va" + with + " y lleva " + heads + ".");
                }
                break;
            }
            case event_kind::kHerdRebuild:
                if (static_cast<SettlementId>(e.object) != castro_) break;
                if (e.subject == kNobody) {
                    herd_days[e.day].first = e.value;  // P744: one line per day, below
                } else {
                    rebuilds[{e.day, e.value}].push_back(e.subject);
                }
                break;
            case event_kind::kHerdSurplus:
                if (static_cast<SettlementId>(e.object) == castro_) herd_days[e.day].second = e.value;
                break;
            case event_kind::kHerdSlaughter:  // P1302: every slaughter day, one line
                if (static_cast<SettlementId>(e.object) == castro_) lines.push_back(when + herd_slaughter_line(e));
                break;
            case event_kind::kAcornYear:
                if (static_cast<SettlementId>(e.subject) == castro_) lines.push_back(when + acorn_year_line(e));
                break;
            case event_kind::kAcornFull:
                if (static_cast<SettlementId>(e.object) == castro_) lines.push_back(when + acorn_full_line(e));
                break;
            case event_kind::kOrderApplied:
                if (order_kind::is_proposal(static_cast<std::uint32_t>(e.value))) break;  // in the assembly block
                if (static_cast<std::uint32_t>(e.value) >= order_kind::kStance &&
                    static_cast<std::uint32_t>(e.value) <= order_kind::kEncounter) {
                    if (const std::string line = war_order_line(e); !line.empty()) lines.push_back(when + line);
                    break;
                }
                if (order_kind::is_zone(static_cast<std::uint32_t>(e.value))) break;      // the zone's own line
                if (order_kind::is_command(static_cast<std::uint32_t>(e.value))) break;   // the errand's or the imposition's line
                // 0085: acusar, ver-ganado and dejarlo have the theft's own line.
                // P1443: preguntar too (its line is the one who comes back), save with --pruebas.
                if (static_cast<std::uint32_t>(e.value) == order_kind::kRaid) break;  // P1412: the house's answer (127) says it
                if (static_cast<std::uint32_t>(e.value) == order_kind::kAskTrade) break;  // C2: the trade's own line (100/101) says it
                if (order_kind::is_theft(static_cast<std::uint32_t>(e.value)) &&
                    (static_cast<std::uint32_t>(e.value) != order_kind::kAskAround || !options_.details)) {
                    break;
                }
                if (static_cast<std::uint32_t>(e.value) == order_kind::kWorkSite) {  // QA 6 C4: which house, which site
                    // P1616: the day after the card says where every hut went (sited_lines); the order
                    // itself, only with --pruebas.
                    if (!options_.details) break;
                    if (const std::string line = site_order_line(static_cast<OrderId>(e.subject)); !line.empty()) {
                        lines.push_back(when + line);
                        break;
                    }
                }
                lines.push_back(when + "orden " + std::to_string(e.subject) + " («" +
                                order_kind_name(static_cast<std::uint32_t>(e.value)) + "»): aplicada.");
                break;
            case event_kind::kOrderRejected:
                if (order_kind::is_proposal(event_kind::order_kind_of(e.value)) &&
                    (event_kind::order_reason_of(e.value) == order_reason::kPostponed ||
                     event_kind::order_reason_of(e.value) == order_reason::kDeclined)) {
                    break;  // in the assembly block
                }
                if ((order_kind::is_build(event_kind::order_kind_of(e.value)) ||
                     order_kind::is_zone(event_kind::order_kind_of(e.value)) ||
                     event_kind::order_kind_of(e.value) == order_kind::kCommandErrand) &&
                    event_kind::order_reason_of(e.value) == order_reason::kDeclined) {
                    break;  // the house's own words (kWorkDeclined, kErrandAnswer)
                }
                if (event_kind::order_kind_of(e.value) >= order_kind::kStance &&
                    event_kind::order_kind_of(e.value) <= order_kind::kEncounter) {
                    if (const std::string line = war_order_line(e); !line.empty()) lines.push_back(when + line);
                    break;
                }
                {
                    // QM18: the mountain's rejections with their reason.
                    const std::uint32_t kind = event_kind::order_kind_of(e.value);
                    const bool not_possible = event_kind::order_reason_of(e.value) == order_reason::kNotPossible;
                    const std::string why = not_possible && kind == order_kind::kOpenPath
                                                ? "la senda no está tapada ni cerrada, o ya se está abriendo."
                                            : not_possible && kind == order_kind::kBurn
                                                ? "ese monte se quemó hace nada y aún está negro, o se lleva a la asamblea."
                                                : order_reason_text(event_kind::order_reason_of(e.value));
                    lines.push_back(when + "orden " + std::to_string(e.subject) + " («" + order_kind_name(kind) + "»): rechazada; " + why);
                }
                break;
            case event_kind::kOrderCancelled:
                lines.push_back(when + "orden " + std::to_string(e.subject) + " («" +
                                order_kind_name(static_cast<std::uint32_t>(e.value)) + "»): anulada.");
                break;
            default:
                break;
        }
        tag_from(std::max(lines_before, info.size()), news_info(e));  // what the case did not tag itself
        for (std::size_t i = lines_before; i < info.size(); ++i) news_origin(e, info[i]);  // decision 0102
        if (lines.size() > lines_before || deferred_fresh) {  // P1451: the lines of a theft go together
            // P1622: a cure leaves the story (a health line); how the wounded ended, «robos» says it.
            const bool cure = e.kind == event_kind::kWound && (chase_code::wound_phase_of(e.value) == chase_code::kPhaseCured ||
                                                               chase_code::wound_phase_of(e.value) == chase_code::kPhaseSequel);
            const std::uint32_t st = cure ? 0U : story_of(e, static_cast<std::size_t>(&e - log_base));
            bool child = false;
            const std::uint8_t place = story_place(e, st, child);
            // P1622: the rumour of the beast, one voice per neighbour.
            const std::uint64_t voice = e.kind == event_kind::kTheftClue && theft_code::clue_of(e.value) == theft_code::kClueRumour
                                            ? (std::uint64_t{1} << 40) | (static_cast<std::uint64_t>(e.object) & 0xFFU)
                                            : 0;
            story_resize();
            for (std::size_t i = lines_before; i < lines.size(); ++i) {
                story[i] = st;
                step[i] = place;
                child_line[i] = child ? 1 : 0;
                same[i] = voice;
            }
            if (deferred_fresh) {
                deferred_story = st;
                deferred_child = child;
                deferred_fresh = false;
            }
        }
    }
    flush_deferred();
    for (const auto& [key, indices] : mountain_scrub) {
        const std::string line = mountain_scrub_line(key.second, indices);
        if (line.empty()) continue;
        tag_lines(key.first);
        lines.push_back(format_date_es(date_from_days(world_.config().start_year, key.first)) + ": " + line);
        tag_from(lines.size() - 1, NewsInfo{4});
    }
    for (const auto& [key, sites] : mountain_paths) {
        const std::string line = mountain_paths_line(key.second, sites);
        if (line.empty()) continue;
        tag_lines(key.first);
        lines.push_back(format_date_es(date_from_days(world_.config().start_year, key.first)) + ": " + line);
        tag_from(lines.size() - 1, NewsInfo{4});
    }
    for (const auto& [day, line] : firewood_lines(firewood)) {
        tag_lines(day);
        lines.push_back(format_date_es(date_from_days(world_.config().start_year, day)) + ": " + line);
        tag_from(lines.size() - 1, NewsInfo{4});
    }
    // P1834: who slept cold last night and why, with what to do (block 2).
    for (const ColdLine& line : cold_lines()) {
        tag_lines(today);
        lines.push_back(format_date_es(date_from_days(world_.config().start_year, today)) + ": " + line.text);
        tag_from(lines.size() - 1, NewsInfo{static_cast<std::uint8_t>(line.decide ? 2 : 4)});
    }
    // P1616: the day after a card, where each hut went; P1615: the first night of fire of the winter,
    // the houses that burn more wood by their solar (once a winter).
    if (sites_on()) {
        const std::uint16_t high = zones_ != nullptr ? zones_->data().kinds[zone_code::kWood].high_use_mask : 0;
        for (std::int64_t day = reported_until_ + 1; day <= today; ++day) {
            const std::string when = format_date_es(date_from_days(world_.config().start_year, day)) + ": ";
            for (const std::string& line : sited_lines(day)) {
                tag_lines(day);
                lines.push_back(when + line);
                tag_from(lines.size() - 1, NewsInfo{3});
            }
            const auto month = [&](std::int64_t d) { return month_of(date_from_days(world_.config().start_year, d).day_of_year); };
            if (high == 0 || ((high >> month(day)) & 1U) == 0 || ((high >> month(day - 1)) & 1U) != 0) continue;
            std::vector<PersonId> houses;
            for (const PersonId id : world_.people().living()) {
                const PersonId h = agenda_ != nullptr ? agenda_->household_of(id) : kNobody;
                if (h != kNobody && world_.people().all()[id - 1].home == castro_ && std::find(houses.begin(), houses.end(), h) == houses.end()) houses.push_back(h);
            }
            std::sort(houses.begin(), houses.end());
            for (const WoodSiteLine& l : wood_site_lines(houses)) {
                tag_lines(day);
                lines.push_back(when + "l" + l.text.substr(1));  // «La casa de …» after the date
                tag_from(lines.size() - 1, house_news(l.house, 4, news_group::kNone));
            }
        }
    }
    // P1278: the small loans between the same two houses, one line at the end of the month.
    for (const auto& [day, line] : debt_month_lines(reported_until_ + 1, today)) {
        tag_lines(day);
        lines.push_back(format_date_es(date_from_days(world_.config().start_year, day)) + ": " + line);
        tag_from(lines.size() - 1, NewsInfo{3});
    }
    // E3b (§17.6): the trades and the hungry house nobody helped; never cuts the time.
    for (const TradeNews& n : trade_report_lines(reported_until_ + 1, today)) {
        tag_lines(n.day);
        lines.push_back(format_date_es(date_from_days(world_.config().start_year, n.day)) + ": " + n.text);
        // P1643: the trades are the usual (block 4); a search for grain in vain joins in block 2.
        NewsInfo li = n.house != kNobody ? house_news(n.house, n.block, n.block == 2 && !n.errand ? news_group::kGrainRefused : news_group::kNone)
                                         : NewsInfo{n.block};
        li.variant = n.variant;
        tag_from(lines.size() - 1, li);
    }
    // E4a (ADR 0092): what the castro gave out and what came back.
    for (const TradeNews& n : outside_report_lines(reported_until_ + 1, today)) {
        tag_lines(n.day);
        lines.push_back(n.text);
        tag_from(lines.size() - 1, NewsInfo{n.block});
    }
    for (const LarderNews& n : larder_news(std::max(reported_until_, larder_quiet_until_) + 1, today)) {
        tag_lines(n.day);
        lines.push_back(format_date_es(date_from_days(world_.config().start_year, n.day)) + ": " + n.text);
        // P1297: a house that goes to red; P1643: «no llega» and the seed, joined (with the houses it already joins).
        NewsInfo li = house_news(n.house, 2, n.group);
        if (n.group != news_group::kNone) {
            for (const PersonId h : n.houses) {
                const PersonId hh = agenda_ != nullptr ? agenda_->household_of(h) : kNobody;
                li.people.push_back(hh != kNobody ? hh : h);
            }
            li.words = n.words;
            li.variant = n.variant;
        }
        tag_from(lines.size() - 1, li);
    }
    // P1353: a work that reaches stall_days without advance, once (the day it reaches them), if it
    // still stalls: block 2 if the player can mend it (material or people), else block 4.
    if (construction_ != nullptr && construction_->enabled_for(castro_)) {
        const std::int32_t stall_days = construction_->data().params.stall_days;
        for (const ConstructionSystem::Work& w : construction_->works()) {
            if (w.settlement != castro_) continue;
            const ConstructionSystem::Stall st = construction_->stall_reason(world_, w);
            const std::int64_t day = w.advanced + stall_days;
            if (st.why == stall_code::kNone || st.why == stall_code::kPaused || st.days < stall_days || day <= reported_until_ || day > today) {
                continue;
            }
            tag_lines(day);
            lines.push_back(format_date_es(date_from_days(world_.config().start_year, day)) + ": " + work_label(w.id) + " lleva " +
                            stall_span(stall_days) + " sin avanzar · " + stall_words(st) + ".");
            tag_from(lines.size() - 1, house_news(w.owner, stall_code::fixable(st.why) ? 2 : 4, news_group::kNone));
        }
    }
    // P694, P704: the houses that went short while the castro rebuilds: «La
    // casa de Cloutius pasa hambre y sacrifica como siempre».
    for (const auto& [key, houses] : rebuilds) {
        tag_lines(key.first);
        const std::string when = format_date_es(date_from_days(world_.config().start_year, key.first)) + ": ";
        std::string names;
        for (std::size_t i = 0; i < houses.size(); ++i) {
            names += (i == 0 ? "" : i + 1 == houses.size() ? " y " : ", ") + name_of(house_head(houses[i]));
        }
        const bool many = houses.size() > 1;
        const std::string subject = (many ? "las casas de " : "la casa de ") + names;
        if (herd_value::short_of(key.second) != 0) {
            lines.push_back(when + subject + (many ? " pasan hambre y sacrifican" : " pasa hambre y sacrifica") +
                            " como siempre.");
            tag_from(lines.size() - 1, house_news(houses.front(), 2, 0));
        }
    }
    for (const auto& [day, values] : herd_days) {
        const std::string line = herd_day_line(day, values.first, values.second);
        if (line.empty()) continue;
        tag_lines(day);
        lines.push_back(format_date_es(date_from_days(world_.config().start_year, day)) + ": " + line);
        tag_from(lines.size() - 1, NewsInfo{3});  // P1302: the slaughter, in what changes
    }
    for (const auto& [key, group] : colds) {
        tag_lines(key.first);
        const std::string when = format_date_es(date_from_days(world_.config().start_year, key.first)) + ": ";
        // P1834: a catarro of the season caught after a cold night (last night's needs: only today's).
        const auto slept_cold = [&](const Event* e) {
            if (needs_ == nullptr || e->day != today) return false;
            const NeedsSystem::PersonNeeds* n = needs_->person(static_cast<PersonId>(e->subject));
            return n != nullptr && n->cold >= needs_->data().params.cold_night;
        };
        const auto cause_of = [&](const Event* e) -> std::string {
            const auto cause = static_cast<std::uint8_t>(e->value % 4);
            if (cause == needs_code::kCauseContagion && e->object != kNobody) return "se lo ha pegado " + plain_name(e->object);
            if (cause == needs_code::kCauseWet) return "se empapó";
            if (slept_cold(e)) return "durmió con frío";  // P1834
            const Season season = season_of(date_from_days(world_.config().start_year, e->day).day_of_year);
            return season == Season::Winter ? "es invierno" : season == Season::Autumn ? "es otoño"
                   : season == Season::Spring ? "es primavera" : "es verano";
        };
        const auto fever = [](const Event* e) { return e->value >= 4; };
        if (group.size() == 1) {
            const Event* e = group.front();
            const auto cause = static_cast<std::uint8_t>(e->value % 4);
            std::string line;
            if (cause == needs_code::kCauseContagion && e->object != kNobody) {
                line = name_of(e->subject) + " ha cogido el catarro de " + plain_name(e->object);
            } else if (cause == needs_code::kCauseWet) {
                line = name_of(e->subject) + " ha cogido un catarro: se empapó y ya tose";
            } else if (slept_cold(e)) {
                line = name_of(e->subject) + " ha cogido un catarro: durmió con frío";
            } else {
                const std::string season = cause_of(e).substr(3);  // "invierno"...
                line = std::string("con ") + (season == "primavera" ? "la " : "el ") + season + ", " + name_of(e->subject) +
                       " ha cogido un catarro";
            }
            if (fever(e)) line += "; tiene calentura y hoy no sale";
            lines.push_back(when + line + ".");
            NewsInfo li{4, news_group::kCold, static_cast<PersonId>(e->subject)};
            li.fevers = fever(e) ? 1U : 0U;
            if (fever(e)) li.fevered.push_back(static_cast<PersonId>(e->subject));
            li.kind = event_kind::kCatarro;
            tag_from(lines.size() - 1, li);
        } else {
            std::string names;
            for (std::size_t i = 0; i < group.size(); ++i) {
                const Event* e = group[i];
                names += (i == 0 ? "" : i + 1 == group.size() ? " y " : ", ") + name_of(e->subject) + " (" + cause_of(e) +
                         (fever(e) ? ", con calentura" : "") + ")";
            }
            lines.push_back(when + "en la casa de " + plain_name(key.second) + " cogen un catarro " + names + ".");
            NewsInfo li{4, news_group::kCold, static_cast<PersonId>(group.front()->subject)};
            li.kind = event_kind::kCatarro;
            for (const Event* e : group) {
                li.people.push_back(static_cast<PersonId>(e->subject));
                li.fevers += fever(e) ? 1U : 0U;
                if (fever(e)) li.fevered.push_back(static_cast<PersonId>(e->subject));
            }
            tag_from(lines.size() - 1, li);
        }
    }
    // The trust a stance without a motive costs (§16.5, AT2): when it goes up.
    for (const auto& [day, cost] : stance_cost_lines(reported_until_ + 1, today)) {
        tag_lines(day);
        lines.push_back(format_date_es(date_from_days(world_.config().start_year, day)) + ": " + cost);
        keep_last();
    }
    tag_lines(today);
    for (const auto& [route, count] : founders) {
        lines.push_back(std::to_string(count) + " personas dejan " + settlement_name(route.first) + " para fundar " +
                        settlement_name(route.second) + ".");
    }
    tag_from(info.size(), NewsInfo{3});  // the founders
    // Assemblies held since the last report, also those without proposals.
    if (assembly_ != nullptr) {
        for (std::int64_t day = assembly_->next_assembly_day(world_, reported_until_); day > reported_until_ && day <= today;
             day = assembly_->next_assembly_day(world_, day)) {
            const Date held = date_from_days(world_.config().start_year, day);
            out << "ASAMBLEA DE " << season_upper(season_of(held.day_of_year)) << " · " << format_date_es(held) << "\n";
            bool any = false;
            for (const AssemblyDecision& d : assembly_->decisions()) {
                if (d.day != day) continue;
                show_decision(d, out);
                any = true;
            }
            if (arrivals_ != nullptr && arrivals_->enabled()) {  // ADR 0091: the 116 of that day
                for (const Arrival& a : arrivals_->arrivals()) {
                    if (!a.decision || a.decision->day != day) continue;
                    show_take_in(*a.decision, false, out);
                    any = true;
                }
            }
            if (!any) out << "  No llevaste ninguna propuesta: la asamblea sigue con lo de siempre.\n";
        }
    }
    mark(ReportPart::kAssembly);
    tag_lines(today);
    keep_line.resize(lines.size(), 0);
    info.resize(lines.size());
    story_resize();
    std::vector<NewsLine> news;
    news.reserve(lines.size());
    for (std::size_t i = 0; i < lines.size(); ++i) {
        // P1297: what is never cut (the war, the deaths of the castro) is the grave block.
        const std::uint8_t block = keep_line[i] != 0 ? std::uint8_t{1} : info[i].block;
        news.push_back(NewsLine{line_day[i], std::move(lines[i]), true, block == 1, block, info[i].who, info[i].house, 1, {}, story[i], step[i], child_line[i] != 0, same[i]});
        NewsLine& made = news.back();
        made.lead = info[i].group == news_group::kWedding;  // P1798
        // Decision 0102: what the Crónica needs of the line.
        made.group = info[i].group;
        made.kind = info[i].kind;
        made.yours = info[i].yours;
        made.outside = info[i].outside || (made.story != 0 && (made.story & kInsideStory) == 0);
        made.site = info[i].site;
        made.first_day = made.day;
        made.last_day = made.day;
        const auto add_house = [&](PersonId h) {
            if (h != kNobody && std::find(made.houses.begin(), made.houses.end(), h) == made.houses.end()) made.houses.push_back(h);
        };
        if (info[i].house) {
            add_house(info[i].who);
        } else {
            add_house(news_house_of(info[i].who));
        }
        for (const PersonId p : info[i].people) add_house(news_house_of(p));
    }
    join_news(news, info);  // P1298
    // P1451: the lines of one theft go together, in the highest block of theirs, by date.
    std::map<std::uint32_t, std::pair<std::uint8_t, std::int64_t>> stories;  // story -> (block, first day)
    for (const NewsLine& n : news) {
        if (n.story == 0) continue;
        const auto [it, fresh] = stories.try_emplace(n.story, n.block, n.day);
        if (!fresh) it->second = {std::min(it->second.first, n.block), std::min(it->second.second, n.day)};
    }
    // P1621: a theft's story goes by the day of the theft (an older case comes out on top).
    for (auto& [st, first] : stories) {
        const TheftCase* k = (st & kInsideStory) == 0 && conflicts_ != nullptr ? conflicts_->theft_case(st) : nullptr;
        if (k != nullptr) first.second = std::min(first.second, k->day);
    }
    for (NewsLine& n : news) {
        if (n.story == 0) continue;
        n.block = stories[n.story].first;
        n.kept = n.block == 1;  // a line moved up to the grave block is kept with it (c_game_sequence: kept = block 1)
    }
    const auto key_day = [&](const NewsLine& n) { return n.story != 0 ? stories[n.story].second : n.day; };
    // P1297: by block, and inside each by day (the order the events came in).
    std::stable_sort(news.begin(), news.end(), [&](const NewsLine& a, const NewsLine& b) {
        if (a.block != b.block) return a.block < b.block;
        if (a.lead != b.lead) return a.lead;  // P1798: the weddings first in their block
        if (key_day(a) != key_day(b)) return key_day(a) < key_day(b);
        if (a.story != b.story) return a.story < b.story;
        if (a.day != b.day) return a.day < b.day;
        // Point 10: a theft's lines of one day as the story goes (after the other lines of that day).
        return a.step < b.step;
    });
    join_stories(news, parts.from_day);  // P1607, P1620-P1622
    reported_until_ = today;
    if (news.empty()) {
        out << "Sin novedades.\n";
    } else {
        out << "Novedades:\n";
        // P1298: «… y N más» cuts only the usual (block 4), when the lines that are not grave reach this many.
        constexpr std::size_t kMaxLines = 15;
        std::size_t hidden = 0;
        std::size_t not_grave = 0;
        for (NewsLine& n : news) {
            n.shown = n.block != 4 || not_grave < kMaxLines;
            not_grave += n.block != 1 && n.shown ? 1 : 0;
            if (n.shown) {
                out << "  - " << n.text << "\n";
            } else {
                ++hidden;
            }
        }
        if (hidden > 0) out << "  … y " << hidden << " más («novedades» las da todas).\n";  // QA 0082 (7)
        parts.news = std::move(news);
    }
    mark(ReportPart::kNews);
    // The eve of an assembly: the houses, the norms and the menu (§2.2, P96).
    if (assembly_ != nullptr && assembly_->next_assembly_day(world_, today) == today + 1) {
        show_houses(out);
        if (options_.details) command_test_view(out);
        show_norms(out);
        show_assembly_menu(out);
    }
    mark(ReportPart::kEve);
    const auto theft_from = static_cast<std::size_t>(out.tellp());
    show_theft_stop(out);  // W15: the stop of a theft (ADR 0063 §16.2.4)
    const auto theft_to = static_cast<std::size_t>(out.tellp());
    show_case_stop(out);   // P1441: what is known of a theft
    show_site_card(out);   // P1480: the huts to place (construccion.md §5.8)
    show_raid_stop(out);   // P1532: a party went to their castro
    mark(ReportPart::kTheft);
    parts.text = std::move(out).str();
    // ADR 0099, second part: in the card view, the eve's houses, norms and menu fold behind
    // «parte» and the cards («porque»), and the queue is printed after the stops of the day.
    if (card_shows_after_report()) {
        const std::size_t news_from = parts.ends[static_cast<std::size_t>(ReportPart::kAssembly)];
        const std::size_t news_end = parts.ends[static_cast<std::size_t>(ReportPart::kNews)];
        const std::size_t eve = parts.ends[static_cast<std::size_t>(ReportPart::kEve)];
        // ADR 0099, third part (0098, 65 a): at most 5 short news without asking, the grave first (they are
        // in block order); a story by its first line; the rest behind «novedades».
        if (!parts.news.empty()) {
            constexpr std::size_t kCardNews = 5;
            final_out << parts.text.substr(0, news_from) << "Novedades:\n";
            std::size_t shown = 0;
            for (const NewsLine& n : parts.news) {
                if (shown < kCardNews) {
                    // A story (P1607) by its heading; «…»: its steps are in «novedades».
                    std::string line = n.text.substr(0, n.text.find('\n'));
                    if (line.size() < n.text.size() && !line.empty() && line.back() == ':') {
                        line.back() = ' ';
                        line += "…";
                    }
                    final_out << "  - " << line << "\n";
                }
                ++shown;
            }
            if (shown > kCardNews) {
                std::string more = card_phrase(card_phrase::kNewsMore);
                const std::string n = std::to_string(shown - kCardNews);
                if (const std::size_t at = more.find("{n}"); at != std::string::npos) more.replace(at, 3, n);
                final_out << "  " << more << "\n";
            }
        } else {
            final_out << parts.text.substr(0, news_end);
        }
        // The theft's stop folds behind its cards («porque»), as the eve's menu (T4).
        std::string tail = parts.text.substr(eve);
        const std::vector<Card> queue = cards();
        const bool theft_cards = std::any_of(queue.begin(), queue.end(), [](const Card& c) {
            return c.source == card_source::kTheft || c.source == card_source::kTheftMet || c.source == card_source::kTheftDrop;
        });
        if (theft_cards && theft_from >= eve && theft_to > theft_from && theft_to - eve <= tail.size()) tail.erase(theft_from - eve, theft_to - theft_from);
        final_out << tail;
        show_card_queue(final_out, false);
    } else {
        final_out << parts.text;
    }
    last_report_ = std::move(parts);
    ++reports_;
}

void TextGame::show_today(std::ostream& shown, bool full) {
    const std::int64_t today = world_.days_elapsed();
    if (agenda_ == nullptr || !agenda_->enabled() || agenda_->planned_day() != today) return;
    const AgendaData& data = agenda_->data();
    const std::int32_t month = month_of(world_.date().day_of_year);
    const std::size_t activities = data.activities.size();
    const std::size_t play = activities;  // pseudo-activity "Jugar" (P95)
    std::size_t small = 0;
    for (const PersonId id : world_.people().living()) {
        const Person& p = world_.people().all()[id - 1];
        if (p.home == castro_ && agenda_->plan(id, 0) != nullptr &&
            People::age_years(p, today) < data.params.work_age) {
            ++small;
        }
    }
    // The table goes to a buffer: in full on the first report and with «hoy»;
    // otherwise only what changed since the last report (P95 §7.5).
    std::ostringstream out;
    std::vector<std::uint8_t> present(activities + 1, 0);
    out << "Hoy en " << settlement_name(castro_) << ":\n";
    if (small > 0) out << "  Los pequeños (menos de " << data.params.work_age << " años): " << small << "\n";
    for (std::size_t slot = 0; slot < agenda_code::kSlots; ++slot) {
        std::vector<std::size_t> primary(activities + 1, 0);
        // extra[a * activities + s]: people doing s while doing a.
        std::vector<std::size_t> extra(activities * activities, 0);
        for (const PersonId id : world_.people().living()) {
            const Person& p = world_.people().all()[id - 1];
            if (p.home != castro_) continue;
            const SlotPlan* plan = agenda_->plan(id, slot);
            if (plan == nullptr) continue;
            const std::int64_t age = People::age_years(p, today);
            if (age < data.params.work_age) continue;
            const bool playing = plan->activity == agenda_code::kRest && age < kPlayUntilAge;
            ++primary[playing ? play : plan->activity];
            present[playing ? play : plan->activity] = 1;
            if (plan->secondary != agenda_code::kRest) ++extra[plan->activity * activities + plan->secondary];
        }
        std::vector<std::size_t> order(activities + 1);
        for (std::size_t a = 0; a < order.size(); ++a) order[a] = a;
        std::stable_sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) { return primary[a] > primary[b]; });
        out << "  " << data.slots[slot].name << " (" << minutes_text(agenda_->slot_minutes(slot, month)) << "):";
        const char* separator = " ";
        for (const std::size_t a : order) {
            if (primary[a] == 0) continue;
            out << separator << (a == play ? std::string("Jugar") : data.activities[a].name) << " " << primary[a];
            separator = " · ";
            // P1593: where the evening gathers, if at the door of a house in mourning.
            if (slot == agenda_code::kEvening && a != play && data.activities[a].id == "reunirse") {
                std::vector<PersonId> doors;
                for (const PersonId id : world_.people().living()) {
                    const PersonId w = agenda_->wake_of(id);
                    if (w != kNobody && std::find(doors.begin(), doors.end(), w) == doors.end()) doors.push_back(w);
                }
                for (std::size_t k = 0; k < doors.size(); ++k) {
                    out << (k == 0 ? " (ante la casa de " : " y la de ") << name_of(house_head(doors[k]));
                    if (k + 1 == doors.size()) out << ")";
                }
            }
            if (a == play) continue;
            for (std::size_t s = 0; s < activities; ++s) {
                const std::size_t n = extra[a * activities + s];
                if (n > 0) out << " (y " << n << " " << doing_too(data.activities[s], n) << " mientras tanto)";
            }
        }
        out << "\n";
    }
    const auto name = [&](std::size_t a) { return a == play ? std::string("Jugar") : data.activities[a].name; };
    if (full || today_shown_.size() != present.size()) {
        shown << out.str();
    } else {
        std::string started;
        std::string ended;
        for (std::size_t a = 0; a < present.size(); ++a) {
            if (present[a] != 0 && today_shown_[a] == 0) started += (started.empty() ? "" : ", ") + name(a);
            if (present[a] == 0 && today_shown_[a] != 0) ended += (ended.empty() ? "" : ", ") + name(a);
        }
        shown << "Hoy en " << settlement_name(castro_) << ", respecto al último parte: ";
        if (started.empty() && ended.empty()) {
            shown << "se hace lo mismo.";
        } else {
            if (!started.empty()) shown << "ahora sí: " << started;
            if (!ended.empty()) shown << (started.empty() ? "" : "; ") << "ya no: " << ended;
            shown << ".";
        }
        shown << " («hoy» para verlo entero.)\n";
    }
    today_shown_ = std::move(present);
}

std::int64_t TextGame::next_stop() const {
    const std::int64_t today = world_.days_elapsed();
    if (assembly_ == nullptr) return today + 91;
    std::int64_t next = assembly_->next_assembly_day(world_, today);
    if (next < 0) return today + 91;
    if (next - 1 <= today) next = assembly_->next_assembly_day(world_, next);  // already on the eve
    return next < 0 ? today + 91 : next - 1;
}

void TextGame::show_houses(std::ostream& out) const {
    const std::int64_t tomorrow = world_.days_elapsed() + 1;
    const std::vector<AssemblyHouse> houses = assembly_->houses(world_, tomorrow);
    const bool built = construction_ != nullptr && construction_->enabled_for(castro_);
    out << "LAS CASAS (votan mañana)   gente (brazos)   peso   te escuchan" << (built ? "      dónde duerme · cómo está su casa" : "")
        << "\n";
    for (const AssemblyHouse& h : houses) {
        const Person& head = world_.people().all()[h.head - 1];
        std::string who = name_of(h.head) + ", " + std::to_string(People::age_years(head, tomorrow));
        if (const std::string aside = house_conflict_marks(h.house, true); !aside.empty()) who += " " + aside;  // P808
        if (who.size() < 26) who.resize(26, ' ');
        out << "  " << who << " " << h.members << " (" << h.arms << ")" << std::string(h.members < 10 ? 13U : 12U, ' ')
            << decimal(h.weight) << "    " << padded(assembly_->data().trust_word(h.trust), 16);
        if (built) out << sleeps_text(h.house) << " · " << house_state_text(h.house);
        out << "\n";
    }
    // QA 0082 (6): no «llegará con su sistema» to the player; with --pruebas, as before.
    if (options_.details) {
        out << (built ? "  (El ánimo de cada casa llegará con su sistema; la comida, en el parte.)\n"
                      : "  (La cabaña y el ánimo de cada casa llegarán con sus sistemas; la comida, en el parte.)\n");
    }
}

bool TextGame::applied(std::uint32_t kind) const {
    // The food carries out its norms (ADR 0031) and the construction the norm 100 (ADR 0043; QA 4 of 0050).
    return (food_ != nullptr && food_->enabled_for(castro_) && FoodSystem::executes(kind)) ||
           (construction_ != nullptr && construction_->enabled_for(castro_) && ConstructionSystem::executes(kind)) ||
           (kind == order_kind::kBurnShared && mountain_ != nullptr && mountain_->enabled_for(castro_)) ||
           (kind == order_kind::kGiveOut && give_out_on());  // E4a (ADR 0092)
}

std::string TextGame::house_label(const HouseFood& house) const {
    // The head names the house, with the assembly's rule (ADR 0012 §3, ADR 0030);
    // a house with no one old enough to head it, by its eldest member.
    if (assembly_ != nullptr) {
        const PersonId head = assembly_->head_of(world_, house.members, world_.days_elapsed());
        if (head != kNobody) return head_name(head);
    }
    PersonId eldest = kNobody;
    for (const PersonId id : house.members) {
        if (eldest == kNobody || world_.people().all()[id - 1].birth_day < world_.people().all()[eldest - 1].birth_day) {
            eldest = id;
        }
    }
    return eldest == kNobody ? std::string("?") : plain_name(eldest);
}

void TextGame::show_food(std::ostream& out) const {
    if (food_ == nullptr || !food_->enabled_for(castro_)) return;
    const std::vector<HouseFood> houses = food_->houses(world_, castro_);
    if (houses.empty()) return;
    std::vector<const HouseFood*> order;
    for (const HouseFood& h : houses) order.push_back(&h);
    // P1200: the days of the food without the acorns (they have their own line).
    const auto days = [](const HouseFood* h) { return h->need_day > 0 ? (h->food + h->reserve) / h->need_day : 0; };
    std::stable_sort(order.begin(), order.end(), [&](const HouseFood* a, const HouseFood* b) { return days(a) < days(b); });
    // P1860 (economia.md §20.4): from the harvest of a poor or bad year to the next, its cause.
    if (const std::string year = bad_year_line(); !year.empty()) out << year << "\n";
    // Calidad 0082 (P1292): with the larder on, the header says what the
    // larder says, «hasta cuándo llega»; the days in a range only without it.
    if (!larder_header(out)) {
        out << "Comida de las casas de " << settlement_name(castro_) << " (lo guardado, sin simiente ni bellota):";
        std::string last;
        for (const HouseFood* h : order) {
            const std::string band = "para " + days_band(days(h));
            out << (band == last ? ", " : last.empty() ? " " : "; ") << (band == last ? "" : band + ": ") << house_label(*h);
            last = band;
        }
        out << ".\n";
    }
    // The reserve for a bad year is food, but it is told apart (P151).
    std::string kept;
    for (const HouseFood* h : order) {
        if (h->reserve <= 0 || h->need_day <= 0) continue;
        kept += (kept.empty() ? "" : ", ") + house_label(*h) + " (para " + days_band(h->reserve / h->need_day) + ")";
    }
    if (!kept.empty()) out << "Apartado para un año malo: " << kept << ".\n";
    std::vector<std::string> hungry;
    std::vector<std::string> rationing;
    for (const HouseFood* h : order) {
        if (h->max_hunger >= food_->data().params.hunger_low_days) hungry.push_back(house_label(*h));
        else if (h->ration_pct < 100) rationing.push_back(house_label(*h) + " (" + std::to_string(h->ration_pct) + " %)");
    }
    const auto list = [&](const std::vector<std::string>& names) {
        std::string text;
        for (std::size_t i = 0; i < names.size(); ++i) text += (i == 0 ? "" : i + 1 == names.size() ? " y " : ", ") + names[i];
        return text;
    };
    if (!rationing.empty()) out << "Racionan: " << list(rationing) << ".\n";
    if (!hungry.empty()) out << "Pasan hambre en la casa de " << list(hungry) << ".\n";
}

void TextGame::show_norms(std::ostream& out) const {
    if (assembly_ == nullptr) return;
    const std::vector<const AssemblyDecision*> all_norms = assembly_->norms();
    // P1311 (calidad 0082 d): a norm the core no longer carries out leaves the list the day it
    // ends and is said as ended for a season («Acabó: …»).
    const std::int64_t today = world_.days_elapsed();
    std::vector<const AssemblyDecision*> norms;
    std::vector<std::string> ended;
    for (const AssemblyDecision* d : all_norms) {
        const FoodSystem::NormEnd end = food_ != nullptr ? food_->norm_end(world_, d->kind, d->settlement, d->day, d->approved)
                                                         : FoodSystem::NormEnd{};
        if (end.day > today) {
            norms.push_back(d);
            continue;
        }
        if (today - end.day >= 91) continue;
        const Proposal* p = assembly_->data().find(d->kind);
        const std::string when = format_date_es(date_from_days(world_.config().start_year, end.day));
        ended.push_back("  Acabó: " + p->name + " (" +
                        (end.why == 1   ? "la cambió la asamblea del " + when
                         : end.why == 3 ? (d->kind == order_kind::kRationing && d->approved[2] == 0 ? "con la siega, el " + when : "el " + when)
                                        : "al año, el " + when) +
                        ")\n");
    }
    if (norms.empty() && ended.empty()) return;
    out << "NORMAS APROBADAS:" << (norms.empty() ? " ninguna en vigor" : "") << "\n";
    for (const AssemblyDecision* d : norms) {
        const Proposal* p = assembly_->data().find(d->kind);
        const ProposalOption& option = p->options[d->option];
        // QM9: a 114 says which mountain, «hecho el …» once burnt, and expires with its window.
        std::string burn;
        if (d->kind == order_kind::kBurnShared && mountain_ != nullptr && mountain_->enabled_for(castro_)) {
            burn = mountain_norm_words(*d);
            if (burn.empty()) continue;
        }
        const std::size_t done = burn.find("; hecho el ");
        out << "  - " << p->name << ": "
            << (d->outcome == assembly_outcome::kReduced
                    ? option.reduction_text + " (rebajada; se proponía «" + option.text + "»)"
                    : option.text)
            << (done == std::string::npos ? (burn == " ·" ? std::string() : burn) : burn.substr(0, done)) << " ("
            << format_date_es(date_from_days(world_.config().start_year, d->day))
            << (done != std::string::npos ? burn.substr(done)
                : applied(d->kind)        ? std::string("; se aplica")
                                          : "; esta versión todavía no la aplica: llegará con " + std::string(carried_out_by(d->kind)))
            << ")\n";
    }
    for (const std::string& line : ended) out << line;
}

void TextGame::show_assembly_menu(std::ostream& out) const {
    const std::int64_t day = world_.days_elapsed() + 1;
    const Season season = season_of(date_from_days(world_.config().start_year, day).day_of_year);
    const AssemblyData& data = assembly_->data();
    out << "ASAMBLEA DE " << season_upper(season) << " (mañana) · puedes llevar hasta "
        << data.params.proposals_per_assembly << " propuestas, o ninguna. «·» = lo que harían sin ti.\n";
    if (const std::string bar = concord_bar(); !bar.empty()) out << "  " << bar << "\n";  // P1350
    show_goal_offer(out);  // P1349: the goals of the year, on the eve of the spring assembly
    if (season == Season::Autumn) {
        if (const std::string more = herd_more_question(); !more.empty()) out << "  " << more << "\n";  // P1302
    }
    for (const Proposal& p : data.proposals) {
        if (!p.in_season(season) || !proposal_offered(p.kind)) continue;  // P1819: nothing voted that does nothing
        if (p.kind == order_kind::kGiveOut && !give_out_on()) continue;  // E4a: only with the E4 and the neighbours
        out << proposal_menu_text(p, day);
    }
    show_take_in_eve(day, out);  // ADR 0091: «darle sitio» (116), brought by the houses
    std::size_t queued = 0;
    for (const Order& o : world_.orders().all()) {
        if (o.status != OrderStatus::kPending || o.day != day || !order_kind::is_proposal(o.kind)) continue;
        if (queued++ == 0) out << "  Ya llevas:";
        const Proposal* p = data.find(o.kind);
        out << " " << (p != nullptr ? p->id : std::to_string(o.kind)) << (o.params[3] == 1 ? " (insistiendo)" : "");
    }
    if (queued > 0) out << "\n";
    out << "  Escribe «sondear <propuesta> <letra>» para ver qué piensa cada casa, y «proponer <propuesta> <letra>»\n"
           "  (o «proponer <propuesta> <letra> insistir») para llevarla. «seguir» celebra la asamblea.\n";
}

// One proposal of the menu (ADR 0099: also the «¿Por qué?» of its card).
std::string TextGame::proposal_menu_text(const Proposal& p, std::int64_t day) const {
    std::ostringstream out;
    out << "  " << p.id << " · " << p.name << "\n";
    for (const ProposalOption& o : p.options) {
        out << "      " << (o.is_default ? "· " : "  ") << o.id << ") " << o.text << "\n";
    }
    if (p.kind == order_kind::kWinteringStock) {
        // P745: what the herd is like and what each option brings.
        if (const std::string herd = herd_assembly_text(); !herd.empty()) out << "      " << herd << "\n";
    }
    if (p.kind == order_kind::kBurnShared) out << mountain_assembly_lines(day);
    if (p.kind == order_kind::kGiveOut) out << give_out_menu_lines();
    return std::move(out).str();
}

// What a house lets the player know at a probe (P99): with trust "bastante"
// or more, its posture and reasons; with "poco", only its posture; below,
// nothing. After the vote everything is known (the houses spoke in the open),
// and so it is in the test view (--pruebas).
TextGame::Heard TextGame::heard(const HouseVote& v, bool probe) const {
    if (!probe || options_.details) return Heard::kAll;
    const AssemblyParams& p = assembly_->data().params;
    if (v.trust >= p.trust_enough) return Heard::kAll;
    if (v.trust >= p.trust_little) return Heard::kPosture;
    return Heard::kNothing;
}

std::string TextGame::outlook(const AssemblyDecision& d) const {
    // P1828: the vote's own rule (AssemblySystem::outcome_of: the support and the count of P503),
    // played twice with what the player cannot know: the houses that keep quiet (P99) all for and
    // all against. «Saldrá» if it passes whole even with them against, «Pinta mal» if it is put off
    // or turned down even with them for, «Va justo» in between (it may pass, pass reduced or wait).
    // Before, the outlook ignored the count and said «Va justo» to every proposal where the houses
    // did not know yet (posture inside the neutral band) and the vote passed it.
    const Proposal* p = assembly_->data().find(d.kind);
    const bool reducible = p != nullptr && d.option < p->options.size() && p->options[d.option].has_reduction;
    const auto played = [&](Fixed silent_posture) {
        AssemblyDecision guess = d;
        Fixed support = d.voice;
        for (HouseVote& v : guess.votes) {
            if (heard(v, true) == Heard::kNothing) v.posture = silent_posture;
            support += v.weight * v.posture;
        }
        guess.support = support;
        return assembly_->outcome_of(guess, reducible);
    };
    const std::uint8_t worst = played(-Fixed::one());
    const std::uint8_t best = played(Fixed::one());
    if (worst == assembly_outcome::kPassed) return "Saldrá";
    if (best >= assembly_outcome::kPostponed) return "Pinta mal";
    return "Va justo";
}

void TextGame::show_votes(const AssemblyDecision& d, bool probe, std::ostream& out) const {
    const AssemblyData& data = assembly_->data();
    const Fixed band = data.params.neutral_band;
    // The phrases of each house, and how many houses say each (P98): a phrase
    // said by three houses or more is said once, above the houses, but only
    // with the houses whose stance goes with it (P691): a house in favour with
    // the phrases in favour, one against with those against. A phrase of the
    // other side goes in the house's own line, after «aunque». QA regalo R13:
    // only the houses that say nothing else go in it (an undecided one too), so
    // the line above never names a house whose own line says something else.
    const auto side = [&](const HouseVote& v) { return v.posture > band ? 1 : v.posture < -band ? -1 : 0; };
    std::vector<std::vector<const AssemblyPhrase*>> said(d.votes.size());
    std::vector<std::pair<const AssemblyPhrase*, std::vector<std::size_t>>> by_phrase;  // first-said order
    // P1010: an option with its own reasons says them instead of the terms' (one by stance).
    const Proposal* voted = data.find(d.kind);
    const ProposalOption* chosen = voted != nullptr && d.option < voted->options.size() ? &voted->options[d.option] : nullptr;
    std::array<AssemblyPhrase, 3> own{};
    const bool owned = chosen != nullptr && !chosen->own_reasons[0].empty();
    // ADR 0091: the 116 says the reasons of llegadas.json (Iria §15.1), «{habla}» of its castro filled in.
    std::vector<AssemblyPhrase> take_in;
    const Arrival* arrival = d.kind == order_kind::kTakeIn && arrivals_ != nullptr
                                 ? arrivals_->find(static_cast<std::uint32_t>(d.approved[0]))
                                 : nullptr;
    if (arrival != nullptr) {
        const std::string speech = neighbours_ != nullptr ? neighbours_->neighbours().neighbours[arrival->origin].speech : std::string();
        for (const ArrivalReasonPhrase& p : arrivals_->data().phrases) {
            std::string text = p.text;
            if (const std::size_t at = text.find("{habla}"); at != std::string::npos) text.replace(at, 7, speech);
            // [→ IRIA] «responde por él» agrees with whoever comes: «por ella», «por ellos».
            if (const std::size_t at = text.find("por él"); at != std::string::npos && !arrival->members.empty()) {
                const bool woman = world_.people().all()[arrival->members.front() - 1].sex == Sex::Female;
                text.replace(at, std::string("por él").size(), arrival->members.size() > 1 ? "por ellos" : woman ? "por ella" : "por él");
            }
            take_in.push_back(AssemblyPhrase{static_cast<std::uint8_t>(arrival_code::kFirstReason + p.reason), p.which, p.sign, text});
        }
    }
    const auto take_in_phrase = [&](const ShownReason& r) -> const AssemblyPhrase* {
        const AssemblyPhrase* any = nullptr;
        for (const AssemblyPhrase& p : take_in) {
            if (p.reason != r.reason || p.sign != r.sign) continue;
            if (p.which == r.which) return &p;
            if (p.which < 0) any = &p;
        }
        return any;
    };
    if (owned) {
        own[0] = AssemblyPhrase{assembly_code::kNoReason, assembly_code::kNoWhich, 1, chosen->own_reasons[0]};
        own[1] = AssemblyPhrase{assembly_code::kNoReason, assembly_code::kNoWhich, -1, chosen->own_reasons[1]};
        own[2] = AssemblyPhrase{assembly_code::kNoReason, assembly_code::kNoWhich, 0, chosen->own_reasons[2]};
    }
    for (std::size_t h = 0; h < d.votes.size(); ++h) {
        if (heard(d.votes[h], probe) != Heard::kAll) continue;
        std::vector<const AssemblyPhrase*> phrases;
        if (owned) {
            const int s = side(d.votes[h]);
            phrases.push_back(&own[s > 0 ? 0 : s < 0 ? 1 : 2]);
        } else {
            for (const ShownReason& r : d.votes[h].reasons) {
                if (r.reason == assembly_code::kNoReason) continue;
                phrases.push_back(arrival != nullptr ? take_in_phrase(r) : data.phrase(r.reason, r.which, r.sign));
            }
        }
        for (const AssemblyPhrase* phrase : phrases) {
            if (phrase != nullptr) said[h].push_back(phrase);
        }
    }
    // QA regalo R13: a house goes in a joined line only if that is all it says (its line
    // then says nothing else), whatever its stance: the line above and its own never differ.
    const auto groupable = [&](std::size_t h, const AssemblyPhrase* phrase) {
        const int s = side(d.votes[h]);
        return said[h].size() == 1 && said[h][0] == phrase && (s == 0 || s == phrase->sign);
    };
    for (std::size_t h = 0; h < d.votes.size(); ++h) {
        if (said[h].empty() || !groupable(h, said[h][0])) continue;
        const AssemblyPhrase* phrase = said[h][0];
        auto it = std::find_if(by_phrase.begin(), by_phrase.end(), [&](const auto& entry) { return entry.first == phrase; });
        if (it == by_phrase.end()) {
            by_phrase.emplace_back(phrase, std::vector<std::size_t>{h});
        } else {
            it->second.push_back(h);
        }
    }
    constexpr std::size_t kGroup = 3;
    const auto grouped = [&](std::size_t h, const AssemblyPhrase* phrase) {
        if (!groupable(h, phrase)) return false;
        const auto it = std::find_if(by_phrase.begin(), by_phrase.end(),
                                     [&](const auto& entry) { return entry.first == phrase; });
        return it != by_phrase.end() && it->second.size() >= kGroup;
    };
    for (const auto& [phrase, houses] : by_phrase) {
        if (houses.size() < kGroup) continue;
        if (houses.size() == d.votes.size()) {
            out << "     Las " << number_word(houses.size(), false) << " casas: «" << phrase->text << "»\n";
            continue;
        }
        out << "     " << number_word(houses.size(), true) << " casas (";
        for (std::size_t i = 0; i < houses.size(); ++i) {
            out << (i == 0 ? "" : i + 1 == houses.size() ? " y " : ", ") << plain_name(d.votes[houses[i]].head);
        }
        out << "): «" << phrase->text << "»\n";
    }
    std::int64_t trust_sum = 0;
    for (std::size_t h = 0; h < d.votes.size(); ++h) {
        const HouseVote& v = d.votes[h];
        const Heard level = heard(v, probe);
        std::string who = name_of(v.head);
        if (who.size() < 18) who.resize(18, ' ');
        const char* stance = level == Heard::kNothing ? "no te lo dice"
                             : v.posture > band       ? "a favor"
                             : v.posture < -band      ? "en contra"
                                                      : "no se decide";
        out << "     " << who << " " << stance << " · peso " << decimal(v.weight) << " · te escucha "
            << data.trust_word(v.trust);
        std::vector<const AssemblyPhrase*> though;
        // P1310, P1356: a house that doubts says its two reasons as one doubt, with «pero».
        const bool doubts = side(v) == 0 && said[h].size() == 2 && said[h][0]->sign * said[h][1]->sign < 0;
        if (doubts) {
            const AssemblyPhrase* first = said[h][0]->sign > 0 ? said[h][0] : said[h][1];
            const AssemblyPhrase* second = first == said[h][0] ? said[h][1] : said[h][0];
            std::string a = first->text;
            while (!a.empty() && (a.back() == '.' || a.back() == ' ')) a.pop_back();
            std::string b = second->text;
            // P1310 (Iria): the capital goes down after «pero», also with an accent or «Ñ» (UTF-8 «Á» is
            // C3 81, «á» C3 A1); no reason of asamblea.json starts with a proper name (validar_datos.py).
            if (!b.empty() && b[0] >= 'A' && b[0] <= 'Z') {
                b[0] = static_cast<char>(b[0] - 'A' + 'a');
            } else if (b.size() > 1 && static_cast<unsigned char>(b[0]) == 0xC3 && static_cast<unsigned char>(b[1]) >= 0x80 &&
                       static_cast<unsigned char>(b[1]) <= 0x9E && static_cast<unsigned char>(b[1]) != 0x97) {
                b[1] = static_cast<char>(static_cast<unsigned char>(b[1]) + 0x20);
            }
            out << " «" << a << "; pero " << b << "»";
        }
        for (const AssemblyPhrase* phrase : doubts ? std::vector<const AssemblyPhrase*>{} : said[h]) {
            if (side(v) != 0 && phrase->sign != side(v)) {
                though.push_back(phrase);
            } else if (!grouped(h, phrase)) {
                out << " «" << phrase->text << "»";
            }
        }
        for (std::size_t i = 0; i < though.size(); ++i) {
            out << (i == 0 ? ", aunque: " : " ") << "«" << though[i]->text << "»";
        }
        if (v.trust_lost > 0 && level != Heard::kNothing) {
            out << (probe ? " · perdería " : " · pierde ") << v.trust_lost << " de confianza";
        }
        out << "\n";
        trust_sum += v.trust;
    }
    const std::int64_t mean = d.votes.empty() ? 0 : trust_sum / static_cast<std::int64_t>(d.votes.size());
    // P1010: the 114 the custom carries has no voice of yours.
    if (d.kind == order_kind::kBurnShared && d.order == kNoOrder && !probe) {
        out << "     (La lleva la costumbre, sin tu voz; te escuchan " << data.trust_word(static_cast<std::int32_t>(mean)) << " de media.)\n";
        return;
    }
    if (arrival != nullptr) {
        // ADR 0091: the 116 is the houses'; your word only if you spoke (940). [→ IRIA]
        if (d.voice == Fixed::zero()) {
            out << "     (Sin tu voz: lo deciden las casas; te escuchan " << data.trust_word(static_cast<std::int32_t>(mean)) << " de media.)\n";
        } else {
            out << "     Tu voz             " << (arrival->stance == arrival_code::kStanceAgainst ? "en contra" : "a favor")
                << " · peso " << decimal(d.voice) << " · te escuchan " << data.trust_word(static_cast<std::int32_t>(mean)) << " de media\n";
        }
        if (options_.details) {
            out << "     (apoyo " << decimal(d.support, 2) << "; sale por encima de " << decimal(d.threshold, 2) << ")\n";
        }
        return;
    }
    out << "     Tu voz             a favor · peso " << decimal(d.voice) << (d.insisted ? " (insistiendo)" : "")
        << " · te escuchan " << data.trust_word(static_cast<std::int32_t>(mean)) << " de media\n";
    if (options_.details) {
        out << "     (apoyo " << decimal(d.support, 2) << "; sale por encima de " << decimal(d.threshold, 2)
            << " y no sale por debajo de " << decimal(-d.threshold, 2) << ")\n";
    }
}

void TextGame::show_decision(const AssemblyDecision& d, std::ostream& out) const {
    const Proposal* p = assembly_->data().find(d.kind);
    if (p == nullptr) return;
    const ProposalOption& option = p->options[d.option];
    out << "  «" << p->name << "»: " << option.text << (d.insisted ? " (insististe)" : "") << mountain_decision_words(d)
        << "\n  → ";
    switch (d.outcome) {
        case assembly_outcome::kPassed: out << "SALE ADELANTE."; break;
        // P1308, P1356: never «a medias».
        case assembly_outcome::kReduced:
            out << "SALE, PERO REBAJADA: " << option.reduction_text << " (proponías «" << option.text << "»)."; break;
        case assembly_outcome::kPostponed:
            out << "SE APLAZA: la asamblea lo deja para más adelante. Puedes volver a llevarlo a la próxima, si es de su "
                   "estación.";
            break;
        case assembly_outcome::kDeclined: out << "NO SALE: la asamblea no lo aprobó."; break;
        default: break;
    }
    if ((d.outcome == assembly_outcome::kPassed || d.outcome == assembly_outcome::kReduced) && !applied(d.kind)) {
        out << " (Esta versión todavía no la aplica: llegará con " << carried_out_by(d.kind) << ".)";
    }
    out << "\n";
    // P1309: why, in words and without numbers (the weights of P503 only with --pruebas).
    // QA regalo R3: from the count the vote used (AssemblySystem::tally), never against it.
    {
        const AssemblySystem::Tally count = assembly_->tally(d);
        const Fixed against = count.against;
        const Fixed doubt = count.undecided;
        const char* why = nullptr;
        switch (d.outcome) {
            case assembly_outcome::kPassed:
                // [→ IRIA] the two new ones (Roi, the words).
                why = against == Fixed::zero()       ? (doubt > Fixed::zero() ? "Sale porque nadie se opone y las casas que dudan te siguen."
                                                                              : "Sale porque nadie se opone.")
                      : count.for_weight > against ? "Sale porque pesan más las casas a favor que las que están en contra."
                                                   : "Sale porque las casas que dudan se ponen de tu lado.";
                break;
            case assembly_outcome::kReduced: why = "Se rebaja porque las casas que dudan no la quieren entera."; break;
            case assembly_outcome::kPostponed:
                why = against > Fixed::zero() && against >= count.for_weight + doubt ? "Se aplaza porque pesan más las casas que están en contra."
                      : against > Fixed::zero() && against >= count.pulled           ? "Se aplaza: las casas que dudan no se ponen de tu lado."
                                                                                     : "Se aplaza porque las casas que dudan no se deciden.";
                break;
            case assembly_outcome::kDeclined:
                why = against >= count.majority ? "No sale porque casi todas están en contra." : "No sale porque pesan más las casas que están en contra.";
                break;
            default: break;
        }
        if (why != nullptr) out << "    " << why << "\n";
    }
    show_votes(d, false, out);
    impose_hint(d, out);
}

void TextGame::propose(std::span<const std::string_view> words, bool send, std::ostream& out) {
    if (assembly_ == nullptr) {
        out << "En esta partida no hay asamblea.\n";
        return;
    }
    const AssemblyData& data = assembly_->data();
    // The 114 (M1b) takes the site and, if you want, the patch: «proponer quema_compartida b collado»;
    // P1003: the patch by its number or its name («... a collado 3», «... a collado solana»).
    std::string site_word;
    std::int64_t patch_number = 0;
    std::vector<std::string_view> rest;
    // E4a (ADR 0092): the 115 takes the neighbour and the basket aside.
    bool give_out = false;
    std::int64_t give_neighbour = 0;
    std::int64_t give_basket = 0;
    if (!words.empty()) {
        std::string first = lower_ascii(words[0]);
        for (char& c : first) c = c == '-' ? '_' : c;
        if (first == "para_fuera" || first == "115" || first == "regalo" || first == "convite") {
            if (!give_out_on()) {
                out << "En esta partida no hay vecinos, así que el castro no da nada fuera.\n";  // Iria, 26-12
                return;
            }
            if (!parse_give_out(words, rest, give_neighbour, give_basket, out)) {
                if (rest.empty()) out << "Escribe «" << (send ? "proponer" : "sondear") << " para_fuera a <vecino> <cantidad> <cosa>» o «"
                                      << (send ? "proponer" : "sondear") << " para_fuera b <vecino>».\n";
                return;
            }
            give_out = true;
            words = rest;
        }
    }
    if (!give_out && words.size() >= 3) {
        std::string first = lower_ascii(words[0]);
        for (char& c : first) {
            if (c == '-') c = '_';
        }
        const Proposal* shared = data.find(order_kind::kBurnShared);
        if (shared != nullptr && (first == shared->id || first == "114")) {
            site_word = std::string(words[2]);
            rest.assign(words.begin(), words.begin() + 2);
            std::vector<std::string_view> patch_words(words.begin() + 3, words.end());
            const bool insisting = !patch_words.empty() && lower_ascii(patch_words.back()) == "insistir";
            if (insisting) patch_words.pop_back();
            if (!patch_words.empty()) {
                const std::optional<std::uint8_t> site = mountain_site(site_word);
                patch_number = site && mountain_ != nullptr ? mountain_patch_number(*site, patch_words) : 0;
                if (patch_number == 0) {
                    out << "No entiendo «";
                    for (std::size_t i = 0; i < patch_words.size(); ++i) out << (i == 0 ? "" : " ") << patch_words[i];
                    out << "». " << (site && mountain_ != nullptr ? mountain_patch_list(*site) : std::string("Di el trozo por su número o su nombre."))
                        << "\n";
                    return;
                }
            }
            if (insisting) rest.push_back(words.back());
            words = rest;
        }
    }
    if (words.size() < 2 || words.size() > 3) {
        out << "Escribe «" << (send ? "proponer" : "sondear")
            << " <propuesta> <letra> [insistir]», por ejemplo «" << (send ? "proponer" : "sondear")
            << " racion b». El menú sale en la víspera de cada asamblea (o con «asamblea»).\n";
        return;
    }
    std::string id = lower_ascii(words[0]);
    for (char& c : id) {
        if (c == '-') c = '_';
    }
    const Proposal* proposal = data.find(id);
    if (proposal == nullptr) {
        if (const std::optional<std::int64_t> code = to_int(id); code && *code > 0 && *code <= 0xFFFFFFFFLL) {
            proposal = data.find(static_cast<std::uint32_t>(*code));
        }
    }
    if (proposal == nullptr) {
        out << "No conozco la propuesta «" << words[0] << "». Escribe «asamblea» para ver el menú.\n";
        return;
    }
    if (!proposal_offered(proposal->kind)) {  // P1819
        out << "«" << proposal->name << "» no se lleva a la asamblea en esta versión: aún no tiene efecto.\n";
        return;
    }
    const std::string letter = lower_ascii(words[1]);
    const ProposalOption* option = nullptr;
    for (const ProposalOption& o : proposal->options) {
        if (o.id == letter) option = &o;
    }
    if (option == nullptr) {
        out << "«" << proposal->name << "» no tiene la opción «" << words[1] << "».\n";
        return;
    }
    bool insist = false;
    if (words.size() == 3) {
        if (lower_ascii(words[2]) != "insistir") {
            out << "Lo tercero solo puede ser «insistir».\n";
            return;
        }
        insist = true;
    }
    if (option->is_default || !option->has_params) {
        out << "Eso ya lo iban a hacer las casas.\n";
        return;
    }
    OrderRequest request;
    request.day = assembly_->next_assembly_day(world_, world_.days_elapsed());
    request.kind = proposal->kind;
    request.target = castro_;
    for (std::size_t i = 0; i < proposal->params.size(); ++i) {
        request.params[i] = proposal->params[i].neighbour ? static_cast<std::int64_t>(mother_) : option->params[i];
    }
    if (proposal->kind == order_kind::kBurnShared) {
        const std::optional<std::uint8_t> site = site_word.empty() ? std::nullopt : mountain_site(site_word);
        if (!site && !site_word.empty() && !mountain_site_doubt(site_word).empty()) {
            out << mountain_site_doubt(site_word) << "\n";  // QM12
            return;
        }
        if (!site) {
            out << "Di qué monte compartido: «" << (send ? "proponer" : "sondear") << " " << proposal->id << " "
                << option->id << " <sitio> [trozo]» (la braña o el collado).\n";
            return;
        }
        request.params[0] = *site;
        request.params[1] = patch_number;
    }
    if (give_out) {
        request.params[1] = give_neighbour;
        request.params[2] = give_basket;
    }
    request.params[kOrderParams - 1] = insist ? 1 : 0;
    if (request.day < 0) {
        out << "No hay ninguna asamblea a la vista.\n";
        return;
    }
    const Date held = date_from_days(world_.config().start_year, request.day);
    const Season season = season_of(held.day_of_year);
    const AssemblyProbe probe = assembly_->probe(world_, request);
    switch (probe.reason) {
        case order_reason::kNone:
        case order_reason::kPostponed:
        case order_reason::kDeclined: break;
        case order_reason::kNotPossible:
            if (proposal->kind == order_kind::kGiveOut) {
                out << "Ahora no hay de dónde. Después de la siega, sí.\n";  // Iria §19.16 (the feast, September to December)
                return;
            }
            if (proposal->kind == order_kind::kBurnShared && proposal->in_season(season)) {
                out << "Este año les toca quemar a los del castro viejo.\n";
                return;
            }
            out << "Eso no se trata en la asamblea de " << season_word(season) << " (" << format_date_es(held) << ").\n";
            return;
        case order_reason::kNoRoom: {
            bool same = false;
            for (const Order& o : world_.orders().all()) {
                same = same || (o.status == OrderStatus::kPending && o.day == request.day && o.kind == request.kind);
            }
            out << (same ? "Eso ya está en la asamblea.\n" : "Ya llevas tres propuestas a esta asamblea.\n");
            return;
        }
        case order_reason::kInvalidTarget: out << "Ese castro no es vecino vuestro.\n"; return;
        case order_reason::kNoSystemYet:
            if (proposal->kind == order_kind::kGiveOut) {
                out << "Eso todavía no se puede llevar a la asamblea.\n";  // [→ IRIA]
                return;
            }
            out << "Eso no se puede proponer así.\n";
            return;
        default:
            if (proposal->kind == order_kind::kBurnShared) {
                out << "Ese monte no lo compartís, o no tiene ese trozo.\n";
                return;
            }
            out << "Eso no se puede proponer así.\n";
            return;
    }
    const std::string when = request.day == world_.days_elapsed() + 1 ? "mañana" : "el " + format_date_es(held);
    // E4a: the plan of the 115 with the day of the vote (QA regalo R4: the table the assembly votes with).
    std::optional<FoodSystem::GiveOutPlan> give_plan;
    if (proposal->kind == order_kind::kGiveOut && food_ != nullptr) {
        give_plan = food_->give_out_plan(world_, castro_, static_cast<std::uint8_t>(request.params[0]), request.params[1], request.params[2],
                                         request.day);
        // QA regalo R2: what nobody can put is not taken to the assembly (the same count as the table).
        if (const std::string nobody = give_out_nobody(*give_plan); !nobody.empty()) {
            if (!send) {
                out << "SONDEO · «" << proposal->name << "»: " << option->text << (insist ? " (insistiendo)" : "")
                    << " · asamblea de " << season_word(season) << ", " << when << "\n";
                show_give_out_plan(*give_plan, out);
            }
            out << "  " << nobody << (send ? " No se lleva a la asamblea." : "") << "\n";
            return;
        }
    }
    if (!send) {
        out << "SONDEO · «" << proposal->name << "»: " << option->text << (insist ? " (insistiendo)" : "")
            << " · asamblea de " << season_word(season) << ", " << when << "\n";
        if (proposal->kind == order_kind::kWinteringStock) {
            if (const std::string herd = herd_assembly_text(); !herd.empty()) out << "  " << herd << "\n";
        }
        show_votes(probe.decision, true, out);
        if (give_plan) show_give_out_plan(*give_plan, out);
        out << "  Resultado probable: ";
    } else {
        const OrderId order = world_.submit_order(request);
        if (order == kNoOrder) {
            out << "La cola no admite esa propuesta.\n";
            return;
        }
        record_order(request);
        (void)write_record(out);
        out << "Propuesta ";
        if (options_.details) out << order << " ";  // QA 0082 (6): its number only with --pruebas
        out << "para la asamblea de " << season_word(season) << " (" << when << "): «"
            << proposal->name << "», " << option->text << (insist ? ", insistiendo" : "") << ".\n  Resultado probable: ";
    }
    out << outlook(probe.decision) << ".";
    if (send && give_plan) {
        out << "\n";
        show_give_out_plan(*give_plan, out);
    }
    if (options_.details) {
        switch (probe.decision.outcome) {
            case assembly_outcome::kPassed: out << " (Exacto: sale adelante.)"; break;
            case assembly_outcome::kReduced: out << " (Exacto: sale rebajada.)"; break;
            case assembly_outcome::kPostponed: out << " (Exacto: se aplaza.)"; break;
            default: out << " (Exacto: no sale.)"; break;
        }
    }
    out << "\n";
    if (!send && insist) {
        out << "  Insistir baja la confianza de las casas en contra y, la mitad, la de las que dudan; eso cuenta ya para tus "
               "siguientes propuestas de "
               "esta asamblea.\n";
    }
}

void TextGame::advance(std::int64_t days, std::ostream& out) {
    // W15 (ADR 0063 §16.2.4): a theft stops the time at the end of its day.
    const std::int64_t stepped = step_checked(days);
    if (stepped < days) {
        out << "(Se corta el tiempo tras " << stepped << (stepped == 1 ? " día" : " días") << ": " << last_stop_why_ << ".)\n";
    }
    report(out);
}

std::vector<PersonId> TextGame::find_people(std::string_view who) const {
    std::vector<PersonId> people;
    if (const std::optional<std::int64_t> number = to_int(who)) {
        if (*number >= 1 && static_cast<std::uint64_t>(*number) <= world_.people().size()) {
            people.push_back(static_cast<PersonId>(*number));
        }
        return people;
    }
    const std::string wanted = lower_ascii(who);
    for (const PersonId id : world_.people().living()) {
        const PersonalName* name = naming_ != nullptr ? naming_->name_of(id) : nullptr;
        if (name != nullptr && lower_ascii(name->name) == wanted) people.push_back(id);
    }
    // QA 0082 (17): a name of Castrolandín and of Alto do Castro is the one of Castrolandín.
    const std::span<const Person> all = world_.people().all();
    const auto ours = [&](PersonId id) { return all[id - 1].home == castro_; };
    if (people.size() > 1 && std::any_of(people.begin(), people.end(), ours)) {
        std::erase_if(people, [&](PersonId id) { return !ours(id); });
    }
    return people;
}

namespace {

// The level in words (P125; P1312 with Iria's scale, calidad-0082.md §13.4: no «oficio» nor
// «maestro», for any skill; Palabra «sabe hablar» at 7).
std::string level_words(std::int32_t level, Sex sex, std::string_view skill = {}) {
    const bool woman = sex == Sex::Female;
    if (level <= 0) return "no sabe";
    if (level <= 2) return "empieza";
    if (level <= 4) return "se defiende";
    if (level <= 6) return "se va soltando";
    if (level == 7) return skill == "palabra" ? "sabe hablar" : "sabe hacerlo";
    if (level == 8) return woman ? "de las mejores del castro" : "de los mejores del castro";
    return woman ? "como pocas se han visto" : "como pocos se han visto";
}

constexpr const char* kAptitudeWords[skill_code::kAptitudes] = {"el trabajo fino", "el trabajo de fuerza y oficio",
                                                                "el monte", "tratar con la gente"};

}  // namespace

void TextGame::show_skills(std::string_view who, std::ostream& out) const {
    if (skills_ == nullptr || !skills_->enabled_for(castro_)) {
        out << "Los oficios están apagados en esta partida.\n";
        return;
    }
    if (!who.empty()) {
        const std::vector<PersonId> people = find_people(who);
        if (people.empty()) {
            out << "No encuentro a nadie con ese nombre o número. Escribe «gente» para ver la lista.\n";
            return;
        }
        for (const PersonId id : people) show_skill_sheet(id, out);
        return;
    }
    const SkillsData& data = skills_->data();
    const std::int64_t today = world_.days_elapsed();
    std::vector<PersonId> residents;
    for (const PersonId id : world_.people().living()) {
        if (world_.people().all()[id - 1].home == castro_) residents.push_back(id);
    }
    // P1313, P1314, P1356: what stands out (8 or more, by name), the 7s counted, who learns today;
    // no numbers out of --pruebas.
    out << "Los oficios de " << settlement_name(castro_) << "\n";
    if (options_.details) out << "  (1-2 empieza · 3-4 se defiende · 5-6 se va soltando · 7 sabe hacerlo · 8 de los mejores · 9-10 como pocos)\n";
    const std::span<const Person> all = world_.people().all();
    for (std::size_t k = 0; k < data.skills.size(); ++k) {
        std::vector<PersonId> best = residents;
        std::stable_sort(best.begin(), best.end(), [&](PersonId a, PersonId b) {
            return skills_->level(a, k) > skills_->level(b, k);
        });
        const auto said = [&](PersonId id) {
            const std::int32_t level = skills_->level(id, k);
            return plain_name(id) + " (" + (options_.details ? std::to_string(level) + ", " : std::string()) +
                   level_words(level, all[id - 1].sex, data.skills[k].id) + ")";
        };
        std::string line;
        int shown = 0;
        int able = 0;
        int knows = 0;  // at 7: counted, not named
        for (const PersonId id : best) {
            const std::int32_t level = skills_->level(id, k);
            if (level >= 4) ++able;
            if (level == 7) ++knows;
            if (level < 8 || shown >= 3) continue;
            line += (shown > 0 ? " · " : "") + said(id);
            ++shown;
        }
        if (knows > 0) {
            line += (line.empty() ? "" : " y ") + std::to_string(knows) + (knows == 1 ? " que sabe" : " que saben") +
                    (data.skills[k].id == "palabra" ? " hablar" : " hacerlo");
        }
        if (line.empty() && !best.empty() && skills_->level(best[0], k) >= 3) line = "quien más sabe: " + said(best[0]);
        std::string learning;
        std::vector<PersonId> seen;
        if (skills_->practised_day() == today) {
            for (const SkillsSystem::Practice& p : skills_->today()) {
                if (p.skill != k || p.teacher == kNobody ||
                    std::find(seen.begin(), seen.end(), p.person) != seen.end() || seen.size() >= 2) {
                    continue;
                }
                seen.push_back(p.person);
                const Person& learner = all[p.person - 1];
                std::string teacher = plain_name(p.teacher);
                if (teacher == plain_name(p.person)) {
                    // Two of the same name: the kinship says who teaches.
                    teacher = p.teacher == learner.father ? "su padre" : p.teacher == learner.mother ? "su madre" : name_of(p.teacher);
                }
                learning += (learning.empty() ? "" : ", ") + plain_name(p.person) + ", de " +
                            std::to_string(People::age_years(learner, today)) + " años, con " + teacher;
            }
        }
        std::string warning;
        if (k == skill_code::kHealing && able == 0) warning = "Nadie cura bien: hace falta que alguien aprenda";
        if (k == skill_code::kHealing && able == 1) warning = "Solo una persona sabe curar; si le pasa algo...";
        if (k == skill_code::kMetal && shown == 0 && knows == 0 && line.empty()) warning = "Nadie forja: para reparar, a " + settlement_name(mother_);
        out << "  " << padded(data.skills[k].name, 19) << (line.empty() ? "—" : line);
        if (!learning.empty()) out << "  · hoy aprenden: " << learning;
        if (!warning.empty()) out << "  · " << warning;
        out << "\n";
    }
    out << "  («oficios <nombre o número>» para la ficha de una persona)\n";
}

void TextGame::show_skill_sheet(PersonId id, std::ostream& out) const {
    const SkillsData& data = skills_->data();
    const Person& p = world_.people().all()[id - 1];
    const std::int64_t today = world_.days_elapsed();
    const bool you = id == led_;  // the person you live speaks of herself as «tú» (QA of Uxía, 9)
    if (you && !p.is_dead() && skills_->tracked(id)) {
        out << "Tus oficios:";  // «yo» already said who she is (QA 3 of Uxía, 8)
    } else {
        out << name_of(id) << ", " << (p.sex == Sex::Female ? "mujer" : "hombre") << " de " << People::age_years(p, today) << ", ";
        // QA regalo B2: who went away by a wedding lives with them, not in «ningún sitio».
        const Wedding* went = p.home == kNoSettlement ? wedding_of_person(id) : nullptr;
        if (went != nullptr && !went->comes && neighbours_ != nullptr) {
            out << "vive con " << neighbours_->neighbours().neighbours[went->neighbour].speech;
        } else {
            out << settlement_name(p.home);
        }
    }
    if (p.is_dead()) {
        out << ": murió.\n";
        return;
    }
    if (const std::string card = wedding_card_line(id); !card.empty() && p.home != castro_) {
        out << "\n  " << card << "\n";  // CF18-b: who went (out of the world)
        return;
    }
    if (!skills_->tracked(id)) {
        out << ": sus oficios no se siguen en esta partida (no vive en " << settlement_name(castro_) << ").\n";
        return;
    }
    if (const std::string card = arrival_card_line(id); !card.empty()) out << "\n  " << card;  // ADR 0091 (§15.1)
    if (const std::string card = wedding_card_line(id); !card.empty()) out << "\n  " << card;  // CF18-b (Iria §18.12)
    // Two spaces at least between columns, also after «de los mejores del castro».
    out << "\n  " << padded("OFICIO", 21) << padded("NIVEL", 28) << "CÓMO VA\n";
    std::vector<std::size_t> order(data.skills.size());
    for (std::size_t k = 0; k < order.size(); ++k) order[k] = k;
    std::stable_sort(order.begin(), order.end(),
                     [&](std::size_t a, std::size_t b) { return skills_->level(id, a) > skills_->level(id, b); });
    std::string also;
    int rows = 0;
    for (const std::size_t k : order) {
        const std::int32_t level = skills_->level(id, k);
        if (level <= 0) continue;
        if (rows >= 5 || level < 3) {
            also += (also.empty() ? "" : ", ") + data.skills[k].name + " " +
                    (options_.details ? std::to_string(level) : "(" + level_words(level, p.sex, data.skills[k].id) + ")");
            continue;
        }
        ++rows;
        std::string how;
        const std::int64_t last = skills_->last_practice(id, k);
        if (!data.skills[k].practised) {
            how = "sin práctica en esta versión";
        } else if (data.skills[k].forgets && last >= 0 && today - last > data.curve.grace_days) {
            const std::int64_t years = (today - last) / kDaysPerYear;  // QA 0082 (14): «hace 1 años»
            how = std::string("oxidándose (no lo ") + (you ? "practicas" : "practica") + " desde hace " +
                  (years <= 0 ? std::string("meses") : years == 1 ? std::string("un año") : std::to_string(years) + " años") + ")";
        } else if (level < skill_code::kMaxLevel &&
                   skills_->hours(id, k) * Fixed::from_int(2) >= skills_->hours_to_next(id, k)) {
            how = you ? "te falta poco para subir" : "le falta poco para subir";
        } else if (last >= today - 30) {
            how = "subiendo";
        } else {
            how = "afianzado";
        }
        // P1314: the number only with --pruebas.
        out << "  " << padded(data.skills[k].name, 21);
        if (options_.details) out << (level < 10 ? " " : "") << level << " · ";
        out << padded(level_words(level, p.sex, data.skills[k].id), 28) << how;
        if (options_.details) {
            out << "  [" << skills_->hours(id, k).to_string(0) << " de " << skills_->hours_to_next(id, k).to_string(0)
                << " h]";
        }
        out << "\n";
    }
    if (rows == 0 && also.empty()) out << (you ? "  todavía no sabes ningún oficio\n" : "  todavía no sabe ningún oficio\n");
    if (!also.empty()) out << "  y además: " << also << "\n";
    // What they learn or teach today.
    if (skills_->practised_day() == today) {
        std::string learns;
        std::string teaches;
        for (const SkillsSystem::Practice& pr : skills_->today()) {
            if (pr.person == id && pr.teacher != kNobody && learns.empty()) {
                learns = data.skills[pr.skill].name + " con " + name_of(pr.teacher) +
                         (pr.family ? (you ? " (de tu familia)" : " (de su familia)") : (you ? " (no es de tu familia)" : " (no es de su familia)"));
            }
            if (pr.teacher == id && teaches.find(plain_name(pr.person)) == std::string::npos) {
                teaches += (teaches.empty() ? "" : ", ") + plain_name(pr.person) + " (" + data.skills[pr.skill].name + ")";
            }
        }
        if (!learns.empty()) out << (you ? "  Hoy aprendes " : "  Hoy aprende ") << learns << "\n";
        if (!teaches.empty()) out << (you ? "  Hoy enseñas a " : "  Hoy enseña a ") << teaches << "\n";
    }
    // Talent in words, only for aptitudes of something they already do (P130).
    std::string talent;
    std::vector<std::string> good;
    std::vector<std::string> hard;
    for (std::size_t a = 0; a < skill_code::kAptitudes; ++a) {
        bool known = false;
        for (std::size_t k = 0; k < data.skills.size(); ++k) {
            known = known || (data.skills[k].aptitude == a && skills_->level(id, k) >= 1);
        }
        const Fixed t = skills_->talent(id, a);
        if (!known) continue;
        if (options_.details) {
            talent += std::string(talent.empty() ? "" : "; ") + kAptitudeWords[a] + " " + t.to_string(2);
        } else if (t >= Fixed::lit(1.15)) {
            good.emplace_back(kAptitudeWords[a]);
        } else if (t <= Fixed::lit(0.85)) {
            hard.emplace_back(kAptitudeWords[a]);
        }
    }
    // "Tiene mano para el monte y para tratar con la gente. Le cuesta el trabajo fino." (QA 5)
    const auto joined = [](const std::vector<std::string>& items, std::string_view glue) {
        std::string text;
        for (std::size_t i = 0; i < items.size(); ++i) {
            text += (i == 0 ? "" : i + 1 == items.size() ? std::string(" y ") + std::string(glue) : std::string(", ") + std::string(glue)) + items[i];
        }
        return text;
    };
    if (!good.empty()) talent += (you ? "Tienes mano para " : "Tiene mano para ") + joined(good, "para ") + ".";
    if (!hard.empty()) talent += std::string(talent.empty() ? "" : " ") + (you ? "Te cuesta " : "Le cuesta ") + joined(hard, "") + ".";
    if (options_.details) talent += "; constancia " + skills_->constancy(id).to_string(2);
    if (!talent.empty()) out << "  " << (options_.details ? "Talento: " : "") << talent << "\n";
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
        out << agenda_slot(id, 0) << " | " << agenda_slot(id, 1) << " | " << agenda_slot(id, 2);
        const std::string note = needs_note(id);
        if (!note.empty()) out << " (" << note << ")";
        out << "\n";
    }
}

std::string TextGame::needs_note(PersonId id) const {
    const NeedsSystem::PersonNeeds* n = needs_ != nullptr ? needs_->person(id) : nullptr;
    if (n == nullptr) return {};
    const bool female = world_.people().all()[id - 1].sex == Sex::Female;
    const NeedsParams& p = needs_->data().params;
    std::vector<std::string> words;
    const NeedsSystem::Words said = needs_->words(id);  // one definition with the C interface (ADR 0045)
    if (said.tired == needs_code::kWordExhausted) words.emplace_back(female ? "acabó el día agotada" : "acabó el día agotado");
    else if (said.tired == needs_code::kWordVeryTired) words.emplace_back(female ? "acabó el día muy cansada" : "acabó el día muy cansado");
    if (said.hungry) words.emplace_back(female ? "hambrienta" : "hambriento");
    if (said.cold == needs_code::kWordFrozen) words.emplace_back(female ? "aterida de frío por la noche" : "aterido de frío por la noche");
    else if (said.cold == needs_code::kWordMuchCold) words.emplace_back("pasa mucho frío por la noche");
    // Wet and ill (§30): only what is notable.
    if (said.wet == needs_code::kWordSoaked) {
        words.emplace_back(std::string(female ? "empapada" : "empapado") + " más de " +
                           std::to_string(p.wet_tolerance_min / 60) + " horas");
    }
    switch (n->health) {
        case needs_code::kCough: words.emplace_back(n->health_days <= 2 ? "ya se le pasa el catarro" : "tose"); break;
        case needs_code::kFever: words.emplace_back("con calentura: hoy no sale"); break;
        case needs_code::kChest: words.emplace_back("mal de pecho: grave"); break;
        case needs_code::kConvalescent: words.emplace_back("convaleciente del mal de pecho"); break;
        default: break;
    }
    std::string text;
    for (const std::string& w : words) text += (text.empty() ? "" : ", ") + w;
    return text;
}

std::string TextGame::weather_line() const {
    if (needs_ == nullptr || !needs_->enabled_for(castro_)) return {};
    const DayWeather& w = needs_->weather_today(world_);
    static constexpr const char* kRain[] = {"", "orballo", "llueve", "llueve fuerte"};
    static constexpr const char* kWhen[] = {"por la mañana", "por la tarde", "en la velada", "de noche"};
    // "a", "a y b", "a, b y c".
    const auto join = [](const std::vector<std::string>& items, const char* sep) {
        std::string joined;
        for (std::size_t i = 0; i < items.size(); ++i) {
            joined += (i == 0 ? "" : i + 1 == items.size() ? " y " : sep) + items[i];
        }
        return joined;
    };
    std::vector<std::string> parts;
    // The periods with the same rain go together, in the order the day meets them:
    // "llueve por la mañana y en la velada; orballo por la tarde".
    std::array<bool, 4> told{};
    for (std::size_t k = 0; k < weather_code::kPeriods; ++k) {
        const std::uint8_t rain = w.rain[k];
        if (rain == weather_code::kDry || told[rain]) continue;
        told[rain] = true;
        std::vector<std::string> when;
        for (std::size_t j = k; j < weather_code::kPeriods; ++j) {
            if (w.rain[j] == rain) when.emplace_back(kWhen[j]);
        }
        parts.push_back(std::string(kRain[rain]) + " " + join(when, ", "));
    }
    if (w.frost) parts.emplace_back("helada al amanecer");
    if (w.heat) parts.emplace_back("aprieta el calor por la tarde");
    std::string text = parts.empty() ? std::string("seco") : join(parts, "; ");
    text[0] = static_cast<char>(text[0] - 'a' + 'A');
    // The wind of tomorrow (M1b; known the day before, P820).
    // QM15: with a burn waiting, only the eve's line says it.
    const bool windy = mountain_ != nullptr && mountain_->enabled_for(castro_) && needs_->weather_tomorrow(world_).wind &&
                       !mountain_eve_pending();
    return "Tiempo de hoy: " + text + "." + (windy ? " Mañana viene viento." : "");
}

void TextGame::show_people(std::ostream& out) const {
    // One definition of a house for the agenda, this list and the assembly (P93).
    std::vector<AssemblyHouse> voting;
    if (assembly_ != nullptr) voting = assembly_->houses(world_, world_.days_elapsed());
    // The played castro first: the others can be long and would leave it out of view.
    std::vector<Settlement> order(world_.settlements().all().begin(), world_.settlements().all().end());
    std::stable_partition(order.begin(), order.end(), [&](const Settlement& s) { return s.id == castro_; });
    for (const Settlement& s : order) {
        out << s.name << " (castro " << s.id << "):\n";
        if (s.id == castro_) {
            if (const std::string herd = herd_people_line(); !herd.empty()) out << "  " << herd << "\n";
        }
        std::vector<PersonId> people;
        for (const PersonId id : world_.people().living()) {
            if (world_.people().all()[id - 1].home == s.id) people.push_back(id);
        }
        const auto house_of = [&](PersonId id) { return agenda_ != nullptr ? agenda_->household_of(id) : kNobody; };
        std::stable_sort(people.begin(), people.end(), [&](PersonId a, PersonId b) { return house_of(a) < house_of(b); });
        PersonId last_house = kNobody;
        for (const PersonId id : people) {
            const PersonId house = house_of(id);
            if (house != kNobody && house != last_house) {
                last_house = house;
                out << people_house_line(house, s.id, voting) << "\n";
            }
            out << people_person_line(id) << "\n";
        }
    }
    if (options_.details) {
        command_test_view(out);
        conflict_test_view(out);
        war_test_view(out);
        herd_test_view(out);
    }
}

std::string TextGame::people_house_line(PersonId house, SettlementId settlement, std::span<const AssemblyHouse> voting) const {
    const AssemblyHouse* votes = nullptr;
    for (const AssemblyHouse& h : voting) {
        if (h.house == house) votes = &h;
    }
    const std::string herd = settlement == castro_ ? herd_house_heads(house) : std::string();
    const std::string herd_note = herd.empty() ? std::string() : " · ganado: " + herd;
    // C5 (P808): set aside, or not speaking with another house.
    const std::string marks = settlement == castro_ ? house_conflict_marks(house, false) : std::string();
    // P854, P1549: «de duelo» until its last day (the agenda's mourning of the planned day).
    const AgendaSystem::MourningHouse* mourning =
        agenda_ != nullptr && agenda_->planned_day() == world_.days_elapsed() ? agenda_->house_mourning(house) : nullptr;
    const std::string mark_note = (mourning != nullptr ? std::string(" · de duelo") : std::string()) +
                                  (marks.empty() ? std::string() : " · " + marks);
    if (votes != nullptr) {
        return "  Casa de " + name_of(votes->head) + " (vota en la asamblea; te escucha " +
               assembly_->data().trust_word(votes->trust) + trust_note(*votes) + ")" + herd_note + mark_note;
    }
    return "  Casa de " + name_of(house) + herd_note + mark_note;
}

std::string TextGame::people_person_line(PersonId id) const {
    const Person& p = world_.people().all()[id - 1];
    std::string line = "    " + name_of(id) + foreign_mark(id) + ", " + (p.sex == Sex::Female ? "mujer" : "hombre") + " de " +
                       std::to_string(People::age_years(p, world_.days_elapsed()));
    const PersonId partner = demography_ != nullptr ? demography_->partner_of(id) : kNobody;
    if (partner != kNobody) line += "; pareja de " + name_of(partner);
    const std::string note = needs_note(id);
    if (!note.empty()) line += "; " + note;
    if (const std::string sequel = sequel_words(id); !sequel.empty()) line += "; " + sequel;  // 4b (P666)
    // P1285 (Iria, embarazo_gente).
    if (expecting_shows(id)) {
        line += expecting_left(id) <= agenda_->data().params.late_pregnancy_days ? "; espera una criatura; le falta poco"
                                                                                  : "; espera una criatura";
    }
    return line;
}

// ------------------------------------------------------------------ construction (ADR 0043, P320)

namespace {

const char* grade_word(std::size_t grade) {
    static const char* const kWords[] = {"tosca", "corriente", "buena", "fina", "de las que se recuerdan"};
    return kWords[std::min<std::size_t>(grade, 4)];
}

std::string metres(std::int32_t dm) {
    std::string text = std::to_string(dm / 10);
    if (dm % 10 != 0) text += "," + std::to_string(dm % 10);
    return text + " m";
}

std::string bar(std::int32_t per_mille) {
    const std::int32_t filled = std::clamp(per_mille / 100, 0, 10);
    std::string text;
    for (std::int32_t i = 0; i < 10; ++i) text += i < filled ? "#" : ".";
    return text + " " + std::to_string(per_mille / 10) + " %";
}

std::string lower_first(std::string text) {
    if (!text.empty() && text[0] >= 'A' && text[0] <= 'Z') text[0] = static_cast<char>(text[0] - 'A' + 'a');
    return text;
}

// Metres (integer or with a decimal comma or point) to decimetres.
std::optional<std::int32_t> to_dm(std::string_view text) {
    std::string digits(text);
    std::replace(digits.begin(), digits.end(), ',', '.');
    const std::size_t dot = digits.find('.');
    const std::optional<std::int64_t> whole = to_int(std::string_view(digits).substr(0, dot));
    if (!whole || *whole < -10000 || *whole > 10000) return std::nullopt;
    std::int64_t tenths = 0;
    if (dot != std::string::npos) {
        const std::string_view frac = std::string_view(digits).substr(dot + 1);
        if (frac.size() != 1 || frac[0] < '0' || frac[0] > '9') return std::nullopt;
        tenths = frac[0] - '0';
    }
    return static_cast<std::int32_t>(*whole * 10 + (*whole < 0 || digits[0] == '-' ? -tenths : tenths));
}

}  // namespace

std::string TextGame::work_label(WorkId id) const {
    const ConstructionSystem::Work* w = construction_ != nullptr ? construction_->find(id) : nullptr;
    if (w == nullptr) return "la obra " + std::to_string(id);
    const BuildWorkDef& def = construction_->data().works[w->type];
    const std::string what = def.cls == build_code::kShelter  ? "el abrigo"
                             : def.cls == build_code::kRepair ? "el arreglo de la cubierta"
                                                              : "la cabaña";
    return what + (w->owner != kNobody ? " de " + plain_name(w->owner) : std::string()) + " (obra " + std::to_string(id) + ")";
}

// P1353 (calidad-0082.md §16.3): how long a work has not advanced.
std::string TextGame::stall_span(std::int64_t days) {
    if (days < 21) return std::to_string(days) + (days == 1 ? " día" : " días");
    if (days < 63) return std::to_string((days + 3) / 7) + " semanas";
    const std::int64_t months = (days + 15) / 30;
    return std::to_string(months) + (months == 1 ? " mes" : " meses");
}

// P1353: why a work stalls, in the words of `obras` and the report (stall_code).
std::string TextGame::stall_words(const ConstructionSystem::Stall& st) const {
    if (construction_ == nullptr) return {};
    const ConstructionData& data = construction_->data();
    const auto material = [&](std::uint8_t m) {
        if (m >= data.materials.size()) return std::string();
        std::string name = lower_first(data.materials[m].name);
        if (const std::size_t at = name.find(" ("); at != std::string::npos) name.resize(at);  // «roble (postes…)» → «roble»
        return name;
    };
    const std::int32_t month = month_of(world_.date().day_of_year);
    const auto chore = [&](std::uint8_t act) -> std::string {
        if (agenda_ == nullptr || act >= agenda_->data().activities.size()) return {};
        return chore_words(agenda_->data().activities[act].id, month);  // not a chore («reunirse»): nothing
    };
    switch (st.why) {
        case stall_code::kPaused: return "parada por orden";
        case stall_code::kMaterial: {
            // P1824: a short pile does not stop a work (the builders haul it themselves, slower), and
            // bringing it moves the work little (galsim_build_criteria --material): never «falta».
            const std::int64_t loads = st.loads.round_int();
            const std::string m = material(st.material);
            std::string text = "en el montón no hay bastante " + (m.empty() ? std::string("material") : m) + " y lo acarrean ellos";
            if (loads == 1) text += " (en el montón falta una carga)";
            if (loads > 1) text += " (en el montón faltan unas " + std::to_string(loads) + " cargas)";
            return text;
        }
        case stall_code::kDeclined: return "la casa dijo que no a darle prisa";
        case stall_code::kSeason: {
            const std::string m = material(st.material);
            return m.empty() ? std::string("espera a la estación: las cubiertas se arreglan en sus meses")
                             : "espera a la estación: no es tiempo de " + m;
        }
        case stall_code::kOtherWork: {
            std::string other = work_label(st.other);
            if (const std::size_t at = other.find(" (obra "); at != std::string::npos) other.resize(at);
            return "espera otra tarea: están con " + other;
        }
        case stall_code::kPeople: {
            if (st.adults == 0) return "falta gente: no hay en la casa nadie en edad de hacerla";
            if (construction_ != nullptr && st.activity == data.build_activity) return "falta gente: van a la obra, pero no hay tarea que puedan hacer";
            std::string first = chore(st.activity);
            std::string second = st.all_same ? std::string() : chore(st.activity2);
            if (first.empty()) std::swap(first, second);
            if (first.empty()) return "falta gente";
            const std::string what = second.empty() || second == first ? first : first + " y " + second;
            if (st.adult != kNobody) return "falta gente: " + plain_name(st.adult) + " está con " + what;
            return std::string("falta gente: ") + (st.all_same ? "todos con " : "están con ") + what;
        }
        default: return {};
    }
}

std::string TextGame::sleeps_text(PersonId member, const ConstructionSystem* from) const {
    const ConstructionSystem* construction = from != nullptr ? from : construction_;
    const ConstructionSystem::PersonState* s = construction != nullptr ? construction->person(member) : nullptr;
    if (s == nullptr) return "-";
    switch (s->housing) {
        case build_code::kOldCastro: return "en " + settlement_name(mother_);
        case build_code::kInShelter: return "en un abrigo";
        case build_code::kWithKin: {
            const ConstructionSystem::Work* w = construction->find(s->sleeps_in);
            return w != nullptr && w->owner != kNobody ? "con la casa de " + plain_name(w->owner) : "con parientes";
        }
        // The same words as the night's parte (needs_code sites; QA 4 of Uxía, 1).
        case build_code::kOwnHabitable: return "bajo techo, sin acabar";  // P1539 (Iria, calidad-0082 §17.15 4)
        case build_code::kOwnFinished: return "bajo su techo";
        default: return "-";
    }
}

std::string TextGame::house_state_text(PersonId member, const ConstructionSystem* from) const {
    const ConstructionSystem* cs = from != nullptr ? from : construction_;  // the lived copy at night
    const ConstructionSystem::PersonState* s = cs != nullptr ? cs->person(member) : nullptr;
    if (s == nullptr) return "-";
    const ConstructionData& data = cs->data();
    const auto next_task = [&](const ConstructionSystem::Work& w) -> std::string {
        const BuildWorkDef& def = data.works[w.type];
        for (std::size_t i = 0; i < w.tasks.size(); ++i) {
            if (w.tasks[i].done < w.tasks[i].required) return lower_first(data.tasks[def.tasks[i]].name);
        }
        return std::string();
    };
    if (s->housing >= build_code::kOwnHabitable) {
        const ConstructionSystem::Work* w = cs->find(s->sleeps_in);
        if (w == nullptr) return "-";
        std::string text;
        switch (w->condition) {
            case build_code::kLeaking: text = "la cubierta gotea"; break;
            case build_code::kRoofless: text = "sin cubierta"; break;
            case build_code::kTwisted: text = "los postes se pudren por el pie y la casa se ladea"; break;
            default: text = w->roof < data.params.roof_repair ? "la cubierta pide arreglo" : "la cubierta aguanta"; break;
        }
        if (w->status == build_code::kHabitable) {
            const std::string missing = next_task(*w);
            if (!missing.empty()) text += "; le falta " + missing;
        }
        return text;
    }
    const PersonId house = agenda_ != nullptr ? agenda_->household_of(member) : member;
    for (const ConstructionSystem::Work& w : cs->works()) {
        if (w.status != build_code::kBuilding || data.works[w.type].cls != build_code::kHouse || w.owner == kNobody) continue;
        if ((agenda_ != nullptr ? agenda_->household_of(w.owner) : w.owner) != house) continue;
        return "cabaña a medias (" + std::to_string(cs->habitable_progress(w) / 10) + " % para entrar)" +
               (w.paused ? ", parada" : "");
    }
    return "sin cabaña";
}

void TextGame::show_works(std::ostream& out) const {
    if (construction_ == nullptr || !construction_->enabled_for(castro_)) {
        out << "En esta partida no hay obras.\n";
        return;
    }
    const ConstructionData& data = construction_->data();
    out << "OBRAS · " << settlement_name(castro_) << " · " << format_date_es(world_.date()) << ", día " << day() << "\n"
        << " n.º  Obra                             Casa            Dirige                         Va por                               Avance           Duerme\n";
    std::size_t shown = 0;
    for (const ConstructionSystem::Work& w : construction_->works()) {
        if (w.settlement != castro_ || w.status == build_code::kClosed) continue;
        const BuildWorkDef& def = data.works[w.type];
        if (def.cls == build_code::kHouse && w.status == build_code::kFinished) continue;  // a house, not a work
        ++shown;
        std::string name = def.name;
        if (def.cls == build_code::kHouse) name += ", " + metres(w.diameter_dm);
        std::string what;
        for (std::size_t i = 0; i < w.tasks.size() && what.empty(); ++i) {
            if (w.tasks[i].done >= w.tasks[i].required) continue;
            // P1615: the levelling and hauling a solar adds, by what they are and why.
            what = site_task_words(w, i);
            if (what.empty()) what = lower_first(data.tasks[def.tasks[i]].name);
        }
        if (w.paused) what = "parada";
        const bool standing = def.cls == build_code::kShelter && w.status != build_code::kBuilding;
        if (standing) what = "en pie";
        const PersonId foreman = construction_->foreman_of(world_, w);
        std::string boss = "-";
        if (foreman != kNobody) {
            boss = plain_name(foreman);
            if (skills_ != nullptr) {
                // P1314, P1356: «Dirige Reburrus (se defiende)»; the number only with --pruebas.
                const std::int32_t level = skills_->level(foreman, data.building_skill);
                boss += " (" + (options_.details ? std::to_string(level) + ", " : std::string()) +
                        level_words(level, world_.people().all()[foreman - 1].sex,
                                    data.building_skill < skills_->data().skills.size() ? skills_->data().skills[data.building_skill].id : std::string()) + ")";
            }
        }
        // P1615: a hut not yet habitable shows one figure, the one of «para entrar» (as the table of the
        // houses), and the whole work after it if it differs.
        const bool to_enter = def.cls == build_code::kHouse && w.status == build_code::kBuilding;
        const std::int32_t shown_progress = to_enter ? construction_->habitable_progress(w) : construction_->progress(w);
        out << " " << padded(std::to_string(w.id), 4) << " " << padded(name, 32) << " "
            << padded(w.owner != kNobody ? plain_name(w.owner) : "-", 15) << " " << padded(boss, 30) << " "
            << padded(what.empty() ? "acabando" : what, 36) << " " << padded(bar(shown_progress), 16) << " "
            << (def.cls == build_code::kHouse && w.owner != kNobody ? sleeps_text(w.owner) : "-")
            << (standing ? ""
                : w.priority == build_code::kUrgent ? "  [urgente]"
                : w.priority == build_code::kCalm   ? "  [con calma]"
                                                    : "")
            << (to_enter && construction_->progress(w) / 10 != shown_progress / 10
                    ? "  (para entrar; toda la obra, " + std::to_string(construction_->progress(w) / 10) + " %)"
                    : std::string())
            << "\n";
    }
    if (shown == 0) out << "  Ninguna obra abierta.\n";
    // P1353: a work without advance for stall_days or more says why, always.
    for (const ConstructionSystem::Work& w : construction_->works()) {
        if (w.settlement != castro_) continue;
        const ConstructionSystem::Stall st = construction_->stall_reason(world_, w);
        if (st.why == stall_code::kNone || st.days < data.params.stall_days) continue;
        std::string label = work_label(w.id);
        if (!label.empty()) label[0] = static_cast<char>(label[0] - 'a' + 'A');
        out << "  " << label << ": sin avanzar desde hace " << stall_span(st.days) << " · " << stall_words(st) << ".\n";
    }
    // P1407 (calidad-0082.md §16.3): a work that found the pile short today works slowly
    // («va despacio»), or not at all if it did not advance («parada»); said here only, the
    // report keeps its line for stall_days without advance (above).
    if (construction_->worked_day() == world_.days_elapsed()) {
        std::vector<WorkId> slow;
        for (const ConstructionSystem::PileShort& ps : construction_->pile_short()) {
            const ConstructionSystem::Work* w = construction_->find(ps.work);
            if (w == nullptr || w->settlement != castro_ || std::find(slow.begin(), slow.end(), ps.work) != slow.end()) continue;
            const ConstructionSystem::Stall st = construction_->stall_reason(world_, *w);
            if (st.why == stall_code::kMaterial && st.days >= data.params.stall_days) continue;  // said above
            slow.push_back(ps.work);
            std::string material;
            if (ps.material < data.materials.size()) {
                material = lower_first(data.materials[ps.material].name);
                if (const std::size_t at = material.find(" ("); at != std::string::npos) material.resize(at);
            }
            const std::int64_t loads = construction_->loads_beyond_pile(*w).round_int();
            std::string label = work_label(w->id);
            if (!label.empty()) label[0] = static_cast<char>(label[0] - 'a' + 'A');
            // Not advanced today: the pile gave nothing (parada); else it advanced with less.
            // P1824, P1825 (galsim_build_criteria --material): the builders haul it themselves, and the
            // loads the work wants, put in the pile, bring the hut under its roof about a day earlier:
            // what holds a hut back is the people on it. Said so, not «falta barro».
            const bool stopped = st.why == stall_code::kMaterial;
            out << "  " << label << (stopped ? ": parada · " : ": va despacio · ") << "en el montón no hay bastante "
                << (material.empty() ? std::string("material") : material) << " y lo acarrean ellos";
            if (loads == 1) out << " (una carga para toda la obra)";
            if (loads > 1) out << " (unas " << larder_rules::round_digits(loads, 2) << " cargas para toda la obra)";  // P1315
            out << "; traerlo la adelanta poco: lo que la hace ir deprisa es más gente en ella";
            out << ".\n";
        }
    }
    // Who works today, and where.
    // QA 0082 (9): the places count half-days (a person can be in the wood in the morning and
    // in the castro in the afternoon), so the line says so and the parts add up to the total.
    std::vector<PersonId> people;
    std::vector<std::pair<PersonId, std::uint8_t>> halves;
    std::map<std::string, std::size_t> places;
    if (construction_->worked_day() == world_.days_elapsed()) {
        for (const ConstructionSystem::Assignment& a : construction_->today()) {
            if (std::find(people.begin(), people.end(), a.person) == people.end()) people.push_back(a.person);
            const std::pair<PersonId, std::uint8_t> half{a.person, a.slot};
            if (std::find(halves.begin(), halves.end(), half) != halves.end()) continue;
            halves.push_back(half);
            if (agenda_ != nullptr && a.place < agenda_->data().places.size()) ++places[agenda_->data().places[a.place].name];
        }
    }
    out << "  Hoy en obra: " << people.size() << (people.size() == 1 ? " persona" : " personas");
    if (!halves.empty()) {
        // P1315: in jornadas, also each place («castro: una jornada y media», Iria §21.6.9).
        out << ", " << jornadas_words(static_cast<std::int64_t>(halves.size())) << " (";
        bool first = true;
        for (const auto& [place, n] : places) {
            out << (first ? "" : " · ") << lower_first(place) << ": " << jornadas_words(static_cast<std::int64_t>(n));
            first = false;
        }
        out << ")";
    }
    out << ".\n";
}

void TextGame::show_work(std::string_view number, std::ostream& out) const {
    const std::optional<std::int64_t> n = to_int(number);
    const ConstructionSystem::Work* w =
        construction_ != nullptr && n && *n > 0 && *n <= 0xFFFFFFFFLL ? construction_->find(static_cast<WorkId>(*n)) : nullptr;
    if (w == nullptr) {
        out << "No hay ninguna obra con ese número. Escribe «obras».\n";
        return;
    }
    const ConstructionData& data = construction_->data();
    const BuildWorkDef& def = data.works[w->type];
    out << def.name << " · obra " << w->id << (w->owner != kNobody ? " · casa de " + name_of(w->owner) : std::string())
        << (w->initial > Fixed::zero() ? std::string(" · empezada antes de la salida")
                                        : " · empezada el " + format_date_es(date_from_days(world_.config().start_year, w->opened)))
        << "\n";
    if (def.cls == build_code::kHouse || def.cls == build_code::kShelter) {
        out << "  " << metres(w->diameter_dm) << " de diámetro";
        if (w->cover < data.materials.size()) out << ", cubierta de " << lower_first(data.materials[w->cover].name);
        out << ".\n";
    }
    const char* status = w->status == build_code::kBuilding  ? "en obra"
                         : w->status == build_code::kHabitable ? "ya se vive en ella; quedan tareas"
                         : w->status == build_code::kFinished  ? "acabada"
                                                               : "cerrada";
    out << "  Estado: " << status << (w->paused ? " (parada)" : "") << ". Avance " << construction_->progress(*w) / 10
        << " %; para entrar a vivir, " << construction_->habitable_progress(*w) / 10 << " %. Horas de trabajo en el cerro nuevo: "
        << w->real_hours.round_int() << ".\n";
    const bool today = construction_->worked_day() == world_.days_elapsed();
    for (std::size_t i = 0; i < w->tasks.size(); ++i) {
        const ConstructionSystem::TaskState& t = w->tasks[i];
        const bool done = t.done >= t.required;
        out << "  " << (done ? "[x] " : "[ ] ") << padded(data.tasks[def.tasks[i]].name, 34);
        if (!done && t.required > Fixed::zero()) {
            out << " " << (t.done * Fixed::from_int(100) / t.required).floor_int() << " %";
        }
        if (t.hours > Fixed::zero()) out << " · " << grade_word(data.grade_of(construction_->task_quality(*w, i)));
        std::vector<std::string> who;
        if (today) {
            for (const ConstructionSystem::Assignment& a : construction_->today()) {
                if (a.work == w->id && a.task == i) {
                    const std::string name = plain_name(a.person);
                    if (std::find(who.begin(), who.end(), name) == who.end()) who.push_back(name);
                }
            }
        }
        if (!who.empty()) {
            out << " · hoy:";
            for (std::size_t k = 0; k < who.size(); ++k) out << (k == 0 ? " " : ", ") << who[k];
        }
        out << "\n";
    }
    if (w->status == build_code::kHabitable || w->status == build_code::kFinished) {
        out << "  Cubierta: " << (w->roof * Fixed::from_int(100)).floor_int() << " % ("
            << grade_word(data.grade_of(w->roof_quality)) << "); postes: " << (w->posts * Fixed::from_int(100)).floor_int()
            << " % (" << grade_word(data.grade_of(w->posts_quality)) << ").";
        if (w->owner != kNobody) {
            std::string state = house_state_text(w->owner);
            if (!state.empty() && state[0] >= 'a' && state[0] <= 'z') state[0] = static_cast<char>(state[0] - 'a' + 'A');
            out << " " << state << ".";
        }
        out << "\n";
    }
}

void TextGame::send_build(OrderRequest request, std::ostream& out, const std::string& label) {
    request.day = world_.days_elapsed() + 1;
    const OrderId id = world_.submit_order(request);
    if (id == kNoOrder) {
        out << "La cola no admite esa orden.\n";
        return;
    }
    record_order(request);
    // QA 0082 (6): the order's number only with --pruebas.
    if (options_.details) out << "Orden " << id << " enviada: «";
    else out << "Hecho: «";
    out << (label.empty() ? order_kind_name(request.kind) : label) << "»; se resuelve mañana, antes del trabajo.\n";
    (void)write_record(out);
}

void TextGame::build_order(const std::string& command, std::span<const std::string_view> words, std::ostream& out) {
    if (construction_ == nullptr || !construction_->enabled_for(castro_)) {
        out << "En esta partida no hay obras.\n";
        return;
    }
    const ConstructionData& data = construction_->data();
    OrderRequest request;
    if (command == "sugerir-obra") {
        if (words.size() < 2) {
            out << "Di la casa (una persona, por nombre o número) y la obra: cabaña, abrigo o reparar.\n";
            return;
        }
        const std::vector<PersonId> who = find_people(words[0]);
        if (who.size() != 1) {
            out << (who.empty() ? "No encuentro a «" : "Hay varias personas llamadas «") << words[0]
                << "»; usa su número (lo ves en «gente»).\n";
            return;
        }
        const std::string kind = lower_ascii(words[1]);
        const std::uint8_t cls = kind == "cabana" || kind == "cabaña" ? build_code::kHouse
                                 : kind == "abrigo" ? build_code::kShelter
                                 : kind == "reparar" ? build_code::kRepair
                                                     : 0xFF;
        const BuildWorkDef* def = cls == 0xFF ? nullptr : data.first_of_class(cls);
        if (def == nullptr) {
            out << "La obra puede ser cabaña, abrigo o reparar.\n";
            return;
        }
        request.kind = order_kind::kSuggestWork;
        request.target = who[0];
        request.params[0] = data.work_index(def) + 1;
        std::vector<std::int32_t> numbers;
        for (std::size_t i = 2; i < words.size(); ++i) {
            const std::string w = lower_ascii(words[i]);
            bool material = false;
            for (std::size_t m = 0; m < data.materials.size(); ++m) {
                if (data.materials[m].id.substr(0, w.size()) == w && !w.empty()) {
                    request.params[3] = static_cast<std::int64_t>(m) + 1;
                    material = true;
                    break;
                }
            }
            if (material) continue;
            const std::optional<std::int32_t> dm = to_dm(words[i]);
            if (!dm) {
                out << "«" << words[i] << "» no es ni un número ni una cubierta (paja, brezo, retama, junco).\n";
                return;
            }
            numbers.push_back(*dm);
        }
        if (numbers.size() > 3) {
            out << "Como mucho: x y (en metros desde el centro del castro) y el diámetro.\n";
            return;
        }
        const auto pack = [](std::int32_t low, std::int32_t high) {
            return static_cast<std::int64_t>((static_cast<std::uint64_t>(static_cast<std::uint32_t>(high)) << 32) |
                                             static_cast<std::uint32_t>(low));
        };
        if (numbers.size() >= 2) request.params[1] = pack(numbers[0], numbers[1]);
        if (numbers.size() == 1 || numbers.size() == 3) request.params[2] = pack(numbers.back(), 0);
        send_build(request, out);
        return;
    }
    if (words.empty()) {
        out << "Di el número de la obra (lo ves en «obras»).\n";
        return;
    }
    const std::optional<std::int64_t> work = to_int(words[0]);
    if (!work || *work < 1 || *work > 0xFFFFFFFFLL) {
        out << "«" << words[0] << "» no es un número de obra.\n";
        return;
    }
    request.target = static_cast<std::uint32_t>(*work);
    if (command == "prioridad") {
        const std::string level = words.size() > 1 ? lower_ascii(words[1]) : std::string();
        request.kind = order_kind::kWorkPriority;
        request.params[0] = level == "urgente" ? build_code::kUrgent
                            : level == "normal" ? build_code::kNormal
                            : level == "calma"  ? build_code::kCalm
                                                : 0;
        if (request.params[0] == 0) {
            out << "La prioridad es urgente, normal o calma.\n";
            return;
        }
    } else if (command == "dirige") {
        const std::vector<PersonId> who = words.size() > 1 ? find_people(words[1]) : std::vector<PersonId>{};
        if (who.size() != 1) {
            out << "Di quién dirige (nombre o número; si hay dos con el mismo nombre, el número).\n";
            return;
        }
        request.kind = order_kind::kWorkForeman;
        request.params[0] = who[0];
        // P1828: checked as the core will (P686), never «Hecho» and rejected tomorrow.
        const ConstructionSystem::ForemanCheck check =
            construction_->foreman_check(world_, request.target, who[0], world_.days_elapsed());
        if (check.reason != order_reason::kNone) {
            const ConstructionSystem::Work* w = construction_->find(request.target);
            if (check.reason == order_reason::kInvalidTarget || w == nullptr) {
                out << "La obra " << *work << " no se puede dirigir: no está abierta, ya está acabada o es de todos. Mira «obras».\n";
                return;
            }
            if (check.reason == order_reason::kInvalidParams) {
                out << plain_name(who[0]) << " no puede: la obra " << *work << " la dirige alguien adulto de la casa de "
                    << plain_name(w->owner);
                std::vector<std::string> names;
                for (const PersonId m : check.adults) names.push_back(plain_name(m));
                if (!names.empty()) {
                    out << " (";
                    for (std::size_t i = 0; i < names.size(); ++i) out << (i == 0 ? "" : i + 1 == names.size() ? " o " : ", ") << names[i];
                    out << ")";
                }
                out << ".\n";
                return;
            }
            out << "La casa dirá que no: " << plain_name(who[0]) << " sabe de obra mucho menos que "
                << plain_name(check.current) << ", que la lleva" << (w->foreman == check.current ? "" : "ría") << ".\n";
            return;
        }
    } else {
        request.kind = order_kind::kWorkPause;
        request.params[0] = command == "pausar" ? 0 : command == "seguir-obra" ? 1 : 2;
    }
    send_build(request, out);
}

void TextGame::show_catalog(std::ostream& out) const {
    out << "Órdenes en cifras (contrato de diseño §4.1), para pruebas: para jugar, usa «proponer» y «sondear».\n"
           "Se escriben «orden <tipo> [p0 p1 p2 p3] [sujeto=N] [en=N]»; p3 es siempre «insistir» (0 o 1) y\n"
           "«en=N» es dentro de cuántos días se trata (1 = mañana). La asamblea trata las propuestas el día de\n"
           "la asamblea de su estación; los dilemas aún no tienen sistema y el núcleo los rechaza con su motivo.\n";
    for (const KindInfo& info : kCatalog) {
        out << "  " << info.word << " (" << info.kind << ") · " << info.title << " · " << info.when << "\n      "
            << info.params << "\n";
    }
}

void TextGame::show_orders(std::ostream& shown) const {
    const auto mine = [this](const Order& o) { return life_ == nullptr || !life_->by_community(o.id); };  // P594
    const std::span<const Order> orders = world_.orders().all();
    if (std::none_of(orders.begin(), orders.end(), mine)) {
        shown << "No has dado ninguna orden.\n";
        return;
    }
    std::ostringstream out;  // one line per order, «  <n.º>. …»
    for (const Order& o : orders) {
        if (!mine(o)) continue;
        if (o.kind >= order_kind::kStance && o.kind <= order_kind::kEncounter) {
            // Q11 (Iria §20.11.8): the orders of the war in words.
            out << "  " << o.id << ". " << war_order_words(o) << ", para el "
                << format_date_es(date_from_days(world_.config().start_year, o.day)) << " (día " << o.day - start_day_ << ") ";
            switch (o.status) {
                case OrderStatus::kPending: out << "(pendiente)\n"; break;
                case OrderStatus::kApplied: out << "(hecha)\n"; break;
                case OrderStatus::kRejected: {
                    std::string why = o.reason == order_reason::kDeclined ? std::string("dijo que no") : order_reason_text(o.reason);
                    if (!why.empty() && why.back() == '.') why.pop_back();
                    out << "(no se pudo: " << why << ")\n";
                    break;
                }
                case OrderStatus::kCancelled: out << "(anulada)\n"; break;
            }
            continue;
        }
        const Proposal* proposal = assembly_ != nullptr ? assembly_->data().find(o.kind) : nullptr;
        out << "  " << o.id << ". «" << (proposal != nullptr ? proposal->name : order_kind_name(o.kind)) << "» para el "
            << format_date_es(date_from_days(world_.config().start_year, o.day)) << " (día " << o.day - start_day_
            << "): ";
        const AssemblyDecision* decision = nullptr;
        for (const AssemblyDecision& d : assembly_ != nullptr ? assembly_->decisions() : std::span<const AssemblyDecision>{}) {
            if (d.order == o.id) decision = &d;
        }
        if (decision != nullptr) {
            out << proposal->options[decision->option].text << (decision->insisted ? " (insististe)" : "") << " → ";
            switch (decision->outcome) {
                case assembly_outcome::kPassed: out << "salió adelante"; break;
                case assembly_outcome::kReduced:
                    out << "salió a medias: " << proposal->options[decision->option].reduction_text;
                    break;
                case assembly_outcome::kPostponed: out << "se aplazó.\n"; continue;
                default: out << "no salió.\n"; continue;
            }
            out << (applied(decision->kind) ? ".\n" : " (esta versión todavía no la aplica).\n");
            continue;
        }
        switch (o.status) {
            case OrderStatus::kPending: out << "pendiente.\n"; break;
            case OrderStatus::kApplied: out << "aplicada.\n"; break;
            case OrderStatus::kRejected:
                // An errand is one person's answer (ADR 0055).
                out << "rechazada; "
                    << (o.reason == order_reason::kDeclined && o.kind == order_kind::kErrand ? std::string("dijo que no.")
                                                                                             : order_reason_text(o.reason))
                    << "\n";
                break;
            case OrderStatus::kCancelled: out << "anulada.\n"; break;
        }
    }
    // QA 0082 (6, 9): without --pruebas, no numbers, and the same order given many times at once
    // («zona sugerir») in one line.
    std::istringstream lines(out.str());
    std::string line, last;
    std::size_t times = 0;
    const auto flush = [&]() {
        if (times == 0) return;
        if (times > 1 && last.size() > 1 && last.back() == '.') last += " (" + std::to_string(times) + " veces)";
        shown << last << "\n";
    };
    while (std::getline(lines, line)) {
        if (!options_.details) {
            const std::size_t dot = line.find(". ");
            if (line.rfind("  ", 0) == 0 && dot != std::string::npos && dot > 2 &&
                line.find_first_not_of("0123456789", 2) == dot) {
                line = "  " + line.substr(dot + 2);
            }
        }
        if (!options_.details && times > 0 && line == last) {
            ++times;
            continue;
        }
        flush();
        last = line;
        times = 1;
    }
    flush();
    show_norms(shown);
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
    record_order(request);
    out << "Orden " << id << " enviada: «" << info->title << "», para el "
        << format_date_es(date_from_days(world_.config().start_year, request.day)) << " (día "
        << request.day - start_day_ << "). Se resuelve ese día, antes de que empiece el trabajo.\n";
    (void)write_record(out);
}

void TextGame::record_order(const OrderRequest& request) {
    ScriptedOrder scripted;
    static_cast<OrderRequest&>(scripted) = request;
    scripted.day = request.day - start_day_;
    scripted.sent = day();
    recorded_.push_back(scripted);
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
    neighbours_named_ = 0;  // QM21: each screen names the neighbours' castros once
    const std::string command = lower_ascii(words[0]);
    const std::span<const std::string_view> rest = std::span<const std::string_view>(words).subspan(1);

    // Una vida: only the person's commands, or choosing who she is (ADR 0053, 0054 §18b).
    // ADR 0099 (T3.3): a card of Una vida is chosen by its key, as galsim_game_choose writes it.
    if (vida() && led_ != kNobody && (command == "tarjeta" || command == "tarjetas")) {
        card_command(command, rest, out);
        return true;
    }
    if (vida() && command != "guardar" && command != "cargar" && command != "huella" && command != "fin" &&
        command != "salir") {
        if (led_ == kNobody) return execute_choose(command, rest, out);
        return execute_person(command, rest, out);
    }
    // The person mode has its own commands (§13); saving, loading and the hash are shared.
    if (led_ != kNobody && command != "guardar" && command != "cargar" && command != "huella" && command != "fin" &&
        command != "salir") {
        return execute_person(command, rest, out);
    }
    // ADR 0099: the decision cards («1»…«9», «porque», «detalle», «tarjetas», «tarjeta <clave> <n.º>»).
    if ((command.size() == 1 && command[0] >= '1' && command[0] <= '9') || command == "porque" || command == "detalle" ||
        command == "tarjetas" || command == "tarjeta") {
        card_command(command, rest, out);
        return true;
    }
    if (command == "llevar") {
        take_person(rest, out);
        return true;
    }
    const auto count = [&](std::int64_t fallback) -> std::optional<std::int64_t> {
        if (rest.empty()) return fallback;
        return to_int(rest[0]);
    };
    if ((command == "ayuda" || command == "?") && !rest.empty() && lower_ascii(rest[0]) == "robos") {
        theft_help(out);  // P1475
        return true;
    }
    if ((command == "ayuda" || command == "?") && !rest.empty() && lower_ascii(rest[0]) == "zonas" && zones_ != nullptr && !vida()) {
        zone_command("zona", {}, out);  // the zones' help, with the line of the firewood (P1552)
        return true;
    }
    if ((command == "ayuda" || command == "?") && !rest.empty() &&
        (lower_ascii(rest[0]) == "sitios" || lower_ascii(rest[0]) == "solares")) {
        sites_help(out);  // P1480 (§5.8.2, 6)
        return true;
    }
    // QA regalo R10: «ayuda regalo» and «regalo» or «convite» alone say how it is proposed.
    if (((command == "ayuda" || command == "?") && !rest.empty() &&
         (lower_ascii(rest[0]) == "regalo" || lower_ascii(rest[0]) == "convite" || lower_ascii(rest[0]) == "para_fuera")) ||
        ((command == "regalo" || command == "convite") && rest.empty())) {
        give_out_help(out);
        return true;
    }
    if (command == "sitios" || command == "solares") {  // «solares», the design's name (never on screen)
        show_sites(rest, out);
        return true;
    }
    if (command == "sitio") {
        site_command(rest, out);
        return true;
    }
    if (command == "ayuda" || command == "?") {
        out << "Qué puedes hacer:\n"
               "  tarjetas       lo que hay que decidir ahora, una tarjeta cada vez; «1», «2»… eligen en la abierta y\n"
               "                 «porque» da su texto entero (ADR 0099)\n"
               "  seguir         avanza hasta la siguiente parada: la víspera de la próxima asamblea («estacion» es lo mismo);\n"
               "                 frena antes si el fuego de una quema se escapa, la víspera de una quema de lo común con viento\n"
               "                 o la noche de un robo\n"
               "  seguir hasta aviso   avanza día a día y frena solo con lo grave: una muerte, un mal de pecho, la asamblea,\n"
               "                 el fuego de una quema que se escapa, la víspera con viento de una quema de lo común y un robo\n"
               "  dia [N]        avanza N días (1 si no dices nada) y da el parte; se para en la víspera de una asamblea\n"
               "                 y la noche de un robo\n"
               "  semana [N]     avanza N semanas (igual)\n"
               "  parte          repite el parte de hoy, con la tabla entera de lo que se hace\n"
               "  novedades      todas las novedades del último parte, también las que no cupieron\n"
               "  hoy            lo que se hace hoy en Castrolandín, franja a franja\n"
               "  asamblea       el menú de la próxima asamblea y las casas que votan\n"
               "  sondear <propuesta> <letra> [insistir]    qué piensa cada casa y qué saldría, sin cambiar nada\n"
               "  proponer <propuesta> <letra> [insistir]   lleva la propuesta a la próxima asamblea\n"
               "  proponer regalo <vecino> <n> <cosa> · proponer convite <vecino>   lo que se pone para fuera (con los vecinos; se vota en la asamblea; «ayuda regalo»)\n"
               "  agenda [quién] qué hace hoy cada persona de Castrolandín, o una (nombre o número)\n"
               "  gente          quién vive en cada castro, casa por casa, dónde duerme y cómo está su casa\n"
               "  ganado         las cabezas del castro y de cada casa, si son pocas o sobran y qué se hará el día de sacrificio\n"
               "  despensa [casa|castro|tabla|comida|simiente|ganado|lena|obra]  las tarjetas del castro; la ficha de una casa; lo común y la semana; todas las casas; una categoría\n"
               "  grafica comida [casa] [mes|estacion|anio] [sin-prevision] [por-persona|dias]  cómo va la comida y el mes que viene\n"
               "  grafica castro [comida|simiente|ganado] [mes|estacion|anio]  el castro en conjunto: casas por estado y quién tira del total\n"
               "  despensa exportar <archivo>  la despensa de hoy en JSON (para la maqueta)\n"
               "  deudas                lo que unas casas deben a otras: cuánto, desde cuándo y si está vencido\n"
               "  trueque               lo que se suele dar en el castro por cada cosa y lo que se mueve entre las casas\n"
               "  prestar <casa> <casa> [semanas]   pide a la primera casa que preste a la segunda (1-8 semanas; 4 si no dices)\n"
               "  prestar <casa> <casa> simiente <cultivo>   pide a la primera casa simiente de ese cultivo para la segunda\n"
               "  perdonar <casa> <casa>            pide a la primera casa que perdone lo que le debe la segunda\n"
               "  abrir-reserva <casa> [semanas]    da a esa casa de lo que han apartado las demás (norma de la reserva; cuesta prestigio)\n"
               "  cambiar <casa> <casa> <cosa> por <cuánto> <cosa>   propón a la primera casa que cambie con la segunda lo que\n"
               "                 recibe (kilos o cabezas); lo que da lo ponen ellas, y si a una le parece poco, se ofende contigo\n"
               "  monte          el monte, los campos y las sendas: lo que se cierra porque nadie lo trabaja\n"
               "  quemar <sitio> [trozo] [mañana]   quema un trozo del monte que es solo vuestro en febrero o marzo: el\n"
               "                 primer día bueno, o mañana aunque sople («no-quemar <sitio>»: este año no) · abrir-senda <sitio>\n"
               "                 Cada monte se quema por trozos: un trozo es lo que una cuadrilla quema en un día.\n"
               "                 El monte que compartís con un vecino (la braña, el collado) se quema por acuerdo, en la\n"
               "                 asamblea: «proponer quema_compartida a collado 3» (el trozo, por su número o su nombre).\n"
               "  encargo <persona> quemar|rozar   pide a su casa que queme su campo cerrado, o que lo roce ya\n"
               "  obras          las obras de Castrolandín: quién dirige, por dónde van y dónde duerme cada casa\n"
               "  obra <n.º>     una obra tarea a tarea: qué está hecho, quién trabajó hoy y cómo quedó\n"
               "  sitios [<casa>] [<n.º>]   dónde levanta cada casa su cabaña: sus sitios y la ficha de uno («ayuda sitios»)\n"
               "  sitio <casa> <n.º>        le da ese sitio, el día que abre su cabaña\n"
               "  llegadas       quién ha venido de fuera a pedir sitio y quién es aún de fuera\n"
               "  acoger <n.º> si|no|dejar  hablar a favor o en contra de darle sitio en la asamblea, o dejarlo a las casas\n"
               "  sugerir-obra <casa> cabaña|abrigo|reparar [x y] [diámetro] [paja|brezo|retama|junco]\n"
               "                 propón una obra a una casa (una persona de ella; x y y en metros desde el centro)\n"
               "  prioridad <n.º> urgente|normal|calma   ·   dirige <n.º> <persona>\n"
               "  pausar <n.º>   ·   seguir-obra <n.º>   ·   dejar <n.º> (solo si no ha pasado del replanteo, o un abrigo)\n"
               "  zona <tipo> <lugar> [casa] [gente N]   marca una zona de trabajo: campo, pasto, leña, caza, pesca,\n"
               "                 recolección o piedra, en río, monte, bosque, campo, barrero o un sitio (con «zona», la lista)\n"
               "  zona sugerir   la ayuda marca una zona de cada y un campo por casa · zona gente|ofrecer|quitar <n.º> ...\n"
               "                 Repartir turnos trae quejas: alguna casa dirá que otra no ha dado sus días.\n"
               "  zonas          cómo van las zonas: quién va, por qué no va nadie, lo que rinden y lo que aguanta el monte\n"
               "  encargo <persona> <qué> <lugar> <días>   explorar, cazar, pescar, recoger, piedra o vigilar · encargo volver <persona>\n"
               "  mandar <persona>   tras un «no» a un encargo (en los últimos 7 días), va porque lo mandas, pagando\n"
               "                 prestigio (desde «Te escuchan»; el precio sale en el parte, junto al «no»)\n"
               "  imponer <n.º>  con «Mandas», impón una propuesta que perdió en la asamblea de esta estación\n"
               "  meta [<n.º>|ninguna]   la meta del año: la asamblea de primavera ofrece tres; cumplida, da prestigio\n"
               "                 y confianza por encima de lo que llega solo\n"
            << (war_on() ? "  postura tranquilos|atentos|peligro   si alguien vela de noche y el ganado se recoge antes (cuesta leche y,\n"
                           "                 sin motivo, confianza)\n"
                           "  perseguir ya|juntar <n>|dejar   ·   encuentro pelear|hablar|asustar|dejar   en la parada de un robo:\n"
                           "                 qué hace la partida al alba y qué hacer si los alcanzan\n"
                           "  robos          lo que se sabe de cada robo, con su número; con él y el del vecino («ayuda robos»):\n"
                           "  acusar <robo> <vecino> · ver-ganado <robo> <vecino> · dejarlo <robo>\n"
                           "  preguntar <persona> <robo> <vecino>   pasa el día fuera, preguntando donde viven ellos\n"
                           "  ir-a-por <robo>   con el robo sabido y en su mes, la casa robada va a buscarlo a su castro\n"
                           "  plan           quién encabeza, quién sale, quién vela y quién cura si vienen («(por defecto)»: lo que sale solo)\n"
                           "  papel <persona> <papel>   salen, vigia, cura, avisa, encabeza, puerta, ganado, refugio o defecto\n"
                         : "")
            << command_help()
            << "  oficios [quién]   quién destaca en cada oficio y quién aprende; con un nombre o número, su ficha\n"
               "  llevar <quién> vive el día de mañana como esa persona, franja a franja (modo persona; «soltar» vuelve)\n"
               "  mis-ordenes    tus propuestas y órdenes, qué fue de ellas y las normas aprobadas\n"
            // QA 0082 (6): the commands for tests only with --pruebas (they still work without it).
            << (options_.details ? "  ordenes        las órdenes en cifras (para pruebas) y qué significa cada número\n"
                                   "  orden <tipo> [p0 p1 p2 p3] [sujeto=N] [en=N]   da una orden en cifras (para pruebas)\n"
                                   "  huella         la huella del estado (para comprobar que una repetición sale igual)\n"
                                 : "")
            << (options_.details && conflicts_ != nullptr && conflicts_->enabled()
                    ? "  cuentas        (pruebas) los roces abiertos con sus pesos, el recelo entre casas y las casas apartadas\n"
                    : "")
            << "  guardar [nombre]   guarda la partida en nombre.partida (sin nombre, castrolandin.partida)\n"
               "  cargar [nombre]    carga una partida guardada y sigue desde ella\n"
               "  fin (o salir)  termina la partida\n"
               "Las líneas que empiezan por # no se leen.\n";
        return true;
    }
    if (command == "dia" || command == "dias" || command == "semana") {  // «dias N» also in El común
        const std::optional<std::int64_t> n = count(1);
        const std::int64_t per = command == "semana" ? 7 : 1;
        if (!n || *n < 1 || *n * per > kMaxStep) {
            out << "Di cuántos: de 1 a " << kMaxStep / per << ".\n";
            return true;
        }
        // Nothing skips an assembly by accident: stop on its eve (P94).
        std::int64_t days = *n * per;
        const std::int64_t today = world_.days_elapsed();
        std::int64_t assembly = assembly_ != nullptr ? assembly_->next_assembly_day(world_, today) : -1;
        // QA 0082 (7): on the eve itself, the next stop is the eve of the assembly after it (as
        // «seguir», next_stop); before, «semana 100» from an eve skipped every assembly.
        if (assembly == today + 1) assembly = assembly_->next_assembly_day(world_, assembly);
        if (assembly > today + 1 && today + days > assembly - 1) {
            days = assembly - 1 - today;
            const Season season = season_of(date_from_days(world_.config().start_year, assembly).day_of_year);
            out << "Mañana es la asamblea de " << season_word(season) << ": me paro aquí.\n";
        }
        advance(days, out);
        return true;
    }
    if (command == "seguir" && !rest.empty() && lower_ascii(rest[0]) == "hasta") {
        follow_until_warning(out);
        return true;
    }
    if (command == "seguir" || command == "estacion") {
        follow_to(next_stop(), out);
        return true;
    }
    if (command == "asamblea") {
        if (assembly_ == nullptr || assembly_->next_assembly_day(world_, world_.days_elapsed()) < 0) {
            out << "No hay ninguna asamblea a la vista.\n";
            return true;
        }
        const std::int64_t next = assembly_->next_assembly_day(world_, world_.days_elapsed());
        if (next != world_.days_elapsed() + 1) {
            out << "La próxima asamblea es el " << format_date_es(date_from_days(world_.config().start_year, next))
                << " Puedes llevarle propuestas desde ya; «seguir» te lleva a su víspera.\n";  // the date ends in «a. C.»
            return true;
        }
        show_houses(out);
        show_norms(out);
        show_assembly_menu(out);
        return true;
    }
    if (command == "proponer" || command == "sondear") {
        propose(rest, command == "proponer", out);
        return true;
    }
    if (command == "hoy") {
        show_today(out, true);
        return true;
    }
    if (command == "parte") {
        // P1624 (G1): the last parte again, as it came out (after loading, the one of the
        // day saved); it never counts as a parte nor empties «novedades».
        if (reports_ > 0) {
            out << last_report_.text;
            return true;
        }
        today_shown_.clear();  // the whole table again
        reported_until_ = std::min(reported_until_, world_.days_elapsed() - 1);
        report(out);
        return true;
    }
    if (command == "novedades") {  // QA 0082 (7): every line of the last parte, also those cut
        if (last_report_.news.empty()) {
            out << "El último parte no trajo novedades.\n";
        } else {
            out << "Novedades del último parte (" << last_report_.news.size() << "):\n";
            for (const NewsLine& n : last_report_.news) {
                out << "  - " << n.text << "\n";
                for (const std::string& part : n.parts) out << "      - " << part << "\n";  // P1298: what a line joins
            }
        }
        return true;
    }
    if (command == "agenda") {
        show_agenda(rest.empty() ? std::string_view{} : rest[0], out);
        return true;
    }
    if (command == "oficios") {
        show_skills(rest.empty() ? std::string_view{} : rest[0], out);
        return true;
    }
    if (command == "gente") {
        show_people(out);
        return true;
    }
    if (command == "llegadas") {  // ADR 0091
        show_arrivals(out);
        return true;
    }
    if (command == "acoger") {  // ADR 0091: order 940
        arrival_command(rest, out);
        return true;
    }
    if (command == "ganado") {
        show_herd(out);
        return true;
    }
    if (command == "monte") {
        show_mountain(out);
        return true;
    }
    if (command == "despensa") {
        show_larder(rest, out);
        return true;
    }
    if (command == "grafica" || command == "gráfica") {
        larder_chart(rest, out);
        return true;
    }
    if (command == "deudas") {
        show_debts(out);
        return true;
    }
    if (command == "trueque") {
        show_trade(out);
        return true;
    }
    if (command == "cambiar") {
        errand_trade_command(rest, out);  // E3c (910)
        return true;
    }
    if (vida() && (command == "ofrecer" || command == "tantear" || command == "aceptar" || command == "rechazar")) {
        table_command(command, rest, out);  // E3c, Una vida (912, 913, 915)
        return true;
    }
    if (command == "mesa") {
        show_table(rest, out);
        return true;
    }
    if (vida() && (command == "pedir" || command == "devolver" || command == "perdonar")) {
        life_debt_command(command, rest, out);  // E2d, Una vida (903, 904, 906)
        return true;
    }
    if (command == "prestar" || command == "perdonar" || command == "abrir-reserva") {
        debt_command(command, rest, out);
        return true;
    }
    if (command == "bodas" && options_.details) {
        show_weddings_test(out);  // CF18-b (§18.5): only the test view
        return true;
    }
    if (command == "robo-forzado" && options_.details) {
        theft_test_hook(rest, out);
        return true;
    }
    if (command == "boda-forzada" && options_.details) {
        wedding_test_hook(rest, out);
        return true;
    }
    if ((command == "cerrar-campo" || command == "fuego") && options_.details) {
        mountain_test_hook(command, rest, out);
        return true;
    }
    if (command == "quemar" || command == "no-quemar" || command == "abrir-senda") {
        mountain_command(command, rest, out);
        return true;
    }
    if (command == "cuentas" && options_.details && conflicts_ != nullptr && conflicts_->enabled()) {
        conflict_test_view(out);
        war_test_view(out);
        return true;
    }
    if (command == "robos" || command == "acusar" || command == "ver-ganado" || command == "ver_ganado" || command == "preguntar" ||
        command == "dejarlo") {
        theft_command(command == "ver_ganado" ? std::string("ver-ganado") : command, rest, out);  // 0085 (P1413-P1417)
        return true;
    }
    if (command == "ir-a-por" || command == "ir_a_por") {
        raid_command(rest, out);  // P1412 (ADR 0063 §21.22)
        return true;
    }
    if (command == "res-vista" && options_.details) {
        seen_test_hook(rest, out);  // P1412: the beast seen today (only --pruebas)
        return true;
    }
    if (command == "postura" || command == "perseguir" || command == "encuentro" || command == "plan" || command == "papel") {
        war_command(command, rest, out);  // stage 4 of C1 (ADR 0063 §16.2.4)
        return true;
    }
    if (command == "obras") {
        show_works(out);
        return true;
    }
    if (command == "obra") {
        if (rest.empty()) {
            show_works(out);
        } else {
            show_work(rest[0], out);
        }
        return true;
    }
    if (command == "sugerir-obra" || command == "prioridad" || command == "dirige" || command == "pausar" ||
        command == "seguir-obra" || command == "dejar") {
        build_order(command, rest, out);
        return true;
    }
    if (command == "mandar" || command == "imponer") {
        command_order(command, rest, out);
        return true;
    }
    if (command == "meta") {
        goal_command(rest, out);  // P1349
        return true;
    }
    if (command == "zona" || command == "zonas" || command == "encargo") {
        zone_command(command, rest, out);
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
    if (command == "guardar") {
        save_game(rest, out);
        return true;
    }
    if (command == "cargar") {
        load_game(rest, out);
        return true;
    }
    if (command == "fin" || command == "salir") return false;
    out << "No entiendo «" << words[0] << "». Escribe «ayuda».\n";
    return true;
}

void TextGame::finish(std::ostream& out) {
    // Leaving at night: the day she lived is over and counts (QA of M1). Half
    // a day does not: the game ends the night before, and it says so.
    const bool night_before = led_ != kNobody && slot_ < agenda_code::kSlots;
    if (led_ != kNobody && slot_ == agenda_code::kSlots) {
        close_day(out, true);
    } else if (led_ != kNobody && slot_ > 0) {
        out << "\nEl día a medias no cuenta: la partida acaba la noche anterior.\n";
    }
    char hex[17];
    std::snprintf(hex, sizeof hex, "%016llx", static_cast<unsigned long long>(world_.state_hash()));
    // Someone led and the day not lived: it ends the night before (QA 2 of Uxía, 5).
    out << "\nFin de la partida: " << (night_before ? "noche del " : "") << format_date_es(world_.date()) << "\n"
        << "Días jugados: " << day() << "\n"
        << "Órdenes dadas: " << recorded_.size() << "\n"
        << "Huella final: " << hex << "\n";
    if (!options_.record_path.empty() && write_record(out)) {
        out << "Las órdenes están en " << options_.record_path << ". Para repetir la partida:\n"
            << "  galsim_texto --seed " << options_.seed << " --start-year " << options_.start_year << " --alto "
            << options_.founding.mother_size << " --grupo " << options_.founding.group_size << " --historia "
            << options_.founding.history_years << (vida() ? " --modo vida" : "")
            << (neighbours_ == nullptr || !neighbours_->enabled() ? " --sin-vecinos" : "")
            << (food_ == nullptr || !food_->trade() ? " --sin-trueque" : "")
            << (food_ == nullptr || !food_->outside() ? " --sin-e4" : "")
            << (construction_ != nullptr && !construction_->sites() ? " --sin-colocar" : "") << " --repetir " << options_.record_path << " --dias " << day()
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
