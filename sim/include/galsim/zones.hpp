#pragma once

// Work zones and errands of El común (design modos-de-juego.md §7.5-§7.6,
// decisions 0052 §8 and 0054 §2; ADR 0055).
//
// A zone is a piece of one of the agenda's places (campos, pasto_monte,
// bosque, rio_fuente, barrero) marked on a named site of the valley
// (data/zonas.json, "sitio"): a kind (field, pasture, firewood, hunting,
// fishing, gathering, stone and clay), a walk in minutes, a size, a quality,
// a house (fields only) and a state. Until the core has terrain (M2), sites
// are a short list in data.
//
// What makes the work "more effective":
//  - the work is organised without asking every day: a common zone ("mando
//    directo") asks the agenda for N people a slot in its season, taken from
//    the houses with more free hands and fewer turns given this season; a
//    field is offered to a house, which says yes or no (the mixed command of
//    0054 §2, provisional until Roi designs it), and then one of the house
//    goes to it each morning of the field months;
//  - a near zone wastes less walking: the effective minutes of a slot are its
//    minutes minus the walk there and back (the walk is paid once when the
//    morning and the afternoon are in the same place);
//  - each zone tells what it yields a season (a range), who goes and why
//    nobody goes ("En la siega no sobra nadie");
//  - real limits: a firewood zone is cleared and grows back slowly; hunting
//    and fishing take from a stock with logistic growth, with a prudent quota
//    a year said in words ("el monte aguanta" / "se resiente") and seasons.
//
// Errands (§7.6): a person, a place, what to do (explore, hunt, fish, gather,
// fetch stone, keep watch) and days. The answer, like the help of order 603:
// yes, "yes, but later" (after the harvest) or no, with a reason. While away
// the house has one pair of arms less (the agenda plans the errand first);
// on the way back the person brings what they got and one line of what they
// saw (the fog of the map waits for the terrain).
//
// Who writes what: nobody writes in another system. The agenda reads the
// zones and the errands at the start of the day (set_zones) and plans; the
// zones read today's plan after everyone (the system is registered last) and
// count; the food reads, the next day, the kcal brought (delivered_kcal) into
// the house of whoever brought them (ledger "wild").
//
// Off and stateless until the first zone or errand order reaches a castro
// (or FoundingOptions::zones): worlds without zones keep their hashes and
// saves without the block still load (ADR 0026 pattern). Once on in a castro,
// all its hunting, fishing, gathering, firewood and stone work is counted,
// in a zone or "where it falls" (the place's defaults, farther and worse).
//
// Determinism: draws from the world's streams keyed by (purpose, zone or
// person, day); zones in id order, people in id order. Integers and Fixed.

#include <array>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "galsim/agenda.hpp"
#include "galsim/fixed.hpp"
#include "galsim/json.hpp"
#include "galsim/orders.hpp"
#include "galsim/people.hpp"
#include "galsim/weather.hpp"
#include "galsim/world.hpp"

