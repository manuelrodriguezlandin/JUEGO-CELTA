// galsim_life_criteria --charla: the criteria of the chats with a topic (M2;
// conversacion.md §8.2 and §12.5). Una vida, the led person following her
// house; odd seeds answer by default, even seeds at random (orders 607 for the
// next day's first three chats). R2, CH5 and CH8 are those of the main pass
// (the chats have topics there too).
//   CH1  chats with a topic (not the 0) >= 85 %
//   CH2  distinct topics every 7 days >= 4 on average; no topic > 35 % of a year (until M2b,
//        P967: >= 2.5; the top topic <= 50 % in the 90th percentile of the years and <= 58 %
//        in the worst, shown with its seed, year and whether it had harvest rain or a storm)
//   CH3  same topic and matter within 7 days: 0; same topic within 7 days <= 3 (p95)
//   CH4  unexpected (2 of another house, 3, 6, 7, 8, 10) every 7 days: 1.7-4 (P1160, P1218)
//   CT7  new requests a day 0.3-1; promises kept by the default routine >= 90 %
//   CT8  rise of a house's trust in a year by chats only <= +10
//   CT9  the same phrase of the same person within 10 days: 0
//   CT12 every condition of the closed list true at least once (but those without data yet)
//   CT13 the spread of the thresholds (§12.5)
//   CT14 a character text said by someone who does not have it: 0
//   CH12 (§12.9, P947) days with nothing to decide a week: mean <= 2.0, summer (VI-VIII) and
//        winter (XII-II) <= 2.5 each; until M2b (P959) <= 2.2 and <= 2.8 (P1052: 2.81-2.9 in summer
//        is shown as «hasta M2b»). Something to decide: a chat with a topic (cut or in
//        passing), an approach that is not a chat, a cut of her body, house, storm, assembly
//        or conflict; not the company lines, a task done nor the night's news (QA 1 of M2);
//        the request for food counts since it has answers (P972; P974 left it out before).
//   CH12b the same without the weather (topic 1) nor «¿cómo estás?» (shown, not judged)
//   CH12c (P974) CH12 of the led people who spend at home at least 2 slots in 3 (shown, not judged)
//   CT16 (P961) 7e reproaches of her house for a slot of a promise kept without a warning kept: 0
//   CT17 promises to her own house out of topic 9; 7e of her house in a slot promised to it (P951): 0
//   CT18 promises kept with their line the same day: 100 %; thanks per promise <= 1 (P952)
//   CT19 the same gossip of a trade (person and skill) within 30 days (P953): 0
//   CT20 «me dijiste que no» without a «No» answered (P954): 0
//   CT21 evenings of an empty day (P949) <= 0.45 a day
//   CT22 (P966) slots left with a warning whose task left is the one warned of (after the dawn
//        correction) >= 95 %
//   CT23 (P966) promises whose task of her house changed by their day without the dawn line: 0
//   CT24 (P969) 7e reproaches: <= 1 per led person and week; mean <= 8 per game and year
//   CT25 (P971) promises of the evening with who tells it: 0; promises kept without being with the
//        person or on the work: 0 (CT28 a and CT31 a)
//   CT26 (P972) the same house asks her for food twice within 14 days without being below 7 days: 0
//   CT27 (P1048) visits kept / (kept + in vain) >= 70 %; broken <= 10 % of all (by week and topic)
//   CT28 (P1048) visits kept without the visited (or someone of her house) at home: 0; in vain with a cost: 0
//   CT29 (P1049) visits kept with their line and their thanks that evening: 100 %; thanks for a visit later: 0
//   CT30 (P1049) in an evening of a visit, chats of who is not of the visited house: 0; the evening of an
//        empty day (P949) on a day of a visit: 0
//   CT31 (P1051) promises of a hand in another house's work kept on another work: 0; in vain with a cost: 0
//   --sin-ritmo: without P948 and P949 (the before of §12.9).
//   QA 3 of M2 (§12.16, P1164-P1177):
//   P1164 promises void with the visited alive in the castro (the dawn said «Vas…»): 0; in vain after
//        dawn for an illness she already had at dawn: 0
//   P1165 «Mañana iré a echarles una mano» offered without a work to work on tomorrow: 0
//   P1169 CH12 also by batch: CH12-no (the default batch, who does not promise) by season (not judged)
//   P1170 CT21 and the evenings of her own house (P973) by season (not judged)
//   VV1  visits that come a week, by season and motive, and how many bring a chat with a topic (not judged)
//   VV2  incoherences of the visit that comes: 0 each
//   VV3  CH12c and CH12-no against the before (--sin-visitas): shown, not judged (P1207); only the
//        mean of CH12 must not rise against --sin-visitas (judged by hand)
//   VV1 P1222: the neighbours who come for a birth, and the puerperia of her house without any visit (not judged)
//   P1164b (P1223): the text against the world: in vain and there, kept and not there, in vain at dawn and
//        there, the slot in vain reproached or costing trust: 0 each
//   P1210 promises void without a line, by motive and kind: not judged if <= 2, else a warning
//   CT30 extended: a promised visit and a visit that comes the same evening: 0
//   --sin-visitas: without P1175 (the before of VV3).
//   M2b (conversacion.md §13.5, P1160-P1161): final thresholds (no «until M2b»): CH2 >= 2.7, p90 <= 45 %,
//   worst <= 58 %; CH4 1.7-4; CH12 <= 2.2 mean and <= 2.8 the worst season.
//   CB1  every M2b template said at least once (the rare ones, 1l, 8g, 10e, 10f, 10i, and the texts
//        deslinde, juramento, ruptura, arreglo_herencia and apartada_con_ninos, only with --m2b-largo, 20 × 6)
//   CB2  a «primera_vez» text about a fact the night already told (10d-10f, 2g): 0 (the night's filter of
//        P1151 is one definition with the text, TextGame::night_by_chat)
//   CB3  who must not speak: 7h-7l about the led person; 10e/10f/10i by its house; 8g before the 8th day or by
//        the dead's or the receiving house; 10d after a mortal wound; 2g of a mortal wound: 0 each
//   CB4  disputes A and B of other houses she gets to know within their validity: 60-95 % (P1238); CB4b the
//        days from the event until she hears of it, median 2-7 (not judged until the QA)
//   CB5  complaints inside and disputes (7 of a 67, 10, 2g) among the chats with a topic: 2-8 %
//   CB6  replies to «¿de parte de quién?» (case E): lado_propio, with a side, sin_lado (not judged)
//   QA of M2b (conversacion.md §12.21-§12.22, P1244-P1246, P1255):
//   CT9b the same phrase (template and text) of the same fact said by another person within 14 days: 0
//   CB2c a «primera_vez» text of 7h-7l about a fact of her own house (the night told it): 0
//   CB4b split: the disputes of others (median 2-5, not judged) and those of her house (about 1)
//   CB7  chats of topic 10 by case A-E (P1242), not judged
//   D6   (P1640) from when a death of her house is known (house_at_death; the dawn, a death of hunger the
//        next day) to the end of her mourning: chats of topics 4, 5, 8 and 10, evenings of P949 and
//        promises of work offered (an open answer whose promise_for has a task): 0; D6a the day of
//        the death alone: 0; «AVISO: muestra corta» under 20 deaths (DUELO_DETALLE=1 gives the cases)

#include <algorithm>
#include <tuple>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "galsim/agenda.hpp"
#include "galsim/assembly.hpp"
#include "galsim/calendar.hpp"
#include "galsim/construction.hpp"
#include "galsim/demography.hpp"
#include "galsim/event_kinds.hpp"
#include "galsim/food.hpp"
#include "galsim/life.hpp"
#include "galsim/needs.hpp"
#include "galsim/scenario.hpp"
#include "galsim/talk.hpp"

