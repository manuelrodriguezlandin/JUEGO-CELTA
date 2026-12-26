// M2: the topics of the chats of "Una vida" (conversacion.md §3-§7, §12, §13;
// ADR 0070). Part of LifeSystem: it reads the other systems and the log, and
// only writes its own state and events (kTalk, kTalkAnswer, kPromise,
// kTrustChange with the causes 7-10).

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "galsim/agenda.hpp"
#include "galsim/assembly.hpp"
#include "galsim/calendar.hpp"
#include "galsim/conflicts.hpp"
#include "galsim/construction.hpp"
#include "galsim/demography.hpp"
#include "galsim/event_kinds.hpp"
#include "galsim/food.hpp"
#include "galsim/kinship.hpp"
#include "galsim/larder.hpp"
#include "galsim/life.hpp"
#include "galsim/needs.hpp"
#include "galsim/neighbours.hpp"
#include "galsim/skills.hpp"
#include "galsim/talk.hpp"
#include "galsim/zones.hpp"

namespace galsim {
namespace {

constexpr std::uint8_t kAny = 0xFF;
constexpr std::int32_t kChildAge = 14;   // gossip and its people: 14 or more (§5.8)
constexpr std::int32_t kTellAge = 12;    // who brings a topic (§5.1)
constexpr std::int32_t kElderAge = 50;   // the elders talk of the weather (§5.1)
constexpr std::int32_t kTrustLow = 40;   // §5.7
constexpr std::int32_t kTrustHigh = 70;  // §5.8
constexpr std::int32_t kTrustUnknown = 50;  // a house that never voted: "bastante" (as yes_chance)
constexpr std::size_t kMaxFacts = 96;
constexpr std::int32_t kRepeatExhaustionDays = 14;  // 8d: two in 14 days (§13.2)
constexpr std::int64_t kNeglectedTellDays = 6;      // P955: «el otro día», up to 6 days after
constexpr std::int64_t kNeglectedSpacingDays = 7;   // P969: one 7e to the led person in 7 days at most
constexpr std::uint64_t kEveningPurpose = 8;        // TALK stream of the evening's news (P949)
constexpr std::uint64_t kRumorPurpose = 13;         // TALK stream of the delay of a rumour (P1255; 12 is the text's)
// M2b (§13.5): the bits of a 52/54 value (conflict_value::pack) and of a union fact.
constexpr std::uint8_t dispute_cause(std::int64_t v) noexcept { return static_cast<std::uint8_t>((static_cast<std::uint64_t>(v) >> 32) & 0xFF); }
constexpr std::uint8_t dispute_scale(std::int64_t v) noexcept { return static_cast<std::uint8_t>((static_cast<std::uint64_t>(v) >> 44) & 0xF); }
constexpr std::int64_t kUnionDowry = 0x100;    // a 74 of one of the two that day (con_dote)
constexpr std::int64_t kUnionDowryIn = 0x200;  // ... brought in from another castro (kIn)
constexpr std::int64_t kUnionDowryOther = 0x400;  // ... and it is the partner's (`other`), not `about`'s
constexpr std::int32_t kWoundedTail = 3;       // P1158: 2g while in bed and 3 days more
constexpr std::int32_t kKinSide = 4;           // P851, P1159: kinship sum <= 4

bool lives_in(const World& world, PersonId id, SettlementId castro) {
    const std::span<const Person> all = world.people().all();
    return id != kNobody && id <= all.size() && all[id - 1].home == castro;
}
bool alive(const World& world, PersonId id) {
    const std::span<const Person> all = world.people().all();
    return id != kNobody && id <= all.size() && !all[id - 1].is_dead();
}
std::int64_t age_of(const World& world, PersonId id, std::int64_t day) {
    const std::span<const Person> all = world.people().all();
    if (id == kNobody || id > all.size()) return 0;
    const Person& p = all[id - 1];
    return People::age_years(p, p.is_dead() ? p.death_day : day);
}
std::uint64_t key_of(std::uint8_t source, std::uint64_t about, std::int64_t day, std::int64_t value) {
    return hash_mix(hash_mix(hash_mix(hash_mix(kHashSeed, source), about), static_cast<std::uint64_t>(day)),
                    static_cast<std::uint64_t>(value));
}
constexpr std::size_t kMaxWitnesses = 256;
// The kPromise value (event_kinds.hpp): kind | state << 8 | slot << 16 | warned << 24 (P961) |
// who told her << 32 (P971).
std::int64_t promise_value(const LifeSystem::Promise& pr, std::uint8_t state) {
    return pr.kind | (std::int64_t{state} << 8) | (static_cast<std::int64_t>(pr.slot) << 16) |
           (static_cast<std::int64_t>(pr.warned) << 24) | static_cast<std::int64_t>(std::uint64_t{pr.told} << 32);
}

// P1164: the kPromise value of a promise in vain with its reason (bits 24-31: 0x80 | dawn | why).
std::int64_t vain_value(const LifeSystem::Promise& pr, std::uint8_t why, bool dawn) {
    const auto bits = static_cast<std::uint8_t>(promise_vain::kMarked | (dawn ? promise_vain::kAtDawn : 0) | why);
    LifeSystem::Promise marked = pr;
    marked.warned = bits;
    return promise_value(marked, promise_state::kInVain);
}

}  // namespace

// P957: whether `speaker`, not of the house, worked on the work of this fact on its day.
bool LifeSystem::worked_on(PersonId speaker, const TalkFact& fact) const noexcept {
    if (fact.source != talk_source::kTaskDone && fact.source != talk_source::kNoMaterial) return false;
    return std::any_of(witnesses_.begin(), witnesses_.end(),
                       [&](const Witness& w) { return w.key == fact.key && w.person == speaker; });
}

std::uint8_t LifeSystem::tmpl_code(std::string_view id) const noexcept {
    if (!data_.talk) return kAny;
    const std::vector<TalkTemplate>& t = data_.talk->templates;
    for (std::size_t i = 0; i < t.size(); ++i) {
        if (t[i].id == id) return static_cast<std::uint8_t>(i);
    }
    return kAny;
}

bool LifeSystem::same_house(PersonId a, PersonId b) const noexcept {
    if (agenda_ == nullptr || a == kNobody || b == kNobody) return false;
    const PersonId ha = agenda_->household_of(a);
    return ha != kNobody && ha == agenda_->household_of(b);
}

bool LifeSystem::gossip_said(std::int64_t today, PersonId about, std::int64_t value) const noexcept {
    if (!data_.talk) return false;
    const std::int32_t days = data_.talk->params.days_gossip_person;
    return std::any_of(gossip_.begin(), gossip_.end(),
                       [&](const Gossip& g) { return g.about == about && g.value == value && g.day > today - days; });
}

const LifeSystem::Promise* LifeSystem::promise_in(std::int64_t day, std::size_t slot) const noexcept {
    for (const Promise& p : promises_) {
        if (p.day == day && p.slot == slot && p.activity != agenda_code::kNone) return &p;
    }
    return nullptr;
}

// §6: after the first, only the grave cut: a close relative outside her house in
// bed with mal de pecho, or giving birth.
bool LifeSystem::grave_talk(const World& world, const TalkLine& line) const {
    const TalkFact& f = line.fact;
    if (f.source != talk_source::kInBed && f.source != talk_source::kBirth) return false;
    const PersonId kin = f.source == talk_source::kBirth ? f.other : f.about;
    if (kin == kNobody || kin > world.people().all().size() || kin == led_ || same_house(kin, led_)) return false;
    if (f.source == talk_source::kInBed && !talk_holds(world, talk_condition_code("mal_de_pecho"), line)) return false;
    const std::optional<Kinship> k = kinship(world.people(), led_, kin, 3);
    return k && k->up_a + k->up_b <= 3;
}

void LifeSystem::funnel(std::size_t stage, const TalkFact& f) {
    if (!funnel_on_ || f.source >= talk_source::kSources) return;
    std::vector<std::uint64_t>& keys = funnel_keys_[stage];
    if (std::find(keys.begin(), keys.end(), f.key) != keys.end()) return;
    keys.push_back(f.key);
    std::array<std::int64_t, talk_source::kSources>& count =
        stage == 0 ? funnel_.created : (stage == 1 ? funnel_.tellable : funnel_.told);
    ++count[f.source];
}

void LifeSystem::add_fact(const TalkFact& fact) {
    funnel(0, fact);
    for (TalkFact& f : facts_) {
        if (f.key == fact.key) {
            f.until = std::max(f.until, fact.until);
            return;
        }
    }
    if (facts_.size() >= kMaxFacts) facts_.erase(facts_.begin());
    facts_.push_back(fact);
}

// The facts of the day before (from the log) and of today's state.
void LifeSystem::collect_facts(World& world) {
    const std::int64_t today = world.days_elapsed();
    const TalkData& talk = *data_.talk;
    const TalkParams& p = talk.params;
    // Q4-17: «está muy mal» is not told once she is up (or dead: her death is the news).
    // P1255: a rumour of others lives its validity whole after its delay.
    std::erase_if(facts_, [&](const TalkFact& f) {
        return f.until + rumor_delay(world, f) < today ||
               (f.source == talk_source::kInBed && f.day < today && needs_ != nullptr && !needs_->bedridden(f.about));
    });
    // B2 (calidad 0082 d): a death is told to her once. What was said of it is kept while
    // the fact lives, not dias_sin_repetir: the same voice or its house never brings it
    // again (only a second voice of another house that saw it, P925).
    std::erase_if(said_, [&](const Said& s) {
        if (s.day > today - p.days_no_repeat) return false;
        // P1477: the same for a step of a theft case of another house (10g): one line a step and
        // case to her while it lives, whoever tells it.
        return std::none_of(facts_.begin(), facts_.end(), [&](const TalkFact& f) {
            return f.key == s.key && (f.source == talk_source::kDeath || f.source == talk_source::kHouseTheft);
        });
    });
    std::erase_if(gossip_, [&](const Gossip& g) { return g.day <= today - p.days_gossip_person; });
    std::erase_if(witnesses_, [&](const Witness& w) { return w.day + talk.topics[talk_topic::kWork].validity_days < today; });
    std::erase_if(known_, [&](const Known& k) {
        const bool with_you = k.topic == talk_topic::kGrievance && k.grade == 0;
        return k.day <= today - (with_you ? p.grievance_memory_days : p.memory_days);
    });
    day_facts_.clear();
    const auto validity = [&](std::uint8_t topic) { return talk.topics[topic].validity_days; };
    const auto make = [&](std::uint8_t source, std::string_view tmpl, PersonId about, PersonId house, PersonId other,
                          std::int64_t value, std::int64_t day, std::int64_t days, bool merge) {
        TalkFact f;
        f.day = day;
        f.until = day + days;
        f.source = source;
        f.tmpl = tmpl.empty() ? kAny : tmpl_code(tmpl);
        f.about = about;
        f.house = house;
        f.other = other;
        f.value = value;
        f.key = key_of(source, about, merge ? 0 : day, merge ? 0 : value);
        return f;
    };
    // Today's state: the weather of the day (1a-1c) and the chore that comes (1i).
    if (needs_ != nullptr) {
        const DayWeather& w = needs_->weather_today(world);
        std::int32_t rainy = 0;
        bool storm = false;
        for (std::size_t s = 0; s < agenda_code::kSlots; ++s) {
            rainy += w.rain[s] >= weather_code::kRain ? 1 : 0;
            storm = storm || w.rain[s] == weather_code::kStorm;
        }
        if (rainy >= p.rain_slots || storm) {
            day_facts_.push_back(make(talk_source::kWeatherDay, "", castro_, kNobody, kNobody, 1, today, 0, false));
        } else if (w.frost) {
            day_facts_.push_back(make(talk_source::kWeatherDay, "helada", castro_, kNobody, kNobody, 2, today, 0, false));
        }
    }
    if (food_ != nullptr) {
        const FoodParams& fp = food_->data().params;
        const std::int32_t doy = date_from_days(world.config().start_year, today).day_of_year;
        // The chores (faena codes for the text): 1 sowing, 2 millet sowing, 3 reaping, 4 millet harvest, 5 acorns, 6 slaughter.
        const std::array<std::pair<std::int32_t, std::int64_t>, 7> chores = {{{fp.day_sow_beans, 1},
                                                                               {fp.day_sow_millets, 2},
                                                                               {fp.day_harvest_winter, 3},
                                                                               {fp.day_harvest_millets, 4},
                                                                               {fp.day_sow_winter, 1},
                                                                               {fp.day_acorns, 5},
                                                                               {fp.day_pig_slaughter, 6}}};
        for (const auto& [day, code] : chores) {
            const std::int32_t ahead = ((day - doy) % 365 + 365) % 365;
            if (ahead > 0 && ahead <= p.chore_days) {
                // One key per chore: told once within dias_sin_repetir, not every day of the 14.
                day_facts_.push_back(make(talk_source::kChore, "faena", castro_, kNobody, kNobody, code, today, 0, true));
                break;
            }
        }
    }
    // 9b: the dwelling of a house with an open task and pocos_brazos or fewer of the
    // house on it today asks for hands tomorrow (§13.2; one fact per work).
    if (construction_ != nullptr && food_ != nullptr) {
        const ConstructionData& cd = construction_->data();
        for (const ConstructionSystem::Work& w : construction_->works()) {
            if (w.settlement != castro_ || w.status != build_code::kBuilding || w.paused || w.owner == kNobody) continue;
            if (w.type >= cd.works.size() || cd.works[w.type].cls != build_code::kHouse) continue;
            const std::vector<std::uint8_t>& tasks = cd.works[w.type].tasks;
            std::int64_t open = -1;
            for (std::size_t i = 0; i < w.tasks.size() && i < tasks.size(); ++i) {
                if (w.tasks[i].done < w.tasks[i].required) {
                    open = tasks[i];
                    break;
                }
            }
            if (open < 0) continue;
            std::int32_t hands = 0;
            for (const ConstructionSystem::Assignment& a : construction_->today()) {
                if (a.work == w.id && a.slot == agenda_code::kMorning && same_house(a.person, w.owner)) ++hands;
            }
            if (hands > p.few_hands) continue;
            day_facts_.push_back(make(talk_source::kAskWork, "pedir_obra", w.owner, w.owner, kNobody, open + 1, today, 0, true));
        }
    }
    // Today's harvests (P923), the same day: r in permille above the crop (cosecha_buena/mala).
    if (food_ != nullptr) {
        for (const FoodSystem::Harvested& h : food_->harvested_today()) {
            if (!lives_in(world, h.house, castro_)) continue;
            const std::int64_t permille = std::clamp<std::int64_t>((h.ratio * Fixed::from_int(1000)).floor_int(), 0, 0xFFFFFF);
            add_fact(make(talk_source::kHarvest, "", h.house, h.house, kNobody, h.crop | (permille << 8), today, validity(1), false));
        }
    }
    // 4g and 9c (P923): a work of a house of the castro that found no loads in the pile today.
    if (construction_ != nullptr) {
        for (const ConstructionSystem::PileShort& ps : construction_->pile_short()) {
            const ConstructionSystem::Work* w = construction_->find(ps.work);
            if (w == nullptr || w->owner == kNobody || w->settlement != castro_) continue;
            const std::int64_t v = (std::int64_t{ps.task} + 1) | (std::int64_t{ps.material} << 16);
            add_fact(make(talk_source::kNoMaterial, "obra_falta_material", w->owner, w->owner, kNobody, v, today,
                          validity(talk_topic::kWork), true));
            day_facts_.push_back(make(talk_source::kNoMaterial, "pedir_carga", w->owner, w->owner, kNobody, v | (std::int64_t{1} << 40),
                                      today, 0, false));
        }
    }
    // P957: who worked today on a work of the castro, not of its house, saw what happened to
    // it today: the pile short (told from today) and a task done (told from tomorrow, from
    // the log, with the same key). P973: and who of her own house (she too) worked on a work
    // of her house, so the evening can tell her what she did not see.
    const auto saw = [&](const ConstructionSystem::Assignment& a, PersonId owner) {
        if (!same_house(a.person, owner)) return a.person != led_;  // P957
        return same_house(owner, led_);                              // P973
    };
    const auto lent_a_hand = [&] {
        for (const ConstructionSystem::Assignment& a : construction_->today()) {
            const ConstructionSystem::Work* w = construction_->find(a.work);
            if (w != nullptr && w->owner != kNobody && saw(a, w->owner)) return true;
        }
        return false;
    };
    // Hardly ever (the huts are built by their own house): one pass to know, before the log.
    if (construction_ != nullptr && construction_->worked_day() == today && lent_a_hand()) {
        const auto witness = [&](WorkId work, PersonId owner, std::uint64_t key) {
            for (const ConstructionSystem::Assignment& a : construction_->today()) {
                if (a.work != work || !saw(a, owner)) continue;
                if (std::any_of(witnesses_.begin(), witnesses_.end(),
                                [&](const Witness& x) { return x.key == key && x.person == a.person && x.day == today; })) {
                    continue;
                }
                if (witnesses_.size() >= kMaxWitnesses) witnesses_.erase(witnesses_.begin());
                witnesses_.push_back(Witness{today, key, a.person});
            }
        };
        for (const ConstructionSystem::PileShort& ps : construction_->pile_short()) {
            const ConstructionSystem::Work* w = construction_->find(ps.work);
            if (w == nullptr || w->owner == kNobody || w->settlement != castro_) continue;
            witness(ps.work, w->owner, key_of(talk_source::kNoMaterial, w->owner, 0, 0));
        }
        for (const Event& e : world.events().between(today, today)) {
            if (e.kind != event_kind::kWorkTaskDone) continue;
            const ConstructionSystem::Work* w = construction_->find(static_cast<WorkId>(e.subject));
            if (w == nullptr || w->owner == kNobody || !lives_in(world, w->owner, castro_)) continue;
            witness(w->id, w->owner, key_of(talk_source::kTaskDone, w->owner, today, e.value));
        }
    }
    // 9a (P923, P505 d): a small child for whom someone of the house was put to "cuidar" today
    // (the agenda will need it again tomorrow): the house asks for a hand with the child.
    if (agenda_ != nullptr && food_ != nullptr && act_care_ != agenda_code::kNone) {
        for (const HouseFood& h : food_->houses(world, castro_)) {
            for (const PersonId c : h.members) {
                const std::int64_t age = age_of(world, c, today);
                if (age < 1 || age >= agenda_->data().params.work_age) continue;
                for (const std::size_t s : {agenda_code::kMorning, agenda_code::kAfternoon}) {
                    const PersonId m = agenda_->minder_of(c, s);
                    const SlotPlan* mp = m != kNobody ? agenda_->plan(m, s) : nullptr;
                    if (mp == nullptr || mp->activity != act_care_ || m == led_) continue;
                    day_facts_.push_back(make(talk_source::kMindChild, "pedir_cuidar", c, m, kNobody, static_cast<std::int64_t>(s),
                                              today, 0, true));
                    break;
                }
            }
        }
    }
    for (const TalkFact& f : day_facts_) funnel(0, f);
    if (today < 1) return;
    // The log of the day before (a copy: nothing is recorded while reading).
    const std::span<const Event> logged = world.events().between(today - 1, today - 1);
    const std::vector<Event> events(logged.begin(), logged.end());
    const std::int64_t logged_base = logged.empty() ? 0 : logged.data() - world.events().events().data();
    const auto ours = [&](PersonId id) { return lives_in(world, id, castro_); };
    // P1464 (10g): a step of the case of a theft against another house of the castro, as the
    // castro knows it (the neighbour only once known). A step ends the one before (one fact a
    // case); 10 days. Never her own house's (the night tells it, P1449).
    static constexpr std::string_view kStep[] = {"", "robo_casa_alba", "robo_casa_sabido", "robo_casa_pista", "robo_casa_devuelto",
                                                 "robo_casa_perdido", "robo_casa_devuelto_parte"};
    // P1477: «arreglado» is the house, not the case: given back (step 4) while the house has
    // another theft open is the partial step 6 (one key with the 4: one line a step and case).
    const auto other_open = [&](const TheftCase& k) {
        for (const TheftCase& o : conflicts_->theft_cases()) {
            if (o.number != k.number && same_house(o.house, k.house) && conflicts_->case_open(o)) return true;
        }
        return false;
    };
    const auto theft_step = [&](std::uint32_t number, std::uint8_t step, std::int64_t d) {
        if (conflicts_ == nullptr) return;
        const TheftCase* k = conflicts_->theft_case(number);
        if (k == nullptr || !ours(k->house) || (led_ != kNobody && same_house(k->house, led_))) return;
        if (step == 4 && other_open(*k)) step = 6;
        if (step < 1 || step > 6 || tmpl_code(kStep[step]) == kAny) return;
        const bool known = k->state == theft_code::kKnown;
        const std::int64_t v = std::int64_t{step} | std::int64_t{known ? k->thief : conflict_value::kNoNeighbour} << 8 |
                               std::int64_t{number} << 16;
        std::erase_if(facts_, [&](const TalkFact& x) { return x.source == talk_source::kHouseTheft && ((x.value >> 16) & 0xFFFFFF) == number; });
        TalkFact f = make(talk_source::kHouseTheft, kStep[step], kNobody, k->house, kNobody, v, d, 10, false);
        f.key = key_of(talk_source::kHouseTheft, number, step == 6 ? 4 : step, 0);
        add_fact(f);
    };
    // P1477: a «devuelto» told days later follows what the house has open today.
    if (conflicts_ != nullptr && tmpl_code(kStep[6]) != kAny) {
        for (TalkFact& f : facts_) {
            const auto step = static_cast<std::uint8_t>(f.value & 0xFF);
            if (f.source != talk_source::kHouseTheft || (step != 4 && step != 6)) continue;
            const TheftCase* k = conflicts_->theft_case(static_cast<std::uint32_t>((f.value >> 16) & 0xFFFFFF));
            if (k == nullptr) continue;
            const std::uint8_t now = other_open(*k) ? 6 : 4;
            if (now == step) continue;
            f.value = (f.value & ~std::int64_t{0xFF}) | now;
            f.tmpl = tmpl_code(kStep[now]);
        }
    }
    for (const Event& e : events) {
        const auto subject = static_cast<PersonId>(e.subject);
        const auto object = static_cast<PersonId>(e.object);
        const std::int64_t d = e.day;
        switch (e.kind) {
            case event_kind::kWeather: {
                if (e.subject != 0 && e.subject != castro_) break;
                std::string_view t;
                switch (e.object) {
                    case food_code::kDrySummer: t = "verano_seco"; break;
                    case food_code::kAutumnRain:
                    case food_code::kSpringRain:
                    case food_code::kLateRain: t = "lluvias_largas"; break;
                    case food_code::kStorm: t = "temporal"; break;
                    case food_code::kHarvestRain: t = "siega_lluvia"; break;
                    case food_code::kColdSpell:
                    case food_code::kLateFrost: t = "helada"; break;
                    default: break;
                }
                if (!t.empty()) {
                    add_fact(make(talk_source::kWeatherYear, t, castro_, kNobody, kNobody, static_cast<std::int64_t>(e.object),
                                  d, validity(1), false));
                }
                break;
            }
            // kHarvest: told from today's harvests (food's harvested_today, above), with r.
            case event_kind::kAcornYear: {
                if (e.subject != castro_) break;
                const Fixed factor = Fixed::from_int(static_cast<std::int32_t>(std::clamp<std::int64_t>(e.value, 0, 100000))) / Fixed::from_int(100);
                const std::string_view t = factor >= p.acorn_good ? "anio_bellota_buena"
                                           : factor <= p.acorn_bad ? "anio_bellota_mala"
                                                                   : std::string_view{};
                if (!t.empty()) add_fact(make(talk_source::kAcornYear, t, castro_, kNobody, kNobody, e.value, d, 14, false));
                break;
            }
            case event_kind::kCatarro:
                if (!ours(subject)) break;
                if (e.value >= 4) add_fact(make(talk_source::kCatarro, "fiebre", subject, subject, kNobody, e.value, d, validity(2), false));
                if (object != kNobody && ours(object) && age_of(world, object, today) >= kChildAge) {
                    add_fact(make(talk_source::kContagion, "chisme_contagio", object, object, subject, 0, d, validity(8), false));
                }
                break;
            case event_kind::kChestIllness:
                if (ours(subject)) add_fact(make(talk_source::kInBed, "en_cama", subject, subject, kNobody, e.value, d, e.value + validity(2), false));
                break;
            case event_kind::kFoodShortage:
                if (ours(subject)) add_fact(make(talk_source::kShortage, "", subject, subject, kNobody, e.value, d, validity(2), true));
                break;
            case event_kind::kSeedEaten:
                if (ours(subject)) add_fact(make(talk_source::kSeed, "chisme_simiente", subject, subject, kNobody, 0, d, validity(8), true));
                break;
            case event_kind::kExhaustion: {
                if (!ours(subject)) break;
                const bool again = std::any_of(facts_.begin(), facts_.end(), [&](const TalkFact& f) {
                    return f.source == talk_source::kExhaustion && f.about == subject && f.day > d - kRepeatExhaustionDays;
                });
                add_fact(make(talk_source::kExhaustion, "agotamiento", subject, subject, kNobody, 0, d, validity(2), false));
                if (again && age_of(world, subject, today) >= kChildAge) {
                    add_fact(make(talk_source::kExhaustedAgain, "chisme_agotamiento", subject, subject, kNobody, 0, d, validity(8), false));
                }
                break;
            }
            case event_kind::kBirth:
                if (ours(subject) && alive(world, object)) {
                    add_fact(make(talk_source::kBirth, "nacimiento", subject, object, object, 0, d, validity(3), false));
                }
                break;
            case event_kind::kUnion: {
                if (!ours(subject) && !ours(object)) break;
                // Across castros: a move for the union the same day from or to another settlement.
                bool across = false;
                for (const Event& m : events) {
                    if (m.kind != event_kind::kMove || (m.subject != e.subject && m.subject != e.object)) continue;
                    if (event_kind::move_reason_of(m.value) == event_kind::move_reason::kUnion &&
                        event_kind::move_origin(m.value) != m.object) {
                        across = true;
                    }
                }
                // P1155: con_dote, a 74 (kOut, or kIn from another castro) of one of the two that day.
                std::int64_t dowry = 0;
                for (const Event& m : events) {
                    if (m.kind != event_kind::kHerdDowry || (m.subject != e.subject && m.subject != e.object) || dowry != 0) continue;
                    const std::uint8_t how = herd_value::how(m.value);
                    if (how != herd_value::kOut && how != herd_value::kIn) continue;
                    dowry = kUnionDowry | (how == herd_value::kIn ? kUnionDowryIn : 0) | (m.subject == e.object ? kUnionDowryOther : 0);
                }
                add_fact(make(talk_source::kUnion, "union", subject, subject, object, (across ? 1 : 0) | dowry, d, validity(3), false));
                break;
            }
            case event_kind::kDeath: {
                if (!ours(subject)) break;
                // A death of her close kin is not a chat: it already cut as "in your house" or as grave (§5.3).
                if (led_ != kNobody) {
                    const std::optional<Kinship> k = kinship(world.people(), led_, subject, 3);
                    if (k && k->up_a + k->up_b <= 3) break;
                }
                const bool child = age_of(world, subject, today) < kChildAge;
                // P971: the house of a death is that of someone close to the dead, alive in the
                // castro (visit_target): who speaks is of it or not, and a visit goes there.
                TalkFact death = make(talk_source::kDeath, child ? "muerte_criatura" : "muerte", subject, subject, kNobody, e.value, d,
                                      14, false);
                death.house = visit_target(world, death);
                add_fact(death);
                break;
            }
            case event_kind::kWorkTaskDone:
            case event_kind::kWorkDamage:
            case event_kind::kWorkCondition: {
                if (construction_ == nullptr) break;
                const ConstructionSystem::Work* w = construction_->find(static_cast<WorkId>(e.subject));
                if (w == nullptr || w->owner == kNobody || !ours(w->owner)) break;
                if (e.kind == event_kind::kWorkTaskDone) {
                    add_fact(make(talk_source::kTaskDone, "obra_tarea_hecha", w->owner, w->owner, kNobody, e.value, d, validity(4), false));
                } else if (e.kind == event_kind::kWorkDamage) {
                    add_fact(make(talk_source::kDamage, "obra_dano", w->owner, w->owner, kNobody, e.value, d, validity(4), false));
                } else if (e.value >= 1 && e.value <= 3) {
                    const std::string_view t = e.value == 1 ? "obra_gotea" : e.value == 2 ? "obra_sin_techo" : "obra_postes";
                    add_fact(make(talk_source::kCondition, t, w->owner, w->owner, kNobody, e.value, d, validity(4), false));
                }
                // The work (for "¿Cuánto os falta?"): in `other` as a work id would mix kinds; kept in the key only.
                break;
            }
            case event_kind::kHousing:
                if (ours(subject) && (e.value == 4 || e.value == 5)) {
                    add_fact(make(talk_source::kHousing, "casa_bajo_techo", subject, subject, kNobody, e.value, d, validity(4), false));
                }
                break;
            case event_kind::kErrandBack: {
                const auto line = static_cast<std::uint64_t>(e.object >> 16) & 0xFFFFU;
                if (ours(subject) && line != 0xFFFFU) {
                    add_fact(make(talk_source::kErrandSeen, "encargo_visto", subject, subject, kNobody,
                                  static_cast<std::int64_t>(e.object), d, validity(6), false));
                }
                break;
            }
            case event_kind::kZoneChanged: {
                if (zones_ == nullptr) break;
                const Zone* z = zones_->zone(static_cast<ZoneId>(e.subject));
                if (z == nullptr || z->settlement != castro_) break;
                add_fact(make(talk_source::kZoneChanged, "zona_resiente", castro_, kNobody, kNobody,
                              static_cast<std::int64_t>(e.subject) | (static_cast<std::int64_t>(z->kind) << 32), d, validity(6), false));
                break;
            }
            case event_kind::kSlotNeglected: {
                if (subject != led_) break;
                // P1219 b: a slot lost on a promise in vain is not reproached (nor costs trust).
                if (slot_in_vain(events, led_, e.object)) break;
                // P1168: «cuidar» left because her own baby went with her (a visit of that evening).
                if ((e.value & 0xFF) == act_care_ && e.object == agenda_code::kEvening) {
                    bool visited = false;
                    for (const Event& k : events) {
                        visited = visited || (k.kind == event_kind::kPromise && static_cast<PersonId>(k.subject) == led_ &&
                                              (k.value & 0xFF) == promise_kind::kVisit &&
                                              (((k.value >> 8) & 0xFF) == promise_state::kKept || ((k.value >> 8) & 0xFF) == promise_state::kInVain));
                    }
                    if (visited && agenda_ != nullptr && has_baby(world, d, agenda_->data().params.nursing_days)) break;
                }
                // P951 and P950: a slot she spent on a promise kept that day. With her own house
                // (a request of hers) her house does not reproach it; with another, the reproach
                // names it (`other`, the one she was with). P961: only for the task the warning
                // named when she accepted; without a warning, or if the plan changed and she
                // left another task, neither reproach nor cost.
                PersonId with = kNobody;
                std::int64_t warned = agenda_code::kNone;
                for (const Event& k : events) {
                    if (k.kind == event_kind::kPromise && static_cast<PersonId>(k.subject) == led_ &&
                        ((k.value >> 8) & 0xFF) == promise_state::kKept && ((k.value >> 16) & 0xFF) == static_cast<std::int64_t>(e.object)) {
                        with = static_cast<PersonId>(k.object);
                        warned = promise_warned_of(k.value);
                    }
                }
                if (with != kNobody && same_house(with, led_)) break;
                if (with != kNobody && (warned == agenda_code::kNone || warned != (e.value & 0xFF))) break;
                const std::int64_t value = (e.value & 0xFF) | (static_cast<std::int64_t>(e.object) << 32);
                // P955: one reproach for a run of days leaving the same task, and one in 7 days
                // for that task at most: a fact that goes on (left yesterday or today) or that was
                // said within dias_sin_repetir takes the new day instead of a new fact.
                TalkFact* run = nullptr;
                for (TalkFact& f : facts_) {
                    if (f.source != talk_source::kNeglected || (f.value & 0xFF) != (e.value & 0xFF)) continue;
                    const bool said = std::any_of(said_.begin(), said_.end(), [&](const Said& s) { return s.key == f.key; });
                    if (f.day >= d - 1 || said) run = &f;
                }
                if (run != nullptr) {
                    run->day = d;
                    run->until = std::max(run->until, d + talk.topics[talk_topic::kGrievance].with_you_validity_days);
                    run->value = value;
                    run->other = with;
                    break;
                }
                TalkFact f = make(talk_source::kNeglected, "tarea_dejada", led_, led_, with, value, d,
                                  talk.topics[talk_topic::kGrievance].with_you_validity_days, false);
                f.with_you = true;
                add_fact(f);
                break;
            }
            case event_kind::kSkillLevel: {
                const auto cause = static_cast<std::uint32_t>(static_cast<std::uint64_t>(e.value) >> 32);
                // P953: the same person and trade, once in dias_chisme_persona days.
                if (ours(subject) && cause == event_kind::skill_cause::kPractice && age_of(world, subject, today) >= kChildAge &&
                    !gossip_said(today, subject, static_cast<std::int64_t>(e.object))) {
                    add_fact(make(talk_source::kSkill, "chisme_habilidad", subject, subject, kNobody, static_cast<std::int64_t>(e.object), d, validity(8), false));
                }
                break;
            }
            case event_kind::kWorkDeclined:
                if (ours(object)) add_fact(make(talk_source::kWorkDeclined, "chisme_no_obra", object, object, kNobody, e.value, d, validity(8), true));
                break;
            case event_kind::kErrandAnswer:
                if (ours(subject) && (e.value & 0xFF) == 2 && age_of(world, subject, today) >= kChildAge) {
                    add_fact(make(talk_source::kErrandNo, "chisme_no_encargo", subject, subject, kNobody, static_cast<std::int64_t>(e.object), d, validity(8), false));
                }
                break;
            case event_kind::kFirewood: {
                const std::int64_t what = e.value & 0xFF;
                if (what == zone_code::kWoodPoor && ours(subject)) {
                    add_fact(make(talk_source::kWood, "pedir_lena", subject, subject, kNobody, what, d + 1, validity(9), false));
                }
                break;
            }
            // ---- M2b (§13.5): the conflicts of the castro, the herd of the house.
            case event_kind::kGrievance: {
                // 67 inside (P1157, P1153): the offended house (subject) about the house pointed at.
                if (e.subject == 0 || !ours(subject) || !ours(object)) break;
                const std::uint8_t cause = conflict_value::grievance_cause(e.value);
                std::string_view t;
                switch (cause) {
                    case conflict_code::kCauseStrayCattle: t = "ganado_en_sembrado"; break;
                    case conflict_code::kCauseBorders: t = "lindes"; break;
                    case conflict_code::kCauseWork:
                        // P1268: only the turns speak of turns; a debt (or a work) is told
                        // by the generic news of the dispute (pleito_abierto) until its phrases exist.
                        if (conflict_value::work_origin(conflict_value::grievance_site(e.value)) == conflict_value::kWorkTurns) t = "turnos_zona";
                        break;
                    case conflict_code::kCauseInsults: t = "rina_fiesta"; break;
                    case conflict_code::kCauseInheritance: t = "herencia_reclamada"; break;
                    case conflict_code::kCauseTrespass: t = "lena_de_mas"; break;
                    default: break;
                }
                if (t.empty()) break;
                TalkFact f = make(talk_source::kWhatHappened, t, static_cast<PersonId>(conflict_value::grievance_who(e.value)), subject,
                                  object, e.value, d, validity(talk_topic::kGrievance), false);
                // P1152: with a complaint it is the conflict that opens the same day: one key.
                if (conflict_value::grievance_complained(e.value)) {
                    for (const Event& o : events) {
                        if (o.kind == event_kind::kConflictOpened && o.subject == e.subject && o.object == e.object &&
                            dispute_scale(o.value) == conflict_scale::kA && dispute_cause(o.value) == cause) {
                            f.key = key_of(talk_source::kDisputeOpen, conflict_value::id_of(o.value), 0, 0);
                        }
                    }
                }
                add_fact(f);
                break;
            }
            case event_kind::kConflictOpened:
            case event_kind::kConflictClosed: {
                // Scale A between two houses of ours; scale B when a neighbour complains of a house of
                // ours (con_fuera). Never the thefts nor the revenges (the night tells them, P1150).
                const std::uint8_t scale = dispute_scale(e.value);
                const std::uint8_t cause = dispute_cause(e.value);
                // P1464 (10g): the claim of a known theft case of another house, closed.
                if (cause == conflict_code::kCauseTheft && e.kind == event_kind::kConflictClosed && conflicts_ != nullptr) {
                    const std::uint32_t id = conflict_value::id_of(e.value);
                    const Conflict* c = conflicts_->get(id);
                    for (const TheftCase& k : conflicts_->theft_cases()) {
                        if (k.conflict != id || k.state != theft_code::kKnown || c == nullptr) continue;
                        const std::uint8_t out = conflict_value::outcome_of(e.value);
                        const bool back = out == conflict_code::kAgreement || out == conflict_code::kRecovered ||
                                          out == conflict_code::kCompensation ||
                                          std::any_of(c->returned.begin(), c->returned.end(), [](std::int32_t n) { return n > 0; });
                        // P1660: «perdido» is one piece of news a theft. If the case was already given up
                        // (dropped or a year gone, the step 5 of before), the claim closed without anything
                        // back says nothing more: «sabido» already told who it was.
                        // (The same reading as the kCaseClosed step below: dropped always, a year gone
                        // only while not known.)
                        bool lost_before = false;
                        bool known_then = false;
                        for (const Event& x : back ? std::span<const Event>{} : world.events().between(k.day, d)) {
                            if (theft_code::number_of(x.value) != k.number) continue;
                            if (x.kind == event_kind::kTheftKnowledge && theft_code::state_of(x.value) == theft_code::kKnown) known_then = true;
                            if (x.kind != event_kind::kCaseClosed) continue;
                            const std::uint8_t act = theft_code::act_of(x.value);
                            lost_before = lost_before || act == theft_code::kEndLetBe || (act == theft_code::kEndExpired && !known_then);
                        }
                        if (!lost_before) theft_step(k.number, back ? 4 : 5, d);
                    }
                }
                if (cause == conflict_code::kCauseTheft || cause == conflict_code::kCauseRevenge) break;
                const bool inside = scale == conflict_scale::kA && ours(subject) && ours(object);
                const bool outside = scale == conflict_scale::kB && e.subject == 0 && ((static_cast<std::uint64_t>(e.value) >> 48) & 0xFF) != 0 &&
                                     ours(object);
                if (!inside && !outside) break;
                const std::uint32_t id = conflict_value::id_of(e.value);
                const PersonId complains = inside ? subject : kNobody;
                if (e.kind == event_kind::kConflictOpened) {
                    TalkFact f = make(talk_source::kDisputeOpen, "pleito_abierto", kNobody, complains, object, e.value, d,
                                      validity(talk_topic::kDispute), false);
                    f.key = key_of(talk_source::kDisputeOpen, id, 0, 0);
                    add_fact(f);
                    break;
                }
                // Closed: the open news ends (another fact, with its key).
                const std::uint64_t open_key = key_of(talk_source::kDisputeOpen, id, 0, 0);
                std::erase_if(facts_, [&](const TalkFact& x) { return x.key == open_key && x.source == talk_source::kDisputeOpen; });
                const std::uint8_t out = conflict_value::outcome_of(e.value);
                std::string_view t;
                std::uint8_t source = talk_source::kDisputeClosed;
                PersonId leaver = object;
                switch (out) {
                    case conflict_code::kAgreement:
                    case conflict_code::kCompensation:
                    case conflict_code::kSettled: t = "pleito_arreglado"; break;
                    case conflict_code::kFadeAway:
                    case conflict_code::kOath:
                    case conflict_code::kBreak: t = "pleito_sin_arreglo"; break;
                    case conflict_code::kFight: {
                        if (!inside) break;
                        // P1153: not after a mortal wound or a death of that fight (3c with causa_violencia).
                        bool mortal = false;
                        for (const Event& w : events) {
                            mortal = mortal || (w.kind == event_kind::kWound && chase_code::wound_phase_of(w.value) == chase_code::kPhaseMortal &&
                                                chase_code::wound_conflict_of(w.value) == id);
                        }
                        if (!mortal) t = "pleito_a_golpes";
                        break;
                    }
                    case conflict_code::kLeaves:
                        if (!inside) break;
                        t = "casa_se_va";
                        source = talk_source::kLeaves;
                        if (lives_in(world, object, castro_) && !lives_in(world, subject, castro_)) leaver = subject;
                        break;
                    default: break;
                }
                if (t.empty()) break;
                // 10f: `other` is the house that goes and `house` the other one (the regla of 10e/10f).
                const PersonId other = source == talk_source::kLeaves ? leaver : object;
                const PersonId house = source == talk_source::kLeaves ? (leaver == object ? subject : object) : complains;
                TalkFact f = make(source, t, kNobody, house, other, e.value, d, validity(talk_topic::kDispute), false);
                f.key = key_of(source, id, 0, 0);
                add_fact(f);
                break;
            }
            case event_kind::kSetAside: {
                // 68 when it starts (10e): `other` the house set aside, `house` the one that complained.
                if (e.value != 1 || !ours(subject) || conflicts_ == nullptr) break;
                const Conflict* c = conflicts_->get(static_cast<std::uint32_t>(e.object));
                if (c == nullptr || !c->inside()) break;
                const PersonId complains = same_house(c->house, subject) ? c->accused : c->house;
                TalkFact f = make(talk_source::kSetAside, "casa_apartada", kNobody, complains, subject, static_cast<std::int64_t>(e.object), d,
                                  validity(talk_topic::kDispute), false);
                f.key = key_of(talk_source::kSetAside, e.object, 0, 0);
                add_fact(f);
                break;
            }
            case event_kind::kLeaveWarning: {
                // 69 (P1159): «hablan de irse» while the warning lives (14 days at most); «se va» (10f).
                const std::uint8_t phase = conflict_value::warning_phase(e.value);
                const std::uint64_t talk_key = key_of(talk_source::kLeaveTalk, e.subject, 0, e.object);
                if (phase != conflict_value::kWarned) {
                    std::erase_if(facts_, [&](const TalkFact& x) { return x.key == talk_key && x.source == talk_source::kLeaveTalk; });
                }
                if (phase == conflict_value::kWarned && ours(subject)) {
                    TalkFact f = make(talk_source::kLeaveTalk, "hablan_de_irse", kNobody, object, subject, e.value, d,
                                      validity(talk_topic::kDispute), false);
                    f.key = talk_key;
                    add_fact(f);
                } else if (phase == conflict_value::kWarnLeft) {
                    TalkFact f = make(talk_source::kLeaves, "casa_se_va", kNobody, object, subject, 0, d, validity(talk_topic::kDispute),
                                      false);
                    f.key = key_of(talk_source::kLeaves, e.subject, d, e.object);
                    add_fact(f);
                }
                break;
            }
            case event_kind::kCattleTheft: {
                // P1464 (10g): against a house of ours, the dawn (only with a case: P1460).
                if (e.subject != 0 && conflicts_ != nullptr) {
                    const std::int64_t index = &e - events.data() + logged_base;
                    for (const TheftCase& k : conflicts_->theft_cases()) {
                        if (k.origin == index) theft_step(k.number, 1, d);
                    }
                    break;
                }
                // 62 between neighbours (10h, P1159): news, 10 days.
                if (e.subject != 0) break;
                const TheftValue tv = TheftValue::unpack(e.value);
                if (tv.victim == 0) break;
                add_fact(make(talk_source::kNeighbourTheft, "robo_vecinos", kNobody, kNobody, kNobody,
                              static_cast<std::int64_t>(e.object) | (std::int64_t{tv.victim} << 8), d, 10, false));
                break;
            }
            case event_kind::kTheftKnowledge: {
                // P1464 (10g): known (2), or known by a strong clue that cut the time the same day (3, P1463).
                if (theft_code::state_of(e.value) != theft_code::kKnown) break;
                const std::uint32_t number = theft_code::number_of(e.value);
                bool strong = false;
                for (const Event& c : events) {
                    strong = strong || (c.kind == event_kind::kTheftClue && theft_code::number_of(c.value) == number && theft_code::clue_cuts_of(c.value));
                }
                theft_step(number, strong ? 3 : 2, d);
                break;
            }
            case event_kind::kCaseClosed: {
                // P1464 (10g): given back by the accused (4), all back (4), dropped or a year gone (5; once).
                const std::uint32_t number = theft_code::number_of(e.value);
                const std::uint8_t why = theft_code::act_of(e.value);
                if (why == theft_code::kEndCeded || why == theft_code::kEndBack) theft_step(number, 4, d);
                if (why == theft_code::kEndLetBe) theft_step(number, 5, d);
                if (why == theft_code::kEndExpired && conflicts_ != nullptr) {
                    const TheftCase* k = conflicts_->theft_case(number);
                    bool dropped = false;
                    if (k != nullptr) {
                        for (const Event& x : world.events().between(k->day, d)) {
                            dropped = dropped || (x.kind == event_kind::kCaseClosed && theft_code::number_of(x.value) == number &&
                                                  theft_code::act_of(x.value) == theft_code::kEndLetBe);
                        }
                    }
                    if (!dropped && k != nullptr && k->state != theft_code::kKnown) theft_step(number, 5, d);
                }
                break;
            }
            case event_kind::kWound: {
                // 57 wound phase of someone of the castro (2g, P1158, P1178: never a mortal one).
                if (!ours(subject) || chase_code::wound_phase_of(e.value) != chase_code::kPhaseWound) break;
                add_fact(make(talk_source::kWounded, "herido", subject, subject, kNobody, e.value, d, kWoundedTail, false));
                break;
            }
            case event_kind::kHerdRebuild:
            case event_kind::kHerdSurplus:
                // 75/76 of the castro (1k, 1l, P1155): 7 days.
                if (e.subject != 0 || static_cast<SettlementId>(e.object) != castro_) break;
                add_fact(make(talk_source::kSlaughter, e.kind == event_kind::kHerdRebuild ? "matanza_corta" : "matanza_larga", castro_,
                              kNobody, kNobody, e.value, d, 7, false));
                break;
            case event_kind::kHerdInherited: {
                // 73 kToKin / kToCastro (8g, P852): from the 8th day after the death, for 10 days; told by
                // a third house (not the dead's, `other`, nor the one that takes it, `house`).
                const std::uint8_t how = herd_value::how(e.value);
                if ((how != herd_value::kToKin && how != herd_value::kToCastro) || !ours(object)) break;
                const Person* dead = subject != kNobody && subject <= world.people().all().size() ? &world.people().all()[subject - 1] : nullptr;
                if (dead == nullptr || !dead->is_dead() || dead->home != castro_) break;
                const std::int64_t from = d + talk.params.inherit_respect_days;
                TalkFact f = make(talk_source::kHerdHeir, "chisme_herencia", subject, object, kNobody, e.value, from, 10, false);
                TalkFact death;
                death.source = talk_source::kDeath;
                death.about = subject;
                f.other = visit_target(world, death);  // someone close of the dead: her house
                add_fact(f);
                break;
            }
            default: break;
        }
    }
    // P1158: 2g lives while the wounded is in bed and kWoundedTail days more.
    if (needs_ != nullptr) {
        for (TalkFact& f : facts_) {
            if (f.source == talk_source::kWounded && needs_->bedridden(f.about)) f.until = std::max(f.until, today + kWoundedTail);
        }
    }
    update_news(world, events);
}

std::uint8_t LifeSystem::template_for(const World& world, const TalkFact& fact, PersonId speaker) const {
    if (fact.source == talk_source::kHarvest) return tmpl_code(same_house(speaker, fact.house) ? "cosecha_propia" : "cosecha_otra");
    if (fact.source == talk_source::kShortage) {
        return tmpl_code(same_house(speaker, fact.house) ? "hambre_casa_propia" : "hambre_casa_otra");
    }
    if (fact.source == talk_source::kWeatherDay && fact.tmpl == kAny) {
        TalkLine line;
        line.who = speaker;
        line.fact = fact;
        return tmpl_code(talk_holds(world, talk_condition_code("en_siega"), line) ? "siega_lluvia" : "tiempo_lluvia");
    }
    return fact.tmpl;
}

// Whether the speaker can bring this fact now (P925): kFirstVoice if nobody told it to her
// within dias_sin_repetir; kSecondVoice if it came once as «se dice» and now comes from
// someone who saw it, of another house than the first voice (topics 2, 3, 4, 6 and 7, up
// to voces_por_hecho); kNoVoice otherwise.
std::uint8_t LifeSystem::second_voice(const TalkFact& fact, PersonId speaker, std::uint8_t topic) const {
    const Said* first = nullptr;
    std::int32_t voices = 0;
    for (const Said& s : said_) {
        if (s.key != fact.key) continue;
        if (first == nullptr) first = &s;
        ++voices;
    }
    if (voices == 0) return kFirstVoice;
    const TalkParams& p = data_.talk->params;
    if (voices >= p.voices_per_fact) return kNoVoice;
    if (topic != talk_topic::kIllHungry && topic != talk_topic::kLifeEvent && topic != talk_topic::kWork &&
        topic != talk_topic::kErrand && topic != talk_topic::kGrievance) {
        return kNoVoice;
    }
    const bool saw = (fact.house != kNobody && same_house(speaker, fact.house)) || speaker == fact.about || worked_on(speaker, fact);
    const PersonId house = agenda_ != nullptr ? agenda_->household_of(speaker) : kNobody;
    if (first->grade != 2 || !saw || house == first->house) return kNoVoice;
    return kSecondVoice;
}

namespace {
// Sources whose fact is about a person (`about`, and `other` the second one): told
// to that person, they would be her own news in the third person (QA 1 of M2, Q4).
// The rest use `about` as the reference of a house (harvest, shortage, work...).
bool is_personal_source(std::uint8_t source) {
    switch (source) {
        case talk_source::kCatarro:
        case talk_source::kInBed:
        case talk_source::kHungerDays:
        case talk_source::kExhaustion:
        case talk_source::kExhaustedAgain:
        case talk_source::kBirth:
        case talk_source::kUnion:
        case talk_source::kDeath:
        case talk_source::kContagion:
        case talk_source::kSkill:
        case talk_source::kErrandNo:
        case talk_source::kErrandSeen:
        case talk_source::kNoHelp:
        case talk_source::kWounded: return true;
        default: return false;
    }
}
}  // namespace

// The weight of the pair (speaker, fact), or 0 if she cannot bring it (§3, §5).
// What depends only on who speaks (§4): her house × mult_casa, a close kin × mult_pariente,
// and her talkativeness; once per speaker and draw.
Fixed LifeSystem::speaker_factor(const World& world, PersonId speaker) const {
    const TalkParams& p = data_.talk->params;
    Fixed w = Fixed::one();
    if (same_house(speaker, led_)) {
        w = p.mult_house;
    } else if (led_ != kNobody) {
        const std::optional<Kinship> k = kinship(world.people(), led_, speaker, 3);
        if (k && k->up_a + k->up_b <= 3) w = p.mult_kin;
    }
    return w * (Fixed::one() + Fixed::from_raw(talkativeness(world, speaker).raw() / 2));
}

Fixed LifeSystem::speaker_weight(const World& world, const TalkFact& fact, PersonId speaker, std::uint8_t tmpl,
                                 Fixed factor, std::int64_t delay) const {
    const TalkData& talk = *data_.talk;
    const TalkParams& p = talk.params;
    if (tmpl == kAny || tmpl >= talk.templates.size()) return Fixed::zero();
    const TalkTemplate& t = talk.templates[tmpl];
    const std::int64_t today = world.days_elapsed();
    const std::int64_t age = age_of(world, speaker, today);
    if (age < (t.topic == talk_topic::kGossip ? kChildAge : kTellAge)) return Fixed::zero();
    if (fact.source == talk_source::kSlaughter && age < kChildAge) return Fixed::zero();  // P1155: 14 or more
    if (speaker == fact.about && t.topic != talk_topic::kErrand && t.topic != talk_topic::kHarvest) return Fixed::zero();
    // QA 1 of M2 (Q4): nobody tells her her own news in the third person («Reburra ha
    // parido» to Reburra): a fact about her (or with her as the second person) only
    // comes as «contigo»; and her own house's illness, hunger or gossip is not told to
    // her by another house as news of «los de <her house>».
    if (!fact.with_you) {
        if (is_personal_source(fact.source) && (fact.about == led_ || fact.other == led_)) return Fixed::zero();
        // P1225 b: the death of a child is never told to its mother, father or siblings (the night says it).
        if (fact.source == talk_source::kDeath && child_death_kin(world, fact.about, led_) != 0) return Fixed::zero();
        if ((t.topic == talk_topic::kIllHungry || t.topic == talk_topic::kGossip) && fact.house != kNobody &&
            same_house(fact.house, led_) && !same_house(speaker, led_)) {
            return Fixed::zero();
        }
        // QA 2 of M2 (Q2-5 a): nor any fact of someone of her house, whatever the topic. M2b
        // (P1153): a dispute of her house is told by who is not of it (and it cuts).
        if (!same_house(speaker, led_) && !is_dispute_source(fact.source) && ((fact.house != kNobody && same_house(fact.house, led_)) ||
                                           (is_personal_source(fact.source) && same_house(fact.about, led_)))) {
            return Fixed::zero();
        }
    }
    // P1255: a rumour of others is told from its day + its delay, for its whole validity; hers (or
    // 10h by who went out) from its day, for its validity.
    std::int64_t from = fact.day;
    if (delay > 0) {
        if (rumor_exempt(fact, speaker)) {
            if (today > fact.until) return Fixed::zero();
        } else {
            from = fact.day + delay;
            if (today < from) return Fixed::zero();
        }
    }
    const TalkTopicData& topic = talk.topics[t.topic];
    Fixed w = fact.with_you ? topic.with_you_weight : topic.weight;
    const std::int64_t span = fact.with_you ? topic.with_you_validity_days : topic.validity_days;
    const std::int64_t age_days = today - from;
    if (age_days > 1) w = Fixed::from_raw(age_days * 2 <= span ? w.raw() / 2 : w.raw() / 4);
    const bool in_house = fact.house != kNobody && same_house(speaker, fact.house);
    const bool mine = same_house(speaker, led_);
    switch (fact.source) {
        case talk_source::kChore: w = w * p.mult_chore; break;
        case talk_source::kSkill:
            if (gossip_said(today, fact.about, fact.value)) return Fixed::zero();  // P953
            break;
        case talk_source::kErrandSeen:
            if (speaker == fact.about) w = w * p.mult_affected;
            break;
        case talk_source::kWood:
            if (!in_house || mine) return Fixed::zero();  // a request of another house (hers would come as "ayuda")
            break;
        case talk_source::kAskWork:
        case talk_source::kMindChild:
            if (!in_house) return Fixed::zero();  // who needs the hands asks
            break;
        case talk_source::kNoMaterial:
            if (t.topic == talk_topic::kRequest && !in_house) return Fixed::zero();
            break;
        // ---- M2b (§13.4, P1153, P1157-P1159, P852).
        case talk_source::kWhatHappened:
            if (fact.about == led_ && fact.about != kNobody) return Fixed::zero();  // P1153: the night tells her
            if (in_house) {
                w = w * p.mult_affected;
            } else if (!conflict_value::grievance_complained(fact.value) || t.id == "turnos_zona" || !house_kin(world, fact.house, speaker)) {
                return Fixed::zero();  // without a complaint, or 7a: only the offended house; with one, also its kin
            }
            break;
        case talk_source::kDisputeOpen:
        case talk_source::kDisputeClosed:
        case talk_source::kSetAside:
        case talk_source::kLeaves:
        case talk_source::kLeaveTalk: {
            // 10e, 10f, 10i: never who is of the house set aside, that goes or talks of going.
            const bool second = fact.source == talk_source::kSetAside || fact.source == talk_source::kLeaves ||
                                fact.source == talk_source::kLeaveTalk;
            if (second && same_house(speaker, fact.other)) return Fixed::zero();
            // QA of M2b (M1): her house's dispute is not told back to her as news by her own house (the
            // night told it, P1151; her house talks of it in 7h-7l). P1242: nor 10a by the other party.
            const bool hers = led_ != kNobody && (same_house(fact.house, led_) || same_house(fact.other, led_));
            if (hers && same_house(speaker, led_)) return Fixed::zero();
            if (hers && fact.source == talk_source::kDisputeOpen && (in_house || same_house(speaker, fact.other))) return Fixed::zero();
            if (in_house || same_house(speaker, fact.other)) {
                w = w * p.mult_affected;  // of one of the two houses: × 2
            } else if (house_kin(world, fact.house, speaker) || house_kin(world, fact.other, speaker)) {
                w = w * p.mult_kin;       // kin of one: × 1,5
            }
            break;
        }
        case talk_source::kHerdHeir:  // P852: a third house
            if (in_house || (fact.other != kNobody && same_house(speaker, fact.other))) return Fixed::zero();
            break;
        case talk_source::kNeighbourTheft:  // P1159: who went out of the castro today brings it
            if (went_out_today(speaker)) w = w * p.mult_out_castro;
            break;
        case talk_source::kNeglected:
            // P955: «ayer» only if it was yesterday, «el otro día» up to 6 days; later, not said.
            if (age_days > kNeglectedTellDays) return Fixed::zero();
            [[fallthrough]];
        case talk_source::kBrokenPromise:
        case talk_source::kNoToRequest:
            // With you: someone of the house that waited (for a neglected task, her own).
            if (!in_house) return Fixed::zero();
            break;
        default:
            if (in_house && (t.topic == talk_topic::kIllHungry || t.topic == talk_topic::kLifeEvent ||
                             t.topic == talk_topic::kWork || t.topic == talk_topic::kGrievance)) {
                w = w * p.mult_affected;
            }
            break;
    }
    // The house of the work tells it (§5.4), and what was seen on an errand; P924: also a close
    // kin of that house (generations summed <= 3), as «se dice»; P957: and who worked on that
    // work on the day of a task done or of the pile short, as «lo vio».
    if ((t.topic == talk_topic::kWork || fact.source == talk_source::kErrandSeen) && !in_house && fact.house != kNobody &&
        !(t.topic == talk_topic::kWork && worked_on(speaker, fact))) {
        const std::optional<Kinship> k = kinship(world.people(), fact.house, speaker, 3);
        if (!k || k->up_a + k->up_b > 3) return Fixed::zero();
    }
    if (t.topic == talk_topic::kGossip) {
        if (in_house || speaker == fact.other) return Fixed::zero();  // never of their own house
        const Fixed h = talkativeness(world, speaker);
        w = w * (Fixed::one() + h);
        const std::optional<std::int32_t> tr = assembly_ != nullptr ? assembly_->trust_of(speaker) : std::nullopt;
        if (tr.value_or(kTrustUnknown) + talk_trust(speaker) >= kTrustHigh) w = w * p.mult_trust;
    }
    if (t.topic == talk_topic::kGrievance && !fact.with_you && assembly_ != nullptr) {
        w = w * (Fixed::one() + assembly_->boldness_of(world, speaker));
    }
    if (t.topic == talk_topic::kGrievance) {
        const std::optional<std::int32_t> tr = assembly_ != nullptr ? assembly_->trust_of(speaker) : std::nullopt;
        if (tr.value_or(kTrustUnknown) + talk_trust(speaker) < kTrustLow) w = w * p.mult_trust;
    }
    if (t.topic == talk_topic::kHarvest && age >= kElderAge) w = w * p.mult_elder;
    w = w * factor;
    // Novelty: she knows it already (× mult_ya_sabido); talked about within dias_sin_repetir (× 0).
    const std::uint8_t voice = second_voice(fact, speaker, t.topic);
    if (voice == kNoVoice) return Fixed::zero();
    if (voice == kSecondVoice || std::any_of(known_.begin(), known_.end(), [&](const Known& k) { return k.key == fact.key; })) {
        w = w * p.mult_known;
    }
    return std::max(w, Fixed::zero());
}

bool LifeSystem::talk_holds(const World& world, std::uint8_t c, const TalkLine& line) const {
    if (c == kNoCondition) return true;
    if (!data_.talk || c >= kTalkConditionCount) return false;
    const TalkParams& p = data_.talk->params;
    const std::int64_t today = world.days_elapsed();
    const std::string_view name = kTalkConditions[c];
    const TalkFact& f = line.fact;
    const PersonId who = line.who;
    const Date date = date_from_days(world.config().start_year, today);
    const std::int32_t month = month_of(date.day_of_year);
    const Season season = season_of(date.day_of_year);
    const auto plan_has = [&](std::uint8_t activity) {
        if (agenda_ == nullptr || activity == agenda_code::kNone) return false;
        for (std::size_t s = 0; s < agenda_code::kSlots; ++s) {
            const SlotPlan* sp = agenda_->plan(who, s);
            if (sp != nullptr && sp->activity == activity) return true;
        }
        return false;
    };
    const auto house_food = [&](PersonId member) -> std::optional<HouseFood> {
        if (food_ == nullptr || member == kNobody) return std::nullopt;
        for (const HouseFood& h : food_->houses(world, castro_)) {
            if (std::find(h.members.begin(), h.members.end(), member) != h.members.end()) return h;
        }
        return std::nullopt;
    };
    const std::span<const Person> all = world.people().all();
    const auto person = [&](PersonId id) -> const Person* { return id != kNobody && id <= all.size() ? &all[id - 1] : nullptr; };
    if (name == "callada") return talkativeness(world, who) <= -p.talkative_threshold;
    if (name == "habladora") return talkativeness(world, who) >= p.talkative_threshold;
    if (name == "audaz") return assembly_ != nullptr && assembly_->boldness_of(world, who) >= p.boldness_threshold;
    if (name == "timida") return assembly_ != nullptr && assembly_->boldness_of(world, who) <= -p.boldness_threshold;
    if (name == "en_siega") return month >= 6 && month <= 8 && plan_has(act_reap_);
    if (name == "en_siembra") return ((month >= 2 && month <= 5) || (month >= 9 && month <= 10)) && plan_has(act_sow_);
    if (name == "tras_siembra" && food_ != nullptr) {
        const FoodParams& fp = food_->data().params;
        for (const std::int32_t sow : {fp.day_sow_beans, fp.day_sow_millets, fp.day_sow_winter}) {
            const std::int32_t after = ((date.day_of_year - sow) % 365 + 365) % 365;
            if (after <= p.days_after_sowing) return true;
        }
        return false;
    }
    if (name == "en_primavera") return season == Season::Spring;
    if (name == "en_otono") return season == Season::Autumn;
    if (name == "otono_invierno") return season == Season::Autumn || season == Season::Winter;
    if (name == "helada_tardia") return food_ != nullptr && food_->weather().has(food_code::kLateFrost);
    if (name == "mijo_sembrado" || name == "panizo_sembrado") {
        const std::optional<HouseFood> h = house_food(who);
        return h && h->area_m2[name == "mijo_sembrado" ? food_code::kMillet : food_code::kFoxtail] > 0;
    }
    if (name == "cultivo_escanda") return f.source == talk_source::kHarvest && (f.value & 0xFF) == static_cast<std::int64_t>(food_code::kSpelt);
    if (name == "cosecha_buena" || name == "cosecha_mala") {
        if (f.source != talk_source::kHarvest) return false;
        const std::int64_t permille = f.value >> 8;
        return name == "cosecha_buena" ? permille >= (p.harvest_good * Fixed::from_int(1000)).floor_int() : permille <= (p.harvest_bad * Fixed::from_int(1000)).floor_int();
    }
    if (name == "bellota_buena" || name == "bellota_mala") {
        if (f.source != talk_source::kAcornYear) return false;
        const Fixed factor = Fixed::from_int(static_cast<std::int32_t>(std::clamp<std::int64_t>(f.value, 0, 100000))) / Fixed::from_int(100);
        return name == "bellota_buena" ? factor >= p.acorn_good : factor <= p.acorn_bad;
    }
    if (name == "comida_va_bien" || name == "comida_va_justa" || name == "comida_no_llega") {
        // P1163 (P1241): the light the larder shows, when there is one (one definition, §13.1).
        if (const std::uint8_t light = food_light(who); light <= larder_code::kGreen) {
            return name == "comida_no_llega" ? light == larder_code::kRed : name == "comida_va_justa" ? light == larder_code::kAmber
                                                                                                    : light == larder_code::kGreen;
        }
        const std::optional<HouseFood> h = house_food(who);
        if (!h || food_ == nullptr) return false;
        // S: weeks until the next reaping; M: max(S × (1 + margen), S + margen_escasez_semanas) (§13.1).
        const std::int32_t to_reap = ((food_->data().params.day_harvest_winter - date.day_of_year) % 365 + 365) % 365;
        const std::int64_t s_x10 = to_reap * 10 / 7;
        const std::int64_t m_x10 = std::max<std::int64_t>((Fixed::from_int(static_cast<std::int32_t>(s_x10)) * (Fixed::one() + p.food_margin)).round_int(),
                                                          s_x10 + 10 * food_->data().params.shortage_margin_weeks);
        const std::int64_t weeks = h->weeks_x10();
        if (name == "comida_no_llega") return weeks < s_x10;
        if (name == "comida_va_justa") return weeks >= s_x10 && weeks < m_x10;
        return weeks >= m_x10;
    }
    if (name == "mal_de_pecho" || name == "catarro_sin_mal_de_pecho" || name == "alguien_cuida") {
        const NeedsSystem::PersonNeeds* n = needs_ != nullptr ? needs_->person(f.about) : nullptr;
        if (n == nullptr) return false;
        if (name == "mal_de_pecho") return n->health == needs_code::kChest;
        if (name == "alguien_cuida") return n->cared != 0;
        return needs_->bedridden(f.about) && n->health != needs_code::kChest;
    }
    if (name == "casa_no_llega") {
        const std::optional<HouseFood> h = house_food(f.house != kNobody ? f.house : who);
        return h && food_ != nullptr && !food_->reaches_harvest(world, castro_, *h);
    }
    if (name == "se_saltan_comidas" || name == "casa_con_bellota" || name == "casa_sin_escasez") {
        const std::optional<HouseFood> h = house_food(f.house != kNobody ? f.house : who);
        if (!h) return false;
        if (name == "casa_sin_escasez") return !h->shortage;
        if (name == "casa_con_bellota") return h->acorns >= h->need_day * 7 * p.acorn_house_weeks && h->need_day > 0;
        return std::any_of(h->members.begin(), h->members.end(),
                           [&](PersonId m) { return food_->ate_pct(m) < h->ration_pct; });
    }
    if (name == "hay_menores_en_casa") {
        if (agenda_ == nullptr) return false;
        const PersonId house = agenda_->household_of(who);
        const std::optional<HouseFood> h = house_food(who);
        if (!h || house == kNobody) return false;
        return std::any_of(h->members.begin(), h->members.end(), [&](PersonId m) {
            return age_of(world, m, today) < agenda_->data().params.work_age;
        });
    }
    if (name == "tras_simiente_comida") {
        for (const Event& e : world.events().between(today - p.seed_days, today)) {
            if (e.kind == event_kind::kSeedEaten && same_house(static_cast<PersonId>(e.subject), who)) return true;
        }
        return false;
    }
    if (name == "tu_casa_encabezas") {
        if (assembly_ == nullptr || food_ == nullptr) return false;
        const std::optional<HouseFood> h = house_food(led_);
        return h && assembly_->head_of(world, h->members, today) == led_;
    }
    if (name == "criatura_vive") return f.source == talk_source::kBirth && alive(world, f.about);
    if (name == "nace_vivo") return f.source == talk_source::kBirth && alive(world, f.other);
    if (name == "union_con_otro_castro") return f.source == talk_source::kUnion && (f.value & 1) == 1;
    if (name == "hablas_con_la_pareja") return f.source == talk_source::kUnion && (who == f.about || who == f.other);
    if (name == "tiene_pariente_en_castro") {
        const Person* d = person(f.about);
        if (d == nullptr) return false;
        return (d->mother != kNobody && alive(world, d->mother) && lives_in(world, d->mother, castro_)) ||
               (d->father != kNobody && alive(world, d->father) && lives_in(world, d->father, castro_));
    }
    if (name == "mayor_60") return age_of(world, f.about, today) >= 60;
    if (name == "menor_de_un_ano") return age_of(world, f.about, today) < 1;
    if (name.starts_with("causa_")) {
        if (f.source != talk_source::kDeath) return false;
        const std::int64_t cause = f.value;
        const std::int64_t a = age_of(world, f.about, today);
        if (name == "causa_fondo_mayor") return cause == death_cause::kBackground && a >= 55;
        if (name == "causa_fondo_menor") return cause == death_cause::kBackground && a < 55;
        if (name == "causa_hambre") return cause == death_cause::kHunger;
        if (name == "causa_mal_de_pecho") return cause == death_cause::kRespiratory;
        if (name == "causa_violencia") return cause == death_cause::kViolence;
        if (cause != death_cause::kChildbirth) return false;
        // The baby of that birth: the last child of hers, born the day she died.
        const Person* mother = person(f.about);
        if (mother == nullptr || !mother->is_dead()) return false;
        bool lives = false;
        for (const Event& e : world.events().between(mother->death_day, mother->death_day)) {
            if (e.kind == event_kind::kBirth && static_cast<PersonId>(e.object) == f.about) lives = alive(world, static_cast<PersonId>(e.subject));
        }
        return name == "causa_parto_criatura_vive" ? lives : !lives;
    }
    if (name == "casa_habitable") return f.source == talk_source::kHousing && f.value == 4;
    if (name == "casa_acabada") return f.source == talk_source::kHousing && f.value == 5;
    if (name == "obra_casi_acabada" || name == "obra_a_medias" || name == "obra_empezada") {
        if (construction_ == nullptr) return false;
        // The open dwelling of that house (the last one opened).
        const ConstructionSystem::Work* work = nullptr;
        for (const ConstructionSystem::Work& w : construction_->works()) {
            if (w.owner != kNobody && same_house(w.owner, f.house) && w.closed_day < 0 && w.target == kNoWork) work = &w;
        }
        if (work == nullptr) return false;
        const std::int32_t pm = construction_->progress(*work);
        if (name == "obra_casi_acabada") return pm >= p.work_almost;
        if (name == "obra_a_medias") return pm >= p.work_half && pm < p.work_almost;
        return pm < p.work_half;
    }
    if (name.starts_with("zona_")) {
        if (f.source != talk_source::kZoneChanged) return false;
        const auto kind = static_cast<std::uint8_t>(f.value >> 32);
        if (name == "zona_lena") return kind == zone_code::kWood;
        if (name == "zona_pasto") return kind == zone_code::kPasture;
        if (name == "zona_caza") return kind == zone_code::kHunt;
        if (name == "zona_pesca") return kind == zone_code::kFish;
        if (name == "zona_recoleccion") return kind == zone_code::kGather;
        if (name == "zona_piedra_barro") return kind == zone_code::kStone;
        return false;
    }
    if (name == "no_palabra") return f.source == talk_source::kSkill && f.value != static_cast<std::int64_t>(skill_code::kSpeech);
    if (name == "contagiado_adulto") return f.source == talk_source::kContagion && age_of(world, f.other, today) >= kChildAge;
    if (name == "lo_vio") return line.grade == 1;
    if (name == "echo_una_mano") return line.helped;  // P957
    // Iria (§12.11): «hemos» only from the house of the fact; the others, in the third person.
    if (name == "de_la_casa") return same_house(who, f.house);
    if (name == "de_tu_casa") return same_house(who, led_);  // Q2-3: who speaks is of her house
    if (name == "ajena") return f.house != kNobody && !same_house(who, f.house);
    if (name == "ajena_de_oidas") return f.house != kNobody && !same_house(who, f.house) && line.grade == 2;
    if (name == "se_dice") return line.grade == 2;
    if (name == "luna_nueva") return moon_day(today) <= 2;
    if (name == "luna_llena") return moon_day(today) >= 14 && moon_day(today) <= 16;
    // ---- M2b (§13.4, Iria 19-12-2026).
    if (name == "con_queja" || name == "sin_queja" || name == "pariente_ofendida" || name == "pastor_nino") {
        if (f.source != talk_source::kWhatHappened) return false;
        const bool complained = conflict_value::grievance_complained(f.value);
        if (name == "con_queja") return complained && same_house(who, f.house);
        if (name == "sin_queja") return !complained;
        if (name == "pariente_ofendida") return complained && !same_house(who, f.house);
        return conflicts_ != nullptr && conflict_value::grievance_cause(f.value) == conflict_code::kCauseStrayCattle &&
               f.about != kNobody && age_of(world, f.about, f.day) < conflicts_->data().params.herder_child_age;
    }
    if (name == "con_dote") return f.source == talk_source::kUnion && (f.value & kUnionDowry) != 0;
    if (name == "con_pago" || name == "deslinde" || name == "arreglo_herencia" || name == "se_apaga" || name == "juramento" ||
        name == "ruptura") {
        if (f.source != talk_source::kDisputeClosed) return false;
        const std::uint8_t out = conflict_value::outcome_of(f.value);
        const std::uint8_t cause = dispute_cause(f.value);
        if (name == "con_pago") return out == conflict_code::kCompensation && cause != conflict_code::kCauseBorders;
        if (name == "deslinde") return out == conflict_code::kCompensation && cause == conflict_code::kCauseBorders;
        if (name == "se_apaga") return out == conflict_code::kFadeAway;
        if (name == "juramento") return out == conflict_code::kOath;
        if (name == "ruptura") return out == conflict_code::kBreak;
        if ((out != conflict_code::kAgreement && out != conflict_code::kCompensation) || cause != conflict_code::kCauseInheritance) return false;
        const std::uint32_t id = conflict_value::id_of(f.value);
        for (const Event& e : world.events().between(f.day, f.day)) {
            if (e.kind == event_kind::kCompensationPaid && ((static_cast<std::uint64_t>(e.value) >> 32) & 0xFF) == conflict_value::kInside &&
                ((static_cast<std::uint64_t>(e.value) >> 48) & 0xFFFF) == (id & 0xFFFF)) {
                return true;
            }
        }
        return false;
    }
    if (name == "herencia_pariente") return f.source == talk_source::kHerdHeir && herd_value::how(f.value) == herd_value::kToKin;
    if (name == "herencia_castro") return f.source == talk_source::kHerdHeir && herd_value::how(f.value) == herd_value::kToCastro;
    if (name == "apartada_con_ninos") {
        if (f.source != talk_source::kSetAside || agenda_ == nullptr) return false;
        const std::vector<PersonId> members = house_members(world, f.other);
        return std::any_of(members.begin(), members.end(),
                           [&](PersonId m) { return age_of(world, m, today) < agenda_->data().params.work_age; });
    }
    if (name == "lado_propio" || name == "sin_lado") {
        if (!is_dispute_source(f.source)) return false;
        const bool own = same_house(who, f.house) || same_house(who, f.other);
        if (name == "lado_propio") return own;
        return !own && side_of(world, who, f) == kNobody;
    }
    if (name == "con_fuera") {
        return (f.source == talk_source::kDisputeOpen || f.source == talk_source::kDisputeClosed) && dispute_scale(f.value) == conflict_scale::kB;
    }
    if (name == "castro_viejo") return conflicts_ != nullptr && conflicts_->old_castro() != kNoSettlement;
    if (name == "herido_pariente") {
        if (f.source != talk_source::kWounded || led_ == kNobody) return false;
        const std::optional<Kinship> k = kinship(world.people(), led_, f.about, kKinSide);
        return k && k->up_a + k->up_b <= kKinSide;
    }
    // Without data yet (§13: propone_tu_persona, tras_un_no, pariente_con_menos_nivel): false.
    return false;
}

// The members of the provisional household of `ref` today (empty if none).
std::vector<PersonId> LifeSystem::house_members(const World& world, PersonId ref) const {
    if (food_ == nullptr || ref == kNobody) return {};
    for (const HouseFood& h : food_->houses(world, castro_)) {
        if (std::find(h.members.begin(), h.members.end(), ref) != h.members.end()) return h.members;
    }
    return {};
}

// P1159, §13.4: `speaker` is kin (kinship <= 4) of some member of the house of `ref`, without living in it.
bool LifeSystem::house_kin(const World& world, PersonId ref, PersonId speaker) const {
    if (ref == kNobody || speaker == kNobody || same_house(speaker, ref)) return false;
    for (const PersonId m : house_members(world, ref)) {
        const std::optional<Kinship> k = kinship(world.people(), m, speaker, kKinSide);
        if (k && k->up_a + k->up_b <= kKinSide) return true;
    }
    return false;
}

// P851: the side of the house of `speaker` in a dispute.
PersonId LifeSystem::side_of(const World& world, PersonId speaker, const TalkFact& fact) const {
    if (!is_dispute_source(fact.source)) return kNobody;
    if (same_house(speaker, fact.house)) return fact.house;
    if (same_house(speaker, fact.other)) return fact.other;
    const std::int64_t today = world.days_elapsed();
    const std::int32_t adult = agenda_ != nullptr ? agenda_->data().params.work_age : 14;
    std::vector<PersonId> mine;
    for (const PersonId m : house_members(world, speaker)) {
        if (age_of(world, m, today) >= adult) mine.push_back(m);
    }
    const auto nearest = [&](PersonId ref) {
        std::int32_t best = kKinSide + 1;
        if (ref == kNobody) return best;
        for (const PersonId theirs : house_members(world, ref)) {
            for (const PersonId m : mine) {
                const std::optional<Kinship> k = kinship(world.people(), m, theirs, kKinSide);
                if (k) best = std::min(best, k->up_a + k->up_b);
            }
        }
        return best;
    };
    const std::int32_t a = nearest(fact.house);
    const std::int32_t b = nearest(fact.other);
    if (a == b || std::min(a, b) > kKinSide) return kNobody;
    return a < b ? fact.house : fact.other;
}

// P1261 (§12.23, QA of M2b B1): who told her a complaint (topic 7, not «contigo») within
// dias_misma_frase days, by (speaker, 24 bits of the fact's key) from the log (no state).
std::vector<std::pair<PersonId, std::uint32_t>> LifeSystem::complaints_told(const World& world) const {
    std::vector<std::pair<PersonId, std::uint32_t>> told;
    const std::int64_t today = world.days_elapsed();
    for (const Event& e : world.events().between(today - data_.talk->params.same_phrase_days + 1, today)) {
        if (e.kind == event_kind::kTalk && talk_topic_of(e.value) == talk_topic::kGrievance) {
            told.emplace_back(static_cast<PersonId>(e.subject), talk_fact_of(e.value));
        }
    }
    return told;
}

std::uint64_t LifeSystem::dispute_key(std::uint8_t source, std::uint32_t conflict) noexcept { return key_of(source, conflict, 0, 0); }

// P1242-P1243 (§12.21): the case of a chat of topic 10, the first that holds.
std::uint8_t LifeSystem::dispute_case(const World& world, const TalkLine& line) const {
    if (line.topic != talk_topic::kDispute || !is_dispute_source(line.fact.source) || !data_.talk || line.tmpl >= data_.talk->templates.size()) {
        return dispute_case::kNone;
    }
    const TalkFact& f = line.fact;
    const std::string& id = data_.talk->templates[line.tmpl].id;
    if (id == "pleito_arreglado" || id == "pleito_sin_arreglo") return dispute_case::kClosed;
    if (f.source == talk_source::kDisputeOpen && talk_holds(world, talk_condition_code("con_fuera"), line)) return dispute_case::kOutside;
    if (same_house(line.who, f.house) || same_house(line.who, f.other)) return dispute_case::kParty;
    if (led_ != kNobody && (same_house(f.house, led_) || same_house(f.other, led_))) return dispute_case::kYourHouse;
    return dispute_case::kThird;
}

bool LifeSystem::went_out_today(PersonId speaker) const {
    if (agenda_ == nullptr || place_out_ == agenda_code::kHome) return false;
    for (std::size_t s = 0; s < agenda_code::kSlots; ++s) {
        const SlotPlan* sp = agenda_->plan(speaker, s);
        if (sp != nullptr && sp->place == place_out_) return true;
    }
    return false;
}

std::int64_t LifeSystem::rumor_delay(const World& world, const TalkFact& fact) const {
    if (!data_.talk || fact.with_you) return 0;
    const bool rumor = is_dispute_source(fact.source) || fact.source == talk_source::kNeighbourTheft ||
                       (fact.source == talk_source::kWhatHappened && fact.tmpl != tmpl_code("turnos_zona"));
    if (!rumor) return 0;
    const TalkParams& p = data_.talk->params;
    if (p.rumor_days_max <= 0) return 0;
    Rng rng = world.stream(talk_stream_key(kRumorPurpose, fact.key, 0));
    return rng.uniform_int(p.rumor_days_min, p.rumor_days_max);
}

bool LifeSystem::rumor_exempt(const TalkFact& fact, PersonId speaker) const {
    if (led_ != kNobody && (same_house(fact.house, led_) || same_house(fact.other, led_))) return true;
    return fact.source == talk_source::kNeighbourTheft && went_out_today(speaker);
}

std::int64_t LifeSystem::rumor_wait(const World& world, const TalkFact& fact, PersonId speaker) const {
    return rumor_exempt(fact, speaker) ? 0 : rumor_delay(world, fact);
}

std::uint8_t LifeSystem::food_light(PersonId who) const {
    if (larder_ == nullptr || agenda_ == nullptr || who == kNobody || !larder_->enabled_for(castro_)) return larder_code::kNoColour;
    for (const LarderHouse& h : larder_->houses(castro_)) {
        if (std::find(h.members.begin(), h.members.end(), who) == h.members.end()) continue;
        // P1535 (calidad-0082 §17.3): «no llega» only by the rule of the larder (reaches_harvest);
        // «justa» for escasez and justo por ahora that reach; «bien» above.
        const std::uint8_t st = h.state[larder_code::kFood];
        if (st == larder_code::kNoState) return larder_code::kNoColour;
        if (!h.reaches_harvest()) return larder_code::kRed;
        return st <= larder_code::kTight ? larder_code::kAmber : larder_code::kGreen;
    }
    return larder_code::kNoColour;
}

// The text of a chat: those whose condition holds; a character one weighs
// peso_texto_caracter; never the same phrase of the same person within dias_misma_frase
// days (CT9); P925: «primera_vez» only if she did not know it, and in a second voice
// neither those nor «se dice». False if none is left.
bool LifeSystem::pick_text(const World& world, TalkLine& line, Rng& rng) const {
    const TalkData& talk = *data_.talk;
    const TalkParams& p = talk.params;
    const std::int64_t today = world.days_elapsed();
    const bool knew = std::any_of(known_.begin(), known_.end(), [&](const Known& k) { return k.key == line.fact.key; });
    const TalkTemplate& t = talk.templates[line.tmpl];
    const std::uint8_t helped = talk_condition_code("echo_una_mano");
    const std::uint8_t heard = talk_condition_code("ajena_de_oidas");
    // M2b: to the face (P1153, P1179) not the texts marked no_a_tu_casa; with the neighbours (con_fuera)
    // only theirs, and theirs only then; 7a without a zone (P1157: {a_zona} is not known yet).
    const TalkFact& fact = line.fact;
    const bool face = fact.source == talk_source::kWhatHappened && same_house(fact.other, led_);
    const bool outside = talk_holds(world, talk_condition_code("con_fuera"), line);
    const std::uint8_t fuera = talk_condition_code("con_fuera");
    std::vector<std::size_t> used;  // texts of this template this speaker said lately (one pass)
    // P1244 (CT9b): and the texts of this template anybody said of this same fact lately.
    const std::int64_t back = std::max<std::int64_t>(p.same_phrase_days, p.same_phrase_fact_days);
    const std::uint32_t fact_bits = static_cast<std::uint32_t>(line.fact.key & 0xFFFFFFU);
    for (const Event& e : world.events().between(today - back + 1, today)) {
        if (e.kind != event_kind::kTalk || talk_template_of(e.value) != line.tmpl) continue;
        const bool mine = static_cast<PersonId>(e.subject) == line.who && e.day > today - p.same_phrase_days;
        const bool same_fact = talk_fact_of(e.value) == fact_bits && e.day > today - p.same_phrase_fact_days;
        if (mine || same_fact) used.push_back(talk_text_of(e.value));
    }
    // P1245 (CB2c): a complaint of her house (7h-7l) is never told as news: the night told it.
    const bool her_complaint = fact.source == talk_source::kWhatHappened && led_ != kNobody &&
                               (same_house(fact.house, led_) || same_house(fact.other, led_));
    // QA of M2b (B6): the end of a dispute she never heard of is not told without naming anybody.
    const bool knew_dispute = fact.source == talk_source::kDisputeClosed &&
                              std::any_of(known_.begin(), known_.end(), [&](const Known& k) {
                                  return k.key == dispute_key(talk_source::kDisputeOpen, conflict_value::id_of(fact.value)) || k.key == fact.key;
                              });
    // P1225, Q4-8 (Iria's TP1): who the fact is about, or who is of its house, never speaks of
    // herself or of her house in the third person: not the texts that name them.
    const bool of_house = fact.house != kNobody && (line.who == fact.house || same_house(line.who, fact.house));
    const bool is_about = line.who == fact.about && is_personal_source(fact.source);
    const bool is_other = line.who == fact.other && is_personal_source(fact.source);
    const auto names_self = [&](const std::string& text) {
        const auto has = [&](std::string_view gap) { return text.find(gap) != std::string::npos; };
        return (of_house && (has("{casa}") || has("{los_de}"))) || (is_about && has("{persona}")) ||
               (is_other && (has("{pareja}") || has("{madre}") || has("{otra_persona}")));
    };
    std::vector<std::pair<std::uint8_t, Fixed>> texts;
    Fixed sum;
    for (std::size_t i = 0; i < t.texts.size(); ++i) {
        const std::uint8_t c = t.texts[i].condition;
        if (names_self(t.texts[i].text)) continue;
        if (c != kNoCondition && c != t.own_condition && !talk_holds(world, c, line)) continue;
        if (line.helped && c != helped) continue;  // P957: who lent a hand says only what she saw («les», not «hemos»)
        if (face && t.texts[i].not_to_face) continue;
        if (outside != (c == fuera)) continue;
        if (fact.source == talk_source::kWhatHappened && t.texts[i].text.find("{a_zona}") != std::string::npos) continue;
        if (t.texts[i].today_only && line.fact.day < today) continue;  // Iria (§12.11): «Hoy … hemos» without its pair
        if (line.evening && c == heard) continue;  // the evening already says it was heard («Se dice… Dicen que…»)
        if (line.evening && t.texts[i].no_answer) continue;  // P1290: the evening asks for an answer
        // P1355 (Q2-12): after the evening's «de oídas» (the text says it when the grade is «se dice»),
        // never a text that already says it was heard nor one that names nobody; the detail of a
        // witness, only from who saw it.
        if (line.evening && line.grade == 2 && (t.texts[i].hearsay || t.texts[i].no_subject)) continue;
        if (t.texts[i].witness && line.grade != 1) continue;
        if (std::find(used.begin(), used.end(), i) != used.end()) continue;
        if (t.texts[i].first_time && (knew || line.second || her_complaint)) continue;
        if (fact.source == talk_source::kDisputeClosed && !knew_dispute && t.texts[i].text.find('{') == std::string::npos) continue;
        // QA of M2b (B3): the evening says it was heard («Se dice…»): not before a question that asks it.
        if (line.evening && t.texts[i].first_time && t.texts[i].text.find("¿") != std::string::npos) continue;
        if (line.second && c == talk_condition_code("se_dice")) continue;
        const Fixed w = c != kNoCondition && c <= talk_cond::kCharacterLast ? p.character_text_weight : Fixed::one();
        texts.emplace_back(static_cast<std::uint8_t>(i), w);
        sum += w;
    }
    if (texts.empty()) return false;
    Fixed y = rng.uniform_fixed() * sum;
    line.text = texts.back().first;
    for (const auto& [i, w] : texts) {
        if (y < w) {
            line.text = i;
            break;
        }
        y -= w;
    }
    return true;
}

void LifeSystem::draw_talk(World& world, std::size_t slot, std::span<const PersonId> who, Rng& rng, bool& chosen_topic,
                           PersonId& chosen) {
    chosen_topic = false;
    chosen = kNobody;
    const TalkData& talk = *data_.talk;
    const TalkParams& p = talk.params;
    const std::int64_t today = world.days_elapsed();
    struct Pair {
        PersonId who;
        std::size_t fact;  // index in the merged list
        std::uint8_t tmpl;
        Fixed weight;
    };
    std::vector<const TalkFact*> facts;
    facts.reserve(facts_.size() + day_facts_.size());
    for (const TalkFact& f : facts_) {
        if (f.day <= today) facts.push_back(&f);
    }
    for (const TalkFact& f : day_facts_) facts.push_back(&f);
    const std::vector<std::pair<PersonId, std::uint32_t>> complained = complaints_told(world);  // P1261
    std::vector<std::int64_t> delays(facts.size());  // P1255, once per fact and draw
    for (std::size_t i = 0; i < facts.size(); ++i) delays[i] = rumor_delay(world, *facts[i]);
    std::int32_t requests = 0;
    for (const TalkLine& l : talks_) requests += l.topic == talk_topic::kRequest ? 1 : 0;
    // P969 (CT24): one reproach for a task left (7e) to the led person in kNeglectedSpacingDays
    // at most, read from the chats of the log (kTalk, about her, with that template; the
    // topic rule keeps a second one out of the same day). A reproach held back is not lost:
    // the fact waits, with no cost, and can come once the week is over if it is still told
    // (kNeglectedTellDays); P955 merges the runs into it meanwhile.
    bool neglect_held = false;
    if (led_ != kNobody && std::any_of(facts.begin(), facts.end(), [](const TalkFact* f) { return f->source == talk_source::kNeglected; })) {
        const std::uint8_t reproach = tmpl_code("tarea_dejada");
        for (const Event& e : world.events().between(today - kNeglectedSpacingDays + 1, today)) {
            if (e.kind == event_kind::kTalk && static_cast<PersonId>(e.object) == led_ && talk_template_of(e.value) == reproach) {
                neglect_held = true;
                break;
            }
        }
    }
    std::vector<Pair> pairs;
    Fixed total;
    // P1591: while her house keeps mourning, or at the door of a house in mourning, no gossip,
    // work, assembly nor disputes of others (the offers of a hand go with the work).
    const bool quiet = mourning_quiet(world, slot);
    for (const PersonId id : who) {
        const Fixed factor = speaker_factor(world, id);
        for (std::size_t i = 0; i < facts.size(); ++i) {
            if (neglect_held && facts[i]->source == talk_source::kNeglected) continue;
            // P1049: in the house she visits, not the news that brought her (she came for it).
            if (slot == agenda_code::kEvening && visit_.went && visit_.host != kNobody &&
                (facts[i]->key == visit_.key || (facts[i]->about == visit_.target && is_personal_source(facts[i]->source)))) {
                continue;
            }
            const std::uint8_t tmpl = template_for(world, *facts[i], id);
            if (tmpl == kAny) continue;
            const std::uint8_t topic = talk.templates[tmpl].topic;
            if (quiet && (topic == talk_topic::kWork || topic == talk_topic::kAssembly || topic == talk_topic::kGossip ||
                          topic == talk_topic::kDispute || topic == talk_topic::kRequest)) {  // P1642: no requests
                continue;
            }
            // Never the same topic twice a day; one new request a day at most (§3).
            if (std::any_of(talks_.begin(), talks_.end(), [&](const TalkLine& l) { return l.topic == topic; })) continue;
            if (topic == talk_topic::kRequest && requests >= p.max_requests_day) continue;
            // P1261: the same complaint from the same person, not again within dias_misma_frase days.
            if (topic == talk_topic::kGrievance && !facts[i]->with_you &&
                std::find(complained.begin(), complained.end(), std::make_pair(id, static_cast<std::uint32_t>(facts[i]->key & 0xFFFFFFU))) !=
                    complained.end()) {
                continue;
            }
            const Fixed w = speaker_weight(world, *facts[i], id, tmpl, factor, delays[i]);
            if (w <= Fixed::zero()) continue;
            pairs.push_back(Pair{id, i, tmpl, w});
            funnel(1, *facts[i]);
            total += w;
        }
    }
    if (pairs.empty() || total <= Fixed::zero()) return;
    Fixed x = rng.uniform_fixed() * total;
    std::size_t pick = pairs.size() - 1;
    for (std::size_t i = 0; i < pairs.size(); ++i) {
        if (x < pairs[i].weight) {
            pick = i;
            break;
        }
        x -= pairs[i].weight;
    }
    const Pair& chosen_pair = pairs[pick];
    TalkLine line;
    line.who = chosen_pair.who;
    line.slot = static_cast<std::uint8_t>(slot);
    line.tmpl = chosen_pair.tmpl;
    line.topic = talk.templates[line.tmpl].topic;
    line.fact = *facts[chosen_pair.fact];
    // Grade (§7.2): she saw it if she is of the house or is who it is about, or (P957) worked
    // on that work that day; otherwise "se dice".
    const bool in_house = line.fact.house != kNobody && same_house(line.who, line.fact.house);
    line.helped = !in_house && line.topic == talk_topic::kWork && worked_on(line.who, line.fact);
    line.grade = in_house || line.who == line.fact.about || line.helped ? 1 : 2;
    line.second = second_voice(line.fact, line.who, line.topic) == kSecondVoice;
    if (!pick_text(world, line, rng)) return;  // all said lately: no topic this time
    said_.push_back(Said{today, line.fact.key, agenda_ != nullptr ? agenda_->household_of(line.who) : kNobody, line.grade});
    if (line.fact.source == talk_source::kSkill) gossip_.push_back(Gossip{today, line.fact.about, line.fact.value});
    funnel(2, line.fact);
    talks_.push_back(line);
    chosen_topic = true;
    chosen = line.who;
}

// P949 (§12.9): whether the day planned so far brings something to decide, as CH12
// counts it: an approach that is not a chat (cuídame, the assembly, ¿cómo estás?, food,
// a hand), a chat with a topic, her body (ill at dawn, very tired in a slot), a storm,
// the assembly, her house (a birth or a death today, a fever or a mal de pecho
// yesterday) or the dawn line of a promise whose task changed (P966). Not counted here: the hunger and the soaking of her body (the front-end
// reads them from the day start) and the conflicts (they run after this system).
bool LifeSystem::day_has_something(const World& world, bool body_cut) const {
    if (body_cut) return true;
    for (const Approach& a : today_) {
        if (a.motive != approach_code::kChat) return true;
    }
    for (const TalkLine& l : talks_) {
        if (l.topic != talk_topic::kNone) return true;
    }
    const std::int64_t today = world.days_elapsed();
    if (needs_ != nullptr) {
        const DayWeather& w = needs_->weather_today(world);
        for (std::size_t s = 0; s < agenda_code::kSlots; ++s) {
            if (w.rain[s] == weather_code::kStorm) return true;
        }
    }
    if (assembly_ != nullptr && assembly_->is_assembly_day(world, castro_, today)) return true;
    const auto housemate = [&](std::uint64_t id) {
        return id != led_ && id != 0 && id <= world.people().all().size() && same_house(static_cast<PersonId>(id), led_);
    };
    for (const Event& e : world.events().between(today - 1, today)) {
        if (e.day == today && (e.kind == event_kind::kBirth || e.kind == event_kind::kDeath) &&
            e.subject != led_ && (housemate(e.subject) || housemate(e.object))) {
            return true;
        }
        if (e.day == today - 1 && housemate(e.subject) &&
            (e.kind == event_kind::kChestIllness || (e.kind == event_kind::kCatarro && e.value >= 4))) {
            return true;
        }
        // P966: the dawn line of a promise whose task changed (go or stay).
        if (e.day == today && e.kind == event_kind::kPromise && static_cast<PersonId>(e.subject) == led_ &&
            ((e.value >> 8) & 0xFF) == promise_state::kRewarned && promise_warned_of(e.value) != agenda_code::kNone) {
            return true;
        }
    }
    return false;
}

// P949: the evening of an empty day brings the news of others: someone of her house,
// at home and awake, tells a fact of another house she does not know yet (topics 2, 3,
// 4, 6 and 8), as «se dice». It cuts (it is the only thing of the day). No second voice,
// no weather, assembly nor requests. Without a candidate, nothing (nothing is made up).
bool LifeSystem::mourning_quiet(const World& world, std::size_t slot) const {
    if (agenda_ == nullptr || led_ == kNobody) return false;
    const std::int64_t today = world.days_elapsed();
    // P1629 (Roi): also the day of the death, from when it is known (the dawn).
    const AgendaSystem::Mourner* next = agenda_->mourning(led_, today + 1);
    return agenda_->mourning(led_, today) != nullptr || (next != nullptr && next->first == today + 1) ||
           (slot == agenda_code::kEvening && agenda_->wake_of(led_) != kNobody);
}

void LifeSystem::draw_evening(World& world, const SlotPlan& evening, std::span<const PersonId> housemates) {
    if (evening.place != agenda_code::kHome || evening.activity == agenda_code::kNone) return;
    if (mourning_quiet(world, agenda_code::kEvening)) return;  // P1591: no evening «of a day with nothing» in mourning
    const TalkData& talk = *data_.talk;
    const std::int64_t today = world.days_elapsed();
    constexpr std::size_t kSlot = agenda_code::kEvening;
    // A company line of the evening gives way to the news (it decided nothing).
    // (E2d: what a house gave back or forgave is a fact of the day, not a company line: it stays.)
    std::erase_if(today_, [&](const Approach& a) { return a.slot == kSlot && a.motive == approach_code::kChat && a.detail < chat_code::kRepaid; });
    std::erase_if(talks_, [&](const TalkLine& l) { return l.slot == kSlot; });
    std::vector<PersonId> speakers;
    for (const PersonId id : housemates) {
        const SlotPlan* theirs = agenda_->plan(id, kSlot);
        if (theirs == nullptr || theirs->place != agenda_code::kHome || age_of(world, id, today) < kTellAge) continue;
        // CH6; P958: not the charla_dias_misma_persona of CH7 (her house sleeps with her).
        if (std::any_of(today_.begin(), today_.end(), [&](const Approach& a) { return a.who == id; })) continue;
        speakers.push_back(id);
    }
    if (speakers.empty()) return;
    // The facts of other houses she has not heard (one pass, before who tells them).
    std::vector<const TalkFact*> facts;
    for (const TalkFact& f : facts_) {
        // P1154: 10h has no house of ours.
        if (f.day > today || f.with_you || (f.house == kNobody && f.source != talk_source::kNeighbourTheft &&
                                             !is_dispute_source(f.source))) {
            continue;
        }
        // P1154: the disputes, only of other houses (never 10d: the night told it).
        if (is_dispute_source(f.source) && (same_house(f.house, led_) || same_house(f.other, led_) ||
                                            (f.source == talk_source::kDisputeClosed && conflict_value::outcome_of(f.value) == conflict_code::kFight))) {
            continue;
        }
        // P973: also what her own house did in the work (4a, 4g) or saw on an errand (6) that she
        // did not see, told by who did it, as «lo vio» (who tells it is checked below). Not the
        // damage, the leaks, the posts nor the roof: whoever sleeps in the house lives them.
        // P1154: and the complaint of her house (7a, 7h-7l), «En casa dicen que lo dejemos estar».
        if (same_house(f.house, led_)) {
            const bool work = f.source == talk_source::kTaskDone || f.source == talk_source::kNoMaterial;
            if (!work && f.source != talk_source::kErrandSeen && f.source != talk_source::kWhatHappened) continue;
            if (work && worked_on(led_, f)) continue;  // she was there
        }
        if (is_personal_source(f.source) && (f.about == led_ || f.other == led_)) continue;
        if (f.source == talk_source::kSkill && gossip_said(today, f.about, f.value)) continue;
        if (std::any_of(said_.begin(), said_.end(), [&](const Said& s) { return s.key == f.key; })) continue;
        if (std::any_of(known_.begin(), known_.end(), [&](const Known& k) { return k.key == f.key; })) continue;
        facts.push_back(&f);
    }
    if (facts.empty()) return;
    const std::vector<std::pair<PersonId, std::uint32_t>> complained = complaints_told(world);  // P1261
    struct Pair {
        PersonId who;
        const TalkFact* fact;
        std::uint8_t tmpl;
        Fixed weight;
    };
    std::vector<Pair> pairs;
    Fixed total;
    for (const PersonId id : speakers) {
        const Fixed chatty = Fixed::one() + Fixed::from_raw(talkativeness(world, id).raw() / 2);
        for (const TalkFact* f : facts) {
            const std::uint8_t tmpl = template_for(world, *f, id);
            if (tmpl == kAny || tmpl >= talk.templates.size()) continue;
            const std::uint8_t topic = talk.templates[tmpl].topic;
            if (topic != talk_topic::kIllHungry && topic != talk_topic::kLifeEvent && topic != talk_topic::kWork &&
                topic != talk_topic::kErrand && topic != talk_topic::kGossip && topic != talk_topic::kDispute &&
                f->source != talk_source::kWhatHappened) {
                continue;
            }
            const bool own = same_house(f->house, led_);
            if (own && topic != talk_topic::kWork && topic != talk_topic::kErrand && f->source != talk_source::kWhatHappened) continue;
            // P1154: of other houses, a complaint is not of the evening (only her own house's).
            if (!own && f->source == talk_source::kWhatHappened) continue;
            if (is_dispute_source(f->source) && f->source != talk_source::kDisputeOpen && f->source != talk_source::kDisputeClosed &&
                same_house(id, f->other)) {
                continue;  // 10e, 10f, 10i: never who is of that house
            }
            if (f->source == talk_source::kHerdHeir && (same_house(id, f->house) || same_house(id, f->other))) continue;  // P852
            if (topic == talk_topic::kGrievance &&
                std::find(complained.begin(), complained.end(), std::make_pair(id, static_cast<std::uint32_t>(f->key & 0xFFFFFFU))) != complained.end()) {
                continue;  // P1261
            }
            // P1255: a rumour of others, after its delay and for its whole validity.
            std::int64_t from = f->day;
            if (const std::int64_t delay = rumor_delay(world, *f); delay > 0) {
                if (rumor_exempt(*f, id)) {
                    if (today > f->until) continue;
                } else {
                    from = f->day + delay;
                    if (today < from) continue;
                }
            }
            // P973: her house's errand is told by who went; its work, by who worked on it.
            if (own && topic == talk_topic::kErrand ? id != f->about : (id == f->about || id == f->other)) continue;
            if (own && topic == talk_topic::kWork && !worked_on(id, *f)) continue;
            if (topic == talk_topic::kGossip && age_of(world, id, today) < kChildAge) continue;
            Fixed w = talk.topics[topic].weight;
            const std::int64_t span = talk.topics[topic].validity_days;
            const std::int64_t age_days = today - from;
            if (age_days > 1) w = Fixed::from_raw(age_days * 2 <= span ? w.raw() / 2 : w.raw() / 4);
            w = w * chatty;
            if (w <= Fixed::zero()) continue;
            pairs.push_back(Pair{id, f, tmpl, w});
            total += w;
        }
    }
    if (pairs.empty()) return;
    Rng rng = world.stream(talk_stream_key(kEveningPurpose, led_, today));
    Fixed x = rng.uniform_fixed() * total;
    std::size_t pick = pairs.size() - 1;
    for (std::size_t i = 0; i < pairs.size(); ++i) {
        if (x < pairs[i].weight) {
            pick = i;
            break;
        }
        x -= pairs[i].weight;
    }
    TalkLine line;
    line.who = pairs[pick].who;
    line.slot = static_cast<std::uint8_t>(kSlot);
    line.tmpl = pairs[pick].tmpl;
    line.topic = talk.templates[line.tmpl].topic;
    line.fact = *pairs[pick].fact;
    // Her own house's work, or (P957) a work she worked on today: «lo vio».
    line.helped = !same_house(line.who, line.fact.house) && line.topic == talk_topic::kWork && worked_on(line.who, line.fact);
    line.grade = same_house(line.fact.house, led_) || line.helped ? 1 : 2;
    line.evening = true;
    line.cuts = true;
    if (!pick_text(world, line, rng)) return;
    said_.push_back(Said{today, line.fact.key, agenda_->household_of(line.who), line.grade});
    if (line.fact.source == talk_source::kSkill) gossip_.push_back(Gossip{today, line.fact.about, line.fact.value});
    funnel(2, line.fact);
    talks_.push_back(line);
    today_.push_back(Approach{line.who, approach_code::kChat, static_cast<std::uint8_t>(kSlot), true, chat_code::kTopic});
}

void LifeSystem::change_trust(World& world, PersonId who, std::int32_t delta, std::uint32_t cause, PersonId object) {
    if (delta == 0 || who == kNobody || food_ == nullptr) return;
    const TalkParams& p = data_.talk->params;
    const std::int64_t today = world.days_elapsed();
    std::vector<PersonId> members;
    for (const HouseFood& h : food_->houses(world, castro_)) {
        if (std::find(h.members.begin(), h.members.end(), who) != h.members.end()) members = h.members;
    }
    if (members.empty()) return;
    if (cause == event_kind::trust_cause::kTalk && delta > 0) {
        // Cap (§7.1): what chats add to a house within dias_sin_repetir days.
        std::int32_t added = 0;
        for (const Event& e : world.events().between(today - p.days_no_repeat + 1, today)) {
            if (e.kind != event_kind::kTrustChange || event_kind::trust_cause_of(e.value) != event_kind::trust_cause::kTalk) continue;
            const std::int32_t d = event_kind::trust_delta(e.value);
            if (d > 0 && std::find(members.begin(), members.end(), static_cast<PersonId>(e.subject)) != members.end()) added += d;
        }
        delta = std::min(delta, p.trust_cap - added);
        if (delta <= 0) return;
    }
    const PersonId head = assembly_ != nullptr ? assembly_->head_of(world, members, today) : members.front();
    if (trust_.size() < world.people().all().size()) trust_.resize(world.people().all().size(), 0);
    for (const PersonId m : members) trust_[m - 1] += delta;
    world.record_event(event_kind::kTrustChange, head != kNobody ? head : who, object, event_kind::trust_value(delta, cause));
}

// P1354: the answer (1-3) of a chat of topic 1 that offers a hand in the harvest: «os_ayudo» of its group.
std::uint8_t LifeSystem::harvest_help_answer(const TalkLine& line) const {
    if (!data_.talk) return 0;
    const std::array<TalkAnswer, 3>& answers = data_.talk->answers_of(line.topic, line.tmpl, line.fact.with_you);
    for (std::size_t i = 0; i < answers.size(); ++i) {
        if (answers[i].id == "os_ayudo") return static_cast<std::uint8_t>(i + 1);
    }
    return 0;
}

std::optional<LifeSystem::Promise> LifeSystem::promise_for(const World& world, const TalkLine& line, std::uint8_t answer) const {
    if (!data_.talk || line.topic == talk_topic::kNone || line.fact.with_you) return std::nullopt;
    Promise pr;
    pr.day = world.days_elapsed() + 1;
    pr.with = line.who;
    pr.key = line.fact.key;
    const auto set = [&](std::uint8_t kind, std::uint8_t activity, std::size_t slot) {
        pr.kind = kind;
        pr.activity = activity;
        pr.slot = static_cast<std::uint8_t>(slot);
    };
    switch (line.topic) {
        case talk_topic::kHarvest:
            if (answer != harvest_help_answer(line) || line.tmpl != tmpl_code("siega_lluvia")) return std::nullopt;
            set(promise_kind::kReap, act_reap_, agenda_code::kMorning);
            break;
        // P1046: a visit is «reunirse» at home in the evening; the life reads that home as the
        // visited house's.
        case talk_topic::kIllHungry:
            if (answer != 1) return std::nullopt;
            set(promise_kind::kVisit, act_meet_, agenda_code::kEvening);
            // Q2-11: «Iré a ver{lo|la}», or «Pasaré por su casa» with hunger (talk_answer_words).
            pr.visit_words = line.fact.source == talk_source::kShortage || line.fact.source == talk_source::kHungerDays
                                 ? visit_words::kByHouse
                                 : visit_words::kOne;
            pr.visit = visit_target(world, line.fact);
            break;
        case talk_topic::kLifeEvent:
            if (answer != 2) return std::nullopt;
            set(promise_kind::kVisit, act_meet_, agenda_code::kEvening);
            pr.visit_words = visit_words::kHouse;  // «Iré a verlos»
            pr.visit = visit_target(world, line.fact);
            break;
        case talk_topic::kWork:
            if (answer != 1) return std::nullopt;
            set(promise_kind::kWork, act_build_, agenda_code::kMorning);
            break;
        case talk_topic::kRequest:
            if (answer != 1) return std::nullopt;
            if (line.fact.source == talk_source::kAskWork) set(promise_kind::kWork, act_build_, agenda_code::kMorning);
            else if (line.fact.source == talk_source::kNoMaterial) set(promise_kind::kLoad, act_carry_, agenda_code::kMorning);
            else if (line.fact.source == talk_source::kMindChild) {
                set(promise_kind::kMind, act_care_, static_cast<std::size_t>(line.fact.value & 0xFF));
                pr.visit = line.fact.about;  // QA 0082 (2): the child; the agenda puts it with her
            } else set(promise_kind::kWood, act_carry_, agenda_code::kMorning);
            break;
        default: return std::nullopt;
    }
    // P971: the promise is with the house of the fact (the visited, the work's house), not with
    // who told it; a request is with who asks (who needs it, §5.9).
    if (line.topic != talk_topic::kRequest) {
        pr.with = fact_house_member(world, line);
        if (pr.with == kNobody) return std::nullopt;
        if (pr.with != line.who) pr.told = line.who;
    }
    // P951: with her own house a promise only answers a request (who needs it asks): an
    // offer to her own house is her work already.
    if (line.topic != talk_topic::kRequest && same_house(pr.with, led_)) return std::nullopt;
    pr.place = agenda_code::kHome;
    if (pr.kind == promise_kind::kVisit) {
        // At home (P1046); no other variant: «reunirse» at the croa is the assembly.
    } else if (pr.activity != agenda_code::kNone && agenda_ != nullptr && pr.activity < agenda_->data().activities.size()) {
        const std::int32_t month = month_of(date_from_days(world.config().start_year, world.days_elapsed()).day_of_year);
        for (const ActivityVariant& v : agenda_->data().activities[pr.activity].variants) {
            if (v.active_in(month)) {
                pr.place = v.place;
                break;
            }
        }
    }
    return pr;
}

std::uint8_t LifeSystem::promise_leaves(const World& /*world*/, const Promise& pr) const {
    if (agenda_ == nullptr || pr.activity == agenda_code::kNone || pr.slot >= agenda_code::kSlots) return agenda_code::kNone;
    // What her house expects of her in that slot (today's plan before her decisions: the
    // agenda's plans hardly change from one day to the next; the neglect of tomorrow is
    // read against tomorrow's, so CT16 measures the difference).
    const SlotPlan* e = agenda_->expected(led_, pr.slot);
    // The agenda counts a task left when the activity or the place change (reaping with
    // another house leaves her own field: «(dejarás la siega)»).
    // P1147: «descansar» (kRest) and «reunirse» are no task anybody counts on her for.
    if (e == nullptr || e->activity == agenda_code::kRest || e->activity == agenda_code::kNone || e->activity == act_meet_ ||
        (e->activity == pr.activity && e->place == pr.place)) {
        return agenda_code::kNone;
    }
    return e->activity;
}

// Q2-5 b: the person a visit goes to see. The fact's person if alive in the castro; after a
// death, someone close of the dead (the other parent of a child, a child, the mother, the
// father), the first alive in the castro. Only when an answer would promise a visit (rare):
// children_of walks the registry once.
PersonId LifeSystem::visit_target(const World& world, const TalkFact& fact) const {
    const auto fits = [&](PersonId id) { return id != led_ && alive(world, id) && lives_in(world, id, castro_); };
    if (fits(fact.about)) return fact.about;
    const std::span<const Person> all = world.people().all();
    if (fact.about == kNobody || fact.about > all.size()) return kNobody;
    const Person& dead = all[fact.about - 1];
    const std::vector<PersonId> children = world.people().children_of(fact.about);
    for (const PersonId c : children) {
        const Person& child = all[c - 1];
        const PersonId other = child.mother == fact.about ? child.father : child.mother;
        if (fits(other)) return other;
    }
    for (const PersonId c : children) {
        if (fits(c)) return c;
    }
    if (fits(dead.mother)) return dead.mother;
    if (fits(dead.father)) return dead.father;
    return kNobody;
}

// P971: the member of the house of the fact a promise answering this line is with.
PersonId LifeSystem::fact_house_member(const World& world, const TalkLine& line) const {
    if (line.topic == talk_topic::kIllHungry || line.topic == talk_topic::kLifeEvent) return visit_target(world, line.fact);
    const PersonId house = line.fact.house != kNobody ? line.fact.house : line.fact.about;
    return house != led_ && alive(world, house) && lives_in(world, house, castro_) ? house : kNobody;
}

PersonId LifeSystem::promised_work_house(std::int64_t day, std::size_t slot) const noexcept {
    for (const Promise& p : promises_) {
        if (p.day == day && p.slot == slot && p.kind == promise_kind::kWork && p.with != kNobody && !same_house(p.with, led_)) {
            return p.with;
        }
    }
    return kNobody;
}

// P1046-P1048: the visit of a promise due today. Kept if her evening is still «reunirse» at
// home and the visited person is at home (in bed counts: that is where she is), or, if she said
// it for the house, someone of it of working age; in vain if she went and did not find them
// (no cost; someone else of that house at home receives her, or she goes back home); broken if
// she changed the slot or spends the evening out of the castro; void if she could not.
LifeSystem::VisitDay LifeSystem::visit_for(const World& world, const Promise& pr, const SlotPlan* start) const {
    VisitDay v;
    v.day = world.days_elapsed();
    v.words = pr.visit_words;
    v.target = pr.visit != kNobody ? pr.visit : pr.with;
    v.key = pr.key;
    v.state = promise_state::kVoid;
    if (agenda_ == nullptr || !can_lead(world, led_)) return v;
    const SlotPlan* real = agenda_->plan(led_, pr.slot);
    const bool ill = body_vain(world) != 0;  // P1226: her body at the start of the slot, not tonight's
    if (real == nullptr || ill || !alive(world, v.target) || !lives_in(world, v.target, castro_) || same_house(v.target, led_)) {
        return v;
    }
    const SlotPlan* first = start != nullptr ? start : real;
    const auto visiting = [&](const SlotPlan* p) { return p->activity == act_meet_ && p->place == agenda_code::kHome; };
    v.went = visiting(first);
    const bool stayed = visiting(real);
    const std::int64_t today = world.days_elapsed();
    const PersonId house = agenda_->household_of(v.target);
    const auto at_home = [&](PersonId id) {
        const SlotPlan* theirs = agenda_->plan(id, pr.slot);
        return (theirs != nullptr && theirs->place == agenda_code::kHome) || (needs_ != nullptr && needs_->bedridden(id));
    };
    // That house at home this evening (one pass over the living, only on the day of a visit).
    std::vector<PersonId> members;
    if (house != kNobody) {
        for (const PersonId id : world.people().living()) {
            if (id != led_ && agenda_->household_of(id) == house) members.push_back(id);
        }
    }
    for (const PersonId id : members) {
        if (at_home(id) && age_of(world, id, today) >= data_.params.approach_min_age && !(needs_ != nullptr && needs_->bedridden(id))) {
            v.there.push_back(id);
        }
    }
    if (stayed) {
        if (pr.visit_words == visit_words::kOne && pr.visit != kNobody) {
            if (at_home(v.target)) v.host = v.target;
        } else {
            const std::int32_t adult = agenda_->data().params.work_age;
            if (at_home(v.target) && age_of(world, v.target, today) >= adult) v.host = v.target;
            for (const PersonId id : members) {
                if (v.host == kNobody && at_home(id) && age_of(world, id, today) >= adult) v.host = id;
            }
        }
        v.state = v.host != kNobody ? promise_state::kKept : promise_state::kInVain;
        // In vain: whoever of that house is at home receives her; nobody, she goes back home.
        if (v.host == kNobody && !v.there.empty()) v.host = v.there.front();
        return v;
    }
    if (!v.went) v.there.clear();
    if (real->place == place_out_) {
        v.state = promise_state::kBroken;
    } else {
        const bool possible = agenda_->check_slot(world, led_, pr.slot, act_meet_, agenda_code::kHome) == slot_check::kOk;
        v.state = possible ? promise_state::kBroken : promise_state::kVoid;
    }
    return v;
}

// P1051: a hand promised in the work of another house is kept only on that work (the
// construction puts her first on a task of it); in vain if she went to build and that work had
// no task she could do (no cost); broken if she changed the slot.
std::uint8_t LifeSystem::work_state(const World& world, const Promise& pr) const {
    const SlotPlan* plan = agenda_->plan(led_, pr.slot);
    if (plan == nullptr) return promise_state::kVoid;
    if (plan->activity != pr.activity) {
        const bool possible = agenda_->check_slot(world, led_, pr.slot, pr.activity, pr.place) == slot_check::kOk;
        return possible ? promise_state::kBroken : promise_state::kVoid;
    }
    const ConstructionSystem::Assignment* a = construction_ != nullptr ? construction_->task_of(led_, pr.slot) : nullptr;
    const ConstructionSystem::Work* w = a != nullptr ? construction_->find(a->work) : nullptr;
    return w != nullptr && w->owner != kNobody && same_house(w->owner, pr.with) ? promise_state::kKept : promise_state::kInVain;
}

// P972: the same house asks her for food once in comida_dias_misma_casa days; before that,
// only once more, when it is left below aviso_comida_dias_ultimo days of food. Read from the
// log (the approaches of the last days), no state of its own.
std::optional<std::uint8_t> LifeSystem::food_request(const World& world, PersonId asker) const {
    if (food_ == nullptr || agenda_ == nullptr) return std::nullopt;
    const LifeParams& p = data_.params;
    const std::int64_t today = world.days_elapsed();
    const PersonId house = agenda_->household_of(asker);
    bool low = false;
    for (const HouseFood& h : food_->houses(world, castro_)) {
        if (std::find(h.members.begin(), h.members.end(), asker) == h.members.end()) continue;
        low = h.need_day > 0 && h.food + h.acorns + h.reserve < h.need_day * p.food_warn_last_days;
    }
    bool recent = false, low_asked = false;
    for (const Event& e : world.events().between(today - p.food_same_house_days + 1, today - 1)) {
        if (e.kind != event_kind::kApproach || e.object != led_ || approach_code::motive_of(e.value) != approach_code::kFood) continue;
        if (house == kNobody || agenda_->household_of(static_cast<PersonId>(e.subject)) != house) continue;
        recent = true;
        low_asked = low_asked || approach_code::detail_of(e.value) == 1;
    }
    if (!recent) return static_cast<std::uint8_t>(low ? 1 : 0);
    if (low && !low_asked) return static_cast<std::uint8_t>(1);
    return std::nullopt;
}

// P972: what her answer to today's request for food leaves. «Lo hablaré en casa»: she knows
// (the house is short) and trust +1 with that house; «Nosotros también vamos justos»: nothing,
// or -1 if her house has to spare; silence: a soft no (P954). Nothing promises grain.
void LifeSystem::settle_food(World& world) {
    const std::int64_t today = world.days_elapsed();
    const Approach* asked = nullptr;
    for (const Approach& a : today_) {
        if (a.motive == approach_code::kFood) asked = &a;
    }
    if (asked == nullptr || today_day_ != today || food_ == nullptr) return;
    const PersonId who = asked->who;
    const std::uint8_t answer = answers_day_ == today ? food_answer_ : 0;
    if (answer == 0 || answer == 3) {
        if (answer == 3) world.record_event(event_kind::kTalkAnswer, led_, who, 3 | (std::int64_t{talk_effect::kSoftNo} << 8) |
                                                                                    (static_cast<std::int64_t>(kFoodAnswerChat) << 16));
        return;
    }
    const TalkParams& p = data_.talk->params;
    std::uint8_t effect = talk_effect::kNothing;
    const std::vector<HouseFood> houses = food_->houses(world, castro_);
    const auto house_of = [&](PersonId id) -> const HouseFood* {
        for (const HouseFood& h : houses) {
            if (std::find(h.members.begin(), h.members.end(), id) != h.members.end()) return &h;
        }
        return nullptr;
    };
    if (answer == 1) {
        if (const HouseFood* h = house_of(who); h != nullptr && tmpl_code("hambre_casa_otra") != kAny) {
            const std::uint64_t key = key_of(talk_source::kShortage, h->house, 0, 0);
            if (std::none_of(known_.begin(), known_.end(), [&](const Known& k) { return k.key == key; })) {
                if (known_.size() >= static_cast<std::size_t>(p.max_known)) known_.erase(known_.begin());
                known_.push_back(Known{today, key, talk_topic::kIllHungry, tmpl_code("hambre_casa_otra"), 1, who, who});
            }
        }
        change_trust(world, who, 1, event_kind::trust_cause::kTalk, who);
        effect = talk_effect::kKnows;
    } else {
        const HouseFood* mine = house_of(led_);
        const std::int64_t spare_x10 = (data_.params.spare_weeks * Fixed::from_int(10)).floor_int();
        if (mine != nullptr && mine->weeks_x10() >= spare_x10) {
            change_trust(world, who, -1, event_kind::trust_cause::kTalk, who);
            effect = talk_effect::kTrust;
        }
    }
    world.record_event(event_kind::kTalkAnswer, led_, who,
                       answer | (std::int64_t{effect} << 8) | (static_cast<std::int64_t>(kFoodAnswerChat) << 16));
}

// E2d (§16.6): what her house gave back in time by her word (904, kRepaid with kByYou) earns
// the trust of «has cumplido» (cause 8) with the house that lent, once a day per house.
void LifeSystem::settle_repaid(World& world) {
    const std::int64_t today = world.days_elapsed();
    std::vector<PersonId> to;
    for (const Event& e : world.events().between(today, today)) {
        if (e.kind != event_kind::kRepaid) continue;
        const std::uint8_t flags = loan_value::field(e.value, 0);
        if ((flags & loan_value::kByYou) == 0 || (flags & loan_value::kInTime) == 0) continue;
        const auto who = static_cast<PersonId>(e.object);
        if (std::find(to.begin(), to.end(), who) == to.end()) to.push_back(who);
    }
    for (const PersonId who : to) change_trust(world, who, 1, event_kind::trust_cause::kPromiseKept, who);
}

bool LifeSystem::answer_open(const World& world, const TalkLine& line, std::uint8_t answer) const {
    if (!data_.talk || line.topic >= talk_topic::kTopics || answer == 0 || answer > 3) return false;
    // P1290: a line that asks for nothing has no answers.
    if (data_.talk->no_answer(line.tmpl, line.text)) return false;
    // P1289: the answers of its group; one closed by its condition («Peor sería en la siega» in the harvest).
    const std::array<TalkAnswer, 3>& group = data_.talk->answers_of(line.topic, line.tmpl, line.fact.with_you);
    if (const std::uint8_t closed = group[answer - 1U].closed_if; closed != kNoCondition && talk_holds(world, closed, line)) return false;
    // P1354: «¿Ha dado bien?» is not asked of a line that already says how it gave («nos ha dado {como}»).
    if (group[answer - 1U].id == "ha_dado_bien" && line.tmpl < data_.talk->templates.size() &&
        line.text < data_.talk->templates[line.tmpl].texts.size() &&
        data_.talk->templates[line.tmpl].texts[line.text].text.find("{como}") != std::string::npos) {
        return false;
    }
    // P1168 and the like (what the agenda already knows of her body): a promise whose task she could
    // not take tomorrow (late pregnancy or a baby: no strength nor far from home; too young) is not offered.
    if (const std::optional<Promise> pr = promise_for(world, line, answer); pr && pr->activity != agenda_code::kNone && agenda_ != nullptr) {
        const std::uint8_t why = agenda_->check_slot(world, led_, pr->slot, pr->activity, pr->place);
        if (why == slot_check::kStrength || why == slot_check::kNearHome || why == slot_check::kAge) return false;
    }
    // P1225 a: the family that tells its own child's death is not asked «¿Qué ha pasado?»; Q4-8: the
    // mother who tells her birth is not asked how she is.
    if (line.topic == talk_topic::kLifeEvent && answer == 3 && line.fact.source == talk_source::kDeath &&
        child_death_kin(world, line.fact.about, line.who) != 0) {
        return false;
    }
    if (line.topic == talk_topic::kLifeEvent && answer == 3 && line.fact.source == talk_source::kBirth && line.who == line.fact.other) {
        return false;
    }
    // P1239: 10h (a theft between neighbours) has two answers only: «¿Y si vienen…?» and «Allá ellos.».
    if (line.topic == talk_topic::kDispute && answer == 3 && line.tmpl == tmpl_code("robo_vecinos")) return false;
    // P1464: 10g, the same: two answers by step, the question and the default.
    if (line.topic == talk_topic::kDispute && answer == 3 && line.fact.source == talk_source::kHouseTheft) return false;
    // P1242: A, B and D have two answers.
    if (answer == 3) {
        if (const std::uint8_t c = dispute_case(world, line); c != dispute_case::kNone && dispute_answers(c) < 3) return false;
    }
    // P1220: a promise that is not going out (a load, wood, minding) for a slot of tomorrow already
    // promised is not offered (it could never be done); going out, «Cuando pueda, iré.» (answer_soon).
    if (const std::optional<Promise> pr = promise_for(world, line, answer);
        pr && !outing_answer(world, line, answer) && promise_taken(pr->day, pr->slot, pr->key) != nullptr) {
        return false;
    }
    // P1165: a hand in another house's work only if that house has a work to work on tomorrow by
    // the calendar (its months, not paused, not done); the pile is not known beforehand.
    if ((line.topic == talk_topic::kWork || (line.topic == talk_topic::kRequest && line.fact.source == talk_source::kAskWork)) &&
        answer == 1) {
        if (const std::optional<Promise> pr = promise_for(world, line, answer);
            pr && pr->kind == promise_kind::kWork && !same_house(pr->with, led_) && !work_possible(world, pr->with, pr->day)) {
            return false;
        }
    }
    if (line.topic == talk_topic::kHarvest && answer == 1 && !line.fact.with_you && same_house(line.who, led_) && !group[0].replies.empty()) {
        // Q2-3 (P951 in topic 1): not «¿Y la vuestra cómo viene?» to her own house (a question with
        // replies; P1289: «¿Y vosotros, cómo andáis…?» of the groups too) without its own words.
        static const std::uint8_t own = talk_condition_code("de_tu_casa");
        const std::vector<TalkText>& texts = group[0].texts;
        return std::any_of(texts.begin(), texts.end(), [](const TalkText& t) { return t.condition == own; });
    }
    return true;
}

// The answers of the day (order 607, or the default at night) and what they leave (§7).
// P1156: what she knows of the side of a house (the answer 1 of topic 10), by conflict and house.
void LifeSystem::remember_side(const World& world, const TalkLine& line) {
    const TalkFact& f = line.fact;
    std::uint32_t id = 0;
    if (f.source == talk_source::kDisputeOpen || f.source == talk_source::kDisputeClosed) {
        id = conflict_value::id_of(f.value);
    } else if (f.source == talk_source::kSetAside) {
        id = static_cast<std::uint32_t>(f.value);
    }
    const PersonId house = agenda_ != nullptr ? agenda_->household_of(line.who) : kNobody;
    if (house == kNobody) return;
    const PersonId side = side_of(world, line.who, f);
    const std::int64_t today = world.days_elapsed();
    std::erase_if(sides_, [&](const Side& x) { return (x.conflict == id && x.house == house) || x.day <= today - data_.talk->params.memory_days; });
    if (sides_.size() >= static_cast<std::size_t>(data_.talk->params.max_known)) sides_.erase(sides_.begin());
    sides_.push_back(Side{today, id, house, side});
}

void LifeSystem::settle_talks(World& world) {
    const TalkData& talk = *data_.talk;
    const TalkParams& p = talk.params;
    const std::int64_t today = world.days_elapsed();
    for (std::size_t n = 0; n < talks_.size(); ++n) {
        TalkLine& line = talks_[n];
        world.record_event(event_kind::kTalk, line.who, line.fact.about, talk_value(line.topic, line.tmpl, line.text, line.slot, line.fact.key));
        if (line.topic == talk_topic::kNone) continue;
        std::uint8_t answer = 0;
        if (answers_day_ == today) {
            for (const auto& [k, a] : answers_) {
                if (k == n) answer = a;
            }
        }
        if (answer != 0 && !answer_open(world, line, answer)) answer = 0;  // Q2-3, P1165: an answer she was not offered
        const bool said = answer != 0;
        // P1239: 10h's default is «Allá ellos.» (its answer 2).
        const bool theft_news = line.topic == talk_topic::kDispute &&
                                (line.tmpl == tmpl_code("robo_vecinos") || line.fact.source == talk_source::kHouseTheft);  // P1464
        // P1242: the default of the case (the last of its answers); E, the topic's.
        const std::uint8_t dcase = dispute_case(world, line);
        const std::uint8_t default_answer = theft_news ? std::uint8_t{2}
                                            : dcase != dispute_case::kNone && dcase != dispute_case::kThird
                                                ? dispute_answers(dcase)
                                                : static_cast<std::uint8_t>(talk.default_of(line.topic, line.tmpl, line.fact.with_you) + 1);
        if (!said) answer = default_answer;
        line.answer = said ? answer : 0;
        const std::uint8_t told = answer;  // what she said (the record)
        // P1168, P1220, P1221 a: an answer that would promise going out (in the puerperium, for a slot
        // of tomorrow already promised, for the assembly's evening) is «Cuando pueda, iré.»: the
        // default's effect, as if she had said nothing.
        if (said && answer_soon(world, line, answer) != answer_soon_code::kNone) answer = default_answer;
        const bool given = said && answer == told;
        std::uint8_t effect = talk_effect::kNothing;
        const auto knows = [&] {
            // P925: what she knew as «se dice» rises to «lo vio» when someone who saw it tells it.
            for (Known& k : known_) {
                if (k.key == line.fact.key && k.grade == 2 && line.grade == 1) k.grade = 1;
            }
            if (std::none_of(known_.begin(), known_.end(), [&](const Known& k) { return k.key == line.fact.key; })) {
                if (known_.size() >= static_cast<std::size_t>(p.max_known)) known_.erase(known_.begin());
                known_.push_back(Known{today, line.fact.key, line.topic, line.tmpl,
                                       static_cast<std::uint8_t>(line.fact.with_you ? 0 : line.grade), line.who, line.fact.about});
            }
            effect = talk_effect::kKnows;
        };
        // The promise of this answer, if any (promise_for: one definition with the front-end, P951).
        // Q3-4: what she promised for she was told, too (it stays in what she knows).
        const auto promise = [&] {
            if (!line.fact.with_you) knows();
            std::optional<Promise> pr = promise_for(world, line, answer);
            if (!pr || promises_.size() >= static_cast<std::size_t>(p.max_promises)) return;
            // One promise a slot: a second one for the same slot would never be done.
            if (std::any_of(promises_.begin(), promises_.end(), [&](const Promise& q) { return q.day == pr->day && q.slot == pr->slot; })) {
                return;
            }
            pr->warned = promise_leaves(world, *pr);  // P961: what the warning said, kept
            promises_.push_back(*pr);
            world.record_event(event_kind::kPromise, led_, pr->with, promise_value(*pr, promise_state::kOpen));  // P971: with the house of the fact
            effect = talk_effect::kPromise;
        };
        const auto trust = [&](std::int32_t d, std::uint32_t cause) {
            change_trust(world, line.who, d, cause, line.who);
            effect = talk_effect::kTrust;
        };
        const bool bold = talk_holds(world, talk_cond::kBold, line);
        switch (line.topic) {
            case talk_topic::kHarvest:
                // P1354: the help in the harvest is «os_ayudo» of its group (the 2 of the topic's, the 1 of «siega»).
                if (answer == harvest_help_answer(line)) {
                    promise();
                } else if (answer == 1 || answer == 2) {
                    knows();
                }
                break;
            case talk_topic::kIllHungry:
                if (answer == 1) promise();
                if (answer == 2) knows();
                if (answer == 3 && given && (same_house(line.who, led_)) &&
                    (talk_holds(world, talk_condition_code("mal_de_pecho"), line) || line.fact.source == talk_source::kShortage)) {
                    trust(-1, event_kind::trust_cause::kTalk);
                }
                break;
            case talk_topic::kLifeEvent: {
                const bool once = std::none_of(known_.begin(), known_.end(), [&](const Known& k) { return k.key == line.fact.key; });
                if (answer == 1 && once) trust(1, event_kind::trust_cause::kTalk);
                if (answer == 1) knows();
                if (answer == 2) promise();
                if (answer == 3) knows();
                break;
            }
            case talk_topic::kWork:
                if (answer == 1) promise();
                if (answer == 2) knows();
                break;
            case talk_topic::kErrand: knows(); break;
            case talk_topic::kGrievance:
                if (line.fact.with_you) {
                    if (answer == 1) {
                        // §7.4: half of what was lost, unless the same grievance came again within dias_perdon.
                        const std::int64_t lost = line.fact.source == talk_source::kBrokenPromise ? -p.trust_broken : 0;
                        if (lost / 2 > 0) trust(static_cast<std::int32_t>(lost / 2), event_kind::trust_cause::kPardon);
                        effect = talk_effect::kPardon;
                    }
                    if (answer == 3) trust(-2, event_kind::trust_cause::kTalk);
                } else {
                    if (answer == 1) {
                        trust(1, event_kind::trust_cause::kTalk);
                        knows();
                    }
                    if (answer == 2 && bold) trust(-1, event_kind::trust_cause::kTalk);
                }
                break;
            case talk_topic::kGossip:
                // P1354: the praise (8a, group «elogio») has no «No me gusta hablar de los demás».
                if (answer == 1 || answer == 3 || (answer == 2 && talk.templates[line.tmpl].answer_group != 0)) knows();
                if (answer == 2 && talk.templates[line.tmpl].answer_group == 0) {
                    if (talk_holds(world, talk_cond::kTalkative, line)) trust(-1, event_kind::trust_cause::kTalk);
                    if (talk_holds(world, talk_cond::kQuiet, line)) trust(1, event_kind::trust_cause::kTalk);
                }
                break;
            case talk_topic::kDispute: {
                // P1239: 10h leaves nothing but the news (no side, no trust).
                if (theft_news) {
                    knows();
                    break;
                }
                // P1242 by case: the question (1) leaves what she was told; D also the side of the speaker's
                // house (P1156); C 2 «A ver si se arregla pronto.» trust +1 with his house. E as §13.3: 1
                // the side, 2 trust +1 if that house is a party.
                const bool party = same_house(line.who, line.fact.house) || same_house(line.who, line.fact.other);
                if (answer == 1) {
                    knows();
                    if (given && (dcase == dispute_case::kYourHouse || dcase == dispute_case::kThird)) remember_side(world, line);
                }
                if (answer == 2 && given && party && (dcase == dispute_case::kParty || dcase == dispute_case::kThird)) {
                    trust(1, event_kind::trust_cause::kTalk);
                }
                break;
            }
            case talk_topic::kRequest:
                if (!given) {
                    effect = talk_effect::kSoftNo;
                } else if (answer == 1) {
                    promise();
                } else if (answer == 3) {
                    trust(-1, event_kind::trust_cause::kTalk);
                    TalkFact f;
                    f.day = today + 1;
                    f.until = today + talk.topics[talk_topic::kGrievance].with_you_validity_days;
                    f.source = talk_source::kNoToRequest;
                    f.tmpl = tmpl_code("no_a_peticion");
                    f.with_you = true;
                    f.about = led_;
                    f.house = line.who;
                    f.key = key_of(f.source, line.who, today, 0);
                    add_fact(f);
                }
                break;
            default: break;
        }
        // Q3-4, P1168: «Cuando pueda, iré.» to what she was told: she knows it.
        if (said && !given && !line.fact.with_you && std::none_of(known_.begin(), known_.end(), [&](const Known& k) { return k.key == line.fact.key; })) {
            const std::uint8_t kept = effect;
            knows();
            effect = kept;
        }
        // P977: what the evening tells stays in what she knows, whatever she answers.
        if (line.evening && std::none_of(known_.begin(), known_.end(), [&](const Known& k) { return k.key == line.fact.key; })) {
            const std::uint8_t kept = effect;
            knows();
            effect = kept;
        }
        if (said) {
            world.record_event(event_kind::kTalkAnswer, led_, line.who,
                               told | (std::int64_t{effect} << 8) | (static_cast<std::int64_t>(n) << 16));
        }
    }
}

// The promises due today: kept if her real plan did it (the default routine), broken if not (§7.3).
// P966 (§12.11): the warning at the answer read the plan of that day; the morning of the
// promise, with the plan the agenda has just made, the task of her house in that slot may be
// another. Then the promise keeps the new task (the one her house will reproach, P961) and a
// kRewarned event says it at dawn (life_cuts, the text's line). One comparison per promise due
// today; no task of her house any more: the warning is dropped without a line.
// P1164, P1226 (QA 4, Q4-1): what is known at dawn and keeps her from a promise of today (in
// bed, the calentura, a wound; the work of that house with nothing to work on by the calendar,
// or done; P1221, the evening of the assembly) closes it in vain now, with its reason, without
// cost: the dawn says why and promises nothing. Before any system's day, so the agenda never
// puts it on her plan (promise_in) and she does what was expected of her (P1219 a).
void LifeSystem::on_dawn(World& world) {
    if (mode_ != play_mode::kLife || !talk_enabled() || !can_lead(world, led_)) return;
    const std::int64_t today = world.days_elapsed();
    std::erase_if(promises_, [&](const Promise& pr) {
        if (pr.day != today) return false;
        const std::uint8_t why = dawn_vain(world, pr);
        if (why == 0) return false;
        world.record_event(event_kind::kPromise, led_, pr.with, vain_value(pr, why, true));
        return true;
    });
}

void LifeSystem::rewarn_promises(World& world) {
    const std::int64_t today = world.days_elapsed();
    if (agenda_ == nullptr || agenda_->planned_day() != today) return;
    for (Promise& pr : promises_) {
        if (pr.day != today) continue;
        const std::uint8_t now = promise_leaves(world, pr);
        if (now == pr.warned) continue;
        pr.warned = now;
        world.record_event(event_kind::kPromise, led_, pr.with, promise_value(pr, promise_state::kRewarned));
    }
}

void LifeSystem::settle_promises(World& world) {
    const TalkParams& p = data_.talk->params;
    const std::int64_t today = world.days_elapsed();
    std::vector<Promise> keep;
    for (const Promise& pr : promises_) {
        if (pr.day > today) {
            keep.push_back(pr);
            continue;
        }
        std::uint8_t state = promise_state::kVoid;
        std::uint8_t why = 0;  // P1164
        if (agenda_ != nullptr && can_lead(world, led_) && alive(world, pr.with)) {
            const SlotPlan* plan = agenda_->plan(led_, pr.slot);
            // P1226 (QA 4, Q4-1): her body at the start of the slot, not tonight's (a catarro caught
            // tonight did not keep her from what she did today: if she went, she went). The dawn
            // already closed what it knew (on_dawn); this is only what it could not.
            const std::uint8_t body = body_vain(world);
            const bool ill = body != 0;
            if (plan != nullptr && ill) {
                // P1164: it went wrong after dawn: in vain, said at night.
                why = body;
                state = promise_state::kInVain;
            } else if (plan != nullptr && !ill && pr.kind == promise_kind::kVisit) {
                // P1046-P1048: the visit, in the visited house (visit_for).
                state = visit_for(world, pr, nullptr).state;
            } else if (plan != nullptr && !ill && pr.kind == promise_kind::kWork && !same_house(pr.with, led_)) {
                state = work_state(world, pr);  // P1051: only on that work
                // P1164: the slot could not be the work's (a reason of her body or the place the dawn did
                // not see): in vain, said with the work's line, never void while that house is there.
                // Q4-2: with the real reason (done, short of a material, or not worked today).
                if (state == promise_state::kVoid || state == promise_state::kInVain) {
                    state = promise_state::kInVain;
                    why = work_vain_reason(world, pr.with);
                }
            } else if (plan != nullptr && !ill) {
                const bool kept = pr.activity == agenda_code::kNone ? plan->place != place_out_ : plan->activity == pr.activity;
                const bool possible = pr.activity == agenda_code::kNone ||
                                      agenda_->check_slot(world, led_, pr.slot, pr.activity, pr.place) == slot_check::kOk;
                state = kept ? promise_state::kKept : possible ? promise_state::kBroken : promise_state::kVoid;
                // P1164: a hand promised in the work of her own house (9b) that the slot could not be is
                // in vain with the work's reason, as for another house: never void while that house is there.
                if (state == promise_state::kVoid && pr.kind == promise_kind::kWork) {
                    state = promise_state::kInVain;
                    why = work_vain_reason(world, pr.with);
                }
            }
        }
        // QA 4: every in vain carries its reason (a visit with nobody there, kNobody), so the dawn and
        // the criteria never read its warning (0xFF) as a reason.
        if (state == promise_state::kInVain && why == 0) why = promise_vain::kNobody;
        world.record_event(event_kind::kPromise, led_, pr.with, why != 0 ? vain_value(pr, why, false) : promise_value(pr, state));
        if (state == promise_state::kKept) change_trust(world, pr.with, p.trust_kept, event_kind::trust_cause::kPromiseKept, pr.with);
        if (state == promise_state::kBroken) {
            change_trust(world, pr.with, p.trust_broken, event_kind::trust_cause::kPromiseBroken, pr.with);
            TalkFact f;
            f.day = today + 1;
            f.until = today + data_.talk->topics[talk_topic::kGrievance].with_you_validity_days;
            f.source = talk_source::kBrokenPromise;
            f.tmpl = tmpl_code("compromiso_roto");
            f.with_you = true;
            f.about = led_;
            f.house = pr.with;
            f.value = pr.kind;
            f.key = key_of(f.source, pr.with, today, pr.kind);
            add_fact(f);
        }
    }
    promises_ = std::move(keep);
}

// P1164, P1165: the work of that house can be worked on `day` by the calendar.
bool LifeSystem::work_possible(const World& world, PersonId member, std::int64_t day) const {
    if (construction_ == nullptr || agenda_ == nullptr || member == kNobody) return false;
    const std::int32_t month = month_of(date_from_days(world.config().start_year, day).day_of_year);
    // «construir» is done somewhere that month (the agenda's variants; the reaping has none).
    if (act_build_ == agenda_code::kNone || act_build_ >= agenda_->data().activities.size()) return false;
    const std::vector<ActivityVariant>& variants = agenda_->data().activities[act_build_].variants;
    if (std::none_of(variants.begin(), variants.end(), [&](const ActivityVariant& v) { return v.active_in(month); })) return false;
    for (const ConstructionSystem::Work& w : construction_->works()) {
        if (w.owner == kNobody || w.closed_day >= 0 || w.settlement != castro_ || !same_house(w.owner, member)) continue;
        if (construction_->workable(w, month)) return true;
    }
    return false;
}

std::uint8_t LifeSystem::child_death_kin(const World& world, PersonId dead, PersonId who) {
    const std::span<const Person> all = world.people().all();
    if (dead == kNobody || who == kNobody || dead == who || dead > all.size() || who > all.size()) return 0;
    const Person& d = all[dead - 1];
    if (People::age_years(d, d.is_dead() ? d.death_day : world.days_elapsed()) >= 14) return 0;  // 3d: under 14
    if (d.mother == who || d.father == who) return 1;
    const Person& w = all[who - 1];
    return (d.mother != kNobody && d.mother == w.mother) || (d.father != kNobody && d.father == w.father) ? 2 : 0;
}

bool LifeSystem::slot_in_vain(std::span<const Event> day, PersonId led, std::uint64_t slot) noexcept {
    return std::any_of(day.begin(), day.end(), [&](const Event& k) {
        return k.kind == event_kind::kPromise && static_cast<PersonId>(k.subject) == led &&
               ((k.value >> 8) & 0xFF) == promise_state::kInVain && static_cast<std::uint64_t>((k.value >> 16) & 0xFF) == slot;
    });
}

std::uint8_t LifeSystem::body_vain(const World& /*world*/) const {
    if (led_ == kNobody) return 0;
    if (outlook_.ill) return outlook_.chest ? promise_vain::kBed : promise_vain::kFever;  // her state at dawn
    if (needs_ != nullptr && needs_->wound_in_bed(led_)) return promise_vain::kWound;
    return 0;
}

std::uint8_t LifeSystem::dawn_vain(const World& world, const Promise& pr) const {
    if (pr.day != world.days_elapsed() || led_ == kNobody) return 0;
    if (const std::uint8_t body = body_vain(world); body != 0) return body;
    if (pr.kind == promise_kind::kWork && pr.with != kNobody && !same_house(pr.with, led_) && !work_possible(world, pr.with, pr.day)) {
        return open_work_of(world, pr.with) ? promise_vain::kWork : promise_vain::kWorkDone;
    }
    // P1221 b: the assembly is known the day before: the visit of its evening goes in vain.
    if (pr.kind == promise_kind::kVisit && pr.slot == agenda_code::kEvening && assembly_ != nullptr &&
        assembly_->is_assembly_day(world, castro_, pr.day)) {
        return promise_vain::kAssembly;
    }
    return 0;
}

bool LifeSystem::open_work_of(const World& /*world*/, PersonId member) const {
    if (construction_ == nullptr || member == kNobody) return false;
    return std::any_of(construction_->works().begin(), construction_->works().end(), [&](const ConstructionSystem::Work& w) {
        return w.owner != kNobody && w.closed_day < 0 && w.settlement == castro_ && same_house(w.owner, member);
    });
}

std::optional<std::uint8_t> LifeSystem::work_short_material(const World& /*world*/, PersonId member) const {
    if (construction_ == nullptr || member == kNobody) return std::nullopt;
    for (const ConstructionSystem::PileShort& ps : construction_->pile_short()) {
        const ConstructionSystem::Work* w = construction_->find(ps.work);
        if (w != nullptr && w->owner != kNobody && w->closed_day < 0 && same_house(w->owner, member)) return ps.material;
    }
    for (const TalkFact& f : facts_) {
        if (f.source == talk_source::kNoMaterial && f.house != kNobody && same_house(f.house, member)) {
            return static_cast<std::uint8_t>((f.value >> 16) & 0xFF);
        }
    }
    return std::nullopt;
}

// Q4-2 (P1226): why a hand promised in another house's work found nothing to do, by what that
// house's works are today: none open (done), short of a material, or none worked today.
std::uint8_t LifeSystem::work_vain_reason(const World& world, PersonId member) const {
    if (!open_work_of(world, member)) return promise_vain::kWorkDone;
    if (work_short_material(world, member)) return promise_vain::kWorkMaterial;
    return promise_vain::kWork;
}

// P1168: her own child alive in the castro, born within `days` before `day`.
bool LifeSystem::has_baby(const World& world, std::int64_t day, std::int32_t days) const {
    const std::span<const Person> all = world.people().all();
    if (led_ == kNobody || led_ > all.size() || all[led_ - 1].sex != Sex::Female) return false;
    for (const PersonId c : world.people().children_of(led_)) {
        const Person& child = all[c - 1];
        if (!child.is_dead() && child.home == all[led_ - 1].home && day - child.birth_day >= 0 && day - child.birth_day < days) return true;
    }
    return false;
}

bool LifeSystem::puerperium(const World& world) const {
    return agenda_ != nullptr && has_baby(world, world.days_elapsed(), agenda_->data().params.postpartum_days);
}

bool LifeSystem::outing_answer(const World& world, const TalkLine& line, std::uint8_t answer) const {
    const std::optional<Promise> pr = promise_for(world, line, answer);
    return pr && (pr->kind == promise_kind::kVisit || (pr->kind == promise_kind::kWork && !same_house(pr->with, led_)));
}

const LifeSystem::Promise* LifeSystem::promise_taken(std::int64_t day, std::size_t slot, std::uint64_t except) const noexcept {
    for (const Promise& p : promises_) {
        if (p.day == day && p.slot == slot && p.key != except) return &p;
    }
    return nullptr;
}

std::uint8_t LifeSystem::answer_soon(const World& world, const TalkLine& line, std::uint8_t answer) const {
    if (!outing_answer(world, line, answer)) return answer_soon_code::kNone;
    if (puerperium(world)) return answer_soon_code::kPuerperium;
    const std::optional<Promise> pr = promise_for(world, line, answer);
    if (!pr) return answer_soon_code::kNone;
    if (promise_taken(pr->day, pr->slot, pr->key) != nullptr) return answer_soon_code::kTaken;  // P1220
    // P1221 a: the assembly is known the day before.
    if (pr->slot == agenda_code::kEvening && assembly_ != nullptr && assembly_->is_assembly_day(world, castro_, pr->day)) {
        return answer_soon_code::kAssembly;
    }
    return answer_soon_code::kNone;
}

PersonId LifeSystem::baby_with_her(const World& world, std::size_t slot) const {
    if (agenda_ == nullptr || led_ == kNobody) return kNobody;
    const std::span<const Person> all = world.people().all();
    const std::int64_t today = world.days_elapsed();
    for (const PersonId c : world.people().children_of(led_)) {
        const Person& child = all[c - 1];
        if (child.is_dead() || today - child.birth_day >= agenda_->data().params.nursing_days) continue;
        if (agenda_->minder_of(c, slot) == led_) return c;
    }
    return kNobody;
}

// P1175: the facts of her house that bring a visit: someone of her house in bed, she too (P1207),
// while in bed and visita_viene_dias_convalecencia days after getting up (the same fact, with the
// houses that came); a birth (visita_viene_dias_nacimiento days) and a death (the validity of 3c),
// from the log of yesterday and the dawn's beds. A catarro without fever is not in bed.
void LifeSystem::update_news(World& world, std::span<const Event> yesterday) {
    const std::int64_t today = world.days_elapsed();
    const auto in_bed = [&](PersonId id) {
        return (id == led_ && outlook_.in_bed) || std::find(outlook_.bedridden.begin(), outlook_.bedridden.end(), id) != outlook_.bedridden.end();
    };
    for (HouseNews& n : news_) {
        if (n.why != visitor_why::kBed || in_bed(n.about)) continue;
        // Up from bed (P1207): `until` is the last day in bed; the convalescence follows it.
        n.why = visitor_why::kConvalescence;
        n.until += data_.params.visitor_convalescence_days;
    }
    std::erase_if(news_, [&](const HouseNews& n) {
        // QA 4: a birth whose baby died is no longer a birth (its death is the news that follows).
        if (n.why == visitor_why::kBed || n.why == visitor_why::kBirth) {
            if (!alive(world, n.about)) return true;
            if (n.why == visitor_why::kBed) return false;
        }
        return n.until < today || (n.why == visitor_why::kConvalescence && (!alive(world, n.about) || !(n.about == led_ || same_house(n.about, led_))));
    });
    const auto add = [&](std::uint8_t why, PersonId about, std::int64_t day, std::int64_t until) {
        if (std::any_of(news_.begin(), news_.end(), [&](const HouseNews& n) { return n.why == why && n.about == about; })) return;
        if (news_.size() >= 16) news_.erase(news_.begin());
        news_.push_back(HouseNews{day, until, why, about, {}});
    };
    const auto bed = [&](PersonId id) {
        if (!alive(world, id)) return;
        for (HouseNews& n : news_) {
            if (n.about != id || (n.why != visitor_why::kBed && n.why != visitor_why::kConvalescence)) continue;
            n.why = visitor_why::kBed;  // in bed again within the convalescence: the same fact
            n.until = today;
            return;
        }
        add(visitor_why::kBed, id, today, today);
    };
    if (outlook_.in_bed) bed(led_);
    for (const PersonId id : outlook_.bedridden) bed(id);
    const auto hers = [&](PersonId id) { return id == led_ || same_house(id, led_); };
    for (const Event& e : yesterday) {
        if (e.kind == event_kind::kBirth && hers(static_cast<PersonId>(e.object)) && alive(world, static_cast<PersonId>(e.subject))) {
            add(visitor_why::kBirth, static_cast<PersonId>(e.subject), e.day, e.day + data_.params.visitor_birth_days - 1);
        }
        if (e.kind == event_kind::kDeath && lives_in(world, static_cast<PersonId>(e.subject), castro_) &&
            static_cast<PersonId>(e.subject) != led_) {
            // Her house's: a parent, a child or (with children) the partner of the dead lives in it.
            const auto dead = static_cast<PersonId>(e.subject);
            const Person& p = world.people().all()[dead - 1];
            bool ours = hers(p.mother) || hers(p.father);
            for (const PersonId c : world.people().children_of(dead)) {
                const Person& child = world.people().all()[c - 1];
                ours = ours || (!child.is_dead() && hers(c)) || hers(child.mother == dead ? child.father : child.mother);
            }
            if (ours) add(visitor_why::kDeath, dead, e.day, e.day + 14 - 1);
        }
    }
}

}  // namespace galsim