namespace galsim {

class AssemblySystem;
class ConstructionSystem;
class DemographySystem;
class FoodSystem;
class NeedsSystem;
class PrestigeSystem;
class SkillsSystem;

using ZoneId = std::uint32_t;
inline constexpr ZoneId kNoZone = 0;

namespace zone_code {
// Kinds of zone (fixed codes of data/zonas.json, "tipo_zona").
inline constexpr std::uint8_t kField = 0;
inline constexpr std::uint8_t kPasture = 1;
inline constexpr std::uint8_t kWood = 2;
inline constexpr std::uint8_t kHunt = 3;
inline constexpr std::uint8_t kFish = 4;
inline constexpr std::uint8_t kGather = 5;
inline constexpr std::uint8_t kStone = 6;
inline constexpr std::size_t kKinds = 7;
inline constexpr std::uint8_t kNoKind = 0xFF;
// Errands (fixed codes, "encargo").
inline constexpr std::uint8_t kExplore = 0;
inline constexpr std::uint8_t kErrandHunt = 1;
inline constexpr std::uint8_t kErrandFish = 2;
inline constexpr std::uint8_t kErrandGather = 3;
inline constexpr std::uint8_t kErrandStone = 4;
inline constexpr std::uint8_t kWatch = 5;
inline constexpr std::size_t kErrands = 6;
// Units of what a zone yields.
inline constexpr std::uint8_t kKcal = 0;
inline constexpr std::uint8_t kLoads = 1;   // cargas (a load on the back, about 25 kg)
inline constexpr std::int32_t kLoadKg = 25;  // the kg of a load (construction's materials from the pile, P511)
inline constexpr std::uint8_t kDays = 2;    // only work (fields, pasture)
// Who orders the work (0054 §2, mixed command; provisional).
inline constexpr std::uint8_t kDirect = 0;  // the common zones: the agenda sends people
inline constexpr std::uint8_t kHouse = 1;   // a field: offered to a house, which accepts or not
// Stock models.
inline constexpr std::uint8_t kNoStock = 0;
inline constexpr std::uint8_t kLogistic = 1;  // hunting, fishing (r·S·(1-(S/K)^2))
inline constexpr std::uint8_t kRegrowth = 2;  // firewood (a share of K a year, up to K)
// Why fewer people than asked went to a zone in a slot (ZoneSlotDay::why).
inline constexpr std::uint8_t kWhyOk = 0;
inline constexpr std::uint8_t kWhySeason = 1;     // out of its season
inline constexpr std::uint8_t kWhyBusy = 2;       // everyone free is on a protected task (busy_activity)
inline constexpr std::uint8_t kWhyNobody = 3;     // nobody able and free
inline constexpr std::uint8_t kWhyQuota = 4;      // the prudent quota of the year is taken
inline constexpr std::uint8_t kWhyCleared = 5;    // the wood is cleared
inline constexpr std::uint8_t kWhyNoHouse = 6;    // a field without a house
inline constexpr std::uint8_t kWhyFeast = 7;      // a feast day
inline constexpr std::uint8_t kWhyNotAsked = 8;   // nobody asked (people = 0)
inline constexpr std::uint8_t kWhyPlenty = 9;     // the pile or the woodpile is over its line (P1306, P1352)
// Words of a stock (kZoneChanged and the view).
inline constexpr std::uint8_t kHolds = 0;     // "el monte aguanta"
inline constexpr std::uint8_t kStrained = 1;  // "se resiente"
inline constexpr std::uint8_t kCleared = 2;   // "aclarado" / "agotado"
inline constexpr std::uint8_t kQuotaDone = 3; // "ya está lo de este año": the quota is taken, the stock is fine (P515)
// Answers.
inline constexpr std::uint8_t kYes = 0;
inline constexpr std::uint8_t kLater = 1;
inline constexpr std::uint8_t kNo = 2;
inline constexpr std::uint8_t kCommanded = 3;  // said no, and the player commanded it (order 750, ADR 0062)
// Reasons of an errand's or an offer's answer (fixed: the text turns them into words).
inline constexpr std::uint8_t kOk = 0;
inline constexpr std::uint8_t kTooYoung = 1;
inline constexpr std::uint8_t kTooOld = 2;
inline constexpr std::uint8_t kIll = 3;          // in bed
inline constexpr std::uint8_t kTired = 4;        // exhausted
inline constexpr std::uint8_t kBaby = 5;         // late pregnancy or a baby
inline constexpr std::uint8_t kIllAtHome = 6;    // someone of the house in bed
inline constexpr std::uint8_t kAlreadyOut = 7;   // already on an errand
inline constexpr std::uint8_t kHouseOut = 8;     // someone of the house is already out
inline constexpr std::uint8_t kEnough = 9;       // the house gave enough days this season
inline constexpr std::uint8_t kNoArms = 10;      // without them nobody works at home
inline constexpr std::uint8_t kRather = 11;      // the draw (trust)
inline constexpr std::uint8_t kHarvest = 12;     // the harvest: later, or no if too long
inline constexpr std::uint8_t kHasField = 13;    // offer: the house already has a field zone
inline constexpr std::uint8_t kFar = 14;         // offer: the field is far
inline constexpr std::uint8_t kOutOfSeason = 15;  // errand: nothing to get there in this month
inline constexpr std::uint8_t kMourning = 16;     // the house is in mourning (P855; AgendaSystem::mourning)
// How an errand ended (kErrandBack).
inline constexpr std::uint8_t kBackDone = 0;
inline constexpr std::uint8_t kBackIll = 1;
inline constexpr std::uint8_t kBackRecalled = 2;
inline constexpr std::uint8_t kBackGone = 3;     // died or moved away
// Changes of a zone (value of kZoneChanged, low byte).
inline constexpr std::uint8_t kChangeRemoved = 1;
inline constexpr std::uint8_t kChangeOwnerGone = 2;
inline constexpr std::uint8_t kChangePeople = 3;  // | people << 8
inline constexpr std::uint8_t kChangeWord = 4;    // | word << 8
// The hearth of a house for a night (P510; read by the needs).
inline constexpr std::uint8_t kFireFull = 0;
inline constexpr std::uint8_t kFirePoor = 1;   // wet wood, gorse, heather: less warmth, smoke
inline constexpr std::uint8_t kFireNone = 2;   // no fire: very rare
// Why a house has no fire (high byte of a kHearth value).
inline constexpr std::uint8_t kNoFireStorm = 1;   // a storm kept them from bringing gorse
inline constexpr std::uint8_t kNoFireNoArms = 2;  // nobody of 12 or more and well in the house
// What a kFirewood event tells (low byte of its value).
inline constexpr std::uint8_t kWoodRun = 1;    // the woodpile is short: people go for wood (subject, object: the first two)
inline constexpr std::uint8_t kWoodPoor = 2;   // a house burns poor fire tonight (subject = the house)
inline constexpr std::uint8_t kWoodNone = 3;   // a house has no fire tonight (subject = the house; | cause << 8)
}  // namespace zone_code

struct ZoneKind {
    std::string id;
    std::string name;
    std::vector<std::string> words;           // what the player may write
    std::vector<std::uint8_t> places;         // agenda place codes
    std::vector<std::uint8_t> activities;     // agenda activity codes; the first active one is sent
    std::uint8_t command = zone_code::kDirect;
    std::uint16_t month_mask = 0;             // months the agenda sends people (0 = January)
    std::uint8_t slot_mask = 0;               // slots the agenda sends people
    std::int32_t people = 0;                  // default people a slot (a field: per house)
    std::int32_t max_people = 0;
    std::int32_t min_age = 0;
    std::uint8_t unit = zone_code::kDays;
    Fixed rate_min;                           // per effective worker-hour (unit)
    Fixed rate_max;
    std::array<Fixed, 12> month_factor{};     // 1 by default
    std::uint8_t model = zone_code::kNoStock;
    Fixed stock_per_ha;                       // K per hectare (unit)
    Fixed start_share;                        // stock / K at the start
    Fixed growth;                             // r a year (logistic) or share of K a year (regrowth)
    Fixed quota;                              // prudent share of the stock a year
    Fixed strained_share;                     // stock / K below which it "se resiente" (wood: cleared)
    Fixed useful_ha;                          // hectares a castro needs (for the suggestion)
    Fixed heads_per_ha;                       // pasture: livestock it carries
    std::uint16_t high_use_mask = 0;          // firewood: months of the high use
    Fixed use_high;                           // firewood: loads per house and day
    Fixed use_low;
    // Gathering (P512): in acorn_month_mask, a zone on an oak wood
    // (acorn_sites, bit s = site s) brings acorns to the houses' store, net of
    // all the work, x the year's factor (drawn on 1 September).
    std::vector<std::string> acorn_site_ids;  // as in the file (resolved into acorn_sites)
    std::uint32_t acorn_sites = 0;
    std::uint16_t acorn_month_mask = 0;
    Fixed acorn_rate_min;                     // kcal per effective hour
    Fixed acorn_rate_max;
    Fixed acorn_year_min;                     // the year's factor (vecería)
    Fixed acorn_year_max;
    std::int32_t acorn_max_weeks = 0;         // the store's cap, in weeks of the house
    bool acorns_at(std::uint8_t site, std::int32_t month) const noexcept {
        return site < 32 && month >= 0 && month < 12 && ((acorn_sites >> site) & 1U) != 0 &&
               ((static_cast<unsigned>(acorn_month_mask) >> month) & 1U) != 0;
    }
    bool in_season(std::int32_t month) const noexcept {
        return month >= 0 && month < 12 && ((static_cast<unsigned>(month_mask) >> month) & 1U) != 0;
    }
    // The month its season opens (0 = January): the first month of the mask
    // after one outside it; January if it is open all year. The quota counts
    // from the first day of this month (a season, not a calendar year).
    std::int32_t opening_month() const noexcept {
        for (std::int32_t m = 0; m < 12; ++m) {
            if (in_season(m) && !in_season((m + 11) % 12)) return m;
        }
        return 0;
    }
};

struct ZoneSite {
    std::string id;
    std::string name;
    std::vector<std::string> words;
    std::uint8_t place = 0;     // agenda place code
    std::int32_t minutes = 0;   // walk one way
    Fixed hectares;
    Fixed quality;
    std::uint32_t kinds = 0;    // bit k = kind k may be marked here
    // With whom it is shared or borders (ADR 0063 §12.3; Iria's table, a
    // reconstruction): bit n = neighbour code n of vecinos.json. "por_rio":
    // the border is across water (a subset of the borders).
    std::uint16_t shared_with = 0;
    std::uint16_t borders = 0;
    std::uint16_t across_river = 0;
    // The mountain (monte.md §10.7, ADR 0075; optional, defaults below): the
    // sites it borders ("linda_con", bit s = site s, symmetric), whether it
    // borders the roofs ("junto_casas"), is a slope ("ladera"), closes faster
    // ("acelera": wet meadows and mountain edges), the firebreak in metres
    // ("cortafuegos_m") and the years without work at the founding
    // ("anios_sin_trabajo", its patches).
    std::vector<std::string> border_ids;  // as in the file (resolved into border_sites)
    std::uint32_t border_sites = 0;
    bool near_houses = false;
    bool slope = false;
    bool accelerates = false;
    std::int32_t firebreak_m = 0;
    std::int32_t idle_years = 0;
};

// Where people go without a zone (by agenda place).
struct ZonePlace {
    std::uint8_t place = 0;
    std::int32_t minutes = 0;
    Fixed quality;
    Fixed hectares;             // area of the unzoned stocks
    std::vector<std::string> words;
    std::string in;             // "en el río", "por el camino" (the text)
};

struct ErrandKind {
    std::string id;
    std::string name;
    std::vector<std::string> words;
    std::uint8_t zone_kind = zone_code::kNoKind;  // what it yields like
    std::uint8_t activity = 0;
    std::uint32_t places = 0;                     // bit p = agenda place p allowed
    std::int32_t min_age = 0;
};

struct SeenLine {
    std::uint8_t place = 0;
    std::uint8_t errand = 0xFF;  // 0xFF: any errand
    std::uint32_t month_mask = 0x0FFF;  // months it is told in ("meses", optional; bit 0 = January)
    std::string text;
};

// Named parameters ("parametro"; kParameters in zones.cpp, ZONES_PARAMETERS in
// tools/validar_datos.py).
struct ZonesParams {
    std::int32_t max_zones = 24;
    std::int32_t max_errand_days = 10;
    std::int32_t errand_min_age = 14;
    std::int32_t errand_max_age = 65;
    Fixed yes_much;
    Fixed yes_enough;
    Fixed yes_little;
    Fixed yes_none;
    std::int32_t house_errand_days = 12;
    std::int32_t later_max_days = 20;
    std::int32_t far_minutes = 30;
    std::int32_t field_far_minutes = 15;
    std::int32_t zone_far_minutes = 30;  // the help's zones: at most this far (P545)
    Fixed field_far_no;
    Fixed field_ha;              // hectareas_campo_casa: what a house field takes (fields that fit a site)
    std::int32_t harvest_from = 6;  // month, 0 = January
    std::int32_t harvest_to = 7;
    // P510: the woodpile short of lena_aviso_dias days sends one person every
    // lena_reaccion_casas houses for wood in the afternoon.
    std::int32_t wood_alert_days = 7;
    std::int32_t wood_run_houses = 3;
    std::int32_t wood_start_days = 10;  // lena_inicial_dias: the woodpile when the zones start counting
    // P1306, P1352: the stone and wood zones stop taking people from the agenda
    // over these lines (monton_sobra_cargas above what the works ask, the
    // woodpile for lena_sobra_dias) and take them again below acopio_vuelve_pct of it.
    std::int32_t pile_plenty_loads = 100;
    std::int32_t wood_plenty_days = 400;
    std::int32_t stock_back_pct = 80;
};

class ZonesData {
public:
    std::vector<ZoneKind> kinds;     // index = code
    std::vector<ZoneSite> sites;     // index = code
    std::vector<ZonePlace> places;   // by agenda place (missing: none)
    std::vector<ErrandKind> errands; // index = code
    std::vector<SeenLine> seen;
    ZonesParams params;
    // kind_of[activity * places + place]: the zone kind whose work that is, or kNoKind.
    std::vector<std::uint8_t> kind_of;
    std::size_t agenda_places = 0;
    // Activities (codes < 32) a direct zone may take people from ("movibles"):
    // rest and the chores that can wait. Field work, building, herding and
    // caring are not taken ("En la siega no sobra nadie").
    std::uint32_t movable = 0;
    // The same by month (0 = January): "fijas" takes an activity out of the
    // list in its months (P519: whoever gathers in August-November stays).
    std::array<std::uint32_t, 12> movable_by_month{};

