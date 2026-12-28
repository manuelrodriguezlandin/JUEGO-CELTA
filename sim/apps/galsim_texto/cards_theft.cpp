// ADR 0099, third part: the cards of the theft of tonight (T4.1–T4.3, decision 0098; in Una vida,
// the theft she leads, P1100) and of the errands (T5.1–T5.3, P1817), with Iria's phrases
// (tarjetas-frases.md §4–§5) in data/tarjetas.json. As every card, a view of the text: its
// figures and names come from the stop itself (the same previews, reach and strength as «Lo
// que arriesga cada opción»), its «¿Por qué?» is the stop as the text writes it, and each
// option carries the text's command («perseguir ya», «encuentro pelear», «mandar 12»…).

#include <algorithm>
#include <cstdint>
#include <initializer_list>
#include <optional>
#include <span>
#include <ostream>
#include <sstream>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "galsim/assembly.hpp"
#include "galsim/calendar.hpp"
#include "galsim/conflicts.hpp"
#include "galsim/neighbours.hpp"
#include "galsim/orders.hpp"
#include "galsim/prestige.hpp"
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

std::string lower(std::string text) {
    if (!text.empty() && text[0] >= 'A' && text[0] <= 'Z') text[0] = static_cast<char>(text[0] - 'A' + 'a');
    return text;
}

// «cinco», «una» (people: «Juntar a cinco», «irían dos»); «uno» in «con uno más».
std::string number_word(std::size_t n, bool masculine = false) {
    static constexpr const char* kWords[] = {"cero", "una", "dos", "tres", "cuatro", "cinco", "seis",
                                             "siete", "ocho", "nueve", "diez", "once", "doce"};
    if (n == 1 && masculine) return "uno";
    if (n <= 12) return kWords[n];
    return std::to_string(n);
}

// «de la vega del río», as zones_text names a site after «el campo».
std::string of(const std::string& name) { return name.rfind("el ", 0) == 0 ? "del " + name.substr(3) : "de " + name; }

}  // namespace

// ---- T4: the theft of tonight.

void TextGame::add_theft_cards(std::vector<Card>& out) const {
    if (!war_on() || conflicts_ == nullptr || neighbours_ == nullptr) return;
    const std::vector<const Chase*> chases = stop_chases(true);
    if (chases.empty()) return;
    const bool several = chases.size() > 1;
    const std::int64_t tomorrow = world_.days_elapsed() + 1;
    std::ostringstream why;
    show_theft_stop(why);
    bool first = true;
    for (const Chase* c : chases) {
        // The chase as the orders already given for tomorrow leave it (the same preview as the stop).
        Chase decided = *c;
        for (const Order& o : world_.orders().all()) {
            if (o.status != OrderStatus::kPending || o.day != tomorrow || o.kind != order_kind::kChase) continue;
            if (o.target != c->house && (several || o.target != 0)) continue;
            decided = conflicts_->preview(world_, *c, static_cast<std::uint8_t>(o.params[0]), static_cast<std::uint8_t>(o.params[1]));
        }
        add_chase_cards(out, *c, decided, world_, *conflicts_, first, several, false, true, why.str());
        first = false;
    }
}

// In Una vida, the theft she leads while it can be decided (P1100): the same cards in the first
// person, with her decisions of the day (the text keeps printing the stop; the cards are Unreal's).
void TextGame::add_lead_cards(std::vector<Card>& out) const {
    const LeadStop s = lead_stop();
    if (s.chase == nullptr || neighbours_ == nullptr) return;
    std::ostringstream why;
    lead_stop_text(s, why);
    add_chase_cards(out, *s.chase, decided_chase(*s.chase), *s.world, *s.conflicts, true, false, true, s.night, why.str());
}

