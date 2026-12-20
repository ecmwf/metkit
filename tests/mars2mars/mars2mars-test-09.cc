// SPDX-FileCopyrightText: 2026- European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0

/// ecPoint weather types (type=gwt) are archived under the precipitation parameter 228. Their values are codes,
/// so the parameter is mapped to 228228 without the precipitation unit scaling (m -> kg m-2).

#include <string>

#include "eckit/config/LocalConfiguration.h"
#include "eckit/testing/Test.h"

#include "metkit/mars2mars/api/Mars2Mars.h"

namespace {

metkit::mars2mars::Mars2MarsResult<eckit::LocalConfiguration> convert(const std::string& type) {
    eckit::LocalConfiguration mars;
    mars.set("class", "od");
    mars.set("stream", "oper");
    mars.set("type", type);
    mars.set("expver", "0001");
    mars.set("date", 20261216L);
    mars.set("time", 0L);
    mars.set("levtype", "sfc");
    mars.set("param", 228L);
    mars.set("step", 24L);
    return metkit::mars2mars::Mars2Mars{}.convert(mars);
}

}  // namespace

CASE("weather types (gwt) map 228 to 228228 without scaling the values") {
    const auto result = convert("gwt");
    EXPECT_EQUAL(result.mars.getLong("param"), 228228L);
    EXPECT(!result.misc.has("scaleValuesBy"));
}

CASE("precipitation (fc) and bias-corrected precipitation (gbf) are still scaled by 1000") {
    for (const std::string type : {"fc", "gbf"}) {
        const auto result = convert(type);
        EXPECT_EQUAL(result.mars.getLong("param"), 228228L);
        EXPECT_EQUAL(result.misc.getDouble("scaleValuesBy"), 1000.0);
    }
}

int main(int argc, char** argv) {
    return eckit::testing::run_tests(argc, argv);
}