    std::uint8_t kind_for(std::uint8_t activity, std::uint8_t place) const noexcept;
    const ZonePlace* place(std::uint8_t agenda_place) const noexcept;
};

struct ZonesLoadResult {
    std::optional<ZonesData> data;
    std::string error;
    explicit operator bool() const noexcept { return data.has_value(); }
};

// Builds the data from data/zonas.json, with the agenda's places and
// activities. Mirrors tools/validar_datos.py: the seven kinds and six errands
// with dense codes; known places and activities; one kind for each
// (activity, place) pair; rate ranges with min <= max; months 1-12; sites on
// a place of the kind they allow; every named parameter.
ZonesLoadResult zones_from_json(const json::Value& document, const AgendaData& agenda);
ZonesLoadResult load_zones(const std::string& path, const AgendaData& agenda);

// A zone (ids dense from 1, never reused; a removed zone stays closed).
struct Zone {
    ZoneId id = kNoZone;
    SettlementId settlement = kNoSettlement;
    std::uint8_t kind = 0;
    std::uint8_t site = 0;
    std::uint8_t people = 0;     // asked a slot (a field: per house)
    bool open = true;
    PersonId owner = kNobody;    // a field: someone of the house that took it
    std::int64_t marked_day = 0;
    Fixed stock;                 // stock kinds: what is left (unit)
    std::uint8_t word = zone_code::kHolds;
    // This season (reset when the season changes) and this year.
    std::int64_t season_minutes = 0;  // effective worker-minutes
    std::int64_t season_walk = 0;     // minutes walking
    std::int64_t season_slots = 0;    // person-slots
    Fixed season_yield;
    Fixed year_taken;
    // Today (written by on_day from the agenda's count).
    std::array<std::uint8_t, 2> asked{};
    std::array<std::uint8_t, 2> got{};
    std::array<std::uint8_t, 2> why{};
    std::array<std::uint8_t, 2> busy{};  // the protected activity behind kWhyBusy
    friend bool operator==(const Zone&, const Zone&) = default;
};

struct Errand {
    PersonId person = kNobody;
    std::uint8_t kind = 0;
    std::uint8_t place = 0;
    std::int64_t start_day = 0;  // first day away
    std::int32_t days = 0;
    Fixed carried;               // unit of its zone kind
    std::int64_t minutes = 0;    // effective minutes worked
    bool recalled = false;       // order 711: back at the end of the day
    friend bool operator==(const Errand&, const Errand&) = default;
};

// Unzoned work of a castro, per kind, and its stores.
struct CastroZones {
    SettlementId id = kNoSettlement;
    std::int32_t season = -1;    // season index of the accumulators
    std::int32_t year = 0;
    std::array<Fixed, zone_code::kKinds> stock{};        // unzoned stocks
    std::array<std::int64_t, zone_code::kKinds> minutes{};
    std::array<std::int64_t, zone_code::kKinds> walk{};
    std::array<std::int64_t, zone_code::kKinds> slots{};
    std::array<Fixed, zone_code::kKinds> yield{};
    std::array<Fixed, zone_code::kKinds> year_taken{};
    Fixed wood;                  // loads in the castro's woodpile
    Fixed stone;                 // loads of stone and clay
    Fixed wood_burnt;            // this season
    std::int64_t kcal_brought = 0;  // since enabled (wild food handed to the food)
    // P510 (the block's second part): the houses at the last burn, the houses
    // without a full fire for the next night (sorted by house; the rest have
    // it) and the counters since enabled.
    std::int32_t houses = 0;
    // Derived (not saved; rebuilt after loading): the houses at the last burn, each weighted by
    // the wood its solar asks in the high-use months (ConstructionSystem::winter_wood_factor;
    // construccion.md §5.8, P1484). With every factor 1 it is `houses`.
    Fixed winter_houses;
    std::vector<std::pair<PersonId, std::uint8_t>> hearths;  // (house, kFirePoor or kFireNone)
    std::int64_t run_minutes = 0;   // minutes (work and walk) of whoever went for wood on their own
    std::int64_t run_slots = 0;
    std::int64_t poor_nights = 0;   // house-nights of poor fire
    std::int64_t cold_nights = 0;   // house-nights without fire
    // P512: the acorn factor of the year (drawn on 1 September; 1 before the first draw).
    Fixed acorn_factor = Fixed::one();
    std::int32_t acorn_year = 0;    // year of the draw (0: none yet)
    std::int64_t acorn_kcal = 0;    // acorns brought for the houses' stores since enabled
    std::vector<PersonId> acorn_full;  // houses with the store full this autumn (sorted; cleared on 1 September; P592)
    // P1352: bit 1 << kind (kWood, kStone) while that store is over its line
    // (the block's third part, only if some castro has a bit).
    std::uint8_t plenty = 0;
    friend bool operator==(const CastroZones&, const CastroZones&) = default;
};

class MountainSystem;

class ZonesSystem final : public System {
public:
    ZonesSystem(ZonesData data, const AgendaSystem* agenda, const DemographySystem* demography);

