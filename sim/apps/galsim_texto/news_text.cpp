// The news of the report in four blocks (calidad-0082.md §4, P1297-P1298): the
// grave first and never joined nor cut, then what asks you to decide, what
// changes and the usual; in blocks 3 and 4 a kind with 3 or more lines in a
// report goes in one line. Each line keeps who it is about (a person or a
// house), so the interface can take the camera there (galsim_line, c_game.h).
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <map>
#include <string>
#include <utility>
#include <vector>

#include "galsim/calendar.hpp"
#include "galsim/conflicts.hpp"
#include "galsim/construction.hpp"
#include "galsim/event_kinds.hpp"
#include "galsim/food.hpp"
#include "galsim/mountain.hpp"
#include "galsim/needs.hpp"
#include "galsim/neighbours.hpp"
#include "galsim/prestige.hpp"
#include "galsim/trade.hpp"
#include "galsim/zones.hpp"
#include "text_game.hpp"

namespace galsim::text {

PersonId TextGame::news_house_of(PersonId person) const {
    if (person == kNobody || person > world_.people().size() || agenda_ == nullptr) return kNobody;
    if (world_.people().all()[person - 1].home != castro_) return kNobody;
    return agenda_->household_of(person);
}

// Decision 0102: what the Crónica reads of the event that wrote a line. «Lo que pediste tú» is what
// came of an order of yours: the orders' own lines, the zones and errands, a house's answer to your
// work or errand, the goal you chose, a loan, a burn, a trade, a chase or a raid you ordered, the
// stance you gave and what the castro gave out by your proposal. «Vecinos»: the lines of the
// neighbours (thefts, weddings, the shared mountain, what goes out, the people from outside) and the
// births, deaths, unions and moves of other castros.
void TextGame::news_origin(const Event& e, NewsInfo& info) const {
    info.kind = e.kind;
    const std::span<const Person> all = world_.people().all();
    const auto away = [&](std::uint64_t id) { return id >= 1 && id <= all.size() && all[id - 1].home != castro_; };
    switch (e.kind) {
        case event_kind::kOrderApplied:
        case event_kind::kOrderRejected:
        case event_kind::kOrderCancelled:
        case event_kind::kZoneMarked:
        case event_kind::kZoneOffered:
        case event_kind::kZoneChanged:
        case event_kind::kErrandAnswer:
        case event_kind::kErrandBack:
        case event_kind::kWorkDeclined:
        case event_kind::kCommandFailed:
        case event_kind::kGiveOutShare:
        case event_kind::kGiveOutShort:
        case event_kind::kDelivery: info.yours = true; break;
        case event_kind::kGoal: info.yours = goal_value::outcome_of(e.value) == goal_code::kChosen; break;
        case event_kind::kLoan: {
            const std::uint8_t cause = loan_value::field(e.value, 2);
            info.yours = cause == loan_value::kOrdered || cause == loan_value::kReserve || cause == loan_value::kOrderedSeed;
            break;
        }
        case event_kind::kLoanRefused: {
            const std::uint8_t reason = loan_value::field(e.value, 0);
            info.yours = reason == loan_value::kErrandNo || reason == loan_value::kWontForgive || reason == loan_value::kNothingAbove;
            break;
        }
        case event_kind::kDebtForgiven: {
            info.yours = loan_value::field(e.value, 0) == loan_value::kAskedForgive;
            break;
        }
        case event_kind::kBurn: {
            const std::uint8_t origin = mountain_value::origin_of(e.value);
            info.yours = origin == mountain_code::kOriginOrder || origin == mountain_code::kOriginAsked;
            break;
        }
        case event_kind::kTrade: info.yours = trade_value::origin_of(e.value) != trade_origin::kRule; break;
        case event_kind::kTradeRefused: info.yours = trade_value::refused_origin(e.value) != trade_origin::kRule; break;
        case event_kind::kChase: info.yours = chase_code::chase_ordered_of(e.value); break;
        case event_kind::kRaidAnswer:
        case event_kind::kRaid: info.yours = theft_code::raid_ordered_of(e.value); break;
        case event_kind::kStanceChange: info.yours = ((e.value >> 8) & 0xFF) == stance_reason::kOrder; break;
        default: break;
    }
    switch (e.kind) {
        case event_kind::kNeighbourMarriage:
        case event_kind::kNeighbourMediation:
        case event_kind::kCattleTheft:
        case event_kind::kChase:
        case event_kind::kClash:
        case event_kind::kStanceChange:
        case event_kind::kAskToGo:
        case event_kind::kNeighbourBurn:
        case event_kind::kGiveOutShare:
        case event_kind::kGiveOutShort:
        case event_kind::kDelivery:
        case event_kind::kNeighbourGives: info.outside = true; break;
        case event_kind::kBirth:
        case event_kind::kDeath:
        case event_kind::kUnion:
        case event_kind::kMove: info.outside = away(e.subject); break;
        default:
            info.outside = (e.kind >= event_kind::kThievesChoice && e.kind <= event_kind::kLastInvestigationEvent) ||
                           (e.kind >= event_kind::kArrival && e.kind <= event_kind::kLastArrivalEvent);
            break;
    }
    // The site, for «Ir allí» (as galsim_world_site_label, + 1).
    const auto zone_site = [&](std::uint64_t zone) -> std::uint8_t {
        const Zone* z = zones_ != nullptr ? zones_->zone(static_cast<ZoneId>(zone)) : nullptr;
        return z != nullptr ? static_cast<std::uint8_t>(z->site + 1) : std::uint8_t{0};
    };
    switch (e.kind) {
        case event_kind::kZoneMarked: info.site = static_cast<std::uint8_t>(((e.value >> 8) & 0xFF) + 1); break;
        case event_kind::kZoneOffered:
        case event_kind::kZoneChanged: info.site = zone_site(e.subject); break;
        case event_kind::kBurn:
        case event_kind::kMountainStage:
        case event_kind::kCleared:
        case event_kind::kFireEscape:
        case event_kind::kSoilLoss: {
            const std::uint8_t node = mountain_value::kind_of(e.value);
            if (node == mountain_code::kPatch || node == mountain_code::kField || node == mountain_code::kPath || node == mountain_code::kWood) {
                info.site = static_cast<std::uint8_t>(mountain_value::site_of(e.value) + 1);
            }
            break;
        }
        default: break;
    }
}

std::uint32_t TextGame::news_case(const NewsLine& n) noexcept { return (n.story & kInsideStory) != 0 ? 0U : n.story; }

bool TextGame::news_important(const NewsLine& n) noexcept {
    return n.block == 1 || n.group == news_group::kScarceShort || n.group == news_group::kRation;
}

namespace {

// «14 de abril» of «14 de abril de 300 a. C.».
std::string without_year(const std::string& date) {
    const std::size_t first = date.find(" de ");
    const std::size_t second = first == std::string::npos ? std::string::npos : date.find(" de ", first + 1);
    return second == std::string::npos ? date : date.substr(0, second);
}

}  // namespace

std::string TextGame::news_when(std::int64_t first, std::int64_t last) const {
    const std::int32_t start = world_.config().start_year;
    const Date a = date_from_days(start, first);
    const Date b = date_from_days(start, last);
    const bool this_year = b.year == date_from_days(start, world_.days_elapsed()).year;
    const std::string to = this_year ? without_year(format_date_es(b)) : format_date_es(b);
    if (first == last) return to;
    if (a.year != b.year) return format_date_es(a) + " – " + to;
    if (month_of(a.day_of_year) == month_of(b.day_of_year)) return std::to_string(day_of_month(a.day_of_year)) + "–" + to;
    return without_year(format_date_es(a)) + " – " + to;
}

std::string TextGame::news_words(const NewsLine& n) const {
    const std::int32_t start = world_.config().start_year;
    std::string line = n.text.substr(0, n.text.find('\n'));
    for (const std::int64_t day : {n.day, n.first_day, n.last_day}) {
        const std::string when = format_date_es(date_from_days(start, day)) + ": ";
        if (line.compare(0, when.size(), when) == 0) return line.substr(when.size());
    }
    // A joined line: «del 3 al 20 de marzo de … a. C.: ».
    if (line.compare(0, 4, "del ") == 0) {
        const std::string year = format_date_es(date_from_days(start, n.last_day));
        const std::string tail = year.substr(without_year(year).size()) + ": ";  // « de 300 a. C.: »
        const std::size_t at = line.find(tail);
        if (at != std::string::npos) return line.substr(at + tail.size());
    }
    return line;
}

std::string TextGame::news_story_title(const NewsLine& n) const {
    if (n.story == 0 || (n.story & kInsideStory) != 0) return {};
    std::string heading = story_heading(n.story, n.child);
    if (!heading.empty() && heading.back() == ':') heading.pop_back();
    return heading;
}

std::string TextGame::news_story_state(const NewsLine& n) const {
    if (n.story == 0 || (n.story & kInsideStory) != 0 || conflicts_ == nullptr) return {};
    const TheftCase* k = conflicts_->theft_case(n.story);
    return k != nullptr ? case_state_words(*k) : std::string();
}

NewsInfo TextGame::house_news(PersonId member, std::uint8_t block, std::uint8_t group) const {
    NewsInfo li{block, group};
    if (member == kNobody || member > world_.people().size()) return li;
    const PersonId house = agenda_ != nullptr ? agenda_->household_of(member) : kNobody;
    li.who = house != kNobody ? house : member;
    li.house = house != kNobody;
    return li;
}

NewsInfo TextGame::news_info(const Event& e) const {
    const std::span<const Person> all = world_.people().all();
    const auto valid = [&](std::uint64_t id) { return id >= 1 && id <= all.size(); };
    const auto person = [&](std::uint64_t id, std::uint8_t block, std::uint8_t group = news_group::kNone) {
        return NewsInfo{block, group, valid(id) ? static_cast<PersonId>(id) : kNobody};
    };
    const auto house = [&](std::uint64_t id, std::uint8_t block, std::uint8_t group = news_group::kNone) {
        return valid(id) ? house_news(static_cast<PersonId>(id), block, group) : NewsInfo{block, group};
    };
    const auto work_house = [&](std::uint64_t work, std::uint8_t block) {
        const ConstructionSystem::Work* w = construction_ != nullptr ? construction_->find(static_cast<std::uint32_t>(work)) : nullptr;
        return w != nullptr ? house(w->owner, block) : NewsInfo{block};
    };
    switch (e.kind) {
        case event_kind::kBirth: return person(e.subject, 3, news_group::kBirth);
        case event_kind::kDeath:
            // The deaths of the castro are kept (block 1); of other castros, what changes.
            return valid(e.subject) && all[e.subject - 1].home == castro_ ? person(e.subject, 1) : person(e.subject, 3, news_group::kDeathAway);
        case event_kind::kUnion: return person(e.subject, 3, news_group::kUnion);
        case event_kind::kMourning: return house(e.object, 1);  // P1549: with the death, never joined
        // ADR 0091 (P1569): who asks to stay is a decision with its order beside it (block 2,
        // never cutting the time); the orphan, the departures and the changes of house, the castro's news.
        case event_kind::kArrival: return house(e.object, 2);
        case event_kind::kOrphanArrives:
        case event_kind::kArrivalProvision:  // P1658
        case event_kind::kArrivalDecided: return house(e.object, 3);
        case event_kind::kArrivalLeft: return person(e.subject, 3);
        // CF18-b (ADR 0094): one of ours marries out (block 3, as the births); between two neighbours, block 4.
        // P1798: the first of block 3 and never joined.
        case event_kind::kNeighbourMarriage: return e.subject == 0 ? NewsInfo{4} : person(e.subject, 3, news_group::kWedding);
        case event_kind::kMove: return person(e.subject, 3, news_group::kMove);
        case event_kind::kWeather: return NewsInfo{4};
        case event_kind::kFoodShortage: return house(e.subject, 4, news_group::kRation);
        case event_kind::kSeedEaten: return house(e.subject, 3, news_group::kSeedEaten);
        case event_kind::kSownLess: return house(e.subject, 3, news_group::kSownLess);
        case event_kind::kLoanRefused:  // P1643: «pidió grano a sus parientes y nadie le dio» joins
            return e.subject == 0 ? house(e.object, 2, news_group::kKinRefused) : house(e.object, 2);
        case event_kind::kDebtOverdue: return house(e.object, 2);
        case event_kind::kLoan: return house(e.object, 3, news_group::kLoan);
        case event_kind::kRepaid:
        case event_kind::kDebtForgiven: return house(e.object, 3);
        case event_kind::kFoodHelp: return house(e.object, 3, news_group::kFoodHelp);
        case event_kind::kWorkOpened: return house(e.object, 3, news_group::kWorkOpened);
        case event_kind::kHousing: {
            const std::uint8_t group = e.value == build_code::kOldCastro    ? news_group::kHousingOld
                                       : e.value == build_code::kInShelter ? news_group::kHousingShelter
                                       : e.value == build_code::kWithKin   ? news_group::kHousingKin
                                                                           : news_group::kHousingOwn;
            return house(e.subject, 4, group);
        }
        case event_kind::kWorkDamage:
        case event_kind::kWorkCondition:
        case event_kind::kWorkClosed: return work_house(e.subject, 3);
        case event_kind::kChestIllness: return person(e.subject, 1);
        case event_kind::kExhaustion: return person(e.subject, 4, news_group::kExhausted);
        case event_kind::kWorkHandedOver: return house(e.object, 3);
        case event_kind::kWorkDeclined: return house(e.object, 2);
        case event_kind::kCommandFailed:
        case event_kind::kRivalVoice: return NewsInfo{2};
        case event_kind::kConcord: return NewsInfo{2, news_group::kConcord};  // P1350: when it gets worse, block 2 (P1643: the last)
        // P1643: the calendar is the usual (block 4); the acorns «como otros años» too, a good or bad year changes.
        case event_kind::kHarvest:
        case event_kind::kFeast: return NewsInfo{4};
        case event_kind::kAcornYear: return NewsInfo{e.value >= 70 && e.value < 130 ? std::uint8_t{4} : std::uint8_t{3}};
        case event_kind::kFireEscape: return NewsInfo{1};
        case event_kind::kMountainStage:
        case event_kind::kCleared: return NewsInfo{4};
        case event_kind::kErrandAnswer: return NewsInfo{2};
        case event_kind::kConflictOpened:
        case event_kind::kSetAside:
        case event_kind::kLeaveWarning:
            // What asks you to decide is of the castro's houses; between others, what changes.
            if (valid(e.subject) && all[e.subject - 1].home == castro_) return house(e.subject, 2);
            if (valid(e.object) && all[e.object - 1].home == castro_) return house(e.object, 2);
            return house(e.subject, 3);
        case event_kind::kConflictClosed:
        case event_kind::kNeighbourMediation: return house(e.subject, 3);
        case event_kind::kIntervention: {  // ADR 0104: about the house that complains
            const Conflict* c = conflicts_ != nullptr ? conflicts_->get(e.subject) : nullptr;
            return c != nullptr ? house(c->house, 2) : NewsInfo{2};
        }
        // Decision 0102: a theft from a house of ours is about that house («Ir allí», «Mi casa»).
        case event_kind::kCattleTheft: return e.subject != 0 ? house(e.subject, 1) : NewsInfo{1};
        case event_kind::kChase:
        case event_kind::kStanceChange:
        case event_kind::kAskToGo: return NewsInfo{1};
        case event_kind::kWound:
            // P1622: a cure goes with the health lines (joined from three); a sequel is what changes.
            if (chase_code::wound_phase_of(e.value) == chase_code::kPhaseCured) return person(e.subject, 4, news_group::kWoundCured);
            if (chase_code::wound_phase_of(e.value) == chase_code::kPhaseSequel) return person(e.subject, 3);
            return person(e.subject, 1);
        case event_kind::kHerdInherited:
        case event_kind::kHerdDowry: return person(e.subject, 3);
        case event_kind::kAcornFull: return house(e.subject, 4, news_group::kAcornFull);
        case event_kind::kStockpile: return NewsInfo{4};  // P1352: what changes by itself
        case event_kind::kOrderRejected: return NewsInfo{2};
        // P1540: a field a house does not want asks you to decide (block 2, with its order beside it).
        case event_kind::kZoneOffered: return (e.value & 0xFF) == zone_code::kYes ? house(e.object, 3) : house(e.object, 2);
        default: return NewsInfo{3};
    }
}

namespace {

// «del 3 de marzo al 20 de abril de 299 a. C.: », «del 3 al 20 de marzo de …» or «3 de marzo de 299 a. C.: ».
std::string when_from_to(std::int32_t start_year, std::int64_t first, std::int64_t last) {
    const std::string to = format_date_es(date_from_days(start_year, last));
    if (first == last) return to + ": ";
    std::string from = format_date_es(date_from_days(start_year, first));
    const Date a = date_from_days(start_year, first);
    const Date b = date_from_days(start_year, last);
    if (a.year == b.year) {
        // The same year: «del 3 de marzo al 20 de abril de …»; the same month too: «del 3 al 20 de marzo de …».
        const std::size_t first_de = from.find(" de ");
        const std::size_t year_de = first_de == std::string::npos ? std::string::npos : from.find(" de ", first_de + 1);
        if (month_of(a.day_of_year) == month_of(b.day_of_year) && first_de != std::string::npos) {
            from.resize(first_de);
        } else if (year_de != std::string::npos) {
            from.resize(year_de);
        }
    }
    return "del " + from + " al " + to + ": ";
}

// Decision 0102: a line that takes in another (joined, kept the last, a step of a story) keeps what
// the Crónica needs of both.
void absorb(TextGame::NewsLine& into, const TextGame::NewsLine& from) {
    into.yours = into.yours || from.yours;
    into.outside = into.outside || from.outside;
    if (into.kind == 0) into.kind = from.kind;
    if (into.site == 0) into.site = from.site;
    into.first_day = std::min(into.first_day, from.first_day);
    into.last_day = std::max(into.last_day, from.last_day);
    for (const PersonId h : from.houses) {
        if (std::find(into.houses.begin(), into.houses.end(), h) == into.houses.end()) into.houses.push_back(h);
    }
}

// «cuatro» up to nine, in figures from ten (Iria §2.16: «Cuatro con catarro»).
std::string count_word(std::size_t n) {
    static constexpr const char* kWords[] = {"cero", "uno", "dos", "tres", "cuatro", "cinco", "seis", "siete", "ocho", "nueve"};
    return n <= 9 ? std::string(kWords[n]) : std::to_string(n);
}

}  // namespace

// P1643 (calidad-0082, «Novedades juntadas», Iria): in block 2, the concord that gets worse more
// than once in a report says only the last; four lines of the larder, the trade and the loans go in
// one line when 3 or more houses have them, and a house that has one of them more than once says it
// once, with the last date and «(dos veces)». The rumour and the seed with its way out never join
// (they carry no group).
void TextGame::join_decide(std::vector<NewsLine>& news, const std::vector<NewsInfo>& info,
                           const std::vector<PersonId>& castro_houses, std::vector<char>& drop) const {
    std::map<std::uint8_t, std::vector<std::size_t>> groups;
    for (std::size_t i = 0; i < news.size() && i < info.size(); ++i) {
        if (news[i].block == 2 && info[i].group >= news_group::kConcord && info[i].group <= news_group::kKinRefused) {
            groups[info[i].group].push_back(i);
        }
    }
    const auto keep_last = [&](const std::vector<std::size_t>& indices, const std::string& text) {
        NewsLine& kept = news[indices.back()];
        std::vector<std::string> parts;
        for (const std::size_t i : indices) parts.push_back(news[i].text);
        kept.parts = std::move(parts);
        kept.text = text;
        kept.joined = static_cast<std::uint32_t>(indices.size());
        for (std::size_t k = 0; k + 1 < indices.size(); ++k) {
            absorb(kept, news[indices[k]]);
            drop[indices[k]] = 1;
        }
    };
    // « (dos veces)» before the full stop: in words up to nine, in figures from ten.
    const auto times = [](const std::string& text, std::size_t n) {
        static constexpr const char* kWords[] = {"", "", "dos", "tres", "cuatro", "cinco", "seis", "siete", "ocho", "nueve"};
        const std::string said = " (" + (n <= 9 ? std::string(kWords[n]) : std::to_string(n)) + " veces)";
        return !text.empty() && text.back() == '.' ? text.substr(0, text.size() - 1) + said + "." : text + said;
    };
    for (const auto& [group, indices] : groups) {
        if (group == news_group::kConcord) {
            if (indices.size() >= 2) keep_last(indices, news[indices.back()].text);
            continue;
        }
        const auto houses_of = [&](std::size_t i) { return info[i].people.empty() ? std::vector<PersonId>{info[i].who} : info[i].people; };
        std::vector<PersonId> whos;
        for (const std::size_t i : indices) {
            for (const PersonId h : houses_of(i)) {
                if (h != kNobody && std::find(whos.begin(), whos.end(), h) == whos.end()) whos.push_back(h);
            }
        }
        if (whos.size() < 3) {
            // The same house more than once: its last line, with the times.
            std::map<PersonId, std::vector<std::size_t>> by_house;
            for (const std::size_t i : indices) {
                if (houses_of(i).size() == 1) by_house[houses_of(i).front()].push_back(i);
            }
            for (const auto& [house, lines] : by_house) {
                if (lines.size() >= 2) keep_last(lines, times(news[lines.back()].text, lines.size()));
            }
            continue;
        }
        // Up to four houses by name; more, three and «y N más» (Iria).
        std::string names;
        const std::size_t named = whos.size() <= 4 ? whos.size() : 3;
        for (std::size_t k = 0; k < named; ++k) {
            names += (k == 0 ? "" : k + 1 == named && whos.size() <= 4 ? " y " : ", ") + plain_name(house_head(whos[k]));
        }
        if (whos.size() > 4) names += " y " + std::to_string(whos.size() - 3) + " más";
        const bool every_house = !castro_houses.empty() && whos.size() == castro_houses.size() &&
                                 std::all_of(castro_houses.begin(), castro_houses.end(),
                                             [&](PersonId h) { return std::find(whos.begin(), whos.end(), h) != whos.end(); });
        const std::string the_houses = every_house ? std::string("todas las casas") : "las casas de " + names;
        const bool same_variant = std::all_of(indices.begin(), indices.end(), [&](std::size_t i) { return info[i].variant == info[indices.front()].variant; });
        const NewsInfo& last_info = info[indices.back()];
        std::string body;
        switch (group) {
            case news_group::kScarceShort: body = "están en escasez y no les llega la comida hasta " + last_info.words; break;
            case news_group::kSeedShort:
                body = same_variant ? "no les llega la simiente de " + last_info.words + " para la siembra" : std::string("no les llega la simiente para la siembra");
                break;
            case news_group::kGrainRefused:
                body = !same_variant                    ? std::string("buscaron quien les diera grano y no lo encontraron")
                       : info[indices.front()].variant == 1 ? std::string("buscaron quien les diera grano y nadie tenía de sobra")
                                                            : std::string("buscaron quien les diera grano y nadie quiso lo que daban a cambio");
                break;
            default: body = "pidieron grano a sus parientes y nadie les dio"; break;
        }
        std::int64_t first = news[indices.front()].day;
        std::int64_t last = first;
        for (const std::size_t i : indices) {
            first = std::min(first, news[i].day);
            last = std::max(last, news[i].day);
        }
        NewsLine& joined = news[indices.front()];
        std::vector<std::string> parts;
        for (const std::size_t i : indices) parts.push_back(news[i].text);
        joined.parts = std::move(parts);
        joined.text = when_from_to(world_.config().start_year, first, last) + body + ": " + the_houses + ".";
        joined.day = first;
        joined.who = whos.front();
        joined.house = true;
        joined.joined = static_cast<std::uint32_t>(indices.size());
        for (std::size_t k = 1; k < indices.size(); ++k) {
            absorb(joined, news[indices[k]]);
            drop[indices[k]] = 1;
        }
    }
}

void TextGame::join_news(std::vector<NewsLine>& news, const std::vector<NewsInfo>& info) const {
    // The lines of each kind, in their order (blocks 3 and 4 only; P1298).
    std::map<std::pair<std::uint8_t, std::uint8_t>, std::vector<std::size_t>> kinds;
    for (std::size_t i = 0; i < news.size() && i < info.size(); ++i) {
        if (info[i].group == news_group::kNone || info[i].group == news_group::kWedding || (news[i].block != 3 && news[i].block != 4)) continue;
        kinds[{news[i].block, info[i].group}].push_back(i);
    }
    std::vector<char> drop(news.size(), 0);
    // The houses of the castro today: «todas las casas» when each of them is there.
    std::vector<PersonId> castro_houses;
    if (agenda_ != nullptr) {
        for (const PersonId id : world_.people().living()) {
            if (world_.people().all()[id - 1].home != castro_) continue;
            const PersonId h = agenda_->household_of(id);
            if (h != kNobody && std::find(castro_houses.begin(), castro_houses.end(), h) == castro_houses.end()) castro_houses.push_back(h);
        }
    }
    for (const auto& [key, indices] : kinds) {
        // P1544 (calidad-0082 §17.9): the routine of block 4 joins from two; blocks 1-3 from three.
        if (indices.size() < (key.first == 4 ? 2U : 3U)) continue;
        const std::uint8_t group = key.second;
        std::int64_t first = news[indices.front()].day;
        std::int64_t last = first;
        std::vector<PersonId> whos;
        std::size_t count = 0;  // people (colds) or lines
        std::uint32_t fevers = 0;
        bool houses = false;
        for (const std::size_t i : indices) {
            first = std::min(first, news[i].day);
            last = std::max(last, news[i].day);
            houses = houses || info[i].house;
            fevers += info[i].fevers;
            const std::vector<PersonId> one{info[i].who};
            const std::vector<PersonId>& people = info[i].people.empty() ? one : info[i].people;
            for (const PersonId p : people) {
                ++count;
                if (p != kNobody && std::find(whos.begin(), whos.end(), p) == whos.end()) whos.push_back(p);
            }
        }
        // Up to three names and «y N más»; the houses, «las casas de …» or «todas las casas».
        const auto said = [&](PersonId id) { return houses ? plain_name(house_head(id)) : name_of(id); };
        std::string names;
        const std::size_t named = std::min<std::size_t>(whos.size(), 3);
        for (std::size_t k = 0; k < named; ++k) {
            names += (k == 0 ? "" : k + 1 == named && whos.size() <= 3 ? " y " : ", ") + said(whos[k]);
        }
        if (whos.size() > 3) names += " y " + std::to_string(whos.size() - 3) + " más";
        const bool every_house = houses && !castro_houses.empty() && whos.size() == castro_houses.size() &&
                                 std::all_of(castro_houses.begin(), castro_houses.end(),
                                             [&](PersonId h) { return std::find(whos.begin(), whos.end(), h) != whos.end(); });
        const std::string the_houses = every_house ? std::string("todas las casas") : (whos.size() == 1 ? "la casa de " : "las casas de ") + names;
        const std::string n = std::to_string(count);
        std::string body;
        switch (group) {
            case news_group::kBirth: body = "nacen " + n + " criaturas: " + names; break;
            case news_group::kDeathAway: body = "mueren " + n + " personas en otros castros: " + names; break;
            case news_group::kUnion: body = n + " parejas se juntan: " + names; break;
            case news_group::kMove: body = n + " personas cambian de castro: " + names; break;
            case news_group::kWorkOpened: body = "empiezan " + n + " obras: " + the_houses; break;
            case news_group::kHutOpened: body = "van a levantar su cabaña: " + the_houses; break;  // P1616
            case news_group::kHousingOld: body = "duermen en " + settlement_name(mother_) + ": " + the_houses; break;
            case news_group::kHousingShelter: body = "duermen en un abrigo: " + the_houses; break;
            case news_group::kHousingKin: body = "duermen con parientes: " + the_houses; break;
            case news_group::kHousingOwn: body = "ya duermen bajo su techo: " + the_houses; break;
            case news_group::kCold: {
                // Iria §2.16 (Crónica, decision 0102): «cuatro con catarro: Vereus y Comea, con calentura; Burnus y Alluquius».
                std::vector<PersonId> hot;
                for (const std::size_t i : indices) {
                    for (const PersonId p : info[i].fevered) {
                        if (std::find(hot.begin(), hot.end(), p) == hot.end()) hot.push_back(p);
                    }
                }
                std::vector<PersonId> rest;
                for (const PersonId p : whos) {
                    if (std::find(hot.begin(), hot.end(), p) == hot.end()) rest.push_back(p);
                }
                const auto list = [&](const std::vector<PersonId>& ids) {
                    std::string out;
                    const std::size_t shown = std::min<std::size_t>(ids.size(), 3);
                    for (std::size_t k = 0; k < shown; ++k) {
                        out += (k == 0 ? "" : k + 1 == shown && ids.size() <= 3 ? " y " : ", ") + name_of(ids[k]);
                    }
                    if (ids.size() > 3) out += " y " + std::to_string(ids.size() - 3) + " más";
                    return out;
                };
                body = count_word(whos.size()) + " con catarro: " +
                       (hot.empty()    ? list(rest)
                        : rest.empty() ? list(hot) + ", con calentura"
                                       : list(hot) + ", con calentura; " + list(rest));
                (void)fevers;
                break;
            }
            case news_group::kExhausted: body = "acaban el día agotados: " + names; break;
            case news_group::kRation: body = "racionan y comen bellota, por si no llegan a la siega: " + the_houses; break;  // P1535, Iria §2.16
            case news_group::kAcornFull: body = "ya tienen toda la bellota que pueden guardar: " + the_houses; break;
            case news_group::kFoodHelp: body = n + " veces una casa da comida a otra que se había quedado sin nada; reciben " + the_houses; break;
            case news_group::kSeedEaten: body = "se comen parte de la simiente: " + the_houses; break;
            case news_group::kPlainFeast: body = "celebran con lo de cada día, que no están para gastar: " + the_houses; break;
            case news_group::kSownLess: body = "siembran menos de lo que querían, que no les quedaba simiente: " + the_houses; break;
            case news_group::kLoan: body = n + " préstamos de grano entre casas parientes; reciben " + the_houses; break;
            case news_group::kWoundCured: body = "ya están bien de sus heridas: " + names; break;
            case news_group::kTheftAway: body = "dicen que entre los de fuera se han robado ganado " + n + " veces"; break;
            default: continue;
        }
        NewsLine& joined = news[indices.front()];
        std::vector<std::string> parts;
        parts.reserve(indices.size());
        for (const std::size_t i : indices) parts.push_back(news[i].text);
        joined.parts = std::move(parts);
        joined.text = when_from_to(world_.config().start_year, first, last) + body + ".";
        joined.day = first;
        joined.who = whos.empty() ? kNobody : whos.front();
        joined.house = houses && !whos.empty();
        joined.joined = static_cast<std::uint32_t>(indices.size());
        for (std::size_t k = 1; k < indices.size(); ++k) {
            absorb(joined, news[indices[k]]);
            drop[indices[k]] = 1;
        }
    }
    join_decide(news, info, castro_houses, drop);
    std::size_t w = 0;
    for (std::size_t i = 0; i < news.size(); ++i) {
        if (drop[i] == 0) {
            if (w != i) news[w] = std::move(news[i]);
            ++w;
        }
    }
    news.resize(w);
}

// P1607 (ADR 0063 §21.35): the lines of one theft are one entry of its block,
// already placed by the day of its first step and in the order of the story
// (the sort of report()). The first keeps its date in front; each next step
// goes on its own line under it, with its date only if the day changes. The
// interface gets the entry as one news line, its steps joined by «\n    »
// (c_game.h, galsim_game_report_line).
// §21.37: the same voice once, with how many said it again (P1622); a theft
// before this parte starts with a heading (P1621); above kStoryLines, the
// claim «por los golpes» and what came of it go apart with their own (P1620).
void TextGame::join_stories(std::vector<NewsLine>& news, std::int64_t from_day) const {
    const std::int32_t start = world_.config().start_year;
    const auto plain = [&](const NewsLine& n) {
        const std::string when = format_date_es(date_from_days(start, n.day)) + ": ";
        return n.text.compare(0, when.size(), when) == 0 ? n.text.substr(when.size()) : n.text;
    };
    // One entry from the lines `at` (in order), under `heading` if any.
    std::vector<NewsLine> out;
    out.reserve(news.size());
    const auto emit = [&](const std::vector<std::size_t>& at, const std::string& heading, PersonId robbed) {
        if (at.empty()) return;
        NewsLine entry = std::move(news[at.front()]);
        std::int64_t last_day = entry.day;
        entry.steps.emplace_back(entry.day, plain(entry));  // decision 0102: the steps, each with its day
        if (!heading.empty()) entry.text = heading + "\n    " + entry.text;
        for (std::size_t k = 1; k < at.size(); ++k) {
            NewsLine& n = news[at[k]];
            entry.steps.emplace_back(n.day, plain(n));
            absorb(entry, n);
            const std::string when = format_date_es(date_from_days(start, n.day)) + ": ";
            std::string text = std::move(n.text);
            if (n.day == last_day && text.compare(0, when.size(), when) == 0) text.erase(0, when.size());
            entry.text += "\n    " + text;
            last_day = n.day;
            entry.kept = entry.kept || n.kept;
            if (entry.who == kNobody) {
                entry.who = n.who;
                entry.house = n.house;
            }
        }
        // The house robbed is in its story, whatever steps are told today (the place of «Ir allí» and «Mi casa»).
        if (robbed != kNobody && std::find(entry.houses.begin(), entry.houses.end(), robbed) == entry.houses.end()) {
            entry.houses.insert(entry.houses.begin(), robbed);
        }
        out.push_back(std::move(entry));
    };
    std::size_t i = 0;
    while (i < news.size()) {
        if (news[i].story == 0) {
            out.push_back(std::move(news[i]));
            ++i;
            continue;
        }
        const std::uint32_t story = news[i].story;
        std::size_t end = i + 1;
        while (end < news.size() && news[end].story == story) ++end;
        // P1622: a step told again (the same kind of voice, or the same words) joins the first.
        std::vector<std::size_t> kept;
        std::vector<std::int32_t> again(news.size(), 0);
        std::vector<std::int64_t> again_day(news.size(), 0);
        for (std::size_t j = i; j < end; ++j) {
            const auto first = std::find_if(kept.begin(), kept.end(), [&](std::size_t k) {
                return news[k].child == news[j].child &&
                       ((news[j].same != 0 && news[k].same == news[j].same) || plain(news[k]) == plain(news[j]));
            });
            if (first == kept.end()) {
                kept.push_back(j);
                continue;
            }
            ++again[*first];
            again_day[*first] = news[j].day;
            news[*first].kept = news[*first].kept || news[j].kept;
        }
        for (const std::size_t k : kept) {
            if (again[k] > 0) news[k].text += " " + same_voice_words(again[k], news[k].day, again_day[k]);
        }
        const bool inside = (story & kInsideStory) != 0;
        const TheftCase* k = !inside && conflicts_ != nullptr ? conflicts_->theft_case(story) : nullptr;
        const bool before = k != nullptr && k->day < from_day;
        const PersonId robbed = k == nullptr ? kNobody : house_news(k->house, 0, 0).who;
        std::vector<std::size_t> own;
        std::vector<std::size_t> born;
        for (const std::size_t j : kept) (news[j].child ? born : own).push_back(j);
        const bool apart = k != nullptr && !own.empty() && !born.empty() && kept.size() + (before ? 1 : 0) > kStoryLines;
        if (apart) {
            emit(own, before ? story_heading(story, false) : std::string(), robbed);
            emit(born, story_heading(story, true), robbed);
        } else {
            emit(kept, before ? story_heading(story, false) : std::string(), robbed);
        }
        i = end;
    }
    news = std::move(out);
}

}  // namespace galsim::text
