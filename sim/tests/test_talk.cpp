// The topics of the chats of "Una vida" (M2; conversacion.md §12, ADR 0070).

#include <doctest.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <fstream>
#include <iterator>
#include <map>
#include <optional>
#include <sstream>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "galsim/agenda.hpp"
#include "galsim/conflicts.hpp"
#include "galsim/demography.hpp"
#include "galsim/food.hpp"
#include "galsim/json.hpp"
#include "galsim/construction.hpp"
#include "galsim/event_kinds.hpp"
#include "galsim/life.hpp"
#include "galsim/needs.hpp"
#include "galsim/orders.hpp"
#include "galsim/scenario.hpp"
#include "galsim/talk.hpp"

using namespace galsim;

#ifndef GALSIM_DATA_DIR
#error "GALSIM_DATA_DIR must point to the repository's data/ folder"
#endif

namespace {

FoundingSetup life_game(std::uint64_t seed) {
    FoundingOptions options;
    options.mode = play_mode::kLife;
    FoundingSetup setup = create_founding(seed, from_bce(300), GALSIM_DATA_DIR, options);
    REQUIRE_MESSAGE(setup, setup.error);
    for (const PersonId id : setup.world->people().living()) {
        if (!setup.life->can_lead(*setup.world, id)) continue;
        OrderRequest r;
        r.day = setup.world->days_elapsed() + 1;
        r.kind = order_kind::kPersonLead;
        r.target = id;
        REQUIRE(setup.world->submit_order(r) != kNoOrder);
        break;
    }
    return setup;
}

// Answers at random to the first three chats of the next day (seeded).
void answer_tomorrow(World& world, const LifeSystem& life, Rng& rng) {
    for (int n = 0; n < 3; ++n) {
        OrderRequest r;
        r.day = world.days_elapsed() + 1;
        r.kind = order_kind::kTalkAnswer;
        r.target = life.led();
        r.params = {n, rng.uniform_int(1, 3), 0, 0};
        (void)world.submit_order(r);
    }
}

}  // namespace

TEST_CASE("Talk: charla.json loads with its ten topics, three answers each, and known conditions") {
    const AgendaLoadResult agenda = load_agenda(std::string(GALSIM_DATA_DIR) + "/actividades.json",
                                                *load_farming(GALSIM_DATA_DIR).data);
    REQUIRE_MESSAGE(agenda, agenda.error);
    const TalkLoadResult talk = load_talk(std::string(GALSIM_DATA_DIR) + "/charla.json", *agenda.data);
    REQUIRE_MESSAGE(talk, talk.error);
    CHECK(talk.data->templates.size() >= 49);
    for (const TalkTopicData& t : talk.data->topics) CHECK(t.default_answer < 3);
    CHECK(talk.data->topics[talk_topic::kGrievance].has_with_you);
    for (const TalkTemplate& t : talk.data->templates) {
        // P1464: 10g is one template of the bank split by step (as the validator counts it): its texts together.
        std::size_t shared = 0;
        for (const TalkTemplate& u : talk.data->templates) shared += t.key == "10g" && u.key == "10g" ? u.texts.size() : 0;
        CHECK(std::max(t.texts.size(), shared) >= 6);
        for (const TalkText& x : t.texts) CHECK((x.condition == kNoCondition || x.condition < kTalkConditionCount));
    }
    // P925: the «primera_vez» texts, only in topics 2, 3, 4, 6, 7 and 10 (10h, M2b) and never every text of a template.
    std::size_t firsts = 0;
    for (const TalkTemplate& t : talk.data->templates) {
        std::size_t n = 0;
        for (const TalkText& x : t.texts) n += x.first_time ? 1 : 0;
        firsts += n;
        if (n > 0) {
            CHECK((t.topic == 2 || t.topic == 3 || t.topic == 4 || t.topic == 6 || t.topic == 7 || t.topic == 10));
            CHECK(n < t.texts.size());
        }
    }
    CHECK(firsts > 0);
    CHECK(talk.data->params.voices_per_fact == 2);
    CHECK(talk_condition_code("luna_nueva") != kNoCondition);
    CHECK(talk_condition_code("no_existe") == kNoCondition);
    for (std::int64_t d = -40; d < 400; ++d) CHECK((moon_day(d) >= 0 && moon_day(d) <= 29));
}

TEST_CASE("Talk: the same seed talks the same, the texts keep their conditions, and El común has none") {
    FoundingSetup a = life_game(11);
    FoundingSetup b = life_game(11);
    std::size_t topic = 0;
    std::size_t all = 0;
    for (int d = 0; d < 200; ++d) {
        a.world->step_days(1);
        b.world->step_days(1);
        const TalkData& talk = *a.life->data().talk;
        for (const LifeSystem::TalkLine& l : a.life->talks()) {
            ++all;
            topic += l.topic != talk_topic::kNone ? 1U : 0U;
            const std::uint8_t c = talk.templates[l.tmpl].texts[l.text].condition;
            if (c != talk.templates[l.tmpl].own_condition) CHECK(a.life->talk_holds(*a.world, c, l));
            CHECK(l.who != a.life->led());
        }
    }
    CHECK(a.world->state_hash() == b.world->state_hash());
    MESSAGE("chats in 200 days: " << all << ", with a topic " << topic);
    CHECK(topic > 50);
    std::size_t talks = 0;
    for (const Event& e : a.world->events().events()) talks += e.kind == event_kind::kTalk ? 1U : 0U;
    CHECK(talks == all);
    // El común: no topics, no state.
    FoundingSetup c = create_founding(11, from_bce(300), GALSIM_DATA_DIR);
    REQUIRE(c);
    c.world->step_days(60);
    CHECK_FALSE(c.life->has_state());
    CHECK(c.life->talks().empty());
}

TEST_CASE("Talk: answers make promises the routine keeps; saved, loaded and going on identical") {
    FoundingSetup a = life_game(5);
    Rng rng(99);
    std::size_t answers = 0;
    std::size_t kept = 0;
    std::size_t broken = 0;
    for (int d = 0; d < 240; ++d) {
        answer_tomorrow(*a.world, *a.life, rng);
        a.world->step_days(1);
        for (const Event& e : a.world->events().between(a.world->days_elapsed(), a.world->days_elapsed())) {
            answers += e.kind == event_kind::kTalkAnswer ? 1U : 0U;
            if (e.kind != event_kind::kPromise) continue;
            const auto state = static_cast<std::uint8_t>((e.value >> 8) & 0xFF);
            kept += state == promise_state::kKept ? 1U : 0U;
            broken += state == promise_state::kBroken ? 1U : 0U;
        }
    }
    MESSAGE("answers " << answers << ", promises kept " << kept << ", broken " << broken);
    CHECK(answers > 20);
    CHECK(kept > 0);
    CHECK(broken * 10 <= kept);  // the default routine keeps them (CT7)
    const std::vector<std::byte> bytes = a.world->save();
    FoundingSetup other = life_game(77);
    other.world->step_days(20);
    REQUIRE(other.world->load(bytes));
    CHECK(other.world->state_hash() == a.world->state_hash());
    CHECK(other.life->known().size() == a.life->known().size());
    Rng r1(3);
    Rng r2(3);
    for (int d = 0; d < 60; ++d) {
        answer_tomorrow(*a.world, *a.life, r1);
        answer_tomorrow(*other.world, *other.life, r2);
        a.world->step_days(1);
        other.world->step_days(1);
    }
    CHECK(other.world->state_hash() == a.world->state_hash());
}

