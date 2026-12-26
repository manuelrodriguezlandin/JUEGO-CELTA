// Criteria of the daily agenda (ADR 0026; Roi's P73-P87): plays a year of the
// founding for several seeds and prints each criterion with its measured
// share. Exit code 1 with --comprobar if any criterion fails. Doubles are only
// for the report: the simulation itself is untouched.
//
//   galsim_agenda_criteria [--semillas 20] [--datos data] [--comprobar]
//   galsim_agenda_criteria --ninos [--semillas 20]: Q1-Q3 of P505 (small
//   children never alone by day), also in Una vida with random decisions.
//   galsim_agenda_criteria --duelo [--semillas 50] [--anios 10]: D1 and D3 of the
//   mourning (P854-P856), J1-J2 of the gathering at the door (P1546), D4, D5
//   and D8 (P1640: «cuidar» the day of the death only with someone in her charge).

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "galsim/agenda.hpp"
#include "galsim/calendar.hpp"
#include "galsim/event_kinds.hpp"
#include "galsim/needs.hpp"
#include "galsim/life.hpp"
#include "galsim/orders.hpp"
#include "galsim/random.hpp"
#include "galsim/scenario.hpp"

namespace {

// DUELO_DETALLE=1 prints the cases of D1-D3, J1-J2 (std::getenv is C4996 on MSVC: _dupenv_s there).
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

using namespace galsim;

struct Share {
    std::int64_t total = 0;
    std::int64_t hits = 0;
    void add(bool hit) {
        ++total;
        if (hit) ++hits;
    }
    double percent() const { return total > 0 ? 100.0 * static_cast<double>(hits) / static_cast<double>(total) : 0.0; }
};

struct Criterion {
    const char* text;
    const Share* share;
    double limit;
    bool at_most;  // false: at least
    bool met() const { return at_most ? share->percent() <= limit : share->percent() >= limit; }
};

int code_of(const AgendaData& data, std::string_view id) {
    const Activity* activity = data.find_activity(id);
    if (activity == nullptr) {
        std::fprintf(stderr, "actividad desconocida: %.*s\n", static_cast<int>(id.size()), id.data());
        std::exit(2);
    }
    return static_cast<int>(activity - data.activities.data());
}

// Q1-Q3 of P505 over a year of the founding: the small children of the
// player's castro by day (morning and afternoon).
struct ChildrenTally {
    std::int64_t child_slots = 0;     // children under edad_trabajo, by day
    std::int64_t alone = 0;           // Q1: nobody of edad_cuida_ninos or more with them
    std::int64_t minded_1_5 = 0;      // from 1 year, minded
    std::int64_t by_young_or_grandmother = 0;  // Q3: a minder of 8-14 or a grandmother
    std::int64_t mothers_minutes = 0; // Q2: working minutes of the mothers of children of 1-5
};

void tally_children(const World& world, const AgendaSystem& agenda, SettlementId castro, ChildrenTally& t) {
    const AgendaParams& params = agenda.data().params;
    const std::int64_t today = world.days_elapsed();
    const std::span<const Person> all = world.people().all();
    const std::int32_t month = month_of(world.date().day_of_year);
    const std::uint8_t care = static_cast<std::uint8_t>(code_of(agenda.data(), "cuidar"));
    std::vector<PersonId> mothers;
    for (const PersonId id : world.people().living()) {
        const Person& c = all[id - 1];
        if (c.home != castro || agenda.plan(id, 0) == nullptr) continue;
        const std::int64_t age = People::age_years(c, today);
        if (age >= params.work_age) continue;
        const bool baby = today - c.birth_day < params.nursing_days;
        if (!baby && c.mother != kNobody) mothers.push_back(c.mother);
        for (std::size_t s = 0; s < agenda_code::kEvening; ++s) {
            ++t.child_slots;
            const PersonId m = agenda.minder_of(id, s);
            const SlotPlan* mine = agenda.plan(id, s);
            const SlotPlan* theirs = m != kNobody ? agenda.plan(m, s) : nullptr;
            const bool with = theirs != nullptr && mine != nullptr && theirs->place == mine->place && !all[m - 1].is_dead() &&
                              People::age_years(all[m - 1], today) >= params.minding_age;
            if (!with) {
                ++t.alone;
                continue;
            }
            if (baby) continue;
            ++t.minded_1_5;
            const std::int64_t minder_age = People::age_years(all[m - 1], today);
            const bool grandmother =
                (c.mother != kNobody && all[c.mother - 1].mother == m) || (c.father != kNobody && all[c.father - 1].mother == m);
            if (minder_age <= params.sibling_minding_age || grandmother) ++t.by_young_or_grandmother;
        }
    }
    std::sort(mothers.begin(), mothers.end());
    mothers.erase(std::unique(mothers.begin(), mothers.end()), mothers.end());
    for (const PersonId m : mothers) {
        for (std::size_t s = 0; s < agenda_code::kEvening; ++s) {
            const SlotPlan* hers = agenda.plan(m, s);
            if (hers == nullptr || hers->activity == agenda_code::kRest || hers->activity == care) continue;
            t.mothers_minutes += agenda.slot_minutes(s, month);
        }
    }
}

int children_criteria(const std::string& data_dir, int seeds, bool check) {
    ChildrenTally on;
    ChildrenTally off;
    ChildrenTally life;
    std::int64_t decisions = 0;
    for (int seed = 1; seed <= seeds; ++seed) {
        for (int run = 0; run < 3; ++run) {
            FoundingOptions options;
            if (run == 2) options.mode = play_mode::kLife;
            FoundingSetup setup = create_founding(static_cast<std::uint64_t>(seed), from_bce(300), data_dir, options);
            if (!setup) {
                std::fprintf(stderr, "semilla %d: %s\n", seed, setup.error.c_str());
                return 2;
            }
            World& world = *setup.world;
            AgendaSystem& agenda = *setup.agenda;
            agenda.set_minding(run != 1);
            ChildrenTally& t = run == 0 ? on : run == 1 ? off : life;
            Rng rng(static_cast<std::uint64_t>(seed) * 7919U);
            const AgendaData& data = agenda.data();
            for (int day = 0; day < kDaysPerYear; ++day) {
                if (run == 2) {
                    // Una vida: the mother of the youngest child (or anyone who may be led), with random decisions.
                    if (setup.life->led() == kNobody) {
                        PersonId pick = kNobody;
                        std::int64_t youngest = -1;
                        for (const PersonId id : world.people().living()) {
                            const Person& c = world.people().all()[id - 1];
                            if (c.home == setup.founded && c.mother != kNobody && c.birth_day > youngest &&
                                setup.life->can_lead(world, c.mother)) {
                                youngest = c.birth_day;
                                pick = c.mother;
                            }
                        }
                        if (pick == kNobody) {
                            for (const PersonId id : world.people().living()) {
                                if (setup.life->can_lead(world, id)) pick = id;
                            }
                        }
                        OrderRequest lead;
                        lead.day = world.days_elapsed() + 1;
                        lead.kind = order_kind::kPersonLead;
                        lead.target = pick;
                        (void)world.submit_order(lead);
                    } else if (rng.uniform_int(0, 1) == 1) {
                        OrderRequest r;
                        r.day = world.days_elapsed() + 1;
                        r.kind = order_kind::kPersonSlot;
                        r.target = setup.life->led();
                        r.params[0] = rng.uniform_int(0, 1);
                        // A random task where it is done (the agenda still refuses what does not fit that day).
                        const auto a = static_cast<std::size_t>(
                            rng.uniform_int(0, static_cast<std::int64_t>(data.activities.size()) - 1));
                        const Activity& activity = data.activities[a];
                        r.params[1] = static_cast<std::int64_t>(a);
                        r.params[2] = activity.variants.empty()
                                          ? 0
                                          : activity.variants[static_cast<std::size_t>(rng.uniform_int(
                                                0, static_cast<std::int64_t>(activity.variants.size()) - 1))].place;
                        (void)world.submit_order(r);
                    }
                }
                world.step_days(1);
                for (const Order& o : world.orders().all()) {
                    if (o.day == world.days_elapsed() && o.kind == order_kind::kPersonSlot && o.status == OrderStatus::kApplied) {
                        ++decisions;
                    }
                }
                tally_children(world, agenda, setup.founded, t);
            }
        }
    }
    const auto pct = [](std::int64_t a, std::int64_t b) { return b > 0 ? 100.0 * static_cast<double>(a) / static_cast<double>(b) : 0.0; };
    const double q2 = off.mothers_minutes > 0
                          ? 100.0 * (static_cast<double>(on.mothers_minutes) - static_cast<double>(off.mothers_minutes)) /
                                static_cast<double>(off.mothers_minutes)
                          : 0.0;
    const double q3 = pct(on.by_young_or_grandmother, on.minded_1_5);
    const bool q1_ok = on.alone == 0 && life.alone == 0;
    const bool q2_ok = q2 >= -5.0;
    const bool q3_ok = q3 >= 30.0 && q3 <= 60.0;
    std::printf("Niños pequeños nunca solos de día (P505; %d semillas, un año desde la salida)\n", seeds);
    std::printf("  Q1 franjas de día de un menor de 6 sin nadie de 8 o más en su sitio: %lld de %lld; en Una vida con %lld"
                " decisiones al azar: %lld de %lld (objetivo 0)  %s\n",
                static_cast<long long>(on.alone), static_cast<long long>(on.child_slots), static_cast<long long>(decisions),
                static_cast<long long>(life.alone), static_cast<long long>(life.child_slots), q1_ok ? "cumple" : "NO CUMPLE");
    std::printf("  Q2 trabajo de las madres de niños de 1 a 5: %+.1f %% frente a antes de P505 (%lld frente a %lld min;"
                " objetivo >= -5 %%)  %s\n",
                q2, static_cast<long long>(on.mothers_minutes), static_cast<long long>(off.mothers_minutes),
                q2_ok ? "cumple" : "NO CUMPLE");
    std::printf("  Q3 cuidado de 1 a 5 años a cargo de hermanos de 8 a 14 y abuelas: %.1f %% (objetivo 30-60 %%)  %s\n", q3,
                q3_ok ? "cumple" : "NO CUMPLE");
    return check && !(q1_ok && q2_ok && q3_ok) ? 1 : 0;
}

// D1, D3 (un-ano-en-castrolandin.md §3.6 ter) and J1, J2 (demo-unreal.md §17.5)
// over `years` of the founding for `seeds` seeds, as the player has it.
int mourning_criteria(const std::string& data_dir, int seeds, int years, bool check) {
    std::int64_t day_minutes = 0;     // morning and afternoon of everyone of working age in the castro
    std::int64_t mourning_minutes = 0;  // ... of them, in "duelo"
    std::int64_t harvest_days = 0;    // mourner-days on a harvest day
    std::int64_t harvest_long = 0;    // D3: ... past dias_duelo_faena
    std::int64_t deaths = 0;
    std::int64_t mournings = 0;       // houses that started a mourning
    std::int64_t wakes = 0;
    std::int64_t at_doors = 0;        // people (of working age) at the door, all wakes
    std::int64_t small_wakes = 0;     // J1: under 3 in a castro of 25 or more
    std::int64_t small_shared = 0;    // ... of them, on a day with another house starting its mourning
    std::int64_t shared_left = 0;     // P1625: on those days, who could go and went to no door (0)
    std::int64_t big_castro_wakes = 0;
    std::int64_t wrong = 0;           // J2: in bed, the watcher, in their own mourning
    std::int64_t biggest = 0;
    std::int64_t smallest = -1;
    std::int64_t rite_people = 0;     // D4: of working age in a house at its rite, not in bed nor wounded
    std::int64_t rite_missing = 0;    // ... not out in «duelo» that morning
    std::int64_t rite_children = 0;   // P1626: ... of them, staying with the house's children (P505)
    std::int64_t mourning_slots = 0;  // D5: slots of someone in mourning
    std::int64_t mourning_extra = 0;  // ... with something done «meanwhile»
    std::int64_t death_care = 0;      // D8 (P1640): «cuidar» at home in the house of the dead, the day of the death
    std::int64_t death_care_idle = 0;  // ... without a living child in her charge that slot nor someone in bed
    std::int64_t births = 0;          // P1548: births of the day before in the castro
    std::int64_t visited = 0;         // ... with someone of another house in the house that evening
    std::int64_t visitors = 0;
    for (int seed = 1; seed <= seeds; ++seed) {
        FoundingSetup setup = create_founding(static_cast<std::uint64_t>(seed), from_bce(300), data_dir);
        if (!setup) {
            std::fprintf(stderr, "semilla %d: %s\n", seed, setup.error.c_str());
            return 2;
        }
        World& world = *setup.world;
        const AgendaSystem& agenda = *setup.agenda;
        const AgendaParams& params = agenda.data().params;
        const int mourn = code_of(agenda.data(), "duelo");
        const int gather = code_of(agenda.data(), "reunirse");
        const int care = code_of(agenda.data(), "cuidar");
        const SettlementId castro = setup.founded;
        std::vector<char> in_bed;  // last night's beds and wounds: what the agenda read when it planned
        const int out_place = [&] {
            const AgendaPlace* place = agenda.data().find_place("fuera");
            return place != nullptr ? static_cast<int>(place - agenda.data().places.data()) : -1;
        }();
        for (int day = 0; day < years * kDaysPerYear; ++day) {
            in_bed.assign(world.people().size() + 1, 0);
            for (const PersonId id : world.people().living()) {
                in_bed[id] = setup.needs != nullptr && (setup.needs->bedridden(id) || setup.needs->wounded(id)) ? 1 : 0;
            }
            world.step_days(1);
            const std::int64_t today = world.days_elapsed();
            const std::int32_t month = month_of(world.date().day_of_year);
            const bool harvest = agenda.harvest_day(world.date().day_of_year);
            std::size_t living = 0;
            for (const PersonId id : world.people().living()) {
                const Person& p = world.people().all()[id - 1];
                if (p.home != castro) continue;
                ++living;
                if (People::age_years(p, today) < params.work_age) continue;
                for (std::size_t s = 0; s < agenda_code::kEvening; ++s) {
                    const SlotPlan* plan = agenda.plan(id, s);
                    if (plan == nullptr) continue;
                    const std::int32_t minutes = agenda.slot_minutes(s, month);
                    day_minutes += minutes;
                    if (plan->activity == mourn) mourning_minutes += minutes;
                }
                if (const AgendaSystem::Mourner* m = agenda.mourning(id, today); m != nullptr && harvest) {
                    ++harvest_days;
                    if (today - m->first >= params.mourning_harvest_days) ++harvest_long;
                }
                // P1629: D5 also on the day of the death (the day before the rite).
                if (const AgendaSystem::Mourner* d = agenda.mourning(id, today + 1); d != nullptr && d->first == today + 1) {
                    for (std::size_t s = 0; s < agenda_code::kSlots; ++s) {
                        const SlotPlan* plan = agenda.plan(id, s);
                        if (plan == nullptr) continue;
                        ++mourning_slots;
                        if (plan->secondary != agenda_code::kRest) ++mourning_extra;
                        // D8 (P1640, P1639): «cuidar» at home only with someone in her charge.
                        if (static_cast<int>(plan->activity) != care || plan->place != agenda_code::kHome) continue;
                        ++death_care;
                        bool charge = false;
                        for (const PersonId c : world.people().living()) {
                            charge = charge || agenda.minder_of(c, s) == id || agenda.carer_of(c) == id;
                        }
                        if (!charge) {
                            ++death_care_idle;
                            if (mourning_detail()) {
                                std::printf("    D8 semilla %d día %lld: %u cuida en casa en la franja %zu sin nadie a cargo\n", seed,
                                            static_cast<long long>(today), id, s);
                            }
                        }
                    }
                }
                if (const AgendaSystem::Mourner* m = agenda.mourning(id, today); m != nullptr) {
                    for (std::size_t s = 0; s < agenda_code::kSlots; ++s) {
                        const SlotPlan* plan = agenda.plan(id, s);
                        if (plan == nullptr) continue;
                        ++mourning_slots;
                        if (plan->secondary != agenda_code::kRest) ++mourning_extra;
                    }
                    const SlotPlan* morning = agenda.plan(id, agenda_code::kMorning);
                    // A mother in her lying-in days rests at home (P1287): not counted.
                    bool lying_in = false;
                    for (const PersonId c : world.people().living()) {
                        const Person& child = world.people().all()[c - 1];
                        lying_in = lying_in || (child.mother == id && today - child.birth_day < params.lying_in_days);
                    }
                    if (m->first == today && !lying_in && !(id < in_bed.size() && in_bed[id] != 0) && morning != nullptr &&
                        agenda.data().activities[morning->activity].id != "perseguir" &&
                        agenda.data().activities[morning->activity].id != "explorar") {
                        ++rite_people;
                        if (morning->activity != mourn || static_cast<int>(morning->place) != out_place) {
                            ++rite_missing;
                            // P1626: she stays with the children of her house (nobody of another
                            // house could mind them, P505 rules over the mourning).
                            bool minds = false;
                            for (const PersonId c : world.people().living()) {
                                minds = minds || (agenda.minder_of(c, agenda_code::kMorning) == id &&
                                                  agenda.household_of(c) == agenda.household_of(id));
                            }
                            rite_children += minds ? 1 : 0;
                            if (mourning_detail()) {
                                std::printf("    D4 semilla %d día %lld: %u hace %s%s\n", seed, static_cast<long long>(today), id,
                                            agenda.data().activities[morning->activity].id.c_str(), minds ? " (con las criaturas)" : "");
                            }
                        }
                    }
                }
            }
            // P1548: the kin of yesterday's child, in its house this evening (not on a day of mourning there).
            for (const Event& e : world.events().between(today - 1, today - 1)) {
                if (e.kind != event_kind::kBirth || e.subject > world.people().size() || world.people().all()[e.subject - 1].home != castro) continue;
                ++births;
                std::int64_t n = 0;
                const PersonId house = agenda.household_of(static_cast<PersonId>(e.object));
                for (const PersonId id : world.people().living()) {
                    const SlotPlan* plan = agenda.plan(id, agenda_code::kEvening);
                    n += house != kNobody && agenda.birth_visit_of(id) == house && plan != nullptr && plan->activity == gather ? 1 : 0;
                }
                visitors += n;
                visited += n > 0 ? 1 : 0;
            }
            for (const Event& e : world.events().between(today, today)) {
                if (e.kind == event_kind::kDeath && e.subject <= world.people().size() &&
                    world.people().all()[e.subject - 1].home == castro) {
                    ++deaths;
                }
                if (e.kind == event_kind::kMourning) ++mournings;
            }
            // One door per dead (a death that split its house: both parts mourn, one door).
            std::vector<PersonId> dead_seen;
            bool shared_checked = false;
            for (const AgendaSystem::MourningHouse& mh : agenda.mourning_houses()) {
                if (mh.first != today || std::find(dead_seen.begin(), dead_seen.end(), mh.dead) != dead_seen.end()) continue;
                dead_seen.push_back(mh.dead);
                ++wakes;
                std::int64_t n = 0;
                for (const PersonId id : world.people().living()) {
                    const AgendaSystem::MourningHouse* at = agenda.house_mourning(agenda.wake_of(id));
                    if (at == nullptr || at->dead != mh.dead) continue;
                    const SlotPlan* plan = agenda.plan(id, agenda_code::kEvening);
                    if (plan == nullptr || plan->activity != gather) continue;  // a small child with its mother
                    ++n;
                    if (agenda.mourning(id, today) != nullptr || id == agenda.watcher() || (id < in_bed.size() && in_bed[id] != 0)) {
                        ++wrong;
                        if (mourning_detail()) {
                            std::printf("    J2 semilla %d día %lld: %u (duelo %d, vigía %d, cama %d)\n", seed, static_cast<long long>(today), id,
                                        agenda.mourning(id, today) != nullptr ? 1 : 0, id == agenda.watcher() ? 1 : 0,
                                        id < in_bed.size() ? in_bed[id] : -1);
                        }
                    }
                }
                at_doors += n;
                biggest = std::max(biggest, n);
                smallest = smallest < 0 ? n : std::min(smallest, n);
                if (living >= 25) {
                    ++big_castro_wakes;
                    if (n < 3) ++small_wakes;
                    std::size_t starting = 0;
                    for (const AgendaSystem::MourningHouse& o : agenda.mourning_houses()) starting += o.first == today && o.dead != mh.dead ? 1U : 0U;
                    if (n < 3 && starting > 0) ++small_shared;
                    if (n < 3 && starting > 0 && !shared_checked) {
                        shared_checked = true;  // once a day, however many doors are short
                        // P1625: that day it is enough that everyone who could go went to a door.
                        for (const PersonId id : world.people().living()) {
                            const Person& p = world.people().all()[id - 1];
                            if (p.home != castro || People::age_years(p, today) < params.adult_age || agenda.wake_of(id) != kNobody ||
                                agenda.birth_visit_of(id) != kNobody || agenda.mourning(id, today) != nullptr ||
                                agenda.house_mourning(agenda.household_of(id)) != nullptr || id == agenda.watcher() ||
                                (id < in_bed.size() && in_bed[id] != 0) || !agenda.slot_free(id, agenda_code::kEvening)) {
                                continue;
                            }
                            bool lying_in = false;
                            for (const PersonId c : world.people().living()) {
                                const Person& child = world.people().all()[c - 1];
                                lying_in = lying_in || (child.mother == id && today - child.birth_day < params.lying_in_days);
                            }
                            const SlotPlan* evening = agenda.plan(id, agenda_code::kEvening);
                            if (lying_in || (evening != nullptr && agenda.data().activities[evening->activity].id == "perseguir")) continue;
                            ++shared_left;
                            if (mourning_detail()) {
                                std::printf("    J1 semilla %d día %lld: %u podía ir y no fue (%s)\n", seed, static_cast<long long>(today), id,
                                            evening != nullptr ? agenda.data().activities[evening->activity].id.c_str() : "-");
                            }
                        }
                    }
                    if (n < 3 && mourning_detail()) {
                        std::printf("    J1 semilla %d día %lld (día del año %d): %lld ante la casa %u, %zu vivos, %zu casas de duelo\n", seed,
                                    static_cast<long long>(today), world.date().day_of_year, static_cast<long long>(n), mh.house, living,
                                    agenda.mourning_houses().size());
                    }
                }
            }
        }
    }
    const double d1 = day_minutes > 0 ? 100.0 * static_cast<double>(mourning_minutes) / static_cast<double>(day_minutes) : 0.0;
    const double j1 = wakes > 0 ? static_cast<double>(at_doors) / static_cast<double>(wakes) : 0.0;
    std::printf("Duelo (P854-P856) y reunión ante la puerta (P1546): %d semillas x %d años\n", seeds, years);
    std::printf("  muertes en el castro: %lld; duelos de casa: %lld; reuniones: %lld\n", static_cast<long long>(deaths),
                static_cast<long long>(mournings), static_cast<long long>(wakes));
    bool ok = true;
    const auto line = [&](const char* name, bool met, const std::string& text) {
        std::printf("  %-3s %-9s %s\n", name, met ? "cumple" : "NO CUMPLE", text.c_str());
        ok = ok && met;
    };
    char buffer[256];
    std::snprintf(buffer, sizeof buffer, "horas de día en duelo: %.3f %% de las de la gente de edad de trabajo (< 1 %%)", d1);
    line("D1", d1 < 1.0, buffer);
    std::snprintf(buffer, sizeof buffer, "días de duelo en la siega más allá de dias_duelo_faena: %lld de %lld (0)",
                  static_cast<long long>(harvest_long), static_cast<long long>(harvest_days));
    line("D3", harvest_long == 0, buffer);
    std::snprintf(buffer, sizeof buffer,
                  "gente ante la puerta: media %.1f (6-15), de %lld a %lld; con menos de 3 en un castro de 25 o más, sin otra muerte ese día: "
                  "%lld de %lld (0)",
                  j1, static_cast<long long>(smallest < 0 ? 0 : smallest), static_cast<long long>(biggest),
                  static_cast<long long>(small_wakes - small_shared), static_cast<long long>(big_castro_wakes));
    line("J1", wakes == 0 || (j1 >= 6.0 && j1 <= 15.0 && small_wakes == small_shared && shared_left == 0), buffer);
    // P1625: the day of another death, everyone who could go went (the doors share them).
    std::printf("      con otra muerte ese día: %lld puertas con menos de 3; quien podía ir y no fue a ninguna: %lld (0)\n",
                static_cast<long long>(small_shared), static_cast<long long>(shared_left));
    std::snprintf(buffer, sizeof buffer, "en la reunión alguien en cama, de vigía o en su propio duelo: %lld (0)", static_cast<long long>(wrong));
    line("J2", wrong == 0, buffer);
    std::snprintf(buffer, sizeof buffer,
                  "la primera mañana, de la casa con edad de trabajo y sin cama ni herida, no en «duelo» fuera: %lld de %lld (0); "
                  "con las criaturas de su casa (P1626): %lld (<= 1 de 1 000)",
                  static_cast<long long>(rite_missing - rite_children), static_cast<long long>(rite_people), static_cast<long long>(rite_children));
    line("D4", rite_missing == rite_children && rite_children * 1000 <= rite_people, buffer);
    std::snprintf(buffer, sizeof buffer, "franjas de duelo con algo hecho a la vez (hilar…): %lld de %lld (0)",
                  static_cast<long long>(mourning_extra), static_cast<long long>(mourning_slots));
    line("D5", mourning_extra == 0, buffer);
    std::snprintf(buffer, sizeof buffer, "el día de la muerte, en la casa del muerto, «cuidar» sin criatura viva a cargo ni nadie en cama: %lld de %lld (0)",
                  static_cast<long long>(death_care_idle), static_cast<long long>(death_care));
    line("D8", death_care_idle == 0, buffer);
    std::printf("  P1548: %lld nacimientos; con parientes en casa la velada siguiente %lld (%.0f %%), %.1f de media en esas\n",
                static_cast<long long>(births), static_cast<long long>(visited),
                births > 0 ? 100.0 * static_cast<double>(visited) / static_cast<double>(births) : 0.0,
                visited > 0 ? static_cast<double>(visitors) / static_cast<double>(visited) : 0.0);
    std::printf("  D2 y J3: galsim_food_criteria (C1-C9) y galsim_build_criteria (K1-K11) como antes del duelo.\n");
    return check && !ok ? 1 : 0;
}

}  // namespace