    std::string_view name() const noexcept override { return "zones"; }
    void on_day(World& world) override;
    // 700-703 (zones), 710-711 (errands) and 750 (command an errand, with a prestige system).
    OrderResult on_order(World& world, const Order& order) override;
    bool has_state() const noexcept override { return !castros_.empty(); }
    void after_load(const World& world) override;  // CastroZones::winter_houses

    // Switches the counting on for a castro (FoundingOptions::zones; the first
    // zone or errand order does it too). False if already on or unknown.
    bool enable(World& world, SettlementId settlement);
    bool enabled_for(SettlementId settlement) const noexcept;

    void set_food(const FoodSystem* food) noexcept { food_ = food; }
    void set_needs(const NeedsSystem* needs) noexcept { needs_ = needs; }
    void set_skills(const SkillsSystem* skills) noexcept { skills_ = skills; }
    void set_assembly(const AssemblySystem* assembly) noexcept { assembly_ = assembly; }
    // The construction (P511): the loads its works took from the pile today.
    void set_construction(const ConstructionSystem* construction) noexcept { construction_ = construction; }
    // The command (ADR 0062): order 750 asks again and, if the "no" can be
    // commanded, sends the person for the price in prestige.
    void set_prestige(const PrestigeSystem* prestige) noexcept { prestige_ = prestige; }
    // The mountain (ADR 0075): the walk to a site goes through its path as it
    // was at the end of yesterday (MountainSystem::path_minutes).
    void set_mountain(const MountainSystem* mountain) noexcept { mountain_ = mountain; }