TEST_CASE("Talk: an answer for a chat of El común is refused, and a bad one too") {
    FoundingSetup c = create_founding(3, from_bce(300), GALSIM_DATA_DIR);
    REQUIRE(c);
    OrderRequest r;
    r.day = c.world->days_elapsed() + 1;
    r.kind = order_kind::kTalkAnswer;
    r.target = c.world->people().living().front();
    r.params = {0, 1, 0, 0};
    REQUIRE(c.world->submit_order(r) != kNoOrder);
    c.world->step_days(1);
    CHECK(c.world->orders().all().back().status == OrderStatus::kRejected);
    FoundingSetup a = life_game(3);
    a.world->step_days(1);
    r.day = a.world->days_elapsed() + 1;
    r.target = a.life->led();
    r.params = {0, 4, 0, 0};
    REQUIRE(a.world->submit_order(r) != kNoOrder);
    a.world->step_days(1);
    CHECK(a.world->orders().all().back().status == OrderStatus::kRejected);
}

TEST_CASE("Talk: after the first cut, a chat cuts only if it is grave or its topic is unexpected (P930)") {
    FoundingSetup s = life_game(23);
    std::size_t seconds = 0;
    for (int d = 0; d < 200; ++d) {
        s.world->step_days(1);
        std::size_t cut = 0;
        for (const LifeSystem::TalkLine& l : s.life->talks()) {
            if (!l.cuts) continue;
            ++cut;
            if (cut < 2 || l.grave || l.house_cut || l.evening) continue;  // P948, P949: their own rules (below)
            ++seconds;
            const bool other = l.fact.house == kNobody || s.agenda->household_of(l.fact.house) != s.agenda->household_of(s.life->led());
            CHECK(((l.topic == talk_topic::kIllHungry && other) || l.topic == talk_topic::kLifeEvent || l.topic == talk_topic::kErrand ||
                   l.topic == talk_topic::kGrievance || l.topic == talk_topic::kGossip));
        }
        CHECK(cut <= static_cast<std::size_t>(s.life->data().params.chats_that_cut) + 3U);
    }
    MESSAGE("second cuts by an unexpected topic: " << seconds);
}

// QA 1 of M2 (Q1, Q2): the old load refused the promises of M2 (kLoad, kMind) and
// asked 4 bytes more per fact and per thing known than save() writes, so a game
// with those promises, or with a long list of facts, could not be loaded (and the
// text, which rebuilds the day from a save, could not prepare it). The test above
// saves once, on a day without either, so it never saw it. Here she says yes to
// everything and the game is saved and loaded every day.
TEST_CASE("Talk: saving and loading every day with every kind of promise and long lists goes on identical") {
    // Seed 3 since decision 0105 (seed 7 no longer had a promise to bring a load in two years).
    FoundingSetup a = life_game(3);
    FoundingSetup b = life_game(77);
    std::array<std::size_t, promise_kind::kLast + 1> kinds{};
    std::size_t most_facts = 0;
    std::size_t most_known = 0;
    std::size_t warned = 0;
    // 300 days, or on until both kinds of promise were seen (decision 0105 moved this world: P1902).
    for (int d = 0; d < 300 || ((kinds[promise_kind::kLoad] == 0 || kinds[promise_kind::kMind] == 0) && d < 2 * kDaysPerYear); ++d) {
        for (int n = 0; n < 3; ++n) {
            OrderRequest r;
            r.day = a.world->days_elapsed() + 1;
            r.kind = order_kind::kTalkAnswer;
            r.target = a.life->led();
            r.params = {n, 1, 0, 0};
            (void)a.world->submit_order(r);
        }
        a.world->step_days(1);
        for (const LifeSystem::Promise& p : a.life->promises()) {
            REQUIRE(p.kind <= promise_kind::kLast);
            ++kinds[p.kind];
            warned += p.warned != agenda_code::kNone ? 1U : 0U;
        }
        most_facts = std::max(most_facts, a.life->facts().size());
        most_known = std::max(most_known, a.life->known().size());
        const std::vector<std::byte> bytes = a.world->save();
        INFO("day " << a.world->days_elapsed() << ", facts " << a.life->facts().size() << ", known "
                    << a.life->known().size() << ", promises " << a.life->promises().size());
        REQUIRE(b.world->load(bytes));
        REQUIRE(b.world->state_hash() == a.world->state_hash());
    }
    MESSAGE("open promises by kind (day-count): load " << kinds[promise_kind::kLoad] << ", mind " << kinds[promise_kind::kMind]
                                                       << "; most facts " << most_facts << ", most known " << most_known);
    CHECK(kinds[promise_kind::kMind] > 0);
    CHECK(kinds[promise_kind::kLoad] > 0);
    CHECK(most_facts >= 20);
    CHECK(warned > 0U);  // P961: the warning kept in the promise goes through the save
    // Going on from the last load: the same days, the same hash.
    for (int d = 0; d < 30; ++d) {
        a.world->step_days(1);
        b.world->step_days(1);
    }
    CHECK(b.world->state_hash() == a.world->state_hash());
}

// QA 0082 (2, Uxía): «¿te quedarías con Condisa mañana?» and she said yes, but the next
// morning the agenda only put her to «cuidar» at home: Condisa stayed with someone of her
// own house and she minded whoever. The promise now names the child and the agenda puts
// that child with her in that slot.
TEST_CASE("Talk: the child she promised to mind is the one with her") {
    std::size_t checked = 0;
    for (const std::uint64_t seed : {7ULL, 77ULL, 42ULL}) {
        FoundingSetup a = life_game(seed);
        for (int d = 0; d < 300; ++d) {
            for (int n = 0; n < 3; ++n) {
                OrderRequest r;
                r.day = a.world->days_elapsed() + 1;
                r.kind = order_kind::kTalkAnswer;
                r.target = a.life->led();
                r.params = {n, 1, 0, 0};
                (void)a.world->submit_order(r);
            }
            std::vector<LifeSystem::Promise> due;
            for (const LifeSystem::Promise& p : a.life->promises()) {
                if (p.kind != promise_kind::kMind || p.day != a.world->days_elapsed() + 1) continue;
                REQUIRE(p.visit != kNobody);  // the child is in the promise
                // A child ill in bed at dawn stays at its own home with its house (P505).
                if (!a.needs->bedridden(p.visit)) due.push_back(p);
            }
            a.world->step_days(1);
            const PersonId led = a.life->led();
            for (const LifeSystem::Promise& p : due) {
                const SlotPlan* hers = a.agenda->plan(led, p.slot);
                const bool alive = !a.world->people().all()[p.visit - 1].is_dead();
                if (!alive || hers == nullptr || hers->activity != p.activity) continue;  // she could not, or broke it
                INFO("seed " << seed << ", day " << a.world->days_elapsed() << ", child " << p.visit);
                CHECK(a.agenda->minder_of(p.visit, p.slot) == led);
                ++checked;
            }
        }
    }
    MESSAGE("promises to mind a child kept and checked: " << checked);
    CHECK(checked > 0U);
}

