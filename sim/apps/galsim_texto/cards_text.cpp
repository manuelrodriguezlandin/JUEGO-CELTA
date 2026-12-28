// The decision cards (decision 0098, interfaz-decidir.md §4, ADR 0099): a view of the
// text, never another text. Each card takes its figures and names from the core and
// from the text's own functions, its fixed words from data/tarjetas.json, and its
// «¿Por qué?» is the long text that the stop writes today, as it is. Each option
// carries the text's command that does it; choosing runs that command through
// execute, the same path as typing it, so a card cannot do what the text does not.

#include <algorithm>
#include <cstdint>
#include <initializer_list>
#include <iterator>
#include <ostream>
#include <sstream>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "galsim/agenda.hpp"
#include "galsim/assembly.hpp"
#include "galsim/calendar.hpp"
#include "galsim/construction.hpp"
#include "galsim/food.hpp"
#include "galsim/larder.hpp"
#include "galsim/mountain.hpp"
#include "galsim/outside.hpp"
#include "galsim/trade.hpp"
#include "galsim/orders.hpp"
#include "galsim/prestige.hpp"
#include "text_game.hpp"

namespace galsim::text {

namespace {

// «{n} casas»: every hole of `text` filled.
std::string fill(std::string text, std::initializer_list<std::pair<std::string_view, std::string>> holes) {
    for (const auto& [name, value] : holes) {
        const std::string hole = "{" + std::string(name) + "}";
        for (std::size_t at = text.find(hole); at != std::string::npos; at = text.find(hole, at + value.size())) {
            text.replace(at, hole.size(), value);
        }
    }
    return text;
}

std::string number_word(std::int64_t n) {
    static constexpr const char* kWords[] = {"cero", "una", "dos", "tres", "cuatro", "cinco", "seis",
                                             "siete", "ocho", "nueve", "diez", "once", "doce"};
    if (n >= 0 && n <= 12) return kWords[n];
    return std::to_string(n);
}

std::string capital(std::string text) {
    if (!text.empty() && text[0] >= 'a' && text[0] <= 'z') text[0] = static_cast<char>(text[0] - 'a' + 'A');
    return text;
}

// The title in capitals, as the long text writes its headings (the accented lower-case letters too).
std::string upper(std::string_view text) {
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

// «20 de junio», as the eve writes a day.
std::string day_words(std::int32_t start_year, std::int64_t day) {
    constexpr const char* kMonths[12] = {"enero", "febrero", "marzo",      "abril",   "mayo",      "junio",
                                         "julio", "agosto",  "septiembre", "octubre", "noviembre", "diciembre"};
    const std::int32_t doy = date_from_days(start_year, day).day_of_year;
    return std::to_string(day_of_month(doy)) + " de " + kMonths[month_of(doy)];
}

// A character of a word for count_words: ASCII letters and digits, «_», and the two-byte
// letters of Latin-1 (U+00C0–U+00FF: á, ñ, Ü…), as the regex of decidir.py ([\wÀ-ÿ\d]).
std::size_t word_char(std::string_view text, std::size_t i) {
    const auto c = static_cast<unsigned char>(text[i]);
    if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_') return 1;
    if (c == 0xC3 && i + 1 < text.size()) {
        const auto d = static_cast<unsigned char>(text[i + 1]);
        if (d >= 0x80 && d <= 0xBF && d != 0x97 && d != 0xB7) return 2;  // not × nor ÷
    }
    return 0;
}

// Inside a word also «'», «’», «-» and «–» (decidir.py: [\wÀ-ÿ\d'’\-–]*).
std::size_t joiner(std::string_view text, std::size_t i) {
    const char c = text[i];
    if (c == '\'' || c == '-') return 1;
    if (text.substr(i, 3) == "\xE2\x80\x99" || text.substr(i, 3) == "\xE2\x80\x93") return 3;
    return 0;
}

}  // namespace

std::size_t TextGame::count_words(std::string_view text) {
    std::size_t words = 0;
    std::size_t i = 0;
    while (i < text.size()) {
        const std::size_t first = word_char(text, i);
        if (first == 0) {
            ++i;
            continue;
        }
        ++words;
        i += first;
        while (i < text.size()) {
            const std::size_t more = word_char(text, i);
            const std::size_t join = more == 0 ? joiner(text, i) : 0;
            if (more == 0 && join == 0) break;
            i += more + join;
        }
    }
    return words;
}

std::size_t TextGame::card_words(const Card& card) const {
    std::size_t n = count_words(card.title) + count_words(card.situation) + count_words(card.if_not) +
                    count_words(card_phrase(card_phrase::kIfNot)) + count_words(card_phrase(card_phrase::kWhy));
    for (const CardChip& chip : card.chips) n += count_words(chip.text);
    for (const CardOption& o : card.options) {
        n += count_words(o.verb) + count_words(o.then);
        if (!o.possible && o.why_not != o.then) n += count_words(o.why_not);  // a grey whose consequence is its why, once
    }
    return n;
}

std::string TextGame::card_phrase(std::uint16_t id) const {
    return card_data_ && id < card_phrase::kCount ? card_data_->phrase(id) : std::string();
}

std::uint64_t TextGame::card_key(std::uint8_t source, std::uint32_t subject) const noexcept {
    return (static_cast<std::uint64_t>(world_.days_elapsed()) << 32) | (static_cast<std::uint64_t>(source) << 24) |
           (subject & 0xFFFFFFU);
}

bool TextGame::card_done(std::uint64_t key) const {
    return std::find(cards_done_.begin(), cards_done_.end(), key) != cards_done_.end();
}

const std::uint32_t* TextGame::card_opened(std::uint64_t key) const {
    for (auto it = cards_open_.rbegin(); it != cards_open_.rend(); ++it) {
        if (it->key == key) return &it->arg;
    }
    return nullptr;
}

// The huts to place (P1480): one card for all, «Elegir yo» opens one per house (P1805; in
// Unreal, the terrain). A single house goes straight to its own card.
void TextGame::add_site_cards(std::vector<Card>& out) const {
    if (!sites_on()) return;
    const std::vector<SiteCardLine> card = site_card();
    if (card.empty()) return;
    const std::size_t open = static_cast<std::size_t>(
        std::count_if(card.begin(), card.end(), [](const SiteCardLine& l) { return l.chosen == solar_code::kNoSite; }));
    if (open == 0) return;
    std::ostringstream long_card;
    show_site_card(long_card);
    const bool many = site_card_founding() || card.size() >= 2;
    const std::uint64_t parent = card_key(card_source::kSites, 0);
    const bool expanded = !many || card_opened(parent) != nullptr;
    if (!expanded) {
        if (card_done(parent)) return;
        Card c;
        c.key = parent;
        c.source = card_source::kSites;
        c.type = card_type::kMap;
        c.stops = true;
        c.title = card_phrase(card_phrase::kSitesTitle);
        c.situation = card_phrase(card_phrase::kSitesSituation);
        const std::vector<SiteDispute> disputes = site_disputes(card);
        if (!disputes.empty()) {
            const SiteDispute& d = disputes.front();
            PersonId some = kNobody;
            for (const SiteCardLine& l : card) {
                if (l.chosen == solar_code::kNoSite && l.next == d.site && some == kNobody) some = l.house;
            }
            c.situation += " " + fill(card_phrase(card_phrase::kSitesDispute),
                                      {{"N", capital(number_word(d.houses))}, {"sitio", card_site_name(card, some, d.site, false)}});
        } else {
            c.situation += " " + card_phrase(card_phrase::kSitesNoDispute);  // T1.1b
        }
        std::size_t free = 0;
        std::size_t begun = 0;
        for (const ConstructionSystem::SiteValue& v : site_view(card.front().house)) free += v.free == solar_code::kFree ? 1U : 0U;
        for (const SiteCardLine& l : card) {
            const ConstructionSystem::Work* w = construction_->find(l.work);
            begun += w != nullptr && ConstructionSystem::begun(*w) ? 1U : 0U;
        }
        c.chips.push_back({card_icon::kSite, fill(card_phrase(card_phrase::kSitesFree), {{"n", std::to_string(free)}})});
        if (begun > 0) c.chips.push_back({card_icon::kHut, fill(card_phrase(card_phrase::kSitesBegun), {{"n", std::to_string(begun)}})});
        CardOption let;
        let.verb = card_phrase(card_phrase::kSitesLet);
        let.then = card_phrase(card_phrase::kSitesLetThen);
        let.is_default = true;
        CardOption me;
        me.verb = card_phrase(card_phrase::kSitesMe);
        me.then = card_phrase(card_phrase::kSitesMeThen);
        me.opens = true;
        c.options = {let, me};
        c.if_not = card_phrase(card_phrase::kSitesIfNot);
        c.why = std::move(long_card).str();
        out.push_back(std::move(c));
        return;
    }
    for (const SiteCardLine& line : card) {
        if (line.chosen != solar_code::kNoSite) continue;
        const std::uint64_t key = card_key(card_source::kSiteHouse, line.house);
        if (card_done(key)) continue;
        // T1.3: the site chosen on its card displaces the begun hut of another house (P1612).
        const std::uint64_t move = card_key(card_source::kSiteMove, line.house);
        if (const std::uint32_t* site = card_opened(move); site != nullptr && *site >= 1 && !card_done(move)) {
            const std::size_t where = *site - 1;
            const PersonId other = site_begun_by(line.house, where);
            Card m;
            m.key = move;
            m.source = card_source::kSiteMove;
            m.type = card_type::kChoose;
            m.stops = true;
            m.subject = line.house;
            m.title = card_phrase(card_phrase::kMoveTitle);
            const std::string other_words = other != kNobody ? "la casa de " + unique_name(house_head(other) != kNobody ? house_head(other) : other)
                                                             : std::string("otra casa");
            m.situation = fill(card_phrase(card_phrase::kMoveSituation),
                               {{"sitio", card_site_name(card, line.house, where, false)}, {"casa", other_words}});
            CardOption give;
            give.verb = card_phrase(card_phrase::kMoveGive);
            give.then = fill(card_phrase(card_phrase::kMoveGiveThen), {{"casa", capital(other_words)}});
            give.command = "sitio " + std::to_string(line.house) + " " + std::to_string(where + 1);
            CardOption other_site;
            other_site.verb = card_phrase(card_phrase::kMoveOther);
            other_site.then = card_phrase(card_phrase::kMoveOtherThen);
            other_site.is_default = true;
            m.options = {give, other_site};
            m.if_not = card_phrase(card_phrase::kMoveIfNot);
            // Its «¿Por qué?»: the long card of today, the house's sites and the sheet of that site («sitios <casa> <n.º>»),
            // which says whose hut is begun there.
            std::ostringstream why;
            why << long_card.str() << "\n";
            {
                const std::string hw = std::to_string(line.house);
                const std::string_view house_only[1] = {hw};
                show_sites(std::span<const std::string_view>(house_only), why);
            }
            const std::string house_word = std::to_string(line.house);
            const std::string site_word = std::to_string(where + 1);
            const std::string_view words[2] = {house_word, site_word};
            show_sites(std::span<const std::string_view>(words), why);
            m.why = std::move(why).str();
            out.push_back(std::move(m));
            continue;
        }
        Card c;
        c.key = key;
        c.source = card_source::kSiteHouse;
        c.type = card_type::kMap;
        c.stops = true;
        c.subject = line.house;
        const auto house_words = [&](PersonId house) {
            const PersonId h = house_head(house);
            return "la casa de " + unique_name(h != kNobody ? h : house);
        };
        // T1.2 counts {casa} as three words; «la casa de Vecius» is four and the title would pass five:
        // the one who heads it, as `sitios <casa>` names the house.
        const PersonId head = house_head(line.house);
        c.title = fill(card_phrase(card_phrase::kSiteTitle), {{"casa", unique_name(head != kNobody ? head : line.house)}});
        if (line.next != solar_code::kNoSite && line.second != solar_code::kNoSite) {
            c.situation = fill(card_phrase(card_phrase::kSiteSituation), {{"sitio", card_site_name(card, line.house, line.next, false)},
                                                                         {"otro", card_site_name(card, line.house, line.second, false)}});
        } else if (line.next != solar_code::kNoSite) {
            c.situation = fill(card_phrase(card_phrase::kSiteSituationOne), {{"sitio", card_site_name(card, line.house, line.next, false)}});
        }
        if (line.displaces != kNobody) {
            // T1.3, first sentence: the begun hut of another house on its favourite (P1612).
            const std::size_t where = line.taken_by != kNobody ? line.next : line.prefers;
            c.situation += (c.situation.empty() ? "" : " ") +
                           fill(card_phrase(card_phrase::kSiteDisplaces),
                                {{"sitio", card_site_name(card, line.house, where, false)}, {"casa", house_words(line.displaces)}});
        }
        c.chips.push_back({card_icon::kPeople, fill(card_phrase(card_phrase::kSitePeople), {{"n", std::to_string(line.members)}})});
        if (line.children == 1) c.chips.push_back({card_icon::kChild, card_phrase(card_phrase::kSiteChild)});
        if (line.children > 1) {
            c.chips.push_back({card_icon::kChild, fill(card_phrase(card_phrase::kSiteChildren), {{"n", std::to_string(line.children)}})});
        }
        const std::vector<ConstructionSystem::SiteValue> values = site_view(line.house);
        for (const std::size_t site : {line.next, line.second}) {
            if (site == solar_code::kNoSite) continue;
            const auto v = std::find_if(values.begin(), values.end(), [&](const ConstructionSystem::SiteValue& x) { return x.site == site; });
            if (v == values.end() || v->free != solar_code::kFree) continue;
            CardOption o;
            o.verb = card_site_name(card, line.house, site, true);
            // T1.2, the sheet of a site: its state and its mark as «sitios <casa>» says them. «Lo quieren
            // {n} casas más» is the sheet on hover in Unreal, outside the card's words (and the cap).
            // Iria (28-12): when the name already is the mark («El llano: bueno · llano»), the mark is not said twice.
            const std::string mark = site_reason_word(v->reason);
            std::string lowered = o.verb;
            if (!lowered.empty() && lowered[0] >= 'A' && lowered[0] <= 'Z') lowered[0] = static_cast<char>(lowered[0] - 'A' + 'a');
            o.then = site_state_word(v->state) + (mark.empty() || lowered.find(mark) != std::string::npos ? std::string() : " · " + mark);
            if (site_begun_by(line.house, site) != kNobody) {
                o.opens = true;  // T1.3: first, «Ahí ya hay una cabaña»
                o.opens_key = move;
                o.opens_arg = static_cast<std::uint32_t>(site + 1);
            } else {
                o.command = "sitio " + std::to_string(line.house) + " " + std::to_string(site + 1);
            }
            c.options.push_back(std::move(o));
        }
        CardOption let;
        let.verb = card_phrase(card_phrase::kSiteLet);
        let.then = card_phrase(card_phrase::kSiteLetThen);
        let.is_default = true;
        c.options.push_back(std::move(let));
        c.if_not = card_phrase(card_phrase::kSiteIfNot);
        // Its «¿Por qué?»: the long card of today and the house's own sites («sitios <casa>»).
        std::ostringstream why;
        why << long_card.str() << "\n";
        const std::string house_word = std::to_string(line.house);
        const std::string_view words[1] = {house_word};
        show_sites(std::span<const std::string_view>(words), why);
        c.why = std::move(why).str();
        out.push_back(std::move(c));
    }
}

// The goal of the year (P1349, T1.5), while it can be chosen; it does not stop the time.
void TextGame::add_goal_card(std::vector<Card>& out) const {
    const CastroPrestige* c = prestige_ != nullptr ? prestige_->castro(castro_) : nullptr;
    const std::int64_t tomorrow = world_.days_elapsed() + 1;
    if (c == nullptr || c->goal != goal_code::kUnchosen || tomorrow > c->choose_until) return;
    for (const Order& o : world_.orders().all()) {
        if (o.status == OrderStatus::kPending && o.kind == order_kind::kChooseGoal) return;  // chosen: it resolves tomorrow
    }
    const std::uint64_t key = card_key(card_source::kGoal, 0);
    if (card_done(key)) return;
    const PrestigeParams& p = prestige_->data().params;
    Card card;
    card.key = key;
    card.source = card_source::kGoal;
    card.type = card_type::kChoose;
    card.title = card_phrase(card_phrase::kGoalTitle);
    card.situation = card_phrase(card_phrase::kGoalSituation);
    card.chips.push_back({card_icon::kPrestige, fill(card_phrase(card_phrase::kGoalPrestige), {{"n", std::to_string(p.goal_prestige)}})});
    card.chips.push_back({card_icon::kTrust, fill(card_phrase(card_phrase::kGoalTrust), {{"n", std::to_string(p.goal_trust)}})});
    static constexpr const char* kMonths[12] = {"enero", "febrero", "marzo",      "abril",   "mayo",      "junio",
                                                "julio", "agosto",  "septiembre", "octubre", "noviembre", "diciembre"};
    std::size_t n = 0;
    for (const std::uint8_t goal : c->offer) {
        if (goal == goal_code::kNone || goal >= goal_code::kGoals || card.options.size() >= 3) continue;
        const GoalProgress g = prestige_->goal_progress(world_, castro_, goal);
        const std::string month = g.deadline >= 0 ? kMonths[month_of(date_from_days(world_.config().start_year, g.deadline).day_of_year)] : "";
        CardOption o;
        o.verb = card_phrase(static_cast<std::uint8_t>(card_phrase::kGoalRoof + goal));
        o.then = fill(card_phrase(static_cast<std::uint8_t>(card_phrase::kGoalRoofThen + goal)),
                      {{"fecha", month}, {"n", std::to_string(g.target)}});
        o.command = "meta " + std::to_string(++n);
        card.options.push_back(std::move(o));
    }
    if (card.options.empty()) return;
    // P1818: with three goals the card passes 60 words; the situation is what is cut.
    if (card.options.size() >= 3) card.situation = card_phrase(card_phrase::kGoalSituationShort);
    CardOption none;
    none.verb = card_phrase(card_phrase::kGoalLater);
    none.then = card_phrase(card_phrase::kGoalLaterThen);
    none.is_default = true;
    card.options.push_back(std::move(none));
    card.if_not = fill(card_phrase(card_phrase::kGoalIfNot), {{"dia", day_words(world_.config().start_year, c->choose_until)}});
    std::ostringstream why;
    show_goal_offer(why);
    card.why = std::move(why).str();
    out.push_back(std::move(card));
}

// Tomorrow's assembly (T1.4 and §2): a card that opens the proposals with their words in
// tarjetas.json, one card each (P1811: the others stay folded, as the houses would do
// without you). In each, the default is not carrying it; P1804: the probe of each option in
// its chips (the card's are those of its first option that can be carried), «Insistir» inside
// the option, and the probe of every option, house by house, in its «¿Por qué?». A proposal
// with more than a letter (114, 115) or more than 4 options (110) goes in two steps (P1816).
void TextGame::add_proposal_cards(std::vector<Card>& out) const {
    const std::int64_t tomorrow = world_.days_elapsed() + 1;
    if (assembly_ == nullptr || assembly_->next_assembly_day(world_, world_.days_elapsed()) != tomorrow) return;
    const Season season = season_of(date_from_days(world_.config().start_year, tomorrow).day_of_year);
    const AssemblyData& data = assembly_->data();
    std::vector<std::uint32_t> queued;
    for (const Order& o : world_.orders().all()) {
        if (o.status == OrderStatus::kPending && o.day == tomorrow && order_kind::is_proposal(o.kind)) queued.push_back(o.kind);
    }
    const auto max = static_cast<std::size_t>(std::max(0, data.params.proposals_per_assembly));
    const bool full = queued.size() >= max;
    const auto grey_full = [&](CardOption& o) {
        if (!full) return;
        o.possible = false;
        o.reason = card_reason::kProposalsFull;
        o.why_not = fill(card_phrase(card_phrase::kProposalFull), {{"n", number_word(static_cast<std::int64_t>(max))}});
        o.insist.clear();
    };
    std::vector<Card> proposals;
    for (const Proposal& p : data.proposals) {
        if (!p.in_season(season) || !proposal_offered(p.kind) || (p.kind == order_kind::kGiveOut && !give_out_on())) continue;
        const CardProposal* words = card_data_->proposal(p.id);
        if (words == nullptr || words->options.size() < 2 || words->options.size() > 4) continue;
        // Each option of the card is one of the proposal, or a group of them («a» for a1 and a2, P1816).
        std::vector<std::vector<std::size_t>> groups;
        bool fits = true;
        for (const CardProposalOption& w : words->options) {
            std::vector<std::size_t> members;
            for (std::size_t i = 0; i < p.options.size(); ++i) {
                const std::string& id = p.options[i].id;
                const bool digits = id.size() > w.id.size() && id.compare(0, w.id.size(), w.id) == 0 &&
                                    std::all_of(id.begin() + static_cast<std::ptrdiff_t>(w.id.size()), id.end(),
                                                [](char ch) { return ch >= '0' && ch <= '9'; });
                if (id == w.id || digits) members.push_back(i);
            }
            fits = fits && !members.empty();
            groups.push_back(std::move(members));
        }
        std::size_t covered = 0;
        for (const std::vector<std::size_t>& g : groups) covered += g.size();
        if (!fits || covered != p.options.size()) continue;
        if (std::find(queued.begin(), queued.end(), p.kind) != queued.end()) continue;
        // P1816: an open step of this proposal takes its place (the deepest one).
        const std::uint64_t base = card_key(card_source::kStep, p.kind);
        const CardOpen* step = nullptr;
        for (const CardOpen& o : cards_open_) {
            if ((o.key & ~std::uint64_t{0xFFF000}) == base && !card_done(o.key)) step = &o;
        }
        if (step != nullptr) {
            add_step_cards(proposals, p, *words, step->key, step->arg);
            continue;
        }
        Card c;
        c.key = card_key(card_source::kProposal, p.kind);
        c.source = card_source::kProposal;
        c.type = card_type::kSequence;
        c.stops = true;
        c.subject = p.kind;
        c.title = words->title;
        c.situation = words->situation;
        std::string why = proposal_menu_text(p, tomorrow);
        const bool steps = proposal_has_step(p);
        for (std::size_t k = 0; k < words->options.size(); ++k) {
            const CardProposalOption& w = words->options[k];
            const ProposalOption& po = p.options[groups[k].front()];
            CardOption o;
            o.verb = w.verb;
            o.then = w.then;
            o.is_default = groups[k].size() == 1 && po.is_default;
            if (!o.is_default) {
                if (groups[k].size() > 1 || steps) {
                    // The second step: the stretches of a work, the mountain, the neighbour (P1816).
                    o.opens = true;
                    o.opens_key = card_key(card_source::kStep, p.kind | (1U << 12));
                    o.opens_arg = static_cast<std::uint32_t>(k);
                    if (p.kind == order_kind::kGiveOut || p.kind == order_kind::kBurnShared) {
                        // Whether it can go to this assembly at all: the feast only after the harvest, the
                        // shared burn only in the years it is ours (the same answers as «proponer»).
                        bool now = true;
                        if (p.kind == order_kind::kGiveOut && food_ != nullptr) {
                            now = food_->give_out_reason(world_, castro_, tomorrow, static_cast<std::uint8_t>(po.params[0]), 1,
                                                         po.params[0] == outside_code::kGift ? outside_value::basket(trade_good::kBarley, 10) : 0) !=
                                  order_reason::kNotPossible;
                        } else if (p.kind == order_kind::kBurnShared && mountain_ != nullptr && mountain_->enabled_for(castro_)) {
                            // A shared mountain this assembly can burn (the same probe as its step).
                            const ZonesData& zd = mountain_->zones()->data();
                            now = false;
                            for (std::size_t z = 0; z < zd.sites.size() && !now; ++z) {
                                if (zd.sites[z].shared_with == 0) continue;
                                const std::int64_t extra[2] = {static_cast<std::int64_t>(z), 0};
                                now = card_probe(p, po, extra).ok;
                            }
                        }
                        if (!now) {
                            o.possible = false;
                            o.reason = card_reason::kNotNow;
                            o.why_not = card_phrase(p.kind == order_kind::kGiveOut ? card_phrase::kGiveNotNow : card_phrase::kBurnNotOurs);
                        }
                    }
                } else {
                    o.command = "proponer " + p.id + " " + po.id;
                    card_option_probe(o, p, po, {}, why);
                }
                if (o.possible) grey_full(o);
            }
            c.options.push_back(std::move(o));
        }
        for (const CardOption& o : c.options) {
            if (o.possible && !o.chips.empty()) {
                c.chips = o.chips;
                break;
            }
        }
        c.if_not = words->if_not;
        c.why = std::move(why);
        proposals.push_back(std::move(c));
    }
    if (proposals.empty()) return;
    const std::uint64_t head = card_key(card_source::kAssembly, 0);
    if (card_opened(head) != nullptr) {
        for (Card& c : proposals) {
            if (!card_done(c.key)) out.push_back(std::move(c));
        }
        return;
    }
    if (card_done(head)) return;
    Card c;
    c.key = head;
    c.source = card_source::kAssembly;
    c.type = card_type::kSequence;
    c.subject = static_cast<std::uint32_t>(proposals.size());
    c.title = card_phrase(card_phrase::kAssemblyTitle);
    c.situation = fill(card_phrase(card_phrase::kAssemblySituation), {{"n", number_word(static_cast<std::int64_t>(max))}});
    c.chips.push_back({card_icon::kAssembly, fill(card_phrase(card_phrase::kAssemblyProposals), {{"n", std::to_string(proposals.size())}})});
    if (prestige_ != nullptr && prestige_->castro(castro_) != nullptr) {
        const std::string concord = concord_words(prestige_->concord(world_, castro_));
        c.chips.push_back({card_icon::kTrust, fill(card_phrase(card_phrase::kAssemblyConcord), {{"palabra", concord.substr(0, concord.find(' '))}})});
    }
    CardOption see;
    see.verb = card_phrase(card_phrase::kAssemblySee);
    see.then = card_phrase(card_phrase::kAssemblySeeThen);
    see.opens = true;
    CardOption none;
    none.verb = card_phrase(card_phrase::kAssemblyNone);
    none.then = card_phrase(card_phrase::kAssemblyNoneThen);
    none.is_default = true;
    c.options = {see, none};
    c.if_not = card_phrase(card_phrase::kAssemblyIfNot);
    // Its «¿Por qué?»: the eve's menu, as «asamblea» writes it.
    std::ostringstream why;
    show_assembly_menu(why);
    c.why = std::move(why).str();
    out.push_back(std::move(c));
}

std::vector<TextGame::Card> TextGame::cards() const {
    std::vector<Card> out;
    // In El común, none while you lead a person; in Una vida the person is always led (her own cards).
    if (!card_data_ || (led_ != kNobody && !vida())) return out;
    if (vida()) {
        add_life_lend_card(out);  // T3.3
        add_lead_cards(out);      // T4 in the first person: the theft she leads (P1100)
        return out;
    }
    add_theft_cards(out);  // tonight's theft first: it ends tonight
    add_site_cards(out);
    add_food_cards(out);
    add_proposal_cards(out);
    add_not_passed_cards(out);
    add_errand_ask_cards(out);  // opened by the player, before what waits
    add_errand_cards(out);
    add_goal_card(out);
    // P1803: what stops the time first (the huts, then tomorrow's assembly, which ends today), then the rest.
    // P1815: a folded card goes right after the card it is folded in.
    const auto stops = [&](const Card& c) {
        if (!c.folded) return c.stops;
        // Without its card (decided), it goes where that card was: still part of tonight's theft.
        const auto parent = std::find_if(out.begin(), out.end(), [&](const Card& p) { return p.key == c.parent; });
        return parent == out.end() || parent->stops;
    };
    std::vector<bool> stop(out.size());
    for (std::size_t i = 0; i < out.size(); ++i) stop[i] = stops(out[i]);
    std::vector<std::size_t> order(out.size());
    for (std::size_t i = 0; i < order.size(); ++i) order[i] = i;
    std::stable_sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) { return stop[a] && !stop[b]; });
    std::vector<Card> sorted;
    sorted.reserve(out.size());
    for (const std::size_t i : order) sorted.push_back(std::move(out[i]));
    return sorted;
}

