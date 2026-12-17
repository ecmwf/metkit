// SPDX-FileCopyrightText: 2026- European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0

/// @file   test_statistics_mappings.cc

#include <optional>

#include "eckit/testing/Test.h"

#include "metkit/mappings/statistics/StatisticsMappings.h"

namespace metkit::mappings::test {

using T = TypeOfStatisticalProcessing;

constexpr T kAllTypes[] = {T::Average,           T::Accumulation, T::Maximum, T::Minimum,
                           T::StandardDeviation, T::Severity,     T::Mode,    T::Instant};

// Larger than every paramId in the ecCodes GRIB2 definitions used (currently at most 482005).
constexpr Param kMaxParam = 1000000;

//----------------------------------------------------------------------------------------------------------------------

CASE("2t and its statistical variants") {
    EXPECT(isKnownParam(167));
    EXPECT(isKnownParam(237167));
    EXPECT(typeOfStatisticalProcessing(167) == T::Instant);
    EXPECT(isInstant(167));
    EXPECT(!isStatistical(167));
    EXPECT(paramInstant(167) == Param{167});

    EXPECT(paramVariant(167, T::Average) == Param{228004});
    EXPECT(paramVariant(167, T::Maximum) == Param{237167});
    EXPECT(paramVariant(167, T::Minimum) == Param{238167});
    EXPECT(paramVariant(167, T::StandardDeviation) == Param{239167});
    EXPECT(paramVariant(167, T::Accumulation) == std::nullopt);

    EXPECT(typeOfStatisticalProcessing(237167) == T::Maximum);
    EXPECT(isStatistical(237167));
    EXPECT(!isInstant(237167));
    EXPECT(paramInstant(237167) == Param{167});
    EXPECT(paramVariant(237167, T::Average) == Param{228004});
}

CASE("Total precipitation: ECMWF local, accumulated, no variants") {
    EXPECT(isKnownParam(228));
    EXPECT(typeOfStatisticalProcessing(228) == T::Accumulation);
    EXPECT(isStatistical(228));
    EXPECT(!isInstant(228));
    EXPECT(paramVariant(228, T::Accumulation) == Param{228});
    EXPECT(paramVariant(228, T::Average) == std::nullopt);
    EXPECT(paramInstant(228) == std::nullopt);
}

CASE("Precipitation type: Severity and Mode") {
    EXPECT(paramVariant(260015, T::Severity) == Param{260682});
    EXPECT(paramVariant(260015, T::Mode) == Param{260683});
    EXPECT(typeOfStatisticalProcessing(260683) == T::Mode);
    EXPECT(paramInstant(260682) == Param{260015});
}

CASE("Index products: statistical, without a TypeOfStatisticalProcessing") {
    EXPECT(isKnownParam(132044));
    EXPECT(isStatistical(132044));
    EXPECT(!isInstant(132044));
    EXPECT(typeOfStatisticalProcessing(132044) == std::nullopt);
    EXPECT(paramInstant(132044) == std::nullopt);
}

CASE("Unknown params") {
    // 4 and 210001 are only defined with discipline 192 (GRIB1 params in GRIB2), so they are not mapped.
    for (const Param param : {Param{-1}, Param{0}, Param{4}, Param{210001}, kMaxParam, Param{999999999}}) {
        EXPECT(!isKnownParam(param));
        EXPECT(typeOfStatisticalProcessing(param) == std::nullopt);
        EXPECT(paramInstant(param) == std::nullopt);
        EXPECT(!isInstant(param));
        EXPECT(!isStatistical(param));
        for (const T type : kAllTypes) {
            EXPECT(paramVariant(param, type) == std::nullopt);
        }
    }
    EXPECT(paramVariant(167, static_cast<T>(4)) == std::nullopt);  // not an enumerator
}

CASE("Every param is consistent with its variants") {
    std::size_t known = 0;
    std::size_t withVariants = 0;
    std::size_t failures = 0;

    for (Param param = 1; param < kMaxParam; ++param) {
        const auto type = typeOfStatisticalProcessing(param);

        failures += (isKnownParam(param) != (isInstant(param) || isStatistical(param))) ? 1 : 0;
        if (!isKnownParam(param)) {
            failures += type.has_value() ? 1 : 0;
            continue;
        }
        ++known;
        failures += (isInstant(param) == isStatistical(param)) ? 1 : 0;
        failures += (isInstant(param) != (type == T::Instant)) ? 1 : 0;
        failures += (paramInstant(param) != paramVariant(param, T::Instant)) ? 1 : 0;

        if (!type) {  // statistical, with a type not in the enum: no variants
            for (const T variant : kAllTypes) {
                failures += paramVariant(param, variant).has_value() ? 1 : 0;
            }
            continue;
        }

        // A param is its own variant of its type; every other variant has that type and leads back to param.
        failures += (paramVariant(param, *type) != param) ? 1 : 0;
        std::size_t variants = 0;
        for (const T variant : kAllTypes) {
            if (const auto other = paramVariant(param, variant)) {
                ++variants;
                failures += (typeOfStatisticalProcessing(*other) != variant) ? 1 : 0;
                failures += (paramVariant(*other, *type) != param) ? 1 : 0;
            }
        }
        withVariants += variants > 1 ? 1 : 0;
    }

    eckit::Log::info() << known << " known params, " << withVariants << " with statistical variants" << std::endl;
    EXPECT(known > 0);
    EXPECT(withVariants > 0);
    EXPECT_EQUAL(failures, 0);
}

//----------------------------------------------------------------------------------------------------------------------

}  // namespace metkit::mappings::test

int main(int argc, char** argv) {
    return eckit::testing::run_tests(argc, argv);
}
