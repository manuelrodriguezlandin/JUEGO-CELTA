// Mediar y zanjar los pleitos de dentro en el texto (ADR 0104; dominar-el-castro.md §3.2-§3.8,
// P1835-P1845): the card of a dispute (Mediar · Zanjar · Dejarlo, with «lo más probable» from the
// same weights the core draws with), its two steps (the side, the arrangement), the commands
// `pleitos`, `pleito <n>`, `mediar <n> [ninguna|<casa>]`, `zanjar <n> [compensar|deslindar|perdon]`
// and `dejar-pleito <n>`, the lines of the event 56 in the report and the stop of «seguir hasta
// aviso». The words are in data/tarjetas.json (Antía; [→ IRIA]); figures and names, from the core.
// El común only (Una vida waits: decision 0103 of the director).

#include <algorithm>
#include <array>
#include <cstdint>
#include <initializer_list>
#include <ostream>
#include <sstream>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "galsim/agenda.hpp"
#include "galsim/assembly.hpp"
#include "galsim/calendar.hpp"
#include "galsim/conflicts.hpp"
#include "galsim/event_kinds.hpp"
#include "galsim/orders.hpp"
#include "galsim/prestige.hpp"
#include "galsim/zones.hpp"
#include "text_game.hpp"

namespace galsim::text {

namespace {

std::string fill(std::string text, std::initializer_list<std::pair<std::string_view, std::string>> holes) {
    for (const auto& [hole, value] : holes) {
        const std::string mark = "{" + std::string(hole) + "}";
        for (std::size_t at = text.find(mark); at != std::string::npos; at = text.find(mark, at + value.size())) {
            text.replace(at, mark.size(), value);
        }
    }
    return text;
}

std::string capital(std::string text) {
    if (!text.empty() && text[0] >= 'a' && text[0] <= 'z') text[0] = static_cast<char>(text[0] - 'a' + 'A');
    return text;
}

std::string of(const std::string& name) { return name.rfind("el ", 0) == 0 ? "del " + name.substr(3) : "de " + name; }

std::string folded_word(std::string_view w) {
    std::string out;
    for (std::size_t i = 0; i < w.size(); ++i) {
        const unsigned char ch = static_cast<unsigned char>(w[i]);
        if (ch == 0xC3 && i + 1 < w.size()) {  // á é í ó ú ñ, as the text folds names
            const unsigned char n = static_cast<unsigned char>(w[++i]);
            const char* map = nullptr;
            switch (n) {
                case 0xA1: case 0x81: map = "a"; break;
                case 0xA9: case 0x89: map = "e"; break;
                case 0xAD: case 0x8D: map = "i"; break;
                case 0xB3: case 0x93: map = "o"; break;
                case 0xBA: case 0x9A: case 0xBC: map = "u"; break;
                case 0xB1: case 0x91: map = "n"; break;
                default: break;
            }
            if (map != nullptr) out += map;
            continue;
        }
        out += static_cast<char>(ch >= 'A' && ch <= 'Z' ? ch - 'A' + 'a' : ch);
    }
    return out;
}

// «16 de abril» (as `robos`).
std::string day_month(std::int32_t start_year, std::int64_t day) {
    static constexpr std::array<const char*, 12> kMonths = {"enero", "febrero", "marzo", "abril", "mayo", "junio",
                                                            "julio", "agosto", "septiembre", "octubre", "noviembre", "diciembre"};
    const Date d = date_from_days(start_year, day);
    return std::to_string(day_of_month(d.day_of_year)) + " de " + kMonths[static_cast<std::size_t>(month_of(d.day_of_year))];
}

std::int64_t number_of(std::string_view w) {
    if (w.empty() || w.size() > 7) return -1;
    std::int64_t n = 0;
    for (const char ch : w) {
        if (ch < '0' || ch > '9') return -1;
        n = n * 10 + (ch - '0');
    }
    return n;
}

}  // namespace

// The disputes inside of the castro still open, by id (what `pleitos` lists and the cards read).
std::vector<const Conflict*> TextGame::open_pleas() const {
    std::vector<const Conflict*> out;
    if (conflicts_ == nullptr || !conflicts_->enabled() || vida()) return out;
    const std::span<const Person> all = world_.people().all();
    for (const Conflict& c : conflicts_->conflicts()) {
        if (!c.open() || !c.inside() || !c.ours_complain || c.house == kNobody || c.house > all.size()) continue;
        out.push_back(&c);
    }
    return out;
}

std::string TextGame::plea_title(const Conflict& c) const {
    using namespace conflict_code;
    switch (c.cause) {
        case kCauseStrayCattle: return card_phrase(card_phrase::kPleaTitleCattle);
        case kCauseBorders: {
            std::string sitio = "el sitio";
            if (zones_ != nullptr && c.site < zones_->data().sites.size()) sitio = zones_->data().sites[c.site].name;
            const std::string title = fill(card_phrase(card_phrase::kPleaTitleBorders), {{"sitio", of(sitio)}});
            return count_words(title) <= 5 ? title : fill(card_phrase(card_phrase::kPleaTitleBorders), {{"sitio", "del campo"}});
        }
        case kCauseWork:
            return card_phrase(c.site == conflict_value::kSiteDebt ? card_phrase::kPleaTitleDebt : card_phrase::kPleaTitleWork);
        case kCauseInsults:
            if (c.who == kNobody || c.whom == kNobody) return card_phrase(card_phrase::kPleaTitleWords);
        {
            // At most five words (TJ1b): a long feast name is «la fiesta».
            const std::string title = fill(card_phrase(card_phrase::kPleaTitleInsults), {{"fiesta", feast_name(c.site)}});
            return count_words(title) <= 5 ? title : fill(card_phrase(card_phrase::kPleaTitleInsults), {{"fiesta", "la fiesta"}});
        }
        case kCauseInheritance:
            return fill(card_phrase(card_phrase::kPleaTitleInheritance),
                        {{"de_difunto", c.who != kNobody ? "de " + plain_name(c.who) : std::string("del difunto")}});
        case kCauseTrespass: return card_phrase(card_phrase::kPleaTitleWood);
        default: return card_phrase(card_phrase::kPleaTitleOther);
    }
}

// What the house that complains asks: the compensation the core would move (P726).
std::string TextGame::plea_pay(const Conflict& c, bool settled) const {
    using namespace conflict_code;
    if (c.cause == kCauseWork && c.site == conflict_value::kSiteDebt) return "lo que le debe";
    // Zanjar pays the usual compensation also in a border (the boundary is its own arrangement, P1839).
    if (c.cause == kCauseBorders && !settled) return "que se marque otra vez la linde";
    const ConflictParams& p = conflicts_->data().params;
    const auto food = [&](std::int32_t days) {
        return std::string("comida para ") + (days == 1 ? std::string("un día") : std::to_string(days) + " días");
    };
    if (c.weight <= 1) return food(p.light_gift_days);
    // A sheep, else a goat, of the house pointed at (give_small_head); else food.
    if (food_ != nullptr) {
        const std::vector<PersonId> members = house_members(c.accused);
        for (const HouseFood& h : food_->houses(world_, castro_)) {
            if (members.empty() || std::find(h.members.begin(), h.members.end(), members.front()) == h.members.end()) continue;
            if (h.heads[food_code::kSheep].floor_int() >= 1) return "una oveja";
            if (h.heads[food_code::kGoat].floor_int() >= 1) return "una cabra";
        }
    }
    return food(p.compensation_2_days);
}

std::vector<PersonId> TextGame::house_members(PersonId member) const {
    std::vector<PersonId> out;
    if (agenda_ == nullptr || member == kNobody) return out;
    const PersonId h = agenda_->household_of(member);
    if (h == kNobody) return out;
    for (const PersonId id : world_.people().living()) {
        if (agenda_->household_of(id) == h) out.push_back(id);
    }
    return out;
}

// «lo más probable» (P569, P1836): the word and the outcome of the step drawn with `w`.
std::string TextGame::plea_likely(const Conflict& c, const std::array<Fixed, conflict_code::kOutcomes>& w) const {
    using namespace conflict_code;
    std::int64_t total = 0;
    for (const Fixed f : w) total += f.raw();
    std::array<std::uint8_t, 5> here{kOutcomes, kOutcomes, kOutcomes, kOutcomes, kOutcomes};
    if (c.moment == conflict_value::kM1) here = {kFadeAway, kAgreement, kOutcomes, kOutcomes, kOutcomes};
    if (c.moment == conflict_value::kM2) here = {kCompensation, kOath, kOutcomes, kOutcomes, kOutcomes};
    if (c.moment == conflict_value::kM3) here = {kShunning, kFight, kBreak, kLeaves, kFadeAway};
    std::uint8_t best = kOutcomes;  // kOutcomes: it goes on
    std::int64_t best_w = 0;
    std::int64_t drawn = 0;
    for (const std::uint8_t o : here) {
        if (o >= kOutcomes) continue;
        drawn += w[o].raw();
        if (w[o].raw() > best_w) {
            best = o;
            best_w = w[o].raw();
        }
    }
    if (total - drawn > best_w) {
        best = kOutcomes;
        best_w = total - drawn;
    }
    const std::string otra = head_name(house_head(c.accused));  // the card names the heads (TJ1)
    std::string what;
    switch (best) {
        case kFadeAway: what = card_phrase(card_phrase::kOutcomeFade); break;
        case kAgreement: what = card_phrase(card_phrase::kOutcomeAgree); break;
        case kCompensation:
            what = c.cause == kCauseBorders ? card_phrase(card_phrase::kOutcomeLine)
                                            : fill(card_phrase(card_phrase::kOutcomePay), {{"otra", otra}, {"pago", plea_pay(c)}});
            break;
        case kOath: what = fill(card_phrase(card_phrase::kOutcomeOath), {{"otra", otra}}); break;
        case kShunning: what = fill(card_phrase(card_phrase::kOutcomeShun), {{"otra", otra}}); break;
        case kFight: what = card_phrase(card_phrase::kOutcomeFight); break;
        case kBreak: what = card_phrase(card_phrase::kOutcomeBreak); break;
        case kLeaves: what = card_phrase(card_phrase::kOutcomeLeave); break;
        default:
            what = card_phrase(c.moment == conflict_value::kM1 ? card_phrase::kOutcomeOnM2 : card_phrase::kOutcomeOnM3);
            break;
    }
    // Words, never figures (P569): ≥ 75 % casi seguro, the greatest ≥ 45 % lo más probable, 25–45 % puede, < 25 % difícil.
    const std::int64_t pct = total > 0 ? best_w * 100 / total : 0;
    const std::uint16_t word = pct >= 75 ? card_phrase::kLikelySure : pct >= 45 ? card_phrase::kLikelyMost
                               : pct >= 25 ? card_phrase::kLikelyMay
                                           : card_phrase::kLikelyHard;
    std::string out = fill(card_phrase(card_phrase::kPleaLikely), {{"palabra", card_phrase(word)}, {"desenlace", what}});
    if (options_.details) out += " (" + std::to_string(pct) + " %)";
    return out;
}

// «¿Por qué?» (Escuchar, P1835): the two versions, who saw it, kinship, the disputes before between
// the two houses, and the weights with --pruebas.
std::string TextGame::plea_why(const Conflict& c) const {
    using namespace conflict_code;
    std::ostringstream out;
    Event opened{};
    opened.kind = event_kind::kConflictOpened;
    opened.day = c.opened;
    const std::string line = inside_conflict_line(opened, c, *conflicts_, world_);
    const std::string casa = conflict_house(c.house);
    const std::string otra = conflict_house(c.accused);
    out << "Pleito n.º " << c.id << " · " << plea_title(c) << "\n";
    if (!line.empty()) out << line << "\n";
    out << capital(casa) << " pide " << plea_pay(c) << "; " << otra << " dice que no fue para tanto.\n";
    out << (c.witnesses ? "Lo vieron otros: todos saben lo que pasó.\n" : "Nadie más lo vio: es su palabra contra la otra.\n");
    if (assembly_ != nullptr) {
        const PersonId a = house_head(c.house);
        const PersonId b = house_head(c.accused);
        const bool kin = a != kNobody && b != kNobody && assembly_->related_houses(world_, a, b);
        out << (kin ? "Las dos casas son parientes.\n" : "Las dos casas no son parientes.\n");
    }
    std::int32_t before = 0;
    for (const Conflict& o : conflicts_->conflicts()) {
        if (o.id == c.id || !o.inside() || o.open()) continue;
        if ((o.house == c.house && o.accused == c.accused) || (o.house == c.accused && o.accused == c.house)) ++before;
    }
    out << (before == 0 ? std::string("No han tenido pleitos antes.\n")
                        : "Antes han tenido " + std::to_string(before) + (before == 1 ? " pleito.\n" : " pleitos.\n"));
    const PersonId host = conflicts_->plea_host(world_, c);
    out << "Si medias, la reunión es esta tarde " << (host != kNobody ? "ante la puerta de " + unique_name(host) : std::string("en la croa"))
        << ".\n";
    out << "Si lo dejas: " << plea_likely(c, conflicts_->step_weights(world_, c)) << ".\n";
    if (c.moment != conflict_value::kM3) {
        out << "Si medias: " << plea_likely(c, conflicts_->mediated_weights(world_, c, plea_code::kSideNone)) << ".\n";
    }
    if (options_.details) {
        const std::array<Fixed, kOutcomes> w = conflicts_->step_weights(world_, c);
        out << "(pruebas) pesos:";
        for (std::uint8_t o = 0; o < kOutcomes; ++o) {
            if (w[o] > Fixed::zero()) out << " " << static_cast<int>(o) << "=" << w[o].to_double();
        }
        out << " · plazo día " << c.due << "\n";
    }
    return std::move(out).str();
}

// The day-of-moment of a dispute: it opened or passed of moment today (the card's day, P1836).
bool TextGame::plea_new_today(const Conflict& c) const {
    const std::int64_t today = world_.days_elapsed();
    for (const Event& e : world_.events().between(today, today)) {
        if (e.kind == event_kind::kConflictOpened && conflict_value::id_of(e.value) == c.id) return true;
        if (e.kind == event_kind::kConflictStep && e.subject == c.id) return true;
    }
    return false;
}

bool TextGame::plea_order_pending(std::uint32_t conflict) const {
    return command_pending(order_kind::kMediate, conflict) || command_pending(order_kind::kSettle, conflict);
}

bool TextGame::plea_stops(const Conflict& c) const { return c.weight >= 3 || c.moment == conflict_value::kM3; }

void TextGame::add_plea_cards(std::vector<Card>& out) const {
    if (conflicts_ == nullptr || prestige_ == nullptr || prestige_->castro(castro_) == nullptr) return;
    const std::int32_t pending = pending_command_spend();
    for (const Conflict* cp : open_pleas()) {
        const Conflict& c = *cp;
        const std::uint64_t key = card_key(card_source::kPlea, c.id);
        if (plea_order_pending(c.id) || conflicts_->plea_in(c.id, c.moment) != nullptr) continue;
        if (!plea_new_today(c) && card_opened(key) == nullptr) continue;
        if (card_done(key)) continue;
        const std::string casa = conflict_house(c.house);
        const std::string otra = conflict_house(c.accused);
        const bool stops = plea_stops(c);
        const std::uint64_t side_key = card_key(card_source::kPleaSide, c.id);
        const std::uint64_t settle_key = card_key(card_source::kPleaSettle, c.id);
        // The steps first, when open (P1816).
        if (card_opened(side_key) != nullptr && !card_done(side_key)) {
            Card s;
            s.key = side_key;
            s.source = card_source::kPleaSide;
            s.type = card_type::kChoose;
            s.stops = stops;
            s.subject = c.id;
            s.title = card_phrase(card_phrase::kPleaSideTitle);
            const PersonId host = conflicts_->plea_host(world_, c);
            s.situation = fill(card_phrase(card_phrase::kPleaSideSituation),
                               {{"casa", casa}, {"otra", otra},
                                {"donde", host != kNobody ? fill(card_phrase(card_phrase::kPleaAtDoor), {{"anfitrion", unique_name(host)}})
                                                          : card_phrase(card_phrase::kPleaAtCroa)}});
            const std::string n = std::to_string(c.id);
            CardOption none;
            none.verb = card_phrase(card_phrase::kPleaSideNone);
            none.then = plea_likely(c, conflicts_->mediated_weights(world_, c, plea_code::kSideNone));
            none.command = "mediar " + n + " ninguna";
            s.options.push_back(none);
            for (const std::uint8_t side : {plea_code::kSideComplainant, plea_code::kSideAccused}) {
                CardOption o;
                const PersonId to = side == plea_code::kSideComplainant ? c.house : c.accused;
                const std::string them = side == plea_code::kSideComplainant ? otra : casa;
                o.verb = fill(card_phrase(card_phrase::kPleaSideTo), {{"casa", head_name(house_head(to))}});
                o.then = fill(card_phrase(side == plea_code::kSideComplainant ? card_phrase::kPleaSideToComplainant
                                                                                : card_phrase::kPleaSideToAccused),
                              {{"otra", them}});
                if (side == plea_code::kSideAccused && c.witnesses) {
                    o.then += " · " + fill(card_phrase(card_phrase::kPleaSidePartial),
                                           {{"n", std::to_string(conflicts_->data().params.side_wrong_prestige)}});
                }
                o.command = "mediar " + n + " " + plain_name(house_head(to));
                if (conflicts_->plea_block(world_, c, plea_code::kMediate, side, pending, true) == plea_code::kRank) {
                    o.possible = false;
                    o.reason = card_reason::kNoRank;
                    o.why_not = card_phrase(card_phrase::kPleaSideNoRank);
                }
                s.options.push_back(o);
            }
            CardOption back;
            back.verb = card_phrase(card_phrase::kPleaBack);
            back.then = card_phrase(card_phrase::kPleaBackThen);
            back.is_default = true;
            s.options.push_back(back);
            s.if_not = card_phrase(card_phrase::kPleaBackThen) + ".";
            s.why = plea_why(c);
            out.push_back(std::move(s));
        }
        if (card_opened(settle_key) != nullptr && !card_done(settle_key)) {
            Card s;
            s.key = settle_key;
            s.source = card_source::kPleaSettle;
            s.type = card_type::kChoose;
            s.stops = stops;
            s.subject = c.id;
            s.title = card_phrase(card_phrase::kPleaArrangeTitle);
            s.situation = fill(card_phrase(card_phrase::kPleaArrangeSituation),
                               {{"casa", casa}, {"otra", otra}, {"n", std::to_string(conflicts_->settle_price(c))}});
            const std::string n = std::to_string(c.id);
            CardOption pay;
            pay.verb = card_phrase(card_phrase::kArrangeCompensate);
            pay.then = fill(card_phrase(card_phrase::kOutcomePay), {{"otra", otra}, {"pago", plea_pay(c, true)}}) + " a " + casa;
            pay.command = "zanjar " + n + " compensar";
            s.options.push_back(pay);
            if (c.cause == conflict_code::kCauseBorders) {
                CardOption line;
                line.verb = card_phrase(card_phrase::kArrangeBoundary);
                line.then = card_phrase(card_phrase::kArrangeBoundaryThen);
                line.command = "zanjar " + n + " deslindar";
                s.options.push_back(line);
            }
            if (c.weight <= 2) {
                CardOption pardon;
                pardon.verb = card_phrase(card_phrase::kArrangePardon);
                pardon.then = fill(card_phrase(card_phrase::kArrangePardonThen), {{"casa", casa}});
                pardon.command = "zanjar " + n + " perdon";
                s.options.push_back(pardon);
            }
            CardOption back;
            back.verb = card_phrase(card_phrase::kPleaBack);
            back.then = card_phrase(card_phrase::kPleaBackThen);
            back.is_default = true;
            s.options.push_back(back);
            s.if_not = card_phrase(card_phrase::kPleaBackThen) + ".";
            s.why = plea_why(c);
            out.push_back(std::move(s));
        }
        Card k;
        k.key = key;
        k.source = card_source::kPlea;
        k.type = card_type::kChoose;
        k.stops = stops;
        k.subject = c.id;
        k.title = plea_title(c);
        k.situation = fill(card_phrase(card_phrase::kPleaSituation),
                           {{"casa", head_name(house_head(c.house))}, {"de_otra", "de " + head_name(house_head(c.accused))}, {"pago", plea_pay(c)}});
        const std::uint16_t weight = c.weight <= 1 ? card_phrase::kPleaWeight1 : c.weight == 2 ? card_phrase::kPleaWeight2
                                     : c.weight == 3                         ? card_phrase::kPleaWeight3
                                                                             : card_phrase::kPleaWeight4;
        k.chips.push_back({card_icon::kPeople, card_phrase(weight)});
        k.chips.push_back({card_icon::kPeople, card_phrase(c.witnesses ? card_phrase::kPleaWitnesses : card_phrase::kPleaNoWitnesses)});
        const std::uint16_t moment = c.moment == conflict_value::kM1 ? card_phrase::kPleaM1
                                     : c.moment == conflict_value::kM2 ? card_phrase::kPleaM2
                                                                       : card_phrase::kPleaM3;
        k.chips.push_back({card_icon::kDays, card_phrase(moment)});
        const std::string likely = plea_likely(c, conflicts_->step_weights(world_, c));
        // 1) Mediar: its step (the side).
        CardOption mediate;
        mediate.verb = card_phrase(card_phrase::kPleaMediate);
        const std::uint8_t mb = conflicts_->plea_block(world_, c, plea_code::kMediate, plea_code::kSideNone, pending, true);
        if (mb == plea_code::kCan) {
            mediate.then = plea_likely(c, conflicts_->mediated_weights(world_, c, plea_code::kSideNone));
            mediate.opens = true;
            mediate.opens_key = side_key;
        } else {
            mediate.possible = false;
            mediate.reason = card_reason::kNotNow;
            mediate.why_not = mb == plea_code::kMourning
                                  ? fill(card_phrase(card_phrase::kPleaMourning), {{"casa", capital(casa)}})
                                  : mb == plea_code::kDone ? card_phrase(card_phrase::kPleaDoneMoment) : card_phrase(card_phrase::kPleaM3);
            mediate.then = mediate.why_not;
        }
        k.options.push_back(mediate);
        // 2) Zanjar: its step (the arrangement); in grey with its why from weight 2 (P1839, P1807).
        const std::uint8_t sb = conflicts_->plea_block(world_, c, plea_code::kSettle, plea_code::kArrangeCompensate, pending, true);
        if (sb == plea_code::kCan || c.weight >= 2) {
            CardOption settle;
            settle.verb = fill(card_phrase(card_phrase::kPleaSettle), {{"n", std::to_string(conflicts_->settle_price(c))}});
            // Each house's word, from its own tier of trust (P1839).
            std::string words;
            const ConflictParams& p = conflicts_->data().params;
            for (const PersonId h : {c.house, c.accused}) {
                const std::int32_t t = conflicts_->plea_trust_of(world_, h);
                const std::uint16_t w = t < 0 || t >= p.settle_trust_accept ? card_phrase::kSettleAccepts
                                        : t >= p.settle_trust_hard          ? card_phrase::kSettleMay
                                                                            : card_phrase::kSettleHard;
                words += (words.empty() ? "" : " · ") + fill(card_phrase(w), {{"casa", head_name(house_head(h))}});
            }
            settle.then = fill(card_phrase(card_phrase::kPleaSettleThen),
                               {{"arreglo", fill(card_phrase(card_phrase::kOutcomePay),
                                                 {{"otra", head_name(house_head(c.accused))},
                                                  {"pago", plea_pay(c, true)}})},
                                {"palabras", words}});
            if (sb == plea_code::kCan) {
                settle.opens = true;
                settle.opens_key = settle_key;
            } else {
                settle.possible = false;
                const CastroPrestige* command = prestige_->castro(castro_);
                if (sb == plea_code::kRank) {
                    settle.reason = card_reason::kNoRank;
                    const std::int32_t mean = command != nullptr ? command->mean_trust : 0;
                    settle.why_not = fill(card_phrase(card_phrase::kSettleNoRank),
                                          {{"n", std::to_string(prestige_->data().params.rank_followed)}, {"m", std::to_string(mean)}});
                } else if (sb == plea_code::kPrestige) {
                    settle.reason = card_reason::kNoPrestige;
                    settle.why_not = fill(card_phrase(card_phrase::kSettleNoPrestige),
                                          {{"n", std::to_string(std::max(0, prestige_->available(world_, castro_) - pending))}});
                } else if (sb == plea_code::kMourning) {
                    settle.reason = card_reason::kNotNow;
                    settle.why_not = fill(card_phrase(card_phrase::kPleaMourning), {{"casa", capital(casa)}});
                } else {
                    settle.reason = card_reason::kNotNow;
                    settle.why_not = card_phrase(card_phrase::kSettleDone);
                }
                settle.then = settle.why_not;  // in grey, only its why (TJ1)
            }
            k.options.push_back(settle);
        }
        // 3) Dejarlo: what they will do.
        CardOption leave;
        leave.verb = card_phrase(card_phrase::kPleaLeave);
        leave.then = likely;
        leave.is_default = true;
        k.options.push_back(leave);
        k.if_not = card_phrase(card_phrase::kPleaIfNot);  // the likely outcome is in «Dejarlo» (TJ1)
        k.why = plea_why(c);
        out.push_back(std::move(k));
    }
}

// «Lo que toca» (P1845): the open dispute that is due first, with its day.
std::string TextGame::plea_todo(std::uint64_t& key) const {
    key = 0;
    const Conflict* first = nullptr;
    for (const Conflict* c : open_pleas()) {
        if (first == nullptr || c->due < first->due) first = c;
    }
    if (first == nullptr) return {};
    key = card_key(card_source::kPlea, first->id);
    return fill(card_phrase(card_phrase::kTodoPlea), {{"casa", conflict_house(first->house)},
                                                       {"otra", conflict_house(first->accused)},
                                                       {"dia", day_month(world_.config().start_year, first->due)}});
}

// «seguir hasta aviso» stops on the day a grave dispute opens or passes of moment, or goes to M3 (P1850).
std::vector<TextGame::Warning> TextGame::plea_warnings() const {
    std::vector<Warning> found;
    if (prestige_ == nullptr || prestige_->castro(castro_) == nullptr) return found;
    for (const Conflict* c : open_pleas()) {
        if (!plea_stops(*c) || !plea_new_today(*c) || plea_order_pending(c->id)) continue;
        Warning w{TimeCut{}, false, "pleito entre " + conflict_house(c->house) + " y " + conflict_house(c->accused)};
        w.cause = kWarningPlea;
        w.cut.who = c->id;
        found.push_back(std::move(w));
    }
    return found;
}

// The event 56 (ADR 0104): what you did and how it went, the evening of the meeting (PZ5).
std::string TextGame::plea_event_line(const Event& e, const Conflict& c, const World& lived) const {
    using namespace plea_code;
    const std::string casa = conflict_house(c.house, &lived);
    const std::string otra = conflict_house(c.accused, &lived);
    const std::string lo = conflict_matter(c);
    const std::uint8_t what = what_of(e.value);
    const std::uint8_t how = how_of(e.value);
    const std::uint8_t result = result_of(e.value);
    const std::int32_t prestige = prestige_of(e.value);
    const auto points = [](std::int32_t n) {
        return " (" + std::string(n > 0 ? "+" : "") + std::to_string(n) + " de prestigio)";
    };
    const std::string where = e.object != 0 ? "ante la puerta de " + unique_name(static_cast<PersonId>(e.object)) : std::string("en la croa");
    // How it stands after (a moment more, or closed: the closing line says how).
    const Conflict* now = conflicts_->get(c.id);
    const auto next = [&]() -> std::string {
        if (now == nullptr || !now->open()) return {};
        return now->moment == conflict_value::kM2 ? " Lo llevarán ante los mayores." : " Si no se acata, puede acabar mal.";
    };
    if (what == kMediate) {
        std::string line = "Mediaste " + where + " entre " + casa + " y " + otra + " por " + lo;
        if (how == kSideComplainant) line += "; diste la razón a " + casa;
        if (how == kSideAccused) line += "; diste la razón a " + otra + (c.witnesses ? ", y lo vieron otros: te tienen por parcial" : "");
        line += result == kPeace ? ": quedaron en paz" + points(prestige) + "." : ": no hubo arreglo" + points(prestige) + ".";
        return line + next();
    }
    if (result == kSettled) {
        std::string arrangement;
        const bool debt = c.cause == conflict_code::kCauseWork && c.site == conflict_value::kSiteDebt;
        if (how == kArrangeBoundary) {
            arrangement = "se vuelve a marcar la linde";
        } else if (how == kArrangePardon) {
            arrangement = debt ? capital(casa) + " le perdona la deuda" : casa + " lo perdona sin pago";
        } else if (debt) {
            arrangement = otra + " paga lo que debe";
        } else {
            std::string pay;
            if (std::any_of(c.paid.begin(), c.paid.end(), [](std::int32_t n) { return n > 0; })) {
                pay = c.paid[food_code::kGoat] > 0 ? "una cabra" : "una oveja";
            } else {
                const ConflictParams& p = conflicts_->data().params;
                const std::int32_t days = c.weight <= 1 ? p.light_gift_days : p.compensation_2_days;
                pay = std::string("comida para ") + (days == 1 ? std::string("un día") : std::to_string(days) + " días");
            }
            arrangement = otra + " da " + pay + " a " + casa;
        }
        return "Zanjaste " + lo + " entre " + casa + " y " + otra + ": " + arrangement + points(prestige) + ".";
    }
    const std::string refuser = result == kRefusedA ? casa : otra;
    return capital(refuser) + " no aceptó tu arreglo de " + lo + points(prestige) + "." + next();
}

void TextGame::plea_command(std::string_view command, std::span<const std::string_view> rest, std::ostream& out) {
    if (vida()) {
        out << "En Una vida los pleitos de otras casas no los decides tú.\n";
        return;
    }
    if (conflicts_ == nullptr || !conflicts_->enabled() || prestige_ == nullptr || prestige_->castro(castro_) == nullptr) {
        out << "En esta partida no hay pleitos que decidir (hacen falta los vecinos y el mando).\n";
        return;
    }
    if (command == "pleito-forzado") {
        plea_test_hook(rest, out);
        return;
    }
    if (command == "pleitos") {
        const std::vector<const Conflict*> open = open_pleas();
        if (open.empty()) {
            out << "No hay pleitos abiertos entre las casas.\n";
            return;
        }
        out << "PLEITOS ABIERTOS\n";
        for (const Conflict* c : open) {
            const std::uint16_t moment = c->moment == conflict_value::kM1 ? card_phrase::kPleaM1
                                         : c->moment == conflict_value::kM2 ? card_phrase::kPleaM2
                                                                            : card_phrase::kPleaM3;
            out << "  " << c->id << ") " << plea_title(*c) << " · " << conflict_house(c->house) << " con " << conflict_house(c->accused) << " · "
                << card_phrase(moment) << ", hasta el " << day_month(world_.config().start_year, c->due) << "\n";
        }
        out << "«pleito <n.º>» abre su tarjeta; «mediar <n.º>», «zanjar <n.º>», «dejar-pleito <n.º>».\n";
        return;
    }
    const auto usage = [&]() {
        if (command == "mediar") out << "Uso: mediar <n.º> [ninguna|<nombre de quien encabeza una de las dos casas>]\n";
        if (command == "zanjar") out << "Uso: zanjar <n.º> [compensar|deslindar|perdon]\n";
        if (command == "pleito" || command == "dejar-pleito") out << "Uso: " << command << " <n.º> (los de «pleitos»)\n";
    };
    if (rest.empty()) {
        usage();
        return;
    }
    const std::int64_t n = number_of(rest[0]);
    const Conflict* c = nullptr;
    for (const Conflict* o : open_pleas()) {
        if (static_cast<std::int64_t>(o->id) == n) c = o;
    }
    if (c == nullptr) {
        out << "No hay ningún pleito abierto con ese número (los de «pleitos»).\n";
        return;
    }
    const std::uint64_t key = card_key(card_source::kPlea, c->id);
    if (command == "pleito") {
        cards_open_.push_back({key, 0});
        out << plea_why(*c);
        if (!options_.cards) return;
        for (const Card& k : cards()) {
            if (k.key != key) continue;
            show_one_card(k, nullptr, out);
            out << "«tarjeta " << key << " <n.º>» elige en ella.\n";
        }
        return;
    }
    if (command == "dejar-pleito") {
        if (rest.size() != 1) {
            usage();
            return;
        }
        cards_done_.push_back(key);
        out << "Lo dejas: " << conflict_house(c->house) << " y " << conflict_house(c->accused) << " lo arreglarán entre ellas.\n";
        return;
    }
    if (rest.size() > 2) {
        usage();
        return;
    }
    if (plea_order_pending(c->id)) {
        out << "Ya diste tu palabra en este pleito para mañana.\n";
        return;
    }
    OrderRequest request;
    request.day = world_.days_elapsed() + 1;
    request.target = c->id;
    std::uint8_t what = plea_code::kMediate;
    std::uint8_t how = plea_code::kSideNone;
    if (command == "mediar") {
        request.kind = order_kind::kMediate;
        if (rest.size() == 2 && folded_word(rest[1]) != "ninguna") {
            const std::string word = folded_word(rest[1]);
            const auto named = [&](PersonId house) {
                const PersonId head = house_head(house);
                return head != kNobody && (folded_word(plain_name(head)) == word || std::to_string(head) == word);
            };
            if (named(c->house)) {
                how = plea_code::kSideComplainant;
            } else if (named(c->accused)) {
                how = plea_code::kSideAccused;
            } else {
                out << "Solo puedes dar la razón a una de las dos casas: a " << head_name(house_head(c->house)) << " o a "
                    << head_name(house_head(c->accused)) << " (o «ninguna»).\n";
                return;
            }
        }
    } else {
        request.kind = order_kind::kSettle;
        what = plea_code::kSettle;
        how = plea_code::kArrangeCompensate;
        if (rest.size() == 2) {
            const std::string word = folded_word(rest[1]);
            if (word == "deslindar" || word == "deslinde") {
                how = plea_code::kArrangeBoundary;
            } else if (word == "perdon" || word == "perdonar") {
                how = plea_code::kArrangePardon;
            } else if (word != "compensar" && word != "compensacion") {
                usage();
                return;
            }
        }
    }
    request.params[0] = how;
    // Everything that can be known today is checked when the order is written (P686).
    const std::int32_t pending = pending_command_spend();
    switch (conflicts_->plea_block(world_, *c, what, how, pending, true)) {
        case plea_code::kCan: break;
        case plea_code::kMoment: out << "En este paso ya no se media: si no se acata, ya solo cabe zanjarlo.\n"; return;
        case plea_code::kDone:
            out << (what == plea_code::kMediate ? "Ya mediaste en este paso del pleito.\n" : "Ya lo intentaste zanjar una vez.\n");
            return;
        case plea_code::kRank:
            out << (what == plea_code::kMediate ? "Para dar la razón a una casa hace falta que te escuchen.\n"
                                                : "Para zanjar un pleito hace falta que te sigan.\n");
            return;
        case plea_code::kPrestige:
            out << "Te falta prestigio: zanjarlo cuesta " << conflicts_->settle_price(*c) << " y tienes "
                << std::max(0, prestige_->available(world_, castro_) - pending) << ".\n";
            return;
        case plea_code::kMourning: out << capital(conflict_house(c->house)) << " o " << conflict_house(c->accused) << " guarda duelo: mañana no; pasado, sí.\n"; return;
        case plea_code::kArrangement:
            out << (how == plea_code::kArrangeBoundary ? "Solo se deslinda en un pleito por una linde.\n"
                                                       : "El perdón sin pago solo vale en un pleito leve o medio.\n");
            return;
        default: out << "Ese pleito ya no se puede decidir.\n"; return;
    }
    if (world_.submit_order(request) == kNoOrder) {
        out << "La cola no admite esa orden.\n";
        return;
    }
    record_order(request);
    (void)write_record(out);
    const PersonId host = conflicts_->plea_host(world_, *c);
    const std::string where = host != kNobody ? "ante la puerta de " + unique_name(host) : std::string("en la croa");
    if (what == plea_code::kMediate) {
        out << "Mañana por la tarde mediarás " << where << " entre " << conflict_house(c->house) << " y " << conflict_house(c->accused) << ".\n";
    } else {
        out << "Mañana por la tarde, " << where << ", darás tu arreglo entre " << conflict_house(c->house) << " y "
            << conflict_house(c->accused) << " (cuesta " << conflicts_->settle_price(*c) << " de prestigio; la mitad si una no lo acepta).\n";
    }
}

// --pruebas: «pleito-forzado <persona> <persona> [peso N] [testigos] [linde] [rango …]» opens a dispute between
// their two houses today (ConflictSystem::open_test_house_conflict; it changes the world).
void TextGame::plea_test_hook(std::span<const std::string_view> words, std::ostream& out) {
    if (!options_.details) {
        out << "Orden desconocida.\n";
        return;
    }
    if (words.size() < 2) {
        out << "(pruebas) «pleito-forzado <persona> <persona> [peso N] [testigos] [linde] [rango oyen|escuchan|siguen|mandas]»: abre hoy un pleito entre sus casas (y fuerza el rango).\n";
        return;
    }
    const std::vector<PersonId> a = find_people(words[0]);
    const std::vector<PersonId> b = find_people(words[1]);
    if (a.size() != 1 || b.size() != 1 || agenda_ == nullptr || agenda_->household_of(a[0]) == agenda_->household_of(b[0])) {
        out << "(pruebas) Hacen falta dos personas de dos casas distintas del castro.\n";
        return;
    }
    std::uint8_t weight = 2;
    bool witnesses = false;
    std::uint8_t cause = conflict_code::kCauseStrayCattle;
    std::uint8_t rank = 0xFF;
    for (std::size_t i = 2; i < words.size(); ++i) {
        if (words[i] == "rango" && i + 1 < words.size()) {
            const std::string_view r = words[++i];
            rank = r == "oyen" ? prestige_code::kHeard : r == "escuchan" ? prestige_code::kListened
                   : r == "siguen" ? prestige_code::kFollowed : r == "mandas" ? prestige_code::kCommand : std::uint8_t{0xFE};
            if (rank == 0xFE) {
                out << "(pruebas) Rango: oyen, escuchan, siguen o mandas.\n";
                return;
            }
            continue;
        }
        if (words[i] == "peso" && i + 1 < words.size() && words[i + 1].size() == 1 && words[i + 1][0] >= '1' && words[i + 1][0] <= '4') {
            weight = static_cast<std::uint8_t>(words[++i][0] - '0');
        } else if (words[i] == "testigos") {
            witnesses = true;
        } else if (words[i] == "linde") {
            cause = conflict_code::kCauseBorders;
        } else {
            out << "(pruebas) No entiendo «" << words[i] << "».\n";
            return;
        }
    }
    const std::uint32_t id = conflicts_->open_test_house_conflict(world_, cause, agenda_->household_of(a[0]), agenda_->household_of(b[0]),
                                                                  weight, witnesses, cause == conflict_code::kCauseStrayCattle ? b[0] : kNobody,
                                                                  kNobody, cause == conflict_code::kCauseBorders ? std::uint8_t{0} : conflict_value::kNoSite);
    if (rank != 0xFF) {
        // Only the tests' hook: the prestige system is the world's own (not const there).
        (void)const_cast<PrestigeSystem*>(prestige_)->set_test_rank(castro_, rank, 60);
        out << "(pruebas) Rango forzado hasta el próximo cierre, con 60 de prestigio.\n";
    }
    if (id == 0) {
        out << "(pruebas) No se pudo abrir (ya hay demasiados pleitos abiertos, o uno igual).\n";
        return;
    }
    out << "(pruebas) Pleito n.º " << id << " abierto hoy entre " << conflict_house(agenda_->household_of(a[0])) << " y "
        << conflict_house(agenda_->household_of(b[0])) << ".\n";
}

}  // namespace galsim::text
