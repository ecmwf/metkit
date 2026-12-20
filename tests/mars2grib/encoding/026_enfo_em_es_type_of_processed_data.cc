// SPDX-FileCopyrightText: 2026- European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0

#include <string>
#include <vector>

#include "eckit/config/LocalConfiguration.h"
#include "eckit/testing/Test.h"
#include "metkit/mars2grib/api/Mars2Grib.h"

namespace {

// The ensemble mean and standard deviation are derived from the control and the perturbed members. Their
// `typeOfProcessedData` is deduced from the type: it is not taken from the input GRIB.
void checkDerived(const std::string& type) {
    auto encoder = metkit::mars2grib::Mars2Grib();

    eckit::LocalConfiguration mars;
    mars.set("origin", "ecmf");
    mars.set("class", "od");
    mars.set("stream", "enfo");
    mars.set("type", type);
    mars.set("expver", "0001");
    mars.set("grid", "N200");
    mars.set("packing", "ccsds");
    mars.set("param", 130);
    mars.set("levtype", "pl");
    mars.set("levelist", 500);
    mars.set("date", 20261123);
    mars.set("time", 0);
    mars.set("step", 24);

    eckit::LocalConfiguration misc;
    misc.set("numberOfForecastsInEnsemble", 51L);

    std::vector<double> vals(213988, 237.15);

    const auto handle = encoder.encode(vals, mars, misc);

    // MARS
    EXPECT_EQUAL(handle->getString("stream"), "enfo");
    EXPECT_EQUAL(handle->getString("type"), type);

    // GRIB
    EXPECT_EQUAL(handle->getLong("typeOfProcessedData"), 5);  // Control and perturbed forecast products
    EXPECT_EQUAL(handle->getLong("numberOfForecastsInEnsemble"), 51);
}

}  // namespace

CASE("stream=enfo,type=em: control and perturbed forecast products") {
    checkDerived("em");
}

CASE("stream=enfo,type=es: control and perturbed forecast products") {
    checkDerived("es");
}

int main(int argc, char** argv) {
    return eckit::testing::run_tests(argc, argv);
}