// QA 1 of M2 (Q4): nobody tells her her own news in the third person («Reburra ha
// parido» to Reburra), and another house does not tell her of her own house's
// illness, hunger or gossip as of «los de <her house>».
TEST_CASE("Talk: her own news and her house's are not told to her as someone else's") {
    std::size_t lines = 0;
    for (const std::uint64_t seed : {7ULL, 42ULL}) {
        FoundingSetup s = life_game(seed);
        for (int d = 0; d < 300; ++d) {
            s.world->step_days(1);
            const PersonId led = s.life->led();
            for (const LifeSystem::TalkLine& l : s.life->talks()) {
                if (l.topic == talk_topic::kNone || l.fact.with_you) continue;
                ++lines;
                const std::uint8_t src = l.fact.source;
                const bool personal = src == talk_source::kCatarro || src == talk_source::kInBed || src == talk_source::kHungerDays ||
                                      src == talk_source::kExhaustion || src == talk_source::kExhaustedAgain ||
                                      src == talk_source::kBirth || src == talk_source::kUnion || src == talk_source::kDeath ||
                                      src == talk_source::kContagion || src == talk_source::kSkill ||
                                      src == talk_source::kErrandNo || src == talk_source::kErrandSeen || src == talk_source::kNoHelp;
                INFO("seed " << seed << ", day " << s.world->days_elapsed() << ", source " << int{src});
                if (personal) CHECK((l.fact.about != led && l.fact.other != led));
                if ((l.topic == talk_topic::kIllHungry || l.topic == talk_topic::kGossip) && l.fact.house != kNobody &&
                    s.agenda->household_of(l.fact.house) == s.agenda->household_of(led)) {
                    CHECK(s.agenda->household_of(l.who) == s.agenda->household_of(led));
                }
            }
        }
    }
    MESSAGE("chats with a topic checked: " << lines);
    CHECK(lines > 100);
}

// §12.9 (P948-P955): the rhythm of Una vida. The unexpected of her house cuts once a
// day; an empty day ends with the evening's news from her house; no promise is offered
// to her own house but a request; the same gossip of a trade not within 30 days; a
// reproach for a task left only up to 6 days after.
TEST_CASE("Talk: the rhythm of Una vida (P948-P955)") {
    std::size_t evenings = 0;
    std::size_t house_cuts = 0;
    std::size_t reproaches = 0;
    for (const std::uint64_t seed : {7ULL, 42ULL, 11ULL}) {
        FoundingSetup s = life_game(seed);
        Rng rng(seed);
        std::vector<std::pair<std::int64_t, std::pair<PersonId, std::int64_t>>> gossip;
        for (int d = 0; d < 300; ++d) {
            answer_tomorrow(*s.world, *s.life, rng);
            s.world->step_days(1);
            const std::int64_t today = s.world->days_elapsed();
            const PersonId led = s.life->led();
            const PersonId house = s.agenda->household_of(led);
            std::size_t cuts_of_house = 0;
            std::size_t evening_lines = 0;
            std::size_t other_topics = 0;
            for (const LifeSystem::TalkLine& l : s.life->talks()) {
                INFO("seed " << seed << ", day " << today << ", topic " << int{l.topic});
                if (l.house_cut) {
                    ++cuts_of_house;
                    ++house_cuts;
                    CHECK(l.cuts);
                    CHECK(s.agenda->household_of(l.who) == house);
                    CHECK((l.topic == talk_topic::kIllHungry || l.topic == talk_topic::kLifeEvent));
                }
                if (l.evening) {
                    ++evening_lines;
                    ++evenings;
                    CHECK(l.cuts);
                    CHECK(l.slot == agenda_code::kEvening);
                    CHECK(s.agenda->household_of(l.who) == house);
                    CHECK((l.topic == talk_topic::kIllHungry || l.topic == talk_topic::kLifeEvent || l.topic == talk_topic::kWork ||
                           l.topic == talk_topic::kErrand || l.topic == talk_topic::kGossip));
                    const bool own = s.agenda->household_of(l.fact.house) == house;
                    CHECK(l.grade == (own || l.helped ? 1 : 2));  // P957: who lent a hand saw it
                    if (own) CHECK((l.topic == talk_topic::kWork || l.topic == talk_topic::kErrand));
                } else if (l.topic != talk_topic::kNone) {
                    ++other_topics;
                }
                // P951: an offer to her own house is no promise; P971: what her house tells of another
                // house promises with that house (the evening's visit), never with her own.
                if (l.topic != talk_topic::kRequest && l.topic != talk_topic::kNone && s.agenda->household_of(l.who) == house) {
                    for (std::uint8_t a = 1; a <= 3; ++a) {
                        const std::optional<LifeSystem::Promise> pr = s.life->promise_for(*s.world, l, a);
                        if (pr) CHECK(s.agenda->household_of(pr->with) != house);
                    }
                }
                // P953 and P955.
                if (l.fact.source == talk_source::kSkill) {
                    for (const auto& [day, g] : gossip) {
                        CHECK_FALSE((g.first == l.fact.about && g.second == l.fact.value && today - day < 30));
                    }
                    gossip.emplace_back(today, std::make_pair(l.fact.about, l.fact.value));
                }
                if (l.fact.source == talk_source::kNeglected) {
                    ++reproaches;
                    CHECK(today - l.fact.day <= 6);
                }
            }
            CHECK(cuts_of_house <= 1U);
            CHECK(evening_lines <= 1U);
            if (evening_lines == 1) {
                // Only on a day without anything else to decide.
                CHECK(other_topics == 0U);
                for (const LifeSystem::Approach& a : s.life->today()) CHECK(a.motive == approach_code::kChat);
            }
        }
    }
    MESSAGE("evenings " << evenings << ", cuts of her house " << house_cuts << ", reproaches of a task left " << reproaches);
    CHECK(evenings > 0U);
    CHECK(house_cuts > 0U);
}

// QA 1 of M2 (Q15): a decision taken while living a slot (order 600 with
// kPersonSlotInSlot) does not take away the chat that came at its start; one taken
// before the slot (without the mark) moves her, and the chat with her.
TEST_CASE("Talk: deciding in the slot keeps the chat said at its start (Q15)") {
    FoundingSetup a = life_game(11);
    FoundingSetup b = life_game(11);
    bool checked = false;
    for (int d = 0; d < 300 && !checked; ++d) {
        const std::vector<std::byte> before = a.world->save();
        a.world->step_days(1);
        const LifeSystem::TalkLine* morning = nullptr;
        for (const LifeSystem::TalkLine& l : a.life->talks()) {
            if (l.slot == agenda_code::kMorning && l.topic != talk_topic::kNone) morning = &l;
        }
        const SlotPlan* where = a.agenda->plan(a.life->led(), agenda_code::kMorning);
        if (morning == nullptr || where == nullptr || where->place == agenda_code::kHome) continue;
        // The same day again, now staying at home in the morning, decided in the slot.
        REQUIRE(b.world->load(before));
        OrderRequest r;
        r.day = b.world->days_elapsed() + 1;
        r.kind = order_kind::kPersonSlot;
        r.target = a.life->led();
        r.params = {0, agenda_code::kRest, agenda_code::kHome, order_kind::kPersonSlotInSlot};
        REQUIRE(b.world->submit_order(r) != kNoOrder);
        b.world->step_days(1);
        REQUIRE(b.agenda->plan(b.life->led(), agenda_code::kMorning)->place == agenda_code::kHome);
        const LifeSystem::TalkLine* again = nullptr;
        for (const LifeSystem::TalkLine& l : b.life->talks()) {
            if (l.slot == agenda_code::kMorning && l.topic != talk_topic::kNone) again = &l;
        }
        REQUIRE(again != nullptr);
        CHECK(again->who == morning->who);
        CHECK(again->tmpl == morning->tmpl);
        CHECK(again->fact.key == morning->fact.key);
        checked = true;
    }
    CHECK(checked);
    // The mark is the only extra bit p3 of 600 takes.
    OrderRequest bad;
    bad.day = a.world->days_elapsed() + 1;
    bad.kind = order_kind::kPersonSlot;
    bad.target = a.life->led();
    bad.params = {0, agenda_code::kRest, agenda_code::kHome, order_kind::kPersonSlotInSlot << 1};
    REQUIRE(a.world->submit_order(bad) != kNoOrder);
    a.world->step_days(1);
    bool refused = false;
    for (const Order& o : a.world->orders().all()) {
        refused = refused || (o.kind == order_kind::kPersonSlot && o.status == OrderStatus::kRejected &&
                              o.reason == order_reason::kInvalidParams);
    }
    CHECK(refused);
}

