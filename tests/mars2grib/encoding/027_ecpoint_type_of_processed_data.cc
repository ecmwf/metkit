// SPDX-FileCopyrightText: 2026- European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0

#include <string>
#include <vector>

#include "eckit/config/LocalConfiguration.h"
#include "eckit/testing/Test.h"
#include "metkit/mars2grib/api/Mars2Grib.h"

namespace {

// ecPoint (type=gbf: bias-corrected rainfall, type=gwt: weather types) is a product of the forecast it is based on,
// and its `typeOfProcessedData` follows that forecast: it is deduced, not taken from the input GRIB.
//  - stream=oper of class=od and class=rd: the control forecast (member 0 of the ensemble)
//  - stream=enfo: one product per perturbed member
eckit::LocalConfiguration ecPointRequest(const std::string& klass, const std::string& stream, const std::string& type) {
    eckit::LocalConfiguration mars;
    mars.set("origin", "ecmf");
    mars.set("class", klass);
    mars.set("stream", stream);
    mars.set("type", type);
    mars.set("expver", "0001");
    mars.set("grid", "N200");
    mars.set("packing", type == "gwt" ? "ieee" : "ccsds");  // weather types are codes
    mars.set("param", 228228);
    mars.set("levtype", "sfc");
    mars.set("date", 20261216);
    mars.set("time", 0);
    mars.set("step", 6);
    mars.set("timespan", "6h");
    return mars;
}

void checkOper(const std::string& klass, const std::string& type) {
    auto encoder = metkit::mars2grib::Mars2Grib();

    eckit::LocalConfiguration misc;
    misc.set("numberOfForecastsInEnsemble", 51L);

    std::vector<double> vals(213988, 1.0);

    const auto handle = encoder.encode(vals, ecPointRequest(klass, "oper", type), misc);

    // MARS
    EXPECT_EQUAL(handle->getString("stream"), "oper");
    EXPECT_EQUAL(handle->getString("type"), type);

    // GRIB
    EXPECT_EQUAL(handle->getLong("typeOfProcessedData"), 3);  // Control forecast products
    EXPECT_EQUAL(handle->getLong("perturbationNumber"), 0);
    EXPECT_EQUAL(handle->getLong("numberOfForecastsInEnsemble"), 51);
}

void checkEnfo(const std::string& type) {
    auto encoder = metkit::mars2grib::Mars2Grib();

    auto mars = ecPointRequest("od", "enfo", type);
    mars.set("number", 7);

    eckit::LocalConfiguration misc;
    misc.set("numberOfForecastsInEnsemble", 51L);

    std::vector<double> vals(213988, 1.0);

    const auto handle = encoder.encode(vals, mars, misc);

    // MARS
    EXPECT_EQUAL(handle->getString("stream"), "enfo");
    EXPECT_EQUAL(handle->getString("type"), type);
    EXPECT_EQUAL(handle->getLong("number"), 7);

    // GRIB
    EXPECT_EQUAL(handle->getLong("typeOfProcessedData"), 4);  // Perturbed forecast products
    EXPECT_EQUAL(handle->getLong("perturbationNumber"), 7);
    EXPECT_EQUAL(handle->getLong("numberOfForecastsInEnsemble"), 51);
}

}  // namespace

CASE("class=od,stream=oper,type=gbf: of the control forecast") {
    checkOper("od", "gbf");
}

CASE("class=od,stream=oper,type=gwt: of the control forecast") {
    checkOper("od", "gwt");
}

CASE("class=rd,stream=oper,type=gbf: of the control forecast, as class=od") {
    checkOper("rd", "gbf");
}

CASE("class=rd,stream=oper,type=gwt: of the control forecast, as class=od") {
    checkOper("rd", "gwt");
}

CASE("stream=enfo,type=gbf: of a perturbed member") {
    checkEnfo("gbf");
}

CASE("stream=enfo,type=gwt: of a perturbed member") {
    checkEnfo("gwt");
}

int main(int argc, char** argv) {
    return eckit::testing::run_tests(argc, argv);
}
