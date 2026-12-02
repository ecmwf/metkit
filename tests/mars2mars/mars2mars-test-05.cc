/*
 * (C) Copyright 2026- ECMWF and individual contributors.
 *
 * This software is licensed under the terms of the Apache Licence Version 2.0
 * which can be obtained at http://www.apache.org/licenses/LICENSE-2.0.
 *
 * In applying this licence, ECMWF does not waive the privileges and immunities
 * granted to it by virtue of its status as an intergovernmental organisation nor
 * does it submit to any jurisdiction.
 */

/// @file mars2mars-test-05.cc
/// @brief Legacy atmospheric composition params are converted to the param/chem split.

#include <exception>
#include <stdexcept>
#include <string>

#include "eckit/config/LocalConfiguration.h"
#include "eckit/testing/Test.h"

#include "metkit/mars2mars/api/Mars2Mars.h"

namespace {

eckit::LocalConfiguration converted(const std::string& stream, long param, const std::string& step = "24",
                                    const std::string& levtype = "sfc", const std::string& klass = "mc") {
    eckit::LocalConfiguration mars;
    mars.set("class", klass);
    mars.set("stream", stream);
    mars.set("type", stream == "gfas" ? "ga" : "fc");
    mars.set("expver", "0001");
    mars.set("date", 20261001L);
    mars.set("time", 0L);
    mars.set("levtype", levtype);
    if (levtype != "sfc") {
        mars.set("levelist", 60L);
    }
    mars.set("param", param);
    if (step.find('-') == std::string::npos) {
        mars.set("step", std::stol(step));
    }
    else {
        mars.set("step", step);
    }
    try {
        return metkit::mars2mars::Mars2Mars{}.convert(mars).mars;
    }
    catch (const std::exception& e) {
        throw std::runtime_error(std::string("Test failed with exception: ") + e.what());
    }
}

}  // namespace

CASE("aerosol optical depth: param, chem and the wavelength in nm") {
    const auto out = converted("oper", 210207);  // Total aerosol optical depth at 550 nm
    EXPECT_EQUAL(out.getLong("param"), 457000);
    EXPECT_EQUAL(out.getLong("chem"), 922);
    EXPECT_EQUAL(out.getDouble("wavelength"), 550.0);
}

CASE("wildfire species flux (GFAS: time mean)") {
    const auto out = converted("gfas", 210080);  // Wildfire flux of carbon dioxide
    EXPECT_EQUAL(out.getLong("param"), 469001);
    EXPECT_EQUAL(out.getLong("chem"), 25);
}

CASE("wildfire species flux over a time window (GFAS ga) is a time mean") {
    const auto out = converted("gfas", 210081, "0-24");  // Wildfire flux of carbon monoxide, daily mean
    EXPECT_EQUAL(out.getLong("param"), 469001);
    EXPECT_EQUAL(out.getLong("chem"), 2);
}

CASE("CO2 fluxes 228080-228085") {
    EXPECT_EQUAL(converted("oper", 228080).getLong("param"), 435002);
    EXPECT_EQUAL(converted("oper", 228083).getLong("param"), 435000);
    EXPECT_EQUAL(converted("oper", 228083).getLong("chem"), 25);
}

CASE("CAMS emission flux by sector (212xxx/216xxx): param = sector, chem = species") {
    const auto ene = converted("oper", 212002);  // Acetaldehyde and higher aldehydes, power generation
    EXPECT_EQUAL(ene.getLong("param"), 423000);
    EXPECT_EQUAL(ene.getLong("chem"), 12);

    // As in the CAMS reanalysis (a5): residential = 422000 (residential, commercial and other combustion), the
    // SOA precursor (SOG2B) = 919, black carbon / organic matter = the hydrophobic bins 910 / 908
    const auto res = converted("oper", 216226);  // Condensable gas type 2b (SOG2B), residential
    EXPECT_EQUAL(res.getLong("param"), 422000);
    EXPECT_EQUAL(res.getLong("chem"), 919);

    const auto bc = converted("oper", 212224);  // Black carbon aerosol, residential
    EXPECT_EQUAL(bc.getLong("param"), 422000);
    EXPECT_EQUAL(bc.getLong("chem"), 910);

    const auto om = converted("oper", 212231);  // Organic matter aerosol, power generation
    EXPECT_EQUAL(om.getLong("param"), 423000);
    EXPECT_EQUAL(om.getLong("chem"), 908);

    const auto acetone = converted("oper", 212092);  // Acetone, power generation (kept as acetone)
    EXPECT_EQUAL(acetone.getLong("chem"), 52);

    const auto aviation = converted("oper", 212255);  // Aviation NOx as NO2
    EXPECT_EQUAL(aviation.getLong("param"), 418000);
    EXPECT_EQUAL(aviation.getLong("chem"), 17);
}

