#include <doctest.h>

#include <algorithm>
#include <cstddef>
#include <optional>
#include <span>
#include <string>
#include <vector>

#include "galsim/agenda.hpp"
#include "galsim/calendar.hpp"
#include "galsim/event_kinds.hpp"
#include "galsim/food.hpp"
#include "galsim/scenario.hpp"
#include "galsim/zones.hpp"

using namespace galsim;
using namespace galsim::zone_code;

namespace {

const std::string kDataDir = GALSIM_DATA_DIR;

FoundingSetup founding(std::uint64_t seed, bool zones_on = false) {
    FoundingOptions options;
    options.zones = zones_on;
    FoundingSetup setup = create_founding(seed, from_bce(300), kDataDir, options);
    REQUIRE_MESSAGE(setup, setup.error);
    REQUIRE(setup.zones != nullptr);
    return setup;
}

void submit_all(World& world, const std::vector<OrderRequest>& orders) {
    for (const OrderRequest& r : orders) REQUIRE(world.submit_order(r) != kNoOrder);
}

// The adults of the player's castro, in id order.
std::vector<PersonId> adults(const World& world, SettlementId castro, std::int64_t min_age = 16) {
    std::vector<PersonId> out;
    for (const PersonId id : world.people().living()) {
        const Person& p = world.people().all()[id - 1];
        if (p.home == castro && People::age_years(p, world.days_elapsed()) >= min_age) out.push_back(id);
    }
    return out;
}

// A game with the help's zones on day 1 and a few errands later.
void play_with_zones(FoundingSetup& setup, std::int64_t days) {
    World& world = *setup.world;
    submit_all(world, setup.zones->suggested(world, setup.founded, world.days_elapsed() + 1));
    const std::vector<PersonId> men = adults(world, setup.founded, 20);
    REQUIRE(men.size() >= 3);
    OrderRequest errand;
    errand.kind = order_kind::kErrand;
    errand.day = world.days_elapsed() + 3;
    errand.target = men[0];
    errand.params = {kErrandHunt, 4 /* bosque */, 3, 0};
    REQUIRE(world.submit_order(errand) != kNoOrder);
    errand.target = men[1];
    errand.params = {kExplore, 6 /* fuera */, 2, 0};
    REQUIRE(world.submit_order(errand) != kNoOrder);
    world.step_days(days);
}

std::size_t count_events(const World& world, std::uint32_t kind) {
    std::size_t n = 0;
    for (const Event& e : world.events().between(0, world.days_elapsed())) n += e.kind == kind ? 1 : 0;
    return n;
}

}  // namespace

TEST_CASE("Zones: the data loads and the core mirrors the validator's main rules") {
    const FarmingLoadResult farming = load_farming(kDataDir);
    REQUIRE(farming);
    const AgendaLoadResult agenda = load_agenda(kDataDir + "/actividades.json", *farming.data);
    REQUIRE(agenda);
    const ZonesLoadResult zones = load_zones(kDataDir + "/zonas.json", *agenda.data);
    REQUIRE_MESSAGE(zones, zones.error);
    const ZonesData& d = *zones.data;
    CHECK(d.kinds.size() == kKinds);
    CHECK(d.errands.size() == kErrands);
    CHECK(d.kinds[kField].command == kHouse);
    // One kind per (activity, place): hunting in the wood, fishing in the river.
    const AgendaData& a = *agenda.data;
    const auto act = [&](const char* id) {
        return static_cast<std::uint8_t>(a.find_activity(id) - a.activities.data());
    };
    const auto place = [&](const char* id) { return static_cast<std::uint8_t>(a.find_place(id) - a.places.data()); };
    CHECK(d.kind_for(act("cazar_pescar"), place("bosque")) == kHunt);
    CHECK(d.kind_for(act("cazar_pescar"), place("rio_fuente")) == kFish);
    CHECK(d.kind_for(act("acarrear"), place("rio_fuente")) == kNoKind);  // water is not a zone
    CHECK(d.kind_for(act("acarrear"), place("bosque")) == kWood);
}

TEST_CASE("Zones: without zone orders the system stays off and out of the hash") {
    FoundingSetup setup = founding(42);
    setup.world->step_days(60);
    CHECK_FALSE(setup.zones->has_state());
    CHECK(setup.zones->zones().empty());
    CHECK_FALSE(setup.zones->enabled_for(setup.founded));
    const FoodLedger* ledger = setup.food->ledger(setup.founded);
    REQUIRE(ledger != nullptr);
    CHECK(ledger->wild == 0);
}

