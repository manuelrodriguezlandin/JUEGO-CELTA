// Data of the conflicts, the neighbours and the war (ADR 0063, stage 1).

#include <doctest.h>

#include <cstddef>
#include <cstdint>
#include <fstream>
#include <sstream>
#include <string>

#include "galsim/conflict_data.hpp"
#include "galsim/event_kinds.hpp"
#include "galsim/json.hpp"
#include "galsim/orders.hpp"
#include "galsim/prestige.hpp"
#include "galsim/sites.hpp"

using namespace galsim;

namespace {

const std::string kDataDir = GALSIM_DATA_DIR;

std::string read_file(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    std::ostringstream text;
    text << in.rdbuf();
    std::string s = text.str();
    std::erase(s, '\r');
    return s;
}

// The text of a data file with the first `from` replaced by `to`.
std::string with(const std::string& file, const std::string& from, const std::string& to) {
    std::string text = read_file(kDataDir + "/" + file);
    const std::size_t at = text.find(from);
    REQUIRE_MESSAGE(at != std::string::npos, from);
    text.replace(at, from.size(), to);
    return text;
}

json::Value parsed(const std::string& text) {
    json::ParseResult r = json::parse(text);
    REQUIRE(r);
    return std::move(*r.value);
}

SiteTable sites() {
    SiteLoadResult r = load_sites(kDataDir);
    REQUIRE(r);
    return std::move(*r.table);
}

}  // namespace

TEST_CASE("Conflict data: the neighbours load with Iria's records") {
    const SiteTable table = sites();
    const NeighbourLoadResult loaded = load_neighbours(kDataDir + "/vecinos.json", table);
    REQUIRE_MESSAGE(loaded, loaded.error);
    const NeighbourData& d = *loaded.data;
    REQUIRE(d.neighbours.size() == neighbour_code::kCount);
    for (std::size_t i = 0; i < d.neighbours.size(); ++i) {
        CHECK(d.neighbours[i].code == i);
        CHECK(d.neighbours[i].id == kNeighbourIds[i]);
    }
    const Neighbour& alto = d.neighbours[neighbour_code::kAltoDoCastro];
    CHECK(alto.kind == neighbour_code::kSimulated);
    CHECK(alto.kinship == 90);
    CHECK(alto.site == "alto_do_castro");
    // The bearings corrected by Iria (17-12).
    CHECK(d.neighbours[neighbour_code::kMeira].bearing_deg == 210);
    CHECK(d.neighbours[neighbour_code::kCastroloureiro].bearing_deg == 21);
    CHECK(d.neighbours[neighbour_code::kMontesandeu].fire == neighbour_code::kFireAcrossRiver);
    const Neighbour& vite = d.neighbours[neighbour_code::kCastrovite];
    CHECK(vite.scale == conflict_scale::kC);
    CHECK(vite.distance_m == 21000);
    CHECK(vite.theft == neighbour_code::kTheftOutside);
    CHECK(vite.mediate_weight == Fixed::zero());
    CHECK(vite.site.empty());  // not in yacimientos.json yet (P664)
    for (std::uint8_t c = neighbour_code::kOutsideCoast; c < neighbour_code::kCount; ++c) {
        CHECK(d.neighbours[c].kind == neighbour_code::kGroup);
        CHECK(d.neighbours[c].kinship == 0);
        CHECK(d.neighbours[c].size == 0);
    }
    REQUIRE(d.ruins.size() == 1);
    CHECK(d.ruins[0].id == "sebil");
    CHECK(d.ruins[0].bearing_deg == 147);
    CHECK(d.params.hunger_threshold == 60);
    CHECK(d.params.theft_gap_days == 60);
    CHECK(d.params.theft_year_district == Fixed::ratio(15, 100));
    CHECK(d.fingerprint != 0);

    const auto parse = [&](const std::string& text) { return neighbours_from_json(parsed(text), table); };
    CHECK(parse(read_file(kDataDir + "/vecinos.json")).data->fingerprint == d.fingerprint);
    CHECK(parse(with("vecinos.json", "\"rumbo_grados\": 210", "\"rumbo_grados\": 211")).data->fingerprint !=
          d.fingerprint);
    CHECK_FALSE(parse(with("vecinos.json", "\"codigo\": 2", "\"codigo\": 3")));
    CHECK_FALSE(parse(with("vecinos.json", "\"yacimiento\": \"meira\"", "\"yacimiento\": \"nada\"")));
    CHECK_FALSE(parse(with("vecinos.json", "\"escala\": \"B\"", "\"escala\": \"A\"")));
    CHECK_FALSE(parse(with("vecinos.json", "\"clase\": \"grupo\"", "\"clase\": \"castro\"")));  // no size
    CHECK_FALSE(parse(with("vecinos.json", "\"id\": \"hambre_umbral\"", "\"id\": \"fama_alta\"")));
    CHECK_FALSE(parse(R"({"esquema": "vecinos", "registros": []})"));
}

