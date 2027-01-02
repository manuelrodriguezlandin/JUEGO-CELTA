#pragma once

// Player orders: the only way a front-end (the text prototype, Unreal) changes
// the course of a game. ADR 0022.
//
// An order is input, not a decree: it says what the player proposes or asks
// for, dated to the day on which it takes effect, and the simulation decides
// what happens (ADR 0018 §10: the manager influences, people keep their own
// will). The queue makes that input reproducible:
//  - every order gets a dense id (1, 2, 3...) when it is submitted, never
//    reused; the id is the stable tie-break between orders of the same day;
//  - orders are applied at the start of their day, before any system runs that
//    day, in (day, id) order. The world offers each order to its systems in
//    registration order; the first system that claims it applies or rejects it;
//  - every outcome goes to the event log (event_kind::kOrderApplied,
//    kOrderRejected, kOrderCancelled), and the whole queue (pending and
//    resolved orders) goes into the state hash and the save game;
//  - same seed + same systems + same orders => same game.
//
// A world in which no order was ever submitted hashes and runs exactly as
// before the queue existed.
//
// While an order is being applied, a system may submit orders (for later days)
// or cancel any order still pending, including a later one of the same day;
// the order being applied can no longer be cancelled.

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "galsim/serialization.hpp"

namespace galsim {

using OrderId = std::uint32_t;
inline constexpr OrderId kNoOrder = 0;

inline constexpr std::size_t kOrderParams = 4;

// What the player asks for. Values are part of the save format, of the C API
// and of order scripts: never renumber; only append new kinds.
namespace order_kind {
inline constexpr std::uint32_t kNone = 0;  // invalid
// No effect on the simulation: the world applies it and logs it. A bookmark in
// the chronicle for front-ends, and the test of the whole pipeline.
inline constexpr std::uint32_t kMarker = 1;
// The proposals of the seasonal assembly and the answers to the dilemmas of
// "Un año en Castrolandín" (contract of docs/diseno/un-ano-en-castrolandin.md
// §4.1, ADR 0027). The kinds and the meaning of target and params are fixed by
// that contract; the systems that handle them (assembly, fields, food, work,
// relations between castros) do not exist yet, so until then the world
// rejects them with order_reason::kNoSystemYet. All of them take the player's
// castro as target (dilemmas: the house or castro concerned) and params[3] is
// always "insist" (0 or 1).
// Proposals (target: the player's settlement).
inline constexpr std::uint32_t kRoofOrField = 100;        // p0 % of arms to the hut, p1 days (0 = until roofed)
inline constexpr std::uint32_t kSpringSowing = 101;       // p0 % millet, p1 % beans, p2 % of the area asked
inline constexpr std::uint32_t kRationing = 102;          // p0 % of need, p1 use acorns (0/1), p2 days (0 = to harvest)
inline constexpr std::uint32_t kBorrowOxen = 103;         // p0 settlement asked, p1 days, p2 workdays offered
inline constexpr std::uint32_t kHarvestEffort = 104;      // p0 max hours (0 = none), p1 0 always / 1 only if rain
inline constexpr std::uint32_t kHarvestHelp = 105;        // p0 settlement, p1 workdays offered, p2 workdays asked
inline constexpr std::uint32_t kHarvestStore = 106;       // p0 reserve weeks, p1 % extra seed, p2 feast (0/1)
inline constexpr std::uint32_t kWinterSowing = 107;       // p0 % of the area asked, p1 % spelt (rest barley)
inline constexpr std::uint32_t kAcornStore = 108;         // p0 weeks of food in acorns
inline constexpr std::uint32_t kWinteringStock = 109;     // p0 change in % of the herd slaughtered (-10..10)
inline constexpr std::uint32_t kCommonWork = 110;         // p0 work type (1-3), p1 stretches, p2 plan (0)
inline constexpr std::uint32_t kClearLand = 111;          // p0 tenths of a hectare
inline constexpr std::uint32_t kSolsticeFeast = 112;      // p0 days of food per house
inline constexpr std::uint32_t kFirstProposal = kRoofOrField;
inline constexpr std::uint32_t kLastProposal = kSolsticeFeast;
// Reserved for C1 (ADR 0063 §3, P659): «compensar, deslindar o apartar», target
// the conflict. It joins is_proposal (and asamblea.json) in stage 5.
inline constexpr std::uint32_t kSettleProposal = 113;
// The mountain, M1b (monte.md §10.6, ADR 0075): burn a patch of the mountain
// shared with another castro. p0 site, p1 patch (0 = the one the custom
// would take; 1-6 = that one), p2 1 burn on the first good day / 0 not this
// year. Unlike 113 it is a proposal already (is_proposal), voted like the rest.
inline constexpr std::uint32_t kBurnShared = 114;
// E4 of the economy (economia.md §19.3, P1501; ADR 0092): «lo que se pone
// para fuera», what the castro gives a neighbour. p0 = the class
// (outside_code::kGift, kFeast...; the option), p1 = the neighbour's code, p2 =
// the basket (outside_value::basket; 0 for a feast). The food carries it out
// on the day after the assembly (FoodSystem::give_out_reason, aporte_salida_dias).
inline constexpr std::uint32_t kGiveOut = 115;
// Answers to a dilemma (p0 dilemma number, p1 option, p2 amount, p3 insist).
inline constexpr std::uint32_t kDilemmaSpringGap = 200;   // target: the house in need
inline constexpr std::uint32_t kDilemmaRainOnCrop = 201;  // target: the settlement
inline constexpr std::uint32_t kDilemmaDefaulter = 202;   // target: the house that does not comply
inline constexpr std::uint32_t kDilemmaMarriage = 203;    // target: the house of origin
inline constexpr std::uint32_t kFirstDilemma = kDilemmaSpringGap;
inline constexpr std::uint32_t kLastDilemma = kDilemmaMarriage;
// Construction (ADR 0043, contract construccion-contrato.md §6; 300-301 are
// reserved for the campaign).
inline constexpr std::uint32_t kSuggestWork = 400;  // target person; p0 work code, p1 site (x, y dm), p2 diameter dm | door deg << 32, p3 roof material code
inline constexpr std::uint32_t kWorkPriority = 401; // target work; p0 1 urgent, 2 normal, 3 when there is time
inline constexpr std::uint32_t kWorkForeman = 402;  // target work; p0 person
inline constexpr std::uint32_t kWorkPause = 403;    // target work; p0 0 pause, 1 resume, 2 leave
inline constexpr std::uint32_t kWorkSite = 404;     // target work (a hut in its window, P1487); p0 solar code (1 = first "solar")
inline constexpr std::uint32_t kFirstBuild = kSuggestWork;
inline constexpr std::uint32_t kLastBuild = kWorkSite;
// The person mode (contract §12, §31, B1; ADR 0050): target = the led person
// (or, in 603, who speaks); all for the day being lived.
inline constexpr std::uint32_t kPersonSlot = 600;   // p0 slot, p1 activity code, p2 place code, p3 minutes (0 = all) | kPersonSlotInSlot
// p3 of 600 (QA 1 of M2, Q15): decided while living that same slot, after what came
// at its start was said: the chat of that slot comes from where she was (Una vida).
inline constexpr std::int64_t kPersonSlotInSlot = std::int64_t{1} << 16;
inline constexpr std::uint32_t kPersonMeal = 601;   // p0 0 lunch / 1 dinner, p1 % eaten (0, 50, 100)
inline constexpr std::uint32_t kPersonNight = 602;  // p0 0 where the house sleeps, 1 at the open where she is, 2 stay awake
inline constexpr std::uint32_t kPersonTalk = 603;   // p0 with whom, p1 topic (1 how are you, 2 help, 5 care for me), p2 slot, p3 tone
inline constexpr std::uint32_t kPersonWet = 604;    // p0 slot, p1 0 dry first / 1 endure
// "Una vida" (ADR 0053): a routine of her own ("mis tardes", P427) and who the player is.
inline constexpr std::uint32_t kPersonRoutine = 605;  // p0 slot, p1 activity, p2 place, p3 0 set / 1 remove
inline constexpr std::uint32_t kPersonLead = 606;     // target: the person the player is from that day
// "Una vida" (M2, conversacion.md §12.3): the answer to a chat of the day being
// lived. p0 the number of the chat of the day (0 = first), p1 the answer 1-3. P972: with
// p2 = 1, the answer to the request for food of the day (p0 = 0).
inline constexpr std::uint32_t kTalkAnswer = 607;
inline constexpr std::uint32_t kFirstPerson = kPersonSlot;
inline constexpr std::uint32_t kLastPerson = kTalkAnswer;
// Zones and errands of El común (modos-de-juego.md §7.5-§7.6, ADR 0055).
inline constexpr std::uint32_t kZoneMark = 700;     // target settlement; p0 kind, p1 site, p2 person of the house offered (field; 0 none), p3 people a slot (0 = default)
inline constexpr std::uint32_t kZoneOffer = 701;    // target zone; p0 person of the house offered (field)
inline constexpr std::uint32_t kZonePeople = 702;   // target zone; p0 people a slot
inline constexpr std::uint32_t kZoneRemove = 703;   // target zone
inline constexpr std::uint32_t kErrand = 710;       // target person; p0 errand, p1 place code, p2 days
inline constexpr std::uint32_t kErrandRecall = 711; // target person: back at the end of today
inline constexpr std::uint32_t kFirstZone = 700;
inline constexpr std::uint32_t kLastZone = 719;
// The mountain, M1b (monte.md §10.6-§10.7, ADR 0075; 723-749 left for «monte 2»).
inline constexpr std::uint32_t kBurn = 720;           // target settlement; p0 site, p1 patch (0 = the most closed, 1-6), p2 0 the first good day / 1 tomorrow / 2 not this year
inline constexpr std::uint32_t kAskHouseField = 721;  // target person of the house; p0 0 burn its field in the window / 1 clear it now
inline constexpr std::uint32_t kOpenPath = 722;       // target settlement; p0 site
inline constexpr std::uint32_t kFirstMountain = 720;
inline constexpr std::uint32_t kLastMountain = 749;
// The command of El común (ADR 0062; 720-749 are left to the mountain, monte.md).
inline constexpr std::uint32_t kCommandErrand = 750;  // target person; p0 errand, p1 place code, p2 days (as 710): asked again, and commanded if the "no" can be (zones)
inline constexpr std::uint32_t kImpose = 751;         // target: the order id of a lost proposal of this season (assembly)
// Calidad 0082 e (P1349): the goal of the year, chosen from the three the
// spring assembly offers (prestige). target = settlement; p0 = goal_code (or
// goal_code::kNone, «ninguna»).
inline constexpr std::uint32_t kChooseGoal = 752;
inline constexpr std::uint32_t kFirstCommand = 750;
inline constexpr std::uint32_t kLastCommand = 759;
// Reserved for C1 + G1 (ADR 0063 §3): not designed for the world yet (rejected
// as kUnknownKind) until the stage that brings their system.
// G1, stage 4 (P664): stance, role, chase, encounter (805-809 reserved).
inline constexpr std::uint32_t kStance = 800;
inline constexpr std::uint32_t kRole = 801;
inline constexpr std::uint32_t kChase = 802;
inline constexpr std::uint32_t kEncounter = 803;
// 0085 §3 (conflictos.md §17.3.3, P1412; ConflictSystem, only with the
// neighbours on): «ir a por lo robado», an errand to the house robbed to go
// and fetch the cattle from the thieves' castro. Target a member of the house
// robbed; p0 the case (0: the newest known one of that house). Una vida: not
// of the mode (kNotInMode).
inline constexpr std::uint32_t kRaid = 804;
inline constexpr std::uint32_t kFirstWar = 800;
inline constexpr std::uint32_t kLastWar = 809;
// El común, stage 5: mediate, pay, feast, stand firm, settle, command to
// comply, ask a neighbour to mediate, let it be.
inline constexpr std::uint32_t kMediate = 820;
inline constexpr std::uint32_t kPayCompensation = 821;
inline constexpr std::uint32_t kFeastPeace = 822;
inline constexpr std::uint32_t kStandFirm = 823;
inline constexpr std::uint32_t kSettle = 824;
inline constexpr std::uint32_t kCommandComply = 825;
inline constexpr std::uint32_t kAskNeighbour = 826;
inline constexpr std::uint32_t kLetBe = 827;
// 0085 §3 (conflictos.md §17.4-§17.5; ConflictSystem, only with the
// neighbours on). 826 with p0 theft_code::kAskShowHerd (target a member of the
// house robbed; p1 the neighbour, p2 the case or 0) and 827 with p0
// theft_code::kLetBeCase (target the house; p1 the case or 0) are of the
// investigation; their other p0 wait for stage 5 (kNoSystemYet).
inline constexpr std::uint32_t kAccuse = 828;      // target a member of the house robbed; p0 the neighbour, p1 the case or 0
inline constexpr std::uint32_t kAskAround = 829;   // target the person who goes; p0 the neighbour, p1 the case or 0
// Una vida, stage 6 (of the day being lived): testify or keep quiet, take
// sides, ask forgiveness, offer to pay, take revenge (835-839 reserved).
inline constexpr std::uint32_t kTestify = 830;
inline constexpr std::uint32_t kTakeSides = 831;
inline constexpr std::uint32_t kApologise = 832;
inline constexpr std::uint32_t kOfferPay = 833;
inline constexpr std::uint32_t kRevenge = 834;
inline constexpr std::uint32_t kFirstConflict = 820;
inline constexpr std::uint32_t kLastConflict = 839;

// The economy (E2d, economia.md §16.7; 900-909): El común's errands and orders
// (900-902) and Una vida's (903-906, §16.6; the food takes them all).
inline constexpr std::uint32_t kAskLend = 900;      // target = house that gives; p0 = house that receives; p1 = weeks (1-8)
inline constexpr std::uint32_t kOpenReserve = 901;  // p0 = house; p1 = weeks (1-8)
inline constexpr std::uint32_t kAskForgive = 902;   // target = house owed; p0 = house that owes
inline constexpr std::uint32_t kLifeAskLoan = 903;     // target = the led person; p0 = a person of the house asked; p1 = weeks (1-8); p2 = 0 food / crop + 1 seed
inline constexpr std::uint32_t kLifeRepay = 904;       // target = the led person; p0 = a person of the house owed; p1 = % (1-100)
inline constexpr std::uint32_t kLifeLendAnswer = 905;  // target = the led person; p0 = a person of the house that asks; p1 = 0 no / 1 half / 2 yes
inline constexpr std::uint32_t kLifeForgive = 906;     // target = the led person; p0 = a person of the house that owes
// The people from outside (ADR 0091, gente-de-fuera.md §4.2, §7.1; 940-949).
// 940: speak on a 116 waiting for its assembly (El común): target = the
// player's castro (or 0), p0 = the arrival's number, p1 = 1 for, 2 against,
// 0 leave it to the houses. 941: another house takes them in (an errand; not
// handled yet: kNoSystemYet). 942: Una vida's word (not yet).
inline constexpr std::uint32_t kSpeakForArrival = 940;
inline constexpr std::uint32_t kArrivalHost = 941;
inline constexpr std::uint32_t kLifeSpeakFor = 942;
constexpr bool is_arrival(std::uint32_t kind) noexcept { return kind >= kSpeakForArrival && kind <= kLifeSpeakFor; }
// Proposal 116 «darle sitio» (gente-de-fuera.md §4.2): a decision kind of the
// arrivals' vote, never an order (the houses bring it, not the player).
inline constexpr std::uint32_t kTakeIn = 116;
// E3c, the barter (economia.md §17.6-§17.8; 910-919): El común's errand 910 and
// Una vida's table (912-915). Quantities in kg (grain, beans, meat) or whole
// heads (trade_good of trade.hpp); 911 and 916-919 reserved.
inline constexpr std::uint32_t kAskTrade = 910;           // target = a person of house A; p0 = one of house B; p1 = what A gives; p2 = what A gets; p3 = how much A gets
inline constexpr std::uint32_t kLifeOffer = 912;          // target = a person of the house offered; p0 = what hers gives; p1 = how much; p2 = what she asks; p3 = how much
inline constexpr std::uint32_t kLifeCounterAnswer = 913;  // target = a person of that house; p0 = 1 takes / 0 leaves today's counter-offer
inline constexpr std::uint32_t kLifeTradeAnswer = 914;    // target = a person of the house that offers; p0 = 1 yes / 0 no (her word, if she does not head hers)
inline constexpr std::uint32_t kLifeAskOffer = 915;       // target = a person of the house; p0 = what hers gives; p1 = how much; p2 = what she would want
constexpr bool is_trade(std::uint32_t kind) noexcept { return kind == kAskTrade || (kind >= kLifeOffer && kind <= kLifeAskOffer); }
constexpr bool is_life_trade(std::uint32_t kind) noexcept { return kind >= kLifeOffer && kind <= kLifeAskOffer; }
constexpr bool is_economy(std::uint32_t kind) noexcept { return (kind >= kAskLend && kind <= kLifeForgive) || is_trade(kind); }
constexpr bool is_theft(std::uint32_t kind) noexcept { return kind >= kAskNeighbour && kind <= kAskAround; }  // 826-829 (0085)
// Mediar y zanjar los pleitos de dentro (ADR 0104, dominar-el-castro.md §3; ConflictSystem): 820
// mediate (target the conflict id; p0 the side: plea_code::kSideNone, kSideComplainant or
// kSideAccused) and 824 settle (target the conflict id; p0 plea_code::kArrangeCompensate,
// kArrangeBoundary or kArrangePardon). Una vida: not of the mode (kNotInMode).
constexpr bool is_plea(std::uint32_t kind) noexcept { return kind == kMediate || kind == kSettle; }
constexpr bool is_economy_common(std::uint32_t kind) noexcept { return (kind >= kAskLend && kind <= kAskForgive) || kind == kAskTrade; }

constexpr bool is_person(std::uint32_t kind) noexcept { return kind >= kFirstPerson && kind <= kLastPerson; }
constexpr bool is_zone(std::uint32_t kind) noexcept {
    return kind == kZoneMark || kind == kZoneOffer || kind == kZonePeople || kind == kZoneRemove || kind == kErrand ||
           kind == kErrandRecall;
}
constexpr bool is_command(std::uint32_t kind) noexcept { return kind == kCommandErrand || kind == kImpose || kind == kChooseGoal; }
constexpr bool is_proposal(std::uint32_t kind) noexcept {
    return (kind >= kFirstProposal && kind <= kLastProposal) || kind == kBurnShared || kind == kGiveOut;
}
constexpr bool is_mountain(std::uint32_t kind) noexcept { return kind == kBurn || kind == kAskHouseField || kind == kOpenPath; }
constexpr bool is_build(std::uint32_t kind) noexcept { return kind >= kFirstBuild && kind <= kLastBuild; }
constexpr bool is_dilemma(std::uint32_t kind) noexcept { return kind >= kFirstDilemma && kind <= kLastDilemma; }
// Kinds defined by a design contract (whether or not a system handles them yet).
constexpr bool is_designed(std::uint32_t kind) noexcept {
    return kind == kMarker || is_proposal(kind) || is_dilemma(kind) || is_build(kind) || is_person(kind) ||
           is_zone(kind) || is_command(kind) || is_mountain(kind) || kind == kStance || kind == kRole || kind == kChase ||
           kind == kEncounter || kind == kRaid || is_economy(kind) || is_theft(kind) || is_arrival(kind) || is_plea(kind);
}

// Kinds in [kTestFirst, kTestLast] are reserved for the automated tests.
inline constexpr std::uint32_t kTestFirst = 0xFFFF0000U;
inline constexpr std::uint32_t kTestLast = 0xFFFFFFFFU;
// Test kinds; World::submit_order refuses them (tests use submit_test_order).
constexpr bool is_test(std::uint32_t kind) noexcept { return kind >= kTestFirst; }
}  // namespace order_kind

// Why an order was rejected on its day (high half of a kOrderRejected value).
// Never renumber; only append.
namespace order_reason {
inline constexpr std::uint32_t kNone = 0;
inline constexpr std::uint32_t kUnknownKind = 1;    // no system of this world handles the kind
inline constexpr std::uint32_t kInvalidTarget = 2;  // the person, house or settlement does not fit
inline constexpr std::uint32_t kInvalidParams = 3;  // parameters out of range for the kind
inline constexpr std::uint32_t kNotPossible = 4;    // valid, but cannot be done that day
inline constexpr std::uint32_t kDeclined = 5;       // the people concerned did not agree
// From the contract of the assembly (un-ano-en-castrolandin.md §4.1):
inline constexpr std::uint32_t kPostponed = 6;      // the assembly leaves it for later
inline constexpr std::uint32_t kNoRoom = 7;         // already 3 proposals, or one of that kind
inline constexpr std::uint32_t kClosed = 8;         // the dilemma or the assembly is already over
// A kind defined by the design (order_kind::is_designed) that no system of this
// world handles yet: the mechanic is still to be built (ADR 0027).
inline constexpr std::uint32_t kNoSystemYet = 9;
// Not in this way of playing: the organiser in "Una vida", or "Una vida"
// orders in "El común" (ADR 0053).
inline constexpr std::uint32_t kNotInMode = 10;
// The two houses are not kin (P1281, ADR 0080: kin lend, the others trade).
inline constexpr std::uint32_t kNoBond = 11;
}  // namespace order_reason

enum class OrderStatus : std::uint8_t { kPending = 0, kApplied = 1, kRejected = 2, kCancelled = 3 };

// What a front-end submits.
struct OrderRequest {
    std::int64_t day = 0;     // World::days_elapsed() of the day it applies; after today.
    std::uint32_t kind = order_kind::kNone;
    std::uint32_t target = 0;  // Person, house or settlement id, as the kind defines; 0 none.
    std::array<std::int64_t, kOrderParams> params{};  // Integers or Fixed::raw(), per kind.
};

struct Order {
    OrderId id = kNoOrder;
    std::int64_t day = 0;
    std::uint32_t kind = order_kind::kNone;
    std::uint32_t target = 0;
    std::array<std::int64_t, kOrderParams> params{};
    std::int64_t submitted_day = 0;  // World::days_elapsed() when it was submitted.
    OrderStatus status = OrderStatus::kPending;
    std::uint32_t reason = order_reason::kNone;  // Set only when rejected.