void TextGame::add_chase_cards(std::vector<Card>& out, const Chase& c, const Chase& decided, const World& w, const ConflictSystem& cs,
                               bool first, bool several, bool you, bool night, const std::string& why) const {
    const std::int64_t tomorrow = c.theft_day + 1;
    // What was already said for this chase: the orders for tomorrow (El común) or her decisions (Una vida).
    const auto said = [&](std::uint32_t kind, int which) {
        const auto drop = [](std::int64_t p0) { return p0 == chase_code::kLetRun || p0 == chase_code::kGoAfter; };
        const auto fits = [&](std::uint32_t k, std::uint32_t target, std::int64_t p0) {
            if (k != kind || (target != c.house && (several || target != 0))) return false;
            return which == 0 || (which == 1 && !drop(p0)) || (which == 2 && drop(p0));
        };
        if (you) {
            return std::any_of(decisions_.begin(), decisions_.end(),
                               [&](const OrderRequest& r) { return r.day == tomorrow && fits(r.kind, r.target, r.params[0]); });
        }
        const std::span<const Order> all = world_.orders().all();
        return std::any_of(all.begin(), all.end(), [&](const Order& o) {
            return o.status == OrderStatus::kPending && o.day == tomorrow && fits(o.kind, o.target, o.params[0]);
        });
    };
    const ChaseCardWords words = chase_card_words(c, cs, w);
    const std::string number = several ? std::to_string(chase_number(c)) + " " : std::string();
    const std::uint32_t subject = c.house & 0xFFFFFFU;
    // The fourth word of the situation: where the trail goes, as the stop says it.
    std::string trail;
    switch (words.how) {
        case theft_code::kHowRain: trail = card_phrase(card_phrase::kTrailRain); break;
        case theft_code::kHowRiver: trail = card_phrase(card_phrase::kTrailRiver); break;
        case theft_code::kHowNoTrail: trail = card_phrase(card_phrase::kTrailNobody); break;
        default: {
            // Two of them: «hacia los del paso o los del norte» (the stop's «o hacia», one word less).
            std::string towards = words.towards;
            if (const std::size_t at = towards.find(" o hacia "); at != std::string::npos) towards.replace(at, 9, " o ");
            trail = fill(card_phrase(card_phrase::kTrailTowards), {{"vecino", towards}});
            break;
        }
    }
    const std::uint64_t key = card_key(card_source::kTheft, subject);
    Card one;
    one.key = key;
    one.source = card_source::kTheft;
    one.stops = true;
    one.subject = subject;
    one.title = card_phrase(you ? (night ? card_phrase::kTheftTitle : card_phrase::kTheftLastNightTitle)
                                : (first ? card_phrase::kTheftTitle : card_phrase::kTheftOtherTitle));
    one.why = why;
    if (!c.can) {
        // T4.1f: nothing to decide, a loss to see.
        if (card_done(key)) return;
        one.type = card_type::kKnow;
        one.situation = fill(card_phrase(card_phrase::kTheftNoneSituation), {{"lo", words.heads}, {"casa", words.house}});
        CardOption ok;
        ok.verb = card_phrase(card_phrase::kTheftUnderstood);
        ok.then = card_phrase(card_phrase::kTheftLeaveThen);
        ok.is_default = true;
        one.options = {ok};
        out.push_back(std::move(one));
        return;
    }
    one.type = card_type::kChoose;
    const PersonId robbed_head = house_head(c.house) != kNobody ? house_head(c.house) : c.house;
    if (c.heard) {
        one.situation = fill(card_phrase(you && !night ? card_phrase::kTheftLastNightHeard : card_phrase::kTheftHeard),
                             {{"lo", words.heads}, {"cabeza", plain_name(robbed_head)}});
    } else {
        one.situation = fill(card_phrase(you && !night ? card_phrase::kTheftLastNight : card_phrase::kTheftSituation),
                             {{"lo", words.heads}, {"cabeza", plain_name(robbed_head)}, {"huellas", trail}});
    }
    // Who leads: «si no decides» names them (TJ1, P1818); the chip only when the one given cannot (T4.1h), and in Una vida.
    const PersonId given = cs.given_leader(w);
    if (you) {
        one.chips.push_back({card_icon::kDanger, card_phrase(card_phrase::kTheftYouLead)});
    } else if (given != kNobody && given != c.leader && c.leader != kNobody) {
        one.chips.push_back({card_icon::kDanger, fill(card_phrase(card_phrase::kTheftLeadsNot),
                                                      {{"persona", plain_name(c.leader)}, {"otra", plain_name(given)}})});
    }
    // «Lo que arriesga cada opción», short (Iria §4.0): «seguramente» when nobody heard it.
    const auto strength = [&](const Chase& p) {
        const std::string s = card_phrase(static_cast<std::uint16_t>(card_phrase::kStrength0 + strength_step(cs.strength_of(p))));
        return c.heard ? s : fill(card_phrase(card_phrase::kTheftSurely), {{"fuerza", s}});
    };
    const auto risk = [&](CardOption& o, const Chase& p) {
        if (!p.can || p.members.size() < 2) {
            o.possible = false;
            o.reason = card_reason::kTooFew;
            o.why_not = card_phrase(card_phrase::kTheftTooFew);
            o.then = o.why_not;
            return;
        }
        const std::uint8_t step = reach_step(cs.reach_of(p));
        const std::uint16_t reach = you && step <= 2 ? static_cast<std::uint16_t>(card_phrase::kReachYou0 + step)
                                                     : static_cast<std::uint16_t>(card_phrase::kReach0 + step);
        o.then = card_phrase(reach) + "; " + strength(p);
    };
    const bool stays = c.mode == chase_code::kLeave || c.members.size() < 2;
    CardOption now;
    now.verb = card_phrase(card_phrase::kTheftNow);
    risk(now, cs.preview(w, c, chase_code::kNow, 0));
    now.command = "perseguir " + number + "ya";
    now.is_default = !stays && c.mode == chase_code::kNow;
    const Chase gather_preview = cs.preview(w, c, chase_code::kGather, 0);
    CardOption gather;
    gather.verb = fill(card_phrase(card_phrase::kTheftGather), {{"n", number_word(gather_preview.members.size())}});
    risk(gather, gather_preview);
    gather.command = "perseguir " + number + "juntar";
    gather.is_default = !stays && c.mode == chase_code::kGather;
    CardOption leave;
    leave.verb = card_phrase(card_phrase::kTheftLeave);
    leave.then = card_phrase(you ? card_phrase::kTheftLeaveYouThen : card_phrase::kTheftLeaveThen);
    leave.command = "perseguir " + number + "dejar";
    leave.is_default = stays;
    for (CardOption* o : {&now, &gather, &leave}) {
        if (o->is_default) o->command.clear();  // «lo que harán» gives no order
    }
    one.options = {now, gather, leave};
    const std::string leader = plain_name(c.leader);
    if (stays) {
        one.if_not = you ? card_phrase(card_phrase::kTheftIfNotYouStay) : fill(card_phrase(card_phrase::kTheftIfNotNobody), {{"persona", leader}});
    } else if (c.mode == chase_code::kNow) {
        const std::string when = c.heard ? (night ? "esta noche" : "de noche, en cuanto se oyó") : "al alba";
        const std::string more = number_word(c.members.size() - 1, true);
        one.if_not = you ? fill(card_phrase(card_phrase::kTheftIfNotYouGo), {{"cuando", when}, {"n", more}})
                         : fill(card_phrase(card_phrase::kTheftIfNotGoes), {{"persona", leader}, {"cuando", when}, {"n", more}});
    } else {
        const std::string when = c.delay >= 2 ? "por la tarde" : "a media mañana";
        const std::string all = number_word(c.members.size());
        one.if_not = you ? fill(card_phrase(card_phrase::kTheftIfNotYouGather), {{"cuando", when}, {"n", all}})
                         : fill(card_phrase(card_phrase::kTheftIfNotGathers), {{"persona", leader}, {"cuando", when}, {"n", all}});
    }
    if (!card_done(key) && !said(order_kind::kChase, 0)) out.push_back(one);
    // T4.2 and T4.3: only if someone goes (as the stop's orders leave it).
    if (decided.mode == chase_code::kLeave || decided.members.size() < 2) return;
    const bool near = !talk_closed(c, cs, w);
    const std::uint64_t met_key = card_key(card_source::kTheftMet, subject);
    if (!card_done(met_key) && !said(order_kind::kEncounter, 1)) {
        Card met;
        met.key = met_key;
        met.source = card_source::kTheftMet;
        met.type = card_type::kChoose;
        met.stops = true;
        met.subject = subject;
        met.no_default = true;  // P1814: the one who leads decides when they see them
        met.title = card_phrase(card_phrase::kMetTitle);
        met.situation = near ? card_phrase(card_phrase::kMetSituation) : fill(card_phrase(card_phrase::kMetFar), {{"vecino", words.neighbour}});
        met.chips.push_back({card_icon::kPeople, fill(card_phrase(you ? card_phrase::kMetYouGo : card_phrase::kMetGo),
                                                      {{"n", number_word(decided.members.size())}})});
        met.chips.push_back({card_icon::kDanger, strength(decided)});
        if (!you && decided.leader != kNobody) {
            // P1814: the character of who leads, the same as the stop's (ConflictSystem::character).
            const std::uint8_t character = cs.character(w, decided.leader);
            const bool woman = w.people().all()[decided.leader - 1].sex == Sex::Female;
            if (character == 1 || character == 2) {
                const std::uint16_t word = character == 2 ? card_phrase::kMetPrudent : woman ? card_phrase::kMetBoldShe : card_phrase::kMetBold;
                met.chips.push_back({card_icon::kTrust, card_phrase(word)});  // who it is, in «si no decides»
            }
        }
        const auto option = [&](std::uint16_t verb, std::uint16_t then, const char* word) {
            CardOption o;
            o.verb = card_phrase(verb);
            o.then = card_phrase(then);
            o.command = "encuentro " + number + word;
            return o;
        };
        CardOption talk = option(card_phrase::kMetTalk, card_phrase::kMetTalkThen, "hablar");
        if (!near) {
            talk.possible = false;
            talk.reason = card_reason::kFar;
            talk.why_not = card_phrase(card_phrase::kMetTalkFar);
            talk.then = talk.why_not;
        }
        met.options = {option(card_phrase::kMetFight, card_phrase::kMetFightThen, "pelear"), talk,
                       option(card_phrase::kMetScare, card_phrase::kMetScareThen, "asustar"),
                       option(card_phrase::kMetBack, card_phrase::kMetBackThen, "dejar")};
        met.if_not = you ? card_phrase(card_phrase::kMetIfNotYou)
                         : fill(card_phrase(card_phrase::kMetIfNot), {{"persona", plain_name(decided.leader)}});
        met.why = why;
        out.push_back(std::move(met));
    }
    const std::uint64_t drop_key = card_key(card_source::kTheftDrop, subject);
    if (card_done(drop_key) || said(order_kind::kEncounter, 2)) return;
    // P1815: folded inside T4.2; it does not stop the time again.
    Card drop;
    drop.key = drop_key;
    drop.source = card_source::kTheftDrop;
    drop.type = card_type::kChoose;
    drop.subject = subject;
    drop.folded = true;
    drop.parent = met_key;
    drop.title = card_phrase(card_phrase::kDropTitle);
    drop.situation = card_phrase(card_phrase::kDropSituation);
    CardOption let;
    let.verb = card_phrase(card_phrase::kDropLet);
    let.then = card_phrase(card_phrase::kDropLetThen);
    let.is_default = true;
    CardOption after;
    after.verb = card_phrase(card_phrase::kDropAfter);
    after.then = card_phrase(card_phrase::kDropAfterThen);
    after.command = "encuentro " + number + "ir-tras-ellos";
    drop.options = {let, after};
    drop.if_not = card_phrase(card_phrase::kDropIfNot);
    drop.why = why;
    out.push_back(std::move(drop));
}