// P957: a task done or a pile short of a work is told also by who worked on it that
// day, of any house, as «lo vio» and only with the words of who lent a hand (rare: the
// huts are built by their own house; seeds 60 and 24 have it within 300 days since the visits
// of §12.14 (20 and 33 before), and the
// witnesses go through a save). P961: her house reproaches a slot she spent on a
// promise only for the task the warning named.
TEST_CASE("Talk: the work told by who lent a hand (P957) and the reproach only for what was warned (P961)") {
    std::size_t helped = 0;
    std::size_t reproaches = 0;
    std::size_t kept_unwarned = 0;
    const std::uint8_t helped_cond = talk_condition_code("echo_una_mano");
    REQUIRE(helped_cond != kNoCondition);
    std::size_t saved_witnesses = 0;
    // Calidad 0082: seed 17 more (with grinding as strength work the four of before lent no hand;
    // it is rare: 6 lines in 40 seeds of 300 days).
    for (const std::uint64_t seed : {60ULL, 24ULL, 7ULL, 11ULL, 17ULL}) {
        FoundingSetup s = life_game(seed);
        FoundingSetup copy = life_game(seed + 100);
        Rng rng(seed);
        const TalkData& talk = *s.life->data().talk;
        struct Kept {
            std::int64_t day;
            std::int64_t slot;
            std::int64_t warned;
        };
        std::vector<Kept> kept;
        for (int d = 0; d < 300; ++d) {
            answer_tomorrow(*s.world, *s.life, rng);
            s.world->step_days(1);
            const std::int64_t today = s.world->days_elapsed();
            const PersonId led = s.life->led();
            if (s.life->witness_count() > 0 && saved_witnesses < 3) {
                ++saved_witnesses;
                REQUIRE(copy.world->load(s.world->save()));
                CHECK(copy.world->state_hash() == s.world->state_hash());
            }
            for (const LifeSystem::TalkLine& l : s.life->talks()) {
                INFO("seed " << seed << ", day " << today << ", source " << int{l.fact.source});
                const std::uint8_t c = talk.templates[l.tmpl].texts[l.text].condition;
                if (l.helped) {
                    ++helped;
                    CHECK(l.topic == talk_topic::kWork);
                    CHECK((l.fact.source == talk_source::kTaskDone || l.fact.source == talk_source::kNoMaterial));
                    CHECK(s.agenda->household_of(l.who) != s.agenda->household_of(l.fact.house));
                    CHECK(l.grade == 1);
                    CHECK(c == helped_cond);
                } else {
                    CHECK(c != helped_cond);
                }
                if (l.fact.source == talk_source::kNeglected) {
                    ++reproaches;
                    const auto slot = static_cast<std::int64_t>(static_cast<std::uint64_t>(l.fact.value) >> 32);
                    for (const Kept& k : kept) {
                        if (k.day == l.fact.day && k.slot == slot) {
                            CHECK(k.warned != agenda_code::kNone);
                            CHECK(k.warned == (l.fact.value & 0xFF));
                        }
                    }
                }
            }
            for (const Event& e : s.world->events().between(today, today)) {
                if (e.kind == event_kind::kPromise && static_cast<PersonId>(e.subject) == led &&
                    ((e.value >> 8) & 0xFF) == promise_state::kKept) {
                    kept.push_back(Kept{today, (e.value >> 16) & 0xFF, promise_warned_of(e.value)});
                    kept_unwarned += promise_warned_of(e.value) == agenda_code::kNone ? 1U : 0U;
                }
            }
        }
    }
    MESSAGE("lines of who lent a hand " << helped << ", reproaches " << reproaches << ", promises kept without a warning " << kept_unwarned);
    CHECK(helped > 0U);
    CHECK(saved_witnesses > 0U);
    CHECK(kept_unwarned > 0U);
}

// P966 (§12.11): the morning of a promise, if the task of her house in that slot is not the
// one warned of, the promise keeps the new one (kRewarned), the dawn cuts once and her house
// reproaches only that task; a game saved the eve of a promise goes on identical. Iria
// (§12.11): the first-person words of a work only from its house; «ajena» from the others,
// «ajena_de_oidas» only as heard; a «Hoy … hemos …» has its pair for later.
TEST_CASE("Talk: the warning corrected at dawn (P966) and the work in the third person from other houses") {
    const std::uint8_t own = talk_condition_code("de_la_casa");
    const std::uint8_t other = talk_condition_code("ajena");
    const std::uint8_t heard = talk_condition_code("ajena_de_oidas");
    REQUIRE(own != kNoCondition);
    REQUIRE(other != kNoCondition);
    REQUIRE(heard != kNoCondition);
    std::size_t rewarned = 0, dawn_days = 0, eves_saved = 0, own_lines = 0, other_lines = 0;
    for (const std::uint64_t seed : {7ULL, 11ULL, 42ULL}) {
        FoundingSetup s = life_game(seed);
        FoundingSetup copy = life_game(seed + 100);
        Rng rng(seed);
        const TalkData& talk = *s.life->data().talk;
        if (seed == 7) {
            REQUIRE(talk.rhythm.dawn_warning.size() >= 1U);
            static constexpr std::string_view kPerfect[] = {" he ", " ha ", " hemos ", " han "};
            for (const TalkTemplate& t : talk.templates) {
                for (const TalkText& x : t.texts) {
                    // The pairs of «Hoy» with a perfect (Iria): the bank's five have one.
                    const bool perfect = std::any_of(std::begin(kPerfect), std::end(kPerfect),
                                                     [&](std::string_view v) { return x.text.find(v) != std::string::npos; });
                    if (x.text.starts_with("Hoy ") && perfect) {
                        CHECK_MESSAGE((!x.later.empty() || x.today_only), x.text);
                    }
                    if (!x.later.empty()) CHECK(x.later.starts_with("Ayer "));
                }
            }
        }
        for (int d = 0; d < 300; ++d) {
            answer_tomorrow(*s.world, *s.life, rng);
            const std::int64_t tomorrow = s.world->days_elapsed() + 1;
            const bool eve = eves_saved < 4 && std::any_of(s.life->promises().begin(), s.life->promises().end(),
                                                           [&](const LifeSystem::Promise& p) { return p.day == tomorrow; });
            if (eve) {
                REQUIRE(copy.world->load(s.world->save()));
                // The same orders on both (the answers of tomorrow are already in the queue saved).
            }
            s.world->step_days(1);
            if (eve) {
                copy.world->step_days(1);
                CHECK(copy.world->state_hash() == s.world->state_hash());
                ++eves_saved;
            }
            const std::int64_t today = s.world->days_elapsed();
            const PersonId led = s.life->led();
            std::vector<std::pair<std::int64_t, std::int64_t>> corrected;  // (slot, task)
            std::vector<std::pair<std::int64_t, std::int64_t>> closed;     // (slot, warned)
            for (const Event& e : s.world->events().between(today, today)) {
                if (e.kind != event_kind::kPromise || static_cast<PersonId>(e.subject) != led) continue;
                const std::int64_t state = (e.value >> 8) & 0xFF;
                if (state == promise_state::kRewarned) corrected.emplace_back((e.value >> 16) & 0xFF, promise_warned_of(e.value));
                if (state == promise_state::kKept || state == promise_state::kBroken || state == promise_state::kVoid) {
                    closed.emplace_back((e.value >> 16) & 0xFF, promise_warned_of(e.value));
                }
            }
            bool with_task = false;
            for (const auto& [slot, task] : corrected) {
                INFO("seed " << seed << ", day " << today << ", slot " << slot);
                ++rewarned;
                with_task = with_task || task != agenda_code::kNone;
                // The promise closes the same day with the corrected warning.
                CHECK(std::any_of(closed.begin(), closed.end(), [&](const auto& c) { return c.first == slot && c.second == task; }));
            }
            std::size_t dawn = 0;
            for (const TimeCut& c : s.life->life_cuts(*s.world, DayStart{})) {
                if (c.kind != cut_code::kPromiseTask) continue;
                ++dawn;
                CHECK(c.slot == 0);
            }
            CHECK(dawn == (with_task ? 1U : 0U));
            dawn_days += dawn;
            for (const LifeSystem::TalkLine& l : s.life->talks()) {
                if (l.fact.source != talk_source::kTaskDone) continue;
                const std::uint8_t c = talk.templates[l.tmpl].texts[l.text].condition;
                const bool same = s.agenda->household_of(l.who) == s.agenda->household_of(l.fact.house);
                INFO("seed " << seed << ", day " << today << ", text " << int{l.text});
                if (c == own) {
                    CHECK(same);
                    ++own_lines;
                }
                if (c == other || c == heard) {
                    CHECK_FALSE(same);
                    ++other_lines;
                }
                if (c == heard) CHECK(l.grade == 2);
            }
        }
    }
    MESSAGE("dawn corrections " << rewarned << " (dawn cuts " << dawn_days << "), eves saved " << eves_saved << ", work lines of the house "
                                << own_lines << " and of others " << other_lines);
    CHECK(rewarned > 0U);
    CHECK(dawn_days > 0U);
    CHECK(eves_saved > 0U);
    CHECK(own_lines > 0U);
    CHECK(other_lines > 0U);
}