std::vector<TextGame::TodoItem> TextGame::todo() const {
    std::vector<TodoItem> items;
    if (!card_data_ || vida() || led_ != kNobody) return items;
    const std::int64_t today = world_.days_elapsed();
    const std::vector<Card> queue = cards();
    const auto first_of = [&](std::uint8_t source, std::uint32_t subject, bool any) -> std::uint64_t {
        for (const Card& c : queue) {
            if (c.source == source && (any || c.subject == subject)) return c.key;
        }
        return 0;
    };
    // 1. A house the food does not reach the harvest (the same count as the header, P1535). P1860: in the
    // year of a bad harvest, «Año malo: N casas no llegan a la siega», its «Cómo» the food card.
    if (larder_ != nullptr && larder_->enabled_for(castro_) && bad_year_now()) {
        std::size_t n = 0;
        PersonId one = kNobody;
        for (const LarderHouse& h : larder_->houses(castro_)) {
            if (h.reaches_harvest() || h.members.empty()) continue;
            ++n;
            if (one == kNobody) one = house_head(h.members.front()) != kNobody ? house_head(h.members.front()) : h.house;
        }
        if (n == 1) {
            items.push_back({card_icon::kFood, fill(card_phrase(card_phrase::kTodoBadYearOne), {{"casa", plain_name(one)}}),
                             first_of(card_source::kFood, 0, true)});
        } else if (n > 1) {
            items.push_back({card_icon::kFood, fill(card_phrase(card_phrase::kTodoBadYear), {{"n", std::to_string(n)}}),
                             first_of(card_source::kFood, 0, true)});
        }
    } else if (larder_ != nullptr && larder_->enabled_for(castro_)) {
        for (const LarderHouse& h : larder_->houses(castro_)) {
            if (h.reaches_harvest() || h.members.empty()) continue;
            const PersonId head = house_head(h.members.front());
            items.push_back({card_icon::kFood, fill(card_phrase(card_phrase::kTodoFood), {{"casa", plain_name(head != kNobody ? head : h.house)}}), 0});
            break;
        }
    }
    // 2. The next assembly, with what is to decide for it.
    if (assembly_ != nullptr) {
        const std::int64_t next = assembly_->next_assembly_day(world_, today);
        if (next == today + 1) {
            std::size_t things = 0;
            for (const Card& c : queue) {
                things += c.source == card_source::kProposal || c.source == card_source::kGoal ? 1U : 0U;
                things += c.source == card_source::kAssembly ? c.subject : 0U;  // the proposals it opens
            }
            std::string text = card_phrase(card_phrase::kTodoAssemblyTomorrow);
            if (things > 0) text += ", " + fill(card_phrase(card_phrase::kTodoThings), {{"n", std::to_string(things)}});
            std::uint64_t key = first_of(card_source::kAssembly, 0, true);
            if (key == 0) key = first_of(card_source::kProposal, 0, true);
            items.push_back({card_icon::kAssembly, text, key != 0 ? key : first_of(card_source::kGoal, 0, true)});
        } else if (next > today) {
            items.push_back({card_icon::kAssembly,
                             fill(card_phrase(card_phrase::kTodoAssemblyDay), {{"dia", day_words(world_.config().start_year, next)}}),
                             first_of(card_source::kGoal, 0, true)});
        }
    }
    // 3. The roofs before winter (the count of the goal of the roof).
    if (prestige_ != nullptr && prestige_->castro(castro_) != nullptr) {
        const GoalProgress g = prestige_->goal_progress(world_, castro_, goal_code::kRoof);
        if (g.target > 0 && g.now < g.target && g.deadline >= today) {
            items.push_back({card_icon::kHut,
                             fill(card_phrase(card_phrase::kTodoRoof),
                                  {{"hechas", std::to_string(g.now)}, {"casas", std::to_string(g.target)}, {"plazo", goal_deadline_words(g)}}),
                             first_of(card_source::kProposal, order_kind::kRoofOrField, false)});
        }
    }
    // 4. The woodpile, as the header says it when it is short.
    if (const std::string wood = wood_bar(); !wood.empty()) items.push_back({card_icon::kWood, wood.substr(0, wood.find('\n')), 0});
    if (items.size() > 3) items.resize(3);
    return items;
}