TEST_CASE("Zones: same seed and orders give the same world; save, load and continue is identical") {
    FoundingSetup a = founding(7);
    FoundingSetup b = founding(7);
    play_with_zones(a, 120);
    play_with_zones(b, 120);
    CHECK(a.zones->has_state());
    CHECK(a.world->state_hash() == b.world->state_hash());
    CHECK(a.zones->state_hash() == b.zones->state_hash());

    // Saved at day 120, loaded into a world built with another seed, 200 more days.
    const std::vector<std::byte> save = a.world->save();
    WorldConfig config;
    config.seed = 999;
    config.start_year = from_bce(250);
    World loaded(config);
    const CastroSetup systems = setup_castro(loaded, 0, kDataDir);
    REQUIRE_MESSAGE(systems, systems.error);
    REQUIRE(loaded.load(save));
    CHECK(loaded.state_hash() == a.world->state_hash());
    a.world->step_days(200);
    loaded.step_days(200);
    CHECK(loaded.state_hash() == a.world->state_hash());
    CHECK(systems.zones->state_hash() == a.zones->state_hash());
}

TEST_CASE("Zones: an errand takes a person away all day and brings back what they got") {
    FoundingSetup setup = founding(11);
    World& world = *setup.world;
    const AgendaData& ad = setup.agenda->data();
    const auto wood = static_cast<std::uint8_t>(ad.find_place("bosque") - ad.places.data());
    const auto hunt = static_cast<std::uint8_t>(ad.find_activity("cazar_pescar") - ad.activities.data());
    // Ask the adults one by one (a day each) until one says yes.
    std::optional<PersonId> going;
    for (const PersonId id : adults(world, setup.founded, 18)) {
        OrderRequest r;
        r.kind = order_kind::kErrand;
        r.day = world.days_elapsed() + 1;
        r.target = id;
        r.params = {kErrandHunt, wood, 3, 0};
        REQUIRE(world.submit_order(r) != kNoOrder);
        world.step_days(1);
        const std::span<const Event> today = world.events().between(world.days_elapsed(), world.days_elapsed());
        const auto answer = std::find_if(today.begin(), today.end(), [&](const Event& e) {
            return e.kind == event_kind::kErrandAnswer && e.subject == id;
        });
        REQUIRE(answer != today.end());
        if ((answer->value & 0xFF) == kYes) {
            going = id;
            break;
        }
        CHECK(((answer->value >> 8) & 0xFF) != kOk);  // a "no" or a "later" says why
    }
    REQUIRE(going.has_value());
    // Away today: hunting in the wood all day, evening there too, no fixed task of the house.
    for (std::size_t s = 0; s < 2; ++s) {
        const SlotPlan* plan = setup.agenda->plan(*going, s);
        REQUIRE(plan != nullptr);
        CHECK(plan->activity == hunt);
        CHECK(plan->place == wood);
    }
    CHECK(setup.agenda->plan(*going, agenda_code::kEvening)->place == wood);
    CHECK(setup.zones->away(*going, world.days_elapsed()));
    const std::int64_t wild_before = setup.food->ledger(setup.founded)->wild;
    world.step_days(3);
    bool back = false;
    for (const Event& e : world.events().between(0, world.days_elapsed())) {
        if (e.kind != event_kind::kErrandBack || e.subject != *going) continue;
        back = true;
        const auto how = static_cast<std::uint8_t>(e.value % 4);
        CHECK((how == kBackDone || how == kBackIll));
        if (how == kBackDone) {
            CHECK(e.value / 4 > 0);                      // brought some kcal
            CHECK((e.object >> 16) != 0xFFFF);           // and one line of what was seen
        }
    }
    CHECK(back);
    CHECK_FALSE(setup.zones->away(*going, world.days_elapsed()));
    CHECK(setup.food->ledger(setup.founded)->wild > wild_before);
}