// QA 2 of M2: nobody of another house tells her a fact of her own house (Q2-5 a); a visit is
// kept only with the visited person or her house in the same place, never at home (Q2-5 b);
// and to her own house the answer 1 of topic 1 is «¿Y nosotros?…», only with its text (Q2-3).
TEST_CASE("Talk: QA 2 of M2 (Q2-3, Q2-5): her house's facts, visits kept only together, «¿Llegaremos?» at home") {
    std::size_t own_facts = 0, visits = 0, visits_kept = 0, own_harvest = 0;
    for (const std::uint64_t seed : {3ULL, 7ULL, 11ULL, 42ULL}) {
        FoundingSetup s = life_game(seed);
        Rng rng(seed * 31U);
        const std::uint8_t place_out = [&] {
            const AgendaData& d = s.agenda->data();
            for (std::size_t i = 0; i < d.places.size(); ++i) {
                if (d.places[i].id == "fuera") return static_cast<std::uint8_t>(i);
            }
            return agenda_code::kHome;
        }();
        for (int d = 0; d < 300; ++d) {
            answer_tomorrow(*s.world, *s.life, rng);
            const std::vector<LifeSystem::Promise> before(s.life->promises().begin(), s.life->promises().end());
            s.world->step_days(1);
            const PersonId led = s.life->led();
            if (led == kNobody) continue;
            const std::int64_t today = s.world->days_elapsed();
            const auto house = [&](PersonId id) { return s.agenda->household_of(id); };
            INFO("seed " << seed << ", day " << today);
            for (const LifeSystem::TalkLine& l : s.life->talks()) {
                if (l.topic == talk_topic::kNone || l.fact.with_you) continue;
                // Personal facts carry the person as `house` too (the house of the fact).
                const bool ours = l.fact.house != kNobody && house(l.fact.house) == house(led);
                if (ours) {
                    ++own_facts;
                    CHECK(house(l.who) == house(led));  // Q2-5 a
                }
                if (l.topic == talk_topic::kHarvest && house(l.who) == house(led) && !s.life->data().talk->no_answer(l.tmpl, l.text)) {
                    ++own_harvest;
                    // Q2-3: open only because the bank has «¿Y nosotros? ¿Llegaremos…?» under `de_tu_casa`.
                    CHECK(s.life->answer_open(*s.world, l, 1));
                }
            }
            // P1046-P1048 (Q2-5 b): every visit kept today was «reunirse» at home in the evening, in the
            // house of the visited (another house), with her (or, said for the house, someone of
            // it of working age) at home or in bed; in vain or broken costs as it says.
            for (const Event& e : s.world->events().between(today, today)) {
                if (e.kind != event_kind::kPromise || static_cast<PersonId>(e.subject) != led || (e.value & 0xFF) != promise_kind::kVisit) continue;
                const auto state = static_cast<std::uint8_t>((e.value >> 8) & 0xFF);
                if (state == promise_state::kOpen || state == promise_state::kRewarned) continue;
                ++visits;
                const auto slot = static_cast<std::size_t>((e.value >> 16) & 0xFF);
                CHECK(slot == agenda_code::kEvening);
                const auto it = std::find_if(before.begin(), before.end(), [&](const LifeSystem::Promise& p) {
                    return p.day == today && p.slot == slot && p.kind == promise_kind::kVisit && p.with == static_cast<PersonId>(e.object);
                });
                REQUIRE(it != before.end());
                CHECK(it->visit_words <= visit_words::kLast);
                if (state != promise_state::kKept) continue;
                ++visits_kept;
                const SlotPlan* mine = s.agenda->plan(led, slot);
                REQUIRE(mine != nullptr);
                CHECK(mine->place == agenda_code::kHome);
                CHECK(mine->place != place_out);
                const PersonId target = it->visit != kNobody ? it->visit : it->with;
                CHECK(house(target) != house(led));
                const LifeSystem::VisitDay& v = s.life->visit_today();
                CHECK(v.day == today);
                REQUIRE(v.host != kNobody);
                CHECK(house(v.host) == house(target));
                if (it->visit_words == visit_words::kOne) CHECK(v.host == target);
                const SlotPlan* theirs = s.agenda->plan(v.host, slot);
                CHECK((s.needs->bedridden(v.host) || (theirs != nullptr && theirs->place == agenda_code::kHome)));
                // P1049: the thanks of that house that evening.
                CHECK(std::any_of(s.life->today().begin(), s.life->today().end(), [&](const LifeSystem::Approach& a) {
                    return a.detail == chat_code::kVisitThanks && a.who == v.host;
                }));
            }
        }
    }
    MESSAGE("facts of her house told: " << own_facts << "; harvest chats of her house: " << own_harvest << "; visits due "
                                        << visits << ", kept " << visits_kept);
    CHECK(own_facts > 20);
    CHECK(own_harvest > 0);
    CHECK(visits > 0);
    CHECK(visits_kept > 0);
}

