// E2d, Una vida (economia.md §16.6, P1279; ADR 0079): the requests of kin houses to the led
// person's house (905, «la mitad» by default; a word to the head if she does not head it) and her
// orders 903 (ask), 904 (give back now) and 906 (forgive).

#include <cstddef>
#include <algorithm>
#include <cstdint>
#include <span>
#include <string>
#include <vector>

#include "doctest.h"
#include "galsim/assembly.hpp"
#include "galsim/calendar.hpp"
#include "galsim/event_kinds.hpp"
#include "galsim/food.hpp"
#include "galsim/life.hpp"
#include "galsim/orders.hpp"
#include "galsim/scenario.hpp"

using namespace galsim;

#ifndef GALSIM_DATA_DIR
#error "GALSIM_DATA_DIR must point to the repository's data/ folder"
#endif

namespace {

const std::string kDataDir = GALSIM_DATA_DIR;
constexpr std::uint64_t kSeed = 13;

FoundingSetup life_game() {
    FoundingOptions o;
    o.mode = play_mode::kLife;
    FoundingSetup s = create_founding(kSeed, from_bce(300), kDataDir, o);
    REQUIRE_MESSAGE(s, s.error);
    s.world->step_days(1);
    return s;
}

void lead(FoundingSetup& s, PersonId who) {
    OrderRequest r;
    r.day = s.world->days_elapsed() + 1;
    r.kind = order_kind::kPersonLead;
    r.target = who;
    REQUIRE(s.world->submit_order(r) != kNoOrder);
    s.world->step_days(1);
    REQUIRE(s.life->led() == who);
}

void order(FoundingSetup& s, std::uint32_t kind, std::int64_t p0, std::int64_t p1 = 0, std::int64_t p2 = 0) {
    OrderRequest r;
    r.day = s.world->days_elapsed() + 1;
    r.kind = kind;
    r.target = s.life->led();
    r.params = {p0, p1, p2, 0};
    REQUIRE(s.world->submit_order(r) != kNoOrder);
}

const HouseFood* house_of(const std::vector<HouseFood>& hs, PersonId id) {
    for (const HouseFood& h : hs) {
        for (const PersonId m : h.members) {
            if (m == id) return &h;
        }
    }
    return nullptr;
}

std::int64_t today_events(const World& w, std::uint16_t kind, int field, std::uint8_t value) {
    std::int64_t n = 0;
    for (const Event& e : w.events().between(w.days_elapsed(), w.days_elapsed())) {
        n += e.kind == kind && (field < 0 || loan_value::field(e.value, field) == value) ? 1 : 0;
    }
    return n;
}

// The head of the first house (in id order) whose house is asked within 400 days, and that day.
struct Case {
    PersonId led = kNobody;
    std::int64_t day = -1;
};
Case find_case() {
    FoundingSetup base = life_game();
    const std::vector<HouseFood> hs = base.food->houses(*base.world, base.founded);
    for (const HouseFood& h : hs) {
        FoundingSetup s = life_game();
        const PersonId head = s.assembly->head_of(*s.world, h.members, s.world->days_elapsed());
        if (head == kNobody || !s.life->can_lead(*s.world, head)) continue;
        lead(s, head);
        for (int d = 0; d < 400 && s.life->led() == head; ++d) {
            s.world->step_days(1);
            if (s.food->life_ask(s.world->days_elapsed()) != nullptr) return Case{head, s.world->days_elapsed()};
        }
    }
    return {};
}

}  // namespace

