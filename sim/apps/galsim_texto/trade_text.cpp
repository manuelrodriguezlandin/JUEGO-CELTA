// The barter inside the castro in the text (E3b of the economy, ADR 0083;
// economia.md §17.6, P1129-P1130): the report lines of the events 100 and 101,
// the command `trueque` (what is usually given and what moves between houses)
// and the card's line of what a house gave this year. Words of the organizer
// (Iria, §17.13): «trueque», «trato», «lo que se suele dar» and rounded kilos;
// never «precio», «vender», «comprar», «valor» nor fixed rates of exchange.

#include <algorithm>
#include <array>
#include <cstdint>
#include <map>
#include <ostream>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "galsim/calendar.hpp"
#include "galsim/event_kinds.hpp"
#include "galsim/food.hpp"
#include "galsim/larder.hpp"
#include "galsim/trade.hpp"
#include "text_game.hpp"

namespace galsim::text {

namespace {

constexpr const char* kCropWord[trade_good::kBean + 1] = {"escanda", "cebada", "mijo", "panizo", "habas"};
constexpr const char* kHeadOne[food_code::kSpecies] = {"una vaca", "una oveja", "una cabra", "un cerdo"};
// P1543 (Iria, §17.15 6): the thing with its article, for «la escanda vale menos».
std::string thing_article(std::uint8_t good) {
    static constexpr const char* kFood[trade_good::kBean + 1] = {"la escanda", "la cebada", "el mijo", "el panizo", "las habas"};
    static constexpr const char* kHead[food_code::kSpecies] = {"la vaca", "la oveja", "la cabra", "el cerdo"};
    return trade_good::is_head(good) ? kHead[trade_good::species_of(good)] : good <= trade_good::kBean ? kFood[good] : "";
}
constexpr const char* kHeadMany[food_code::kSpecies] = {"vacas", "ovejas", "cabras", "cerdos"};
constexpr const char* kNumber[] = {"", "una", "dos", "tres", "cuatro", "cinco", "seis", "siete", "ocho", "nueve", "diez"};

// Width in characters (the accented letters take two bytes).
std::string pad_to(std::string text, std::size_t width) {
    std::size_t chars = 0;
    for (const char c : text) chars += (static_cast<unsigned char>(c) & 0xC0U) != 0x80U ? 1 : 0;
    while (chars < width) {
        text += ' ';
        ++chars;
    }
    return text;
}

std::string upper_es(std::string_view text) {
    std::string out;
    for (std::size_t i = 0; i < text.size(); ++i) {
        const char c = text[i];
        if (c >= 'a' && c <= 'z') {
            out += static_cast<char>(c - 'a' + 'A');
        } else if (static_cast<unsigned char>(c) == 0xC3 && i + 1 < text.size() &&
                   static_cast<unsigned char>(text[i + 1]) >= 0xA0 && static_cast<unsigned char>(text[i + 1]) <= 0xBF) {
            out += c;
            out += static_cast<char>(static_cast<unsigned char>(text[i + 1]) - 0x20);
            ++i;
        } else {
            out += c;
        }
    }
    return out;
}

// «2 ovejas», «una vaca».
std::string heads_words(std::size_t species, std::int64_t n) {
    if (species >= food_code::kSpecies) return {};
    if (n == 1) return kHeadOne[species];
    return std::to_string(n) + " " + kHeadMany[species];
}

}  // namespace

// «unos 30 kg de cebada», «algo de grano» (kilos rounded to one digit, as the
// debts; `grain`: the grain and beans a short house gets, in proportion).
std::string TextGame::trade_amount(std::uint8_t good, std::int64_t qty, bool grain) const {
    if (trade_good::is_head(good)) return heads_words(trade_good::species_of(good), qty);
    if (good > trade_good::kBean) return {};
    const std::int64_t kg = larder_ != nullptr ? larder_->kg_of_class(good, qty) : qty / 3380;
    const std::string what = grain ? std::string("grano") : std::string(kCropWord[good]);
    if (kg < 10) return "algo de " + what;
    return "unos " + std::to_string(larder_rules::round_digits(kg, 1)) + " kg de " + what;
}

// The report line of an event 100 or 101 (empty: no line). Event 101 only
// for a house with hunger, once every four weeks (a weekly line would be noise).
std::string TextGame::trade_event_line(const Event& e) const { return tidy_commas(trade_event_text(e)); }

std::string TextGame::trade_event_text(const Event& e) const {
    const std::span<const Person> all = world_.people().all();
    const auto ours = [&](std::uint32_t id) { return id >= 1 && id <= all.size() && all[id - 1].home == castro_; };
    if (e.kind == event_kind::kTrade) {
        if (!ours(e.subject) || !ours(e.object)) return {};
        const std::uint8_t lack = trade_value::lack_of(e.value);
        const std::uint8_t gave = trade_value::gave_good(e.value);
        const std::uint8_t got = trade_value::got_good(e.value);
        const bool food = lack == trade_lack::kHunger || lack == trade_lack::kFood;
        std::string got_words = trade_amount(got, trade_value::got_qty(e.value), food);
        // [→ IRIA] the seed: «a cambio de unos 20 kg de mijo para sembrar».
        if (lack == trade_lack::kSeed) got_words += " para sembrar";
        std::string gave_words = trade_amount(gave, trade_value::gave_qty(e.value), false);
        // E3c: a counter-offer taken with a second thing (hers, or theirs with the cap; the event 102 of that trade).
        if (trade_value::origin_of(e.value) == trade_origin::kOffer) {
            for (const Event& o : world_.events().between(e.day, e.day)) {
                if (o.kind != event_kind::kTradeOffer || &o <= &e) continue;
                const offer_value::Offer v = offer_value::unpack(o.value);
                if (offer_value::done(v.reply) && v.extra != trade_good::kNone && house_head(o.subject) == house_head(e.object)) {
                    // P1680: with their cap the second thing is theirs.
                    (v.cap ? got_words : gave_words) += " y " + (trade_good::is_head(v.extra) ? heads_words(trade_good::species_of(v.extra), v.extra_qty)
                                                                        : trade_amount(v.extra, v.extra_qty * (food_ != nullptr ? food_->good_kcal_per_kg(v.extra) : 3380), false));
                }
                break;
            }
        }
        return "la casa de " + head_name_mid(house_head(e.subject)) + " da " + gave_words + " a la de " + head_name_mid(house_head(e.object)) +
               " a cambio de " + got_words + ".";
    }
    if (e.kind != event_kind::kTradeRefused) return {};
    // E3c: your errand 910 that did not end in a trade (subject: the house that said no). [→ IRIA]
    if (trade_value::refused_origin(e.value) == trade_origin::kErrand) {
        if (!ours(e.subject) || !ours(e.object)) return {};
        const std::string a_name = head_name_mid(house_head(e.subject));
        const std::string b_name = head_name_mid(house_head(e.object));
        switch (trade_value::reason_of(e.value)) {
            case trade_reason::kNotHeard: return "la casa de " + a_name + " no te hizo caso: no habló con la de " + b_name + " de ningún trato.";
            case trade_reason::kOffended:
                return "a la casa de " + a_name + " le pareció poco lo que le daba la de " + b_name + ", y se ofendió contigo.";
            default: return "la casa de " + b_name + " y la de " + a_name + " hablaron de un trato y no se pusieron de acuerdo.";
        }
    }
    if (trade_value::refused_lack(e.value) != trade_lack::kHunger || !ours(e.object)) return {};
    // Once every four weeks for the same house.
    for (const Event& o : world_.events().between(std::max<std::int64_t>(0, e.day - 27), e.day)) {
        if (&o == &e) break;
        if (o.kind == event_kind::kTradeRefused && o.object == e.object && trade_value::refused_lack(o.value) == trade_lack::kHunger) return {};
    }
    const std::string casa = "la casa de " + head_name_mid(house_head(e.object));
    const std::uint8_t offered = trade_value::offered_of(e.value);
    if (trade_value::reason_of(e.value) == trade_reason::kNoSpare || offered == trade_good::kNone) {
        return casa + " buscó quien le diera grano, y nadie tenía de sobra.";  // [→ IRIA]
    }
    const std::string with = trade_good::is_head(offered) ? std::string("su ganado")
                                                          : "su " + std::string(kCropWord[std::min<std::uint8_t>(offered, trade_good::kBean)]);
    return casa + " buscó quien le diera grano a cambio de " + with + ", y nadie quiso.";
}

// (day, line) of the report for the events 100 and 101 of days [from, to]:
// three or more trades of heads for grain the same day in one line («Tres
// casas cambian ganado por grano.»). No line cuts the time.
std::vector<TextGame::TradeNews> TextGame::trade_report_lines(std::int64_t from, std::int64_t to) const {
    std::vector<TradeNews> out;
    if (from > to) return out;
    std::int64_t day = -1;
    std::vector<TradeNews> trades;
    std::vector<TradeNews> refusals;
    bool all_heads_for_grain = true;
    const auto flush = [&]() {
        const auto n = static_cast<std::int32_t>(trades.size());
        if (n >= 3 && all_heads_for_grain) {
            std::string words = n <= 10 ? std::string(kNumber[n]) : std::to_string(n);
            words[0] = static_cast<char>(words[0] - 'a' + 'A');
            // N2 (QA mesa-fuera; Iria, tercera tanda): which, up to three by name; more, three and «y N más».
            std::vector<PersonId> heads;
            for (const TradeNews& l : trades) {
                const PersonId h = house_head(l.house);
                if (std::find(heads.begin(), heads.end(), h) == heads.end()) heads.push_back(h);
            }
            std::string names;
            const std::size_t named = std::min<std::size_t>(heads.size(), 3);
            for (std::size_t k = 0; k < named; ++k) {
                names += (k == 0 ? "" : k + 1 == named && heads.size() <= 3 ? " y " : ", ") + name_of(heads[k]);  // F3: the number if repeated
            }
            if (heads.size() > 3) names += " y " + std::to_string(heads.size() - 3) + " más";
            out.push_back(TradeNews{day, words + " casas cambian ganado por grano: las de " + names + ".", kNobody, 4});  // P1643; Iria
        } else {
            for (TradeNews& l : trades) out.push_back(std::move(l));
        }
        for (TradeNews& l : refusals) out.push_back(std::move(l));
        trades.clear();
        refusals.clear();
        all_heads_for_grain = true;
    };
    for (const Event& e : world_.events().between(std::max<std::int64_t>(0, from), to)) {
        if (e.kind != event_kind::kTrade && e.kind != event_kind::kTradeRefused) continue;
        std::string line = trade_event_line(e);
        if (line.empty()) continue;
        if (e.day != day) {
            if (day >= 0) flush();
            day = e.day;
        }
        // Your errand 910 (P1297): the «no» asks you to decide (block 2, never joined with the
        // searches for grain); the trade it made is what changes (block 3, never in «Tres casas…»).
        if (e.kind == event_kind::kTradeRefused && trade_value::refused_origin(e.value) == trade_origin::kErrand) {
            refusals.push_back(TradeNews{e.day, std::move(line), static_cast<PersonId>(e.subject), 2, 0, true});
            continue;
        }
        if (e.kind == event_kind::kTrade && trade_value::origin_of(e.value) == trade_origin::kErrand) {
            refusals.push_back(TradeNews{e.day, std::move(line), static_cast<PersonId>(e.subject), 3, 0, true});
            continue;
        }
        if (e.kind == event_kind::kTrade) {
            trades.push_back(TradeNews{e.day, std::move(line), static_cast<PersonId>(e.subject), 4});  // P1643
            all_heads_for_grain = all_heads_for_grain && trade_good::is_head(trade_value::gave_good(e.value)) &&
                                  trade_good::is_food(trade_value::got_good(e.value)) &&
                                  trade_value::lack_of(e.value) != trade_lack::kSeed;
        } else {
            const bool none_spare =
                trade_value::reason_of(e.value) == trade_reason::kNoSpare || trade_value::offered_of(e.value) == trade_good::kNone;
            refusals.push_back(TradeNews{e.day, std::move(line), static_cast<PersonId>(e.object), 2, none_spare ? 1U : 2U});
        }
    }
    if (day >= 0) flush();
    return out;
}

// The card (§17.6): «Este año ha dado 3 ovejas por grano (en primavera) y unos
// 40 kg de cebada por mijo para sembrar.» With the trust's rounding (§15.4):
// below 30, «algo» and «algunas cabezas».
std::vector<std::string> TextGame::trade_card_lines(std::span<const PersonId> members, std::int32_t trust) const {
    std::vector<std::string> out;
    if (larder_ == nullptr) return out;
    const std::int32_t start_year = world_.config().start_year;
    const std::int64_t today = world_.days_elapsed();
    const Date date = date_from_days(start_year, today);
    const std::int64_t year_start = today - (date.day_of_year - 1);
    const auto in_house = [&](std::uint32_t head) {
        if (head == 0) return false;
        const PersonId h = house_head(head);
        return std::any_of(members.begin(), members.end(), [&](PersonId m) { return m == head || house_head(m) == h; });
    };
    // (what it gave, what it got) -> the quantities and the seasons (bit per season).
    struct Item {
        std::uint8_t gave = 0;
        bool gave_grain = false;  // the grain and beans in proportion (food for heads)
        std::uint8_t got = 0;
        bool got_grain = false;
        bool seed = false;        // it asked the seed of what it got
        std::int64_t gave_qty = 0;
        std::int64_t got_qty = 0;
        std::uint8_t seasons = 0;
    };
    std::vector<Item> items;
    for (const Event& e : world_.events().between(std::max<std::int64_t>(0, year_start), today)) {
        if (e.kind != event_kind::kTrade) continue;
        const bool asker = in_house(e.subject);
        const bool giver = !asker && in_house(e.object);
        if (!asker && !giver) continue;
        const std::uint8_t lack = trade_value::lack_of(e.value);
        const bool food = lack == trade_lack::kHunger || lack == trade_lack::kFood;
        Item it;
        it.gave = asker ? trade_value::gave_good(e.value) : trade_value::got_good(e.value);
        it.got = asker ? trade_value::got_good(e.value) : trade_value::gave_good(e.value);
        it.gave_qty = asker ? trade_value::gave_qty(e.value) : trade_value::got_qty(e.value);
        it.got_qty = asker ? trade_value::got_qty(e.value) : trade_value::gave_qty(e.value);
        it.gave_grain = food && !asker;
        it.got_grain = food && asker;
        it.seed = lack == trade_lack::kSeed && asker;  // «por mijo para sembrar»
        it.seasons = static_cast<std::uint8_t>(1U << static_cast<unsigned>(season_of(date_from_days(start_year, e.day).day_of_year)));
        auto same = std::find_if(items.begin(), items.end(), [&](const Item& i) {
            return i.gave == it.gave && i.got == it.got && i.gave_grain == it.gave_grain && i.got_grain == it.got_grain && i.seed == it.seed;
        });
        if (same == items.end()) {
            items.push_back(it);
        } else {
            same->gave_qty += it.gave_qty;
            same->got_qty += it.got_qty;
            same->seasons = static_cast<std::uint8_t>(same->seasons | it.seasons);
        }
    }
    if (items.empty()) return out;
    std::string line = "Este año ha dado ";
    for (std::size_t i = 0; i < items.size(); ++i) {
        const Item& it = items[i];
        if (i > 0) line += i + 1 == items.size() ? " y " : ", ";
        const auto words = [&](std::uint8_t good, std::int64_t qty, bool grain) {
            if (trust < 30) return trade_good::is_head(good) ? std::string("algunas cabezas") : std::string("algo de grano");
            return trade_amount(good, qty, grain);
        };
        std::string what_for;
        if (trade_good::is_head(it.got)) what_for = words(it.got, it.got_qty, false);
        else if (it.got_grain) what_for = "grano";
        else what_for = std::string(kCropWord[std::min<std::uint8_t>(it.got, trade_good::kBean)]) + (it.seed ? " para sembrar" : "");
        line += words(it.gave, it.gave_qty, it.gave_grain) + " por " + what_for;
        // One season only: say which.
        for (std::uint8_t sn = 0; sn < 4; ++sn) {
            if (it.seasons == (1U << sn)) line += std::string(" (en ") + season_name_es(static_cast<Season>(sn)) + ")";
        }
    }
    out.push_back(line + ".");
    return out;
}

// `trueque` (§17.6, P1130): what is usually given in the castro and what moved
// between the houses in the last 28 days (trades, the hungry house nobody
// helped, loans and what was paid back). With --pruebas, the medians and,
// on a trade day, each trade's aprecio, bounds, midpoint and demands.
void TextGame::show_trade(std::ostream& out) const {
    if (larder_ == nullptr || food_ == nullptr || larder_->castro(castro_) == nullptr) {
        out << "Aún no se lleva la comida de las casas: avanza un día.\n";
        return;
    }
    const LarderTradeTable* table = larder_->trade_table(castro_);
    const Date date = world_.date();
    out << "LO QUE SE SUELE DAR EN " << upper_es(settlement_name(castro_)) << " · " << season_name_es(season_of(date.day_of_year))
        << ", día " << day() << "\n";
    if (table == nullptr) {
        out << " Aún no se sabe: las casas no han tratado todavía (o no hay trueque en esta partida).\n";
    } else {
        out << " " << pad_to("Por", 18) << pad_to("Se suele dar", 46) << "Va (desde la semana pasada)\n";  // P1683
        const auto unit_words = [&](std::uint8_t g) {
            if (trade_good::is_head(g)) return std::string(kHeadOne[trade_good::species_of(g)]);
            return std::to_string(larder_->data().params.quote_kg) + " kg de " + kCropWord[g];
        };
        // Units x1000 of `other` for one unit of `good`: «unos 20 kg de cebada», «5 ovejas».
        // Iria (E3b): not a list of prices. Grain for grain between 0,8 and 1,25
        // of the same kilos, «más o menos lo mismo de escanda»; otherwise one
        // digit below 100 kg and tens above («unos 61 kg» is «unos 60 kg»).
        // P1683: the figure is larder_rules::said_rate (the arrow never contradicts it).
        const auto rate_words = [&](std::uint8_t good, std::uint8_t other, std::int64_t rate) -> std::string {
            const std::int64_t said = larder_rules::said_rate(trade_good::is_food(good), trade_good::is_head(other), rate, larder_->data().params.quote_kg);
            if (trade_good::is_head(other)) {
                if (said < 0) return {};  // never «una oveja» for half of one
                return heads_words(trade_good::species_of(other), said);
            }
            if (trade_good::is_food(good) && rate >= 800 && rate <= 1250) {
                return "más o menos lo mismo de " + std::string(kCropWord[other]);  // [→ IRIA]: her words
            }
            if (said < 1) return "casi nada de " + std::string(kCropWord[other]);
            return "unos " + std::to_string(said) + " kg de " + kCropWord[other];
        };
        // P1543 (calidad-0082 §17.9): one row per pair of things (the inverse is not shown), headed by
        // the one that moved (an arrow) and, both or neither, by the castro's grain; the arrow names it.
        const auto row_of = [&](std::uint8_t a, std::uint8_t b) {
            const LarderQuote& qa = table->quotes[a];
            const LarderQuote& qb = table->quotes[b];
            const bool a_moved = qa.known && qa.arrow_known && qa.arrow != 0;
            const bool b_moved = qb.known && qb.arrow_known && qb.arrow != 0;
            if (a_moved != b_moved) return a_moved ? a : b;
            return b == table->ref ? b : a;
        };
        std::vector<std::pair<std::uint8_t, std::uint8_t>> shown;
        const auto pair_done = [&](std::uint8_t a, std::uint8_t b) {
            return std::any_of(shown.begin(), shown.end(), [&](const auto& p) { return (p.first == a && p.second == b) || (p.first == b && p.second == a); });
        };
        for (const std::uint8_t g : {trade_good::kCattle, trade_good::kSheep, trade_good::kGoat, trade_good::kPig, trade_good::kSpelt,
                                     trade_good::kBarley, trade_good::kMillet, trade_good::kFoxtail, trade_good::kBean}) {
            const LarderQuote& q = table->quotes[g];
            if (q.holders == 0) continue;
            if (q.known && trade_good::is_food(q.ref) && q.ref != g) {
                const LarderQuote& back = table->quotes[q.ref];
                const bool mutual = back.holders > 0 && back.known && back.ref == g;
                if (pair_done(g, q.ref)) continue;
                if (mutual && row_of(g, q.ref) != g) continue;  // the other row heads this pair
                shown.emplace_back(g, q.ref);
            }
            out << " " << pad_to(unit_words(g), 18);
            if (!q.known) {
                out << "no se sabe (pocas casas tienen)\n";
                continue;
            }
            std::string said = rate_words(g, q.ref, q.rate);
            if (q.also != trade_good::kNone) {
                const std::string also = rate_words(g, q.also, q.also_rate);
                if (!also.empty()) said += " · o " + also;
            }
            out << pad_to(said, 46);
            if (!q.arrow_known) out << "—";
            else if (q.arrow == 0) out << "igual";
            else out << thing_article(g) << " vale" << (g == trade_good::kBean ? "n" : "") << (q.arrow > 0 ? " más" : " menos");  // Iria, §17.15 6
            // The reason of the arrow (Iria, §17.13: «igual»).
            if (q.arrow != 0) {
                switch (q.why) {
                    case larder_code::kWhyHarvest: out << "  (llega la siega)"; break;
                    case larder_code::kWhyGrainScarce: out << "  (el grano escasea antes de la siega)"; break;
                    case larder_code::kWhyShort: {
                        const std::string n = q.demand <= 10 ? std::string(kNumber[q.demand]) : std::to_string(q.demand);
                        // [→ IRIA] «a dos casas les faltan ovejas», «a una casa le falta cebada».
                        const bool heads = trade_good::is_head(g);
                        // The seed of that crop, if that is what most of them lack.
                        const std::string thing = heads                          ? std::string(kHeadMany[trade_good::species_of(g)])
                                                  : 2 * q.seed_demand >= q.demand ? std::string("simiente de ") + kCropWord[g]
                                                                                  : std::string(kCropWord[g]);
                        if (q.demand == 1) out << "  (a una casa le falta" << (heads ? "n " : " ") << thing << ")";
                        else out << "  (a " << n << " casas les falta" << (heads ? "n " : " ") << thing << ")";
                        break;
                    }
                    default: break;
                }
            }
            out << "\n";
            if (options_.details) {
                out << "   (--pruebas) " << q.holders << " casas lo tienen; oferta " << q.offer << " (mediana " << q.offer_median
                    << "), demanda " << q.demand << " (mediana " << q.demand_median << "); " << q.rate << " milésimas de "
                    << kCropWord[q.ref] << " (" << q.rate_kcal << " kcal); día " << table->day << "\n";
            }
        }
    }
    // What moved between the houses (§17.6: events 100, 101 with hunger, 90 and 92).
    out << "LO QUE SE MUEVE (los últimos 28 días)\n";
    const std::int64_t today = world_.days_elapsed();
    std::int32_t shown = 0;
    for (const TradeNews& n : trade_report_lines(std::max<std::int64_t>(0, today - 27), today)) {
        std::string l = n.text;
        if (!l.empty() && l[0] >= 'a' && l[0] <= 'z') l[0] = static_cast<char>(l[0] - 'a' + 'A');
        out << " · " << l << "\n";
        ++shown;
    }
    for (const Event& e : world_.events().between(std::max<std::int64_t>(0, today - 27), today)) {
        if (e.kind != event_kind::kLoan && e.kind != event_kind::kRepaid) continue;
        const std::string line = debt_event_line(e);
        if (line.empty()) continue;
        out << " · " << line << "\n";
        ++shown;
    }
    if (shown == 0) out << " Nada: ninguna casa ha cambiado ni prestado nada a otra.\n";
    if (options_.details) {
        for (const FoodSystem::TradeDone& t : food_->trades(today)) {
            out << " (--pruebas) trato de hoy: " << plain_name(t.asker_head) << " pide (falta " << int{t.lack} << ", exigencia "
                << t.asker_demand.to_double() << "), " << plain_name(t.giver_head) << " da (exigencia " << t.giver_demand.to_double()
                << "); Xmín " << t.lo << ", Xmáx " << t.hi << ", punto medio " << t.mid << "; aprecio de quien pide: recibe "
                << t.asker_got_value << ", da " << t.asker_lost_value << "; de quien da: recibe " << t.giver_got_value << ", da "
                << t.giver_lost_value << "\n";
        }
    }
    // P1686 (Iria, segunda tanda): what is heard of each house, the reading of `mesa` (LarderSystem::heard);
    // the houses with nothing said go in one line at the foot (P1743, Roi; Iria, cuarta tanda): «De la casa
    // de {A} no se dice nada.» with one, «De {A, B y C} no se dice nada.» with up to kNamedSilent, «De las
    // demás casas no se dice nada.» with more, and «De ninguna casa se dice nada.» if nothing is said of any
    // (Iria; provisional). Before the first day of barter, no block.
    constexpr std::size_t kNamedSilent = 3;
    std::vector<std::string> heard;
    std::vector<std::string> silent;
    bool any_day = false;
    for (const LarderHouse& h : larder_->houses(castro_)) {
        const LarderSystem::Heard said = larder_->heard(world_, castro_, h.house);
        any_day = any_day || said.day >= 0;
        const std::string sobra = heard_side(said.spare, true);
        const std::string falta = heard_side(said.lack, false);
        if (sobra.empty() && falta.empty()) {
            silent.push_back(larder_house_name(h));
            continue;
        }
        heard.push_back(" " + larder_house_name(h) + ": " + sobra + (sobra.empty() || falta.empty() ? "" : "; ") + falta + ".");
    }
    if (!any_day) return;
    out << "LO QUE SE DICE DE CADA CASA\n";
    for (const std::string& l : heard) out << l << "\n";
    // N1: the incised names last, the incise closed with a comma.
    std::string names = silent.size() == 1 ? silent.front() : house_list(silent, true);
    if (std::any_of(silent.begin(), silent.end(), [](const std::string& n) { return n.find(", ") != std::string::npos; })) names += ",";
    if (heard.empty()) out << " De ninguna casa se dice nada.\n";
    else if (silent.size() == 1) out << " De la casa de " << names << " no se dice nada.\n";
    else if (silent.size() > kNamedSilent) out << " De las demás casas no se dice nada.\n";
    else if (!silent.empty()) out << " De " << names << " no se dice nada.\n";
}

}  // namespace galsim::text