TEST_CASE("Talk: §12.13-§12.14: the request for food spaced and answered (P972), the work of another house only on it (P1051)") {
    std::int64_t asks = 0, answered = 0, works = 0, works_kept = 0, evening_promises = 0;
    for (const std::uint64_t seed : {3ULL, 7ULL, 11ULL, 42ULL, 5ULL, 9ULL}) {
        FoundingSetup s = life_game(seed);
        Rng rng(seed * 17U);
        std::map<PersonId, std::vector<std::pair<std::int64_t, std::uint8_t>>> asked;  // house -> (day, detail)
        for (int d = 0; d < 365; ++d) {
            answer_tomorrow(*s.world, *s.life, rng);
            OrderRequest food;
            food.day = s.world->days_elapsed() + 1;
            food.kind = order_kind::kTalkAnswer;
            food.target = s.life->led();
            food.params = {0, rng.uniform_int(1, 3), 1, 0};
            (void)s.world->submit_order(food);
            s.world->step_days(1);
            const PersonId led = s.life->led();
            if (led == kNobody) continue;
            const std::int64_t today = s.world->days_elapsed();
            INFO("seed " << seed << ", day " << today);
            for (const LifeSystem::Approach& a : s.life->today()) {
                if (a.motive != approach_code::kFood) continue;
                ++asks;
                // P972: the same house again within comida_dias_misma_casa days only below a week of food, once.
                std::vector<std::pair<std::int64_t, std::uint8_t>>& mine = asked[s.agenda->household_of(a.who)];
                std::erase_if(mine, [&](const auto& x) { return x.first <= today - s.life->data().params.food_same_house_days; });
                if (!mine.empty()) {
                    CHECK(a.detail == 1);
                    CHECK(std::none_of(mine.begin(), mine.end(), [](const auto& x) { return x.second == 1; }));
                }
                mine.emplace_back(today, a.detail);
            }
            for (const Event& e : s.world->events().between(today, today)) {
                if (e.kind == event_kind::kTalkAnswer && ((e.value >> 16) & 0xFF) == kFoodAnswerChat) {
                    ++answered;
                    const auto answer = e.value & 0xFF;
                    // «Lo hablaré en casa»: she knows; nothing promises grain.
                    if (answer == 1) CHECK(((e.value >> 8) & 0xFF) == talk_effect::kKnows);
                    CHECK(((e.value >> 8) & 0xFF) != talk_effect::kPromise);
                }
                if (e.kind != event_kind::kPromise || static_cast<PersonId>(e.subject) != led) continue;
                const auto state = static_cast<std::uint8_t>((e.value >> 8) & 0xFF);
                const auto with = static_cast<PersonId>(e.object);
                // P951, P971: never a promise with her own house out of a request.
                if (state == promise_state::kOpen && (e.value & 0xFF) != promise_kind::kMind && (e.value & 0xFF) != promise_kind::kLoad &&
                    (e.value & 0xFF) != promise_kind::kWood && promise_told_of(e.value) != kNobody) {
                    CHECK(s.agenda->household_of(with) != s.agenda->household_of(led));
                    ++evening_promises;
                }
                if ((e.value & 0xFF) != promise_kind::kWork || s.agenda->household_of(with) == s.agenda->household_of(led)) continue;
                if (state == promise_state::kOpen || state == promise_state::kRewarned) continue;
                ++works;
                if (state != promise_state::kKept) continue;
                ++works_kept;
                const auto slot = static_cast<std::size_t>((e.value >> 16) & 0xFF);
                const ConstructionSystem::Assignment* a = s.construction->task_of(led, slot);
                REQUIRE(a != nullptr);
                const ConstructionSystem::Work* w = s.construction->find(a->work);
                REQUIRE(w != nullptr);
                CHECK(s.agenda->household_of(w->owner) == s.agenda->household_of(with));
            }
        }
        // Saved and loaded at the end, the life goes on identical (the promises with who told them, P971).
        const std::vector<std::byte> bytes = s.world->save();
        FoundingSetup t = life_game(seed + 1000);
        REQUIRE(t.world->load(bytes));
        s.world->step_days(30);
        t.world->step_days(30);
        CHECK(s.world->state_hash() == t.world->state_hash());
    }
    MESSAGE("food asked " << asks << ", answered " << answered << "; work of another house closed " << works << ", kept " << works_kept
                          << "; promises told by another than their house " << evening_promises);
    CHECK(asks > 0);
    CHECK(answered > 0);
    CHECK(works_kept > 0);
}

TEST_CASE("Talk: P1207, the visit that comes for a bed, the convalescence after it and a birth; saved and loaded identical") {
    std::int64_t visits = 0, convalescence = 0, births = 0;
    const std::int32_t days_up = 5;
    for (const std::uint64_t seed : {3ULL, 7ULL, 11ULL, 42ULL, 5ULL, 9ULL, 13ULL, 21ULL}) {
        FoundingSetup s = life_game(seed);
        REQUIRE(s.life->data().params.visitor_convalescence_days == days_up);
        REQUIRE(s.life->data().params.visitor_birth_days == 40);
        Rng rng(seed * 31U);
        std::map<PersonId, std::int64_t> last_bed;  // of her and her house, at dawn
        for (int d = 0; d < 365; ++d) {
            const PersonId led = s.life->led();
            if (led != kNobody) {
                const PersonId house = s.agenda->household_of(led);
                for (const PersonId id : s.world->people().living()) {
                    if ((id == led || (house != kNobody && s.agenda->household_of(id) == house)) && s.needs->bedridden(id)) {
                        last_bed[id] = s.world->days_elapsed() + 1;
                    }
                }
            }
            answer_tomorrow(*s.world, *s.life, rng);
            s.world->step_days(1);
            const LifeSystem::Visitor& v = s.life->visitor_today();
            if (v.who == kNobody || v.day != s.world->days_elapsed()) continue;
            const std::int64_t today = s.world->days_elapsed();
            INFO("seed " << seed << ", day " << today << ", why " << int{v.why});
            ++visits;
            CHECK(v.why >= visitor_why::kBed);
            CHECK(v.why <= visitor_why::kLast);
            CHECK(s.agenda->household_of(v.who) != s.agenda->household_of(s.life->led()));
            if (v.why == visitor_why::kConvalescence) {
                // Up from bed within the days of convalescence (she or someone of her house).
                ++convalescence;
                REQUIRE(last_bed.count(v.about) == 1);
                CHECK(today - last_bed[v.about] >= 1);
                CHECK(today - last_bed[v.about] <= days_up);
            }
            if (v.why == visitor_why::kBirth) {
                ++births;
                CHECK(today - s.world->people().all()[v.about - 1].birth_day < 40);
            }
        }
        // Saved and loaded at the end (the news with the bed of the led, P1207), identical.
        const std::vector<std::byte> bytes = s.world->save();
        FoundingSetup t = life_game(seed + 1000);
        REQUIRE(t.world->load(bytes));
        s.world->step_days(30);
        t.world->step_days(30);
        CHECK(s.world->state_hash() == t.world->state_hash());
    }
    MESSAGE("visits that came " << visits << ", for a convalescence " << convalescence << ", for a birth " << births);
    CHECK(visits > 0);
    CHECK(convalescence > 0);
}