    // ---- read by the mountain the same day (derived, not saved)
    // Who was on each site today (any slot, in a zone, an errand or where it
    // falls: the default site of its place and kind) and how many herding
    // slots it had. Empty for a castro without zones.
    struct SiteDay {
        std::uint8_t slots = 0;  // person-slots there (capped at 255)
        std::uint16_t herd = 0;  // of them, herding (pastorear)
    };
    std::span<const SiteDay> site_days(SettlementId settlement) const noexcept;
    // Where the work "where it falls" of a kind at an agenda place is counted
    // (§10.2): the nearest site of that place that allows the kind (the lowest
    // code on a tie); 0xFF if none.
    std::uint8_t default_site(std::uint8_t place, std::uint8_t kind) const noexcept;

    // ---- read by the agenda at the start of the day
    std::span<const Zone> zones() const noexcept { return zones_; }
    const Zone* zone(ZoneId id) const noexcept;
    // The errand a person is on today (first day included, last day included), or nullptr.
    const Errand* errand_today(PersonId id, std::int64_t today) const noexcept;
    std::span<const Errand> errands() const noexcept { return errands_; }
    // The "no" that can still be commanded (P685; one definition for the core
    // and the text): the last "no" of `person` to an errand in the 7 days up
    // to `until` (inclusive), if after it the person neither said yes or
    // "later" nor was commanded to any errand, and is not on (or waiting for)
    // an errand. The core asks on the day the order applies (until =
    // yesterday), the text on the day it is written (until = today).
    struct OpenRefusal {
        std::int64_t day = 0;
        std::uint32_t what = 0;   // the kErrandAnswer object: kind | place << 8 | days << 16
        std::uint8_t reason = 0;  // zone_code reason of that "no"
    };
    std::optional<OpenRefusal> open_refusal(const World& world, PersonId person, std::int64_t until) const;
    // Whether the agenda should not send people to a zone today (quota taken,
    // wood cleared): kWhyOk, kWhyQuota or kWhyCleared.
    std::uint8_t limit(const Zone& zone) const noexcept;
    // Turns of the direct zones a person gave this season (the agenda takes
    // first those of the houses that gave fewer).
    std::int32_t turns(PersonId id) const noexcept;

