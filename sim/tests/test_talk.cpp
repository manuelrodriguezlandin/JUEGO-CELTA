// The topics of the chats of "Una vida" (M2; conversacion.md §12, ADR 0070).

#include <doctest.h>

#include <cstdint>
#include <string>
#include <vector>

#include "galsim/agenda.hpp"
#include "galsim/event_kinds.hpp"
#include "galsim/life.hpp"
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
        CHECK(t.texts.size() >= 6);
        for (const TalkText& x : t.texts) CHECK((x.condition == kNoCondition || x.condition < kTalkConditionCount));
    }
    // P925: the «primera_vez» texts, only in topics 2, 3, 4, 6 and 7 and never every text of a template.
    std::size_t firsts = 0;
    for (const TalkTemplate& t : talk.data->templates) {
        std::size_t n = 0;
        for (const TalkText& x : t.texts) n += x.first_time ? 1 : 0;
        firsts += n;
        if (n > 0) {
            CHECK((t.topic == 2 || t.topic == 3 || t.topic == 4 || t.topic == 6 || t.topic == 7));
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
            if (cut < 2 || l.grave) continue;
            ++seconds;
            const bool other = l.fact.house == kNobody || s.agenda->household_of(l.fact.house) != s.agenda->household_of(s.life->led());
            CHECK(((l.topic == talk_topic::kIllHungry && other) || l.topic == talk_topic::kLifeEvent || l.topic == talk_topic::kErrand ||
                   l.topic == talk_topic::kGrievance || l.topic == talk_topic::kGossip));
        }
        CHECK(cut <= static_cast<std::size_t>(s.life->data().params.chats_that_cut) + 3U);
    }
    MESSAGE("second cuts by an unexpected topic: " << seconds);
}