namespace {

// Una vida as galsim_texto plays it (neighbours and conflicts on).
FoundingSetup played_game(std::uint64_t seed) {
    FoundingOptions options;
    options.mode = play_mode::kLife;
    options.neighbours = true;
    options.conflicts = true;
    FoundingSetup setup = create_founding(seed, from_bce(300), GALSIM_DATA_DIR, options);
    REQUIRE_MESSAGE(setup, setup.error);
    for (const PersonId id : setup.world->people().living()) {
        if (!setup.life->can_lead(*setup.world, id)) continue;
        OrderRequest r;
        r.day = setup.world->days_elapsed() + 1;
        r.kind = order_kind::kPersonLead;
        r.target = id;
        REQUIRE(setup.world->submit_order(r) != kNoOrder);
        break;
    }
    setup.world->step_days(1);
    REQUIRE(setup.life->led() != kNobody);
    return setup;
}

// Steps up to `days` days until a chat of template `id` comes; the day it came, or -1.
std::int64_t wait_for(FoundingSetup& s, std::string_view id, std::int64_t days) {
    const TalkData& talk = *s.life->data().talk;
    for (std::int64_t d = 0; d < days; ++d) {
        s.world->step_days(1);
        for (const LifeSystem::TalkLine& l : s.life->talks()) {
            if (l.topic != talk_topic::kNone && talk.templates[l.tmpl].id == id) return s.world->days_elapsed();
        }
    }
    return -1;
}

}  // namespace

// P1240 (conversacion.md §12.20, §12.22): the rare facts of M2b come by their hooks: «hablan de
// irse» (10i), «se va» (10f) and the herd of a dead that goes to the castro (8g, herencia_castro);
// never by who must not say them, never twice the same phrase of one fact (CT9b), and the rumour
// of others waits its delay (P1255).
TEST_CASE("Talk: QA of M2b: 10i, 10f and 8g by their hooks; who tells them, the rumour's delay and CT9b") {
    std::size_t heard_10i = 0, heard_10f = 0, heard_8g = 0, heard_inheritance = 0;
    for (std::uint64_t seed = 1; seed <= 6 && (heard_10i == 0 || heard_10f == 0 || heard_8g == 0 || heard_inheritance == 0); ++seed) {
        FoundingSetup s = played_game(seed);
        World& w = *s.world;
        ConflictSystem& cs = *s.conflicts;
        const PersonId mine = s.agenda->household_of(s.life->led());
        std::vector<PersonId> others;
        for (const HouseFood& h : s.food->houses(w, s.life->castro())) {
            if (s.agenda->household_of(h.house) != mine) others.push_back(h.house);
        }
        REQUIRE(others.size() >= 3);
        const PersonId a = others[0];
        const PersonId b = others[1];
        // The ladder of «se va» (as QC8): a break between them, then the warning.
        const std::uint32_t id = cs.open_test_house_conflict(w, conflict_code::kCauseInsults, a, b, 3, true);
        REQUIRE(id != 0);
        REQUIRE(cs.close_test_conflict(w, id, conflict_code::kBreak));
        REQUIRE(cs.warn_test(w, a, b));
        const std::int64_t warned = w.days_elapsed();
        const std::int64_t at_10i = wait_for(s, "hablan_de_irse", 20);
        if (at_10i >= 0) {
            ++heard_10i;
            // P1255: told after its delay (the warning is of other houses).
            CHECK(at_10i >= warned + 1);
        }
        // The leaving: the warning ends with the house gone (10f).
        if (const LeaveWarning* lw = cs.leave_warning_of(w, a); lw != nullptr && !lw->members.empty()) {
            if (cs.end_warning_test(w, lw->members.front(), true)) heard_10f += wait_for(s, "casa_se_va", 20) >= 0 ? 1U : 0U;
        }
        // P1264: an inheritance between two other houses closed with a payment (10b, arreglo_herencia).
        if (others.size() > 3) {
            const std::uint32_t inh = cs.open_test_house_conflict(w, conflict_code::kCauseInheritance, others[2], others[3], 2, true);
            if (inh != 0 && cs.close_test_conflict(w, inh, conflict_code::kCompensation)) {
                const TalkData& talk = *s.life->data().talk;
                for (std::int64_t d = 0; d < 20 && heard_inheritance == 0; ++d) {
                    w.step_days(1);
                    for (const LifeSystem::TalkLine& l : s.life->talks()) {
                        if (l.topic != talk_topic::kNone && talk.templates[l.tmpl].id == "pleito_arreglado" &&
                            s.life->talk_holds(w, talk_condition_code("arreglo_herencia"), l)) {
                            ++heard_inheritance;
                        }
                    }
                }
            }
        }
        // 8g: a dead of the castro whose herd the castro gives to the poorest house.
        const PersonId c = others.back();
        PersonId dead = kNobody;
        for (const PersonId m : s.life->house_members(w, c)) {
            if (People::age_years(w.people().all()[m - 1], w.days_elapsed()) >= 20) dead = m;
        }
        if (dead != kNobody && s.demography->kill(w, dead, death_cause::kBackground)) {
            const PersonId heir = others.size() > 3 ? others[2] : a;
            w.record_event(event_kind::kHerdInherited, dead, heir, herd_value::pack({1, 0, 0, 0}, herd_value::kToCastro));
            const std::int64_t died = w.days_elapsed();
            const std::int64_t at_8g = wait_for(s, "chisme_herencia", 30);
            if (at_8g >= 0) {
                ++heard_8g;
                CHECK(at_8g >= died + s.life->data().talk->params.inherit_respect_days);  // P852: from the 8th day (the death, the 1st)
                for (const LifeSystem::TalkLine& l : s.life->talks()) {
                    if (l.fact.source != talk_source::kHerdHeir) continue;
                    CHECK_FALSE(s.agenda->household_of(l.who) == s.agenda->household_of(heir));  // a third house
                    CHECK(s.life->talk_holds(w, talk_condition_code("herencia_castro"), l));
                }
            }
        }
    }
    MESSAGE("10i " << heard_10i << ", 10f " << heard_10f << ", 8g " << heard_8g << ", arreglo_herencia " << heard_inheritance);
    CHECK(heard_inheritance > 0);
    CHECK(heard_10i > 0);
    CHECK(heard_10f > 0);
    CHECK(heard_8g > 0);
}

