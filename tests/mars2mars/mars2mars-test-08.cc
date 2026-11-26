// SPDX-FileCopyrightText: 2026- European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0

/// Tests for `isRequestValidForConversion` (both dictionary types, the reason, step ranges, explicit timespan)
/// and for the base param of the model-error / increment types (type=me, 4i, eme: 200xxx -> xxx).

#include <string>

#include "eckit/config/LocalConfiguration.h"
#include "eckit/testing/Test.h"

#include "metkit/mars/MarsRequest.h"
#include "metkit/mars2mars/api/Mars2Mars.h"

namespace {

using metkit::mars2mars::isRequestValidForConversion;

eckit::LocalConfiguration field(const std::string& stream, const std::string& type, const std::string& levtype,
                                long param) {
    eckit::LocalConfiguration mars;
    mars.set("class", "od");
    mars.set("stream", stream);
    mars.set("type", type);
    mars.set("expver", "0001");
    mars.set("date", 20261123L);
    mars.set("time", 0L);
    mars.set("levtype", levtype);
    mars.set("param", param);
    return mars;
}

metkit::mars::MarsRequest request(const std::string& param, const std::string& step) {
    metkit::mars::MarsRequest mars{"retrieve"};
    mars.setValue("class", "od");
    mars.setValue("stream", "oper");
    mars.setValue("type", "fc");
    mars.setValue("expver", "0001");
    mars.setValue("date", "20261123");
    mars.setValue("time", "0000");
    mars.setValue("levtype", "sfc");
    mars.setValue("param", param);
    mars.setValue("step", step);
    return mars;
}

}  // namespace

CASE("a statistic over a time window at step 0 is not valid, with the reason") {
    auto fixed = field("oper", "fc", "sfc", 121);
    fixed.set("step", 0L);
    const auto fixedValidity = isRequestValidForConversion(fixed);
    EXPECT(!fixedValidity.valid);
    EXPECT(!fixedValidity);
    EXPECT_EQUAL(fixedValidity.reason, "param=121 is a statistic over a 6h window, and no window ends at step 0");

    auto sinceLast = field("oper", "fc", "sfc", 49);
    sinceLast.set("step", 0L);
    const auto sinceLastValidity = isRequestValidForConversion(sinceLast);
    EXPECT(!sinceLastValidity.valid);
    EXPECT_EQUAL(sinceLastValidity.reason,
                 "param=49 is a statistic since the previous post-processing step, and no window ends at step 0");
}

CASE("the same fields after step 0, and other fields at step 0, are valid with an empty reason") {
    for (const long param : {121L, 49L}) {
        auto mars = field("oper", "fc", "sfc", param);
        mars.set("step", 6L);
        const auto validity = isRequestValidForConversion(mars);
        EXPECT(validity.valid);
        EXPECT(validity.reason.empty());
    }

    // instantaneous (2t) and accumulated since the start (tp)
    for (const long param : {167L, 228L}) {
        auto mars = field("oper", "fc", "sfc", param);
        mars.set("step", 0L);
        EXPECT(isRequestValidForConversion(mars).valid);
    }
}

CASE("a step range is judged on its end step") {
    auto ending = field("oper", "fc", "sfc", 121);
    ending.set("step", "0-6");
    EXPECT(isRequestValidForConversion(ending).valid);

    auto zeroLength = field("oper", "fc", "sfc", 121);
    zeroLength.set("step", "0-0");
    EXPECT(!isRequestValidForConversion(zeroLength).valid);
}

CASE("an explicit fixed timespan at step 0 is not valid; none and fs are") {
    for (const std::string timespan : {"1h", "3h", "24h"}) {
        auto mars = field("oper", "fc", "sfc", 167);
        mars.set("step", 0L);
        mars.set("timespan", timespan);
        const auto validity = isRequestValidForConversion(mars);
        EXPECT(!validity.valid);
        EXPECT_EQUAL(validity.reason, "timespan=" + timespan + " is a time window, and no window ends at step 0");
    }
    for (const std::string timespan : {"none", "fs"}) {
        auto mars = field("oper", "fc", "sfc", 167);
        mars.set("step", 0L);
        mars.set("timespan", timespan);
        EXPECT(isRequestValidForConversion(mars).valid);
    }
}

CASE("a request without param or without step is valid") {
    eckit::LocalConfiguration tracks;
    tracks.set("class", "od");
    tracks.set("stream", "oper");
    tracks.set("type", "tf");
    EXPECT(isRequestValidForConversion(tracks).valid);

    EXPECT(isRequestValidForConversion(field("oper", "an", "sfc", 121)).valid);
}

CASE("MarsRequest gives the same answer as LocalConfiguration") {
    EXPECT(!isRequestValidForConversion(request("121", "0")).valid);
    EXPECT(!isRequestValidForConversion(request("49", "0")).valid);
    EXPECT(isRequestValidForConversion(request("121", "6")).valid);
    EXPECT(isRequestValidForConversion(request("121", "0-6")).valid);
    EXPECT(isRequestValidForConversion(request("167", "0")).valid);
    EXPECT_EQUAL(isRequestValidForConversion(request("228026", "0")).reason,
                 "param=228026 is a statistic over a 3h window, and no window ends at step 0");
}

CASE("convert throws for a request that is not valid for conversion") {
    auto mars = field("oper", "fc", "sfc", 228026);
    mars.set("step", 0L);
    EXPECT_THROWS(metkit::mars2mars::Mars2Mars{}.convert(mars));
    EXPECT_THROWS(metkit::mars2mars::Mars2Mars{}.convert(request("228026", "0")));
}

CASE("type=me, 4i and eme: the difference param is replaced by its base param") {
    for (const std::string type : {"me", "4i", "eme"}) {
        for (const long base : {130L, 133L, 138L, 152L, 155L, 203L, 246L, 247L}) {
            auto mars = field("elda", type, "ml", 200000 + base);
            mars.set("levelist", 1L);
            mars.set("step", 0L);
            const auto result = metkit::mars2mars::Mars2Mars{}.convert(mars);
            EXPECT_EQUAL(result.mars.getLong("param"), base);
            EXPECT_EQUAL(result.mars.getString("levtype"), "ml");
        }
    }
}

CASE("type=me, 4i and eme: the base param is then converted like any other (200139 -> 139 -> 260360 on sol)") {
    for (const std::string type : {"me", "eme"}) {
        auto mars = field("elda", type, "ml", 200139);
        mars.set("levelist", 1L);
        mars.set("step", 0L);
        const auto result = metkit::mars2mars::Mars2Mars{}.convert(mars);
        EXPECT_EQUAL(result.mars.getLong("param"), 260360L);
        EXPECT_EQUAL(result.mars.getString("levtype"), "sol");
        EXPECT_EQUAL(result.mars.getLong("levelist"), 1L);
    }
}

CASE("other types keep a param of table 200 that has no mapping") {
    auto mars = field("oper", "an", "ml", 200246);
    mars.set("levelist", 1L);
    mars.set("step", 0L);
    EXPECT_EQUAL(metkit::mars2mars::Mars2Mars{}.convert(mars).mars.getLong("param"), 200246L);
}

int main(int argc, char** argv) {
    return eckit::testing::run_tests(argc, argv);
}