TEST_CASE("Zones: a direct zone sends the people it asks, or says why not; the food gets exactly the kcal") {
    FoundingSetup setup = founding(23);
    World& world = *setup.world;
    play_with_zones(setup, 365);
    std::size_t asked = 0;
    std::size_t sent = 0;
    for (const Zone& z : setup.zones->zones()) {
        for (std::size_t s = 0; s < 2; ++s) {
            CHECK(z.got[s] <= z.asked[s]);
            if (z.got[s] < z.asked[s]) CHECK(z.why[s] != kWhyOk);
            asked += z.asked[s];
            sent += z.got[s];
        }
        if (setup.zones->data().kinds[z.kind].unit != kDays) CHECK(z.season_slots >= 0);
    }
    CHECK(asked > 0);
    MESSAGE("zones today: " << sent << " sent of " << asked << " asked");
    // Every kcal handed to the food is in the ledger: brought - still pending,
    // plus the acorns that did not fit in a full store (P592), eaten as wild food.
    const CastroZones* c = setup.zones->castro(setup.founded);
    REQUIRE(c != nullptr);
    std::int64_t pending = 0;
    for (const PersonId id : world.people().living()) pending += setup.zones->delivered_kcal(id);
    const std::int64_t wild = setup.food->ledger(setup.founded)->wild;
    CHECK(wild > 0);
    CHECK(wild <= c->kcal_brought - pending + c->acorn_kcal);
    CHECK(c->kcal_brought - pending - wild <= c->kcal_brought / 100);  // only what the dead or the departed left
    CHECK(count_events(world, event_kind::kZoneMarked) >= 6);
    CHECK(count_events(world, event_kind::kZoneOffered) >= 1);
}

TEST_CASE("Zones: bad zone and errand orders are rejected with a reason") {
    FoundingSetup setup = founding(5);
    World& world = *setup.world;
    const std::int64_t day = world.days_elapsed() + 1;
    const auto send = [&](std::uint32_t kind, std::uint32_t target, std::array<std::int64_t, 4> p) {
        OrderRequest r;
        r.kind = kind;
        r.day = day;
        r.target = target;
        r.params = p;
        return world.submit_order(r);
    };
    const OrderId bad_kind = send(order_kind::kZoneMark, setup.founded, {9, 0, 0, 0});
    const OrderId wrong_site = send(order_kind::kZoneMark, setup.founded, {kFish, 0 /* el agra */, 0, 0});
    const OrderId no_zone = send(order_kind::kZoneRemove, 77, {0, 0, 0, 0});
    const OrderId long_errand = send(order_kind::kErrand, adults(world, setup.founded)[0], {kExplore, 6, 99, 0});
    world.step_days(1);
    for (const OrderId id : {bad_kind, wrong_site, no_zone, long_errand}) {
        const Order* o = world.orders().find(id);
        REQUIRE(o != nullptr);
        CHECK(o->status == OrderStatus::kRejected);
    }
    CHECK_FALSE(setup.zones->has_state());  // nothing valid: still off
}

TEST_CASE("Zones: what the organiser knows comes true, near fields are taken and the quota is not 'se resiente' (P514, P515, P518)") {
    FoundingSetup setup = founding(23);
    World& world = *setup.world;
    const AgendaData& ad = setup.agenda->data();
    const auto wood = static_cast<std::uint8_t>(ad.find_place("bosque") - ad.places.data());
    // Someone already away: everyone sees it before asking (P518), and the answer agrees.
    std::optional<PersonId> away;
    for (const PersonId id : adults(world, setup.founded, 18)) {
        if (setup.zones->foreseen_no(world, id, kErrandHunt, wood) != kOk) continue;
        OrderRequest r;
        r.kind = order_kind::kErrand;
        r.day = world.days_elapsed() + 1;
        r.target = id;
        r.params = {kErrandHunt, wood, 5, 0};
        REQUIRE(world.submit_order(r) != kNoOrder);
        world.step_days(1);
        if (setup.zones->errand_today(id, world.days_elapsed()) != nullptr) {
            away = id;
            break;
        }
    }
    REQUIRE(away.has_value());
    CHECK(setup.zones->foreseen_no(world, *away, kExplore, wood) == kAlreadyOut);
    // Fields near the castro (at most minutos_campo_lejos) are never turned down by the draw (P514).
    const std::vector<OrderRequest> layout = setup.zones->suggested(world, setup.founded, world.days_elapsed() + 1);
    submit_all(world, layout);
    world.step_days(1);
    std::size_t offers = 0;
    for (const Event& e : world.events().between(world.days_elapsed(), world.days_elapsed())) {
        if (e.kind != event_kind::kZoneOffered) continue;
        const Zone* z = setup.zones->zone(e.subject);
        REQUIRE(z != nullptr);
        ++offers;
        const std::uint8_t reason = static_cast<std::uint8_t>((e.value >> 8) & 0xFF);
        if (setup.zones->data().sites[z->site].minutes <= setup.zones->data().params.field_far_minutes) {
            CHECK(reason != kRather);
            CHECK(reason != kFar);
        }
    }
    CHECK(offers > 0);
    // A year on: a stock zone that took its quota says so, not "se resiente", while the stock is fine (P515).
    world.step_days(365);
    for (const Zone& z : setup.zones->zones()) {
        const ZoneKind& k = setup.zones->data().kinds[z.kind];
        if (k.model != kLogistic || !z.open) continue;
        const ZoneSite& site = setup.zones->data().sites[z.site];
        const Fixed cap = site.hectares * k.stock_per_ha * site.quality;
        if (z.word == kStrained) CHECK(z.stock < cap * k.strained_share);
    }
}