// P1242-P1246 (§12.21), P1255 (§12.22) and the QA of M2b (M1, M3): two years of play.
TEST_CASE("Talk: QA of M2b: the answers of topic 10 by case, her house's dispute, CT9b and the rumour that waits") {
    std::array<std::size_t, 6> cases{};
    std::size_t waited = 0;
    for (std::uint64_t seed = 1; seed <= 4; ++seed) {
        FoundingSetup s = played_game(seed);
        World& w = *s.world;
        // A dispute of her house with another, now and then, so C and D come (P1246).
        std::map<std::tuple<std::uint64_t, int, int>, std::pair<std::int64_t, PersonId>> said;  // CT9b
        Rng rng(seed);
        for (int d = 0; d < 2 * 365; ++d) {
            if (d % 60 == 10) {
                const PersonId mine = s.agenda->household_of(s.life->led());
                for (const HouseFood& h : s.food->houses(w, s.life->castro())) {
                    if (s.agenda->household_of(h.house) == mine || mine == kNobody) continue;
                    (void)s.conflicts->open_test_house_conflict(w, conflict_code::kCauseBorders, mine, h.house, 2, true);
                    break;
                }
            }
            answer_tomorrow(w, *s.life, rng);
            w.step_days(1);
            const std::int64_t today = w.days_elapsed();
            const PersonId led = s.life->led();
            if (led == kNobody) continue;
            const auto same = [&](PersonId x, PersonId y) {
                return x != kNobody && y != kNobody && s.agenda->household_of(x) != kNobody && s.agenda->household_of(x) == s.agenda->household_of(y);
            };
            for (const LifeSystem::TalkLine& l : s.life->talks()) {
                if (l.topic == talk_topic::kNone) continue;
                const auto key = std::make_tuple(l.fact.key, static_cast<int>(l.tmpl), static_cast<int>(l.text));
                if (const auto it = said.find(key); it != said.end() && it->second.second != l.who) {
                    CHECK_MESSAGE(it->second.first <= today - s.life->data().talk->params.same_phrase_fact_days, "CT9b");
                }
                said[key] = {today, l.who};
                const std::uint8_t c = s.life->dispute_case(w, l);
                ++cases[c];
                if (l.fact.source == talk_source::kLeaves) CHECK(c != dispute_case::kClosed);  // P1260: «se va» is never A
                if (!LifeSystem::is_dispute_source(l.fact.source)) continue;
                const bool hers = same(l.fact.house, led) || same(l.fact.other, led);
                CHECK_FALSE((hers && same(l.who, led)));  // M1: not from her own house
                if (hers && l.fact.source == talk_source::kDisputeOpen) CHECK_FALSE((same(l.who, l.fact.house) || same(l.who, l.fact.other)));
                // The answers offered are those of the case; the 3rd only in C and E.
                CHECK(s.life->answer_open(w, l, 3) == (LifeSystem::dispute_answers(c) == 3));
                // P1255: a rumour of others is not told before its delay.
                if (const std::int64_t wait = s.life->rumor_wait(w, l.fact, l.who); wait > 0) {
                    CHECK(today >= l.fact.day + wait);
                    ++waited;
                }
            }
        }
    }
    MESSAGE("by case: A " << cases[1] << ", B " << cases[2] << ", C " << cases[3] << ", D " << cases[4] << ", E " << cases[5]
                          << "; rumours that waited " << waited);
    CHECK(cases[dispute_case::kClosed] > 0);
    CHECK(cases[dispute_case::kParty] > 0);
    CHECK(cases[dispute_case::kYourHouse] > 0);
    CHECK(cases[dispute_case::kThird] > 0);
    CHECK(waited > 0);
}

// P1289, P1290 (calidad 0082, RC1): the answers of topic 1 by group of templates, and the lines that ask
// for nothing: they never cut, have no answer and an answer sent to them is not taken.
TEST_CASE("Talk: answers by group (P1289) and lines without answer (P1290)") {
    const AgendaLoadResult agenda = load_agenda(std::string(GALSIM_DATA_DIR) + "/actividades.json",
                                                *load_farming(GALSIM_DATA_DIR).data);
    REQUIRE_MESSAGE(agenda, agenda.error);
    const TalkLoadResult loaded = load_talk(std::string(GALSIM_DATA_DIR) + "/charla.json", *agenda.data);
    REQUIRE_MESSAGE(loaded, loaded.error);
    const TalkData& talk = *loaded.data;
    // The weather templates answer with the weather's group; the harvest ones, with the topic's own.
    const auto group_of = [&](std::string_view id) {
        const TalkTemplate* t = talk.find(id);
        REQUIRE(t != nullptr);
        return talk.answers_of(t->topic, static_cast<std::uint8_t>(t - talk.templates.data()), false)[0].id;
    };
    CHECK(group_of("tiempo_lluvia") == "lena_a_mano");
    CHECK(group_of("helada") == "lena_a_mano");
    CHECK(group_of("cosecha_otra") == "y_la_vuestra");
    // P1354 (RC3): the rain in the harvest, her own harvest done and the praise, each with its group.
    CHECK(group_of("siega_lluvia") == "os_ayudo");
    CHECK(group_of("cosecha_propia") == "ha_dado_bien");
    CHECK(group_of("chisme_habilidad") == "se_lo_ha_ganado");
    CHECK(group_of("chisme_contagio") == "quien_lo_dice");
    // P1355 (Q2-12): the marks of §15.1 of the bank, and «sin_sujeto» on what names nobody.
    const auto text_of = [&](std::string_view id, std::size_t i) -> const TalkText& {
        const TalkTemplate* t = talk.find(id);
        REQUIRE(t != nullptr);
        REQUIRE(i < t->texts.size());
        return t->texts[i];
    };
    CHECK(text_of("fiebre", 3).witness);     // 2a-4, the case of the QA
    CHECK_FALSE(text_of("fiebre", 5).witness);
    CHECK(text_of("chisme_habilidad", 0).hearsay);  // 8a-1
    CHECK(text_of("chisme_habilidad", 1).witness);  // 8a-2
    std::size_t witnesses = 0, hearsay = 0, no_subject = 0;
    for (const TalkTemplate& t : talk.templates) {
        for (const TalkText& x : t.texts) {
            witnesses += x.witness ? 1U : 0U;
            hearsay += x.hearsay ? 1U : 0U;
            no_subject += x.no_subject ? 1U : 0U;
            CHECK_FALSE((x.witness && x.hearsay));
            const bool named = x.text.find("{persona}") != std::string::npos || x.text.find("{los_de}") != std::string::npos ||
                               x.text.find("{casa}") != std::string::npos || x.text.find("{fuera}") != std::string::npos;
            if (named) CHECK_FALSE(x.no_subject);
        }
    }
    CHECK(witnesses > 40);
    CHECK(hearsay > 10);
    CHECK(no_subject > 0);
    CHECK(group_of("faena") == "necesitais_manos");
    CHECK(group_of("anio_bellota_mala") == "como_andais_grano");
    CHECK(group_of("matanza_larga") == "como_andais_invierno");
    std::size_t silent = 0;
    for (const TalkTemplate& t : talk.templates) {
        for (const TalkText& x : t.texts) silent += x.no_answer ? 1U : 0U;
    }
    CHECK(silent == 6);
    // A group that does not exist, and «sin_respuesta» in an answer, are refused.
    std::ifstream file(std::string(GALSIM_DATA_DIR) + "/charla.json", std::ios::binary);
    std::ostringstream read;
    read << file.rdbuf();
    std::string bad = read.str();
    const std::size_t at = bad.find("\"grupo_respuesta\": \"tiempo\"");
    REQUIRE(at != std::string::npos);
    bad.replace(at, std::string("\"grupo_respuesta\": \"tiempo\"").size(), "\"grupo_respuesta\": \"nada\"");
    json::ParseResult bad_doc = json::parse(bad);
    REQUIRE(bad_doc);
    CHECK_FALSE(talk_from_json(*bad_doc.value, *agenda.data));

    // In the game: the lines heard without answer never cut nor take an answer.
    FoundingSetup s = life_game(10);  // a «callada» says «Agua otra vez.» on day 28
    std::size_t heard = 0;
    for (int d = 0; d < 400 && heard < 3; ++d) {
        for (int n = 0; n < 3; ++n) {
            OrderRequest r;
            r.day = s.world->days_elapsed() + 1;
            r.kind = order_kind::kTalkAnswer;
            r.target = s.life->led();
            r.params = {n, 1, 0, 0};
            (void)s.world->submit_order(r);
        }
        s.world->step_days(1);
        for (const LifeSystem::TalkLine& l : s.life->talks()) {
            if (!talk.no_answer(l.tmpl, l.text)) continue;
            ++heard;
            CHECK_FALSE(l.cuts);
            CHECK(l.answer == 0);
            for (std::uint8_t a = 1; a <= 3; ++a) CHECK_FALSE(s.life->answer_open(*s.world, l, a));
        }
    }
    MESSAGE("lines without answer heard: " << heard);
    CHECK(heard > 0);
}
