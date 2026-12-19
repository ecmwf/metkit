// SPDX-FileCopyrightText: 2026- European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0

/// Tests for `isRequestValidForConversion` (both dictionary types, the reason, step ranges, explicit timespan)
/// and for the base param of the model-error / increment types (type=me, 4i, eme: 200xxx -> xxx).

#include <cstddef>
#include <optional>
#include <sstream>
#include <string>
#include <utility>

#include "eckit/config/LocalConfiguration.h"
#include "eckit/exception/Exceptions.h"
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

CASE("mean2t24 (55) and mn2d24 (56) are 24h windows: not valid at step 0, timespan=24h afterwards") {
    const std::pair<long, long> params[] = {{55L, 228004L}, {56L, 235168L}};
    for (const auto& param : params) {
        // Named variables, not a structured binding: the EXPECT macros capture them in a lambda, which C++17 forbids
        const long legacy    = param.first;
        const long converted = param.second;
        auto atZero = field("oper", "fc", "sfc", legacy);
        atZero.set("step", 0L);
        const auto validity = isRequestValidForConversion(atZero);
        EXPECT(!validity.valid);
        EXPECT_EQUAL(validity.reason, "param=" + std::to_string(legacy) +
                                          " is a statistic over a 24h window, and no window ends at step 0");
        EXPECT_THROWS(metkit::mars2mars::Mars2Mars{}.convert(atZero));

        // A single step and a step range (the data path) give the same field
        auto single = field("oper", "fc", "sfc", legacy);
        single.set("step", 24L);
        auto range = field("oper", "fc", "sfc", legacy);
        range.set("step", "0-24");
        for (const auto& mars : {single, range}) {
            EXPECT(isRequestValidForConversion(mars).valid);
            const auto result = metkit::mars2mars::Mars2Mars{}.convert(mars);
            EXPECT_EQUAL(result.mars.getLong("param"), converted);
            EXPECT_EQUAL(result.mars.getString("timespan"), "24h");
            EXPECT_EQUAL(result.mars.getLong("step"), 24L);
        }
    }
}

CASE("type=me, 4i and eme: the validity check judges the base param of a difference param") {
    for (const std::string type : {"me", "4i", "eme"}) {
        // 200121 -> 121 (mx2t6, 6h window), 200049 -> 49 (10fg, since the previous post-processing)
        for (const long param : {200121L, 200049L}) {
            auto atZero = field("elda", type, "sfc", param);
            atZero.set("step", 0L);
            EXPECT(!isRequestValidForConversion(atZero).valid);
            EXPECT_THROWS(metkit::mars2mars::Mars2Mars{}.convert(atZero));
        }

        auto atSix = field("elda", type, "sfc", 200121);
        atSix.set("step", 6L);
        EXPECT(isRequestValidForConversion(atSix).valid);

        // The reason names the param of the request, not the base param
        auto named = field("elda", type, "sfc", 200121);
        named.set("step", 0L);
        EXPECT_EQUAL(isRequestValidForConversion(named).reason,
                     "param=200121 is a statistic over a 6h window, and no window ends at step 0");
    }

    // Other types keep the param of table 200 as it is, so it is not a windowed statistic
    auto other = field("oper", "an", "sfc", 200121);
    other.set("step", 0L);
    EXPECT(isRequestValidForConversion(other).valid);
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

CASE("type=me, 4i and eme: every difference param of table 200 is converted exactly as its base param") {
    // Every param the rule touches (200001-200255), on a model level at step 0 and on the surface at step 6 (where
    // the windowed statistics have a window): same validity, and then the same converted keys or the same failure
    const auto str = [](const eckit::LocalConfiguration& config) {
        std::ostringstream out;
        out << config;
        return out.str();
    };

    const auto request = [](const std::string& type, const std::string& levtype, long step, long param) {
        auto mars = field("elda", type, levtype, param);
        if (levtype == "ml") {
            mars.set("levelist", 1L);
        }
        mars.set("step", step);
        return mars;
    };

    const std::pair<std::string, long> contexts[] = {{"ml", 0L}, {"sfc", 0L}, {"sfc", 6L}};

    std::size_t converted = 0;
    for (const std::string type : {"me", "4i", "eme"}) {
        for (const auto& [levtype, step] : contexts) {
            for (long base = 1; base <= 255; ++base) {
                const auto difference = request(type, levtype, step, 200000 + base);
                const auto plain      = request(type, levtype, step, base);

                const bool valid = isRequestValidForConversion(plain).valid;
                EXPECT_EQUAL(isRequestValidForConversion(difference).valid, valid);

                std::optional<metkit::mars2mars::Mars2MarsResult<eckit::LocalConfiguration>> expected;
                try {
                    expected = metkit::mars2mars::Mars2Mars{}.convert(plain);
                }
                catch (const eckit::Exception&) {
                    // e.g. not valid for conversion, or no output schedule for the context
                }

                if (!expected) {
                    EXPECT(!valid || levtype == "sfc");
                    EXPECT_THROWS(metkit::mars2mars::Mars2Mars{}.convert(difference));
                    continue;
                }

                EXPECT(valid);
                const auto result = metkit::mars2mars::Mars2Mars{}.convert(difference);
                EXPECT_EQUAL(str(result.mars), str(expected->mars));
                EXPECT_EQUAL(str(result.misc), str(expected->misc));
                EXPECT(result.mars.getLong("param") / 1000 != 200);
                ++converted;
            }
        }
    }

    // Nearly all of them convert: the comparison above is not vacuous
    EXPECT(converted > 3 * 3 * 200);
}

CASE("type=me, 4i and eme: only the params of table 200 (200001-200255) are difference params") {
    for (const std::string type : {"me", "4i", "eme"}) {
        for (const long param : {200000L, 200256L, 200999L}) {
            auto mars = field("elda", type, "ml", param);
            mars.set("levelist", 1L);
            mars.set("step", 0L);
            EXPECT_EQUAL(metkit::mars2mars::Mars2Mars{}.convert(mars).mars.getLong("param"), param);
        }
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
