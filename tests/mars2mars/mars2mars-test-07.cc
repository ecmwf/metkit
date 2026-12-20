// SPDX-FileCopyrightText: 2026- European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0

/// Climatological (174) and forecast (243) albedo map to different GRIB2 parameters (ECC-2392).

#include <string>
#include <utility>
#include <vector>

#include "eckit/config/LocalConfiguration.h"
#include "eckit/testing/Test.h"

#include "metkit/mars2mars/api/Mars2Mars.h"

namespace {

metkit::mars2mars::Mars2MarsResult<eckit::LocalConfiguration> convert(long param, const std::string& type, long step) {
    eckit::LocalConfiguration mars;
    mars.set("class", "od");
    mars.set("stream", "oper");
    mars.set("type", type);
    mars.set("expver", "0001");
    mars.set("date", 20261119L);
    mars.set("time", 0L);
    mars.set("levtype", "sfc");
    mars.set("param", param);
    mars.set("step", step);
    return metkit::mars2mars::Mars2Mars{}.convert(mars);
}

}  // namespace

CASE("climatological albedo (174 al) is 260701 alc, typeOfGeneratingProcess 9, in percent") {
    const std::vector<std::pair<std::string, long>> fields{{"an", 0L}, {"fc", 24L}, {"fc", 144L}};
    for (const auto& field : fields) {
        const auto result = convert(174, field.first, field.second);
        EXPECT_EQUAL(result.mars.getLong("param"), 260701L);
        EXPECT_EQUAL(result.misc.getLong("typeOfGeneratingProcess"), 9L);
    }
}

CASE("forecast albedo (243 fal) stays 260509, a different key from the climatological albedo") {
    const auto fal = convert(243, "fc", 24L);
    const auto al  = convert(174, "fc", 24L);
    EXPECT_EQUAL(fal.mars.getLong("param"), 260509L);
    EXPECT(!fal.misc.has("typeOfGeneratingProcess"));
    EXPECT(fal.mars.getLong("param") != al.mars.getLong("param"));
}

int main(int argc, char** argv) {
    return eckit::testing::run_tests(argc, argv);
}