    // ---- read by the food (the next day)
    // Kcal a person brought yesterday (worked in a zone or back from an errand).
    std::int64_t delivered_kcal(PersonId id) const noexcept;
    // Kcal of acorns a person brought yesterday from an oak wood zone, for the
    // house's acorn store (P512; the food caps it at bellota_max_semanas).
    std::int64_t delivered_acorns(PersonId id) const noexcept;
    // Whether a house's acorn store is full this autumn (P592): its members
    // gather "where it falls", not in an oak zone (the agenda and the zones).
    bool acorns_full(SettlementId settlement, PersonId house) const noexcept;
    // Whether the person is away on an errand today (eats what they carried).
    bool away(PersonId id, std::int64_t today) const noexcept { return errand_today(id, today) != nullptr; }

    // ---- the woodpile (P510)
    // The hearth of a house tonight (kFireFull, kFirePoor, kFireNone): decided
    // at the end of yesterday, when the house set its wood aside. kFireFull
    // for a castro without zones or a house not in the list.
    std::uint8_t hearth(SettlementId settlement, PersonId house) const noexcept;
    // Days the woodpile lasts at the use of `month` for the houses of the
    // last burn (-1 without zones or houses).
    std::int64_t wood_days(SettlementId settlement, std::int32_t month) const noexcept;
    // People who should go for wood today on their own (0 if the woodpile
    // lasts lena_aviso_dias or more): one every lena_reaccion_casas houses.
    std::int32_t wood_runners_wanted(SettlementId settlement, std::int32_t month) const noexcept;
    // ---- the stores that stop the stone and wood zones (P1306, P1352)
    // Whether the agenda sends nobody to the zones of `kind` (kWood or kStone)
    // of a castro today: its store went over its line and has not come back
    // below acopio_vuelve_pct of it. One definition for limit(), the text and
    // the criteria; it only moves at the end of the day.
    bool plenty(SettlementId settlement, std::uint8_t kind) const noexcept;
    // The pile's line in loads: what the works in progress and the next ask
    // (ConstructionSystem::pile_demand) plus monton_sobra_cargas; with no work
    // asking (P1403), what the dearest work of the epoch asks at its largest
    // diameter (pile_dearest), and at least monton_sobra_cargas.
    Fixed pile_line(SettlementId settlement) const noexcept;
    // What the works in progress and the next ask of the pile (loads; 0: no work asks).
    Fixed pile_asked(SettlementId settlement) const noexcept;
    // P1403: the loads of the pile the dearest work of `year` would ask at its
    // largest diameter (construccion.json, no datum of its own).
    Fixed pile_dearest(std::int32_t year) const noexcept;
    // Test hook (P1352): adds (or takes, down to 0) loads of stone to a castro's pile.
    bool add_pile_for_test(SettlementId settlement, Fixed loads) noexcept;