void TextGame::show_one_card(const Card& c, const Card* fold, std::ostream& out) const {
    out << "\n" << upper(c.title) << " · " << card_phrase(c.stops ? card_phrase::kStops : card_phrase::kRuns) << "\n";
    if (!c.situation.empty()) out << c.situation << "\n";
    if (!c.chips.empty()) {
        out << " ";
        // P1804: the chips of a proposal are the probe of one option; the text says which (its number).
        for (std::size_t i = 0; i < c.options.size(); ++i) {
            if (!c.options[i].chips.empty() && c.options[i].chips.size() == c.chips.size() &&
                c.options[i].chips.front().text == c.chips.front().text && c.options[i].chips.back().text == c.chips.back().text) {
                out << " para " << i + 1 << "):";
                break;
            }
        }
        for (const CardChip& chip : c.chips) out << " [" << chip.text << "]";
        out << "\n";
    }
    for (std::size_t i = 0; i < c.options.size(); ++i) {
        const CardOption& o = c.options[i];
        out << "  " << i + 1 << ") " << o.verb << ": " << (o.possible || o.why_not != o.then ? o.then : card_phrase(card_phrase::kCannot));
        if (o.is_default) out << " (" << card_phrase(card_phrase::kDefault) << ")";
        if (!o.possible) out << (o.why_not != o.then ? " (" + card_phrase(card_phrase::kCannot) + ": " : std::string(" (")) << o.why_not << ")";
        out << "\n";
    }
    // P1804: «Insistir», the small link inside an option (in Unreal, on hover; not counted in TJ1).
    std::string insist;
    for (std::size_t i = 0; i < c.options.size(); ++i) {
        if (!c.options[i].insist.empty()) insist += std::string(insist.empty() ? "" : ", ") + "«" + std::to_string(i + 1) + " insistir»";
    }
    // P1815: the folded card in one line, its buttons numbered after these (P1814: T4.2 has no «lo que harán»).
    if (fold != nullptr) {
        out << "  " << fold->title << ":";
        for (std::size_t i = 0; i < fold->options.size(); ++i) {
            const CardOption& o = fold->options[i];
            out << (i == 0 ? " " : " · ") << c.options.size() + i + 1 << ") " << o.verb << ": " << o.then;
            if (o.is_default) out << " (" << card_phrase(card_phrase::kDefault) << ")";
        }
        out << "\n";
    }
    if (!c.if_not.empty()) out << card_phrase(card_phrase::kIfNot) << " " << c.if_not << "\n";
    if (!insist.empty()) {
        out << fill(card_phrase(card_phrase::kInsistHint),
                    {{"verbo", card_phrase(card_phrase::kInsist)}, {"que", card_phrase(card_phrase::kInsistThen)}, {"ordenes", insist}})
            << "\n";
    }
}

