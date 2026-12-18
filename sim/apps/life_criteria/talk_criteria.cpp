// galsim_life_criteria --charla: the criteria of the chats with a topic (M2;
// conversacion.md §8.2 and §12.5). Una vida, the led person following her
// house; odd seeds answer by default, even seeds at random (orders 607 for the
// next day's first three chats). R2, CH5 and CH8 are those of the main pass
// (the chats have topics there too).
//   CH1  chats with a topic (not the 0) >= 85 %
//   CH2  distinct topics every 7 days >= 4 on average; no topic > 35 % of a year
//   CH3  same topic and matter within 7 days: 0; same topic within 7 days <= 3 (p95)
//   CH4  unexpected (2 of another house, 3, 6, 7, 8) every 7 days: 2-4
//   CT7  new requests a day 0.3-1; promises kept by the default routine >= 90 %
//   CT8  rise of a house's trust in a year by chats only <= +10
//   CT9  the same phrase of the same person within 10 days: 0
//   CT12 every condition of the closed list true at least once (but those without data yet)
//   CT13 the spread of the thresholds (§12.5)
//   CT14 a character text said by someone who does not have it: 0

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "galsim/agenda.hpp"
#include "galsim/assembly.hpp"
#include "galsim/calendar.hpp"
#include "galsim/event_kinds.hpp"
#include "galsim/life.hpp"
#include "galsim/scenario.hpp"
#include "galsim/talk.hpp"

