// SPDX-FileCopyrightText: 2026- European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0

#include <vector>

#include "eckit/config/LocalConfiguration.h"
#include "eckit/testing/Test.h"
#include "metkit/mars2grib/api/Mars2Grib.h"
#include "metkit/mars2mars/api/Mars2Mars.h"

namespace {

// Model errors of a member of the ensemble of data assimilations (stream=elda,type=eme): Fourier coefficients of the
// model error (local definition 45, which also holds the 4D-Var window keys) of an individual member (PDT 4.1).
void checkMember(long number, long expectedTypeOfEnsembleForecast) {
    auto encoder = metkit::mars2grib::Mars2Grib();

    eckit::LocalConfiguration mars;
    mars.set("origin", "ecmf");
    mars.set("class", "od");
    mars.set("stream", "elda");
    mars.set("type", "eme");
    mars.set("expver", "0001");
    mars.set("grid", "N200");
    mars.set("packing", "ccsds");
    mars.set("param", 260360);
    mars.set("levtype", "sol");
    mars.set("levelist", 1);
    mars.set("date", 20261123);
    mars.set("time", 900);
    mars.set("anoffset", 12);
    mars.set("step", 0);
    mars.set("number", number);
    mars.set("coeffindex", 2);

    eckit::LocalConfiguration misc;
    misc.set("numberOfFourierCoefficients", 3L);
    misc.set("modelErrorType", 0L);
    misc.set("lengthOfTimeWindow", 12L);

    std::vector<double> vals(213988, 0.25);

    const auto handle = encoder.encode(vals, mars, misc);

    // MARS
    EXPECT_EQUAL(handle->getString("stream"), "elda");
    EXPECT_EQUAL(handle->getString("type"), "eme");
    EXPECT_EQUAL(handle->getLong("number"), number);
    EXPECT_EQUAL(handle->getLong("anoffset"), 12);
    EXPECT_EQUAL(handle->getLong("coeffindex"), 2);

    // Section 2
    EXPECT_EQUAL(handle->getLong("grib2LocalSectionNumber"), 45);
    EXPECT_EQUAL(handle->getLong("fourierCoefficientIndex"), 2);
    EXPECT_EQUAL(handle->getLong("numberOfFourierCoefficients"), 3);
    EXPECT_EQUAL(handle->getLong("modelErrorType"), 0);
    EXPECT_EQUAL(handle->getLong("offsetToEndOf4DvarWindow"), 12);
    EXPECT_EQUAL(handle->getLong("lengthOf4DvarWindow"), 12);

    // Section 1 and 4
    EXPECT_EQUAL(handle->getLong("typeOfProcessedData"), 0);      // Analysis
    EXPECT_EQUAL(handle->getLong("typeOfGeneratingProcess"), 0);  // Analysis
    EXPECT_EQUAL(handle->getLong("productDefinitionTemplateNumber"), 1);
    EXPECT_EQUAL(handle->getLong("perturbationNumber"), number);
    EXPECT_EQUAL(handle->getLong("typeOfEnsembleForecast"), expectedTypeOfEnsembleForecast);
}

}  // namespace

CASE("stream=elda,type=eme: local definition 45 with the 4D-Var window, member in PDT 4.1") {
    checkMember(0, 5);
    checkMember(11, 6);
}

// From the pre-MTG2 request: the difference param 200139 on a model level is converted to the base param on the soil
// layer (mars2mars), and that request is then encoded.
CASE("stream=elda,type=eme: the archived difference param (200139 on ml) is converted and encoded") {
    eckit::LocalConfiguration legacy;
    legacy.set("origin", "ecmf");
    legacy.set("class", "od");
    legacy.set("stream", "elda");
    legacy.set("type", "eme");
    legacy.set("expver", "0001");
    legacy.set("grid", "N200");
    legacy.set("packing", "ccsds");
    legacy.set("param", 200139);
    legacy.set("levtype", "ml");
    legacy.set("levelist", 1);
    legacy.set("date", 20261123);
    legacy.set("time", 900);
    legacy.set("anoffset", 12);
    legacy.set("step", 0);
    legacy.set("number", 11);
    legacy.set("coeffindex", 2);

    eckit::LocalConfiguration legacyMisc;
    legacyMisc.set("numberOfFourierCoefficients", 3L);
    legacyMisc.set("modelErrorType", 0L);
    legacyMisc.set("lengthOfTimeWindow", 12L);

    EXPECT(metkit::mars2mars::isRequestValidForConversion(legacy).valid);
    const auto converted = metkit::mars2mars::Mars2Mars{}.convert(legacy, legacyMisc);

    EXPECT_EQUAL(converted.mars.getLong("param"), 260360);
    EXPECT_EQUAL(converted.mars.getString("levtype"), "sol");
    EXPECT_EQUAL(converted.mars.getLong("levelist"), 1);

    std::vector<double> vals(213988, 0.25);
    const auto handle = metkit::mars2grib::Mars2Grib().encode(vals, converted.mars, converted.misc);

    EXPECT_EQUAL(handle->getString("type"), "eme");
    EXPECT_EQUAL(handle->getLong("param"), 260360);
    EXPECT_EQUAL(handle->getString("levtype"), "sol");
    EXPECT_EQUAL(handle->getLong("levelist"), 1);
    EXPECT_EQUAL(handle->getLong("number"), 11);
    EXPECT_EQUAL(handle->getLong("grib2LocalSectionNumber"), 45);
    EXPECT_EQUAL(handle->getLong("fourierCoefficientIndex"), 2);
    EXPECT_EQUAL(handle->getLong("typeOfProcessedData"), 0);  // Analysis
}

int main(int argc, char** argv) {
    return eckit::testing::run_tests(argc, argv);
}
