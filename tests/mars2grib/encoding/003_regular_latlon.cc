// SPDX-FileCopyrightText: 2026- European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0

#include <algorithm>
#include <cmath>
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
    mars.set("date", 2026'09'10);
    mars.set("time", 00'00);
    mars.set("step", 0);
    return mars;
}


CASE("encoding") {
    struct test_t {
        std::string grid;  // MARS grid (west-east/south-north increments)
        double dx;         // west-east increment [degree]
        double dy;         // south-north increment [degree]
    } tests[]{
        {"1/1", 1., 1.},
        {"0.25/0.25", 0.25, 0.25},
        {"0.1/0.1", 0.1, 0.1},
        {"2/1", 2., 1.},
    };

    for (const auto& [grid, dx, dy] : tests) {
        SECTION(grid) {
            // global, including both poles
            const long Ni = std::lround(360. / dx);
            const long Nj = std::lround(180. / dy) + 1;

            const std::vector<double> vals(Ni * Nj, 273.15);
            const auto handle = Mars2Grib().encode(vals, mars_request(grid));
            ASSERT(handle);

            EXPECT_EQUAL(handle->getLong("gridDefinitionTemplateNumber"), 0L);  // Latitude/longitude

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
            EXPECT_EQUAL(handle->getLong("basicAngleOfTheInitialProductionDomain"), 0L);
            EXPECT(handle->isMissing("subdivisionsOfBasicAngle"));

            EXPECT(approx(handle->getDouble("latitudeOfFirstGridPointInDegrees"), 90.));
            EXPECT(approx(handle->getDouble("longitudeOfFirstGridPointInDegrees"), 0.));
            EXPECT_EQUAL(handle->getLong("resolutionAndComponentFlags"), 48L);  // 0011 0000 (Di and Dj given)
            EXPECT(approx(handle->getDouble("latitudeOfLastGridPointInDegrees"), -90.));
            EXPECT(approx(handle->getDouble("longitudeOfLastGridPointInDegrees"), 360. - dx));
            EXPECT(approx(handle->getDouble("iDirectionIncrementInDegrees"), dx));
            EXPECT(approx(handle->getDouble("jDirectionIncrementInDegrees"), dy));
            EXPECT_EQUAL(handle->getLong("scanningMode"), 0L);  // 0000 0000

            EXPECT_EQUAL(handle->getLong("numberOfDataPoints"), Ni * Nj);
        }
    }
}


}  // namespace metkit::mars2grib::test


int main(int argc, char** argv) {
    return eckit::testing::run_tests(argc, argv);
}