namespace galsim {

int talk_criteria(int seeds, int years, const std::string& data_dir, bool check) {
    std::int64_t talks = 0, topic_talks = 0, days = 0, unexpected = 0, requests = 0, kept = 0, closed = 0;
    std::int64_t ch3_matter = 0, ct9 = 0, ct14 = 0, weeks = 0, topics_week_sum = 0;
    std::vector<std::int64_t> same_topic_week;
    double ch2_top = 0;
    std::size_t ch2_top_topic = 0;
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
    FoundingOptions options;
    options.mode = play_mode::kLife;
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
        life.set_talk_funnel(true);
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
        std::vector<std::pair<std::int64_t, std::pair<std::uint64_t, std::uint8_t>>> recent;  // (day, (key, topic))
        std::map<std::pair<PersonId, std::pair<int, int>>, std::int64_t> phrase_day;
        std::map<PersonId, std::int32_t> trust_year;
        std::set<std::uint8_t> week_topics;
        std::array<std::int64_t, talk_topic::kTopics> year_topics{};
        std::int64_t year_total = 0;
        const std::int64_t first = w.days_elapsed();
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
            w.step_days(1);
            const std::int64_t today = w.days_elapsed();
            ++days;
            for (const LifeSystem::TalkLine& l : life.talks()) {
                ++talks;
                if (l.topic == talk_topic::kNone) continue;
                ++topic_talks;
                ++by_topic[l.topic];
                ++year_topics[l.topic];
                ++year_total;
                week_topics.insert(l.topic);
                ++by_template[talk.templates[l.tmpl].key];
                const bool other_house = l.fact.house == kNobody || s.agenda->household_of(l.fact.house) != s.agenda->household_of(life.led());
                if ((l.topic == 2 && other_house) || l.topic == 3 || l.topic == 6 || l.topic == 7 || l.topic == 8) ++unexpected;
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
            for (const LifeSystem::Approach& a : life.today()) {
                if (a.motive == approach_code::kHelp) ++helps;
                if (a.motive == approach_code::kChat && a.detail != chat_code::kTopic) {
                    ++company;
                    company_cuts += a.cuts ? 1 : 0;
                }
            }
            std::erase_if(recent, [&](const auto& r) { return r.first <= today - 7; });
            for (const Event& e : w.events().between(today, today)) {
                if (e.kind == event_kind::kPromise) {
                    const auto state = static_cast<std::uint8_t>((e.value >> 8) & 0xFF);
                    if (state == promise_state::kKept || state == promise_state::kBroken) {
                        ++closed;
                        kept += state == promise_state::kKept ? 1 : 0;
                    }
                }
                if (e.kind == event_kind::kTrustChange && event_kind::trust_cause_of(e.value) == event_kind::trust_cause::kTalk) {
                    const std::int32_t& t = (trust_year[static_cast<PersonId>(e.subject)] += event_kind::trust_delta(e.value));
                    ct8_max = std::max(ct8_max, t);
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
                for (std::size_t k = 0; k < year_topics.size(); ++k) {
                    const double share = year_total > 50 ? static_cast<double>(year_topics[k]) / static_cast<double>(year_total) : 0.0;
                    if (share > ch2_top) {
                        ch2_top = share;
                        ch2_top_topic = k;
                    }
                }
                year_topics = {};
                year_total = 0;
                trust_year.clear();
            }
        }
        const LifeSystem::TalkFunnel& f = life.talk_funnel();
        for (std::size_t k = 0; k < talk_source::kSources; ++k) {
            funnel_created[k] += f.created[k];
            funnel_tellable[k] += f.tellable[k];
            funnel_told[k] += f.told[k];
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
    std::printf("\nEmbudo por fuente (hechos creados / con quien podía contarlo / contados):");
    for (std::size_t k = 0; k < talk_source::kSources; ++k) {
        if (funnel_created[k] == 0 && funnel_told[k] == 0) continue;
        std::printf(" %s %lld/%lld/%lld", std::string(kTalkSourceNames[k]).c_str(), static_cast<long long>(funnel_created[k]),
                    static_cast<long long>(funnel_tellable[k]), static_cast<long long>(funnel_told[k]));
    }
    std::printf("\n");
    const bool ch1_ok = ch1 >= 85;
    const bool ch2_ok = ch2 >= 2.5 && ch2_top <= 0.5;  // P931, until M2b (then >= 4 and <= 35 %)
    const bool ch3_ok = ch3_matter == 0 && p95 <= 3;
    const bool ch4_ok = ch4 >= 1.8 && ch4 <= 4;  // P931, until M2b (then 2-4)
    const bool ct7_ok = ct7a >= 0.2 && ct7a <= 1 && ct7b >= 90;
    const bool ct15_ok = ct15 <= 1 && company_cuts == 0;
    const bool ct8_ok = ct8_max <= 10;
    std::printf("CH1 con tema %.1f %% (>= 85) %s\n", ch1, ch1_ok ? "CUMPLE" : "NO CUMPLE");
    std::printf("CH2 temas distintos cada 7 días %.2f (>= 2,5 hasta M2b; luego 4); el más frecuente de un año %.0f %% (tema %zu; <= 50 hasta M2b; luego 35) %s\n", ch2, 100 * ch2_top, ch2_top_topic,
                ch2_ok ? "CUMPLE" : "NO CUMPLE");
    std::printf("CH3 mismo tema y asunto en 7 días %lld (0); mismo tema en 7 días, p95 %lld (<= 3) %s\n",
                static_cast<long long>(ch3_matter), static_cast<long long>(p95), ch3_ok ? "CUMPLE" : "NO CUMPLE");
    std::printf("CH4 inesperadas cada 7 días %.2f (1,8-4 hasta M2b; luego 2-4) %s\n", ch4, ch4_ok ? "CUMPLE" : "NO CUMPLE");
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
    const std::int64_t food_n = food[0] + food[1] + food[2];
    const std::int64_t work_n = work[0] + work[1] + work[2];
    std::printf("CT13 bellota buena %.0f %% / mala %.0f %% de %lld años (25-40 / 20-35); comida bien %.0f / justa %.0f / no llega %.0f %% (>= 5 cada una);"
                " obra empezada %.0f / a medias %.0f / casi %.0f %% (>= 10); callada %.0f, habladora %.0f, audaz %.0f, tímida %.0f %% (25-35)\n",
                pct(acorn_good, acorn_years), pct(acorn_bad, acorn_years), static_cast<long long>(acorn_years), pct(food[0], food_n),
                pct(food[1], food_n), pct(food[2], food_n), pct(work[0], work_n), pct(work[1], work_n), pct(work[2], work_n),
                pct(character[0], people), pct(character[1], people), pct(character[2], people), pct(character[3], people));
    const bool all = ch1_ok && ch2_ok && ch3_ok && ch4_ok && ct7_ok && ct8_ok && ct9 == 0 && ct14 == 0 && ct15_ok;
    std::printf("%s CH1-CH4, CT7-CT9, CT14, CT15 (CT12 y CT13 se enseñan sin juzgar: sin datos de M2b)\n",
                all ? "CUMPLE" : "NO CUMPLE");
    return check && !all ? 1 : 0;
}

}  // namespace galsim