    friend bool operator==(const Order&, const Order&) = default;
};

// What a system answers when the world offers it an order (System::on_order).
struct OrderResult {
    enum class Handling : std::uint8_t { kNotMine, kApplied, kRejected };
    Handling handling = Handling::kNotMine;
    std::uint32_t reason = order_reason::kNone;

    static constexpr OrderResult not_mine() noexcept { return {}; }
    static constexpr OrderResult applied() noexcept { return {Handling::kApplied, order_reason::kNone}; }
    static constexpr OrderResult rejected(std::uint32_t why) noexcept { return {Handling::kRejected, why}; }
};

// Every order ever submitted to a world. World owns one; front-ends go through
// World::submit_order / cancel_order.
class OrderQueue {
public:
    // Adds an order for request.day, which must be after `today` (today's
    // orders were applied when the day began) and of a kind other than kNone
    // (nor a test kind, unless allow_test_kinds). Returns its id, or kNoOrder
    // if refused.
    OrderId submit(const OrderRequest& request, std::int64_t today, bool allow_test_kinds = false);
    // Cancels a pending order. Returns false for unknown or resolved orders.
    bool cancel(OrderId id);
    // Removes and returns the next pending order due on or before `day`, in
    // application order (day, then id); kNoOrder if none. One at a time, so
    // that a system applying an order can still cancel a later one of the
    // same day.
    OrderId take_next_due(std::int64_t day);
    // Marks a taken order as applied or rejected.
    void resolve(OrderId id, OrderStatus status, std::uint32_t reason);