CASE("CAMS species chem as in the CAMS tracer table (table_bascoetm5ver6.6_newGribIDs)") {
    const auto mcooh = converted("oper", 212152);  // MCOOH (methacrylic acid), power generation
    EXPECT_EQUAL(mcooh.getLong("param"), 423000);
    EXPECT_EQUAL(mcooh.getLong("chem"), 44);
}

CASE("CAMS cloud and rain pH: potential of hydrogen of cloud water (361) and rain water (360)") {
    EXPECT_EQUAL(converted("oper", 212247).getLong("param"), 476000);
    EXPECT_EQUAL(converted("oper", 212247).getLong("chem"), 361);
    EXPECT_EQUAL(converted("oper", 212248).getLong("chem"), 360);
}

CASE("CAMS 216xxx optics and columns") {
    const auto aod = converted("oper", 216010);  // Fine-mode aerosol optical depth at 10 um
    EXPECT_EQUAL(aod.getLong("param"), 457000);
    EXPECT_EQUAL(aod.getLong("chem"), 923);
    EXPECT_EQUAL(aod.getDouble("wavelength"), 10000.0);

    const auto column = converted("oper", 216033);  // Tropospheric column of ozone
    EXPECT_EQUAL(column.getLong("param"), 473000);
    EXPECT_EQUAL(column.getLong("chem"), 236);
}

CASE("greenhouse gases 210061-210066: mass mixing ratio (402000) and total column mass density (401000)") {
    const struct test_t {
        long legacy;
        std::string levtype;
        long param;
        long chem;
    } tests[]{
        {210061, "ml", 402000, 25},    // Carbon dioxide mass mixing ratio
        {210062, "ml", 402000, 404},   // Methane
        {210063, "ml", 402000, 31},    // Nitrous oxide
        {210064, "sfc", 401000, 25},   // CO2 column-mean molar fraction
        {210065, "sfc", 401000, 404},  // CH4 column-mean molar fraction
        {210066, "sfc", 401000, 31},   // Total column nitrous oxide
    };
    // All the atmospheric composition classes need the param/chem split
    for (const std::string klass : {"mc", "gg", "a5", "cr"}) {
        for (const auto& t : tests) {
            SECTION("class=" + klass + ", param=" + std::to_string(t.legacy)) {
                const auto out = converted("oper", t.legacy, "24", t.levtype, klass);
                EXPECT_EQUAL(out.getString("class"), klass);
                EXPECT_EQUAL(out.getLong("param"), t.param);
                EXPECT_EQUAL(out.getLong("chem"), t.chem);
            }
        }
    }
}

CASE("the greenhouse gas params keep their legacy paramIds outside the atmospheric composition classes") {
    for (const long legacy : {210061L, 210062L, 210063L, 210064L, 210065L, 210066L}) {
        const auto out = converted("oper", legacy, "24", "sfc", "od");
        EXPECT_EQUAL(out.getLong("param"), legacy);
        EXPECT(!out.has("chem"));
    }
}

CASE("CO2 fluxes keep their legacy paramIds outside class=mc") {
    eckit::LocalConfiguration mars;
    mars.set("class", "od");
    mars.set("stream", "eefh");
    mars.set("type", "pf");
    mars.set("expver", "0001");
    mars.set("date", 20261007L);
    mars.set("time", 0L);
    mars.set("hdate", 20201007L);
    mars.set("number", 1L);
    mars.set("levtype", "sfc");
    mars.set("param", 228083L);
    mars.set("step", 24L);
    const auto out = metkit::mars2mars::Mars2Mars{}.convert(mars).mars;
    EXPECT_EQUAL(out.getLong("param"), 228083);
    EXPECT(!out.has("chem"));
}

