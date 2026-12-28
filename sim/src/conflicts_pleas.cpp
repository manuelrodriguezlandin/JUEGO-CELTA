// Mediar y zanjar los pleitos de dentro (ADR 0104; dominar-el-castro.md §3.3-§3.6,
// P1837-P1840): the orders 820 and 824 of El común on a dispute inside (scale A).
//
// - 820 «Mediar» (any rank; M1 or M2; once a conflict and moment): the step due
//   is drawn that same evening with the weights of mediating (the castro's rank
//   on the peace of the moment drawn, mediar_pelea on the fight and the break;
//   razon_* with a side). Closed in peace: +mediar_prestigio_bien; else
//   -mediar_prestigio_mal (cause 6), recorded that evening and applied by the
//   prestige the next morning (plea_on). Giving the reason (from «Te escuchan»)
//   costs the other house razon_confianza_min-max of trust (razon_confianza_testigos
//   with witnesses) and, to the house pointed at with witnesses, razon_error_prestigio
//   (cause 10), the same day.
// - 824 «Zanjar» (from «Te siguen»; once a conflict): each house accepts or not
//   by its trust (zanjar_confianza_*, zanjar_negativa_*), drawn when the order
//   applies; both accept: the price (zanjar_precio_*, cause 5) and the conflict
//   closes «zanjado» that evening with its arrangement; one refuses: half the
//   price, -zanjar_confianza_negativa of its trust and the next moment that day.
//
// Nobody writes in another system: the prestige reads plea_trust() the same day
// and the events 48 of a mediation the next morning; the agenda reads meetings().

#include <algorithm>
#include <cstdint>
#include <vector>

#include "galsim/agenda.hpp"
#include "galsim/assembly.hpp"
#include "galsim/conflicts.hpp"
#include "galsim/event_kinds.hpp"
#include "galsim/life.hpp"
#include "galsim/orders.hpp"
#include "galsim/prestige.hpp"