    // ---- views
    const CastroZones* castro(SettlementId id) const noexcept;
    // Minutes walking one way to a zone, or to a place without zone.
    std::int32_t walk_minutes(const Zone& zone) const noexcept;
    // Expected yield of a zone in a season (91 days), as a range, for the
    // people asked (or one if none): effective hours x rate x quality x the
    // factors of the season starting in `month`.
    std::pair<Fixed, Fixed> season_range(const Zone& zone, std::int32_t month, const AgendaSystem& agenda) const;
    // The zone a person worked in a slot today (after on_day), or kNoZone.
    ZoneId worked_zone(PersonId id, std::size_t slot) const noexcept;
    // DU12a (ADR 0033): today's zone and site of each person and slot as bytes,
    // out of the world's save and hash, for the text's envelope («hoy:» of
    // «zonas» after loading). load_day rejects bytes that do not fit the loaded
    // `world` and then keeps nothing (day_memory.cpp).
    std::vector<std::byte> save_day() const;
    bool load_day(const World& world, std::span<const std::byte> bytes);
    // The site a person worked on in a slot today (morning 0, afternoon 1;
    // after on_day): its zone's, or where its work falls (the default site of
    // its place and kind, the house's field of the mountain); 0xFF when the
    // slot was no zone work or for someone of a castro without zones. The
    // same site the mountain counts in site_days (derived: not saved nor
    // hashed; empty after loading until the next day). For the front-end
    // (ADR 0045: where a person and a house's herd are).
    std::uint8_t site_of_slot(PersonId id, std::size_t slot) const noexcept;
    // A sensible layout for a castro (the help's suggestion and the criteria):
    // one zone per common kind on the best site (quality x effective time,
    // enough hectares), and a field for each house on the best free field site.
    std::vector<OrderRequest> suggested(const World& world, SettlementId settlement, std::int64_t day) const;
    // After a "no" to a field (P514): someone of the house most likely to say
    // yes (no field, with arms, the most trust), other than the house of
    // `refused`; kNobody if none. P1540 (calidad-0082 §17.8): never a house
    // that said no to a field of the same site (and has not taken one since)
    // nor one with the sure «no» (yes_chance 0).
    PersonId house_to_offer(const World& world, const Zone& zone, PersonId refused) const;
    // Fields that fit a site (its hectares / hectareas_campo_casa, at least
    // one) and the open fields on it.
    std::int32_t fields_fit(std::uint8_t site) const noexcept;
    std::int32_t fields_on(SettlementId settlement, std::uint8_t site) const noexcept;
    // The site the help proposes for a kind (in an agenda place, or anywhere
    // with kNoPlace): among those with room for it (site_has_room: for a kind
    // with a stock, at least half its hectareas_utiles), the near ones (minutos_campo_lejos or less, if
    // any) the one that yields most per hour with the walk, site_score =
    // quality x W / (W + 2 x minutes) with W a half day of 210 minutes, times
    // the share of the hectares the kind needs (hectareas_utiles) the site
    // has, for kinds with a stock; the nearer one if two score the same
    // (QA 15: never the far wood when a near one is there).
    static constexpr std::uint8_t kNoPlace = 0xFF;
    std::optional<std::uint8_t> nearest_site(std::uint8_t kind, std::uint8_t place) const noexcept;
    Fixed site_score(std::uint8_t kind, std::uint8_t site) const noexcept;
    bool site_has_room(std::uint8_t kind, std::uint8_t site) const noexcept;
    // The help's site (P545): among those with room and at most
    // minutos_zona_lejos away, the best site_score; with none that near, the
    // nearest. The player's own word still uses nearest_site.
    std::optional<std::uint8_t> help_site(std::uint8_t kind) const noexcept;
    bool site_near(std::uint8_t site) const noexcept { return data_.sites[site].minutes <= data_.params.field_far_minutes; }
    // The reason a person would surely say no to an errand today, for what the
    // organiser knows (a baby, in bed, already out, no arms...; P518), or
    // zone_code::kOk if the answer is still open (trust, the harvest).
    std::uint8_t foreseen_no(const World& world, PersonId id, std::uint8_t errand, std::uint8_t place) const;
    // The chance a house says yes to the organiser, by its trust (si_mucho...;
    // the field offer and the errand). Also the mountain's order 721 (M1b).
    Fixed yes_chance(PersonId id) const noexcept;