CASE("accumulated deposition from the forecast start is timespan fs") {
    const auto dry = converted("oper", 222033, "0-105");  // Accumulated dry deposition of N2O5
    EXPECT_EQUAL(dry.getLong("param"), 445000);
    EXPECT_EQUAL(dry.getLong("chem"), 33);
    EXPECT_EQUAL(dry.getLong("step"), 105);
    EXPECT_EQUAL(dry.getString("timespan"), "fs");

    // Also when the range happens to match a language timespan
    const auto wet = converted("oper", 223006, "0-24");  // Accumulated wet deposition of HNO3
    EXPECT_EQUAL(wet.getLong("param"), 444000);
    EXPECT_EQUAL(wet.getLong("step"), 24);
    EXPECT_EQUAL(wet.getString("timespan"), "fs");
}

CASE("deposition of SO2 is chem 233 (sulphur dioxide), not 8 (volcanic sulphur dioxide)") {
    EXPECT_EQUAL(converted("oper", 222017, "0-24").getLong("param"), 445000);
    EXPECT_EQUAL(converted("oper", 222017, "0-24").getLong("chem"), 233);
    EXPECT_EQUAL(converted("oper", 223017, "0-24").getLong("param"), 444000);
    EXPECT_EQUAL(converted("oper", 223017, "0-24").getLong("chem"), 233);
}

CASE("columns of the chemistry tracers and the CH4 loss rate use the chemistry chems, as the mixing ratios") {
    EXPECT_EQUAL(converted("oper", 218004).getLong("chem"), 4);   // Total column methane (chemistry)
    EXPECT_EQUAL(converted("oper", 218059).getLong("chem"), 59);  // Total column water vapour (chemistry)
    EXPECT_EQUAL(converted("oper", 217004, "24", "ml").getLong("chem"), 4);
    EXPECT_EQUAL(converted("oper", 210071, "24", "ml").getLong("param"), 479000);
    EXPECT_EQUAL(converted("oper", 210071, "24", "ml").getLong("chem"), 4);
}

CASE("single-scattering albedo: column (sfc) is 482000, on levels 458000") {
    const auto column = converted("oper", 215133);  // Single scattering albedo at 355 nm
    EXPECT_EQUAL(column.getLong("param"), 482000);
    EXPECT_EQUAL(column.getLong("chem"), 922);
    EXPECT_EQUAL(column.getDouble("wavelength"), 355.0);

    const auto level = converted("oper", 215133, "24", "ml");
    EXPECT_EQUAL(level.getLong("param"), 458000);
    EXPECT_EQUAL(level.getDouble("wavelength"), 355.0);

    EXPECT_EQUAL(converted("oper", 216011).getLong("param"), 482000);  // at 10 um
}

CASE("molecular backscatter is the unattenuated backscatter of gaseous molecules (475000, chem 400)") {
    const auto mol = converted("oper", 216014, "24", "ml");  // Molecular backscatter coefficient at 532 nm
    EXPECT_EQUAL(mol.getLong("param"), 475000);
    EXPECT_EQUAL(mol.getLong("chem"), 400);
    EXPECT_EQUAL(mol.getDouble("wavelength"), 532.0);
    EXPECT_EQUAL(converted("oper", 216023, "24", "ml").getDouble("wavelength"), 910.0);
}

CASE("natural / anthropogenic aerosol optical thickness at 532 nm (215094 / 215095) has no chem: not mapped") {
    EXPECT(!converted("oper", 215094, "24", "ml").has("chem"));
    EXPECT(!converted("oper", 215095, "24", "ml").has("chem"));
    EXPECT_EQUAL(converted("oper", 215093, "24", "ml").getLong("param"), 457000);  // total: mapped
}

CASE("a time window starting at step 0 keeps its length") {
    const auto out = converted("gfas", 210081, "0-24");
    EXPECT_EQUAL(out.getString("timespan"), "24h");
}

int main(int argc, char** argv) {
    return eckit::testing::run_tests(argc, argv);
}
