// SPDX-FileCopyrightText: 2026- European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0

#include <cstdlib>
#include <memory>
#include <string>
#include <vector>

#include "eckit/config/LocalConfiguration.h"
#include "eckit/geo/Grid.h"
#include "eckit/geo/Point.h"
#include "eckit/geo/Projection.h"
#include "eckit/log/Log.h"
#include "eckit/testing/Test.h"
#include "eckit/types/FloatCompare.h"
#include "metkit/codes/api/CodesAPI.h"
#include "metkit/mars2grib/api/Mars2Grib.h"


namespace metkit::mars2grib::test {


constexpr double EPS = 1e-6;  // [degree] GRIB2 angles are encoded in 10^-6 degree


bool approx(double a, double b) {
    return eckit::types::is_approximately_equal(a, b, EPS);
}


eckit::LocalConfiguration mars_request(const std::string& grid) {
    eckit::LocalConfiguration mars;
    mars.set("class", "od");
    mars.set("stream", "oper");
    mars.set("type", "fc");
    mars.set("expver", "test");
    mars.set("grid", grid);
    mars.set("packing", "ccsds");
    mars.set("param", 130);
    mars.set("levtype", "pl");
    mars.set("levelist", 1000);
    mars.set("date", 2026'09'14);
    mars.set("time", 00'00);
    mars.set("step", 0);
    return mars;
}


CASE("encoding") {
    struct test_t {
        std::string grid;  // MARS grid
        long N;            // number of parallels between a pole and the equator
        double lat1;       // latitude of the first grid point (northernmost Gaussian latitude) [degree]
    } tests[]{
        {"F32", 32, 87.863799},
        {"F1280", 1280, 89.946188},
    };

    for (const auto& [grid, N, lat1] : tests) {
        SECTION(grid) {
            // global, 4N points along a parallel
            const long Ni   = 4 * N;
            const long Nj   = 2 * N;
            const double dx = 90. / N;

            const std::vector<double> vals(Ni * Nj, 273.15);
            const auto handle = Mars2Grib().encode(vals, mars_request(grid));
            ASSERT(handle);

            EXPECT(handle->getString("gridName") == grid);

            EXPECT_EQUAL(handle->getLong("gridDefinitionTemplateNumber"), 40L);  // Gaussian latitude/longitude

            EXPECT_EQUAL(handle->getLong("shapeOfTheEarth"), 6L);  // Spherical Earth with radius = 6371229.0 m
            EXPECT(handle->isMissing("scaleFactorOfRadiusOfSphericalEarth"));
            EXPECT(handle->isMissing("scaledValueOfRadiusOfSphericalEarth"));
            EXPECT(handle->isMissing("scaleFactorOfEarthMajorAxis"));
            EXPECT(handle->isMissing("scaledValueOfEarthMajorAxis"));
            EXPECT(handle->isMissing("scaleFactorOfEarthMinorAxis"));
            EXPECT(handle->isMissing("scaledValueOfEarthMinorAxis"));

            EXPECT_EQUAL(handle->getLong("Ni"), Ni);
            EXPECT_EQUAL(handle->getLong("numberOfPointsAlongAParallel"), Ni);
            EXPECT_EQUAL(handle->getLong("Nj"), Nj);
            EXPECT_EQUAL(handle->getLong("numberOfPointsAlongAMeridian"), Nj);
            EXPECT(handle->getLong("N") == N);
            EXPECT(handle->getLong("numberOfParallelsBetweenAPoleAndTheEquator") == N);
            EXPECT_EQUAL(handle->getLong("basicAngleOfTheInitialProductionDomain"), 0L);
            EXPECT(handle->isMissing("subdivisionsOfBasicAngle"));

            // @TODO - update as soon as ijDirectionIncrements is modified in ecCodes
            // EXPECT_EQUAL(handle->getLong("resolutionAndComponentFlags"), 32L);  // 0010 0000 (Di given)
            EXPECT(approx(handle->getDouble("latitudeOfFirstGridPointInDegrees"), lat1));
            EXPECT(approx(handle->getDouble("longitudeOfFirstGridPointInDegrees"), 0.));
            EXPECT(approx(handle->getDouble("latitudeOfLastGridPointInDegrees"), -lat1));
            EXPECT(approx(handle->getDouble("longitudeOfLastGridPointInDegrees"), 360. - dx));
            EXPECT(approx(handle->getDouble("iDirectionIncrementInDegrees"), dx));
            EXPECT_EQUAL(handle->getLong("scanningMode"), 0L);  // 0000 0000

            EXPECT_EQUAL(handle->getLong("numberOfDataPoints"), Ni * Nj);
        }
    }
}


}  // namespace metkit::mars2grib::test


int main(int argc, char** argv) {
    return eckit::testing::run_tests(argc, argv);
}
