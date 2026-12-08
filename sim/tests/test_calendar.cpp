#include <doctest.h>

#include "galsim/calendar.hpp"

using namespace galsim;

TEST_CASE("BCE years map to astronomical numbering") {
    CHECK(from_bce(1) == 0);
    CHECK(from_bce(137) == -136);
    CHECK(format_year_es(-136) == "137 a. C.");
    CHECK(format_year_es(0) == "1 a. C.");
    CHECK(format_year_es(1) == "1 d. C.");
    CHECK(format_year_es(14) == "14 d. C.");
}

TEST_CASE("Crossing from 1 BCE to 1 CE takes exactly one year") {
    const Date d = date_from_days(from_bce(1), kDaysPerYear);
    CHECK(d.year == 1);
    CHECK(d.day_of_year == 0);
    CHECK(format_date_es(d) == "1 de enero de 1 d. C.");
}

TEST_CASE("date_from_days and days_since are inverse, also backwards") {
    const std::int32_t start = from_bce(500);
    for (std::int64_t days : {-1000LL, -365LL, -1LL, 0LL, 1LL, 364LL, 365LL, 36500LL}) {
        const Date d = date_from_days(start, days);
        CHECK(d.day_of_year >= 0);
        CHECK(d.day_of_year < kDaysPerYear);
        CHECK(days_since(start, d) == days);
    }
    const Date before = date_from_days(start, -1);
    CHECK(before.year == start - 1);
    CHECK(before.day_of_year == 364);
}

TEST_CASE("Months and days of month") {
    CHECK(month_of(0) == 0);
    CHECK(day_of_month(0) == 1);
    CHECK(month_of(31) == 1);     // 1 February
    CHECK(day_of_month(58) == 28);  // 28 February
    CHECK(month_of(59) == 2);     // 1 March
    CHECK(month_of(364) == 11);
    CHECK(day_of_month(364) == 31);
    CHECK(format_date_es(Date{from_bce(61), 171}) == "21 de junio de 61 a. C.");
}

TEST_CASE("Astronomical seasons") {
    CHECK(season_of(0) == Season::Winter);
    CHECK(season_of(77) == Season::Winter);
    CHECK(season_of(78) == Season::Spring);
    CHECK(season_of(171) == Season::Summer);
    CHECK(season_of(264) == Season::Autumn);
    CHECK(season_of(353) == Season::Autumn);
    CHECK(season_of(354) == Season::Winter);
    CHECK(std::string(season_name_es(Season::Autumn)) == "otoño");
}
