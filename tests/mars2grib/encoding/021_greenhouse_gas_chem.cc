// SPDX-FileCopyrightText: 2026- European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0

/// Greenhouse gases after the param/chem split of the legacy params 210061-210066: mass mixing ratio (402000)
/// and total column vertically-integrated mass density (401000) of carbon dioxide (chem 25), methane (chem 404)
/// and nitrous oxide (chem 31), in all the atmospheric composition classes (mc, gg, a5, cr).

#include <string>
#include <vector>

#include "eckit/config/LocalConfiguration.h"
#include "eckit/testing/Test.h"
#include "metkit/codes/api/CodesAPI.h"
#include "metkit/mars2grib/api/Mars2Grib.h"

namespace {

eckit::LocalConfiguration mars(const std::string& klass, long param, long chem, const std::string& levtype) {
    eckit::LocalConfiguration mars;
    mars.set("class", klass);
    mars.set("stream", "oper");
    mars.set("type", "fc");
    mars.set("expver", "test");
    mars.set("grid", "N200");
    mars.set("packing", "ccsds");
    mars.set("param", param);
    mars.set("chem", chem);
    mars.set("levtype", levtype);
    if (levtype == "pl") {
        mars.set("levelist", 500);
    }
    mars.set("date", 2026'11'21);
    mars.set("time", 00'00);
    mars.set("step", 3);
    mars.set("timespan", "none");
    return mars;
}

const std::vector<double>& values() {
    static const std::vector<double> vals(213988, 1.0e-6);  // N200
    return vals;
}

}  // namespace

CASE("greenhouse gas mass mixing ratio and total column vertically-integrated mass density") {
    const struct test_t {
        long param;
        long chem;
        std::string levtype;
        long constituentType;
    } tests[]{
        {402000, 25, "pl", 3},    // mass mixing ratio of carbon dioxide (legacy 210061)
        {402000, 404, "pl", 2},   // mass mixing ratio of methane (legacy 210062)
        {402000, 31, "pl", 6},    // mass mixing ratio of nitrous oxide (legacy 210063)
        {401000, 25, "sfc", 3},   // total column mass density of carbon dioxide (legacy 210064)
        {401000, 404, "sfc", 2},  // total column mass density of methane (legacy 210065)
        {401000, 31, "sfc", 6},   // total column mass density of nitrous oxide (legacy 210066)
    };
    for (const std::string klass : {"mc", "gg", "a5", "cr"}) {
        for (const auto& t : tests) {
            SECTION("class=" + klass + ", param=" + std::to_string(t.param) + ", chem=" + std::to_string(t.chem)) {
                const auto handle =
                    metkit::mars2grib::Mars2Grib().encode(values(), mars(klass, t.param, t.chem, t.levtype));
                EXPECT_EQUAL(handle->getString("class"), klass);
                EXPECT_EQUAL(handle->getLong("paramId"), t.param);
                EXPECT_EQUAL(handle->getLong("chemId"), t.chem);
                EXPECT_EQUAL(handle->getString("levtype"), t.levtype);
                EXPECT_EQUAL(handle->getLong("productDefinitionTemplateNumber"), 40);
                EXPECT_EQUAL(handle->getLong("constituentType"), t.constituentType);
                EXPECT_EQUAL(handle->getLong("backgroundProcess"), 252);
                EXPECT_EQUAL(handle->getString("modelName"), "IFS-compo");
            }
        }
    }
}

int main(int argc, char** argv) {
    return eckit::testing::run_tests(argc, argv);
}