TEST_CASE("E2d: a kin house asks hers; «la mitad» by default, her answer (905) decides (P1279)") {
    const Case c = find_case();
    REQUIRE(c.led != kNobody);
    // The world the day before the request, saved; each answer on a copy of it.
    FoundingSetup a = life_game();
    lead(a, c.led);
    a.world->step_days(c.day - 1 - a.world->days_elapsed());
    const std::vector<std::byte> eve = a.world->save();
    std::vector<std::int64_t> given;
    PersonId asker = kNobody;
    std::int64_t want = 0;
    for (int answer = -1; answer <= 2; ++answer) {  // -1: no order
        FoundingSetup s = life_game();
        REQUIRE(s.world->load(std::span<const std::byte>(eve)));
        if (answer >= 0) {
            REQUIRE(asker != kNobody);
            order(s, order_kind::kLifeLendAnswer, asker, answer);
        }
        s.world->step_days(1);
        const FoodSystem::LifeAsk* ask = s.food->life_ask(s.world->days_elapsed());
        REQUIRE(ask != nullptr);
        CHECK(ask->decides);
        asker = ask->asker;
        want = ask->want;
        given.push_back(ask->given);
        bool shown = false;
        for (const LifeSystem::Approach& ap : s.life->today()) shown = shown || (ap.motive == approach_code::kLend && ap.who == ask->asker && ap.cuts);
        CHECK(shown);  // the request reaches her as a chat that cuts
        if (answer == 0) {
            CHECK(today_events(*s.world, event_kind::kLoanRefused, 0, loan_value::kYouSaidNo) == 1);
            // §16.6: that house says no to hers when hers asks (903), with its own reason.
            order(s, order_kind::kLifeAskLoan, asker, 4);
            s.world->step_days(1);
            CHECK(today_events(*s.world, event_kind::kLoanRefused, 0, loan_value::kRefusedBefore) == 1);
        }
    }
    MESSAGE("want " << want << ", given: default " << given[0] << ", no " << given[1] << ", half " << given[2] << ", all " << given[3]);
    CHECK(given[0] == given[2]);  // P1279: without an answer, the half
    CHECK(given[1] == 0);
    CHECK(given[2] > 0);
    CHECK(given[2] <= (want + 1) / 2);
    CHECK(given[3] >= given[2]);
    // El común: the same order is not hers.
    FoundingSetup common = create_founding(kSeed, from_bce(300), kDataDir, FoundingOptions{});
    REQUIRE(common);
    OrderRequest r;
    r.day = common.world->days_elapsed() + 1;
    r.kind = order_kind::kLifeLendAnswer;
    r.target = c.led;
    r.params = {asker, 1, 0, 0};
    REQUIRE(common.world->submit_order(r) != kNoOrder);
    common.world->step_days(1);
    bool rejected = false;
    for (const Event& e : common.world->events().between(common.world->days_elapsed(), common.world->days_elapsed())) {
        rejected = rejected || (e.kind == event_kind::kOrderRejected && event_kind::order_reason_of(e.value) == order_reason::kNotInMode);
    }
    CHECK(rejected);
}

TEST_CASE("E2d: if she does not head her house, her word to the head (905) is advice; deterministic") {
    const Case c = find_case();
    REQUIRE(c.led != kNobody);
    // Someone else of that house who can be led and is neither the head nor the head's partner.
    FoundingSetup a = life_game();
    const std::vector<HouseFood> hs = a.food->houses(*a.world, a.founded);
    const HouseFood* h = house_of(hs, c.led);
    REQUIRE(h != nullptr);
    PersonId other = kNobody;
    for (const PersonId m : h->members) {
        if (m != c.led && a.life->can_lead(*a.world, m) && !a.food->heads_house(*a.world, m, h->members)) other = m;
    }
    if (other == kNobody) return;  // nobody else to lead in that house with this data
    lead(a, other);
    a.world->step_days(c.day - 1 - a.world->days_elapsed());
    const std::vector<std::byte> eve = a.world->save();
    std::vector<std::uint64_t> hashes;
    for (int run = 0; run < 2; ++run) {
        FoundingSetup s = life_game();
        REQUIRE(s.world->load(std::span<const std::byte>(eve)));
        s.world->step_days(1);
        const FoodSystem::LifeAsk* ask = s.food->life_ask(s.world->days_elapsed());
        if (ask == nullptr) return;  // the house changed with who she is (another day): nothing to check
        CHECK_FALSE(ask->decides);
        CHECK(ask->answer == 1);  // she says nothing by default
        hashes.push_back(s.world->state_hash());
    }
    CHECK(hashes[0] == hashes[1]);
}