TEST_CASE("Zones: the help spreads fields as they fit, picks the best site with room within 30 min (P545), and quotas and errands follow the season (QA)") {
    FoundingSetup setup = founding(5);
    World& world = *setup.world;
    const ZonesData& d = setup.zones->data();
    const auto site_of = [&](const char* id) {
        for (std::size_t s = 0; s < d.sites.size(); ++s) {
            if (d.sites[s].id == id) return static_cast<std::int64_t>(s);
        }
        FAIL("no site " << id);
        return std::int64_t{-1};
    };
    // Fields: never more on a site than fit (hectareas_campo_casa); the rest go further out.
    const std::vector<OrderRequest> layout = setup.zones->suggested(world, setup.founded, world.days_elapsed() + 1);
    std::vector<std::int32_t> fields(d.sites.size(), 0);
    for (const OrderRequest& r : layout) {
        if (r.params[0] == kField) ++fields[static_cast<std::size_t>(r.params[1])];
        if (r.params[0] == kWood) CHECK(r.params[1] == site_of("robledal_valle"));  // P545: the best within 30 min
        if (r.params[0] == kHunt) CHECK(r.params[1] == site_of("collado"));           // 15 ha is no hunting ground
        if (r.params[0] == kFish) CHECK(r.params[1] == site_of("vado"));
    }
    std::int32_t total = 0;
    for (std::size_t s = 0; s < d.sites.size(); ++s) {
        CHECK(fields[s] <= setup.zones->fields_fit(static_cast<std::uint8_t>(s)));
        total += fields[s];
    }
    CHECK(total > setup.zones->fields_fit(static_cast<std::uint8_t>(site_of("agra_de_abajo"))));
    submit_all(world, layout);
    world.step_days(1);
    // One more field where none fits is turned down.
    const auto agra = static_cast<std::uint8_t>(site_of("agra_de_abajo"));
    REQUIRE(setup.zones->fields_on(setup.founded, agra) == setup.zones->fields_fit(agra));
    OrderRequest extra;
    extra.kind = order_kind::kZoneMark;
    extra.day = world.days_elapsed() + 1;
    extra.target = setup.founded;
    extra.params = {kField, agra, 0, 0};
    const OrderId extra_id = world.submit_order(extra);
    REQUIRE(extra_id != kNoOrder);
    world.step_days(1);
    CHECK(world.orders().find(extra_id)->status == OrderStatus::kRejected);
    CHECK(setup.zones->fields_on(setup.founded, agra) == setup.zones->fields_fit(agra));
    // June: nobody goes hunting on an errand (out of its months), but the river is still fished (Iria).
    while (month_of(world.date().day_of_year) != 5) world.step_days(1);
    const AgendaData& ad = setup.agenda->data();
    const auto wood_place = static_cast<std::uint8_t>(ad.find_place("bosque") - ad.places.data());
    const auto river = static_cast<std::uint8_t>(ad.find_place("rio_fuente") - ad.places.data());
    bool checked = false;
    for (const PersonId id : adults(world, setup.founded, 20)) {
        if (setup.zones->foreseen_no(world, id, kErrandFish, river) != kOk) continue;
        CHECK(setup.zones->foreseen_no(world, id, kErrandHunt, wood_place) == kOutOfSeason);
        checked = true;
        break;
    }
    CHECK(checked);
    // The fishing quota counts its season: what was taken over the summer starts again in November.
    while (month_of(world.date().day_of_year) != 9 || day_of_month(world.date().day_of_year) != 31) world.step_days(1);
    const auto fish_taken = [&] {
        Fixed sum = setup.zones->castro(setup.founded)->year_taken[kFish];
        for (const Zone& z : setup.zones->zones()) sum += z.open && z.kind == kFish ? z.year_taken : Fixed::zero();
        return sum;
    };
    const Fixed before = fish_taken();
    world.step_days(1);
    REQUIRE(month_of(world.date().day_of_year) == 10);
    CHECK(before > Fixed::zero());
    CHECK(fish_taken() < before);
}