TEST_CASE("Conflict data: causes and outcomes add up by scale, and the rest loads") {
    const ConflictLoadResult loaded = load_conflicts(kDataDir + "/conflictos.json");
    REQUIRE_MESSAGE(loaded, loaded.error);
    const ConflictData& d = *loaded.data;
    for (std::size_t i = 0; i < conflict_code::kCauses; ++i) CHECK(d.causes[i].id == kConflictCauseIds[i]);
    for (std::size_t i = 0; i < conflict_code::kOutcomes; ++i) CHECK(d.outcomes[i].id == kConflictOutcomeIds[i]);
    for (std::size_t i = 0; i < conflict_code::kFactors; ++i) CHECK(d.factors[i].id == kConflictFactorIds[i]);
    CHECK(d.causes[conflict_code::kCauseCouples].delivery == conflict_code::kC2);
    CHECK(d.causes[conflict_code::kCauseStrayCattle].busy_months == 0b0000'1111'1100);  // March-August
    CHECK_FALSE(d.causes[conflict_code::kCauseFire].shares.present[conflict_scale::kA]);
    CHECK(d.causes[conflict_code::kCauseTheft].weight == 3);  // P665: 2 for one small head
    CHECK(d.causes[conflict_code::kCauseTheft].weight_small == 2);
    CHECK(d.causes[conflict_code::kCauseRevenge].weight_from_origin);
    CHECK(d.outcomes[conflict_code::kFight].opens_conflict);
    const ConflictFactor& kin = d.factors[conflict_code::kFactorKinship];
    CHECK(kin.multiplier[conflict_code::kAgreement] == Fixed::from_int(2));
    CHECK(kin.multiplier[conflict_code::kOath] == Fixed::one());
    CHECK(d.compensation[3].pays_in == conflict_code::kPayCattle);
    CHECK(d.compensation[3].typical_min == 3);
    CHECK(d.compensation[3].typical_max == 6);
    CHECK(d.compensation[1].workdays_max == 6);
    CHECK(d.violence[conflict_scale::kC].death == Fixed::ratio(35, 1000));  // stage 4a calibration (ADR 0063 §17)
    CHECK(d.params.settle_price_life == 25);
    CHECK(d.params.vote_kin_stance == Fixed::ratio(1, 2));
    CHECK(d.params.vote_party_pull == Fixed::zero());
    CHECK(d.params.revenge_small_heads == 2);
    CHECK(d.params.inside_open_max == 5);
    CHECK(d.params.shunning_days == 365);
    CHECK(d.params.neighbour_mediates == Fixed::ratio(15, 100));  // P752

    const auto parse = [](const std::string& text) { return conflicts_from_json(parsed(text)); };
    CHECK(parse(read_file(kDataDir + "/conflictos.json")).data->fingerprint == d.fingerprint);
    CHECK_FALSE(parse(with("conflictos.json", "\"A\": 0.3,", "\"A\": 0.35,")));  // A no longer adds up
    CHECK_FALSE(parse(with("conflictos.json", "\"golpe\": 0.56", "\"golpe\": 0.5")));
    CHECK_FALSE(parse(with("conflictos.json", "\"apartar\": 3", "\"nada\": 3")));
    CHECK_FALSE(parse(with("conflictos.json", "\"disparador\": \"fiesta\"", "\"disparador\": \"boda\"")));
    // P750: the revenge's payment, missing or out of range.
    CHECK_FALSE(parse(with("conflictos.json", "\"id\": \"venganza_pago_menores\"", "\"id\": \"hambre_robado\"")));
    CHECK_FALSE(parse(with("conflictos.json", "\"unidad\": \"cabezas\",\n      \"valor\": 2,",
                           "\"unidad\": \"cabezas\",\n      \"valor\": 11,")));
    CHECK_FALSE(parse(with("conflictos.json", "\"peso\": 4,", "\"peso\": 3,")));  // weight 3 twice
    CHECK_FALSE(parse(with("conflictos.json", "\"valor\": 25,", "\"valor\": 12,")));  // life cheaper than grave
}