void TextGame::show_card_queue(std::ostream& out, bool with_todo) const {
    const std::vector<Card> queue = cards();
    if (with_todo) {
        const std::vector<TodoItem> items = todo();
        if (!items.empty()) {
            out << card_phrase(card_phrase::kTodo) << ": ";
            for (std::size_t i = 0; i < items.size(); ++i) out << (i == 0 ? "" : " · ") << items[i].text;
            out << "\n";
        }
    }
    if (queue.empty()) {
        out << card_phrase(card_phrase::kNone) << "\n";
        return;
    }
    const Card& c = queue.front();
    const Card* fold = queue.size() > 1 && queue[1].folded && queue[1].parent == c.key ? &queue[1] : nullptr;
    show_one_card(c, fold, out);
    // P1803: at most 3 in sight, the open one and two waiting; the rest, «y N más». A folded card is inside its own.
    std::vector<const Card*> waiting;
    for (std::size_t i = 1; i < queue.size(); ++i) {
        if (!(queue[i].folded && i >= 1 && queue[i - 1].key == queue[i].parent)) waiting.push_back(&queue[i]);
    }
    if (!waiting.empty()) {
        std::string list;
        for (std::size_t i = 0; i < waiting.size() && i < 2; ++i) list += (i == 0 ? "" : " · ") + waiting[i]->title;
        if (waiting.size() > 2) list += " · " + fill(card_phrase(card_phrase::kQueueMore), {{"n", std::to_string(waiting.size() - 2)}});
        out << fill(card_phrase(card_phrase::kQueue), {{"lista", list}}) << "\n";
    }
    out << card_phrase(card_phrase::kHint) << "\n";
}