namespace galsim {

namespace {

constexpr std::uint64_t kStreamTag = 0x434E464C00000000ULL;  // "CNFL"
constexpr std::uint64_t kPurposeStep = 2;   // a moment of a conflict on a day (as conflicts.cpp)
constexpr std::uint64_t kPurposePlea = 20;  // a settlement or a side: (conflict, day)

std::uint64_t stream_key(std::uint64_t purpose, std::uint64_t a, std::uint64_t b) {
    return hash_mix(hash_mix(hash_mix(kStreamTag, purpose), a), b);
}

bool peace(std::uint8_t outcome) {
    using namespace conflict_code;
    return outcome == kFadeAway || outcome == kAgreement || outcome == kCompensation || outcome == kOath;
}

}  // namespace

const PleaAct* ConflictSystem::plea_in(std::uint32_t conflict, std::uint8_t moment) const noexcept {
    for (const PleaAct& a : pleas_) {
        if (a.conflict == conflict && a.moment == moment) return &a;
    }
    return nullptr;
}

bool ConflictSystem::settled_once(std::uint32_t conflict) const noexcept {
    return std::any_of(pleas_.begin(), pleas_.end(),
                       [conflict](const PleaAct& a) { return a.conflict == conflict && a.what == plea_code::kSettle; });
}

std::int32_t ConflictSystem::settle_price(const Conflict& c) const noexcept {
    const ConflictParams& p = data_.params;
    switch (c.weight) {
        case 0:
        case 1: return p.settle_price_light;
        case 2: return p.settle_price_medium;
        case 3: return p.settle_price_grave;
        default: return p.settle_price_life;
    }
}

std::int32_t ConflictSystem::plea_trust_of(const World& world, PersonId member) const {
    if (assembly_ == nullptr) return -1;
    const std::vector<PersonId> members = members_of(world, member);
    if (members.empty()) return -1;
    const PersonId head = assembly_->head_of(world, members, world.days_elapsed());
    if (head == kNobody) return -1;
    return assembly_->house_trust(world, head, members);
}

std::array<Fixed, 2> ConflictSystem::settle_refusal(const World& world, const Conflict& c) const {
    const ConflictParams& p = data_.params;
    std::array<Fixed, 2> out{};
    const std::array<PersonId, 2> parts{c.house, c.accused};
    for (std::size_t i = 0; i < parts.size(); ++i) {
        const std::int32_t t = plea_trust_of(world, parts[i]);
        out[i] = t < 0 || t >= p.settle_trust_accept ? Fixed::zero() : t >= p.settle_trust_hard ? p.settle_refuse_medium : p.settle_refuse_hard;
    }
    return out;
}

PersonId ConflictSystem::plea_host(const World& world, const Conflict& c) const {
    if (food_ == nullptr || assembly_ == nullptr) return kNobody;
    const std::int64_t today = world.days_elapsed();
    const std::vector<PersonId> a = members_of(world, c.house);
    const std::vector<PersonId> b = members_of(world, c.accused);
    const auto in = [](const std::vector<PersonId>& v, PersonId q) { return std::find(v.begin(), v.end(), q) != v.end(); };
    const std::span<const Person> all = world.people().all();
    PersonId best = kNobody;
    std::int32_t best_trust = -1;
    for (const HouseFood& h : food_->houses(world, settlement_)) {
        if (h.members.empty() || in(a, h.members.front()) || in(b, h.members.front())) continue;
        bool party = false;
        for (const PersonId q : h.members) party = party || in(a, q) || in(b, q);
        if (party) continue;
        const PersonId head = assembly_->head_of(world, h.members, today);
        if (head == kNobody || head > all.size()) continue;
        const std::int32_t trust = assembly_->house_trust(world, head, h.members);
        const bool better = best == kNobody || all[head - 1].birth_day < all[best - 1].birth_day ||
                            (all[head - 1].birth_day == all[best - 1].birth_day &&
                             (trust > best_trust || (trust == best_trust && head < best)));
        if (better) {
            best = head;
            best_trust = trust;
        }
    }
    return best;
}

std::uint8_t ConflictSystem::plea_block(const World& world, const Conflict& c, std::uint8_t what, std::uint8_t how,
                                        std::int32_t spent, bool for_tomorrow) const {
    using namespace plea_code;
    if (!enabled_ || !c.open() || !c.inside() || !c.ours_complain) return kNoDispute;
    if (prestige_ == nullptr || !prestige_->enabled_for(settlement_)) return kNoCommand;
    const std::uint8_t rank = prestige_->rank(settlement_);
    if (what == kMediate) {
        if (how > kSideAccused) return kArrangement;
        if (c.moment != conflict_value::kM1 && c.moment != conflict_value::kM2) return kMoment;
        if (plea_in(c.id, c.moment) != nullptr) return kDone;
        if (how != kSideNone && rank < prestige_code::kListened) return kRank;
    } else {
        if (how > kArrangePardon) return kArrangement;
        if (how == kArrangeBoundary && c.cause != conflict_code::kCauseBorders) return kArrangement;
        if (how == kArrangePardon && c.weight > 2) return kArrangement;
        if (settled_once(c.id) || plea_in(c.id, c.moment) != nullptr) return kDone;
        if (rank < prestige_code::kFollowed) return kRank;
        if (prestige_->can_spend(world, settlement_, settle_price(c) + std::max(0, spent), prestige_code::kFollowed) !=
            order_reason::kNone) {
            return kPrestige;
        }
    }
    // The first day of the mourning of one of the two houses (the day after a death): tomorrow.
    if (agenda_ != nullptr) {
        const std::int64_t death_day = world.days_elapsed() - (for_tomorrow ? 0 : 1);
        std::vector<PersonId> members = members_of(world, c.house);
        const std::vector<PersonId> other = members_of(world, c.accused);
        members.insert(members.end(), other.begin(), other.end());
        for (const Event& e : world.events().between(death_day, death_day)) {
            if (e.kind != event_kind::kDeath || e.subject == kNobody) continue;
            const PersonId dead_house = agenda_->household_of(static_cast<PersonId>(e.subject));
            if (dead_house == kNobody) continue;
            for (const PersonId q : members) {
                if (agenda_->household_of(q) == dead_house) return kMourning;
            }
        }
    }
    return kCan;
}

std::array<Fixed, conflict_code::kOutcomes> ConflictSystem::mediated(const World& world, const Conflict& c, std::uint8_t side,
                                                                     Fixed* quelled) const {
    using namespace conflict_code;
    const ConflictParams& p = data_.params;
    Fixed q = Fixed::zero();
    std::array<Fixed, kOutcomes> w = weights(world, c, &q);
    const std::uint8_t rank = prestige_ != nullptr ? prestige_->rank(settlement_) : prestige_code::kHeard;
    const Fixed factor = rank >= prestige_code::kCommand    ? p.mediate_command
                         : rank >= prestige_code::kFollowed ? p.mediate_followed
                         : rank >= prestige_code::kListened ? p.mediate_listened
                                                             : p.mediate_heard;
    // The peace of the moment drawn (dominar-el-castro.md §3.3): the agreement of M1, the compensation of M2.
    if (c.moment == conflict_value::kM1) w[kAgreement] = w[kAgreement] * factor;
    if (c.moment == conflict_value::kM2) w[kCompensation] = w[kCompensation] * factor;
    w[kFight] = w[kFight] * p.mediate_fight;
    w[kBreak] = w[kBreak] * p.mediate_fight;
    if (side == plea_code::kSideComplainant) w[kCompensation] = w[kCompensation] * p.side_complainant_compensation;
    if (side == plea_code::kSideAccused) {
        w[kFadeAway] = w[kFadeAway] * p.side_accused_peace;
        q = q * p.side_accused_peace;
        w[kAgreement] = w[kAgreement] * p.side_accused_peace;
        w[kCompensation] = w[kCompensation] * p.side_accused_compensation;
    }
    if (quelled != nullptr) *quelled = q;
    return w;
}

std::array<Fixed, conflict_code::kOutcomes> ConflictSystem::mediated_weights(const World& world, const Conflict& c,
                                                                             std::uint8_t side) const {
    return mediated(world, c, side, nullptr);
}

std::vector<ConflictSystem::PleaMeeting> ConflictSystem::meetings(std::int64_t day) const {
    std::vector<PleaMeeting> out;
    for (const PleaAct& a : pleas_) {
        if (a.day != day) continue;
        const Conflict* c = get(a.conflict);
        if (c == nullptr) continue;
        out.push_back(PleaMeeting{a.conflict, a.host, c->house, c->accused});
    }
    return out;
}

bool ConflictSystem::plea_on(std::int64_t day) const noexcept {
    return std::any_of(pleas_.begin(), pleas_.end(),
                       [day](const PleaAct& a) { return a.day == day && a.what == plea_code::kMediate; });
}

OrderResult ConflictSystem::on_plea(World& world, const Order& order) {
    using namespace plea_code;
    if (!enabled_) return OrderResult::rejected(order_reason::kNotPossible);
    if (life_ != nullptr && life_->mode() == play_mode::kLife) return OrderResult::rejected(order_reason::kNotInMode);
    const std::array<std::int64_t, kOrderParams>& q = order.params;
    if (q[0] < 0 || q[0] > 2 || q[1] != 0 || q[2] != 0 || q[3] != 0) return OrderResult::rejected(order_reason::kInvalidParams);
    Conflict* c = order.target >= 1 && order.target <= conflicts_.size() ? &conflicts_[order.target - 1] : nullptr;
    if (c == nullptr) return OrderResult::rejected(order_reason::kInvalidTarget);
    const std::uint8_t what = order.kind == order_kind::kMediate ? kMediate : kSettle;
    const auto how = static_cast<std::uint8_t>(q[0]);
    const std::uint8_t block = plea_block(world, *c, what, how);
    if (block == kNoDispute) return OrderResult::rejected(c->open() ? order_reason::kInvalidTarget : order_reason::kClosed);
    if (block == kArrangement) return OrderResult::rejected(order_reason::kInvalidParams);
    if (block != kCan) return OrderResult::rejected(order_reason::kNotPossible);
    const std::int64_t today = world.days_elapsed();
    if (plea_trust_day_ != today) {
        plea_trust_.clear();
        plea_trust_day_ = today;
    }
    const ConflictParams& p = data_.params;
    Rng rng = world.stream(stream_key(kPurposePlea, c->id, static_cast<std::uint64_t>(today)));
    PleaAct act;
    act.conflict = c->id;
    act.day = today;
    act.what = what;
    act.how = how;
    act.moment = c->moment;
    act.rank = prestige_->rank(settlement_);
    act.host = plea_host(world, *c);
    const auto member = [&](PersonId house) {
        const std::vector<PersonId> m = members_of(world, house);
        return m.empty() ? kNobody : m.front();
    };
    if (what == kMediate) {
        if (how != kSideNone) {
            // The other house hears of it (P1838): razon_confianza_min-max, or _testigos with witnesses.
            const PersonId other = member(how == kSideComplainant ? c->accused : c->house);
            act.trust = c->witnesses ? p.side_trust_witnesses
                                     : static_cast<std::int32_t>(rng.uniform_int(p.side_trust_min, std::max(p.side_trust_min, p.side_trust_max)));
            act.lost = other;
            if (other != kNobody && act.trust > 0) {
                plea_trust_.push_back(PleaTrust{other, -act.trust, event_kind::trust_cause::kSidedAgainst});
            }
            if (how == kSideAccused && c->witnesses && p.side_wrong_prestige > 0) {
                // Everybody saw it: you are taken for partial (cause 10).
                world.record_event(event_kind::kPrestigeSpent, settlement_, c->id,
                                   event_kind::prestige_value(p.side_wrong_prestige, prestige_code::kEmptyWords));
                act.prestige -= p.side_wrong_prestige;
            }
        }
    } else {
        const std::array<Fixed, 2> refuse = settle_refusal(world, *c);
        const bool refused_a = rng.chance(refuse[0]);
        const bool refused_b = rng.chance(refuse[1]);
        const std::int32_t price = settle_price(*c);
        std::int32_t paid = price;
        if (refused_a || refused_b) {
            act.result = refused_a ? kRefusedA : kRefusedB;
            paid = static_cast<std::int32_t>((Fixed::from_int(price) * p.settle_paid_if_refused).round_int());
            act.lost = member(refused_a ? c->house : c->accused);
            act.trust = p.settle_trust_refused;
            if (act.lost != kNobody && act.trust > 0) {
                plea_trust_.push_back(PleaTrust{act.lost, -act.trust, event_kind::trust_cause::kSettleRefused});
            }
        } else {
            act.result = kSettled;
        }
        if (paid > 0) {
            world.record_event(event_kind::kPrestigeSpent, settlement_, c->id, event_kind::prestige_value(paid, prestige_code::kSettle));
        }
        act.prestige -= paid;
    }
    pleas_.push_back(act);
    return OrderResult::applied();
}

void ConflictSystem::next_moment(World& world, Conflict& c) {
    const ConflictParams& p = data_.params;
    const std::int64_t today = world.days_elapsed();
    if (c.moment == conflict_value::kM3) {
        step(world, c);  // the last moment: drawn now
        return;
    }
    Rng rng = world.stream(stream_key(kPurposeStep, c.id, static_cast<std::uint64_t>(today)));
    if (c.moment == conflict_value::kM1) {
        c.moment = conflict_value::kM2;
        c.due = today + rng.uniform_int(p.m2_days_min, p.m2_days_max);
    } else {
        c.moment = conflict_value::kM3;
        c.due = today + rng.uniform_int(p.m3_days_min, p.m3_days_max);
    }
    world.record_event(event_kind::kConflictStep, c.id, c.moment, c.due);
}

// The evening of the day an order 820 or 824 applied (before the steps due).
void ConflictSystem::resolve_pleas(World& world) {
    using namespace plea_code;
    const std::int64_t today = world.days_elapsed();
    const ConflictParams& p = data_.params;
    for (PleaAct& a : pleas_) {
        if (a.day != today || a.result == kPeace || a.result == kFailed) continue;
        Conflict& c = conflicts_[a.conflict - 1];
        if (a.what == kMediate) {
            if (c.open()) step(world, c, &a.how);
            const bool won = !c.open() && peace(c.outcome);
            a.result = won ? kPeace : kFailed;
            const std::int32_t change = won ? p.mediate_prestige_won : -p.mediate_prestige_lost;
            if (change != 0) {
                world.record_event(event_kind::kPrestigeSpent, settlement_, c.id, event_kind::prestige_value(-change, prestige_code::kMediate));
            }
            a.prestige += change;
        }
        world.record_event(event_kind::kIntervention, c.id, a.host,
                           intervention_value(a.what, a.how, a.result, a.moment, a.prestige, -a.trust));
        if (a.what == kSettle && c.open()) {
            if (a.result == kSettled) {
                settling_ = a.how;
                close(world, c, conflict_code::kSettled);
                settling_ = kArrangeCompensate;
            } else {
                next_moment(world, c);
            }
        }
    }
}

}  // namespace galsim