namespace galsim {
extern bool g_life_trade;  // main.cpp: --trueque (E3c, E-M27)
namespace {

// DUELO_DETALLE=1 prints the cases of D6 (std::getenv is C4996 on MSVC: _dupenv_s there).
bool mourning_detail() {
#ifdef _MSC_VER
    char* value = nullptr;
    std::size_t length = 0;
    const bool set = _dupenv_s(&value, &length, "DUELO_DETALLE") == 0 && value != nullptr;
    std::free(value);
    return set;
#else
    return std::getenv("DUELO_DETALLE") != nullptr;
#endif
}

// The led person's levels and exposure just before the needs (as the main pass), for life_cuts.
class StartWatch final : public SystemObserver {
public:
    StartWatch(const World& world, const NeedsSystem& needs, std::size_t index, DayStart& start)
        : world_(world), needs_(needs), index_(index), start_(start) {}
    PersonId led = kNobody;
    void before(std::size_t index) override {
        if (index != index_ || led == kNobody || needs_.person(led) == nullptr) return;
        for (std::size_t s = 0; s < agenda_code::kSlots; ++s) start_.levels[s] = needs_.level_at(world_, led, s);
        start_.exposure = needs_.exposure(world_, led);
    }
    void after(std::size_t /*index*/) override {}

private:
    const World& world_;
    const NeedsSystem& needs_;
    std::size_t index_;
    DayStart& start_;
};

}  // namespace

int talk_criteria(int seeds, int years, const std::string& data_dir, bool check, bool rhythm, bool visitors, bool played,
                  bool m2b_long) {
    // M2b (P1161): CB1-CB6.
    std::array<std::int64_t, kTalkConditionCount> cb1_cond{};  // conditions of the texts said in M2b lines
    std::int64_t cb2 = 0, cb5 = 0;
    std::array<std::int64_t, 5> cb3{};
    std::array<std::int64_t, 3> cb6{};  // own side, with a side, none
    std::int64_t ct9b = 0, cb2c = 0;
    std::int32_t ct9b_days = 14;
    std::array<std::int64_t, 6> cb7{};       // P1246: by dispute_case (0 none .. 5 E)
    std::vector<std::int64_t> cb4b_mine;     // P1255: days until she hears of a dispute of her house
    std::int64_t cb4_all = 0, cb4_known = 0;
    std::array<std::int64_t, 3> herd8g{};  // P1240: 73 to kin, to the castro, of a dead of the castro
    std::vector<std::int64_t> cb4b_days;  // P1238: days from the event to the day she hears of it
    std::vector<TalkTemplate> templates_seen;  // the templates (the same data every seed)
    std::int64_t talks = 0, topic_talks = 0, days = 0, unexpected = 0, requests = 0, kept = 0, closed = 0;
    std::int64_t ch3_complaint = 0;  // P1261: the same complaint (topic 7) from the same person within 10 days
    std::int64_t ch3_matter = 0, ct9 = 0, ct14 = 0, weeks = 0, topics_week_sum = 0;
    std::vector<std::int64_t> same_topic_week;
    // P967: the top topic's share of every year of play (with > 50 chats), and its weather.
    struct YearTop {
        double share;
        std::size_t topic;
        int seed;
        std::int64_t year;
        bool harvest_rain;
        bool storm;
    };
    std::vector<YearTop> year_tops;
    std::int32_t ct8_max = 0;
    std::array<std::int64_t, talk_topic::kTopics> by_topic{};
    std::array<std::int64_t, kTalkConditionCount> holds{};
    std::array<std::int64_t, 3> food{};  // bien, justa, no llega (on topic 1 lines)
    std::array<std::int64_t, 3> work{};  // empezada, a medias, casi (on topic 4 lines)
    std::int64_t acorn_years = 0, acorn_good = 0, acorn_bad = 0;
    std::array<std::int64_t, 4> character{};
    std::int64_t people = 0;
    std::map<std::string, std::int64_t> by_template;
    std::int64_t helps = 0, company = 0, company_cuts = 0, seconds = 0;
    std::array<std::int64_t, talk_source::kSources> funnel_created{}, funnel_tellable{}, funnel_told{};
    // §12.9: CH12 by season (0 all, 1 summer VI-VIII, 2 winter XII-II), CH12b, CT16-CT21.
    std::array<std::int64_t, 3> ch12_days{}, ch12_empty{}, ch12b_empty{};
    // P974: CH12c, by led person (seed, id): slots at home, slots, and days and empty days by season.
    struct AtHome {
        std::int64_t home = 0, slots = 0;
        std::array<std::int64_t, 3> days{}, empty{};
    };
    std::map<std::pair<int, PersonId>, AtHome> at_home;
    std::array<std::int64_t, 4> visits{};           // P1048: visits kept, in vain, broken, void
    std::array<std::int64_t, 2> visits_topic{};     // P1048: of topic 2 (the person) and 3 (the house)
    // RC1 (P1289, P1290): answered lines of topic 1 with an answer of another group or a line without answer;
    // «¿Y la vuestra cómo viene?» after a weather template (Uxía's measure); answered of topic 1; heard without answer.
    std::int64_t rc1 = 0, rc1_yours = 0, rc1_answered = 0, rc1_silent = 0;
    std::int64_t rc2 = 0, rc2b = 0, rc2_heard = 0;  // P1355
    std::int64_t ct25a = 0, ct28a = 0, ct28b = 0, ct29_kept = 0, ct29_thanked = 0, ct29b = 0, ct30a = 0, ct30b = 0;
    std::int64_t ct31a = 0, ct31b = 0, works_kept = 0, works_vain = 0, works_broken = 0, ct26 = 0, food_asks = 0, food_answers = 0;
    std::int64_t evening_promises = 0;
    std::array<std::int64_t, 3> ch12_food_empty{};  // CH12 counting the request for food (the before of P974)
    std::int64_t empty_before = 0, evenings = 0, house_cuts = 0;
    std::int64_t ct16 = 0, ct16_warned = 0, ct16_left = 0, ct16_unwarned_left = 0, promises_made = 0, reproach_named = 0, ct16_other_task = 0;
    std::int64_t helped_day = 0, helped_evening = 0, work_topic_evening = 0;  // P957
    std::int64_t ct17a = 0, ct17b = 0, ct18_kept = 0, ct18_lines = 0, ct18_thanks = 0, ct18_extra = 0;
    std::int64_t ct19 = 0, ct20 = 0, ct20_default = 0, reproach_7e = 0;
    // P966: CT22 (slots left with a warning, and with the task warned of), CT23 (changes without
    // the dawn line, of all changes to a task), the dawn corrections and their cuts.
    std::int64_t ct22_left = 0, ct22_same = 0, ct23 = 0, ct23_changed = 0, rewarned = 0, rewarned_dropped = 0, dawn_cuts = 0,
                 dawn_cut_days = 0;
    // QA 3 of M2: P1164, P1165, P1169 (CH12 of the default batch by season), P1170 (CT21 and P973
    // by season), VV1 (by season 0 all/1 summer/2 winter and motive 1-3), VV2, CT30 extended.
    std::int64_t p1164_void = 0, p1164_known = 0, dawn_vain = 0, night_vain = 0, p1165 = 0, ct30c = 0;
    // P1210: voids by motive (0 she is no longer led, 1 the person died, 2 gone from the castro,
    // 3 alive in the castro, 4 of them now of her house) and, without a line (2 and 3), by kind.
    std::array<std::int64_t, 5> p1210{};
    std::array<std::int64_t, promise_kind::kLast + 1> p1210_kind{};
    std::array<std::int64_t, 3> ch12no_days{}, ch12no_empty{}, ct21_season{}, p973_season{}, season_days{};
    std::array<std::int64_t, 3> vv1_season{};
    std::array<std::int64_t, 5> vv1_why{};
    // QA 4 (§12.19): P1222, the neighbour who comes for a birth and the puerperia without any visit
    // (baby -> last day of the window, whether anyone came); P1223, P1164b a-d.
    std::int64_t vv1_neighbour = 0, puerperia = 0, puerperia_alone = 0;
    std::map<PersonId, std::pair<std::int64_t, bool>> puerperium_open;
    std::array<std::int64_t, 4> p1164b{};
    std::vector<std::pair<std::int64_t, std::uint8_t>> vain_slots;  // (day, slot) of her promises in vain
    std::vector<std::uint64_t> p1164b_facts;                       // reproach facts already counted
    std::int64_t vv1_topic = 0, vv1_you = 0, vv2_plan = 0, vv2_bed = 0, vv2_age = 0, vv2_visited = 0, vv2_fact = 0, vv2_twice = 0, vv2_week = 0;
    // P969: CT24, the 7e reproaches per led person and week (worst week, weeks over one).
    std::int64_t ct24_max_week = 0, ct24_weeks_over = 0;
    // CT32 (P1464): the thefts against another house with a day of talk in the 14 after, and those
    // with a 10g line in them; the 10g lines that name whom the castro does not know.
    std::int64_t ct32_cases = 0, ct32_heard = 0, ct32_lines = 0, ct32_leak = 0;
    // P1477: CT32b, a 10g line of the same step and case to the same person again; CT32c, a
    // closing line («se ha arreglado») of a house with another theft open (ConflictSystem::case_open).
    std::int64_t ct32b = 0, ct32c = 0, ct32_partial = 0;
    FoundingOptions options;
    options.mode = play_mode::kLife;
    if (played) {  // P1162: as galsim_texto plays Una vida (never the command)
        options.neighbours = true;
        options.conflicts = true;
        options.mountain = true;
        options.larder = true;
    }
    // D6, D6a (P1640): from when the death of someone of her house is known (the dawn; a death of
    // hunger, the next day) to the end of her mourning, the talk of topics 4, 5, 8 and 10, the
    // evenings of P949 and the promises of work offered (an open answer with a task): 0.
    struct D6Count {
        std::int64_t topics = 0, evenings = 0, work = 0, work_inside = 0, days = 0;
    };
    D6Count d6, d6a;
    std::int64_t d6_deaths = 0, d6_hunger = 0;
    options.trade = g_life_trade;  // E3c: CH12 with the barter against without it (E-M27)
    for (int seed = 1; seed <= seeds; ++seed) {
        FoundingSetup s = create_founding(static_cast<std::uint64_t>(seed), from_bce(300), data_dir, options);
        if (!s) {
            std::fprintf(stderr, "%s\n", s.error.c_str());
            return 1;
        }
        World& w = *s.world;
        LifeSystem& life = *s.life;
        if (!life.data().talk) return 1;
        const TalkData& talk = *life.data().talk;
        if (templates_seen.empty()) templates_seen = talk.templates;
        ct9b_days = talk.params.same_phrase_fact_days;
        life.set_talk_funnel(true);
        life.set_evening_news(rhythm);
        life.set_house_cuts(rhythm);
        life.set_visitors(visitors);
        std::map<std::pair<std::uint8_t, PersonId>, std::vector<PersonId>> vv2_came;  // VV2: (why, about) -> houses
        std::vector<std::int64_t> visitor_days;                                       // VV2: days a visit came
        std::map<PersonId, std::int64_t> last_bed;                                    // VV2 (P1207): last day in bed at dawn
        std::map<std::uint32_t, std::int64_t> cb4_open;                               // CB4: disputes of other houses (id -> day)
        std::map<std::uint32_t, std::int64_t> cb4_heard;  // id -> the day she first heard of it (CB4b)
        std::map<std::uint32_t, std::int64_t> mine_open, mine_heard;  // P1255: the disputes of her house
        std::map<std::tuple<std::uint64_t, int, int>, std::pair<std::int64_t, PersonId>> fact_phrase;
        std::map<std::pair<PersonId, std::uint64_t>, std::int64_t> complaint_day;  // P1261  // CT9b: (key, tmpl, text) -> (day, who)
        std::map<std::tuple<std::int64_t, std::uint64_t, std::uint64_t>, std::uint32_t> cb4_of67;  // (day, offended, pointed) -> id
        std::vector<std::int64_t> ct32_talk_days;
        std::map<std::uint32_t, std::int64_t> ct32_first;  // case -> first day a 10g line of it came
        std::map<std::uint32_t, PersonId> ct32_led;        // case -> the led person the night of the theft
        std::set<std::pair<PersonId, std::uint64_t>> ct32_said;  // (led person, fact key) of the 10g lines heard
        std::size_t needs_index = w.system_count();
        for (std::size_t i = 0; i < w.system_count(); ++i) {
            if (w.system_name(i) == "needs") needs_index = i;
        }
        DayStart start;
        StartWatch watch(w, *s.needs, needs_index, start);
        w.set_observer(&watch);
        struct Due {
            std::int64_t day;
            std::uint8_t slot;
            bool warned;
            std::uint8_t task;  // the task the warning named (P961)
            LifeSystem::Promise promise;  // P966: to read the task it leaves on its day (CT23)
        };
        std::vector<Due> due;                                       // CT16
        std::vector<std::pair<std::int64_t, std::pair<std::uint8_t, PersonId>>> kept_with;  // CT17b, CT18: (day, (slot, with))
        std::vector<std::pair<std::int64_t, std::pair<std::uint8_t, std::int64_t>>> kept_warned;  // CT16: (day, (slot, warned))
        std::vector<std::pair<std::int64_t, PersonId>> thanks_owed;  // CT18: (day kept, with)
        std::map<std::pair<PersonId, std::int64_t>, std::int64_t> gossip_day;  // CT19
        std::vector<PersonId> said_no;                               // CT20: whom she answered «No»
        std::map<PersonId, std::vector<std::pair<std::int64_t, std::uint8_t>>> food_asked_by;  // CT26: house -> (day, detail)
        std::vector<std::pair<std::int64_t, PersonId>> visit_thanked;  // CT29 b: (day kept, with) of the visits
        for (const PersonId id : w.people().living()) {
            if (!life.can_lead(w, id)) continue;
            OrderRequest r;
            r.day = w.days_elapsed() + 1;
            r.kind = order_kind::kPersonLead;
            r.target = id;
            (void)w.submit_order(r);
            break;
        }
        const bool random = seed % 2 == 0;
        Rng answers(static_cast<std::uint64_t>(seed) * 7919U);
        Rng food_answers_rng(static_cast<std::uint64_t>(seed) * 7919U + 1U);  // P972: the request for food (its own draws)
        std::vector<std::pair<std::int64_t, std::pair<std::uint64_t, std::uint8_t>>> recent;  // (day, (key, topic))
        std::map<std::pair<PersonId, std::pair<int, int>>, std::int64_t> phrase_day;
        std::map<PersonId, std::int32_t> trust_year;
        std::set<std::uint8_t> week_topics;
        std::array<std::int64_t, talk_topic::kTopics> year_topics{};
        std::int64_t year_total = 0;
        bool year_harvest_rain = false, year_storm = false;  // P967
        const std::int64_t first = w.days_elapsed();
        std::map<std::pair<PersonId, std::int64_t>, std::int64_t> reproach_week;  // CT24: (led, week) -> 7e
        std::vector<PersonId> d6_dead;  // the deaths of her house mourned (this led person)
        PersonId d6_led = kNobody;
        std::int64_t d6_from = 1, d6_until = 0, d6_day = -1;
        for (std::int64_t d = 0; d < years * kDaysPerYear; ++d) {
            if (random && life.led() != kNobody) {
                for (int n = 0; n < 3; ++n) {
                    OrderRequest r;
                    r.day = w.days_elapsed() + 1;
                    r.kind = order_kind::kTalkAnswer;
                    r.target = life.led();
                    r.params = {n, answers.uniform_int(1, 3), 0, 0};
                    (void)w.submit_order(r);
                }
                OrderRequest f;
                f.day = w.days_elapsed() + 1;
                f.kind = order_kind::kTalkAnswer;
                f.target = life.led();
                f.params = {0, food_answers_rng.uniform_int(1, 3), 1, 0};
                (void)w.submit_order(f);
            }
            if (life.led() == kNobody) {
                for (const PersonId id : w.people().living()) {
                    if (!life.can_lead(w, id)) continue;
                    OrderRequest r;
                    r.day = w.days_elapsed() + 1;
                    r.kind = order_kind::kPersonLead;
                    r.target = id;
                    (void)w.submit_order(r);
                    break;
                }
            }
            const PersonId led_before = life.led();
            const PersonId house_before = led_before != kNobody ? s.agenda->household_of(led_before) : kNobody;
            watch.led = led_before;
            start = DayStart{};
            if (led_before != kNobody) {
                start.hunger_days = s.food->hunger_of(led_before);
                const NeedsSystem::PersonNeeds* n = s.needs->person(led_before);
                start.health = n != nullptr ? n->health : needs_code::kHealthy;
                const PersonId house = s.agenda->household_of(led_before);
                for (const PersonId id : w.people().living()) {
                    if (id != led_before && house != kNobody && s.agenda->household_of(id) == house) start.housemates.push_back(id);
                }
            }
            std::set<PersonId> bed_at_dawn;  // VV2: who is in bed at dawn (before the day)
            for (const PersonId id : start.housemates) {
                if (s.needs->bedridden(id)) bed_at_dawn.insert(id);
            }
            if (led_before != kNobody && s.needs->bedridden(led_before)) bed_at_dawn.insert(led_before);  // P1207: she counts
            for (const PersonId id : bed_at_dawn) last_bed[id] = w.days_elapsed() + 1;
            w.step_days(1);
            const std::int64_t today = w.days_elapsed();
            ++days;
            if (led_before != kNobody && life.led() == led_before) {
                if (d6_led != led_before) {
                    d6_led = led_before;
                    d6_dead.clear();
                    d6_until = -1;
                }
                for (const Event& e : w.events().between(today, today)) {
                    if (e.kind != event_kind::kDeath || e.subject == led_before || house_before == kNobody ||
                        s.agenda->house_at_death(static_cast<PersonId>(e.subject)) != house_before) {
                        continue;
                    }
                    d6_dead.push_back(static_cast<PersonId>(e.subject));
                    if (e.value == death_cause::kHunger) {
                        ++d6_hunger;  // the food kills during the day: known from the next day
                        if (d6_until < today) d6_from = today + 1;
                        continue;
                    }
                    ++d6_deaths;
                    if (d6_until < today) d6_from = today;
                    d6_until = std::max(d6_until, today);
                    d6_day = today;
                }
                for (const AgendaSystem::Mourner& m : s.agenda->mourners()) {
                    if (m.person == led_before && std::find(d6_dead.begin(), d6_dead.end(), m.dead) != d6_dead.end()) {
                        d6_until = std::max(d6_until, m.last);
                    }
                }
                if (today >= d6_from && today <= d6_until) {
                    for (D6Count* c : {&d6, &d6a}) {
                        if (c == &d6a && today != d6_day) continue;
                        ++c->days;
                        for (const LifeSystem::TalkLine& l : life.talks()) {
                            const bool grave = l.topic == talk_topic::kWork || l.topic == talk_topic::kAssembly ||
                                               l.topic == talk_topic::kGossip || l.topic == talk_topic::kDispute;
                            c->topics += grave ? 1 : 0;
                            c->evenings += l.evening ? 1 : 0;
                            bool offers = false;
                            std::int64_t due_day = 0;
                            for (std::uint8_t a = 1; a <= 3 && !offers; ++a) {
                                if (!life.answer_open(w, l, a)) continue;
                                const std::optional<LifeSystem::Promise> pr = life.promise_for(w, l, a);
                                offers = pr.has_value() && life.counts_as_task(pr->activity);
                                due_day = offers ? pr->day : 0;
                            }
                            c->work += offers ? 1 : 0;
                            c->work_inside += offers && due_day <= d6_until ? 1 : 0;
                            if (mourning_detail() && (grave || l.evening || offers)) {
                                std::printf("    D6 semilla %d día %lld: %u tema %u plantilla %u%s%s (duelo hasta %lld)\n", seed, static_cast<long long>(today),
                                            l.who, l.topic, l.tmpl, l.evening ? " (velada)" : "",
                                            offers ? (" (compromiso de trabajo para el día " + std::to_string(due_day) + ")").c_str() : "",
                                            static_cast<long long>(d6_until));
                            }
                        }
                    }
                }
            }
            // CB4: the disputes of the day between other houses (A) or a neighbour and another house (B).
            for (const Event& e : w.events().between(today - 1, today - 1)) {
                // P1240: the funnel of 8g, from its events (73 to kin, to the castro; with heads; the dead of the castro).
                if (e.kind == event_kind::kHerdInherited) {
                    const std::uint8_t how = herd_value::how(e.value);
                    const Person* dead = e.subject >= 1 && e.subject <= w.people().all().size() ? &w.people().all()[e.subject - 1] : nullptr;
                    if (how == herd_value::kToKin || how == herd_value::kToCastro) {
                        ++herd8g[how == herd_value::kToKin ? 0 : 1];
                        if (dead != nullptr && dead->home == life.castro()) ++herd8g[2];
                    }
                }
                if (e.kind != event_kind::kConflictOpened) continue;
                const auto v = static_cast<std::uint64_t>(e.value);
                const auto cause = static_cast<std::uint8_t>((v >> 32) & 0xFF);
                const auto scale = static_cast<std::uint8_t>((v >> 44) & 0xF);
                if (cause == conflict_code::kCauseTheft || cause == conflict_code::kCauseRevenge) continue;
                if (scale != conflict_scale::kA && !(scale == conflict_scale::kB && e.subject == 0 && ((v >> 48) & 0xFF) != 0)) continue;
                const PersonId mine = life.led() != kNobody ? s.agenda->household_of(life.led()) : kNobody;
                const auto ours = [&](std::uint64_t id) { return id != 0 && mine != kNobody && s.agenda->household_of(static_cast<PersonId>(id)) == mine; };
                cb4_of67[{e.day, e.subject, e.object}] = conflict_value::id_of(e.value);
                if (ours(e.subject) || ours(e.object)) {
                    mine_open[conflict_value::id_of(e.value)] = e.day;
                    continue;
                }
                cb4_open[conflict_value::id_of(e.value)] = e.day;
            }
            if (led_before != kNobody && life.led() == led_before) {
                // CH12 and CH12b (P947): the day lived, as the QA counts it.
                bool something = false, something_b = false, something_before = false, food_asked = false, only_food = true;
                for (const LifeSystem::Approach& a : life.today()) {
                    // P972: the request for food has answers now and counts (P974 left it out before).
                    food_asked = food_asked || a.motive == approach_code::kFood;
                    if (a.motive == approach_code::kChat) continue;
                    something = something_before = true;
                    only_food = only_food && a.motive == approach_code::kFood;
                    something_b = something_b || a.motive != approach_code::kHowAreYou;
                }
                for (const LifeSystem::TalkLine& l : life.talks()) {
                    if (l.topic == talk_topic::kNone || talk.no_answer(l.tmpl, l.text)) continue;  // P1290: nothing to decide
                    only_food = false;
                    something = true;
                    something_before = something_before || !l.evening;
                    something_b = something_b || l.topic != talk_topic::kHarvest;
                    evenings += l.evening ? 1 : 0;
                    house_cuts += l.house_cut ? 1 : 0;
                }
                std::int64_t dawn = 0;
                for (const TimeCut& c : life.life_cuts(w, start)) {
                    if (c.kind == cut_code::kBody || c.kind == cut_code::kHouse || c.kind == cut_code::kStorm ||
                        c.kind == cut_code::kAssembly || c.kind == cut_code::kConflict || c.kind == cut_code::kPromiseTask) {
                        something = something_b = something_before = true;
                        only_food = false;
                    }
                    dawn += c.kind == cut_code::kPromiseTask ? 1 : 0;
                }
                dawn_cuts += dawn;
                dawn_cut_days += dawn > 0 ? 1 : 0;
                const std::int32_t month = month_of(date_from_days(w.config().start_year, today).day_of_year);
                const std::size_t season = month >= 5 && month <= 7 ? 1 : (month == 11 || month <= 1) ? 2 : 3;
                AtHome& mine = at_home[{seed, led_before}];
                for (std::size_t sl = 0; sl < agenda_code::kSlots; ++sl) {
                    const SlotPlan* p = s.agenda->plan(led_before, sl);
                    if (p == nullptr) continue;
                    ++mine.slots;
                    mine.home += p->place == agenda_code::kHome ? 1 : 0;
                }
                for (const std::size_t k : {std::size_t{0}, season}) {
                    if (k > 2) continue;
                    if (!random) {  // P1169: CH12-no, who does not promise
                        ++ch12no_days[k];
                        ch12no_empty[k] += something ? 0 : 1;
                    }
                    ++season_days[k];
                    for (const LifeSystem::TalkLine& l : life.talks()) {
                        if (!l.evening) continue;
                        ++ct21_season[k];  // P1170
                        p973_season[k] += l.fact.house != kNobody && s.agenda->household_of(l.fact.house) == s.agenda->household_of(led_before) ? 1 : 0;
                    }
                    ++ch12_days[k];
                    ch12_empty[k] += something ? 0 : 1;
                    ch12b_empty[k] += something_b ? 0 : 1;
                    ch12_food_empty[k] += something && !(food_asked && only_food) ? 0 : 1;
                    ++mine.days[k];
                    mine.empty[k] += something ? 0 : 1;
                }
                empty_before += something_before ? 0 : 1;
            }
            if (s.conflicts != nullptr) {
                for (const TheftCase& k : s.conflicts->theft_cases()) {
                    if (k.day + 1 == w.days_elapsed()) ct32_led.emplace(k.number, life.led());
                }
            }
            if (std::any_of(life.talks().begin(), life.talks().end(), [](const LifeSystem::TalkLine& l) { return l.topic != talk_topic::kNone; })) {
                ct32_talk_days.push_back(w.days_elapsed());
            }
            for (const LifeSystem::TalkLine& l : life.talks()) {
                ++talks;
                if (l.topic == talk_topic::kNone) continue;
                if (l.fact.source == talk_source::kHouseTheft && s.conflicts != nullptr) {
                    ++ct32_lines;
                    const auto number = static_cast<std::uint32_t>((l.fact.value >> 16) & 0xFFFFFF);
                    ct32_first.emplace(number, w.days_elapsed());
                    const TheftCase* k = s.conflicts->theft_case(number);
                    const bool named = l.tmpl < talk.templates.size() && l.text < talk.templates[l.tmpl].texts.size() &&
                                       talk.templates[l.tmpl].texts[l.text].text.find("{fuera}") != std::string::npos;
                    const auto said = static_cast<std::uint8_t>((l.fact.value >> 8) & 0xFF);
                    if (named && (k == nullptr || k->state != theft_code::kKnown || k->thief != said)) ++ct32_leak;
                    ct32b += ct32_said.emplace(life.led(), l.fact.key).second ? 0 : 1;
                    const std::string& id = talk.templates[l.tmpl].id;
                    ct32_partial += id == "robo_casa_devuelto_parte" ? 1 : 0;
                    if (id == "robo_casa_devuelto" && k != nullptr && s.agenda != nullptr) {
                        for (const TheftCase& o : s.conflicts->theft_cases()) {
                            if (o.number != k->number && s.agenda->household_of(o.house) == s.agenda->household_of(k->house) &&
                                s.conflicts->case_open(o)) {
                                ++ct32c;
                                break;
                            }
                        }
                    }
                }
                // RC2 (P1355): after «velada_entrada» (an evening line «se dice»), a text «oidas» or
                // «sin_sujeto» (or «testigo»); RC2b, a «testigo» from who did not see it.
                if (l.tmpl < talk.templates.size() && l.text < talk.templates[l.tmpl].texts.size()) {
                    const TalkText& x = talk.templates[l.tmpl].texts[l.text];
                    if (l.evening && l.grade == 2) {
                        ++rc2_heard;
                        rc2 += x.hearsay || x.no_subject || x.witness ? 1 : 0;
                    }
                    rc2b += x.witness && l.grade != 1 ? 1 : 0;
                }
                if (l.topic == talk_topic::kHarvest) {
                    const bool silent = talk.no_answer(l.tmpl, l.text);
                    const std::string& key = talk.templates[l.tmpl].key;
                    // P1354: 1b and 1e have their own groups («siega», «cosecha_hecha»); 1d and 1f, the topic's.
                    const bool harvest_group = key == "1d" || key == "1f";
                    const bool yours = talk.answers_of(l.topic, l.tmpl, false)[0].id == "y_la_vuestra";
                    rc1_silent += silent ? 1 : 0;
                    if (l.answer != 0) {
                        ++rc1_answered;
                        rc1 += silent || (yours && !harvest_group) || (!yours && harvest_group) ? 1 : 0;
                        rc1_yours += l.answer == 1 && yours && (key == "1a" || key == "1c" || key == "1g" || key == "1h" || key == "1b" || key == "1e") ? 1 : 0;
                    }
                }
                // CT16, CT17a: the promise this line's answer made (P950, P951).
                const std::uint8_t ans = l.answer != 0 ? l.answer : static_cast<std::uint8_t>(talk.default_of(l.topic, l.tmpl, l.fact.with_you) + 1);
                if (const std::optional<LifeSystem::Promise> pr = life.promise_for(w, l, ans); pr) {
                    const bool made = std::any_of(life.promises().begin(), life.promises().end(), [&](const LifeSystem::Promise& q) {
                        return q.key == pr->key && q.day == pr->day && q.slot == pr->slot;
                    });
                    const auto it = std::find_if(life.promises().begin(), life.promises().end(), [&](const LifeSystem::Promise& q) {
                        return q.key == pr->key && q.day == pr->day && q.slot == pr->slot;
                    });
                    if (made && it != life.promises().end()) {
                        ++promises_made;
                        const bool warned = it->warned != agenda_code::kNone;
                        ct16_warned += warned ? 1 : 0;
                        due.push_back(Due{pr->day, pr->slot, warned, it->warned, *it});
                        // P951, P971: a promise with her own house (the promise's house) out of topic 9.
                        if (l.topic != talk_topic::kRequest && s.agenda->household_of(it->with) == s.agenda->household_of(life.led())) ++ct17a;
                        if (l.evening) {
                            ++evening_promises;
                            ct25a += it->with == l.who ? 1 : 0;  // CT25 (P971): never with who tells it
                        }
                    }
                }
                // CT17b: a 7e of her house for a slot she spent on a promise to her house.
                if (l.helped) (l.evening ? helped_evening : helped_day) += 1;
                if (l.evening && l.topic == talk_topic::kWork) ++work_topic_evening;
                if (l.fact.source == talk_source::kNeglected) {
                    ++reproach_7e;
                    ++reproach_week[{life.led(), d / 7}];
                    const auto slot = static_cast<std::uint8_t>(static_cast<std::uint64_t>(l.fact.value) >> 32);
                    // CT16 (P961): a reproach for a slot of a promise kept that day without a warning kept.
                    for (const auto& [day, sw] : kept_warned) {
                        if (day != l.fact.day || sw.first != slot) continue;
                        if (sw.second == agenda_code::kNone) ++ct16;
                        else ++reproach_named;
                    }
                    for (const auto& [day, sw] : kept_with) {
                        if (day == l.fact.day && sw.first == slot && s.agenda->household_of(sw.second) == s.agenda->household_of(life.led())) ++ct17b;
                    }
                }
                // CT19: the same person and trade within 30 days.
                if (l.fact.source == talk_source::kSkill) {
                    const auto key = std::make_pair(l.fact.about, l.fact.value);
                    const auto it = gossip_day.find(key);
                    if (it != gossip_day.end() && today - it->second < talk.params.days_gossip_person) ++ct19;
                    gossip_day[key] = today;
                }
                // CT20: «me dijiste que no» only after a «No» answered to that person.
                if (l.fact.source == talk_source::kNoToRequest) {
                    if (std::find(said_no.begin(), said_no.end(), l.fact.house) == said_no.end()) ++ct20;
                    ct20_default += random ? 0 : 1;
                }
                if (l.topic == talk_topic::kRequest && l.answer == 3) said_no.push_back(l.who);
                ++topic_talks;
                ++by_topic[l.topic];
                ++year_topics[l.topic];
                ++year_total;
                week_topics.insert(l.topic);
                ++by_template[talk.templates[l.tmpl].key];
                const bool other_house = l.fact.house == kNobody || s.agenda->household_of(l.fact.house) != s.agenda->household_of(life.led());
                if ((l.topic == 2 && other_house) || l.topic == 3 || l.topic == 6 || l.topic == 7 || l.topic == 8 || l.topic == 10) ++unexpected;
                // M2b (P1161).
                {
                    const std::uint8_t src = l.fact.source;
                    const TalkText& said_text = talk.templates[l.tmpl].texts[l.text];
                    const bool m2b = src >= talk_source::kDisputeOpen || src == talk_source::kWhatHappened;
                    if (m2b && said_text.condition != kNoCondition) ++cb1_cond[said_text.condition];
                    if (src == talk_source::kWhatHappened || l.topic == talk_topic::kDispute || src == talk_source::kWounded) ++cb5;
                    const auto same = [&](PersonId a, PersonId b) {
                        return a != kNobody && b != kNobody && s.agenda->household_of(a) != kNobody && s.agenda->household_of(a) == s.agenda->household_of(b);
                    };
                    const bool fight = src == talk_source::kDisputeClosed && conflict_value::outcome_of(l.fact.value) == conflict_code::kFight;
                    if (said_text.first_time && (src == talk_source::kSetAside || src == talk_source::kLeaves || src == talk_source::kWounded || fight)) ++cb2;
                    // CB2c (P1245): a complaint of her house told as news.
                    if (said_text.first_time && src == talk_source::kWhatHappened && (same(l.fact.house, life.led()) || same(l.fact.other, life.led()))) ++cb2c;
                    ++cb7[life.dispute_case(w, l)];
                    if (src == talk_source::kWhatHappened && l.fact.about != kNobody && l.fact.about == life.led()) ++cb3[0];
                    if ((src == talk_source::kSetAside || src == talk_source::kLeaves || src == talk_source::kLeaveTalk) && same(l.who, l.fact.other)) ++cb3[1];
                    if (src == talk_source::kHerdHeir) {
                        const Person& dead = w.people().all()[l.fact.about - 1];
                        if (today - dead.death_day < talk.params.inherit_respect_days || same(l.who, l.fact.house) || same(l.who, l.fact.other)) ++cb3[2];
                    }
                    if (fight) {
                        for (const Event& e : w.events().between(l.fact.day, l.fact.day)) {
                            if (e.kind == event_kind::kWound && chase_code::wound_phase_of(e.value) == chase_code::kPhaseMortal &&
                                chase_code::wound_conflict_of(e.value) == conflict_value::id_of(l.fact.value)) {
                                ++cb3[3];
                            }
                        }
                    }
                    if (src == talk_source::kWounded && chase_code::wound_phase_of(l.fact.value) != chase_code::kPhaseWound) ++cb3[4];
                    if (l.topic == talk_topic::kDispute && l.answer == 1 && life.dispute_case(w, l) == dispute_case::kThird) {  // P1242: E only
                        if (life.talk_holds(w, talk_condition_code("lado_propio"), l)) ++cb6[0];
                        else if (life.talk_holds(w, talk_condition_code("sin_lado"), l)) ++cb6[2];
                        else ++cb6[1];
                    }
                    // CB4: known while open (10a, or the complaint of the same day: one fact, P1152), not by its end.
                    if (src == talk_source::kDisputeOpen) {
                        cb4_heard.emplace(conflict_value::id_of(l.fact.value), today);
                        mine_heard.emplace(conflict_value::id_of(l.fact.value), today);
                    }
                    if (src == talk_source::kWhatHappened) {
                        const auto it = cb4_of67.find({l.fact.day, l.fact.house, l.fact.other});
                        if (it != cb4_of67.end()) {
                            cb4_heard.emplace(it->second, today);
                            mine_heard.emplace(it->second, today);
                        }
                    }
                }
                requests += l.topic == talk_topic::kRequest ? 1 : 0;
                for (const auto& [day, kt] : recent) {
                    if (day > today - 7 && kt.first == l.fact.key && !l.second) ++ch3_matter;  // P925: a second voice is not a repeat
                }
                seconds += l.second ? 1 : 0;
                std::int64_t same = 0;
                for (const auto& [day, kt] : recent) same += day > today - 7 && kt.second == l.topic ? 1 : 0;
                same_topic_week.push_back(same);
                recent.emplace_back(today, std::make_pair(l.fact.key, l.topic));
                const auto pk = std::make_pair(l.who, std::make_pair(static_cast<int>(l.tmpl), static_cast<int>(l.text)));
                const auto it = phrase_day.find(pk);
                if (it != phrase_day.end() && it->second > today - 10) ++ct9;
                phrase_day[pk] = today;
                // P1261: the same complaint from the same person within dias_misma_frase (10) days.
                if (l.topic == talk_topic::kGrievance && !l.fact.with_you) {
                    const auto ck = std::make_pair(l.who, l.fact.key);
                    const auto at = complaint_day.find(ck);
                    if (at != complaint_day.end() && at->second > today - talk.params.same_phrase_days) ++ch3_complaint;
                    complaint_day[ck] = today;
                }
                // CT9b (P1244): the same phrase of the same fact by another person within 14 days.
                {
                    const auto fk = std::make_tuple(l.fact.key, static_cast<int>(l.tmpl), static_cast<int>(l.text));
                    const auto said_before = fact_phrase.find(fk);
                    if (said_before != fact_phrase.end() && said_before->second.second != l.who &&
                        said_before->second.first > today - talk.params.same_phrase_fact_days) {
                        ++ct9b;
                    }
                    fact_phrase[fk] = {today, l.who};
                }
                const std::uint8_t c = talk.templates[l.tmpl].texts[l.text].condition;
                if (c != kNoCondition && c <= talk_cond::kCharacterLast && !life.talk_holds(w, c, l)) ++ct14;
                for (std::size_t k = 0; k < kTalkConditionCount; ++k) {
                    if (life.talk_holds(w, static_cast<std::uint8_t>(k), l)) ++holds[k];
                }
                if (l.topic == talk_topic::kHarvest) {
                    for (int k = 0; k < 3; ++k) {
                        food[static_cast<std::size_t>(k)] += life.talk_holds(w, talk_condition_code(k == 0 ? "comida_va_bien" : k == 1 ? "comida_va_justa" : "comida_no_llega"), l) ? 1 : 0;
                    }
                }
                if (l.topic == talk_topic::kWork) {
                    for (int k = 0; k < 3; ++k) {
                        work[static_cast<std::size_t>(k)] += life.talk_holds(w, talk_condition_code(k == 0 ? "obra_empezada" : k == 1 ? "obra_a_medias" : "obra_casi_acabada"), l) ? 1 : 0;
                    }
                }
            }
            // CT26 (P972): the same house asks for food again within 14 days only below 7 days, once.
            for (const LifeSystem::Approach& a : life.today()) {
                if (a.motive != approach_code::kFood || life.today_day() != today) continue;
                ++food_asks;
                const PersonId house = s.agenda->household_of(a.who);
                std::vector<std::pair<std::int64_t, std::uint8_t>>& asked = food_asked_by[house];
                std::erase_if(asked, [&](const auto& x) { return x.first <= today - life.data().params.food_same_house_days; });
                if (!asked.empty()) {
                    const bool low_before = std::any_of(asked.begin(), asked.end(), [](const auto& x) { return x.second == 1; });
                    if (a.detail != 1 || low_before) ++ct26;
                }
                asked.emplace_back(today, a.detail);
            }
            for (const Event& e : w.events().between(today, today)) {
                food_answers += e.kind == event_kind::kTalkAnswer && ((e.value >> 16) & 0xFF) == kFoodAnswerChat ? 1 : 0;
            }
            // CT30 (P1049): the evening of a visit, in the visited house.
            const LifeSystem::VisitDay& vd = life.visit_today();
            if (vd.day == today && vd.went) {
                for (const LifeSystem::TalkLine& l : life.talks()) {
                    if (l.slot != agenda_code::kEvening) continue;
                    ct30b += l.evening ? 1 : 0;
                    if (vd.host != kNobody && s.agenda->household_of(l.who) != s.agenda->household_of(vd.host)) ++ct30a;
                }
            }
            // P1175: VV1, VV2 and CT30 extended. An illness is one fact while it lasts (a new one
            // after she gets up), read at dawn as the core does.
            // P1207: in bed and the convalescence after it are the same fact (key why 1).
            const std::int32_t convalescence = life.data().params.visitor_convalescence_days;
            const auto convalescent = [&](PersonId id) {
                const auto it = last_bed.find(id);
                return it != last_bed.end() && !bed_at_dawn.count(id) && today - it->second <= convalescence;
            };
            if (led_before != kNobody) {
                std::erase_if(vv2_came, [&](const auto& kv) {
                    const PersonId about = kv.first.second;
                    const bool hers = about == led_before || std::find(start.housemates.begin(), start.housemates.end(), about) != start.housemates.end();
                    return kv.first.first == visitor_why::kBed && hers && !bed_at_dawn.count(about) && !convalescent(about);
                });
            }
            if (const LifeSystem::Visitor& v = life.visitor_today(); v.day == today && v.who != kNobody && led_before != kNobody) {
                const std::int32_t month = month_of(date_from_days(w.config().start_year, today).day_of_year);
                const std::size_t season = month >= 5 && month <= 7 ? 1 : (month == 11 || month <= 1) ? 2 : 0;
                ++vv1_season[0];
                if (season != 0) ++vv1_season[season];
                ++vv1_why[std::min<std::size_t>(v.why, visitor_why::kLast)];
                vv1_neighbour += v.neighbour ? 1 : 0;
                if (v.why == visitor_why::kBirth) {
                    if (const auto it = puerperium_open.find(v.about); it != puerperium_open.end()) it->second.second = true;
                }
                vv1_you += v.about == led_before ? 1 : 0;  // P1207: to see her
                vv1_topic += std::any_of(life.talks().begin(), life.talks().end(), [&](const LifeSystem::TalkLine& l) {
                    return l.slot == agenda_code::kEvening && l.who == v.who && l.topic != talk_topic::kNone;
                }) ? 1 : 0;
                const SlotPlan* plan = s.agenda->plan(v.who, agenda_code::kEvening);
                vv2_plan += plan == nullptr || plan->place != agenda_code::kHome ||
                                    (plan->activity != agenda_code::kRest && s.agenda->data().activities[plan->activity].id != "reunirse")
                                ? 1 : 0;
                vv2_bed += s.needs->bedridden(v.who) ? 1 : 0;
                vv2_age += People::age_years(w.people().all()[v.who - 1], today) < 14 ? 1 : 0;
                vv2_visited += vd.day == today && (v.who == vd.target || s.agenda->household_of(v.who) == s.agenda->household_of(vd.target)) ? 1 : 0;
                ct30c += vd.day == today && vd.went ? 1 : 0;
                const PersonId led_house = s.agenda->household_of(led_before);
                const Person& about = w.people().all()[v.about - 1];
                bool in_force = false;
                const bool hers = v.about == led_before || std::find(start.housemates.begin(), start.housemates.end(), v.about) != start.housemates.end();
                if (v.why == visitor_why::kBed) in_force = bed_at_dawn.count(v.about) != 0 && hers;
                if (v.why == visitor_why::kConvalescence) in_force = convalescent(v.about) && hers && !about.is_dead();
                if (v.why == 2) {
                    in_force = !about.is_dead() && today - about.birth_day < life.data().params.visitor_birth_days &&
                               (about.mother == led_before || s.agenda->household_of(about.mother) == led_house);
                }
                if (v.why == 3) in_force = about.is_dead() && today - about.death_day <= 14;
                vv2_fact += in_force ? 0 : 1;
                std::vector<PersonId>& houses = vv2_came[{v.why == visitor_why::kConvalescence ? visitor_why::kBed : v.why, v.about}];
                vv2_twice += std::find(houses.begin(), houses.end(), s.agenda->household_of(v.who)) != houses.end() ? 1 : 0;
                houses.push_back(s.agenda->household_of(v.who));
                std::erase_if(visitor_days, [&](std::int64_t d2) { return d2 <= today - 7; });
                visitor_days.push_back(today);
                vv2_week += static_cast<std::int32_t>(visitor_days.size()) > life.data().params.visitor_week_max ? 1 : 0;
            }
            // P1222: the puerperia of her house (a birth of yesterday or today, its window of visits)
            // and how many end without any visit (by her house; only those whose window ends in the run).
            if (led_before != kNobody && life.led() == led_before) {
                const PersonId led_house = s.agenda->household_of(led_before);
                for (const Event& e : w.events().between(today - 1, today)) {
                    if (e.kind != event_kind::kBirth || puerperium_open.count(static_cast<PersonId>(e.subject)) != 0) continue;
                    const auto mother = static_cast<PersonId>(e.object);
                    if (mother != led_before && (led_house == kNobody || s.agenda->household_of(mother) != led_house)) continue;
                    puerperium_open[static_cast<PersonId>(e.subject)] = {e.day + life.data().params.visitor_birth_days - 1, false};
                }
            }
            for (auto it = puerperium_open.begin(); it != puerperium_open.end();) {
                if (it->second.first >= today) {
                    ++it;
                    continue;
                }
                ++puerperia;
                puerperia_alone += it->second.second ? 0 : 1;
                it = puerperium_open.erase(it);
            }
            // P1223, P1164b: what the text says against where she was in her real plan. a: in vain by
            // her body or the assembly (or a work in vain) after dawn and she was where she promised;
            // b: kept without being there; c: in vain at dawn and she was there that slot; d: the slot
            // in vain reproached or costing trust.
            if (led_before != kNobody && life.led() == led_before) {
                const LifeSystem::VisitDay& vt = life.visit_today();
                for (const Event& e : w.events().between(today, today)) {
                    if (e.kind != event_kind::kPromise || static_cast<PersonId>(e.subject) != led_before) continue;
                    const auto state = static_cast<std::uint8_t>((e.value >> 8) & 0xFF);
                    const auto kind = static_cast<std::uint8_t>(e.value & 0xFF);
                    const auto slot = static_cast<std::size_t>((e.value >> 16) & 0xFF);
                    const auto with = static_cast<PersonId>(e.object);
                    if (state != promise_state::kInVain && state != promise_state::kKept) continue;
                    const bool other_work = kind == promise_kind::kWork && s.agenda->household_of(with) != s.agenda->household_of(led_before);
                    if (kind != promise_kind::kVisit && !other_work) continue;
                    const ConstructionSystem::Assignment* a = s.construction->task_of(led_before, slot);
                    const ConstructionSystem::Work* wk = a != nullptr ? s.construction->find(a->work) : nullptr;
                    const bool on_work = wk != nullptr && wk->owner != kNobody && s.agenda->household_of(wk->owner) == s.agenda->household_of(with);
                    const bool at_visit = vt.day == today && vt.went;
                    if (state == promise_state::kKept) {
                        p1164b[1] += (kind == promise_kind::kVisit ? at_visit : on_work) ? 0 : 1;
                        continue;
                    }
                    vain_slots.emplace_back(today, static_cast<std::uint8_t>(slot));
                    const std::uint8_t why = promise_vain_why(e.value);
                    // A visit in vain after dawn with nobody there (why 0) is one she went to.
                    const bool there = kind == promise_kind::kVisit ? at_visit && why != promise_vain::kNobody && why != 0 : on_work;
                    if (there) ++p1164b[promise_vain_at_dawn(e.value) ? 2 : 0];
                }
                std::erase_if(vain_slots, [&](const auto& v) { return v.first < today - 30; });
                for (const LifeSystem::TalkFact& f : life.facts()) {
                    if (f.source != talk_source::kNeglected) continue;
                    const auto slot = static_cast<std::uint8_t>((static_cast<std::uint64_t>(f.value) >> 32) & 0xFF);
                    const bool vain = std::any_of(vain_slots.begin(), vain_slots.end(), [&](const auto& v) { return v.first == f.day && v.second == slot; });
                    if (!vain || std::find(p1164b_facts.begin(), p1164b_facts.end(), f.key) != p1164b_facts.end()) continue;
                    p1164b_facts.push_back(f.key);
                    ++p1164b[3];
                }
            }
            // P1164: what closed today; P1165: the hand offered for tomorrow.
            for (const Event& e : w.events().between(today, today)) {
                if (e.kind != event_kind::kPromise || static_cast<PersonId>(e.subject) != led_before) continue;
                const auto state = static_cast<std::uint8_t>((e.value >> 8) & 0xFF);
                const auto with = static_cast<PersonId>(e.object);
                if (state == promise_state::kVoid && with != kNobody && !w.people().all()[with - 1].is_dead() &&
                    w.people().all()[with - 1].home == life.castro() && life.led() == led_before) {
                    ++p1164_void;
                }
                if (state == promise_state::kVoid) {
                    // P1210: every void by motive; without a line, the person alive (in the castro or gone).
                    const Person* wp = with != kNobody ? &w.people().all()[with - 1] : nullptr;
                    const std::size_t kind = std::min<std::size_t>(static_cast<std::size_t>(e.value & 0xFF), promise_kind::kLast);
                    if (life.led() != led_before) {
                        ++p1210[0];
                    } else if (wp == nullptr || wp->is_dead()) {
                        ++p1210[1];
                    } else if (wp->home != life.castro()) {
                        ++p1210[2];
                        ++p1210_kind[kind];
                    } else {
                        ++p1210[3];
                        p1210[4] += s.agenda->household_of(with) == s.agenda->household_of(led_before) ? 1 : 0;
                        ++p1210_kind[kind];
                    }
                }
                if (state == promise_state::kInVain && promise_vain_why(e.value) != 0 && promise_vain_why(e.value) != promise_vain::kNobody) {
                    ++(promise_vain_at_dawn(e.value) ? dawn_vain : night_vain);
                    if (!promise_vain_at_dawn(e.value) && promise_vain_why(e.value) <= promise_vain::kBed &&
                        (start.health == needs_code::kFever || start.health == needs_code::kChest)) {
                        ++p1164_known;
                    }
                }
            }
            for (const LifeSystem::TalkLine& l : life.talks()) {
                if (l.topic != talk_topic::kWork && !(l.topic == talk_topic::kRequest && l.fact.source == talk_source::kAskWork)) continue;
                if (!life.answer_open(w, l, 1)) continue;
                const std::optional<LifeSystem::Promise> pr = life.promise_for(w, l, 1);
                if (pr && pr->kind == promise_kind::kWork && s.agenda->household_of(pr->with) != s.agenda->household_of(life.led()) &&
                    !life.work_possible(w, pr->with, pr->day)) {
                    ++p1165;
                }
            }
            for (const LifeSystem::Approach& a : life.today()) {
                if (a.motive == approach_code::kHelp) ++helps;
                if (a.motive == approach_code::kChat && a.detail != chat_code::kTopic && a.detail != chat_code::kVisitor) {
                    ++company;
                    company_cuts += a.cuts ? 1 : 0;
                }
            }
            std::erase_if(recent, [&](const auto& r) { return r.first <= today - 7; });
            std::erase_if(due, [&](const Due& x) { return x.day < today; });
            std::erase_if(kept_with, [&](const auto& k) { return k.first < today - 30; });
            std::erase_if(kept_warned, [&](const auto& k) { return k.first < today - 30; });
            std::erase_if(thanks_owed, [&](const auto& k) { return k.first < today - 7; });
            std::erase_if(visit_thanked, [&](const auto& k) { return k.first < today - 7; });
            for (const LifeSystem::Approach& a : life.today()) {
                if (a.motive != approach_code::kChat || a.detail != chat_code::kThanks) continue;
                ++ct18_thanks;
                const auto it = std::find_if(thanks_owed.begin(), thanks_owed.end(),
                                             [&](const auto& o) { return o.second == a.who && today - o.first <= 7; });
                if (it == thanks_owed.end()) {
                    ++ct18_extra;  // thanks without a promise of hers to thank (or a second one)
                    ct29b += std::any_of(visit_thanked.begin(), visit_thanked.end(),
                                         [&](const auto& v) { return v.second == a.who && today - v.first <= 7; }) ? 1 : 0;
                } else {
                    thanks_owed.erase(it);
                }
            }
            // P966: the promises of today as they closed (the warning after the dawn correction)
            // and the corrections; CT23 reads the task each promise leaves now.
            std::vector<std::pair<std::uint8_t, std::int64_t>> kept_today;    // (slot, warned)
            std::vector<std::pair<std::uint8_t, std::int64_t>> rewarned_today;  // (slot, new task)
            for (const Event& e : w.events().between(today, today)) {
                if (e.kind != event_kind::kPromise || static_cast<PersonId>(e.subject) != led_before) continue;
                const auto state = static_cast<std::uint8_t>((e.value >> 8) & 0xFF);
                const auto slot = static_cast<std::uint8_t>((e.value >> 16) & 0xFF);
                if (state == promise_state::kKept) kept_today.emplace_back(slot, promise_warned_of(e.value));
                if (state == promise_state::kRewarned) {
                    rewarned_today.emplace_back(slot, promise_warned_of(e.value));
                    ++(promise_warned_of(e.value) == agenda_code::kNone ? rewarned_dropped : rewarned);
                }
            }
            if (led_before != kNobody && life.led() == led_before) {
                for (const Due& x : due) {
                    if (x.day != today) continue;
                    // P1164: closed in vain at dawn, with its own line (no correction of the task).
                    const bool vain = std::any_of(w.events().between(today, today).begin(), w.events().between(today, today).end(), [&](const Event& e) {
                        return e.kind == event_kind::kPromise && static_cast<PersonId>(e.subject) == led_before && promise_vain_at_dawn(e.value) &&
                               ((e.value >> 16) & 0xFF) == x.slot;
                    });
                    if (vain) continue;
                    const std::uint8_t now = life.promise_leaves(w, x.promise);
                    if (now == x.task || now == agenda_code::kNone) continue;
                    ++ct23_changed;
                    const bool told = std::any_of(rewarned_today.begin(), rewarned_today.end(),
                                                  [&](const auto& r) { return r.first == x.slot && r.second == now; });
                    ct23 += told ? 0 : 1;
                }
            }
            for (const Event& e : w.events().between(today, today)) {
                if (e.kind == event_kind::kSlotNeglected && static_cast<PersonId>(e.subject) == life.led()) {
                    for (const auto& [slot, warned] : kept_today) {
                        if (slot != e.object || warned == agenda_code::kNone) continue;
                        ++ct22_left;
                        ct22_same += warned == (e.value & 0xFF) ? 1 : 0;
                    }
                    for (const Due& x : due) {
                        if (x.day == today && x.slot == e.object) {
                            ++ct16_left;
                            ct16_unwarned_left += x.warned ? 0 : 1;
                            ct16_other_task += x.warned && x.task != (e.value & 0xFF) ? 1 : 0;
                        }
                    }
                }
                if (e.kind == event_kind::kPromise && ((e.value >> 8) & 0xFF) == promise_state::kKept) {
                    ++ct18_kept;
                    const auto with = static_cast<PersonId>(e.object);
                    const auto slot = static_cast<std::size_t>((e.value >> 16) & 0xFF);
                    if ((e.value & 0xFF) == promise_kind::kVisit) {
                        // CT28 a: the visited (or someone of her house) at home; CT29: the thanks that evening.
                        const bool received = vd.day == today && vd.host != kNobody &&
                                             s.agenda->household_of(vd.host) == s.agenda->household_of(with) &&
                                             (s.needs->bedridden(vd.host) ||
                                              (s.agenda->plan(vd.host, slot) != nullptr && s.agenda->plan(vd.host, slot)->place == agenda_code::kHome));
                        ct28a += received ? 0 : 1;
                        ++ct29_kept;
                        const bool thanked = std::any_of(life.today().begin(), life.today().end(), [&](const LifeSystem::Approach& a) {
                            return a.motive == approach_code::kChat && a.detail == chat_code::kVisitThanks && a.slot == agenda_code::kEvening;
                        });
                        ct29_thanked += thanked && !talk.rhythm.kept.empty() ? 1 : 0;
                        visit_thanked.emplace_back(today, with);
                    } else if ((e.value & 0xFF) == promise_kind::kWork &&
                               s.agenda->household_of(with) != s.agenda->household_of(life.led())) {
                        // CT31 a: kept only on that house's work.
                        ++works_kept;
                        const ConstructionSystem::Assignment* a = s.construction->task_of(life.led(), slot);
                        const ConstructionSystem::Work* wk = a != nullptr ? s.construction->find(a->work) : nullptr;
                        if (wk == nullptr || s.agenda->household_of(wk->owner) != s.agenda->household_of(with)) ++ct31a;
                    }
                    // P952: the line of the text needs the bank's words and who it was with.
                    ct18_lines += !talk.rhythm.kept.empty() && with != kNobody && with <= w.people().all().size() ? 1 : 0;
                    kept_with.emplace_back(today, std::make_pair(static_cast<std::uint8_t>((e.value >> 16) & 0xFF), with));
                    kept_warned.emplace_back(today, std::make_pair(static_cast<std::uint8_t>((e.value >> 16) & 0xFF), promise_warned_of(e.value)));
                    if ((e.value & 0xFF) != promise_kind::kVisit) thanks_owed.emplace_back(today, with);  // P1049
                }
                if (e.kind == event_kind::kPromise) {
                    const auto state = static_cast<std::uint8_t>((e.value >> 8) & 0xFF);
                    if ((e.value & 0xFF) == promise_kind::kVisit && state != promise_state::kOpen && state != promise_state::kRewarned) {
                        ++visits[state == promise_state::kKept ? 0 : state == promise_state::kInVain ? 1 : state == promise_state::kBroken ? 2 : 3];
                        if (state != promise_state::kVoid) {
                            const LifeSystem::VisitDay& v = life.visit_today();
                            ++visits_topic[v.day == today && v.words == visit_words::kHouse ? 1 : 0];
                        }
                    }
                    if ((e.value & 0xFF) == promise_kind::kWork && state == promise_state::kInVain) ++works_vain;
                    if ((e.value & 0xFF) == promise_kind::kWork && state == promise_state::kBroken &&
                        s.agenda->household_of(static_cast<PersonId>(e.object)) != s.agenda->household_of(life.led())) {
                        ++works_broken;
                    }
                    if (state == promise_state::kInVain) {
                        // CT28 b, CT31 b: in vain costs nothing (no trust of the promise that day).
                        for (const Event& t : w.events().between(today, today)) {
                            if (t.kind != event_kind::kTrustChange) continue;
                            const std::uint32_t cause = event_kind::trust_cause_of(t.value);
                            if ((cause == event_kind::trust_cause::kPromiseBroken || cause == event_kind::trust_cause::kPromiseKept) &&
                                static_cast<PersonId>(t.object) == static_cast<PersonId>(e.object)) {
                                ++((e.value & 0xFF) == promise_kind::kVisit ? ct28b : ct31b);
                                ++p1164b[3];
                            }
                        }
                    }
                    // CT7: in vain counts as not broken (§12.14, 4).
                    if (state == promise_state::kKept || state == promise_state::kBroken || state == promise_state::kInVain) {
                        ++closed;
                        kept += state != promise_state::kBroken ? 1 : 0;
                    }
                }
                if (e.kind == event_kind::kTrustChange && event_kind::trust_cause_of(e.value) == event_kind::trust_cause::kTalk) {
                    const std::int32_t& t = (trust_year[static_cast<PersonId>(e.subject)] += event_kind::trust_delta(e.value));
                    ct8_max = std::max(ct8_max, t);
                }
                if (e.kind == event_kind::kWeather && (e.subject == 0 || e.subject == life.castro())) {
                    year_harvest_rain = year_harvest_rain || e.object == food_code::kHarvestRain;
                    year_storm = year_storm || e.object == food_code::kStorm;
                }
                if (e.kind == event_kind::kAcornYear) {
                    ++acorn_years;
                    const Fixed f = Fixed::from_int(static_cast<std::int32_t>(e.value)) / Fixed::from_int(100);
                    acorn_good += f >= talk.params.acorn_good ? 1 : 0;
                    acorn_bad += f <= talk.params.acorn_bad ? 1 : 0;
                }
            }
            if ((today - first) % 7 == 0) {
                ++weeks;
                topics_week_sum += static_cast<std::int64_t>(week_topics.size());
                week_topics.clear();
            }
            if ((today - first) % kDaysPerYear == 0) {
                if (year_total > 50) {
                    YearTop top{0.0, 0, seed, (today - first) / kDaysPerYear, year_harvest_rain, year_storm};
                    for (std::size_t k = 0; k < year_topics.size(); ++k) {
                        const double share = static_cast<double>(year_topics[k]) / static_cast<double>(year_total);
                        if (share > top.share) {
                            top.share = share;
                            top.topic = k;
                        }
                    }
                    year_tops.push_back(top);
                }
                year_topics = {};
                year_total = 0;
                year_harvest_rain = year_storm = false;
                trust_year.clear();
            }
        }
        w.set_observer(nullptr);
        for (const auto& [lw, n] : reproach_week) {
            ct24_max_week = std::max(ct24_max_week, n);
            ct24_weeks_over += n > 1 ? 1 : 0;
        }
        const LifeSystem::TalkFunnel& f = life.talk_funnel();
        for (std::size_t k = 0; k < talk_source::kSources; ++k) {
            funnel_created[k] += f.created[k];
            funnel_tellable[k] += f.tellable[k];
            funnel_told[k] += f.told[k];
        }
        // CB4: the disputes opened with their whole validity inside the game (P1255: after the longest delay).
        const std::int64_t window = talk.topics[talk_topic::kDispute].validity_days + talk.params.rumor_days_max;
        for (const auto& [id, day] : mine_open) {
            if (day + window > w.days_elapsed()) continue;
            if (const auto it = mine_heard.find(id); it != mine_heard.end()) cb4b_mine.push_back(it->second - day);
        }
        for (const auto& [id, day] : cb4_open) {
            if (day + window > w.days_elapsed()) continue;
            ++cb4_all;
            if (const auto it = cb4_heard.find(id); it != cb4_heard.end()) {
                ++cb4_known;
                cb4b_days.push_back(it->second - day);  // CB4b (P1238)
            }
        }
        // CT32: the thefts against another house of the castro (not the led person's that night).
        if (s.conflicts != nullptr) {
            for (const TheftCase& k : s.conflicts->theft_cases()) {
                if (k.day <= first) continue;
                const auto led = ct32_led.find(k.number);
                if (led == ct32_led.end() || led->second == kNobody || s.agenda->household_of(led->second) == s.agenda->household_of(k.house) ||
                    w.people().all()[k.house - 1].home != life.castro()) {
                    continue;
                }
                const bool talked = std::any_of(ct32_talk_days.begin(), ct32_talk_days.end(),
                                                [&](std::int64_t d) { return d > k.day && d <= k.day + 14; });
                if (!talked) continue;
                ++ct32_cases;
                const auto it = ct32_first.find(k.number);
                ct32_heard += it != ct32_first.end() && it->second <= k.day + 14 ? 1 : 0;
            }
        }
        // Character of the castro's people (CT13).
        for (const PersonId id : w.people().living()) {
            if (w.people().all()[id - 1].home != life.castro()) continue;
            ++people;
            LifeSystem::TalkLine line;
            line.who = id;
            for (std::uint8_t k = 0; k <= talk_cond::kCharacterLast; ++k) character[k] += life.talk_holds(w, k, line) ? 1 : 0;
        }
    }
    const auto pct = [](std::int64_t a, std::int64_t b) { return b > 0 ? 100.0 * static_cast<double>(a) / static_cast<double>(b) : 0.0; };
    std::sort(same_topic_week.begin(), same_topic_week.end());
    const std::int64_t p95 = same_topic_week.empty() ? 0 : same_topic_week[same_topic_week.size() * 95 / 100];
    const double ch1 = pct(topic_talks, talks);
    const double ch2 = weeks > 0 ? static_cast<double>(topics_week_sum) / static_cast<double>(weeks) : 0;
    const double ch4 = days > 0 ? 7.0 * static_cast<double>(unexpected) / static_cast<double>(days) : 0;
    // CT7 (P928): the requests of topic 9 and the hand asked now («ayuda», P546, the 9e).
    const double ct7a = days > 0 ? static_cast<double>(requests + helps) / static_cast<double>(days) : 0;
    const double ct15 = days > 0 ? static_cast<double>(company) / static_cast<double>(days) : 0;
    const double ct7b = pct(kept, closed);
    std::printf("== Charlas con tema (M2): %d semillas x %d años, la mitad responde por defecto y la otra al azar ==\n", seeds, years);
    std::printf("Charlas al día %.2f (con tema %.2f). Por tema:", static_cast<double>(talks) / static_cast<double>(days),
                static_cast<double>(topic_talks) / static_cast<double>(days));
    for (std::size_t t = 1; t < talk_topic::kTopics; ++t) std::printf(" %zu:%.0f%%", t, pct(by_topic[t], topic_talks));
    std::printf("\nPlantillas:");
    for (const auto& [k, n] : by_template) std::printf(" %s:%lld", k.c_str(), static_cast<long long>(n));
    std::printf("\nSegundas voces (P925): %lld", static_cast<long long>(seconds));
    std::printf("\n8g (P1240): sucesos 73 a un pariente %lld, al castro %lld; de un muerto del castro %lld (el hecho herencia_ganado, en el embudo)",
                static_cast<long long>(herd8g[0]), static_cast<long long>(herd8g[1]), static_cast<long long>(herd8g[2]));
    std::printf("\nEmbudo por fuente (hechos creados / con quien podía contarlo / contados):");
    for (std::size_t k = 0; k < talk_source::kSources; ++k) {
        if (funnel_created[k] == 0 && funnel_told[k] == 0) continue;
        std::printf(" %s %lld/%lld/%lld", std::string(kTalkSourceNames[k]).c_str(), static_cast<long long>(funnel_created[k]),
                    static_cast<long long>(funnel_tellable[k]), static_cast<long long>(funnel_told[k]));
    }
    std::printf("\n");
    const bool ch1_ok = ch1 >= 85;
    // P967 (until M2b; then >= 4 and <= 35 % in every year): the 90th percentile and the worst.
    std::sort(year_tops.begin(), year_tops.end(), [](const YearTop& a, const YearTop& b) { return a.share < b.share; });
    const double ch2_p90 = year_tops.empty() ? 0.0 : year_tops[(year_tops.size() * 9 + 9) / 10 - 1].share;
    const YearTop worst = year_tops.empty() ? YearTop{0.0, 0, 0, 0, false, false} : year_tops.back();
    const bool ch2_ok = ch2 >= 2.7 && ch2_p90 <= 0.45 && worst.share <= 0.58;  // P1160 (final)
    const bool ch3_ok = ch3_matter == 0 && ch3_complaint == 0 && p95 <= 3;
    const bool ch4_ok = ch4 >= 1.7 && ch4 <= 4;  // P1160, P1218 (final)
    const bool ct7_ok = ct7a >= 0.2 && ct7a <= 1 && ct7b >= 90;
    const bool ct15_ok = ct15 <= 1 && company_cuts == 0;
    const bool ct8_ok = ct8_max <= 10;
    std::printf("CH1 con tema %.1f %% (>= 85) %s\n", ch1, ch1_ok ? "CUMPLE" : "NO CUMPLE");
    std::printf("CH2 temas distintos cada 7 días %.2f (>= 2,7, P1160); el más frecuente de un año: percentil 90 %.1f %% (<= 45, P1160),"
                " el peor %.1f %% (<= 58; tema %zu, semilla %d, año %lld, %s y %s; %zu años) %s\n",
                ch2, 100 * ch2_p90, 100 * worst.share, worst.topic, worst.seed, static_cast<long long>(worst.year),
                worst.harvest_rain ? "con lluvia en la siega" : "sin lluvia en la siega", worst.storm ? "con temporal" : "sin temporal",
                year_tops.size(), ch2_ok ? "CUMPLE" : "NO CUMPLE");
    std::printf("CH3 mismo tema y asunto en 7 días %lld (0); la misma queja de la misma persona en 10 días %lld (0, P1261); mismo tema en 7 días, p95 %lld (<= 3) %s\n",
                static_cast<long long>(ch3_matter), static_cast<long long>(ch3_complaint), static_cast<long long>(p95), ch3_ok ? "CUMPLE" : "NO CUMPLE");
    std::printf("CH4 inesperadas cada 7 días %.3f (1,7-4, P1160 y P1218; con el tema 10) %s\n", ch4, ch4_ok ? "CUMPLE" : "NO CUMPLE");
    std::printf("CT7 peticiones nuevas y «ayuda» al día %.2f (0,2-1; ayuda %.2f); compromisos cumplidos %.0f %% de %lld (>= 90) %s\n", ct7a,
                days > 0 ? static_cast<double>(helps) / static_cast<double>(days) : 0.0, ct7b, static_cast<long long>(closed),
                ct7_ok ? "CUMPLE" : "NO CUMPLE");
    std::printf("CT15 líneas de compañía al día %.2f (<= 1); que cortan %lld (0) %s\n", ct15, static_cast<long long>(company_cuts),
                ct15_ok ? "CUMPLE" : "NO CUMPLE");
    std::printf("CT8 subida de confianza de una casa en un año solo por charlas: máx. %d (<= 10) %s\n", ct8_max,
                ct8_ok ? "CUMPLE" : "NO CUMPLE");
    std::printf("CT9 la misma frase de la misma persona en 10 días %lld (0) %s\n", static_cast<long long>(ct9), ct9 == 0 ? "CUMPLE" : "NO CUMPLE");
    std::printf("CT14 texto de carácter dicho por quien no lo tiene %lld (0) %s\n", static_cast<long long>(ct14),
                ct14 == 0 ? "CUMPLE" : "NO CUMPLE");
    // CT12: coverage (on the chats' lines; character, of the people at the end).
    static const std::set<std::string> kNoData = {
        "causa_violencia", "propone_tu_persona", "tras_un_no", "pariente_con_menos_nivel",
        "con_queja", "sin_queja", "pariente_ofendida", "pastor_nino", "con_dote", "con_pago", "deslinde", "arreglo_herencia",
        "se_apaga", "juramento", "ruptura", "herencia_pariente", "herencia_castro", "apartada_con_ninos", "lado_propio",
        "sin_lado"};
    std::string never;
    std::int64_t never_n = 0;
    for (std::size_t k = 0; k < kTalkConditionCount; ++k) {
        const std::string name(kTalkConditions[k]);
        if (holds[k] == 0 && k > talk_cond::kCharacterLast && kNoData.count(name) == 0) {
            never += " " + name;
            ++never_n;
        }
    }
    std::printf("CT12 condiciones nunca verdaderas (sin contar las «sin dato aún»): %lld%s %s\n", static_cast<long long>(never_n),
                never.c_str(), never_n == 0 ? "CUMPLE" : "NO CUMPLE");
    // §12.9: the rhythm.
    const auto week = [](std::int64_t empty, std::int64_t d) { return d > 0 ? 7.0 * static_cast<double>(empty) / static_cast<double>(d) : 0.0; };
    const double ch12 = week(ch12_empty[0], ch12_days[0]), ch12_summer = week(ch12_empty[1], ch12_days[1]),
                 ch12_winter = week(ch12_empty[2], ch12_days[2]);
    // P959: the goal <= 2.0 and <= 2.5; until M2b, <= 2.2 and <= 2.8.
    const bool ch12_goal = ch12 <= 2.0 && ch12_summer <= 2.5 && ch12_winter <= 2.5;
    const bool ch12_ok = ch12 <= 2.2 && ch12_summer <= 2.8 && ch12_winter <= 2.8;  // P1160: final, the 2.81-2.9 of P1052 is gone
    // P1052: between 2.81 and 2.9 in the worst season it is accepted until M2b (with the figure in ADR 0070).
    const bool ch12_m2b = false;  // P1160: no «until M2b» any more
    std::printf("CH12 días sin nada que decidir por semana: media %.2f; verano %.2f, invierno %.2f (<= 2,2 de media y <= 2,8 la peor estación, sin margen, P1160;"
                " objetivo de §8.2 <= 2,0 y <= 2,5: %s) %s\n",
                ch12, ch12_summer, ch12_winter, ch12_goal ? "llega" : "no llega",
                ch12_ok ? "CUMPLE" : ch12_m2b ? "CUMPLE hasta M2b (P1052)" : "NO CUMPLE");
    std::printf("CH12 sin la petición de comida (como antes de P972): media %.2f; verano %.2f, invierno %.2f (sin juzgar)\n",
                week(ch12_food_empty[0], ch12_days[0]), week(ch12_food_empty[1], ch12_days[1]), week(ch12_food_empty[2], ch12_days[2]));
    std::printf("CH12b sin el tiempo ni «¿cómo estás?»: media %.2f; verano %.2f, invierno %.2f (sin juzgar)\n", week(ch12b_empty[0], ch12_days[0]),
                week(ch12b_empty[1], ch12_days[1]), week(ch12b_empty[2], ch12_days[2]));
    std::array<std::int64_t, 3> c_days{}, c_empty{};
    std::int64_t c_people = 0;
    for (const auto& [who, h] : at_home) {
        if (h.slots == 0 || h.home * 3 < h.slots * 2) continue;
        ++c_people;
        for (std::size_t k = 0; k < 3; ++k) {
            c_days[k] += h.days[k];
            c_empty[k] += h.empty[k];
        }
    }
    std::printf("CH12c los que pasan en casa 2 de cada 3 franjas (%lld de %zu personas llevadas, %lld días): media %.2f; verano %.2f, invierno %.2f (sin juzgar, P974)\n",
                static_cast<long long>(c_people), at_home.size(), static_cast<long long>(c_days[0]), week(c_empty[0], c_days[0]),
                week(c_empty[1], c_days[1]), week(c_empty[2], c_days[2]));
    // §12.14: the visits and the work of another house.
    const std::int64_t visits_all = visits[0] + visits[1] + visits[2];
    const double ct27 = pct(visits[0], visits[0] + visits[1]);
    const double ct27_broken = pct(visits[2], visits_all);
    const bool ct27_ok = visits[0] + visits[1] == 0 || (ct27 >= 70 && ct27_broken <= 10);
    std::printf("CT27 visitas cumplidas %lld, en balde %lld, rotas %lld, anuladas %lld; cumplidas / (cumplidas + en balde) %.1f %% (>= 70); rotas %.1f %% (<= 10);"
                " %.2f por semana (tema 2: %lld, tema 3: %lld) %s\n",
                static_cast<long long>(visits[0]), static_cast<long long>(visits[1]), static_cast<long long>(visits[2]),
                static_cast<long long>(visits[3]), ct27, ct27_broken, days > 0 ? 7.0 * static_cast<double>(visits_all) / static_cast<double>(days) : 0.0,
                static_cast<long long>(visits_topic[0]), static_cast<long long>(visits_topic[1]), ct27_ok ? "CUMPLE" : "NO CUMPLE");
    std::printf("CT28 visitas cumplidas sin la visitada (o alguien de su casa) en casa %lld (0); en balde con coste %lld (0) %s\n",
                static_cast<long long>(ct28a), static_cast<long long>(ct28b), ct28a == 0 && ct28b == 0 ? "CUMPLE" : "NO CUMPLE");
    const bool ct29_ok = ct29_thanked == ct29_kept && ct29b == 0;
    std::printf("CT29 visitas cumplidas con su línea y sus gracias esa velada %.0f %% de %lld (100); gracias por una visita en los 7 días siguientes %lld (0) %s\n",
                pct(ct29_thanked, ct29_kept), static_cast<long long>(ct29_kept), static_cast<long long>(ct29b), ct29_ok ? "CUMPLE" : "NO CUMPLE");
    std::printf("CT30 en la velada de una visita, charlas de quien no es de la casa visitada %lld (0); velada del día vacío en día de visita %lld (0) %s\n",
                static_cast<long long>(ct30a), static_cast<long long>(ct30b), ct30a == 0 && ct30b == 0 ? "CUMPLE" : "NO CUMPLE");
    std::printf("CT31 obra de otra casa: cumplidas %lld (en otra obra %lld; 0), en balde %lld (con coste %lld; 0), rotas %lld %s\n",
                static_cast<long long>(works_kept), static_cast<long long>(ct31a), static_cast<long long>(works_vain), static_cast<long long>(ct31b),
                static_cast<long long>(works_broken), ct31a == 0 && ct31b == 0 ? "CUMPLE" : "NO CUMPLE");
    std::printf("CT25 compromisos de la velada con quien habla %lld de %lld (0); cumplidos sin estar con la persona o en la obra %lld (0) %s\n",
                static_cast<long long>(ct25a), static_cast<long long>(evening_promises), static_cast<long long>(ct28a + ct31a),
                ct25a == 0 && ct28a + ct31a == 0 ? "CUMPLE" : "NO CUMPLE");
    std::printf("CT26 la misma casa pide comida dos veces en 14 días sin bajar de 7 días %lld de %lld peticiones (0; respondidas %lld) %s\n",
                static_cast<long long>(ct26), static_cast<long long>(food_asks), static_cast<long long>(food_answers), ct26 == 0 ? "CUMPLE" : "NO CUMPLE");
    const bool ct32_ok = ct32_cases > 0 && pct(ct32_heard, ct32_cases) >= 50 && ct32_leak == 0 && ct32b == 0 && ct32c == 0;
    std::printf("CT32 robos a otra casa con charla en los 14 días siguientes %lld, con alguna línea de 10g %lld (%.1f %%; >= 50); líneas de 10g %lld, "
                "que nombran a quien el castro no sabe %lld (0) %s\n",
                static_cast<long long>(ct32_cases), static_cast<long long>(ct32_heard), pct(ct32_heard, ct32_cases), static_cast<long long>(ct32_lines),
                static_cast<long long>(ct32_leak), ct32_ok ? "CUMPLE" : "NO CUMPLE");
    std::printf("CT32b líneas de 10g del mismo paso y caso repetidas a la misma persona %lld (0); CT32c frases que cierran de una casa con otro "
                "robo abierto %lld (0); frases parciales (paso 6) %lld %s\n",
                static_cast<long long>(ct32b), static_cast<long long>(ct32c), static_cast<long long>(ct32_partial),
                ct32b == 0 && ct32c == 0 ? "CUMPLE" : "NO CUMPLE");
    const bool visits_ok = ct32_ok && ct27_ok && ct28a == 0 && ct28b == 0 && ct29_ok && ct30a == 0 && ct30b == 0 && ct31a == 0 && ct31b == 0 && ct25a == 0 && ct26 == 0;
    const double ct21 = days > 0 ? static_cast<double>(evenings) / static_cast<double>(days) : 0;
    std::printf("CT21 veladas del día vacío al día %.3f (<= 0,45); salen en el %.0f %% de los días vacíos; P948, cortes de lo inesperado de su casa %.3f/día %s\n",
                ct21, pct(evenings, empty_before), days > 0 ? static_cast<double>(house_cuts) / static_cast<double>(days) : 0.0,
                ct21 <= 0.45 ? "CUMPLE" : "NO CUMPLE");
    std::printf("CT16 reproches 7e por franja de compromiso sin aviso guardado %lld (0, P961); con aviso %lld de %lld compromisos; tareas dejadas %lld"
                " (sin aviso %lld y con otra tarea que la avisada %lld: sin reproche ni coste); 7e que nombran el compromiso avisado %lld %s\n",
                static_cast<long long>(ct16), static_cast<long long>(ct16_warned), static_cast<long long>(promises_made),
                static_cast<long long>(ct16_left), static_cast<long long>(ct16_unwarned_left), static_cast<long long>(ct16_other_task), static_cast<long long>(reproach_named),
                ct16 == 0 ? "CUMPLE" : "NO CUMPLE");
    std::printf("P957 la obra contada por quien echó una mano: de día %lld, en la velada %lld (veladas con la obra %lld)\n",
                static_cast<long long>(helped_day), static_cast<long long>(helped_evening), static_cast<long long>(work_topic_evening));
    std::printf("CT17 compromisos con su casa fuera del tema 9 %lld (0); 7e de su casa en franja prometida a ella %lld de %lld 7e (0) %s\n",
                static_cast<long long>(ct17a), static_cast<long long>(ct17b), static_cast<long long>(reproach_7e),
                ct17a == 0 && ct17b == 0 ? "CUMPLE" : "NO CUMPLE");
    const bool ct18_ok = ct18_lines == ct18_kept && ct18_extra == 0;
    std::printf("CT18 cumplidos con su línea %.0f %% de %lld (100); gracias %lld, sin compromiso que agradecer o de más %lld (0) %s\n",
                pct(ct18_lines, ct18_kept), static_cast<long long>(ct18_kept), static_cast<long long>(ct18_thanks),
                static_cast<long long>(ct18_extra), ct18_ok ? "CUMPLE" : "NO CUMPLE");
    std::printf("CT19 el mismo chisme de oficio (persona y oficio) en menos de %d días %lld (0) %s\n",
                30, static_cast<long long>(ct19), ct19 == 0 ? "CUMPLE" : "NO CUMPLE");
    std::printf("CT20 «me dijiste que no» sin un «No» respondido %lld (0); en la tanda por defecto %lld (0) %s\n", static_cast<long long>(ct20),
                static_cast<long long>(ct20_default), ct20 == 0 && ct20_default == 0 ? "CUMPLE" : "NO CUMPLE");
    const double ct22 = pct(ct22_same, ct22_left);
    const bool ct22_ok = ct22_left == 0 || ct22 >= 95;
    std::printf("CT22 franjas dejadas con aviso cuya tarea dejada es la avisada %.1f %% (%lld de %lld; >= 95, P966) %s\n", ct22,
                static_cast<long long>(ct22_same), static_cast<long long>(ct22_left), ct22_ok ? "CUMPLE" : "NO CUMPLE");
    std::printf("CT23 compromisos con la tarea de su casa cambiada sin la línea del alba %lld de %lld cambios (0, P966) %s\n",
                static_cast<long long>(ct23), static_cast<long long>(ct23_changed), ct23 == 0 ? "CUMPLE" : "NO CUMPLE");
    std::printf("P966 correcciones del alba %lld (y %lld avisos que se quitan sin línea: la franja ya no tiene tarea de su casa); cortes del alba %lld en %lld días;"
                " 7e dichos %lld\n",
                static_cast<long long>(rewarned), static_cast<long long>(rewarned_dropped), static_cast<long long>(dawn_cuts),
                static_cast<long long>(dawn_cut_days), static_cast<long long>(reproach_7e));
    const double ct24_year = seeds > 0 && years > 0 ? static_cast<double>(reproach_7e) / (static_cast<double>(seeds) * years) : 0.0;
    const bool ct24_ok = ct24_max_week <= 1 && ct24_year <= 8.0;
    std::printf("CT24 reproches 7e: semanas de una persona llevada con más de uno %lld (la peor, %lld; <= 1); media %.2f por partida y año (<= 8, P969) %s\n",
                static_cast<long long>(ct24_weeks_over), static_cast<long long>(ct24_max_week), ct24_year, ct24_ok ? "CUMPLE" : "NO CUMPLE");
    // QA 3 of M2 (§12.16).
    std::printf("P1164 compromisos anulados con la persona viva en el castro %lld (0); en balde de noche por lo que ya se sabía al alba %lld (0);"
                " en balde al alba %lld, de noche %lld %s\n",
                static_cast<long long>(p1164_void), static_cast<long long>(p1164_known), static_cast<long long>(dawn_vain),
                static_cast<long long>(night_vain), p1164_void == 0 && p1164_known == 0 ? "CUMPLE" : "NO CUMPLE");
    std::printf("P1165 «Mañana iré a echarles una mano» sin obra que trabajar mañana %lld (0) %s\n", static_cast<long long>(p1165),
                p1165 == 0 ? "CUMPLE" : "NO CUMPLE");
    std::printf("P1169 CH12-no (la tanda por defecto, quien no promete): media %.2f; verano %.2f, invierno %.2f (sin juzgar hasta medir P1175)\n",
                week(ch12no_empty[0], ch12no_days[0]), week(ch12no_empty[1], ch12no_days[1]), week(ch12no_empty[2], ch12no_days[2]));
    const auto per_day = [](std::int64_t n, std::int64_t d) { return d > 0 ? static_cast<double>(n) / static_cast<double>(d) : 0.0; };
    std::printf("P1170 CT21 veladas del día vacío al día: año %.3f, verano %.3f, invierno %.3f; de su casa (P973): %lld, %lld en verano, %lld en invierno (sin juzgar)\n",
                per_day(ct21_season[0], season_days[0]), per_day(ct21_season[1], season_days[1]), per_day(ct21_season[2], season_days[2]),
                static_cast<long long>(p973_season[0]), static_cast<long long>(p973_season[1]), static_cast<long long>(p973_season[2]));
    std::printf("VV1 visitas que vienen por semana: %.2f; verano %.2f, invierno %.2f (espero 0,05-0,15, P1207); por motivo: en cama %lld, nacimiento %lld,"
                " luto %lld, convalecencia %lld (a verla a ella %lld); con charla con tema %lld (sin juzgar)%s\n",
                week(vv1_season[0], season_days[0]), week(vv1_season[1], season_days[1]), week(vv1_season[2], season_days[2]),
                static_cast<long long>(vv1_why[1]), static_cast<long long>(vv1_why[2]), static_cast<long long>(vv1_why[3]),
                static_cast<long long>(vv1_why[4]), static_cast<long long>(vv1_you), static_cast<long long>(vv1_topic), visitors ? "" : " [sin visitas]");
    std::printf("VV1 P1222: vienen como vecinas por el parto %lld; puerperios de su casa %lld, sin ninguna visita %lld (sin juzgar)\n",
                static_cast<long long>(vv1_neighbour), static_cast<long long>(puerperia), static_cast<long long>(puerperia_alone));
    const std::int64_t p1164b_sum = p1164b[0] + p1164b[1] + p1164b[2] + p1164b[3];
    std::printf("P1164b el texto contra el mundo: en balde o «no has podido ir» y sí estuvo %lld; «como dijiste» sin estar %lld; en balde al alba"
                " y estuvo %lld; la franja en balde con reproche o confianza %lld (0 cada una, P1223) %s\n",
                static_cast<long long>(p1164b[0]), static_cast<long long>(p1164b[1]), static_cast<long long>(p1164b[2]),
                static_cast<long long>(p1164b[3]), p1164b_sum == 0 ? "CUMPLE" : "NO CUMPLE");
    const std::int64_t p1210_silent = p1210[2] + p1210[3];
    std::printf("P1210 compromisos anulados: ya no la llevas %lld, la persona murió %lld (con su noticia); sin línea %lld (se fue del castro %lld, viva en el castro %lld,"
                " de ellos ya de su casa %lld; visita %lld, obra %lld, siega %lld, leña %lld, carga %lld, niño %lld) (sin juzgar si <= 2) %s\n",
                static_cast<long long>(p1210[0]), static_cast<long long>(p1210[1]), static_cast<long long>(p1210_silent),
                static_cast<long long>(p1210[2]), static_cast<long long>(p1210[3]), static_cast<long long>(p1210[4]),
                static_cast<long long>(p1210_kind[promise_kind::kVisit]), static_cast<long long>(p1210_kind[promise_kind::kWork]),
                static_cast<long long>(p1210_kind[promise_kind::kReap]), static_cast<long long>(p1210_kind[promise_kind::kWood]),
                static_cast<long long>(p1210_kind[promise_kind::kLoad]), static_cast<long long>(p1210_kind[promise_kind::kMind]),
                p1210_silent <= 2 ? "" : "AVISO (más de 2: a Roi con el motivo)");
    const std::int64_t vv2 = vv2_plan + vv2_bed + vv2_age + vv2_visited + vv2_fact + vv2_twice + vv2_week;
    std::printf("VV2 incoherencias: fuera de casa o no descansa ni se reúne %lld, en cama %lld, menor de 14 %lld, la visitada %lld, sin hecho vigente %lld,"
                " dos de la misma casa por el mismo hecho %lld, más de las de la semana %lld (0 cada una) %s\n",
                static_cast<long long>(vv2_plan), static_cast<long long>(vv2_bed), static_cast<long long>(vv2_age),
                static_cast<long long>(vv2_visited), static_cast<long long>(vv2_fact), static_cast<long long>(vv2_twice),
                static_cast<long long>(vv2_week), vv2 == 0 ? "CUMPLE" : "NO CUMPLE");
    std::printf("CT30 ampliado: velada de visita prometida con visita que viene %lld (0) %s\n", static_cast<long long>(ct30c),
                ct30c == 0 ? "CUMPLE" : "NO CUMPLE");
    const bool qa3_ok = p1164_void == 0 && p1164_known == 0 && p1165 == 0 && vv2 == 0 && ct30c == 0 && p1164b_sum == 0;
    const bool rhythm_ok = qa3_ok && visits_ok && ct24_ok && ct22_ok && ct23 == 0 && (ch12_ok || ch12_m2b) && ct21 <= 0.45 && ct16 == 0 && ct17a == 0 && ct17b == 0 && ct18_ok && ct19 == 0 && ct20 == 0 && ct20_default == 0;
    const std::int64_t food_n = food[0] + food[1] + food[2];
    const std::int64_t work_n = work[0] + work[1] + work[2];
    std::printf("CT13 bellota buena %.0f %% / mala %.0f %% de %lld años (25-40 / 20-35); comida bien %.0f / justa %.0f / no llega %.0f %% (>= 5 cada una);"
                " obra empezada %.0f / a medias %.0f / casi %.0f %% (>= 10); callada %.0f, habladora %.0f, audaz %.0f, tímida %.0f %% (25-35)\n",
                pct(acorn_good, acorn_years), pct(acorn_bad, acorn_years), static_cast<long long>(acorn_years), pct(food[0], food_n),
                pct(food[1], food_n), pct(food[2], food_n), pct(work[0], work_n), pct(work[1], work_n), pct(work[2], work_n),
                pct(character[0], people), pct(character[1], people), pct(character[2], people), pct(character[3], people));
    // ---- M2b (P1161).
    std::vector<std::string> cb1_missing;
    const auto rare_template = [](std::string_view key) { return key == "1l" || key == "8g" || key == "10e" || key == "10f" || key == "10i"; };
    for (const TalkTemplate& t : templates_seen) {
        const bool m2b = t.source >= talk_source::kDisputeOpen || (t.source == talk_source::kWhatHappened && t.key != "7a");
        if (!m2b || (!m2b_long && rare_template(t.key))) continue;
        // P1240, P1256: 10f and 10i (and herencia_castro below) are rare on purpose and proven by the
        // hooks of test_talk.cpp («QA of M2b: 10i, 10f and 8g»), not by the batch.
        if (t.key == "10f" || t.key == "10i") continue;
        if (by_template.count(t.key) == 0) cb1_missing.push_back(t.key);
    }
    for (const std::string_view c : {"con_queja", "sin_queja", "pariente_ofendida", "con_pago", "se_apaga", "con_fuera", "herido_pariente",
                                     "deslinde", "juramento", "ruptura", "arreglo_herencia", "apartada_con_ninos", "herencia_castro"}) {
        const bool rare = c == "deslinde" || c == "juramento" || c == "ruptura" || c == "arreglo_herencia" || c == "apartada_con_ninos" ||
                          c == "herencia_castro" || c == "herido_pariente";
        if (c == "herencia_castro" || c == "arreglo_herencia") continue;  // P1256, P1264: rare, by the hooks
        if ((m2b_long || !rare) && cb1_cond[talk_condition_code(c)] == 0) cb1_missing.emplace_back(c);
    }
    const double cb4 = pct(cb4_known, cb4_all);
    const double cb5_pct = pct(cb5, topic_talks);
    const std::int64_t cb3_sum = cb3[0] + cb3[1] + cb3[2] + cb3[3] + cb3[4];
    std::string missing_words;
    for (const std::string& m : cb1_missing) missing_words += " " + m;
    std::printf("CB1 plantillas y textos de M2b que no salen%s: %zu%s %s\n", m2b_long ? " (con las raras, --m2b-largo; 10f, 10i, herencia_castro y arreglo_herencia, por la prueba de ganchos)" : " (sin las raras: 1l, 8g, 10e, 10f, 10i y los textos raros)",
                cb1_missing.size(), missing_words.c_str(), cb1_missing.empty() ? "CUMPLE" : "NO CUMPLE");
    std::printf("CB2 «primera_vez» sobre un hecho que la noche ya contó %lld (0) %s\n", static_cast<long long>(cb2), cb2 == 0 ? "CUMPLE" : "NO CUMPLE");
    std::printf("CB3 quien no debe hablar: 7h-7l de tu persona %lld, 10e/10f/10i por su casa %lld, 8g antes del 8.º día o por la casa del muerto o la que recibe %lld,"
                " 10d tras una herida mortal %lld, 2g de una herida mortal %lld (0 cada uno) %s\n",
                static_cast<long long>(cb3[0]), static_cast<long long>(cb3[1]), static_cast<long long>(cb3[2]), static_cast<long long>(cb3[3]),
                static_cast<long long>(cb3[4]), cb3_sum == 0 ? "CUMPLE" : "NO CUMPLE");
    // P1238 (§12.20): 60-95 %; CB4b, the days until she hears of it (median 2-7), not judged yet.
    const bool cb4_ok = cb4_all == 0 || (cb4 >= 60 && cb4 <= 95);
    std::printf("CB4 pleitos de otras casas que llega a saber en su vigencia: %.0f %% de %lld (60-95, P1238) %s\n", cb4, static_cast<long long>(cb4_all),
                cb4_ok ? "CUMPLE" : "NO CUMPLE");
    std::sort(cb4b_days.begin(), cb4b_days.end());
    const auto quantile = [&](std::size_t num, std::size_t den) {
        return cb4b_days.empty() ? 0LL : static_cast<long long>(cb4b_days[(cb4b_days.size() - 1) * num / den]);
    };
    std::printf("CB4b días desde el suceso hasta que se entera, pleitos ajenos: mediana %lld (cuartiles %lld y %lld; el mismo día %lld de %zu) (2-5, sin juzgar hasta la QA, P1255)\n",
                quantile(1, 2), quantile(1, 4), quantile(3, 4),
                static_cast<long long>(std::count(cb4b_days.begin(), cb4b_days.end(), 0)), cb4b_days.size());
    std::sort(cb4b_mine.begin(), cb4b_mine.end());
    std::printf("CB4b de tu casa: mediana %lld de %zu (<= 2, sin juzgar, P1262)\n",
                cb4b_mine.empty() ? 0LL : static_cast<long long>(cb4b_mine[(cb4b_mine.size() - 1) / 2]), cb4b_mine.size());
    const bool cb5_ok = cb5_pct >= 2 && cb5_pct <= 8;
    std::printf("CB5 quejas de dentro y pleitos (7 de un 67, 10 y 2g) entre las charlas con tema: %.1f %% (2-8) %s\n", cb5_pct, cb5_ok ? "CUMPLE" : "NO CUMPLE");
    std::printf("CB6 réplicas a «¿de parte de quién?»: de una de las dos casas %lld, con lado %lld, sin lado %lld (sin juzgar)\n",
                static_cast<long long>(cb6[0]), static_cast<long long>(cb6[1]), static_cast<long long>(cb6[2]));
    std::printf("CB7 charlas del tema 10 por caso (P1242): A cerrado %lld, B con los de fuera %lld, C habla una parte %lld, D tu casa es parte %lld, E el resto %lld (sin juzgar)\n",
                static_cast<long long>(cb7[1]), static_cast<long long>(cb7[2]), static_cast<long long>(cb7[3]), static_cast<long long>(cb7[4]),
                static_cast<long long>(cb7[5]));
    if (m2b_long && cb7[dispute_case::kParty] == 0) {
        std::printf("AVISO CB7: el caso C (habla una de las partes) no sale en %d x %d (P1263): forzarlo con la prueba de ganchos\n", seeds, years);
    }
    std::printf("CT9b la misma frase del mismo hecho por otra persona en %d días %lld (0) %s\n", ct9b_days,
                static_cast<long long>(ct9b), ct9b == 0 ? "CUMPLE" : "NO CUMPLE");
    std::printf("CB2c «primera_vez» de 7h-7l sobre lo de tu casa %lld (0) %s\n", static_cast<long long>(cb2c), cb2c == 0 ? "CUMPLE" : "NO CUMPLE");
    const bool m2b_ok = cb1_missing.empty() && cb2 == 0 && cb2c == 0 && ct9b == 0 && cb3_sum == 0 && cb4_ok && cb5_ok;
    if (m2b_long) {
        std::printf("%s CB1-CB5, CB2c y CT9b (--m2b-largo: %d semillas x %d años)\n", m2b_ok ? "CUMPLE" : "NO CUMPLE", seeds, years);
        return check && !m2b_ok ? 1 : 0;
    }
    const bool rc1_ok = rc1 == 0 && rc1_yours == 0;
    std::printf("RC1 respuestas del tema 1 de otro grupo o a una línea sin respuesta %lld (0); «¿Y la vuestra cómo viene?» tras el tiempo %lld (0); "
                "de %lld respondidas del tema 1; %lld líneas sin respuesta oídas (P1289, P1290) %s\n",
                static_cast<long long>(rc1), static_cast<long long>(rc1_yours), static_cast<long long>(rc1_answered),
                static_cast<long long>(rc1_silent), rc1_ok ? "CUMPLE" : "NO CUMPLE");
    const bool rc2_ok = rc2 == 0 && rc2b == 0;
    std::printf("RC2 tras «velada_entrada», un texto «oidas», «sin_sujeto» o «testigo» %lld (0) de %lld veladas de oídas; "
                "RC2b un «testigo» de quien no lo vio %lld (0) (P1355) %s\n",
                static_cast<long long>(rc2), static_cast<long long>(rc2_heard), static_cast<long long>(rc2b), rc2_ok ? "CUMPLE" : "NO CUMPLE");
    const bool d6_ok = d6.topics + d6.evenings + d6.work == 0;
    const bool d6a_ok = d6a.topics + d6a.evenings + d6a.work == 0;
    std::printf("D6 del día en que se sabe una muerte de su casa al fin del duelo (%lld días, %lld muertes; de hambre %lld, desde el día "
                "siguiente): temas 4, 5, 8 y 10 %lld, veladas de P949 %lld, compromisos de trabajo ofrecidos %lld (0; para un día del duelo %lld) %s%s\n",
                static_cast<long long>(d6.days), static_cast<long long>(d6_deaths), static_cast<long long>(d6_hunger),
                static_cast<long long>(d6.topics), static_cast<long long>(d6.evenings), static_cast<long long>(d6.work),
                static_cast<long long>(d6.work_inside), d6_ok ? "CUMPLE" : "NO CUMPLE", d6_deaths < 20 ? " · AVISO: muestra corta (< 20 muertes en la casa llevada)" : "");
    std::printf("D6a solo el día de la muerte (%lld días): temas 4, 5, 8 y 10 %lld, veladas %lld, compromisos de trabajo %lld (0) %s\n",
                static_cast<long long>(d6a.days), static_cast<long long>(d6a.topics), static_cast<long long>(d6a.evenings),
                static_cast<long long>(d6a.work), d6a_ok ? "CUMPLE" : "NO CUMPLE");
    const bool all = d6_ok && d6a_ok && ch1_ok && ch2_ok && ch3_ok && ch4_ok && ct7_ok && ct8_ok && ct9 == 0 && ct14 == 0 && ct15_ok && rhythm_ok && m2b_ok && rc1_ok && rc2_ok;
    std::printf("%s CH1-CH4, CH12, CT7-CT9, CT9b, CT14-CT32, CB1-CB5, CB2c, RC1, RC2, D6, D6a (CT12, CT13, CB6, CB7 y CH12b se enseñan sin juzgar)%s\n",
                all ? "CUMPLE" : "NO CUMPLE", rhythm ? "" : " [sin P948 ni P949]");
    return check && !all ? 1 : 0;
}

}  // namespace galsim
