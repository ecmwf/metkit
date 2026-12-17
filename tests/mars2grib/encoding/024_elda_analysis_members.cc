// SPDX-FileCopyrightText: 2026- European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0

#include <string>
#include <vector>

#include "eckit/config/LocalConfiguration.h"
#include "eckit/testing/Test.h"
#include "metkit/mars2grib/api/Mars2Grib.h"

namespace {

// Analysis products of the ensemble of data assimilations carry a member `number`, so they are encoded with the
// ensemble templates. Their `typeOfEnsembleForecast` follows the member, as for the forecast of that member.
void checkMember(const std::string& type, long number, long expectedTypeOfEnsembleForecast,
                 long expectedTypeOfProcessedData, const std::string& stream = "elda") {
    auto encoder = metkit::mars2grib::Mars2Grib();

    eckit::LocalConfiguration mars;
    mars.set("origin", "ecmf");
    mars.set("class", "od");
    mars.set("stream", stream);
    mars.set("type", type);
    mars.set("expver", "0001");
    mars.set("grid", "N200");
    mars.set("packing", "ccsds");
    mars.set("param", 130);
    mars.set("levtype", "pl");
    mars.set("levelist", 500);
    mars.set("date", 20261123);
    mars.set("time", 900);
    mars.set("anoffset", 12);
    mars.set("step", 0);
    mars.set("number", number);

    std::vector<double> vals(213988, 237.15);

    const auto handle = encoder.encode(vals, mars);

    // MARS
    EXPECT_EQUAL(handle->getString("stream"), stream);
    EXPECT_EQUAL(handle->getString("type"), type);
    EXPECT_EQUAL(handle->getLong("number"), number);
    EXPECT_EQUAL(handle->getLong("anoffset"), 12);

    // GRIB
    EXPECT_EQUAL(handle->getLong("productDefinitionTemplateNumber"), 1);
    EXPECT_EQUAL(handle->getLong("perturbationNumber"), number);
    EXPECT_EQUAL(handle->getLong("typeOfEnsembleForecast"), expectedTypeOfEnsembleForecast);
    EXPECT_EQUAL(handle->getLong("typeOfProcessedData"), expectedTypeOfProcessedData);
}

}  // namespace

CASE("stream=elda,type=an: member 0 is unperturbed, the others are perturbed") {
    checkMember("an", 0, 5, 0);
    checkMember("an", 50, 6, 0);
}

CASE("stream=elda,type=4v: member 0 is unperturbed, the others are perturbed") {
    checkMember("4v", 0, 5, 0);
    checkMember("4v", 10, 6, 0);
}

CASE("stream=elda,type=fc: member 0 is the control forecast, the others are perturbed forecasts") {
    checkMember("fc", 0, 5, 3);
    checkMember("fc", 50, 6, 4);
}

// Not specific to elda: a type=fc field with a member number other than 0 is a perturbed forecast in any stream
CASE("stream=enda,type=fc: member 0 is the control forecast, the others are perturbed forecasts") {
    checkMember("fc", 0, 5, 3, "enda");
    checkMember("fc", 7, 6, 4, "enda");
}

int main(int argc, char** argv) {
    return eckit::testing::run_tests(argc, argv);
}