TEST_CASE("Woodpile (P510): short, people go for wood; empty, poor fire; no fire only with a storm or without arms; save and load") {
    FoundingSetup a = founding(1003, true);
    FoundingSetup b = founding(1003, true);
    const SettlementId castro = a.founded;
    const CastroZones* start = a.zones->castro(castro);
    REQUIRE(start != nullptr);
    // The woodpile starts with lena_inicial_dias of the month's use.
    CHECK(start->houses > 0);
    CHECK(a.zones->wood_days(castro, month_of(a.world->date().day_of_year)) >= a.zones->data().params.wood_start_days - 1);
    std::int64_t runs = 0;
    std::int64_t poor = 0;
    std::int64_t none = 0;
    std::vector<std::byte> save;
    std::int64_t saved_day = -1;
    std::size_t seen = a.world->events().events().size();
    for (int d = 0; d < 400; ++d) {
        const std::int32_t month = month_of(a.world->date().day_of_year);
        const std::int32_t wanted = a.zones->wood_runners_wanted(castro, month);
        a.world->step_days(1);
        b.world->step_days(1);
        // The agenda sends no more than wanted on their own, one a house at most.
        const std::span<const PersonId> runners = a.agenda->wood_runners();
        CHECK(static_cast<std::int32_t>(runners.size()) <= std::max(0, wanted));
        std::vector<PersonId> houses;
        for (const PersonId id : runners) houses.push_back(a.agenda->household_of(id));
        std::sort(houses.begin(), houses.end());
        CHECK(std::adjacent_find(houses.begin(), houses.end()) == houses.end());
        const CastroZones* c = a.zones->castro(castro);
        REQUIRE(c != nullptr);
        CHECK(c->wood >= Fixed::zero());
        // The hearths: only when the woodpile is empty, and as the needs read them.
        if (!c->hearths.empty()) CHECK(c->wood == Fixed::zero());
        for (const auto& [house, level] : c->hearths) CHECK(a.zones->hearth(castro, house) == level);
        const std::span<const Event> events = a.world->events().events();
        for (; seen < events.size(); ++seen) {
            const Event& e = events[seen];
            if (e.kind != event_kind::kFirewood) continue;
            const auto what = e.value & 0xFF;
            if (what == kWoodRun) {
                ++runs;
                CHECK(std::binary_search(runners.begin(), runners.end(), e.subject));
            } else if (what == kWoodPoor) {
                ++poor;
            } else {
                REQUIRE(what == kWoodNone);
                ++none;
                const auto cause = (e.value >> 8) & 0xFF;
                CHECK((cause == kNoFireStorm || cause == kNoFireNoArms));
            }
        }
        if (saved_day < 0 && !c->hearths.empty()) {
            save = a.world->save();
            saved_day = a.world->days_elapsed();
        }
    }
    MESSAGE("400 days without zones: " << runs << " afternoons going for wood, " << poor << " house-nights of poor fire, "
                                       << none << " without fire");
    CHECK(runs > 0);
    CHECK(poor > 0);
    CHECK(none <= poor);
    CHECK(a.world->state_hash() == b.world->state_hash());
    // Saved with some house on poor fire, loaded into another world, the same.
    REQUIRE(saved_day >= 0);
    WorldConfig config;
    config.seed = 999;
    config.start_year = from_bce(250);
    World loaded(config);
    const CastroSetup systems = setup_castro(loaded, 0, kDataDir);
    REQUIRE_MESSAGE(systems, systems.error);
    REQUIRE(loaded.load(save));
    FoundingSetup again = founding(1003, true);
    again.world->step_days(saved_day - again.world->days_elapsed());
    CHECK(loaded.state_hash() == again.world->state_hash());
    loaded.step_days(60);
    again.world->step_days(60);
    CHECK(loaded.state_hash() == again.world->state_hash());
    CHECK(systems.zones->state_hash() == again.zones->state_hash());
}