    const Order* find(OrderId id) const noexcept;
    std::span<const Order> all() const noexcept { return orders_; }
    std::size_t size() const noexcept { return orders_.size(); }
    bool empty() const noexcept { return orders_.empty(); }
    std::size_t pending_count() const noexcept { return pending_.size(); }

    // Hash of every order and its status, in id order.
    std::uint64_t hash() const noexcept;

    void save(Writer& out) const;
    // Rejects malformed input or a state impossible on day `today` (a pending
    // order not after today, a resolved one after it...); on failure the queue
    // is left unchanged.
    bool load(Reader& in, std::int64_t today);

private:
    std::vector<Order> orders_;     // Index = id - 1.
    std::vector<OrderId> pending_;  // Sorted by (day, id).
};

// An order script for the command line and tests: a JSON file such as
//   {"formato": 1, "ordenes": [{"dia": 10, "enviada": 9, "tipo": 1, "sujeto": 0, "parametros": [3]}]}
// where "dia" counts from the first day of play (1 = the day after the game
// starts), "sujeto" and "parametros" (up to kOrderParams integers) are optional.
// "enviada" (optional, default 0 = the start of play) is the day on which the
// player gave the order, counted the same way: it must be before "dia" and must
// not go backwards along the list. The submission day is part of the order
// (and of the state hash), so a game played day by day is only repeated
// exactly if each order is submitted on the same day (ADR 0027).
struct ScriptedOrder : OrderRequest {
    std::int64_t sent = 0;  // Day of submission, relative to the start of play.
};
struct OrderScript {
    std::vector<ScriptedOrder> orders;  // Days relative to the start of play.
    std::string error;                  // Empty on success.
    explicit operator bool() const noexcept { return error.empty(); }
};
OrderScript load_order_script(const std::string& path);
OrderScript parse_order_script(std::string_view text);

// The script of `orders` (days relative to the start of play), in the format
// read by parse_order_script, one order per line.
std::string format_order_script(std::span<const ScriptedOrder> orders);

class World;

// Plays `days` days of `world` from today (the start of play), submitting each
// order of `script` on its "enviada" day before stepping that day, in script
// order; orders sent after the last day are not submitted. Returns false (with
// the reason in `error`, and the world stopped on that day) if the world
// refuses an order, e.g. a "dia" not after "enviada" or a test kind.
bool play_order_script(World& world, const OrderScript& script, std::int64_t days, std::string& error);

}  // namespace galsim
