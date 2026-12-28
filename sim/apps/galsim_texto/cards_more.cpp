// The decision cards, second part (decision 0098, ADR 0099 «Segunda parte»): the probe of
// the assembly in the chips (P1804), the second step of a proposal with more than a letter
// or more than four options (P1816), «no salió» with «Imponer» (T2.20), and the food: a house
// that does not reach the harvest (T3.1), the seed that is missing (T3.2) and, in Una vida,
// «os piden comida» (T3.3). As the first part, a view of the text: the figures and names come
// from the core and the text's own functions, the fixed words from data/tarjetas.json, the
// «¿Por qué?» is the long text of today and every option carries the text's command.

#include <algorithm>
#include <cstdint>
#include <initializer_list>
#include <ostream>
#include <span>
#include <sstream>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "galsim/assembly.hpp"
#include "galsim/calendar.hpp"
#include "galsim/conflict_data.hpp"
#include "galsim/food.hpp"
#include "galsim/larder.hpp"
#include "galsim/life.hpp"
#include "galsim/mountain.hpp"
#include "galsim/neighbours.hpp"
#include "galsim/orders.hpp"
#include "galsim/outside.hpp"
#include "galsim/prestige.hpp"
#include "galsim/trade.hpp"
#include "galsim/zones.hpp"
#include "text_game.hpp"