TEST_CASE("P1403: with no work asking, the pile stops at what the dearest work of the epoch asks, at least monton_sobra_cargas") {
    FoundingSetup a = founding(42, true);
    const SettlementId castro = a.founded;
    // The hut at its largest diameter (5.5 m): 150 baskets of wall x 5.5/4 and
    // 40 of floor x (5.5/4)^2, about 282 loads; the floor of 100 is below it.
    const Fixed dearest = a.zones->pile_dearest(a.world->date().year);
    CHECK(dearest > Fixed::from_int(270));
    CHECK(dearest < Fixed::from_int(295));
    // Out of every epoch of the works: nothing.
    CHECK(a.zones->pile_dearest(from_bce(5000)) == Fixed::zero());
    const Fixed asked = a.zones->pile_asked(castro);
    const Fixed floor = Fixed::from_int(a.zones->data().params.pile_plenty_loads);
    if (asked > Fixed::zero()) {
        CHECK(a.zones->pile_line(castro) == asked + floor);
    } else {
        CHECK(a.zones->pile_line(castro) == dearest);
    }
}

TEST_CASE("Stores that stop (P1306, P1352): over the line nobody goes, below 80 % they come back; save and load") {
    FoundingSetup a = founding(42, true);
    const SettlementId castro = a.founded;
    World& world = *a.world;
    submit_all(world, a.zones->suggested(world, castro, world.days_elapsed() + 1));
    world.step_days(3);
    const Zone* stone = nullptr;
    for (const Zone& z : a.zones->zones()) {
        if (z.open && z.settlement == castro && z.kind == kStone) stone = &z;
    }
    REQUIRE(stone != nullptr);
    const ZoneId stone_id = stone->id;
    CHECK_FALSE(a.zones->plenty(castro, kStone));
    // Over the line (what the works ask + monton_sobra_cargas): the bit is set at the end of the day.
    const Fixed line = a.zones->pile_line(castro);
    CHECK(line >= Fixed::from_int(a.zones->data().params.pile_plenty_loads));
    REQUIRE(a.zones->add_pile_for_test(castro, line + Fixed::from_int(400)));
    world.step_days(1);
    CHECK(a.zones->plenty(castro, kStone));
    CHECK(count_events(world, event_kind::kStockpile) == 1);
    // The next days nobody works the stone zone, and it says why.
    for (int d = 0; d < 5; ++d) {
        world.step_days(1);
        const Zone* z = a.zones->zone(stone_id);
        REQUIRE(z != nullptr);
        CHECK(a.zones->limit(*z) == kWhyPlenty);
        for (const PersonId id : world.people().living()) {
            for (std::size_t s = 0; s < 2; ++s) CHECK(a.zones->worked_zone(id, s) != stone_id);
        }
    }
    // Saved with the bit on, loaded into another world: the same, and the same 200 days after.
    const std::vector<std::byte> save = world.save();
    WorldConfig config;
    config.seed = 999;
    config.start_year = from_bce(250);
    World loaded(config);
    const CastroSetup systems = setup_castro(loaded, 0, kDataDir);
    REQUIRE_MESSAGE(systems, systems.error);
    REQUIRE(loaded.load(save));
    CHECK(systems.zones->plenty(castro, kStone));
    CHECK(loaded.state_hash() == world.state_hash());
    world.step_days(30);
    loaded.step_days(30);
    CHECK(loaded.state_hash() == world.state_hash());
    // Below acopio_vuelve_pct of the line the zone takes people again (one more event).
    REQUIRE(a.zones->add_pile_for_test(castro, Fixed::from_int(-1000000)));
    world.step_days(1);
    CHECK_FALSE(a.zones->plenty(castro, kStone));
    CHECK(count_events(world, event_kind::kStockpile) == 2);
}
