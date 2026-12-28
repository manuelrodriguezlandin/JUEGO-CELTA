#pragma once

// Central registry of event kinds (see event_log.hpp).
//
// Every system that records events takes its kinds from here, so values never
// collide and save games stay readable. Values are part of the save format and
// of the C API: never renumber an existing kind; only append new ones.

#include <algorithm>
#include <cstdint>

namespace galsim::event_kind {

inline constexpr std::uint32_t kNone = 0;

// Life cycle (world.hpp: World::record_birth / record_death).
// kBirth: subject = child, object = mother, value = father (0 if unknown).
inline constexpr std::uint32_t kBirth = 1;
// kDeath: subject = person, value = cause code (defined by the system that kills).
inline constexpr std::uint32_t kDeath = 2;
// kUnion: a couple forms. subject = woman, object = man, value = settlement
// where the couple lives (0 if none).
inline constexpr std::uint32_t kUnion = 3;

// Settlements (world.hpp: World::found_settlement / move_person).
// kSettlementFounded: subject = new settlement, object = the settlement its
// founders came from (0 if none).
inline constexpr std::uint32_t kSettlementFounded = 4;
// kMove: a person changes home. subject = person, object = destination,
// value = move_value(origin, reason); see move_origin() and move_reason().
inline constexpr std::uint32_t kMove = 5;

// Player orders (world.hpp: World::submit_order, orders.hpp; ADR 0022).
// kOrderApplied: subject = order id, object = order target, value = order kind.
inline constexpr std::uint32_t kOrderApplied = 6;
// kOrderRejected: subject = order id, object = order target,
// value = order_value(order kind, order_reason); see order_kind_of() and
// order_reason_of().
inline constexpr std::uint32_t kOrderRejected = 7;
// kOrderCancelled: a pending order withdrawn by the player. subject = order id,
// object = order target, value = order kind.
inline constexpr std::uint32_t kOrderCancelled = 8;

// The seasonal assembly (assembly.hpp; ADR 0028).
// kProposalResult: a proposal voted at an assembly. subject = order id,
// object = settlement, value = proposal_value(order kind, assembly_outcome);
// see proposal_kind_of() and proposal_outcome_of(). The amounts approved are in
// AssemblySystem::decisions().
inline constexpr std::uint32_t kProposalResult = 9;
// kTrustChange: a house's trust in the player changes. subject = head of the
// house, object = what caused it (the order id for trust_cause::kInsisted),
// value = trust_value(delta, cause); see trust_delta() and trust_cause_of().
inline constexpr std::uint32_t kTrustChange = 10;

// The minimal food (food.hpp; ADR 0031).
// kWeather: a weather event of the agricultural year shows. subject = the
// settlement for a local event (the storm), 0 for the district; object = event
// code (food_code::kAutumnRain...); value = agricultural year.
inline constexpr std::uint32_t kWeather = 11;
// kHarvest: a house harvests a crop. subject = house (its lowest member),
// object = crop code (food_code::kSpelt...), value = kg harvested.
inline constexpr std::uint32_t kHarvest = 12;
// kFoodShortage: a house's food will not last until the harvest plus the
// margin, or someone in it is hungry, in the spring gap (dilemma 1 trigger).
// subject = house, object = settlement, value = weeks of food x 10.
inline constexpr std::uint32_t kFoodShortage = 13;
// kSeedEaten: a house in shortage eats part of its spring seed. subject =
// house, object = settlement, value = grams.
inline constexpr std::uint32_t kSeedEaten = 14;
// kFeast: a house gives its part of a feast. subject = house, object =
// food_code::kHarvestFeast or kSolsticeFeast, value = kcal.
inline constexpr std::uint32_t kFeast = 15;
// kFoodHelp: a house left with nothing gets food from the house with most
// weeks of food (P118). subject = giving house, object = receiving house,
// value = kcal.
inline constexpr std::uint32_t kFoodHelp = 16;
// kSkillLevel: a person's level of a skill changed (ADR 0037). subject =
// person, object = skill code (skill_code), value = new level in the low half
// and the cause (skill_cause) in the high half.
inline constexpr std::uint32_t kSkillLevel = 17;
// Construction (ADR 0043, contract construccion-contrato.md §7, P317).
// kWorkOpened: subject = work, object = reference person of the house (0 if
// common), value = work code ("codigo" of the obra).
inline constexpr std::uint32_t kWorkOpened = 18;
// kWorkTaskDone: subject = work, object = foreman (0 if none), value = task code.
inline constexpr std::uint32_t kWorkTaskDone = 19;
// kHousing: where a house sleeps changed. subject = reference person of the
// house, object = work it sleeps in (0 if none), value = build_code housing
// (1 old castro, 2 shelter, 3 with kin, 4 own habitable, 5 own finished).
inline constexpr std::uint32_t kHousing = 20;
// kWorkDamage: subject = work, object = 0, value = per mille of roof lost in
// the low half and the cause (work_damage) in the high half.
inline constexpr std::uint32_t kWorkDamage = 21;
// kWorkClosed: subject = work, object = 0, value = reason (work_close).
inline constexpr std::uint32_t kWorkClosed = 22;
// kWorkDeclined: a house said no to an order. subject = order id, object =
// reference person of the house (0 if none), value = reason (work_decline).
inline constexpr std::uint32_t kWorkDeclined = 23;
// kWorkCondition: a dwelling crossed a threshold of its roof or posts.
// subject = work, object = 0, value = build_code condition (0 sound, 1
// leaking, 2 roofless, 3 twisted).
inline constexpr std::uint32_t kWorkCondition = 24;
// kWorkHandedOver: a house that holds two huts being built (two houses became
// one) hands the less advanced one to the nearest kin house without a hut
// (P367). subject = work, object = new reference person, value = previous one.
inline constexpr std::uint32_t kWorkHandedOver = 25;
// kExhaustion: a person's day ended below umbral_agotada after a day that did
// not (needs, ADR 0047; for the chronicle). subject = person, object = 0,
// value = rest level at the end of the day (whole points).
inline constexpr std::uint32_t kExhaustion = 26;
// kCatarro: a person caught a catarro (needs, ADR 0049; §27). subject = person,
// object = who passed it on (contagion) or 0, value = cause
// (needs_code::kCauseSeason...) + 4 if it comes with fever.
inline constexpr std::uint32_t kCatarro = 27;
// kChestIllness: a fever turned into mal de pecho (§28.1). subject = person,
// object = 0, value = days it will last in bed.
inline constexpr std::uint32_t kChestIllness = 28;
// The person mode (contract §12, B1; ADR 0050). kSlotNeglected: the led person
// left the task the agenda expected of a slot (P389, P414). subject = person,
// object = slot, value = expected activity | done activity << 8.
inline constexpr std::uint32_t kSlotNeglected = 29;
// kConversation: order 603 (§14). subject = who speaks, object = with whom,
// value = topic | reaction << 8 (talk_code::kReaction...).
inline constexpr std::uint32_t kConversation = 30;
// kHelpAsked: order 603 with topic 2 or 5 (§14, §31). subject = who asks,
// object = whom, value = 1 yes / 0 no | reason << 8 (talk_code::kNo...).
inline constexpr std::uint32_t kHelpAsked = 31;
// kApproach: in "Una vida", someone comes up to the led person (ADR 0053,
// P474). subject = who comes, object = the led person, value =
// approach_code::value(motive, slot) (life.hpp).
inline constexpr std::uint32_t kApproach = 32;
inline constexpr std::uint32_t kTalk = 33;
inline constexpr std::uint32_t kTalkAnswer = 34;
inline constexpr std::uint32_t kPromise = 35;
// The chats of "Una vida" (M2, conversacion.md §12.3; life.hpp, talk.hpp).
// kTalk: a chat with a topic. subject = who speaks, object = the person (or the
// reference of the house) it is about, value = talk_value(topic, template, text, slot).
// kTalkAnswer: subject = the led person, object = who spoke, value = answer
// (1-3) | effect << 8 (talk_effect) | number of the chat of the day << 16 (P972: 0xFF,
// the request for food).
// kPromise: subject = the led person, object = with whom (P971: a member of the house of
// the fact), value = what (promise_kind) | state << 8 (1 open, 2 kept, 3 broken, 4 void,
// 5 warning corrected at dawn, P966; 6 in vain, P1048) | slot << 16 | the task the warning
// named << 24 (P961; agenda_code::kNone, 0xFF, without a warning; with 5, the new task) |
// who told her << 32 (P971; 0: the same as the object).
// 36-39: reserved for the modes of play (ADR 0053).
// Zones and errands (ADR 0055; codes in zone_code). kZoneMarked: subject =
// zone, object = settlement, value = kind | site << 8 | people << 16.
inline constexpr std::uint32_t kZoneMarked = 40;
// kZoneOffered: a field offered to a house. subject = zone, object = the
// person asked, value = answer (0 yes, 2 no) | reason << 8.
inline constexpr std::uint32_t kZoneOffered = 41;
// kZoneChanged: subject = zone, value = change | detail << 8 (zone_code::kChange...).
inline constexpr std::uint32_t kZoneChanged = 42;
// kErrandAnswer: subject = person, object = errand | place << 8 | days << 16,
// value = answer (0 yes, 1 later, 2 no) | reason << 8 | delay days << 16.
inline constexpr std::uint32_t kErrandAnswer = 43;
// kErrandBack: subject = person, object = errand | place << 8 | seen line << 16
// (0xFFFF none), value = amount x 4 + how (zone_code::kBack...); amount in kcal,
// or hundredths of a load.
inline constexpr std::uint32_t kErrandBack = 44;
// kFirewood: the woodpile (P510; zone_code::kWood...). kWoodRun: subject and
// object = the first two who went for wood on their own today (object 0 if
// one), value = kWoodRun | people << 8. kWoodPoor and kWoodNone: subject = the
// house (its lowest member), object = settlement, value = kWoodPoor, or
// kWoodNone | cause << 8 (zone_code::kNoFire...); for the night after.
inline constexpr std::uint32_t kFirewood = 45;
// kAcornYear: the acorns of the year, drawn on 1 September (P512). subject =
// settlement, value = the year's factor in hundredths (vecería).
inline constexpr std::uint32_t kAcornYear = 46;
// kAcornFull: a house's acorn store is full this autumn; it no longer goes to
// the oak zone (P592). subject = the house (its lowest member), object = settlement.
inline constexpr std::uint32_t kAcornFull = 47;

// The command of El común (ADR 0062; prestige.hpp). kPrestigeSpent: whoever
// carries out a command spends prestige; subject = settlement, object = the
// person commanded, the order imposed or the thing settled, value =
// prestige_value(amount > 0, prestige_code cause). The prestige system
// subtracts it the same day.
inline constexpr std::uint32_t kPrestigeSpent = 48;
// kPrestigeSeason: the account of a closed season, one per cause with a
// change; subject = settlement, object = houses counted, value =
// prestige_value(change, cause).
inline constexpr std::uint32_t kPrestigeSeason = 49;
// kRankChange: subject = settlement, object = new rank (prestige_code), value
// = old rank | mean trust << 8.
inline constexpr std::uint32_t kRankChange = 50;
// kRivalVoice: subject = the rival (head of a house), object = settlement,
// value = rival_value(): rival_code::kRisesHeard or kRisesResentful when it
// rises, kFades when it fades (see below).
inline constexpr std::uint32_t kRivalVoice = 51;

// Conflicts, neighbours and war of C1 + G1 (ADR 0063 §4), reserved 52-69:
// nothing records them yet; each stage fixes its subject, object and value
// here when it starts recording.
// Stage 3a (conflicts.hpp, conflict_value): 52 a conflict opened and 54 one
// closed: subject = the house of ours that complains (0 if a neighbour does),
// object = the accused (a neighbour code, or our house in a revenge), value =
// conflict_value::pack (id, cause, weight, scale, complainant neighbour + 1,
// outcome on 54).
inline constexpr std::uint32_t kConflictOpened = 52;
// 53 a moment passed: subject = conflict id, object = the moment now due
// (conflict_value::kM2, kM3), value = its due day.
inline constexpr std::uint32_t kConflictStep = 53;
inline constexpr std::uint32_t kConflictClosed = 54;
// 55 heads that change hands: subject = our house (the one robbed, or the
// one that pays a revenge), object = the neighbour code, value =
// conflict_value::pack_heads (heads, kReturned/kOffence/kPaid, missing, id).
inline constexpr std::uint32_t kCompensationPaid = 55;
inline constexpr std::uint32_t kIntervention = 56;
inline constexpr std::uint32_t kWound = 57;
inline constexpr std::uint32_t kLifeGrievance = 58;
inline constexpr std::uint32_t kRevenge = 59;
inline constexpr std::uint32_t kNeighbourMarriage = 60;
// 61 (stage 3a): a near neighbour offers to mediate: subject = our house
// that complains (0 otherwise), object = the mediator's code, value =
// conflict id | kcal of the gift << 32 (P716).
inline constexpr std::uint32_t kNeighbourMediation = 61;
// kCattleTheft (stage 2, neighbours.hpp): a theft attempt of a neighbour;
// subject = the house robbed (its lowest member) or 0 when the victim is
// another neighbour (news, matiz 1a), object = the thief's neighbour code,
// value = TheftValue::pack() (heads taken by species, heard, thieves, victim).
inline constexpr std::uint32_t kCattleTheft = 62;
inline constexpr std::uint32_t kChase = 63;
inline constexpr std::uint32_t kClash = 64;
// kStanceChange (stage 2): subject = settlement, object = new stance
// (war_code), value = old stance. Today only the test hook sets it (order 800
// in stage 4).
inline constexpr std::uint32_t kStanceChange = 65;
inline constexpr std::uint32_t kAskToGo = 66;
// Stage 3b (ADR 0063 §12): 67 «lo que ha pasado», recorded whenever a
// trigger of the causes inside fires, even if nobody complains: subject = the
// house offended (0 if a neighbour), object = the house pointed at,
// value = conflict_value::grievance (cause, site or feast, who did it,
// complained, neighbour). A conflict of scale A or B inside has it as origin.
// In 3b, 52 and 54 of scale A have object = the house pointed at, and 55 of
// scale A subject = the house that gives, object = the house that receives.
inline constexpr std::uint32_t kGrievance = 67;
// 68 a house set aside (P728): subject = the house (its lowest member that
// day), object = conflict id, value = 1 when it starts, 0 when it ends.
inline constexpr std::uint32_t kSetAside = 68;
// 69 the leaving announced (ADR 0063 §18.9, P942-P946): subject = the house
// that talks of leaving, object = the other house (both as the conflicts
// name them), value = conflict_value::warning (phase: warned, left, dropped,
// cut by a peace or gone; the ladder's kind, the warning's number and the
// days from the ladder's last step).
inline constexpr std::uint32_t kLeaveWarning = 69;
inline constexpr std::uint32_t kLastConflictEvent = 69;  // the line is full

// The command of El común after its QA 1 (ADR 0062, P685-P689).
// kCommandFailed: an order 750 that could not be carried out (P685: it is not
// a new answer, no kErrandAnswer). subject = the person, object = the order
// id, value = zone_code reason (kAlreadyOut when on an errand).
inline constexpr std::uint32_t kCommandFailed = 70;
// kSeasonClose: every close of a season with command (P687, P688). subject =
// settlement, object = mean trust after the close, value = season_close_value().
inline constexpr std::uint32_t kSeasonClose = 71;
// kHouseSeason: how a house closed the season (P687), one per house, after
// kPrestigeSeason. subject = head of the house, object = settlement, value =
// house_season_value(); see prestige_code::kVerdict... and kWhy... .
inline constexpr std::uint32_t kHouseSeason = 72;
// kRivalVoice (51) also takes value 2: a warning, the first close with a
// resentful house (P689); subject = the head of that house. After the QA 2
// (P702) the low byte of its value is a rival_code and a rival that goes on
// speaking is recorded at every close (kRivalGoesOn, rival_value()).

// The herd of the house (P692-P694; food.hpp, herd_value). 73-79 are this line.
// kHerdInherited: the share of an adult (the minimum union age or older,
// P747, P756) who died or left. Without an heir of the usual chain (partner, parents, children,
// siblings in the castro): object = the kin who takes it (kToKin) or the
// house the castro gives it to (its lowest member, kToCastro). With one
// (P742, from a whole head): object = that heir, how kToFamily, plus
// herd_value::kSameHouse if the heir lived in the same house. subject = that
// person, value = herd_value::pack(whole heads, how). A child's part is never
// recorded.
inline constexpr std::uint32_t kHerdInherited = 73;
// kHerdDowry: subject = the person; object = the partner they go with (kOut)
// or the castro they come from (kIn) or go to (kLeft: a house that left by a
// conflict, its minors' parts inside, ADR 0063 §12.1.7); value = herd_value::pack(whole heads, how).
inline constexpr std::uint32_t kHerdDowry = 74;
// kHerdRebuild: at the autumn selection or the pig slaughter, the castro
// below umbral_rehacer_rebano of its level (P694, P704). One event for the
// castro: subject = kNobody (0), object = settlement, value =
// herd_value::rebuild(kept, 0), the species its houses keep to rebuild. And
// one per house that went short of food and slaughters as always: subject =
// the house (its lowest member), value = herd_value::rebuild(0, short_of_food).
// Since P741 the castro's value is herd_value::castro_day (the species in its
// low bits, as before, plus the norm 109, the rates above s and the heads left).
inline constexpr std::uint32_t kHerdRebuild = 75;
// kHerdSurplus (P704): the castro above umbral_excedente_rebano of its level;
// every house slaughters more. subject = kNobody (0), object = settlement,
// value = herd_value::castro_day (since P741; before, only the species).
inline constexpr std::uint32_t kHerdSurplus = 76;
// kHerdSlaughter (calidad 0082 e, P1302): the heads the castro slaughtered on
// a slaughter day (the autumn selection, the pig slaughter), whatever the
// plan. subject = 0, object = settlement, value = herd_value::pack(whole
// heads killed by species, 0).
inline constexpr std::uint32_t kHerdSlaughter = 77;
inline constexpr std::uint32_t kLastHerdEvent = 79;  // 78-79 reserved

// The mountain that comes back (ADR 0075; monte.md §10.7). 80-89 are this line.
// kBurn (M1b): a burn of the castro, done or not. subject = the house that
// burnt (a member) or 0 for the common, object = settlement, value =
// mountain_value::burn(node kind, site, index, result, origin, people).
inline constexpr std::uint32_t kBurn = 80;
// kFireEscape (M1c): the fire of a burn reached a node that was not burnt
// (one event per node). subject = the house that answers (a member: the
// field's house, or for the common the house with most people in the crew),
// object = the house hurt (a member; a field or a roof), the neighbour's code
// in vecinos.json (mountain_code::kNeighbour) or the settlement (a patch or a
// wood of ours), value = mountain_value::fire(node, weight, origin, loss per
// mille of the winter sowing, the node it jumped from). Read the next morning
// by the food (the sowing), the construction (the roof), the conflicts (A
// and B, cause 7) and the text.
inline constexpr std::uint32_t kFireEscape = 81;
// kMountainStage: a patch or a field reaches stage 2 or 3, or a path is
// covered or closed (never the way back: the log does not flood). subject =
// the house that has the field (its member) or 0, object = settlement, value
// = mountain_value::pack(node kind, site, index, stage or path state).
inline constexpr std::uint32_t kMountainStage = 82;
// kCleared: a field cleared (subject = a member of its house) or a path
// opened (subject 0, M1b), object = settlement, value = mountain_value::pack.
inline constexpr std::uint32_t kCleared = 83;
// kNeighbourBurn (M1b): the neighbour of a shared mountain burns a patch of it
// (news; it never escapes in M1). subject 0, object = the neighbour's code in
// vecinos.json, value = mountain_value::pack(kPatch, site, index, 0).
inline constexpr std::uint32_t kNeighbourBurn = 84;
// kSoilLoss (M1b): a patch on a slope burnt a third time in suelo_dias loses
// pasture for good. subject 0, object = settlement, value =
// mountain_value::pack(kPatch, site, index, loss in tenths: 1-3).
inline constexpr std::uint32_t kSoilLoss = 85;
// kBurnWarning (QA 1, P1004): the eve of a pending burn of the common (720,
// 114 or the custom of the common patch) with wind tomorrow, once a burn, or
// still pending 7 days before the window ends. subject 0, object =
// settlement, value = mountain_value::pack(kPatch, site, index or
// kMostClosed, mountain_code::kWarnWind or kWarnLate). Cuts the time in El común.
inline constexpr std::uint32_t kBurnWarning = 86;
inline constexpr std::uint32_t kLastMountainEvent = 89;
// 90-99: E2 of the economy (ADR 0079; economia.md §16.7): loans and debts.
// Values with loan_value (food.hpp). Houses are their lowest member that day.
// kLoan: subject = the house that gives, object = the house that receives.
inline constexpr std::uint32_t kLoan = 90;
// kLoanRefused: subject = the house asked (0 with kNoSpare: none of its kin had
// anything above its line, P1236), object = the house that asks.
inline constexpr std::uint32_t kLoanRefused = 91;
// kRepaid: subject = the house that pays back, object = the house paid.
inline constexpr std::uint32_t kRepaid = 92;
// kDebtOverdue: subject = the house that owes, object = the house owed; value
// loan_value::pack(kcal owed, weight of the conflict it opens: 1 or 2, P1073).
inline constexpr std::uint32_t kDebtOverdue = 93;
// kDebtForgiven: subject = the house owed (0 if none is left), object = the house that owed.
inline constexpr std::uint32_t kDebtForgiven = 94;
// And:
// kSownLess (§16.2, E2c): the seed of a crop comes only from the grain of
// that crop; without enough, the house sows less. subject = house (lowest
// member), object = crop (food_code::kSpelt...), value = m2 not sown.
inline constexpr std::uint32_t kSownLess = 95;
inline constexpr std::uint32_t kLastEconomyE2Event = 99;
// 100-109: E3-E5 of the economy (economia.md §17.8); E3 uses 100-102 and
// reserves 103. Values with trade_value (trade.hpp).
// kTrade: subject = the head of the house that asked, object = the head of
// the other; value = trade_value::pack (what each gave, origin, lack).
inline constexpr std::uint32_t kTrade = 100;
// kTradeRefused: subject = the head of the house that said no (or was asked
// first; 0 if nobody had it), object = the head of the house that asked;
// value = trade_value::refused (reason, lack, what it asked and offered).
inline constexpr std::uint32_t kTradeRefused = 101;
inline constexpr std::uint32_t kTradeOffer = 102;  // E3c: an offer of Una vida and its answer
inline constexpr std::uint32_t kLastEconomyE3Event = 103;
// 104-109: E4 of the economy, what the castro gives out (outside.hpp; ADR 0092).
// Values with outside_value; the object is the order of the 115 they belong to.
// kGiveOutShare: what a house put (subject = the house, its lowest member).
inline constexpr std::uint32_t kGiveOutShare = 104;
// kGiveOutShort: what is spare does not reach (at the vote) or less goes out
// (the day of the departure). subject = settlement.
inline constexpr std::uint32_t kGiveOutShort = 105;
// kDelivery: the gift or the feast reached the neighbour, with what it moved
// in their distrust, fame and kinship (read by the neighbours that day).
// subject = settlement.
inline constexpr std::uint32_t kDelivery = 106;
// kNeighbourGives: what a neighbour gave back for a gift (to the houses that
// put, in proportion), or a year without it. subject = settlement.
inline constexpr std::uint32_t kNeighbourGives = 107;
inline constexpr std::uint32_t kLastEconomyE4Event = 109;
// 110-114: the command of El común, calidad 0082 e (prestige.hpp).
// kGoal (P1349): the goal of the year. subject = settlement, object =
// goal_code, value = goal_value(outcome, progress, target).
inline constexpr std::uint32_t kGoal = 110;
// kConcord (P1350): the concord of the castro got worse. subject =
// settlement, object = level (concord_code), value = the cause that weighs
// most: kind | a << 8 | b << 32 (24 bits each).
inline constexpr std::uint32_t kConcord = 111;
// kStockpile (P1306, P1352; the zones): the stone or wood zones of a castro
// stop taking people (the store is over its line) or take them again.
// subject = settlement, object = zone kind (zone_code::kWood, kStone),
// value = stockpile_value(stops, asked, amount): amount in loads (stone) or days (wood).
inline constexpr std::uint32_t kStockpile = 112;
constexpr std::int64_t stockpile_value(bool stops, bool asked, std::int64_t amount) noexcept {
    return (stops ? 1 : 0) | (asked ? 2 : 0) | ((amount < 0 ? 0 : amount > 0xFFFFFF ? 0xFFFFFF : amount) << 8);
}
constexpr bool stockpile_stops(std::int64_t v) noexcept { return (v & 1) != 0; }
constexpr bool stockpile_asked(std::int64_t v) noexcept { return (v & 2) != 0; }  // a work asks for the pile
constexpr std::int64_t stockpile_amount(std::int64_t v) noexcept { return (v >> 8) & 0xFFFFFF; }
inline constexpr std::uint32_t kLastCommandE = 114;
// 120-129: the theft by situation (decision 0085 §3; conflictos.md §17,
// ADR 0063 §21). The conflict line (52-69) is full.
// kThievesChoice (P1410): the thieves caught by a party choose: drop the
// cattle and run, stand, or they know each other. subject = the leader,
// object = the neighbour code, value = chase_code::choice_value (their
// choice, our answer, going after them, the chance to drop, conflict id).
inline constexpr std::uint32_t kThievesChoice = 120;
// kTheftKnowledge (P1413): what the castro knows of a theft against us, at
// dawn and at every change: subject = the house robbed, object = the
// neighbour known (conflict_value::kNoNeighbour while not known: the truth is
// never in it otherwise), value = theft_code::knowledge_value (state, how,
// suspects, case number).
inline constexpr std::uint32_t kTheftKnowledge = 121;
// kTheftClue (P1414): a clue. subject = the house robbed, object = the
// neighbour it names (kNoNeighbour: a direction), value = theft_code::clue_value.
inline constexpr std::uint32_t kTheftClue = 122;
// kAccusation (P1415, order 828 or the house alone, P1417): subject = the
// house robbed, object = the neighbour accused, value = theft_code::act_value
// (kDenied, kCeded or kFalse: the text says «niegan y juran» for kFalse too).
inline constexpr std::uint32_t kAccusation = 123;
// kShowHerd (P1416, order 826 p0 1): subject = the house robbed, object = the
// neighbour asked, value = theft_code::act_value (kRefused, kFound, kClean).
inline constexpr std::uint32_t kShowHerd = 124;
// kCaseClosed: subject = the house robbed, object = the neighbour if known
// (else kNoNeighbour), value = theft_code::act_value (theft_code::kEnd...).
inline constexpr std::uint32_t kCaseClosed = 125;
// kPenTheft (P1411): a theft heard while they were taking the cattle out of
// the enclosure: subject = the house robbed, object = the neighbour, value =
// chase_code::pen_value (they ran without the cattle, with part of it, or a
// fight: its clash, 64, follows it, with the wounds). Recorded the night of
// the theft, after the 62 and before the trail.
inline constexpr std::uint32_t kPenTheft = 126;
// Going to their castro (P1412, order 804 or the house alone).
// kRaidAnswer: the house robbed answers the errand (or decides alone to go):
// subject = the house robbed, object = the neighbour, value =
// theft_code::raid_answer_value (the answer, ordered, the chance of yes in
// thousandths, the case number).
inline constexpr std::uint32_t kRaidAnswer = 127;
// kRaid: the party went to their castro (the end of its day): subject = the
// leader (0 if nobody could go), object = the neighbour, value =
// theft_code::raid_value (what happened, ordered, how many went, the case
// number). With kRaidClash, the clash (64) follows it, with the wounds.
inline constexpr std::uint32_t kRaid = 128;
// 129 reserved.
inline constexpr std::uint32_t kLastTheftEvent = 129;
// 130-139: the investigation after its QA 1 (ADR 0063 §21.5).
// kAskBack (P1443): the one who went to ask (order 829) comes back at the end
// of the day: subject = that person, object = the neighbour asked, value =
// theft_code::act_value (kAskSeen, kAskNoNew, kAskNothing; the case number).
inline constexpr std::uint32_t kAskBack = 130;
inline constexpr std::uint32_t kLastInvestigationEvent = 139;
// 150-154: the mourning of a house (P854-P856, agenda.hpp).
// kMourning: the first day of a house's mourning (the agenda, after its plan):
// subject = the dead, object = who heads the house (AssemblySystem::head_of;
// else its lowest member in mourning), value = the last day of the mourning
// as planned that day (the harvest may end it before).
inline constexpr std::uint32_t kMourning = 150;
inline constexpr std::uint32_t kLastMourningEvent = 154;
// 160-169: the people from outside (decision 0087 §1, ADR 0091; arrivals.hpp,
// values with arrival_value). All recorded at dawn by the arrivals.
// kArrival: someone asks to stay (or an orphan, with kOrphanArrives too):
// subject = who leads them, object = the person whose house takes them in,
// value = arrival_value::arrival (number, origin, cause, group, people, blood).
inline constexpr std::uint32_t kArrival = 160;
// kArrivalDecided: the assembly said yes or no to the 116, they leave before
// it (no house left) or pass to another house (P1575): subject = who leads
// them, object = the host (the new one when they pass), value =
// arrival_value::outcome (number, what, origin, distrust added to their castro).
inline constexpr std::uint32_t kArrivalDecided = 161;
// kArrivalLeft: they left without a place, before the assembly, or went back
// when the hunger was over: subject = who leads them, object = the settlement
// they go to (0: a castro of records), value = arrival_value::outcome (number,
// why, origin, 0, 0, people who left).
inline constexpr std::uint32_t kArrivalLeft = 162;
// kArrivalLocal: a person «de fuera» is «de aquí» (no line in the news):
// subject = the person, object = 0, value = arrival_value::outcome (number,
// why, origin, 0, kinship added to their castro).
inline constexpr std::uint32_t kArrivalLocal = 163;
// kOrphanArrives: an orphan of Alto do Castro comes with their nearest kin
// heading a house here (0018 §9): subject = the orphan, object = that head,
// value = the arrival's number.
inline constexpr std::uint32_t kOrphanArrives = 164;
// kArrivalProvision: a couple or a house given a place makes its own house
// and the house that took them in gives it what it can (P1658; recorded by
// the food, the day of the vote): subject = who leads them, object = the
// host, value = arrival_value::provision (number, days of food, seed, full).
inline constexpr std::uint32_t kArrivalProvision = 165;
inline constexpr std::uint32_t kLastArrivalEvent = 169;
// 180-184: the danger of 0016 (economia.md §20, P1853-P1862; 170-179 left free).
// kWeddingPostponed (P1855): the demography puts off a union because a house
// does not reach the harvest: subject = the woman, object = the man, value =
// the house that has nothing (its id, FoodSystem::house_short).
inline constexpr std::uint32_t kWeddingPostponed = 180;
// kYearClass (P1860): an agricultural year drawn scarce or bad (the food, on its
// 1 October or when it is switched on; a normal one leaves no event): subject = 0,
// object = food_code::kScarceYear or kBadYear, value = year_class_value (the
// astronomical year of its 1 October, the weather events, «terrible», P1856).
inline constexpr std::uint32_t kYearClass = 181;
// kHungerHouse (P1861): someone of a house reaches the middle (21 days) or the
// long hunger (42) and nobody of it was there before (the food, after the day's
// meal): subject = the house (household id), object = the settlement, value =
// 2 (middle) or 3 (long).
inline constexpr std::uint32_t kHungerHouse = 182;
inline constexpr std::uint32_t kLastDangerEvent = 184;

// The value of kYearClass: bits 0-31 the year (two's complement), 32-39 the events, 40 terrible.
constexpr std::int64_t year_class_value(std::int32_t year, std::uint32_t events, bool terrible) noexcept {
    return static_cast<std::int64_t>(static_cast<std::uint32_t>(year)) | (static_cast<std::int64_t>(events & 0xFFU) << 32) |
           (terrible ? std::int64_t{1} << 40 : 0);
}
constexpr std::int32_t year_class_year(std::int64_t v) noexcept {
    return static_cast<std::int32_t>(static_cast<std::uint32_t>(v & 0xFFFFFFFF));
}
constexpr std::uint32_t year_class_events(std::int64_t v) noexcept { return static_cast<std::uint32_t>((v >> 32) & 0xFF); }
constexpr bool year_class_terrible(std::int64_t v) noexcept { return ((v >> 40) & 1) != 0; }

// Kinds in [kTestFirst, kTestLast] are reserved for the automated tests.
inline constexpr std::uint32_t kTestFirst = 0xFFFF0000U;
inline constexpr std::uint32_t kTestLast = 0xFFFFFFFFU;

// Why a skill level changed (high half of a kSkillLevel value). Never renumber.
namespace skill_cause {
inline constexpr std::uint32_t kPractice = 1;   // went up with practice
inline constexpr std::uint32_t kForgotten = 2;  // went down without practice (P131)
}  // namespace skill_cause

// Why a work was closed (value of kWorkClosed). Never renumber.
namespace work_close {
inline constexpr std::uint32_t kFinished = 1;  // a repair done
inline constexpr std::uint32_t kLeft = 2;      // left by order 403 or without an heir
inline constexpr std::uint32_t kRuined = 3;    // the posts gave way
inline constexpr std::uint32_t kUndone = 4;    // a shelter at the end of its life, or no longer needed
inline constexpr std::uint32_t kDismantled = 5;  // P1618: taken down to raise the new hut where it stood
}  // namespace work_close

// Cause of the damage of a roof (high half of a kWorkDamage value). Never renumber.
namespace work_damage {
inline constexpr std::uint32_t kStorm = 1;
inline constexpr std::uint32_t kFire = 2;  // a spark of a burn that escaped (M1c, ADR 0075)
}  // namespace work_damage

// Why a house declined an order of the construction (value of kWorkDeclined). Never renumber.
namespace work_decline {
inline constexpr std::uint32_t kHasHouse = 1;    // "Ya tenemos casa"
inline constexpr std::uint32_t kBusy = 2;        // "Ya estamos con la nuestra"
inline constexpr std::uint32_t kRoofHolds = 3;   // "Nuestra cubierta aguanta"
inline constexpr std::uint32_t kNoHurry = 4;     // "No vemos la prisa"
inline constexpr std::uint32_t kNotSkilled = 5;  // "No sabe lo bastante"
inline constexpr std::uint32_t kNoPause = 6;     // "Sin techo y con el invierno encima, no paramos"
inline constexpr std::uint32_t kHasRoof = 7;     // "Ya dormimos bajo techo" (shelter)
}  // namespace work_decline

constexpr std::int64_t damage_value(std::uint32_t per_mille, std::uint32_t cause) noexcept {
    return static_cast<std::int64_t>((std::uint64_t{cause} << 32) | per_mille);
}

// Why a person moved (high half of a kMove value). Never renumber.
namespace move_reason {
inline constexpr std::uint32_t kUnion = 1;          // goes to live with a new partner
inline constexpr std::uint32_t kFollowsParent = 2;  // a dependent child goes with a parent
inline constexpr std::uint32_t kFounding = 3;       // joins the founders of a new settlement
inline constexpr std::uint32_t kConflict = 4;       // its house leaves after a conflict (ADR 0063 §12.1.7)
inline constexpr std::uint32_t kArrival = 5;        // comes from another castro to ask to stay (ADR 0091)
inline constexpr std::uint32_t kReturn = 6;         // goes back to their castro (to 0: a castro of records)
inline constexpr std::uint32_t kOrphan = 7;         // an orphan comes with their nearest kin heading a house (0018 §9)
}  // namespace move_reason

constexpr std::int64_t move_value(std::uint32_t origin, std::uint32_t reason) noexcept {
    return static_cast<std::int64_t>((std::uint64_t{reason} << 32) | origin);
}
constexpr std::uint32_t move_origin(std::int64_t value) noexcept {
    return static_cast<std::uint32_t>(static_cast<std::uint64_t>(value) & 0xFFFFFFFFU);
}
constexpr std::uint32_t move_reason_of(std::int64_t value) noexcept {
    return static_cast<std::uint32_t>(static_cast<std::uint64_t>(value) >> 32);
}

// Why a house's trust changed (high half of a kTrustChange value). Never renumber.
namespace trust_cause {
inline constexpr std::uint32_t kInsisted = 1;  // the player insisted on a proposal the house was against
// The command (ADR 0062): recorded by the prestige system, object = settlement.
inline constexpr std::uint32_t kCommanded = 2;  // the player commanded an errand to someone of the house
inline constexpr std::uint32_t kImposed = 3;    // the player imposed a norm the house voted against
inline constexpr std::uint32_t kHouseWell = 4;  // the house was well this season
inline constexpr std::uint32_t kHouseBad = 5;   // the house was badly off this season
inline constexpr std::uint32_t kCommandedKin = 6;  // the player commanded someone of a kin house (P689)
// The chats of "Una vida" (M2, conversacion.md §7.1; recorded by the life
// system, object = who spoke or with whom the promise was).
inline constexpr std::uint32_t kTalk = 7;           // an answer in a chat (capped, §7.1)
inline constexpr std::uint32_t kPromiseKept = 8;
inline constexpr std::uint32_t kPromiseBroken = 9;
inline constexpr std::uint32_t kPardon = 10;
// The mountain (M1c, ADR 0075; recorded by the prestige system, object = settlement).
inline constexpr std::uint32_t kFireOnYours = 11;  // the burn you ordered (720) escaped to the house's field or roof
// The economy (E2d, ADR 0079; recorded by the prestige system, object = settlement).
inline constexpr std::uint32_t kLoanUnpaid = 12;    // what you asked a house to lend (900) did not come back
inline constexpr std::uint32_t kForgiveThanks = 13; // a house forgiven on your errand (902) thanks you
// E3c (economia.md §17.6-§17.8, P1135): a house took offence at a trade you
// put to it (910, by the prestige) or offered it (912 in Una vida, recorded by
// the food: subject = its head, object = the led person; not summed, as 7-10).
inline constexpr std::uint32_t kTradeOffended = 14;
inline constexpr std::uint32_t kGoalMet = 15;       // the goal of the year you chose was met (P1349)
// P1399 c): with the command on, no house starts above techo_pasivo_confianza
// (recorded once, on the day it is enabled; not told in the report).
inline constexpr std::uint32_t kFoundingCap = 16;
// Going to their castro on your errand (804; P1495; recorded by the prestige system).
inline constexpr std::uint32_t kRaidBack = 17;     // the cattle came home: the house robbed
inline constexpr std::uint32_t kRaidWounded = 18;  // ours came back wounded: every other house
inline constexpr std::uint32_t kRaidFailed = 19;   // P1598: your 804 came back with nothing: the house robbed
// The people from outside (ADR 0091; recorded by the prestige system).
inline constexpr std::uint32_t kTookIn = 20;      // the assembly gave a place with your word for: the house that took them in
inline constexpr std::uint32_t kTurnedAway = 21;  // you spoke against and the kin house that brought them is blamed
}  // namespace trust_cause

constexpr std::int64_t proposal_value(std::uint32_t kind, std::uint32_t outcome) noexcept {
    return static_cast<std::int64_t>((std::uint64_t{outcome} << 32) | kind);
}
constexpr std::uint32_t proposal_kind_of(std::int64_t value) noexcept {
    return static_cast<std::uint32_t>(static_cast<std::uint64_t>(value) & 0xFFFFFFFFU);
}
constexpr std::uint32_t proposal_outcome_of(std::int64_t value) noexcept {
    return static_cast<std::uint32_t>(static_cast<std::uint64_t>(value) >> 32);
}
// Low half: the change as a signed 32-bit integer; high half: the cause.
constexpr std::int64_t trust_value(std::int32_t delta, std::uint32_t cause) noexcept {
    return static_cast<std::int64_t>((std::uint64_t{cause} << 32) | static_cast<std::uint32_t>(delta));
}
constexpr std::int32_t trust_delta(std::int64_t value) noexcept {
    return static_cast<std::int32_t>(static_cast<std::uint32_t>(static_cast<std::uint64_t>(value) & 0xFFFFFFFFU));
}
constexpr std::uint32_t trust_cause_of(std::int64_t value) noexcept {
    return static_cast<std::uint32_t>(static_cast<std::uint64_t>(value) >> 32);
}

// kPrestigeSpent and kPrestigeSeason: low half the amount (signed 32 bits),
// high half the cause (prestige_code).
constexpr std::int64_t prestige_value(std::int32_t amount, std::uint32_t cause) noexcept {
    return static_cast<std::int64_t>((std::uint64_t{cause} << 32) | static_cast<std::uint32_t>(amount));
}
constexpr std::int32_t prestige_amount(std::int64_t value) noexcept {
    return static_cast<std::int32_t>(static_cast<std::uint32_t>(static_cast<std::uint64_t>(value) & 0xFFFFFFFFU));
}
constexpr std::uint32_t prestige_cause(std::int64_t value) noexcept {
    return static_cast<std::uint32_t>(static_cast<std::uint64_t>(value) >> 32);
}
constexpr std::int64_t order_value(std::uint32_t kind, std::uint32_t reason) noexcept {
    return static_cast<std::int64_t>((std::uint64_t{reason} << 32) | kind);
}
// kSeasonClose: mean trust before the close | prestige before << 8 | after << 16 | rank << 24.
constexpr std::int64_t season_close_value(std::int32_t old_trust, std::int32_t before, std::int32_t after,
                                          std::uint8_t rank) noexcept {
    return static_cast<std::int64_t>(static_cast<std::uint64_t>(old_trust & 0xFF) |
                                     (static_cast<std::uint64_t>(before & 0xFF) << 8) |
                                     (static_cast<std::uint64_t>(after & 0xFF) << 16) | (std::uint64_t{rank} << 24));
}
// kRivalVoice values (QA 2 of the command, N1 and P702): the low byte says
// what happened; kRivalGoesOn carries the closes in a row that already count
// to silence it << 8 and the code it rose with << 16. Never renumber.
namespace rival_code {
inline constexpr std::uint32_t kFades = 0;
inline constexpr std::uint32_t kRisesHeard = 1;      // the houses stopped listening: «Te oyen» (P446)
inline constexpr std::uint32_t kWarning = 2;         // a resentful house, first close (P689)
inline constexpr std::uint32_t kRisesResentful = 3;  // a resentful house speaks against you (P689)
inline constexpr std::uint32_t kGoesOn = 4;          // still speaking at this close (P702)
}  // namespace rival_code
constexpr std::int64_t rival_value(std::uint32_t code, std::int32_t calm_closes, std::uint32_t rose_with) noexcept {
    return static_cast<std::int64_t>(std::uint64_t{code & 0xFF} | (static_cast<std::uint64_t>(calm_closes & 0xFF) << 8) |
                                     (std::uint64_t{rose_with & 0xFF} << 16));
}
constexpr std::uint32_t rival_code_of(std::int64_t value) noexcept {
    return static_cast<std::uint32_t>(static_cast<std::uint64_t>(value) & 0xFF);
}
constexpr std::int32_t rival_calm_of(std::int64_t value) noexcept {
    return static_cast<std::int32_t>((static_cast<std::uint64_t>(value) >> 8) & 0xFF);
}
constexpr std::uint32_t rival_rose_with(std::int64_t value) noexcept {
    return static_cast<std::uint32_t>((static_cast<std::uint64_t>(value) >> 16) & 0xFF);
}
// kHouseSeason: verdict | reasons << 8 | trust << 16 | errands << 24 (16 bits) | commanded << 40 (8 bits).
constexpr std::int64_t house_season_value(std::uint32_t verdict, std::uint32_t reasons, std::int32_t trust,
                                          std::int64_t errands, std::int32_t commanded) noexcept {
    return static_cast<std::int64_t>(std::uint64_t{verdict & 0xFF} | (std::uint64_t{reasons & 0xFF} << 8) |
                                     (static_cast<std::uint64_t>(trust & 0xFF) << 16) |
                                     (static_cast<std::uint64_t>(std::min<std::int64_t>(errands, 0xFFFF)) << 24) |
                                     (static_cast<std::uint64_t>(std::min(commanded, 0xFF)) << 40));
}

constexpr std::uint32_t order_kind_of(std::int64_t value) noexcept {
    return static_cast<std::uint32_t>(static_cast<std::uint64_t>(value) & 0xFFFFFFFFU);
}
constexpr std::uint32_t order_reason_of(std::int64_t value) noexcept {
    return static_cast<std::uint32_t>(static_cast<std::uint64_t>(value) >> 32);
}

}  // namespace galsim::event_kind