int main(int argc, char** argv) {
    std::string data_dir = GALSIM_DATA_DIR;
    int seeds = 0;  // 20, or 50 with --duelo
    bool check = false;
    bool children = false;
    bool mourning = false;
    int years = 10;
    bool minding = true;
    for (int i = 1; i < argc; ++i) {
        const std::string_view arg = argv[i];
        if (arg == "--semillas" && i + 1 < argc) {
            seeds = std::atoi(argv[++i]);
        } else if (arg == "--datos" && i + 1 < argc) {
            data_dir = argv[++i];
        } else if (arg == "--comprobar") {
            check = true;
        } else if (arg == "--ninos") {
            children = true;
        } else if (arg == "--duelo") {
            mourning = true;
        } else if (arg == "--anios" && i + 1 < argc) {
            years = std::max(1, std::atoi(argv[++i]));
        } else if (arg == "--sin-p505") {
            minding = false;  // the agenda as before P505, to compare
        } else {
            std::fprintf(stderr, "uso: galsim_agenda_criteria [--semillas N] [--datos carpeta] [--comprobar] [--ninos] [--duelo [--anios N]]\n");
            return 2;
        }
    }
    if (seeds < 1) seeds = mourning ? 50 : 20;
    if (children) return children_criteria(data_dir, seeds, check);
    if (mourning) return mourning_criteria(data_dir, seeds, years, check);

    Share men_grind, men_mind, men_cook, women_grind, carry_60, carry_70, afternoon_carry, july_reap, build;
    Share feast_herding;  // per settlement and feast day: herders >= one per 6 houses
    for (int seed = 1; seed <= seeds; ++seed) {
        FoundingSetup setup = create_founding(static_cast<std::uint64_t>(seed), from_bce(300), data_dir);
        if (!setup) {
            std::fprintf(stderr, "semilla %d: %s\n", seed, setup.error.c_str());
            return 2;
        }
        World& world = *setup.world;
        setup.agenda->set_minding(minding);
        const AgendaSystem& agenda = *setup.agenda;
        const AgendaData& data = agenda.data();
        const int grind = code_of(data, "moler");
        const int care = code_of(data, "cuidar");
        const int carry = code_of(data, "acarrear");
        const int herd = code_of(data, "pastorear");
        const int reap = code_of(data, "segar_trillar");
        const int construct = code_of(data, "construir");
        for (int day = 0; day < kDaysPerYear; ++day) {
            world.step_days(1);
            const std::int32_t day_of_year = world.date().day_of_year;
            const std::int32_t month = month_of(day_of_year);
            bool feast = false;
            for (const Feast& f : data.feasts) feast = feast || (f.month == month && f.day == day_of_month(day_of_year));
            const std::int64_t today = world.days_elapsed();
            std::map<SettlementId, std::map<PersonId, bool>> houses;  // settlement -> household -> seen
            std::map<SettlementId, std::int64_t> herders;
            for (const PersonId id : world.people().living()) {
                const Person& p = world.people().all()[id - 1];
                if (p.home == kNoSettlement || agenda.plan(id, 0) == nullptr) continue;
                houses[p.home][agenda.household_of(id)] = true;
                const std::int64_t age = People::age_years(p, today);
                if (age < data.params.work_age) continue;
                const SlotPlan& morning = *agenda.plan(id, 0);
                const SlotPlan& afternoon = *agenda.plan(id, 1);
                const SlotPlan& evening = *agenda.plan(id, 2);
                if (morning.activity == herd) ++herders[p.home];
                if (feast) continue;
                const bool adult = age >= 16 && age < 60;
                if (adult && p.sex == Sex::Male) {
                    men_grind.add(morning.activity == grind);
                    men_mind.add(morning.activity == care);
                    men_cook.add(evening.activity == care);
                }
                if (adult && p.sex == Sex::Female) women_grind.add(morning.activity == grind);
                if (age >= 60) {
                    carry_60.add(morning.activity == carry);
                    carry_60.add(afternoon.activity == carry);
                }
                if (age >= 70) {
                    carry_70.add(morning.activity == carry);
                    carry_70.add(afternoon.activity == carry);
                }
                afternoon_carry.add(afternoon.activity == carry);
                if (adult && month == 6) july_reap.add(afternoon.activity == reap);
                if (adult && p.home == setup.founded && month >= 3 && month <= 5) {
                    build.add(morning.activity == construct);
                    build.add(afternoon.activity == construct);
                }
            }
            if (!feast) continue;
            for (const auto& [settlement, households] : houses) {
                const auto needed = (static_cast<std::int64_t>(households.size()) + 5) / 6;
                feast_herding.add(herders[settlement] >= needed);
            }
        }
    }

    const std::vector<Criterion> criteria = {
        {"Hombres de 16 a 59: mananas moliendo", &men_grind, 5, true},
        {"Hombres de 16 a 59: mananas cuidando", &men_mind, 5, true},
        {"Hombres de 16 a 59: veladas cocinando", &men_cook, 10, true},
        {"Mujeres de 16 a 59: mananas moliendo", &women_grind, 60, true},
        {"Desde 60: franjas de dia acarreando", &carry_60, 15, true},
        {"Desde 70: franjas de dia acarreando", &carry_70, 5, true},
        {"Desde 6: tardes acarreando (ano)", &afternoon_carry, 25, true},
        {"16 a 59: tardes de julio segando o trillando", &july_reap, 50, false},
        {"Castrolandin, abril a junio, 16 a 59: construyendo", &build, 24.5, false},  // 25 until P539
        {"Fiestas: castros con un pastor por cada 6 casas", &feast_herding, 100, false},
    };
    int failed = 0;
    std::printf("Criterios de la agenda (%d semillas, un ano desde la salida)\n", seeds);
    for (const Criterion& c : criteria) {
        const bool ok = c.met();
        if (!ok) ++failed;
        std::printf("  %-52s %6.1f %%  (%s %g %%)  %s\n", c.text, c.share->percent(), c.at_most ? "<=" : ">=", c.limit,
                    ok ? "cumple" : "NO CUMPLE");
    }
    return check && failed > 0 ? 1 : 0;
}