namespace galsim::text {

namespace {

std::string fill(std::string text, std::initializer_list<std::pair<std::string_view, std::string>> holes) {
    for (const auto& [name, value] : holes) {
        const std::string hole = "{" + std::string(name) + "}";
        for (std::size_t at = text.find(hole); at != std::string::npos; at = text.find(hole, at + value.size())) {
            text.replace(at, hole.size(), value);
        }
    }
    return text;
}

std::string capital(std::string text) {
    if (!text.empty() && text[0] >= 'a' && text[0] <= 'z') text[0] = static_cast<char>(text[0] - 'a' + 'A');
    return text;
}

std::vector<std::string> split(std::string_view line) {
    std::vector<std::string> words;
    std::string word;
    for (const char c : line) {
        if (c == ' ') {
            if (!word.empty()) words.push_back(word);
            word.clear();
        } else {
            word += c;
        }
    }
    if (!word.empty()) words.push_back(word);
    return words;
}

constexpr const char* kCropWord[food_code::kCrops] = {"escanda", "cebada", "mijo", "panizo", "habas"};
constexpr const char* kMonths[12] = {"enero", "febrero", "marzo",      "abril",   "mayo",      "junio",
                                     "julio", "agosto",  "septiembre", "octubre", "noviembre", "diciembre"};

// «a finales de julio», as the larder says a day (§15.5).
std::string month_part(const World& world, std::int64_t day) {
    const std::int32_t doy = date_from_days(world.config().start_year, day).day_of_year;
    const std::int32_t d = day_of_month(doy);
    return std::string(d <= 10 ? "a primeros de " : d <= 20 ? "a mediados de " : "a finales de ") + kMonths[month_of(doy)];
}

// The weeks of «prestar» and «abrir-reserva» when none is said (debts_text.cpp), said in days (Iria, §0.1 4).
constexpr std::int64_t kLendWeeks = 4;

// A step's key: subject = kind | stage << 12 | page << 16 (P1816).
constexpr std::uint32_t step_subject(std::uint32_t kind, std::uint32_t stage, std::uint32_t page) noexcept {
    return (kind & 0xFFFU) | (stage << 12) | (page << 16);
}

}  // namespace

OrderRequest TextGame::card_request(const Proposal& p, const ProposalOption& o, std::span<const std::int64_t> extra, bool insist) const {
    // As «proponer» builds it (TextGame::propose).
    OrderRequest request;
    request.day = assembly_->next_assembly_day(world_, world_.days_elapsed());
    request.kind = p.kind;
    request.target = castro_;
    for (std::size_t i = 0; i < p.params.size(); ++i) {
        request.params[i] = p.params[i].neighbour ? static_cast<std::int64_t>(mother_) : o.params[i];
    }
    if (p.kind == order_kind::kBurnShared && extra.size() >= 2) {
        request.params[0] = extra[0];
        request.params[1] = extra[1];
    }
    if (p.kind == order_kind::kGiveOut && extra.size() >= 2) {
        request.params[1] = extra[0];
        request.params[2] = extra[1];
    }
    request.params[kOrderParams - 1] = insist ? 1 : 0;
    return request;
}

// What the probe lets you know (P99): the outlook and the houses for, against and that doubt
// (those that say nothing count with these: you do not know).
TextGame::CardProbe TextGame::card_probe(const Proposal& p, const ProposalOption& o, std::span<const std::int64_t> extra) const {
    CardProbe c;
    if (assembly_ == nullptr) return c;
    const OrderRequest request = card_request(p, o, extra);
    if (request.day < 0) return c;
    const AssemblyProbe probe = assembly_->probe(world_, request);
    if (probe.reason != order_reason::kNone && probe.reason != order_reason::kPostponed && probe.reason != order_reason::kDeclined) return c;
    c.ok = true;
    c.outlook = outlook(probe.decision);
    const Fixed band = assembly_->data().params.neutral_band;
    for (const HouseVote& v : probe.decision.votes) {
        if (heard(v, true) == Heard::kNothing) {
            ++c.doubt;
        } else if (v.posture > band) {
            ++c.in_favour;
        } else if (v.posture < -band) {
            ++c.against;
        } else {
            ++c.doubt;
        }
    }
    return c;
}

// P1804: the probe of an option, without asking for it: its chips (the outlook and the count),
// «Insistir» unless it will pass, and its probe house by house added to the card's «¿Por qué?»,
// as «sondear» writes it (the words of its command).
void TextGame::card_option_probe(CardOption& option, const Proposal& p, const ProposalOption& o, std::span<const std::int64_t> extra,
                                 std::string& why) const {
    const CardProbe probe = card_probe(p, o, extra);
    if (!probe.ok) return;
    option.chips.push_back({card_icon::kAssembly, probe.outlook});
    option.chips.push_back({card_icon::kPeople, fill(card_phrase(card_phrase::kProbeCount), {{"a", std::to_string(probe.in_favour)},
                                                                                          {"c", std::to_string(probe.against)},
                                                                                          {"d", std::to_string(probe.doubt)}})});
    if (probe.outlook != "Saldrá") option.insist = option.command + " insistir";
    std::vector<std::string> words = split(option.command);
    if (words.size() < 2) return;
    std::vector<std::string_view> views(words.begin() + 1, words.end());
    std::ostringstream text;
    // `sondear` changes nothing (P99): the same function as typing it.
    const_cast<TextGame*>(this)->propose(std::span<const std::string_view>(views), false, text);
    why += "\n" + std::move(text).str();
}

bool TextGame::proposal_has_step(const Proposal& p) const {
    return p.kind == order_kind::kBurnShared || p.kind == order_kind::kGiveOut;
}

// The second step of a proposal (P1816), `arg` what the first carried: the stretches of a work
// (110: the group), the shared mountain (114: the option) or the neighbour and, for a gift,
// how much (115: the option | neighbour + 1 << 8). Lists longer than the buttons go by pages,
// with «Ver más». Its default, «Volver», goes back to the card it came from.
void TextGame::add_step_cards(std::vector<Card>& out, const Proposal& p, const CardProposal& words, std::uint64_t key,
                              std::uint32_t arg) const {
    const std::uint32_t subject = static_cast<std::uint32_t>(key & 0xFFFFFFU);
    const std::uint32_t stage = (subject >> 12) & 0xFU;
    const std::uint32_t page = (subject >> 16) & 0xFFU;
    const std::size_t group = arg & 0xFFU;
    if (group >= words.options.size()) return;
    const std::int64_t tomorrow = world_.days_elapsed() + 1;
    const AssemblyData& data = assembly_->data();
    std::size_t queued = 0;
    for (const Order& o : world_.orders().all()) {
        queued += o.status == OrderStatus::kPending && o.day == tomorrow && order_kind::is_proposal(o.kind) ? 1U : 0U;
    }
    const bool full = queued >= static_cast<std::size_t>(std::max(0, data.params.proposals_per_assembly));
    Card c;
    c.key = key;
    c.source = card_source::kStep;
    c.type = card_type::kSequence;
    c.stops = true;
    c.subject = p.kind;
    c.if_not = card_phrase(card_phrase::kStepIfNot);
    std::string why = proposal_menu_text(p, tomorrow);
    const CardProposalOption& chosen = words.options[group];
    // The options of the proposal under the chosen one («a» -> a1, a2), and the chosen one itself.
    std::vector<const ProposalOption*> members;
    for (const ProposalOption& po : p.options) {
        if (po.id.compare(0, chosen.id.size(), chosen.id) == 0) members.push_back(&po);
    }
    if (members.empty()) return;
    const auto add_proposal = [&](CardOption o, const ProposalOption& po, std::span<const std::int64_t> extra) {
        card_option_probe(o, p, po, extra, why);
        if (full) {
            o.possible = false;
            o.reason = card_reason::kProposalsFull;
            o.why_not = fill(card_phrase(card_phrase::kProposalFull), {{"n", std::to_string(data.params.proposals_per_assembly)}});
            o.insist.clear();
        }
        c.options.push_back(std::move(o));
    };
    // A list of choices in pages: at most three and «Volver»; with more, two, «Ver más» and «Volver».
    struct Choice {
        CardOption option;
        const ProposalOption* po = nullptr;
        std::vector<std::int64_t> extra;
    };
    const auto paged = [&](std::vector<Choice> list) {
        const std::size_t per = 2;
        const std::size_t from = page * per;
        const bool last = list.size() <= from + 3;
        const std::size_t to = last ? list.size() : from + per;
        for (std::size_t i = from; i < to && i < list.size(); ++i) {
            if (list[i].po != nullptr && !list[i].option.command.empty()) {
                add_proposal(std::move(list[i].option), *list[i].po, list[i].extra);
            } else {
                c.options.push_back(std::move(list[i].option));
            }
        }
        if (!last) {
            CardOption more;
            more.verb = card_phrase(card_phrase::kStepMore);
            more.then = card_phrase(card_phrase::kStepMoreThen);
            more.opens = true;
            more.opens_key = card_key(card_source::kStep, step_subject(p.kind, stage, page + 1));
            more.opens_arg = arg;
            c.options.push_back(std::move(more));
        }
    };
    if (p.kind == order_kind::kGiveOut && stage == 2) {
        // T2.5c: how much, for the gift to the neighbour chosen (three sizes in days of their food, P1791).
        const auto neighbour = static_cast<std::int64_t>(((arg >> 8) & 0xFFU) - 1);
        c.title = card_phrase(card_phrase::kGiftTitle);
        c.situation = card_phrase(card_phrase::kGiftSituation);
        // The grain the castro has most of (what the houses can put; P1792 says why one puts nothing).
        std::size_t crop = 1;
        std::int64_t most = -1;
        if (food_ != nullptr) {
            std::array<std::int64_t, food_code::kCrops> total{};
            for (const HouseFood& h : food_->houses(world_, castro_)) {
                for (std::size_t k = 0; k < food_code::kCrops; ++k) total[k] += h.classes[k];
            }
            for (std::size_t k = 0; k < food_code::kCrops; ++k) {
                if (total[k] > most) {
                    most = total[k];
                    crop = k;
                }
            }
        }
        const auto good = static_cast<std::uint8_t>(crop);
        // A day of their food in kilos of that grain, from the plan of 100 kg (the same count as the probe).
        const FoodSystem::GiveOutPlan probe100 =
            food_->give_out_plan(world_, castro_, outside_code::kGift, neighbour, outside_value::basket(good, 100), tomorrow);
        const std::int64_t per10 = probe100.target_days_x10;  // days x 10 of 100 kg
        const FoodParams& fp = food_->data().params;
        // Little: half the small; some: between the two; much: past the big (§19.4).
        const std::int64_t days_x10[3] = {5 * std::int64_t{fp.gift_days_small}, 5 * (std::int64_t{fp.gift_days_small} + fp.gift_days_big),
                                          10 * std::int64_t{fp.gift_days_big} + 10};
        static constexpr std::uint8_t kVerb[3] = {card_phrase::kGiftLittle, card_phrase::kGiftSome, card_phrase::kGiftMuch};
        std::vector<Choice> list;
        for (std::size_t s = 0; s < 3; ++s) {
            std::int64_t kg = per10 > 0 ? days_x10[s] * 100 / per10 : 0;
            kg = std::max<std::int64_t>(10, (kg + 5) / 10 * 10);
            Choice ch;
            ch.option.verb = card_phrase(kVerb[s]);
            ch.option.then = fill(card_phrase(s == 2 ? card_phrase::kGiftMuchThen : card_phrase::kGiftThen),
                                  {{"kg", std::to_string(kg)}, {"cosa", kCropWord[crop]}});
            ch.option.command = "proponer para_fuera a " + std::to_string(neighbour) + " " + std::to_string(kg) + " " + kCropWord[crop];
            const FoodSystem::GiveOutPlan plan =
                food_->give_out_plan(world_, castro_, outside_code::kGift, neighbour, outside_value::basket(good, kg), tomorrow);
            if (const std::string nobody = give_out_nobody(plan); !nobody.empty()) {
                // In grey, short (TJ1); the sentence of the probe, with its kilos, goes to its «¿Por qué?» (TJ9).
                ch.option.possible = false;
                ch.option.reason = card_reason::kNobodySpare;
                ch.option.why_not = card_phrase(card_phrase::kGiftNobody);
                ch.option.command.clear();
                why += "\n" + ch.option.verb + ": " + nobody + "\n";
                c.options.push_back(std::move(ch.option));
                continue;
            }
            ch.po = members.front();
            ch.extra = {neighbour, outside_value::basket(good, kg)};
            list.push_back(std::move(ch));
        }
        for (Choice& ch : list) add_proposal(std::move(ch.option), *ch.po, ch.extra);
    } else if (p.kind == order_kind::kGiveOut) {
        // T2.5b: which neighbour (the castros that exist this year, not Alto do Castro).
        c.title = card_phrase(card_phrase::kGiveTitle);
        c.situation = card_phrase(card_phrase::kGiveSituation);
        c.type = card_type::kMap;
        std::vector<Choice> list;
        if (neighbours_ != nullptr) {
            const NeighbourData& nd = neighbours_->neighbours();
            for (std::uint8_t n = 0; n < neighbour_code::kCount; ++n) {
                const Neighbour& nb = nd.neighbours[n];
                if (n == neighbour_code::kAltoDoCastro || nb.kind != neighbour_code::kCastro || !neighbours_->exists(world_, n, world_.date().year)) {
                    continue;
                }
                Choice ch;
                const std::size_t comma = nb.map_name.find(',');
                ch.option.verb = comma == std::string::npos ? nb.map_name : nb.map_name.substr(0, comma);
                ch.option.then = nb.speech;
                if (members.front()->params[0] == outside_code::kGift) {
                    ch.option.opens = true;  // then how much
                    ch.option.opens_key = card_key(card_source::kStep, step_subject(p.kind, 2, 0));
                    ch.option.opens_arg = static_cast<std::uint32_t>(group) | (static_cast<std::uint32_t>(n + 1) << 8);
                } else {
                    ch.option.command = "proponer para_fuera " + members.front()->id + " " + nb.id;
                    ch.po = members.front();
                    ch.extra = {n, 0};
                }
                list.push_back(std::move(ch));
            }
        }
        paged(std::move(list));
    } else if (p.kind == order_kind::kBurnShared) {
        // Which shared mountain (114).
        c.title = card_phrase(card_phrase::kBurnTitle);
        c.situation = card_phrase(card_phrase::kBurnSituation);
        std::vector<Choice> list;
        if (mountain_ != nullptr && mountain_->enabled_for(castro_)) {
            const ZonesData& zd = mountain_->zones()->data();
            for (std::size_t s = 0; s < zd.sites.size(); ++s) {
                if (zd.sites[s].shared_with == 0) continue;
                Choice ch;
                ch.option.verb = capital(zd.sites[s].name);
                ch.option.then = chosen.then;  // «el primer día bueno», «este año no; se cierra» (T2.16)
                ch.option.command = "proponer " + p.id + " " + members.front()->id + " " + zd.sites[s].id;
                ch.po = members.front();
                ch.extra = {static_cast<std::int64_t>(s), 0};
                if (!card_probe(p, *members.front(), ch.extra).ok) continue;  // not a mountain this assembly can burn
                list.push_back(std::move(ch));
            }
        }
        paged(std::move(list));
    } else {
        // The stretches of a work (110): «a» -> a1, a2.
        c.title = card_phrase(card_phrase::kWorkTitle);
        c.situation = fill(card_phrase(card_phrase::kWorkSituation), {{"obra", chosen.verb}});
        for (const ProposalOption* po : members) {
            const std::string tail = po->id.substr(chosen.id.size());
            CardOption o;
            o.verb = card_phrase(tail == "2" ? card_phrase::kWorkTwo : card_phrase::kWorkOne);
            // Iria (28-12): the workdays of the stretches (jornadas_por_tramo × stretches), not «la mitad» and «el doble».
            std::int64_t workdays = 0;
            for (const auto& [type, days] : p.workdays_per_stretch) {
                if (type == po->params[0]) workdays = days * po->params[1];
            }
            o.then = fill(card_phrase(tail == "2" ? card_phrase::kWorkTwoThen : card_phrase::kWorkOneThen), {{"n", std::to_string(workdays)}});
            if (workdays > 0) why += "  " + po->text + ": " + std::to_string(workdays) + " jornadas.\n";  // TJ9: the figure in its «¿Por qué?»
            o.command = "proponer " + p.id + " " + po->id;
            if (c.options.size() < 3) add_proposal(std::move(o), *po, {});
        }
    }
    CardOption back;
    back.verb = card_phrase(card_phrase::kStepBack);
    back.then = card_phrase(card_phrase::kStepBackThen);
    back.is_default = true;
    c.options.push_back(std::move(back));
    for (const CardOption& o : c.options) {
        if (o.possible && !o.chips.empty()) {
            c.chips = o.chips;
            break;
        }
    }
    c.why = std::move(why);
    out.push_back(std::move(c));
}

// T2.20: a proposal of yours that did not pass, the day it is told, while it can be imposed
// (AssemblySystem::imposable). «Imponer» in grey with its why without «Mandas» or prestige.
void TextGame::add_not_passed_cards(std::vector<Card>& out) const {
    if (assembly_ == nullptr || prestige_ == nullptr || !card_data_) return;
    const CastroPrestige* cp = prestige_->castro(castro_);
    if (cp == nullptr) return;
    const std::int64_t today = world_.days_elapsed();
    const AssemblyData& data = assembly_->data();
    for (const AssemblyDecision& d : assembly_->decisions()) {
        if (d.day != today || d.order == kNoOrder) continue;
        if (d.outcome != assembly_outcome::kPostponed && d.outcome != assembly_outcome::kDeclined) continue;
        if (assembly_->imposable(world_, d.order) == nullptr || command_pending(order_kind::kImpose, d.order)) continue;
        const std::uint64_t key = card_key(card_source::kNotPassed, d.order);
        if (card_done(key)) continue;
        const Proposal* p = data.find(d.kind);
        if (p == nullptr) continue;
        const CardProposal* words = card_data_->proposal(p->id);
        Card c;
        c.key = key;
        c.source = card_source::kNotPassed;
        c.type = card_type::kChoose;
        c.subject = d.order;
        c.title = card_phrase(card_phrase::kNotPassedTitle);
        c.situation = fill(card_phrase(card_phrase::kNotPassedSituation), {{"propuesta", words != nullptr ? words->title : p->name}});
        std::size_t against = 0;
        for (const HouseVote& v : d.votes) against += v.posture < -data.params.neutral_band ? 1U : 0U;
        c.chips.push_back({card_icon::kPeople, fill(card_phrase(card_phrase::kNotPassedAgainst),
                                                    {{"n", std::to_string(against)}, {"m", std::to_string(d.votes.size())}})});
        const std::int32_t price = prestige_->impose_price(AssemblySystem::against_share(d, data.params.neutral_band));
        const std::int32_t have = std::max(0, prestige_->available(world_, castro_) - pending_command_spend());
        CardOption impose;
        impose.verb = card_phrase(card_phrase::kImpose);
        impose.then = fill(card_phrase(card_phrase::kImposeThen), {{"n", std::to_string(price)}});
        impose.command = "imponer " + std::to_string(d.order);
        if (cp->rank < prestige_code::kCommand) {
            impose.possible = false;
            impose.reason = card_reason::kNoRank;
            impose.why_not = card_phrase(card_phrase::kImposeNoRank);
        } else if (have < price) {
            impose.possible = false;
            impose.reason = card_reason::kNoPrestige;
            impose.why_not = fill(card_phrase(card_phrase::kImposeNoPrestige), {{"n", std::to_string(price)}, {"m", std::to_string(have)}});
        }
        CardOption leave;
        leave.verb = card_phrase(card_phrase::kLeave);
        leave.then = card_phrase(card_phrase::kLeaveThen);
        leave.is_default = true;
        c.options = {impose, leave};
        c.if_not = card_phrase(card_phrase::kNotPassedIfNot);
        // Its «¿Por qué?»: the decision as the report says it, the hint of «imponer» and what it costs.
        std::ostringstream why;
        show_decision(d, why);
        impose_hint(d, why);
        why << "  " << fill(card_phrase(card_phrase::kImposeWhy), {{"n", std::to_string(price)}, {"m", std::to_string(have)}}) << "\n";
        c.why = std::move(why).str();
        out.push_back(std::move(c));
    }
}

// T3.1 and T3.2: the food and seed stops of El común (LifeSystem::food_cuts, the cuts of
// «seguir hasta aviso»), one card each, the day they cut; with the order that passes its checks
// (FoodSystem::lend_suggestion, reserve_possible, as the hint of the cut).
void TextGame::add_food_cards(std::vector<Card>& out) const {
    if (life_ == nullptr || food_ == nullptr || larder_ == nullptr || !food_->enabled_for(castro_) || !larder_->enabled_for(castro_)) return;
    std::vector<TimeCut> cuts;
    life_->food_cuts(world_, castro_, cuts);
    if (cuts.empty()) return;
    const std::int64_t today = world_.days_elapsed();
    const std::vector<HouseFood> hs = food_->houses(world_, castro_);
    const std::span<const LarderHouse> houses = larder_->houses(castro_);
    // An order already given for that house tomorrow (typed or chosen): the card goes.
    const auto ordered = [&](PersonId house, bool seed, std::size_t crop) {
        for (const Order& o : world_.orders().all()) {
            if (o.status != OrderStatus::kPending || o.day != today + 1) continue;
            if (o.kind == order_kind::kAskLend && static_cast<PersonId>(o.params[0]) == house &&
                (seed ? o.params[2] == static_cast<std::int64_t>(crop) + 1 : o.params[2] == 0)) {
                return true;
            }
            if (!seed && o.kind == order_kind::kOpenReserve && static_cast<PersonId>(o.params[0]) == house) return true;
        }
        return false;
    };
    for (const TimeCut& cut : cuts) {
        const auto house = static_cast<PersonId>(cut.who);
        const LarderHouse* h = nullptr;
        for (const LarderHouse& x : houses) h = x.house == house ? &x : h;
        const HouseFood* f = nullptr;
        for (const HouseFood& x : hs) f = x.house == house ? &x : f;
        if (h == nullptr || f == nullptr) continue;
        const PersonId head = house_head(house) != kNobody ? house_head(house) : house;
        std::ostringstream long_text;
        long_text << "(" << cut_words(cut) << ".)\n";
        larder_card(*h, long_text);
        if (cut.kind == cut_code::kFoodLow) {
            const std::uint64_t key = card_key(card_source::kFood, house);
            if (card_done(key) || ordered(house, false, 0)) continue;
            Card c;
            c.key = key;
            c.source = card_source::kFood;
            c.type = card_type::kChoose;
            c.stops = true;
            c.subject = house;
            c.title = fill(card_phrase(card_phrase::kFoodTitle), {{"cabeza", plain_name(head)}});
            const std::int32_t trust = assembly_ != nullptr ? assembly_->trust_of(head).value_or(50) : 50;
            const FoodVerdict v = food_verdict(*h, options_.details ? 100 : trust);
            if (!v.reaches && v.runs_out <= today + 3) {
                c.situation = fill(card_phrase(card_phrase::kFoodHungry),
                                   {{"siega", harvest_words(today)}, {"fecha", month_part(world_, today + h->days_to_harvest)}});
            } else {
                c.situation = fill(card_phrase(card_phrase::kFoodSituation), {{"acaba", food_verdict_words(v)}});
            }
            // P1860: «por el año malo» beside the state when it comes of the harvest of a bad year.
            c.chips.push_back({card_icon::kFood, larder_state_lower(h->state[larder_code::kFood]) +
                                                     (bad_year_now() ? ", " + card_phrase(card_phrase::kFoodBadYear) : std::string())});
            c.chips.push_back({card_icon::kPeople, fill(card_phrase(card_phrase::kFoodPeople), {{"n", std::to_string(h->members.size())}})});
            const PersonId lender = food_->lend_suggestion(world_, castro_, hs, house);
            const std::int64_t days = kLendWeeks * 7;
            CardOption lend;
            if (lender != kNobody) {
                const PersonId lender_head = house_head(lender) != kNobody ? house_head(lender) : lender;
                lend.verb = fill(card_phrase(card_phrase::kFoodLend), {{"cabeza", plain_name(lender_head)}});
                lend.then = fill(card_phrase(card_phrase::kFoodLendThen), {{"n", std::to_string(days)}});
                lend.command = "prestar " + house_typed(lender) + " " + house_typed(house);
                long_text << fill(card_phrase(card_phrase::kFoodWhyLend),
                                  {{"cabeza", plain_name(lender_head)}, {"orden", lend.command}, {"n", std::to_string(days)}})
                          << "\n";
            } else {
                lend.verb = card_phrase(card_phrase::kFoodLendNobody);
                lend.then = card_phrase(card_phrase::kFoodLendNo);
                lend.possible = false;
                lend.reason = card_reason::kNobodySpare;
                lend.why_not = card_phrase(card_phrase::kFoodLendNo);
            }
            CardOption reserve;
            reserve.verb = card_phrase(card_phrase::kFoodReserve);
            const std::int32_t cost = food_->data().params.reserve_cost;
            reserve.then = fill(card_phrase(card_phrase::kFoodReserveThen), {{"n", std::to_string(cost)}});
            std::int64_t kept = 0;
            for (const LarderHouse& x : houses) kept += x.house == house ? 0 : x.reserve;
            const std::int32_t have =
                prestige_ != nullptr && prestige_->castro(castro_) != nullptr ? std::max(0, prestige_->available(world_, castro_) - pending_command_spend()) : -1;
            if (kept <= 0) {
                reserve.possible = false;
                reserve.reason = card_reason::kNoReserve;
                reserve.why_not = card_phrase(card_phrase::kFoodReserveEmpty);
            } else if (have < cost) {
                reserve.possible = false;
                reserve.reason = card_reason::kNoPrestige;
                reserve.why_not = fill(card_phrase(card_phrase::kFoodReserveShort), {{"n", std::to_string(cost)}});
            } else {
                reserve.command = "abrir-reserva " + house_typed(house);
            }
            long_text << fill(card_phrase(card_phrase::kFoodWhyReserve),
                              {{"orden", "abrir-reserva " + house_typed(house)}, {"n", std::to_string(cost)}})
                      << "\n";
            // Without kin in the castro they cannot ask anyone (T3.1e).
            bool kin = false;
            for (const HouseFood& x : hs) kin = kin || (x.house != house && food_->house_bond(world_, x.members, f->members) > 0);
            CardOption wait;
            wait.verb = card_phrase(card_phrase::kFoodWait);
            wait.then = card_phrase(kin ? card_phrase::kFoodWaitThen : card_phrase::kFoodWaitAlone);
            wait.is_default = true;
            c.options = {lend, reserve, wait};
            c.if_not = card_phrase(kin ? card_phrase::kFoodIfNot : card_phrase::kFoodIfNotAlone);
            c.why = std::move(long_text).str();
            out.push_back(std::move(c));
            continue;
        }
        if (cut.kind != cut_code::kSeedLow || cut.detail >= food_code::kCrops) continue;
        const std::size_t crop = cut.detail;
        const std::uint64_t key = card_key(card_source::kSeed, (house & 0x1FFFFFU) | static_cast<std::uint32_t>(crop << 21));
        if (card_done(key) || ordered(house, true, crop)) continue;
        const PersonId lender = food_->lend_suggestion(world_, castro_, hs, house, crop);
        if (lender == kNobody) continue;
        const PersonId lender_head = house_head(lender) != kNobody ? house_head(lender) : lender;
        Card c;
        c.key = key;
        c.source = card_source::kSeed;
        c.type = card_type::kChoose;
        c.stops = true;
        c.subject = static_cast<std::uint32_t>(key & 0xFFFFFFU);
        c.title = fill(card_phrase(card_phrase::kSeedTitle), {{"cultivo", kCropWord[crop]}});
        c.situation = fill(card_phrase(card_phrase::kSeedSituation),
                           {{"casa", "la casa de " + plain_name(head)}, {"cabeza", plain_name(lender_head)}});
        c.chips.push_back({card_icon::kSeed, fill(card_phrase(card_phrase::kSeedChip),
                                                  {{"cultivo", kCropWord[crop]}, {"palabra", larder_state_lower(larder_code::kScarce)}})});
        CardOption lend;
        lend.verb = fill(card_phrase(card_phrase::kSeedLend), {{"cabeza", plain_name(lender_head)}});
        lend.then = fill(card_phrase(card_phrase::kSeedLendThen), {{"cultivo", kCropWord[crop]}});
        lend.command = "prestar " + house_typed(lender) + " " + house_typed(house) + " simiente " + kCropWord[crop];
        CardOption wait;
        wait.verb = card_phrase(card_phrase::kSeedWait);
        wait.then = card_phrase(card_phrase::kSeedWaitThen);
        wait.is_default = true;
        c.options = {lend, wait};
        c.if_not = card_phrase(card_phrase::kSeedIfNot);
        c.why = std::move(long_text).str();
        out.push_back(std::move(c));
    }
}

// T3.3, Una vida: a house asks hers for food (the approach kLend) and she decides (she heads
// it or is the head's partner); her answers are «responder 1–3», the default the half (905 with
// no answer). With a word to the head, or a request of seed, the lines of the text stay as they are.
void TextGame::add_life_lend_card(std::vector<Card>& out) const {
    const LifeSystem::Approach* asked = lend_asked();
    if (asked == nullptr || asked->slot != slot_ || copy_ == nullptr || copy_systems_.food == nullptr) return;
    const FoodSystem::LifeAsk* ask = copy_systems_.food->life_ask(copy_->days_elapsed());
    if (ask == nullptr || !ask->decides || ask->crop != 0xFF) return;
    for (const OrderRequest& r : decisions_) {
        if (r.kind == order_kind::kLifeLendAnswer) return;  // answered
    }
    const std::uint64_t key = card_key(card_source::kLifeLend, asked->who);
    if (card_done(key)) return;
    Card c;
    c.key = key;
    c.source = card_source::kLifeLend;
    c.type = card_type::kChoose;
    c.stops = true;
    c.subject = asked->who;
    c.title = card_phrase(card_phrase::kLifeTitle);
    const PersonId their_head = house_head(asked->who);
    c.situation = fill(card_phrase(card_phrase::kLifeSituation),
                       {{"persona", plain_name(asked->who)}, {"casa", "la casa de " + plain_name(their_head != kNobody ? their_head : asked->who)}});
    if (larder_ != nullptr && larder_->enabled_for(castro_)) {
        for (const LarderHouse& h : larder_->houses(castro_)) {
            if (std::find(h.members.begin(), h.members.end(), led_) == h.members.end()) continue;
            c.chips.push_back({card_icon::kFood, fill(card_phrase(card_phrase::kLifeChip), {{"palabra", larder_state_lower(h.state[larder_code::kFood])}})});
        }
    }
    CardOption all;
    all.verb = card_phrase(card_phrase::kLifeAll);
    all.then = card_phrase(card_phrase::kLifeAllThen);
    all.command = "responder 1";
    CardOption half;
    half.verb = card_phrase(card_phrase::kLifeHalf);
    half.then = card_phrase(card_phrase::kLifeHalfThen);
    half.is_default = true;
    CardOption none;
    none.verb = card_phrase(card_phrase::kLifeNo);
    none.then = card_phrase(card_phrase::kLifeNoThen);
    none.command = "responder 3";
    c.options = {all, half, none};
    c.if_not = card_phrase(card_phrase::kLifeIfNot);
    c.why = lend_words(*asked) + "\n";
    out.push_back(std::move(c));
}

// After a report the card view prints the queue (ADR 0099, second part): on the eve of an
// assembly, when a card stops the time (a food stop, the huts) or a proposal did not pass.
bool TextGame::card_shows_after_report() const {
    if (!options_.cards || vida() || led_ != kNobody) return false;
    const std::vector<Card> queue = cards();
    if (queue.empty()) return false;
    if (assembly_ != nullptr && assembly_->next_assembly_day(world_, world_.days_elapsed()) == world_.days_elapsed() + 1) return true;
    return std::any_of(queue.begin(), queue.end(), [](const Card& c) { return c.stops || c.source == card_source::kNotPassed; });
}

}  // namespace galsim::text
