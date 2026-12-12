// SPDX-FileCopyrightText: 2026- European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0

#include <string>
#include <vector>

#include "eckit/config/LocalConfiguration.h"
#include "eckit/testing/Test.h"
#include "metkit/codes/api/CodesAPI.h"
#include "metkit/mars2grib/api/Mars2Grib.h"


namespace metkit::mars2grib::test {


// The figure is not part of the MARS grid. It is the same whether the grid is encoded by the Section 3 concepts
// (legacy) or by gridSpec (ECCODES_ECKIT_GEO): from the parametrization, else a sphere of radius 6371229 m


struct test_t {
    std::string grid;  // MARS grid
    size_t size;       // number of points
};

const std::vector<test_t> tests{
    {"1/1", 65160},
    {"F32", 8192},
    {"O32", 5248},
    {"H2", 48},
};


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


CASE("shapeOfTheEarth: default") {
    for (const auto& test : tests) {
        SECTION(test.grid) {
            const std::vector<double> vals(test.size, 273.15);
            const auto handle = Mars2Grib().encode(vals, mars_request(test.grid));
            ASSERT(handle);

            EXPECT_EQUAL(handle->getLong("shapeOfTheEarth"), 6L);  // Spherical Earth with radius = 6371229.0 m
            EXPECT_EQUAL(handle->getLong("numberOfDataPoints"), static_cast<long>(test.size));
        }
    }
}


CASE("shapeOfTheEarth: from the parametrization") {
    eckit::LocalConfiguration misc;
    misc.set("shapeOfTheEarth", 5L);  // WGS84

    for (const auto& test : tests) {
        SECTION(test.grid) {
            const std::vector<double> vals(test.size, 273.15);
            const auto handle = Mars2Grib().encode(vals, mars_request(test.grid), misc);
            ASSERT(handle);

            EXPECT_EQUAL(handle->getLong("shapeOfTheEarth"), 5L);
            EXPECT_EQUAL(handle->getLong("numberOfDataPoints"), static_cast<long>(test.size));
        }
    }
}


}  // namespace metkit::mars2grib::test


int main(int argc, char** argv) {
    return eckit::testing::run_tests(argc, argv);
}