    const ZonesData& data() const noexcept { return data_; }

    std::uint64_t state_hash() const noexcept override;
    void save(Writer& out) const override;
    bool load(Reader& in) override;

private:
    struct PersonZones {
        std::int64_t pending = 0;        // kcal brought, for the food tomorrow
        std::int32_t turns = 0;          // direct turns this season
        std::int32_t errand_days = 0;    // errand days this season
        std::int64_t pending_acorns = 0; // kcal of acorns brought, for the store tomorrow (P512)
        friend bool operator==(const PersonZones&, const PersonZones&) = default;
    };
    CastroZones* castro_mut(SettlementId id) noexcept;
    PersonZones& person(PersonId id);
    void new_season(World& world, CastroZones& c, std::int32_t season, std::int32_t year);
    // Sets the wood of the next night aside for each house (P510).
    void burn_wood(World& world, CastroZones& c, std::int32_t month);
    // The houses of a castro (named by their lowest member, sorted) with their members and the
    // factor of their wood in the high-use months (P1484).
    struct WoodHouse {
        PersonId house = kNobody;
        bool arms = false;
        Fixed factor = Fixed::one();
    };
    std::vector<WoodHouse> wood_houses(const World& world, const CastroZones& c) const;
    void update_plenty(World& world, CastroZones& c, std::int32_t month);
    void grow(Fixed& stock, const ZoneKind& kind, Fixed cap) const;
    Fixed cap_of(const Zone& zone) const noexcept;
    Fixed unzoned_cap(const CastroZones& c, std::uint8_t kind) const noexcept;
    std::uint8_t word_of(const ZoneKind& kind, Fixed stock, Fixed cap, Fixed taken) const noexcept;
    // The errand answer and the field offer (yes, later, no; reason; delay).
    struct Answer {
        std::uint8_t answer = zone_code::kYes;
        std::uint8_t reason = zone_code::kOk;
        std::int32_t delay = 0;
    };
    Answer errand_answer(const World& world, PersonId id, std::uint8_t errand, std::uint8_t place) const;
    Answer offer_answer(const World& world, PersonId id, const Zone& zone) const;

    ZonesData data_;
    const AgendaSystem* agenda_ = nullptr;
    const DemographySystem* demography_ = nullptr;
    const FoodSystem* food_ = nullptr;
    const NeedsSystem* needs_ = nullptr;
    const SkillsSystem* skills_ = nullptr;
    const AssemblySystem* assembly_ = nullptr;
    const ConstructionSystem* construction_ = nullptr;
    const PrestigeSystem* prestige_ = nullptr;
    const MountainSystem* mountain_ = nullptr;
    std::vector<CastroZones> castros_;   // sorted by id
    std::vector<Zone> zones_;            // index = id - 1
    std::vector<Errand> errands_;        // active (and waiting), in order of arrival
    std::vector<PersonZones> people_;    // index = PersonId - 1
    std::vector<PersonId> pending_ids_;  // people with pending kcal (derived from people_)
    // Derived, not saved: the zone each person worked in each day slot today.
    std::vector<std::array<ZoneId, 2>> worked_;
    std::vector<std::array<std::uint8_t, 2>> slot_site_;  // derived: site_of_slot
    // Derived, not saved: today's site days (castro index x site).
    std::vector<SiteDay> site_days_;
};

}  // namespace galsim