bool TextGame::choose_card(std::uint64_t key, std::size_t option, std::ostream& out, bool insist) {
    last_choice_ok_ = false;
    const std::uint64_t today = static_cast<std::uint64_t>(world_.days_elapsed());
    cards_done_.erase(std::remove_if(cards_done_.begin(), cards_done_.end(), [&](std::uint64_t k) { return (k >> 32) != today; }),
                      cards_done_.end());
    cards_open_.erase(std::remove_if(cards_open_.begin(), cards_open_.end(), [&](const CardOpen& o) { return (o.key >> 32) != today; }),
                      cards_open_.end());
    const std::vector<Card> queue = cards();
    const auto card = std::find_if(queue.begin(), queue.end(), [&](const Card& c) { return c.key == key; });
    if (card == queue.end()) {
        out << card_phrase(card_phrase::kGone) << "\n";
        return false;
    }
    if (option > card->options.size() && option >= 1) {
        // P1815: the buttons of the card folded inside this one come after its own.
        const auto fold = std::next(card);
        if (fold != queue.end() && fold->folded && fold->parent == key && option <= card->options.size() + fold->options.size()) {
            const std::uint64_t inner = fold->key;
            const std::size_t at = option - card->options.size();
            return choose_card(inner, at, out, insist);
        }
    }
    if (option < 1 || option > card->options.size()) {
        out << fill(card_phrase(card_phrase::kOption), {{"n", std::to_string(card->options.size())}}) << "\n";
        return false;
    }
    const CardOption& o = card->options[option - 1];
    if (!o.possible) {
        out << capital(card_phrase(card_phrase::kCannot)) << ": " << o.why_not << ".\n";
        return false;
    }
    if (insist && o.insist.empty()) {
        out << card_phrase(card_phrase::kNoInsist) << "\n";
        return false;
    }
    // A step (P1816) or the move of a hut (T1.3) is closed by its default: back to the card it came from.
    const bool closes = card->source == card_source::kStep || card->source == card_source::kSiteMove || card->source == card_source::kErrandList;
    if (!o.command.empty()) {
        // Una vida answers by its decisions of the day, El común by orders.
        const auto mark = [&]() {
            std::uint64_t h = recorded_.size();
            for (const OrderRequest& r : decisions_) {
                h = h * 1000003U + r.kind;
                for (const std::int64_t q : r.params) h = h * 1000003U + static_cast<std::uint64_t>(q);
            }
            return h * 31U + decisions_.size();
        };
        const std::uint64_t before = mark();
        const std::string command = insist ? o.insist : o.command;  // the queue is rebuilt by execute
        execute(command, out);
        if (mark() == before) return false;  // the command said why (P686)
        cards_done_.push_back(key);
    } else if (o.opens) {
        cards_open_.push_back({o.opens_key != 0 ? o.opens_key : key, o.opens_arg});
    } else if (closes && card_opened(key) != nullptr) {
        out << card_phrase(card_phrase::kBack) << "\n";
        for (auto it = cards_open_.rbegin(); it != cards_open_.rend(); ++it) {
            if (it->key == key) {
                cards_open_.erase(std::next(it).base());
                break;
            }
        }
    } else {
        out << card_phrase(card_phrase::kLeft) << "\n";
        cards_done_.push_back(key);
    }
    last_choice_ok_ = true;
    return true;
}

