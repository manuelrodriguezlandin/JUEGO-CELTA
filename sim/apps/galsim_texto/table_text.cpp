// The table of the barter in the text (E3c of the economy, ADR 0083; economia.md
// §17.6-§17.7, P1131-P1133). El común: «cambiar» (910, your errand: put two
// houses together). Una vida: «ofrecer» (912), «tantear» (915), «aceptar» and
// «rechazar» (913), «mesa», the trade of the week offered to her house (914,
// approach kTrade) and what is heard in `sabes`. The words of the people are
// those of Iria (§17.13); in their mouth never «precio», «vender», «comprar»,
// «mercado», «valor», «barato», «caro», «negocio», «ganancia» nor kilos (the
// measures of the guide §4.2); the organizer says kilos. The lines marked
// [→ IRIA] are of Antía and wait for her review (ADR 0083, E3c).

#include <algorithm>
#include <array>
#include <cstdint>
#include <optional>
#include <ostream>
#include <sstream>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "galsim/event_kinds.hpp"
#include "galsim/food.hpp"
#include "galsim/larder.hpp"
#include "galsim/life.hpp"
#include "galsim/orders.hpp"
#include "galsim/trade.hpp"
#include "text_game.hpp"

namespace galsim::text {

namespace {

constexpr const char* kCrop[trade_good::kMeat + 1] = {"escanda", "cebada", "mijo", "panizo", "habas", "carne"};
constexpr const char* kCropArticle[trade_good::kMeat + 1] = {"la escanda", "la cebada", "el mijo", "el panizo", "las habas", "la carne"};
constexpr const char* kCropCapital[trade_good::kMeat + 1] = {"Escanda", "Cebada", "Mijo", "Panizo", "Habas", "Carne"};
constexpr const char* kHeadOne[food_code::kSpecies] = {"una vaca", "una oveja", "una cabra", "un cerdo"};
constexpr const char* kHeadOneArticle[food_code::kSpecies] = {"la vaca", "la oveja", "la cabra", "el cerdo"};
constexpr const char* kHeadMany[food_code::kSpecies] = {"vacas", "ovejas", "cabras", "cerdos"};
constexpr const char* kHeadManyArticle[food_code::kSpecies] = {"las vacas", "las ovejas", "las cabras", "los cerdos"};
constexpr const char* kHeadCapital[food_code::kSpecies] = {"Vacas", "Ovejas", "Cabras", "Cerdos"};
constexpr const char* kNumber[] = {"", "", "dos", "tres", "cuatro", "cinco", "seis", "siete", "ocho", "nueve", "diez"};

// A food by its name with a capital («Cebada», «Habas»); grain and beans in proportion is «Grano»
// (Iria, 26-12: kGrain must not fall on «Carne»).
std::string crop_capital(std::uint8_t good) {
    if (good == trade_good::kGrain) return "Grano";
    return kCropCapital[std::min<std::uint8_t>(good, trade_good::kMeat)];
}

std::string lower(std::string_view text) {
    std::string out(text);
    for (char& c : out) c = static_cast<char>(c >= 'A' && c <= 'Z' ? c - 'A' + 'a' : c);
    return out;
}

// The thing typed: a grain, «habas», «carne» (only Una vida offers meat) or a species.
std::uint8_t good_named(std::string_view word) {
    const std::string w = lower(word);
    for (std::uint8_t g = 0; g <= trade_good::kMeat; ++g) {
        if (w == kCrop[g]) return g;
    }
    static constexpr const char* kOne[food_code::kSpecies] = {"vaca", "oveja", "cabra", "cerdo"};
    for (std::size_t k = 0; k < food_code::kSpecies; ++k) {
        if (w == kOne[k] || w == kHeadMany[k]) return trade_good::of_species(k);
    }
    return trade_good::kNone;
}

std::optional<std::int64_t> count_of(std::string_view word) {
    if (word.empty() || word.size() > 6) return std::nullopt;
    std::int64_t n = 0;
    for (const char c : word) {
        if (c < '0' || c > '9') return std::nullopt;
        n = n * 10 + (c - '0');
    }
    return n;
}

bool member(std::span<const PersonId> members, PersonId id) { return std::find(members.begin(), members.end(), id) != members.end(); }

constexpr const char* kGoods = "Las cosas: escanda, cebada, mijo, panizo, habas, vacas, ovejas, cabras o cerdos";

}  // namespace

std::string TextGame::people_amount(std::uint8_t good, std::int64_t qty, bool article) {
    if (trade_good::is_head(good)) {
        const std::size_t k = trade_good::species_of(good);
        if (qty <= 1) return article ? kHeadOneArticle[k] : kHeadOne[k];
        const std::string n = qty <= 10 ? std::string(kNumber[qty]) : std::to_string(qty);
        return article ? std::string(kHeadManyArticle[k]) : n + " " + kHeadMany[k];
    }
    if (good == trade_good::kGrain) return article ? "el grano" : measure_words(qty) + " de grano";
    if (good > trade_good::kMeat) return {};
    return article ? std::string(kCropArticle[good]) : measure_words(qty) + " de " + kCrop[good];
}

// A counter-offer of the same thing that rounds to the words of what she said (Iria, 26-12: «un
// cesto» against «un cesto» sounds absurd): «algo menos de un cesto» or «algo más de un cesto».
std::string TextGame::counter_amount(std::uint8_t good, std::int64_t qty, std::int64_t said_qty) {
    std::string words = people_amount(good, qty);
    if (trade_good::is_head(good) || said_qty <= 0 || qty == said_qty || words != people_amount(good, said_qty)) return words;
    const std::string measure = measure_words(qty);
    const std::string rest = words.substr(measure.size());
    if (measure.rfind("más de", 0) == 0) return words;  // above nine cargas there is nothing finer to say
    if (measure == "un poco") return (qty < said_qty ? "un poco menos" : "un poco más") + rest;  // Iria, 26-12 (not «casi nada»: in their mouth it scorns)
    return (qty < said_qty ? "algo menos de " : "algo más de ") + words;                    // Iria, 26-12
}

// Their words for a reply of the table (Iria, §17.13; the rest [→ IRIA]).
std::string TextGame::table_reply_words(const offer_value::Offer& o, const offer_value::Offer* said) const {
    const bool heads_asked = trade_good::is_head(o.gets);
    std::string words;
    if (o.cap && (o.reply == trade_reply::kNoSpare || o.reply == trade_reply::kHaveIt)) {
        words = "Ya os hemos dicho lo que tenemos.";  // P1685 (Iria, segunda tanda)
        if (o.enough) words += " Lo dejamos aquí.";
        return words;
    }
    switch (o.reply) {
        case trade_reply::kAccept:
        case trade_reply::kTaken: words = "Hecho. Mañana os llevamos " + people_amount(o.gets, o.gets_qty, true) + "."; break;
        case trade_reply::kCounter:
            if (o.cap) {
                // P1680 (Iria, segunda tanda): their most, never said as a price.
                if (o.extra != trade_good::kNone) {
                    const std::string second = trade_good::is_head(o.extra)
                                                   ? people_amount(o.extra, o.extra_qty)
                                                   : trade_amount(o.extra, o.extra_qty * (food_ != nullptr ? food_->good_kcal_per_kg(o.extra) : 3380), false);
                    words = people_amount(o.gets, o.gets_qty) + " y " + second + "; más no podemos.";
                    words[0] = static_cast<char>(words[0] >= 'a' && words[0] <= 'z' ? words[0] - 'a' + 'A' : words[0]);
                } else {
                    words = "Más de " + people_amount(o.gets, o.gets_qty) + " no podemos daros.";
                }
            } else if (o.extra != trade_good::kNone) {
                words = "Si añadís " + people_amount(o.extra, o.extra_qty) + ", sí.";
            } else {
                // M3 (Iria, 26-12): one template for the 912 and the 915, what she gives first.
                const bool theirs_moved = o.how == trade_how::kAsk || !heads_asked;
                const std::int64_t said_gets = said != nullptr && said->gets == o.gets && theirs_moved ? said->gets_qty : 0;
                const std::int64_t said_gives = said != nullptr && said->gives == o.gives && !theirs_moved ? said->gives_qty : 0;
                words = "Por " + counter_amount(o.gives, o.gives_qty, said_gives) + ", " + counter_amount(o.gets, o.gets_qty, said_gets) + "; más no.";
            }
            break;
        case trade_reply::kHaveIt:
            words = (trade_good::is_head(o.gives) ? std::string(kHeadCapital[trade_good::species_of(o.gives)]) : crop_capital(o.gives)) +
                    " tenemos.";
            break;
        case trade_reply::kNoSpare:
            words = heads_asked ? std::string(kHeadCapital[trade_good::species_of(o.gets)]) + " no nos sobran."  // [→ IRIA] the plural
                                : crop_capital(o.gets) +
                                      (o.gets == trade_good::kBean ? " no nos sobran." : " no nos sobra.");  // Iria: «Habas no nos sobran.»
            break;
        case trade_reply::kOffended:
            words = "¿Todo eso por " + people_amount(o.gives, o.gives_qty) + "? Eso no se le pide a un vecino.";
            break;
        case trade_reply::kEnough: words = "Lo dejamos aquí."; break;
        case trade_reply::kKin:
            words = heads_asked ? "Entre nosotros no se cambia." : "Entre nosotros no se cambia: si os hace falta, os lo dejamos.";
            break;
        case trade_reply::kDispute: words = "Con lo que hay entre nuestras casas, ahora no."; break;  // [→ IRIA]
        case trade_reply::kOverdue: words = "Primero hay que arreglar lo que quedó sin devolver."; break;  // Iria, 26-12
        case trade_reply::kNothing: words = "Por eso no os podemos dar nada."; break;               // [→ IRIA]
        case trade_reply::kLeft: words = "Como queráis."; break;                                    // [→ IRIA]
        default: break;
    }
    if (o.enough && o.reply != trade_reply::kEnough && !words.empty()) words += " Lo dejamos aquí.";
    return words;
}

// P1684, P1686 (Iria, segunda tanda): «les sobra cebada», «les sobran ovejas y cabras», «les falta
// grano», «les faltan ovejas»; the verb in plural with two things or a plural one.
std::string TextGame::heard_side(std::span<const LarderSystem::HeardThing> things, bool spare) {
    if (things.empty()) return {};
    bool plural = things.size() > 1;
    std::string list;
    for (std::size_t i = 0; i < things.size(); ++i) {
        const LarderSystem::HeardThing& t = things[i];
        std::string word;
        if (t.seed) {
            word = "simiente de " + std::string(kCrop[std::min<std::uint8_t>(t.good, trade_good::kBean)]);  // [→ IRIA]
        } else if (trade_good::is_head(t.good)) {
            word = kHeadMany[trade_good::species_of(t.good)];
            plural = true;
        } else if (t.good == trade_good::kGrain) {
            word = "grano";
        } else {
            word = kCrop[std::min<std::uint8_t>(t.good, trade_good::kBean)];
            plural = plural || t.good == trade_good::kBean;
        }
        list += (i == 0 ? "" : " y ") + word;
    }
    return std::string(spare ? (plural ? "les sobran " : "les sobra ") : (plural ? "les faltan " : "les falta ")) + list;
}

// The house at the head of the words: «Reburrus, el de Caturo» is four words, and
// whatever the mesa or «cambiar» propose, pasted as it is, must be read back.
const LarderHouse* TextGame::larder_house_words(std::span<const LarderHouse> houses, std::span<const std::string_view> words,
                                                std::size_t& used) const {
    used = 0;
    for (std::size_t n = words.size(); n >= 1; --n) {
        std::string typed;
        for (std::size_t i = 0; i < n; ++i) typed += (i == 0 ? "" : " ") + lower(words[i]);
        for (const LarderHouse& h : houses) {
            if (lower(larder_house_name(h)) == typed) {
                used = n;
                return &h;
            }
        }
    }
    if (words.empty()) return nullptr;
    for (const LarderHouse& h : houses) {
        for (const PersonId id : h.members) {
            if (std::to_string(id) == words[0]) {
                used = 1;
                return &h;
            }
        }
    }
    return nullptr;
}

// ---- El común: «cambiar» (910) ----

void TextGame::errand_trade_command(std::span<const std::string_view> words, std::ostream& out) {
    if (vida()) {
        out << "En «Una vida» no das encargos a las casas.\n";
        return;
    }
    if (larder_ == nullptr || food_ == nullptr || larder_->castro(castro_) == nullptr || !food_->trade()) {
        out << "Aún no se lleva la comida de las casas: avanza un día.\n";
        return;
    }
    const std::span<const LarderHouse> houses = larder_->houses(castro_);
    // Both houses may take several words («Reburrus, el de Caturo»).
    std::size_t used_a = 0;
    std::size_t used_b = 0;
    const LarderHouse* a = larder_house_words(houses, words, used_a);
    const LarderHouse* b = a != nullptr ? larder_house_words(houses, words.subspan(used_a), used_b) : nullptr;
    const std::span<const std::string_view> rest = a != nullptr && b != nullptr ? words.subspan(used_a + used_b) : words.subspan(0, 0);
    if ((a != nullptr && b != nullptr && (rest.size() != 4 || lower(rest[1]) != "por")) || words.size() < 6) {
        out << "Escribe «cambiar <casa que da> <casa con la que cambia> <cosa que da> por <cuánto> <cosa que recibe>»"
               " (los kilos o las cabezas que recibe la primera; lo que da lo ponen ellas).\n";
        return;
    }
    if (a == nullptr || b == nullptr) {
        out << "No encuentro esa casa: escribe el nombre de quien la encabeza, como en «despensa».\n";
        return;
    }
    if (a == b) {
        out << "Tienen que ser dos casas distintas.\n";
        return;
    }
    const std::uint8_t gives = good_named(rest[0]);
    const std::uint8_t gets = good_named(rest[3]);
    const std::optional<std::int64_t> qty = count_of(rest[2]);
    if (gives == trade_good::kNone || gets == trade_good::kNone || gives == trade_good::kMeat || gets == trade_good::kMeat) {
        out << kGoods << ".\n";
        return;
    }
    if (gives == gets) {
        out << "Lo que da y lo que recibe tienen que ser cosas distintas.\n";
        return;
    }
    if (!qty || *qty < 1) {
        out << "Cuánto recibe: los kilos de grano o las cabezas, desde 1.\n";
        return;
    }
    const std::string name_a = larder_house_name(*a);
    const std::string name_b = larder_house_name(*b);
    if (*qty > offer_value::kMaxQty) {
        out << "Es más de lo que tiene la casa de " << name_b << ".\n";  // C3 (QA mesa-fuera) [→ IRIA]
        return;
    }
    // The sure «no» as the core checks it (P686: FoodSystem::errand_trade_block, one definition).
    std::uint8_t block = food_->errand_trade_block(world_, a->house, b->house, gives, gets, *qty);
    // C1 (QA mesa-fuera, P686): a 910 of tomorrow for the same pair, in either order, is the week's one.
    for (const Order& o : world_.orders().all()) {
        if (o.status != OrderStatus::kPending || o.kind != order_kind::kAskTrade || o.day != world_.days_elapsed() + 1) continue;
        const auto other = static_cast<PersonId>(o.params[0]);
        if ((member(a->members, o.target) && member(b->members, other)) || (member(b->members, o.target) && member(a->members, other))) {
            block = trade_reason::kTradedWeek;
        }
    }
    // What A gets, as typed (the organizer's kilos, not rounded: the player said them).
    const std::string asked = trade_good::is_head(gets) ? people_amount(gets, *qty) : std::to_string(*qty) + " kg de " + kCrop[gets];
    switch (block) {
        case 0xFF: break;
        case trade_reason::kKin:
            out << "La casa de " << name_a << " y la de " << name_b << " son familia cercana: entre ellas no se cambia, se presta («prestar»).\n";
            return;
        case trade_reason::kDispute:
            out << "La casa de " << name_a << " y la de " << name_b << " tienen un pleito abierto: no tratarán.\n";  // [→ IRIA]
            return;
        case trade_reason::kOverdue:
            out << "Entre la casa de " << name_a << " y la de " << name_b << " hay una deuda vencida: no tratarán.\n";  // [→ IRIA]
            return;
        case trade_reason::kTradedWeek: out << "Esta semana ya les propusiste un trato a esas dos casas.\n"; return;  // [→ IRIA]
        default: {
            const FoodSystem::TableWorth wa = food_->table_worth(world_, a->house, gives, 1);
            if (!wa.spare) {
                out << "La casa de " << name_a << " no tiene "
                    << (trade_good::is_head(gives) ? std::string(kHeadMany[trade_good::species_of(gives)]) : std::string(kCrop[gives]))
                    << " de sobra para dar.\n";  // [→ IRIA]
            } else if (food_->table_worth(world_, b->house, gets, *qty).holds < *qty) {
                out << "Es más de lo que tiene la casa de " << name_b << ".\n";  // C3 (QA mesa-fuera) [→ IRIA]
            } else {
                out << "La casa de " << name_b << " no tiene de sobra " << asked << ".\n";  // [→ IRIA]
            }
            return;
        }
    }
    OrderRequest request;
    request.kind = order_kind::kAskTrade;
    request.target = a->house;
    request.params = {b->house, gives, gets, *qty};
    request.day = world_.days_elapsed() + 1;
    if (world_.submit_order(request) == kNoOrder) {
        out << "Mañana ya no cabe otro encargo.\n";
        return;
    }
    record_order(request);
    // [→ IRIA]
    out << "Mañana se lo propones a la casa de " << name_a << ": que cambie con la de " << name_b << " "
        << (trade_good::is_head(gives) ? std::string(kHeadMany[trade_good::species_of(gives)]) : std::string(kCrop[gives]))
        << " por " << asked << ". Lo que da lo ponen ellas; puede que no te escuche, y si a una le parece poco, se ofenderá contigo.\n";
    (void)write_record(out);
}

// ---- Una vida: the table (912, 913, 915) ----

void TextGame::table_command(std::string_view command, std::span<const std::string_view> words, std::ostream& out) {
    if (!vida()) {
        out << "La mesa solo está en «Una vida»; en El común, «cambiar».\n";
        return;
    }
    if (larder_ == nullptr || food_ == nullptr || larder_->castro(castro_) == nullptr || copy_ == nullptr || led_ == kNobody ||
        !food_->trade()) {
        out << "Aún no se lleva la comida de las casas: avanza un día.\n";
        return;
    }
    const bool offer = command == "ofrecer";
    const bool ask = command == "tantear";
    const bool answer = command == "aceptar" || command == "rechazar";
    const std::span<const LarderHouse> houses = larder_->houses(castro_);
    const LarderHouse* mine = nullptr;
    for (const LarderHouse& h : houses) {
        if (member(h.members, led_)) mine = &h;
    }
    // The house at the head of the words (it may take several, «Reburrus, el de Caturo»).
    std::size_t used = 0;
    const LarderHouse* named = larder_house_words(houses, words, used);
    const std::span<const std::string_view> rest = named != nullptr ? words.subspan(used) : words.subspan(std::min<std::size_t>(1, words.size()));
    const bool decides = mine != nullptr && food_->heads_house(world_, led_, mine->members);
    const PersonId head = house_head(led_);
    const FoodSystem* copy_food = copy_systems_.food;
    std::optional<offer_value::Offer> said;  // her offer (912), that a counter-offer answers
    if (answer) {
        // 913: the counter-offer of today (the only one, or that of the house named).
        if (!words.empty() && (named == nullptr || !rest.empty())) {
            out << "Escribe «" << command << "» (o «" << command << " <casa>» si hoy te han hecho más de una).\n";
            return;
        }
        if (!decides) {
            // M5 (Iria, 26-12): closing it is for the head; «ya se lo has dicho» if she had a round today.
            bool told = false;
            if (copy_ != nullptr) {
                for (const Event& e : copy_->events().between(copy_->days_elapsed(), copy_->days_elapsed())) {
                    if (e.kind != event_kind::kTradeOffer || e.object != led_) continue;
                    const std::uint8_t how = offer_value::unpack(e.value).how;
                    told = told || how == trade_how::kOffer || how == trade_how::kAsk;
                }
            }
            out << (told ? "Cerrar el trato le toca a " + said_name(head) + "; ya se lo has dicho.\n"
                         : "Cerrar un trato le toca a " + said_name(head) + ".\n");
            return;
        }
        const LarderHouse* theirs = nullptr;
        std::size_t live = 0;
        for (const LarderHouse& h : houses) {
            if (&h == mine || copy_food == nullptr || copy_food->table_counter(*copy_, h.house) == nullptr) continue;
            if (words.empty() || named == &h) {
                theirs = &h;
                ++live;
            }
        }
        if (theirs == nullptr) {
            out << "Hoy nadie te ha ofrecido otro trato.\n";
            return;
        }
        if (live > 1) {
            out << "Hoy te han hecho más de una: escribe «" << command << " <casa>».\n";
            return;
        }
        OrderRequest r;
        r.day = world_.days_elapsed() + 1;
        r.kind = order_kind::kLifeCounterAnswer;
        r.target = theirs->house;
        r.params = {command == "aceptar" ? 1 : 0, 0, 0, 0};
        // M1: if her last round today was with another house, say whose counter-offer it is.
        PersonId last_with = kNobody;
        for (const Event& e : copy_->events().between(copy_->days_elapsed(), copy_->days_elapsed())) {
            if (e.kind == event_kind::kTradeOffer && e.object == led_) last_with = static_cast<PersonId>(e.subject);
        }
        const bool other = last_with != kNobody && !member(theirs->members, last_with);
        if (!decide(r, out)) return;
        out << (other ? "Vuelves a lo que te ofrecía la casa de " + larder_house_name(*theirs) + ": «" : std::string("Le dices: «"))
            << (command == "aceptar" ? "Trato hecho." : "Así no.") << "»\n";  // «Vuelves a …»: Iria, tercera tanda; «Así no.» [→ IRIA]
    } else {
        if ((offer && (rest.size() != 5 || lower(rest[2]) != "por")) || (ask && (rest.size() != 4 || lower(rest[2]) != "por"))) {
            out << (offer ? "Escribe «ofrecer <casa> <cuánto> <cosa> por <cuánto> <cosa>» (kilos de grano o cabezas)."
                          : "Escribe «tantear <casa> <cuánto> <cosa> por <cosa>»: te dicen qué os darían.")
                << "\n";
            return;
        }
        const LarderHouse* theirs = named;
        if (theirs == nullptr || mine == nullptr) {
            out << "No encuentro esa casa: escribe el nombre de quien la encabeza, como en «despensa».\n";
            return;
        }
        if (theirs == mine) {
            out << "Es tu propia casa.\n";
            return;
        }
        const std::uint8_t g1 = good_named(rest[1]);
        const std::uint8_t g2 = good_named(rest[offer ? 4 : 3]);
        const std::optional<std::int64_t> q1 = count_of(rest[0]);
        const std::optional<std::int64_t> q2 = offer ? count_of(rest[3]) : std::optional<std::int64_t>(0);
        if (g1 == trade_good::kNone || g2 == trade_good::kNone) {
            out << kGoods << " (y la carne, si la das).\n";
            return;
        }
        if (g1 == g2) {
            out << "Lo que das y lo que pides tienen que ser cosas distintas.\n";
            return;
        }
        if (!q1 || *q1 < 1 || *q1 > offer_value::kMaxQty || !q2 || (offer && (*q2 < 1 || *q2 > offer_value::kMaxQty))) {
            out << "Cuánto: los kilos de grano o las cabezas, desde 1.\n";
            return;
        }
        // What the day lived so far says (the copy: today's rounds and trades are in it).
        const FoodSystem& now = copy_food != nullptr ? *copy_food : *food_;
        const World& w = copy_food != nullptr ? *copy_ : world_;
        const FoodSystem::TableWorth own = now.table_worth(w, led_, g1, *q1);
        if (own.holds < *q1) {
            out << "Tu casa no tiene tanto para dar.\n";  // [→ IRIA]
            return;
        }
        const FoodSystem::TablePatience patience = now.table_patience(w, led_, theirs->members);
        OrderRequest r;
        r.day = world_.days_elapsed() + 1;
        r.kind = offer ? order_kind::kLifeOffer : order_kind::kLifeAskOffer;
        r.target = theirs->house;
        r.params = {g1, *q1, g2, offer ? *q2 : 0};
        // Her words (people's measures: no kilos).
        const std::string mine_words = people_amount(g1, *q1);
        if (patience.left() > 0 || copy_food == nullptr) {
            // M5 (Iria, 26-12): if she does not head her house, the head carries it only if it suits it.
            std::ostringstream refused;
            if (!decide(r, decides ? out : refused)) {
                if (!decides && refused.str().find(order_reason_text(order_reason::kDeclined)) != std::string::npos) {
                    out << tidy_commas(said_name(head) + ":") << " «Eso a la casa no le conviene. Déjalo.»\n";
                } else {
                    out << refused.str();
                }
                return;
            }
        } else {
            out << "La casa de " << larder_house_name(*theirs) << " ya lo dejó aquí esta semana.\n";  // [→ IRIA]
            return;
        }
        if (!decides) out << "Se lo dices a " << said_name(head) << ", y " << said_name(head) << " lo lleva a la casa de " << larder_house_name(*theirs) << ".\n";  // M5, Iria
        if (offer) {
            said = offer_value::Offer{};
            said->gives = g1;
            said->gives_qty = *q1;
            said->gets = g2;
            said->gets_qty = *q2;
            if (decides) out << "Les dices: «Os damos " << mine_words << " por " << people_amount(g2, *q2) << ".»\n";  // [→ IRIA]
        } else if (decides) {
            out << "Les preguntas: «¿Qué nos daríais por " << mine_words << "?»\n";
        }
    }
    // What the other house answered, in the day rebuilt with the order (the last 102 of today).
    const Event* last = nullptr;
    for (const Event& e : copy_->events().between(copy_->days_elapsed(), copy_->days_elapsed())) {
        if (e.kind == event_kind::kTradeOffer && e.object == led_) {
            const offer_value::Offer o = offer_value::unpack(e.value);
            if (o.how == trade_how::kOffer || o.how == trade_how::kAsk || o.how == trade_how::kCounter) last = &e;
        }
    }
    if (last == nullptr) return;
    const offer_value::Offer o = offer_value::unpack(last->value);
    // M5: if she does not head her house, the head took or left their counter-offer: their words are the counter-offer's.
    offer_value::Offer shown = o;
    if (!decides && (o.how == trade_how::kOffer || o.how == trade_how::kAsk) && (o.reply == trade_reply::kTaken || o.reply == trade_reply::kLeft)) {
        shown.reply = trade_reply::kCounter;
    }
    const std::string words_back = table_reply_words(shown, o.how == trade_how::kOffer && said ? &*said : nullptr);
    if (!words_back.empty()) out << tidy_commas(said_name(static_cast<PersonId>(last->subject)) + ":") << " «" << words_back << "»\n";
    // P1645: the counter-offer is for today only (the table answers at once; tomorrow it is gone).
    if (o.reply == trade_reply::kCounter && !o.enough && decides) out << "  (aceptar o rechazar: vale solo para hoy)\n";  // Iria, 26-12
    if (o.reply == trade_reply::kCounter && o.enough && decides) out << "  (aceptar o rechazar: es lo último, y vale solo para hoy)\n";  // Iria, 26-12
    if (!decides && o.reply == trade_reply::kTaken) out << said_name(head) << " acepta.\n";        // [→ IRIA]
    if (!decides && o.reply == trade_reply::kLeft) out << said_name(head) << " no lo acepta.\n";    // [→ IRIA]
    if (o.reply == trade_reply::kKin && !trade_good::is_head(o.gets)) out << "  (para pedir: pedir <casa>)\n";
}

// «mesa <casa>»: what her house has (exact, in the organizer's kilos) and what each thing is worth
// to them, in a range (±35 %, mesa_horquilla: she does not see their house inside; §17.7).
void TextGame::show_table(std::span<const std::string_view> words, std::ostream& out) const {
    // M7 (QA mesa-fuera): one message each (Iria, tercera tanda).
    if (!vida()) {
        out << "La mesa solo está en «Una vida».\n";  // Iria, tercera tanda
        return;
    }
    if (led_ == kNobody || larder_ == nullptr || food_ == nullptr || larder_->castro(castro_) == nullptr || !food_->trade()) {
        out << "La mesa se abre mañana: hoy aún no se sabe lo que tiene cada casa.\n";
        return;
    }
    const std::span<const LarderHouse> houses = larder_->houses(castro_);
    if (words.empty()) {
        // The houses she may sit with (not hers; close kin lend, they do not trade).
        out << "Las casas del castro (escribe «mesa <casa>»):\n";
        const LarderHouse* own = nullptr;
        for (const LarderHouse& h : houses) own = member(h.members, led_) ? &h : own;
        for (const LarderHouse& h : houses) {
            if (&h == own) continue;
            const bool kin = own != nullptr && food_->house_bond(world_, own->members, h.members) == 1;
            out << "  " << larder_house_name(h) << (kin ? "  (familia: entre vosotros no se cambia, se presta)" : "") << "\n";
        }
        return;
    }
    std::size_t used = 0;
    const LarderHouse* theirs = larder_house_words(houses, words, used);
    if (theirs != nullptr && used != words.size()) {
        out << "Escribe «mesa <casa>».\n";
        return;
    }
    const LarderHouse* mine = nullptr;
    for (const LarderHouse& h : houses) {
        if (member(h.members, led_)) mine = &h;
    }
    if (theirs == nullptr || mine == nullptr || theirs == mine) {
        out << (theirs == mine && mine != nullptr ? "Es tu propia casa.\n" : "No encuentro esa casa: escribe el nombre de quien la encabeza.\n");
        return;
    }
    // The day lived so far (the copy: today's rounds and trades are in it).
    const FoodSystem& food = copy_systems_.food != nullptr && copy_ != nullptr ? *copy_systems_.food : *food_;
    const World& w = copy_systems_.food != nullptr && copy_ != nullptr ? *copy_ : world_;
    const FoodSystem::TablePatience patience = food.table_patience(w, led_, theirs->members);
    std::string title = larder_house_name(*theirs);
    for (char& c : title) c = static_cast<char>(c >= 'a' && c <= 'z' ? c - 'a' + 'A' : c);
    out << "LA MESA CON LA CASA DE " << title;
    out << (patience.left() <= 0 ? " · ya lo dejaron aquí esta semana\n" : patience.left() == 1 ? " · aguantan una vuelta más esta semana\n"
                                                                                                : " · aguantan " + std::to_string(patience.left()) +
                                                                                                      " vueltas esta semana\n");  // [→ IRIA]
    // P1684 (Iria, segunda tanda): what is heard of that house, as of the last day of barter.
    {
        const LarderSystem::Heard h = larder_->heard(world_, castro_, theirs->house);
        const std::string sobra = heard_side(h.spare, true);
        const std::string falta = heard_side(h.lack, false);
        if (h.day < 0) out << "De esa casa aún no se dice nada.\n";
        else if (sobra.empty() && falta.empty()) out << "De esa casa no se dice nada: ni que les sobre ni que les falte.\n";
        else if (falta.empty()) out << "Se dice que " << sobra << ".\n";
        else if (sobra.empty()) out << "Se dice que " << falta << ".\n";
        else out << "Se dice que " << sobra << ", y que " << falta << ".\n";
    }
    const Fixed band = larder_->data().params.table_range;
    const std::int64_t unit_kg = std::max<std::int32_t>(1, larder_->data().params.quote_kg);
    out << " Lo de tu casa                Para ellos (de cada uno o cada cesto)\n";
    bool any = false;
    for (std::uint8_t g = 0; g < trade_good::kGoods; ++g) {
        if (g > trade_good::kMeat && !trade_good::is_head(g)) continue;
        const FoodSystem::TableWorth own = food.table_worth(w, led_, g, trade_good::is_head(g) ? 1 : unit_kg);
        if (own.holds < (trade_good::is_head(g) ? 1 : unit_kg)) continue;
        const std::int64_t unit = trade_good::is_head(g) ? 1 : unit_kg;
        const FoodSystem::TableWorth them = food.table_worth(w, theirs->house, g, unit);
        std::string have = trade_good::is_head(g) ? people_amount(g, own.holds)
                                                  : trade_amount(g, own.holds * food.good_kcal_per_kg(g), false);
        std::string worth = "no se sabe";
        if (them.need_day > 0) {
            const std::int64_t days_x10 = them.get * 10 / them.need_day;
            const std::int64_t lo = (Fixed::from_int(static_cast<std::int32_t>(std::min<std::int64_t>(days_x10, 1 << 20))) *
                                     (Fixed::one() - band)).floor_int();
            const std::int64_t hi = (Fixed::from_int(static_cast<std::int32_t>(std::min<std::int64_t>(days_x10, 1 << 20))) *
                                     (Fixed::one() + band)).floor_int() + 9;
            const std::int64_t lo_d = lo / 10;
            const std::int64_t hi_d = std::max(lo_d, hi / 10);
            worth = hi_d < 1 ? "menos de un día de su comida"
                    : lo_d == hi_d ? "unos " + std::to_string(lo_d) + (lo_d == 1 ? " día de su comida" : " días de su comida")
                                   : "unos " + std::to_string(std::max<std::int64_t>(lo_d, 1)) + "–" + std::to_string(hi_d) + " días de su comida";
        }
        std::string row = " " + have;
        std::size_t chars = 0;
        for (const char c : row) chars += (static_cast<unsigned char>(c) & 0xC0U) != 0x80U ? 1 : 0;
        while (chars < 30) {
            row += ' ';
            ++chars;
        }
        out << row << worth << "\n";
        any = true;
    }
    if (!any) out << " (tu casa no tiene nada que dar)\n";
    if (any) out << " (Un cesto son unos 10 kg; una carga, unos 30.)\n";  // M6 (Iria, 26-12): the measures of measure_words
    out << "Lo que se suele dar en el castro: «trueque». Ofrecer: «ofrecer " << larder_house_name(*theirs)
        << " <cuánto> <cosa> por <cuánto> <cosa>»; sin ofender: «tantear».\n";
}

// ---- Una vida: the trade of the week offered to her house (914) ----

const LifeSystem::Approach* TextGame::trade_offered() const {
    const LifeSystem* life = copy_systems_.life;
    if (life == nullptr || copy_ == nullptr || life->today_day() != copy_->days_elapsed()) return nullptr;
    const LifeSystem::Approach* offered = nullptr;
    for (const LifeSystem::Approach& a : life->today()) {
        if (a.motive == approach_code::kTrade && a.slot <= slot_) offered = &a;
    }
    return offered;
}

std::string TextGame::trade_offer_words(const LifeSystem::Approach& a) const {
    const FoodSystem* food = copy_systems_.food;
    const FoodSystem::LifeOffer* offer = food != nullptr && copy_ != nullptr ? food->life_offer(copy_->days_elapsed()) : nullptr;
    const PersonId their_head = house_head(a.who);
    std::string text = "Se te acerca " + name_of(a.who) + (their_head != a.who ? ", de la casa de " + plain_name(their_head) : std::string());
    if (offer == nullptr) return text + ".";
    // What they ask of hers, said as the grain her house holds most of (kGrain: grain and beans).
    std::uint8_t wants = offer->wants;
    std::int64_t wants_kg = offer->wants_qty;
    if (!trade_good::is_head(wants)) {
        if (wants == trade_good::kGrain) {
            const LarderHouse* mine = nullptr;
            for (const LarderHouse& h : larder_->houses(castro_)) mine = member(h.members, led_) ? &h : mine;
            wants = trade_good::kSpelt;
            for (std::uint8_t c = 0; mine != nullptr && c <= trade_good::kBean; ++c) wants = mine->classes[c] > mine->classes[wants] ? c : wants;
        }
        wants_kg = offer->wants_qty / std::max<std::int64_t>(1, food->good_kcal_per_kg(wants));
    }
    const std::int64_t gives_n = trade_good::is_head(offer->gives) ? offer->gives_qty
                                                                    : offer->gives_qty / std::max<std::int64_t>(1, food->good_kcal_per_kg(offer->gives));
    const std::string asked = trade_good::is_head(wants) ? people_amount(wants, wants_kg)
                                                         : measure_words(wants_kg) + " de " + kCrop[std::min<std::uint8_t>(wants, trade_good::kMeat)];
    const std::string given = people_amount(offer->gives, gives_n);
    std::string lead;
    if (offer->lack == trade_lack::kHunger || offer->lack == trade_lack::kFood) {
        lead = "Nos falta grano hasta la siega.";
    } else if (offer->lack == trade_lack::kSeed) {
        lead = "Nos falta simiente de " + std::string(kCrop[std::min<std::uint8_t>(offer->wants, trade_good::kMeat)]) + ".";  // [→ IRIA]
    } else {
        lead = "Nos faltan " + std::string(trade_good::is_head(offer->wants) ? kHeadMany[trade_good::species_of(offer->wants)] : "animales") + ".";  // [→ IRIA]
    }
    text += ": «" + lead + " ¿Nos daríais " + asked + " por " + given + "?»";
    std::string answers;
    for (std::size_t k = 0; k < 2; ++k) answers += "  " + std::to_string(k + 1) + " " + trade_offer_answer(k);
    return text + "\n " + answers + "   (responder <1-2>)";
}

std::string TextGame::trade_offer_answer(std::size_t answer) const {
    const FoodSystem* food = copy_systems_.food;
    const FoodSystem::LifeOffer* offer = food != nullptr && copy_ != nullptr ? food->life_offer(copy_->days_elapsed()) : nullptr;
    if (offer == nullptr || answer > 1) return {};
    if (offer->decides) return answer == 0 ? "Trato hecho." : "Por eso, no.";
    return answer == 0 ? "Haz el trato con ellos." : "Mejor no.";
}

bool TextGame::trade_offer_answer_command(std::size_t answer, std::ostream& out) {
    const LifeSystem::Approach* offered = trade_offered();
    const FoodSystem::LifeOffer* offer = offered != nullptr ? copy_systems_.food->life_offer(copy_->days_elapsed()) : nullptr;
    if (offered == nullptr || offer == nullptr || answer > 1) {
        out << (answer > 1 && offered != nullptr ? "Responde 1 o 2.\n" : "Nadie te ha ofrecido un trato hoy.\n");
        return true;
    }
    const PersonId who = offered->who;
    const bool decides = offer->decides;
    const std::string said = trade_offer_answer(answer);
    OrderRequest r;
    r.day = world_.days_elapsed() + 1;
    r.kind = order_kind::kLifeTradeAnswer;
    r.target = who;
    r.params = {answer == 0 ? 1 : 0, 0, 0, 0};
    if (!decide(r, out)) return true;
    out << "Le dices" << (decides ? "" : " a " + said_name(house_head(led_))) << ": «" << said << "»\n";
    const FoodSystem::LifeOffer* now = copy_systems_.food->life_offer(copy_->days_elapsed());
    if (decides) {
        if (now != nullptr && now->done) out << tidy_commas(said_name(who) + ":") << " «Hecho. Mañana os traemos " << people_amount(now->gives, trade_good::is_head(now->gives) ? now->gives_qty : 0, true) << ".»\n";  // [→ IRIA] «traemos»
        return true;
    }
    // [→ IRIA] What the head of her house did (the day rebuilt with her word).
    const std::string head = said_name(house_head(led_));
    if (now != nullptr) out << (now->done ? head + " hace el trato con ellos." : head + " no hace el trato.") << "\n";
    return true;
}

// `sabes`: what is heard when her house lacks and she heads it (§17.7; the last of the week).
std::vector<std::string> TextGame::trade_heard_lines() const {
    std::vector<std::string> lines;
    const World& w = copy_ != nullptr ? *copy_ : world_;
    if (led_ == kNobody) return lines;
    const std::int64_t today = w.days_elapsed();
    const Event* last = nullptr;
    for (const Event& e : w.events().between(std::max<std::int64_t>(0, today - 6), today)) {
        if (e.kind == event_kind::kTradeOffer && e.object == led_ && offer_value::unpack(e.value).how == trade_how::kHeard) last = &e;
    }
    if (last == nullptr) return lines;
    const offer_value::Offer o = offer_value::unpack(last->value);
    const PersonId head = house_head(static_cast<PersonId>(last->subject));
    std::string spare;
    if (trade_good::is_head(o.gets)) {
        spare = std::string("les sobran ") + kHeadMany[trade_good::species_of(o.gets)];
    } else {
        spare = (o.gets == trade_good::kBean ? "les sobran " : "les sobra ") +
                std::string(o.gets == trade_good::kGrain ? "grano" : kCrop[std::min<std::uint8_t>(o.gets, trade_good::kMeat)]);  // Iria: apta
    }
    std::string line = "Dicen que a los de " + plain_name(head != kNobody ? head : static_cast<PersonId>(last->subject)) + " " + spare;
    if (o.gives != trade_good::kNone) {
        line += trade_good::is_head(o.gives) ? std::string(" y les faltan ") + kHeadMany[trade_good::species_of(o.gives)]  // [→ IRIA] the plural
                                             : std::string(o.gives == trade_good::kBean ? " y les faltan " : " y les falta ") +
                                                   kCrop[std::min<std::uint8_t>(o.gives, trade_good::kMeat)];
    }
    lines.push_back(line + ".");
    return lines;
}

}  // namespace galsim::text