TEST_CASE("Conflict data: the war of G1 loads with P608, P660 and P661") {
    const WarLoadResult loaded = load_war(kDataDir + "/guerra.json");
    REQUIRE_MESSAGE(loaded, loaded.error);
    const WarData& d = *loaded.data;
    const Stance& alert = d.stances[war_code::kAlert];
    CHECK(alert.detection == 30);
    CHECK(alert.theft == Fixed::ratio(7, 10));
    CHECK(alert.lookout);
    CHECK(d.stances[war_code::kBesieged].delivery == war_code::kG3);
    CHECK(d.roles[war_code::kRoleParty].men_only);
    CHECK(d.roles[war_code::kRoleParty].asked);
    CHECK(d.roles[war_code::kRoleParty].age_min == 16);
    CHECK(d.wounds[war_code::kStab].bed);
    // Roi's review (P665, P666): «aviso» from 14; the infected cut lasts twice
    // as long, a week in bed; sequels by wound.
    CHECK(d.roles[war_code::kRoleRunner].age_min == 14);
    CHECK(d.wounds[war_code::kCut].infection_days == Fixed::from_int(2));
    CHECK(d.wounds[war_code::kStab].infection_days == Fixed::ratio(3, 2));  // P780
    CHECK(d.wounds[war_code::kCut].infection_bed_days == 7);
    CHECK(d.wounds[war_code::kCut].sequel == Fixed::ratio(8, 100));  // P1044 (ADR 0063 §19.1)
    CHECK(d.wounds[war_code::kCut].sequel_infected == Fixed::ratio(15, 100));
    CHECK(d.wounds[war_code::kStab].sequel == Fixed::ratio(20, 100));
    CHECK(d.wounds[war_code::kBlow].sequel == Fixed::zero());
    CHECK(d.params.target_weight_cattle == 3);
    CHECK(d.params.target_weight_small == 1);
    CHECK(d.params.neighbour_hunting_min == 2);
    CHECK(d.params.neighbour_hunting_max == 5);
    CHECK(d.params.ask_cap == Fixed::ratio(6, 10));

    const auto parse = [](const std::string& text) { return war_from_json(parsed(text)); };
    CHECK(parse(read_file(kDataDir + "/guerra.json")).data->fingerprint == d.fingerprint);
    CHECK_FALSE(parse(with("guerra.json", "\"id\": \"cercados\"", "\"id\": \"sitiados\"")));
    CHECK_FALSE(parse(with("guerra.json", "\"sexo\": \"hombre\"", "\"sexo\": \"mujer\"")));
    // E14 (Iria, <contenido>): nobody under 14 may ask to go with a party (W12).
    CHECK_FALSE(parse(with("guerra.json", "\"id\": \"pedir_edad_min\",\n      \"tipo\": \"parametro\",\n      \"unidad\": \"anios\",\n      \"valor\": 14",
                           "\"id\": \"pedir_edad_min\",\n      \"tipo\": \"parametro\",\n      \"unidad\": \"anios\",\n      \"valor\": 12")));
    CHECK_FALSE(parse(with("guerra.json", "\"unidad\": \"personas\"", "\"unidad\": \"gente\"")));
    CHECK_FALSE(parse(R"({"esquema": "guerra", "registros": []})"));
}

TEST_CASE("Conflict data: the codes of C1 + G1 are reserved and still unknown to the world") {
    // Orders 800-809, 820-839 and the proposal 113 are reserved (ADR 0063 §3):
    // no system takes them yet, so the world keeps rejecting them as unknown.
    // Since stage 4a, 800, 802 and 803 are designed (the stance, the chase, the
    // encounter); since 4b, 801 (the role); since P1412, 804 (ir a por lo robado).
    for (std::uint32_t kind = order_kind::kFirstWar; kind <= order_kind::kLastWar; ++kind) {
        const bool stage_4 = kind == order_kind::kStance || kind == order_kind::kRole || kind == order_kind::kChase ||
                             kind == order_kind::kEncounter || kind == order_kind::kRaid;
        CHECK(order_kind::is_designed(kind) == stage_4);
    }
    // Since 0085 (the theft by situation), 826-829 are designed (826 and 827
    // only with the investigation's parameter take effect; the others wait);
    // since ADR 0104, 820 (mediar) and 824 (zanjar).
    for (std::uint32_t kind = order_kind::kFirstConflict; kind <= order_kind::kLastConflict; ++kind) {
        CHECK(order_kind::is_designed(kind) == (order_kind::is_theft(kind) || order_kind::is_plea(kind)));
    }
    CHECK(order_kind::is_plea(820));
    CHECK(order_kind::is_plea(824));
    CHECK(order_kind::kAccuse == 828);
    CHECK(order_kind::kAskAround == 829);
    CHECK(event_kind::kThievesChoice == 120);
    CHECK(event_kind::kCaseClosed == 125);
    CHECK(event_kind::kLastTheftEvent == 129);
    CHECK_FALSE(order_kind::is_proposal(order_kind::kSettleProposal));
    CHECK(event_kind::kConflictOpened == 52);
    CHECK(event_kind::kLastConflictEvent == 69);
    CHECK(prestige_code::kMediate == 6);
    CHECK(prestige_code::kEmptyWords == 10);
}