// «1»…«9» (the open card), «porque» / «detalle» (its long text), «tarjetas» (the queue) and
// «tarjeta <clave> <n.º>» (any card of the queue by its key: galsim_game_choose).
void TextGame::card_command(std::string_view command, std::span<const std::string_view> rest, std::ostream& out) {
    if (command == "tarjetas") {
        show_card_queue(out, true);
        return;
    }
    if (command == "tarjeta") {
        std::uint64_t key = 0;
        std::size_t option = 0;
        const bool insist = rest.size() == 3 && rest[2] == "insistir";
        bool ok = (rest.size() == 2 || insist) && !rest[0].empty() && !rest[1].empty();
        for (std::size_t w = 0; ok && w < 2; ++w) {
            for (const char ch : rest[w]) {
                if (ch < '0' || ch > '9') ok = false;
            }
        }
        if (ok && rest[0].size() <= 19 && rest[1].size() <= 2) {
            for (const char ch : rest[0]) key = key * 10 + static_cast<std::uint64_t>(ch - '0');
            for (const char ch : rest[1]) option = option * 10 + static_cast<std::size_t>(ch - '0');
        } else {
            ok = false;
        }
        if (!ok) {
            out << card_phrase(card_phrase::kGone) << "\n";
            last_choice_ok_ = false;
            return;
        }
        if (choose_card(key, option, out, insist)) show_card_queue(out, false);
        return;
    }
    const std::vector<Card> queue = cards();
    if (queue.empty()) {
        out << card_phrase(card_phrase::kNone) << "\n";
        last_choice_ok_ = false;
        return;
    }
    if (command == "porque" || command == "detalle") {
        out << queue.front().why;
        return;
    }
    const auto option = static_cast<std::size_t>(command[0] - '0');
    const bool insist = rest.size() == 1 && rest[0] == "insistir";
    if (!rest.empty() && !insist) {
        out << fill(card_phrase(card_phrase::kOption), {{"n", std::to_string(queue.front().options.size())}}) << "\n";
        last_choice_ok_ = false;
        return;
    }
    if (choose_card(queue.front().key, option, out, insist)) show_card_queue(out, false);
}

}  // namespace galsim::text
