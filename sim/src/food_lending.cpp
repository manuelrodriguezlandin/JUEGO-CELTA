// Help and debt between kin, E2c-2 of the economy (design docs/diseno/economia.md
// §16.4, P1066-P1074, P1138; ADR 0079). Once a week (the day % 7 == 0) every
// castro with food reviews its debts (paid back, due, forgiven) and then the
// houses short of food ask their kin for grain and beans. Food moves between
// the shares of the houses: the castro's ledger never changes.
//
// Determinism: integers and Fixed only; the only draws come from the stream
// LEND (house that asks or pays back, day); houses in id order.

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

#include "galsim/agenda.hpp"
#include "galsim/assembly.hpp"
#include "galsim/demography.hpp"
#include "galsim/event_kinds.hpp"
#include "galsim/food.hpp"
#include "galsim/kinship.hpp"
#include "galsim/larder.hpp"

namespace galsim {

using namespace food_code;

namespace {

constexpr std::uint64_t kLendStreamTag = 0x4C454E44ULL << 32;  // "LEND"
constexpr std::uint64_t kPurposeAsk = 1;     // (house that asks, day)
constexpr std::uint64_t kPurposeRepay = 2;   // (debt id, day)

std::uint64_t lend_key(std::uint64_t purpose, std::uint64_t a, std::uint64_t b) {
    return hash_mix(hash_mix(hash_mix(kHashSeed, kLendStreamTag | purpose), a), b);
}

bool shares_member(std::span<const PersonId> a, std::span<const PersonId> b) {
    for (const PersonId x : a) {
        if (std::find(b.begin(), b.end(), x) != b.end()) return true;
    }
    return false;
}

}  // namespace

std::uint8_t FoodSystem::house_bond(const World& world, std::span<const PersonId> a, std::span<const PersonId> b) const {
    if (a.empty() || b.empty() || assembly_ == nullptr) return 0;
    const std::int64_t today = world.days_elapsed();
    const PersonId head_a = assembly_->head_of(world, a, today);
    const PersonId head_b = assembly_->head_of(world, b, today);
    if (head_a == kNobody || head_b == kNobody) return 0;
    if (assembly_->related_houses(world, head_a, head_b)) return 1;
    const auto pair_of = [&](PersonId head) {
        return std::array<PersonId, 2>{head, demography_ != nullptr ? demography_->partner_of(head) : kNobody};
    };
    const std::array<PersonId, 2> pa = pair_of(head_a);
    const std::array<PersonId, 2> pb = pair_of(head_b);
    const int generations = data_.params.kin_grade2;
    for (const PersonId x : pa) {
        for (const PersonId y : pb) {
            if (x == kNobody || y == kNobody) continue;
            const std::optional<Kinship> link = kinship(world.people(), x, y, generations);
            if (link && link->up_a + link->up_b <= generations) return 2;
        }
    }
    // P1138: consuegros, a child of one head (or partner) partnered with a
    // child of the other. Only the castro's living people (a few dozen).
    if (demography_ != nullptr) {
        const std::span<const Person> all = world.people().all();
        const SettlementId home = all[a.front() - 1].home;
        const auto child_of = [&](const Person& q, const std::array<PersonId, 2>& parents) {
            return (q.mother != kNobody && (q.mother == parents[0] || q.mother == parents[1])) ||
                   (q.father != kNobody && (q.father == parents[0] || q.father == parents[1]));
        };
        for (const PersonId x : world.people().living()) {
            const Person& q = all[x - 1];
            if (q.home != home || !child_of(q, pa)) continue;
            const PersonId partner = demography_->partner_of(x);
            if (partner != kNobody && partner <= all.size() && child_of(all[partner - 1], pb)) return 2;
        }
    }
    // A loan paid back within lazo_ayuda_anios.
    for (const RepaidBond& r : repaid_) {
        if (today - r.day > static_cast<std::int64_t>(data_.params.bond_years) * kDaysPerYear) continue;
        if ((shares_member(r.a, a) && shares_member(r.b, b)) || (shares_member(r.a, b) && shares_member(r.b, a))) return 2;
    }
    return 0;
}

void FoodSystem::lend_week(World& world, CastroFood& castro, const std::vector<std::vector<PersonId>>& groups,
                           const std::vector<PersonId>& ids) {
    const FoodParams& p = data_.params;
    const std::int64_t today = world.days_elapsed();
    const SettlementId sid = castro.id;
    const std::span<const Person> all = world.people().all();
    const std::size_t n = groups.size();
    if (n == 0) return;

    // What each house has and needs today, and its lo justo and el margen as
    // E1 counts them (§15.3; the donor knows its own exactly).
    std::vector<HouseFood> house(n);
    std::vector<std::int64_t> just(n, 0);
    std::vector<std::int64_t> margin(n, 0);
    const std::int64_t to_harvest = next_harvest_day(world, today) - today;
    const std::int32_t min_days = larder_ != nullptr ? larder_->params.min_food_days : 14;
    const Fixed hysteresis = larder_ != nullptr ? larder_->params.hysteresis : Fixed::lit(0.05);
    const Fixed food_margin = larder_ != nullptr ? larder_->params.food_margin : Fixed::lit(0.25);
    const std::optional<std::array<std::int64_t, 3>> n106 = norm_in_force(order_kind::kHarvestStore, sid, today);
    const std::int64_t reserve_weeks = n106 ? (*n106)[0] : 0;
    for (std::size_t g = 0; g < n; ++g) {
        house[g] = group(world, groups[g], today);
        const std::int64_t need = house[g].need_day;
        const SownFloor floor = sown_floor(world, sid, groups[g], house[g].area_m2, &house[g].heads, nullptr);
        just[g] = std::max(need * to_harvest - floor.kcal - floor.milk - floor.meat, need * min_days);
        margin[g] = just[g] + std::max(food_classes::mul_div(just[g], food_margin.raw(), std::int64_t{1} << Fixed::kFracBits),
                                       reserve_weeks * 7 * need);
    }
    const auto group_of = [&](std::span<const PersonId> members) -> std::size_t {
        for (const PersonId id : members) {
            if (id < 1 || id > all.size() || all[id - 1].is_dead() || all[id - 1].home != sid) continue;
            for (std::size_t g = 0; g < n; ++g) {
                if (std::find(groups[g].begin(), groups[g].end(), id) != groups[g].end()) return g;
            }
        }
        return n;
    };
    // Grain and beans out of a house (its members' shares, in order) into
    // another (its lowest member): what is lent and given back (P1070).
    const auto move = [&](std::size_t from, std::size_t to, std::int64_t amount) {
        food_classes::Classes moved{};
        std::int64_t left = amount;
        for (const PersonId id : groups[from]) {
            if (left <= 0) break;
            Share& s = share(id);
            const std::int64_t taken = food_classes::take_share(s.classes, std::min(left, s.food), kStoreMask, &moved);
            s.food -= taken;
            left -= taken;
        }
        const std::int64_t done = amount - left;
        Share& r = share(groups[to].front());
        r.food += done;
        for (std::size_t k = 0; k < kClasses; ++k) r.classes[k] += moved[k];
        house[from].food -= done;
        house[to].food += done;
        std::size_t main = 0;
        for (std::size_t k = 1; k < kClasses; ++k) main = moved[k] > moved[main] ? k : main;
        return std::pair<std::int64_t, std::uint8_t>{done, static_cast<std::uint8_t>(main)};
    };
    const auto store_of = [&](std::size_t g) {
        std::int64_t sum = 0;
        for (std::size_t k = 0; k < kClasses; ++k) {
            if (((static_cast<unsigned>(kStoreMask) >> k) & 1U) != 0) sum += std::max<std::int64_t>(0, house[g].classes[k]);
        }
        return sum;
    };

    // 1. The debts (P1072-P1073).
    const std::int64_t term = p.loan_term_days;
    std::vector<Debt> kept;
    kept.reserve(debts_.size());
    for (Debt& d : debts_) {
        if (d.settlement != sid) {
            kept.push_back(std::move(d));
            continue;
        }
        const std::size_t b = group_of(d.borrower);
        const std::size_t l = group_of(d.lender);
        if (b == n || l == n || b == l) {
            const std::uint8_t why = b == n ? loan_value::kNobodyLeft : loan_value::kNoHeir;
            world.record_event(event_kind::kDebtForgiven, l == n ? 0U : ids[l], b == n ? d.borrower.front() : ids[b],
                               loan_value::pack(d.left, why));
            continue;
        }
        // What the borrower can give back without going below its lo justo.
        const std::int64_t can = std::min(house[b].food + house[b].acorns - just[b], store_of(b));
        if (can > 0) {
            // P1235: «could pay back» is being able to give it all back.
            if (can >= d.left) d.could = true;
            bool defers = false;
            if (assembly_ != nullptr && assembly_->generosity_of(world, assembly_->head_of(world, groups[b], today)) < Fixed::zero()) {
                defers = world.stream(lend_key(kPurposeRepay, d.id, static_cast<std::uint64_t>(today))).chance(p.jealous_defers);
            }
            if (!defers) {
                const auto [paid, cls] = move(b, l, std::min(can, d.left));
                (void)cls;
                if (paid > 0) {
                    d.left -= paid;
                    const bool in_time = today - d.day <= term;
                    const std::uint8_t flags = static_cast<std::uint8_t>((in_time ? loan_value::kInTime : 0) | (d.left == 0 ? loan_value::kAll : 0));
                    world.record_event(event_kind::kRepaid, ids[b], ids[l], loan_value::pack(paid, flags));
                    if (d.left == 0) {
                        repaid_.push_back(RepaidBond{groups[l], groups[b], today});
                        continue;
                    }
                }
            }
        }
        if (today - d.day >= term && d.left > 0) {
            if (d.could && !d.overdue) {
                d.overdue = true;
                // P1073: the weight of the conflict it opens (E-M20; the
                // conflicts read it from yesterday's log).
                const std::uint8_t weight = d.left > static_cast<std::int64_t>(p.debt_conflict_days) * house[b].need_day ? 2 : 1;
                world.record_event(event_kind::kDebtOverdue, ids[b], ids[l], loan_value::pack(d.left, weight));
            } else if (!d.could && today - d.day >= static_cast<std::int64_t>(p.forgive_years) * kDaysPerYear) {
                world.record_event(event_kind::kDebtForgiven, ids[l], ids[b], loan_value::pack(d.left, loan_value::kCouldNot));
                continue;
            }
        }
        kept.push_back(std::move(d));
    }
    debts_ = std::move(kept);
    // Old bonds out (they no longer count).
    std::erase_if(repaid_, [&](const RepaidBond& r) {
        return today - r.day > static_cast<std::int64_t>(p.bond_years) * kDaysPerYear;
    });

    // P1254: the waits still running.
    std::erase_if(waits_, [&](const AskWait& w) { return today - w.day >= p.ask_wait_days; });
    const auto waiting = [&](PersonId asker, PersonId asked) {
        return std::any_of(waits_.begin(), waits_.end(), [&](const AskWait& w) { return w.asker == asker && w.asked == asked; });
    };
    // 2. Who asks (P1067-P1070, P1074).
    const std::int32_t work_age = agenda_ != nullptr ? agenda_->data().params.work_age : 6;
    for (std::size_t g = 0; g < n; ++g) {
        const std::int64_t need = house[g].need_day;
        if (need <= 0) continue;
        // P1248: a house asks whenever it is red as E1 counts it (below lo
        // justo), whatever weeks it has left: the same line as the repayment.
        const std::int64_t free = house[g].food + house[g].acorns;
        if (free >= just[g]) {
            std::erase(told_, ids[g]);  // P1251: out of the red, the line is rearmed
            continue;
        }
        std::int64_t owed = 0;
        bool overdue_any = false;
        for (const Debt& d : debts_) {
            if (d.settlement != sid || group_of(d.borrower) != g) continue;
            owed += d.left;
            overdue_any = overdue_any || d.overdue;
        }
        if (owed > static_cast<std::int64_t>(p.debt_max_weeks) * 7 * need) continue;
        std::int64_t want = std::min(just[g] - free, static_cast<std::int64_t>(p.loan_weeks) * 7 * need);
        if (want <= 0) continue;
        // P1074: nobody of working age (work_age to 60) in the house: without debt.
        bool works = false;
        for (const PersonId id : groups[g]) {
            const std::int64_t age = People::age_years(all[id - 1], today);
            works = works || (age >= work_age && age < 60);
        }
        // P1233: what a house can give: grade 1 above lo justo x (1 + histeresis),
        // grade 2 above its margin; never the acorns, grain and beans only.
        const auto spare_of = [&](std::size_t d, std::uint8_t grade) {
            const std::int64_t line = grade == 1 ? just[d] + food_classes::mul_div(just[d], hysteresis.raw(), std::int64_t{1} << Fixed::kFracBits)
                                                 : margin[d];
            return std::min(house[d].food - line, store_of(d));
        };
        // The kin, grade 1 first and, within each grade, the one with most to spare.
        struct Candidate {
            std::size_t g;
            std::uint8_t grade;
            std::int64_t spare;
        };
        std::vector<Candidate> kin;
        bool any_kin = false;
        for (std::size_t d = 0; d < n; ++d) {
            if (d == g) continue;
            const std::uint8_t grade = house_bond(world, groups[g], groups[d]);
            if (grade == 0 || waiting(ids[g], ids[d])) continue;
            // P1236: only the kin with something above their line is asked.
            const std::int64_t spare = spare_of(d, grade);
            if (spare > 0) kin.push_back(Candidate{d, grade, spare});
            else any_kin = true;
        }
        // P1251: «pidió y nadie le dio», once per streak of red (the counters stay weekly).
        const auto nobody_gave = [&]() {
            if (std::find(told_.begin(), told_.end(), ids[g]) != told_.end()) return;
            told_.push_back(ids[g]);
            std::sort(told_.begin(), told_.end());
            world.record_event(event_kind::kLoanRefused, 0, ids[g], loan_value::pack(want, loan_value::kNoSpare));
        };
        if (kin.empty()) {
            // P1236: «nadie de los suyos tenía», told apart (not a refusal).
            if (any_kin) {
                ++lending_stats_.none_could;
                nobody_gave();
            }
            continue;
        }
        ++lending_stats_.requests;
        const std::int64_t want_before = want;
        std::sort(kin.begin(), kin.end(), [](const Candidate& x, const Candidate& y) {
            if (x.grade != y.grade) return x.grade < y.grade;
            if (x.spare != y.spare) return x.spare > y.spare;
            return x.g < y.g;
        });
        Rng rng = world.stream(lend_key(kPurposeAsk, ids[g], static_cast<std::uint64_t>(today)));
        std::int32_t asked = 0;
        for (const Candidate& c : kin) {
            if (asked >= p.ask_houses || want <= 0) break;
            ++asked;
            bool overdue_here = false;
            for (const Debt& d : debts_) {
                overdue_here = overdue_here || (d.settlement == sid && d.overdue && group_of(d.borrower) == g && group_of(d.lender) == c.g);
            }
            if (overdue_here) {
                waits_.push_back(AskWait{ids[g], ids[c.g], today});  // P1254: a «no» too
                world.record_event(event_kind::kLoanRefused, ids[c.g], ids[g], loan_value::pack(want, loan_value::kOverdueHere));
                continue;
            }
            const std::int64_t spare = spare_of(c.g, c.grade);
            if (spare <= 0) {
                world.record_event(event_kind::kLoanRefused, ids[c.g], ids[g], loan_value::pack(want, loan_value::kNoSpare));
                continue;
            }
            Fixed yes = c.grade == 1 ? p.yes_grade1 : p.yes_grade2;
            if (assembly_ != nullptr) {
                const Fixed generosity = assembly_->generosity_of(world, assembly_->head_of(world, groups[c.g], today));
                yes = yes * (generosity >= Fixed::zero() ? p.generous_factor : p.jealous_factor);
            }
            if (overdue_any) yes = yes * p.yes_overdue;
            if (!rng.chance(std::min(yes, Fixed::one()))) {
                ++lending_stats_.said_no;
                waits_.push_back(AskWait{ids[g], ids[c.g], today});
                world.record_event(event_kind::kLoanRefused, ids[c.g], ids[g], loan_value::pack(want, loan_value::kSaidNo));
                continue;
            }
            const auto [given, cls] = move(c.g, g, std::min(spare, want));
            if (given <= 0) continue;
            want -= given;
            waits_.push_back(AskWait{ids[g], ids[c.g], today});
            const std::uint8_t cause = works ? loan_value::kAsked : loan_value::kNoReturn;
            world.record_event(event_kind::kLoan, ids[c.g], ids[g], loan_value::pack(given, cls, c.grade, cause));
            if (works) {
                Debt debt;
                debt.id = next_debt_++;
                debt.settlement = sid;
                debt.lender = groups[c.g];
                debt.borrower = groups[g];
                debt.given = given;
                debt.left = given;
                debt.day = today;
                debt.grade = c.grade;
                debt.food_class = cls;
                debts_.push_back(std::move(debt));
            }
        }
        if (want < want_before) ++lending_stats_.served;
        else nobody_gave();
    }
}

}  // namespace galsim