// ---- T5: the errands and the fields.

// T5.2 and T5.3: the «no» of today to an errand or to a field (they do not stop the time, P1803).
void TextGame::add_errand_cards(std::vector<Card>& out) const {
    if (zones_ == nullptr || agenda_ == nullptr || !agenda_->enabled()) return;
    const ZonesData& d = zones_->data();
    const std::int64_t today = world_.days_elapsed();
    const std::span<const Person> all = world_.people().all();
    const auto pending = [&](std::uint32_t kind, const auto& match) {
        for (const Order& o : world_.orders().all()) {
            if (o.status == OrderStatus::kPending && o.day == today + 1 && o.kind == kind && match(o)) return true;
        }
        return false;
    };
    const CastroPrestige* cp = prestige_ != nullptr ? prestige_->castro(castro_) : nullptr;
    const std::int32_t have = cp != nullptr ? std::max(0, prestige_->available(world_, castro_) - pending_command_spend()) : 0;
    std::vector<Event> events;
    for (const Event& e : world_.events().between(today, today)) {
        if (e.kind == event_kind::kErrandAnswer || e.kind == event_kind::kZoneOffered) events.push_back(e);
    }
    for (const Event& e : events) {
        if (e.kind == event_kind::kErrandAnswer) {
            const auto id = static_cast<PersonId>(e.subject);
            const auto errand = static_cast<std::uint8_t>(e.object & 0xFF);
            const auto place = static_cast<std::uint8_t>((e.object >> 8) & 0xFF);
            const auto days = static_cast<std::int64_t>(e.object >> 16);
            const auto answer = static_cast<std::uint8_t>(e.value & 0xFF);
            const auto reason = static_cast<std::uint8_t>((e.value >> 8) & 0xFF);
            if (answer != zone_code::kNo || id == kNobody || id > all.size() || errand >= d.errands.size() ||
                place >= agenda_->data().places.size()) {
                continue;
            }
            const std::uint64_t key = card_key(card_source::kErrandNo, id);
            if (card_done(key) || pending(order_kind::kCommandErrand, [&](const Order& o) { return o.target == id; }) ||
                pending(order_kind::kErrand, [&](const Order& o) { return o.params[0] == errand && o.params[1] == place && o.params[2] == days; })) {
                continue;
            }
            const bool woman = all[id - 1].sex == Sex::Female;
            const ZonePlace* zp = d.place(place);
            const std::string task = lower(d.errands[errand].name) + " " +
                                     (zp != nullptr ? zp->in : "en " + lower(agenda_->data().places[place].name));
            const std::string place_word = zp != nullptr && !zp->words.empty() ? zp->words.front() : agenda_->data().places[place].id;
            Card c;
            c.key = key;
            c.source = card_source::kErrandNo;
            c.type = card_type::kChoose;
            c.subject = id;
            c.title = fill(card_phrase(card_phrase::kErrandNoTitle), {{"persona", plain_name(id)}});
            c.situation = fill(card_phrase(card_phrase::kErrandNoSituation), {{"tarea", task}, {"razon", errand_no_words(d, errand, reason, woman)}});
            if (reason == zone_code::kRather && assembly_ != nullptr) {
                // «No lo veo» says why: the trust of the house, as the parte says it (zone_event_line).
                const std::optional<std::int32_t> trust = assembly_->trust_of(id);
                const AssemblyParams& ap = assembly_->data().params;
                const std::uint16_t phrase = !trust                    ? card_phrase::kTrustNone
                                             : *trust >= ap.trust_much  ? card_phrase::kTrustMuch
                                             : *trust >= ap.trust_enough ? card_phrase::kTrustEnough
                                             : *trust >= ap.trust_little ? card_phrase::kTrustLittle
                                                                         : card_phrase::kTrustNo;
                c.situation += " " + card_phrase(phrase);
            }
            if (cp != nullptr) c.chips.push_back({card_icon::kPrestige, fill(card_phrase(card_phrase::kErrandPrestige), {{"n", std::to_string(have)}})});
            CardOption leave;
            leave.verb = card_phrase(card_phrase::kTheftLeave);
            leave.then = card_phrase(card_phrase::kErrandLeaveThen);
            leave.is_default = true;
            CardOption other;
            const PersonId next = refusal_other(id, errand, place);
            other.verb = fill(card_phrase(card_phrase::kErrandOther), {{"otra", next != kNobody ? plain_name(next) : std::string("otro")}});
            if (next != kNobody) {
                other.then = card_phrase(card_phrase::kErrandOtherThen);
                other.command = "encargo " + std::to_string(next) + " " + d.errands[errand].id + " " + place_word + " " + std::to_string(days);
            } else {
                other.possible = false;
                other.reason = card_reason::kNobodyElse;
                other.why_not = card_phrase(card_phrase::kErrandNobodyElse);
                other.then = other.why_not;
            }
            c.options = {leave, other};
            if (cp != nullptr) {
                // P1817 (T5.2e): «Mandar» always in sight; in grey with why when it cannot.
                CardOption command;
                command.verb = card_phrase(woman ? card_phrase::kErrandCommandHer : card_phrase::kErrandCommandHim);
                const std::int32_t price = prestige_->command_price(world_, id, reason);
                command.then = fill(card_phrase(card_phrase::kErrandCommandThen), {{"n", std::to_string(std::max(0, price))}});
                const auto grey = [&](std::uint8_t why, std::string words) {
                    command.possible = false;
                    command.reason = why;
                    command.why_not = std::move(words);
                };
                if (price < 0) {
                    grey(card_reason::kNotCommanded, card_phrase(card_phrase::kErrandNotCommanded));
                    command.then = command.why_not;
                } else if (cp->rank < prestige_code::kListened) {
                    grey(card_reason::kNoRank, card_phrase(card_phrase::kErrandHeard));
                } else if (have < price) {
                    grey(card_reason::kNoPrestige, fill(card_phrase(card_phrase::kErrandNoPrestige), {{"n", std::to_string(have)}}));
                } else {
                    command.command = "mandar " + std::to_string(id);
                }
                c.options.push_back(std::move(command));
            }
            c.if_not = card_phrase(card_phrase::kErrandIfNot);
            c.why = format_date_es(world_.date()) + ": " + zone_event_line(e) + "\n";
            out.push_back(std::move(c));
            continue;
        }
        // T5.3: the «no» to a field, while the field is still free.
        const Zone* z = zones_->zone(static_cast<ZoneId>(e.subject));
        const auto refused = static_cast<PersonId>(e.object);
        const auto answer = static_cast<std::uint8_t>(e.value & 0xFF);
        const auto reason = static_cast<std::uint8_t>((e.value >> 8) & 0xFF);
        if (z == nullptr || !z->open || z->owner != kNobody || answer == zone_code::kYes || refused == kNobody || refused > all.size()) continue;
        const ZoneId zid = z->id;
        const std::uint64_t key = card_key(card_source::kFieldNo, zid);
        const auto same_zone = [&](const Order& o) { return o.target == zid; };
        if (card_done(key) || pending(order_kind::kZoneOffer, same_zone) || pending(order_kind::kZoneRemove, same_zone)) continue;
        const PersonId head = house_head(refused) != kNobody ? house_head(refused) : refused;
        Card c;
        c.key = key;
        c.source = card_source::kFieldNo;
        c.type = card_type::kChoose;
        c.subject = zid;
        c.title = fill(card_phrase(card_phrase::kFieldTitle), {{"cabeza", plain_name(head)}});
        const std::string why_no = reason == zone_code::kFar ? card_phrase(card_phrase::kFieldFar)
                                                             : "«" + zone_reason_words(reason, all[refused - 1].sex == Sex::Female) + "»";
        c.situation = fill(card_phrase(card_phrase::kFieldSituation), {{"razon", why_no}});
        c.chips.push_back({card_icon::kZone, fill(card_phrase(card_phrase::kFieldChip), {{"sitio", of(d.sites[z->site].name)}})});
        CardOption leave;
        leave.verb = card_phrase(card_phrase::kTheftLeave);
        leave.then = card_phrase(card_phrase::kFieldLeaveThen);
        leave.is_default = true;
        CardOption offer;
        const PersonId next = zones_->house_to_offer(world_, *z, refused);
        if (next != kNobody) {
            // The name typed finds the person, or the number when it is not unique (field_offer_hint).
            const PersonId next_head = house_head(next) != kNobody ? house_head(next) : next;
            const bool unique = find_people(plain_name(next_head)).size() == 1;
            offer.verb = fill(card_phrase(card_phrase::kFieldOffer), {{"otra", plain_name(next_head)}});
            offer.then = card_phrase(card_phrase::kFieldOfferThen);
            offer.command = "zona ofrecer " + std::to_string(zid) + " " + (unique ? plain_name(next_head) : std::to_string(next));
        } else {
            offer.verb = fill(card_phrase(card_phrase::kFieldOffer), {{"otra", std::string("otra casa")}});
            offer.possible = false;
            offer.reason = card_reason::kNobodyElse;
            offer.why_not = card_phrase(card_phrase::kFieldNobody);
            offer.then = offer.why_not;
        }
        CardOption remove;
        remove.verb = card_phrase(card_phrase::kFieldRemove);
        remove.then = card_phrase(card_phrase::kFieldRemoveThen);
        remove.command = "zona quitar " + std::to_string(zid);
        c.options = {leave, offer, remove};
        c.if_not = card_phrase(card_phrase::kFieldIfNot);
        c.why = format_date_es(world_.date()) + ": " + zone_event_line(e) + "\n";
        out.push_back(std::move(c));
    }
}