TEST_CASE("E2d: Una vida's 903 asks, 904 gives back now (trust, cause 8) and 906 forgives; saved and loaded") {
    const Case c = find_case();
    REQUIRE(c.led != kNobody);
    FoundingSetup s = life_game();
    lead(s, c.led);
    s.world->step_days(30);
    std::vector<HouseFood> hs = s.food->houses(*s.world, s.founded);
    const HouseFood* mine = house_of(hs, c.led);
    REQUIRE(mine != nullptr);
    const std::vector<PersonId> my_members = mine->members;
    // 903 to each kin house, a day each, until one lends.
    PersonId lender = kNobody;
    std::int64_t tried = 0;
    for (int week = 0; week < 40 && lender == kNobody; ++week) {
        hs = s.food->houses(*s.world, s.founded);
        for (const HouseFood& h : hs) {
            if (lender != kNobody || std::find(h.members.begin(), h.members.end(), c.led) != h.members.end() ||
                s.food->house_bond(*s.world, my_members, h.members) == 0) {
                continue;
            }
            order(s, order_kind::kLifeAskLoan, h.house, 8);
            s.world->step_days(1);
            ++tried;
            // A debt still there (a loan on a review day is paid back that same day by a house that can).
            bool owes = false;
            for (const Debt& d : s.food->debts()) {
                owes = owes || (std::find(d.lender.begin(), d.lender.end(), h.house) != d.lender.end() &&
                                std::find(d.borrower.begin(), d.borrower.end(), c.led) != d.borrower.end());
            }
            if (today_events(*s.world, event_kind::kLoan, 2, loan_value::kLife) == 1 && owes) lender = h.house;
        }
        if (lender == kNobody) s.world->step_days(7);
    }
    MESSAGE("903 tried " << tried);
    hs = s.food->houses(*s.world, s.founded);
    MESSAGE("her house: food " << house_of(hs, c.led)->food << ", need a day " << house_of(hs, c.led)->need_day);
    REQUIRE(lender != kNobody);
    // Saved and loaded, the same.
    const std::vector<std::byte> save = s.world->save();
    FoundingSetup t = life_game();
    REQUIRE(t.world->load(std::span<const std::byte>(save)));
    CHECK(t.world->state_hash() == s.world->state_hash());
    // 904: all of it now; the house that lent says «has cumplido» (+1 trust, cause 8).
    for (FoundingSetup* x : {&s, &t}) {
        order(*x, order_kind::kLifeRepay, lender, 100);
        x->world->step_days(1);
    }
    CHECK(today_events(*s.world, event_kind::kRepaid, 0, loan_value::kInTime | loan_value::kAll | loan_value::kByYou) >= 1);
    bool thanked = false;
    for (const Event& e : s.world->events().between(s.world->days_elapsed(), s.world->days_elapsed())) {
        thanked = thanked || (e.kind == event_kind::kTrustChange && event_kind::trust_cause_of(e.value) == event_kind::trust_cause::kPromiseKept);
    }
    CHECK(thanked);
    CHECK(t.world->state_hash() == s.world->state_hash());
    // 906: a debt owed to her house is forgiven (94 «perdonada»); nothing left, a second one is rejected.
    hs = s.food->houses(*s.world, s.founded);
    Debt d;
    d.settlement = s.founded;
    d.lender = house_of(hs, c.led)->members;
    d.borrower = house_of(hs, lender)->members;
    d.given = d.left = 50'000;
    d.day = s.world->days_elapsed();
    d.grade = 1;
    s.food->add_debt_for_test(d);
    order(s, order_kind::kLifeForgive, lender);
    s.world->step_days(1);
    CHECK(today_events(*s.world, event_kind::kDebtForgiven, 0, loan_value::kForgiven) == 1);
    order(s, order_kind::kLifeForgive, lender);
    s.world->step_days(1);
    bool nothing = false;
    for (const Event& e : s.world->events().between(s.world->days_elapsed(), s.world->days_elapsed())) {
        nothing = nothing || (e.kind == event_kind::kOrderRejected && event_kind::order_reason_of(e.value) == order_reason::kNotPossible);
    }
    CHECK(nothing);
}