bool TextGame::open_errand_card(std::uint8_t errand, std::uint8_t place, std::int64_t days, std::ostream& out) {
    if (vida() || led_ != kNobody || !card_data_ || errand >= 16 || place >= 64 || days < 1 || days >= 64) return false;
    const std::uint32_t subject = errand | static_cast<std::uint32_t>(place) << 4 | static_cast<std::uint32_t>(days) << 10;
    const std::uint64_t key = card_key(card_source::kErrandAsk, subject);
    const std::uint64_t today = static_cast<std::uint64_t>(world_.days_elapsed());
    cards_done_.erase(std::remove_if(cards_done_.begin(), cards_done_.end(),
                                     [&](std::uint64_t k) { return (k >> 32) != today || ((k >> 24) & 0xFF) == card_source::kErrandAsk ||
                                                                   ((k >> 24) & 0xFF) == card_source::kErrandList; }),
                      cards_done_.end());
    cards_open_.erase(std::remove_if(cards_open_.begin(), cards_open_.end(),
                                     [&](const CardOpen& o) { return (o.key >> 32) != today || ((o.key >> 24) & 0xFF) == card_source::kErrandAsk ||
                                                                     ((o.key >> 24) & 0xFF) == card_source::kErrandList; }),
                      cards_open_.end());
    cards_open_.push_back({key, 0});
    if (!options_.cards) return false;  // the card is in the queue for who draws it (galsim_game_cards); the text is the long one
    const std::vector<Card> queue = cards();
    for (std::size_t i = 0; i < queue.size(); ++i) {
        if (queue[i].key != key) continue;
        out << "\n";
        show_one_card(queue[i], nullptr, out);
        // Another card comes first (one that stops the time): this one is chosen by its key.
        if (i > 0) out << "«tarjeta " << key << " <n.º>» elige en ella.\n";
        return true;
    }
    return false;
}

// T5.1: «¿A quién se lo pides?», opened by «encargo <qué> <lugar> <días>» (in Unreal, from the person
// or the zone); «Otra persona» opens the list in steps of at most 4 buttons (P1816).
void TextGame::add_errand_ask_cards(std::vector<Card>& out) const {
    if (zones_ == nullptr || agenda_ == nullptr || !agenda_->enabled()) return;
    const ZonesData& d = zones_->data();
    const std::int64_t today = world_.days_elapsed();
    for (const CardOpen& open : cards_open_) {
        if (((open.key >> 24) & 0xFF) != card_source::kErrandAsk || static_cast<std::int64_t>(open.key >> 32) != today || card_done(open.key)) continue;
        const auto subject = static_cast<std::uint32_t>(open.key & 0xFFFFU);
        const auto errand = static_cast<std::uint8_t>(subject & 0xF);
        const auto place = static_cast<std::uint8_t>((subject >> 4) & 0x3F);
        const std::int64_t days = (subject >> 10) & 0x3F;
        if (errand >= d.errands.size() || place >= agenda_->data().places.size()) continue;
        bool asked = false;
        for (const Order& o : world_.orders().all()) {
            asked = asked || (o.status == OrderStatus::kPending && o.day == today + 1 && o.kind == order_kind::kErrand &&
                              o.params[0] == errand && o.params[1] == place && o.params[2] == days);
        }
        if (asked) continue;
        const ZonePlace* zp = d.place(place);
        const std::string task = lower(d.errands[errand].name) + " " + (zp != nullptr ? zp->in : "en " + lower(agenda_->data().places[place].name));
        const std::string place_word = zp != nullptr && !zp->words.empty() ? zp->words.front() : agenda_->data().places[place].id;
        // Who could go (show_errand_who): those without a sure «no» first, by how much their house listens.
        std::vector<std::pair<std::int32_t, PersonId>> open_people;
        std::vector<std::pair<PersonId, std::uint8_t>> grey_people;
        for (const PersonId id : world_.people().living()) {
            const Person& p = world_.people().all()[id - 1];
            const std::int64_t age = People::age_years(p, today);
            if (p.home != castro_ || age < d.errands[errand].min_age || age > d.params.errand_max_age) continue;
            const std::uint8_t no = zones_->foreseen_no(world_, id, errand, place);
            if (no == zone_code::kOk) {
                open_people.emplace_back(assembly_ != nullptr ? assembly_->trust_of(id).value_or(50) : 50, id);
            } else {
                grey_people.emplace_back(id, no);
            }
        }
        std::stable_sort(open_people.begin(), open_people.end(), [](const auto& a, const auto& b) { return a.first > b.first; });
        const auto ask = [&](PersonId id, std::int32_t trust) {
            CardOption o;
            o.verb = fill(card_phrase(card_phrase::kAskTo), {{"persona", plain_name(id)}});
            o.then = fill(card_phrase(card_phrase::kAskToThen),
                          {{"palabra", assembly_ != nullptr ? std::string(assembly_->data().trust_word(trust)) : std::string("bastante")}});
            o.command = "encargo " + std::to_string(id) + " " + d.errands[errand].id + " " + place_word + " " + std::to_string(days);
            return o;
        };
        std::ostringstream why;
        why << capital(task) << ", " << days << (days == 1 ? " día" : " días") << ":\n";  // what the card asks
        show_errand_who(errand, place, why);
        // The list, the deepest page open.
        const std::uint64_t list_base = card_key(card_source::kErrandList, subject);
        std::uint32_t page = 0;
        for (const CardOpen& o : cards_open_) {
            if ((o.key & ~std::uint64_t{0xFF0000}) == list_base && !card_done(o.key)) page = std::max(page, static_cast<std::uint32_t>((o.key >> 16) & 0xFF));
        }
        if (page > 0) {
            Card l;
            l.key = list_base | static_cast<std::uint64_t>(page) << 16;
            l.source = card_source::kErrandList;
            l.type = card_type::kChoose;
            l.subject = subject | page << 16;
            l.title = card_phrase(card_phrase::kListTitle);
            l.situation = fill(card_phrase(card_phrase::kListSituation), {{"tarea", capital(task)}, {"n", std::to_string(days)}});
            std::vector<CardOption> people;
            for (std::size_t i = 2; i < open_people.size(); ++i) people.push_back(ask(open_people[i].second, open_people[i].first));
            for (const auto& [id, no] : grey_people) {
                CardOption o;
                o.verb = fill(card_phrase(card_phrase::kAskTo), {{"persona", plain_name(id)}});
                o.possible = false;
                o.reason = card_reason::kSureNo;
                o.why_not = "«" + errand_no_words(d, errand, no, world_.people().all()[id - 1].sex == Sex::Female) + "»";
                o.then = o.why_not;
                people.push_back(std::move(o));
            }
            const std::size_t from = static_cast<std::size_t>(page - 1) * 2;
            const std::size_t left = people.size() > from ? people.size() - from : 0;
            // Two people a page (a grey one says its «no», up to nine words: TJ1), and «Ver más» for the rest.
            const std::size_t shown = left <= 2 ? left : 2;
            for (std::size_t i = 0; i < shown; ++i) l.options.push_back(people[from + i]);
            if (left > 2 && page < 0xFF) {
                CardOption more;
                more.verb = card_phrase(card_phrase::kStepMore);
                more.then = card_phrase(card_phrase::kStepMoreThen);
                more.opens = true;
                more.opens_key = list_base | static_cast<std::uint64_t>(page + 1) << 16;
                l.options.push_back(std::move(more));
            }
            CardOption back;
            back.verb = card_phrase(card_phrase::kStepBack);
            back.then = card_phrase(card_phrase::kListBackThen);
            back.is_default = true;
            l.options.push_back(std::move(back));
            l.if_not = card_phrase(card_phrase::kAskIfNot);
            l.why = why.str();
            out.push_back(std::move(l));
            continue;
        }
        Card c;
        c.key = open.key;
        c.source = card_source::kErrandAsk;
        c.type = card_type::kChoose;
        c.subject = subject;
        c.title = card_phrase(card_phrase::kAskTitle);
        c.situation = fill(card_phrase(card_phrase::kAskSituation), {{"tarea", capital(task)}, {"n", std::to_string(days)}});
        for (std::size_t i = 0; i < open_people.size() && i < 2; ++i) c.options.push_back(ask(open_people[i].second, open_people[i].first));
        if (open_people.size() > 2 || !grey_people.empty()) {
            CardOption other;
            other.verb = card_phrase(card_phrase::kAskOther);
            other.then = card_phrase(card_phrase::kAskOtherThen);
            other.opens = true;
            other.opens_key = list_base | std::uint64_t{1} << 16;
            c.options.push_back(std::move(other));
        }
        CardOption none;
        none.verb = card_phrase(card_phrase::kAskNone);
        none.then = card_phrase(card_phrase::kAskNoneThen);
        none.is_default = true;
        c.options.push_back(std::move(none));
        c.if_not = card_phrase(card_phrase::kAskIfNot);
        c.why = why.str();
        out.push_back(std::move(c));
    }
}

}  // namespace galsim::text
