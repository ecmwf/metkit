// SPDX-FileCopyrightText: 2026- European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0

/// @file   test_level_mappings.cc

#include <cstddef>
#include <memory>
#include <optional>
#include <string>

#include "eccodes.h"

#include "eckit/testing/Test.h"

#include "metkit/mappings/level/LevelMappings.h"

namespace metkit::mappings::test {

using L = Levtype;
using T = TypeOfLevel;

constexpr L kAllLevtypes[] = {L::SFC, L::PL, L::ML, L::PT, L::PV, L::HL, L::HHL,
                              L::HPL, L::SOL, L::O2D, L::O3D, L::AL, L::FL};

constexpr std::size_t kTypesOfLevel = static_cast<std::size_t>(T::AbstractLevel) + 1;

// Larger than every paramId in the ecCodes GRIB2 definitions used (currently at most 482005).
constexpr Param kMaxParam = 1000000;

//----------------------------------------------------------------------------------------------------------------------

CASE("Fixed level: 2t and others have one legal levtype") {
    EXPECT(typeOfLevel(167, L::SFC) == T::HeightAboveGround);
    EXPECT(typeOfLevel(167) == T::HeightAboveGround);
    for (const L levtype : kAllLevtypes) {
        if (levtype != L::SFC) {
            EXPECT(typeOfLevel(167, levtype) == std::nullopt);
        }
    }
    EXPECT(typeOfLevel(151, L::SFC) == T::MeanSea);                // msl
    EXPECT(typeOfLevel(136, L::SFC) == T::EntireAtmosphere);       // tcw
    EXPECT(typeOfLevel(152, L::ML) == T::Hybrid);                  // lnsp
    EXPECT(typeOfLevel(152, L::PL) == std::nullopt);
    EXPECT(typeOfLevel(152) == T::Hybrid);
    EXPECT(typeOfLevel(262104, L::O2D) == T::Isothermal);          // ocean: o2d by discipline
    EXPECT(typeOfLevel(262104, L::SFC) == std::nullopt);
}

CASE("Fixed level values") {
    EXPECT((level(167, L::SFC) == Level{2.0, std::nullopt}));     // 2t: 2 m
    EXPECT((level(167) == Level{2.0, std::nullopt}));
    EXPECT(level(167, L::PL) == std::nullopt);
    EXPECT((level(165) == Level{10.0, std::nullopt}));            // 10u: 10 m
    EXPECT((level(151127) == Level{0.0, 300.0}));                 // depthBelowSeaLayer, 0 to 300 m
    EXPECT((level(151127, L::O2D) == Level{0.0, 300.0}));
    EXPECT((level(228086) == Level{0.0, 0.2}));                   // depthBelowLandLayer, 0 to 0.2 m
    EXPECT((level(231069) == Level{273.15, std::nullopt}));       // theta, 273.15 K
    EXPECT((level(171291) == Level{0.125, std::nullopt}));        // mixedLayerDepthByDensity, 0.125 kg m-3
    EXPECT(level(151) == std::nullopt);                         // msl: meanSea has no value
    EXPECT(level(152) == std::nullopt);                         // lnsp: hybrid, but no level value fixed
    for (const L levtype : kAllLevtypes) {
        EXPECT(level(130, levtype) == std::nullopt);            // t: free level
    }
    EXPECT(level(130) == std::nullopt);
}

CASE("Free level: t is legal on every levtype, with its default typeOfLevel") {
    for (const L levtype : kAllLevtypes) {
        EXPECT(typeOfLevel(130, levtype) == defaultTypeOfLevel(levtype));
    }
    EXPECT(typeOfLevel(130, L::PL) == T::IsobaricInhPa);
    EXPECT(typeOfLevel(130, L::SFC) == T::Surface);
    EXPECT(typeOfLevel(130, L::SOL) == T::Soil);
    EXPECT(typeOfLevel(130, L::O2D) == T::OceanSurface);
    EXPECT(typeOfLevel(130) == std::nullopt);
}

CASE("Free level: not legal where ecCodes would decode another param") {
    EXPECT(typeOfLevel(54, L::SFC) == std::nullopt);   // pressure on the surface: surface pressure (134)
    EXPECT(typeOfLevel(156, L::SFC) == std::nullopt);  // gh on the surface: orography (228002)
    EXPECT(typeOfLevel(54, L::PL) == T::IsobaricInhPa);
    EXPECT(typeOfLevel(54) == std::nullopt);
}

CASE("Unknown params") {
    // 4 and 210001 are only defined with discipline 192 (GRIB1 params in GRIB2), so they are not mapped.
    for (const Param param : {Param{-1}, Param{0}, Param{4}, Param{210001}, kMaxParam, Param{999999999}}) {
        EXPECT(typeOfLevel(param) == std::nullopt);
        EXPECT(level(param) == std::nullopt);
        for (const L levtype : kAllLevtypes) {
            EXPECT(typeOfLevel(param, levtype) == std::nullopt);
            EXPECT(level(param, levtype) == std::nullopt);
        }
    }
    EXPECT(typeOfLevel(130, static_cast<L>(13)) == std::nullopt);  // not an enumerator
    EXPECT(level(167, static_cast<L>(13)) == std::nullopt);
    EXPECT(defaultTypeOfLevel(static_cast<L>(13)) == std::nullopt);
    EXPECT(name(static_cast<L>(13)).empty());
    EXPECT(name(static_cast<T>(kTypesOfLevel)).empty());
}

CASE("Names") {
    EXPECT(name(L::SFC) == "sfc");
    EXPECT(name(L::O2D) == "o2d");
    EXPECT(name(T::HeightAboveGround) == "heightAboveGround");
    EXPECT(name(T::EffectiveInflowLayer) == "EffectiveInflowLayer");
    for (const L levtype : kAllLevtypes) {
        EXPECT(levtypeFromName(name(levtype)) == levtype);
        EXPECT(defaultTypeOfLevel(levtype).has_value());
    }
    for (std::size_t i = 0; i < kTypesOfLevel; ++i) {
        const auto typeOfLevel = static_cast<T>(i);
        EXPECT(!name(typeOfLevel).empty());
        EXPECT(typeOfLevelFromName(name(typeOfLevel)) == typeOfLevel);
    }
    EXPECT(levtypeFromName("SFC") == std::nullopt);
    EXPECT(levtypeFromName("") == std::nullopt);
    EXPECT(typeOfLevelFromName("unknown") == std::nullopt);
    EXPECT(typeOfLevelFromName("HeightAboveGround") == std::nullopt);
}

CASE("Every param is consistent") {
    std::size_t known      = 0;
    std::size_t fixed      = 0;
    std::size_t withLevel  = 0;
    std::size_t illegal    = 0;
    std::size_t failures   = 0;

    for (Param param = 1; param < kMaxParam; ++param) {
        std::size_t legal = 0;
        std::optional<T> only;
        std::optional<Level> onlyLevel;
        for (const L levtype : kAllLevtypes) {
            const auto levelOn = level(param, levtype);
            if (const auto typeOfLevelOn = typeOfLevel(param, levtype)) {
                ++legal;
                only      = typeOfLevelOn;
                onlyLevel = levelOn;
            }
            else {
                failures += levelOn.has_value() ? 1 : 0;  // a level only where the typeOfLevel is known
            }
        }
        if (legal == 0) {
            failures += (typeOfLevel(param).has_value() || level(param).has_value()) ? 1 : 0;
            continue;
        }
        ++known;
        // typeOfLevel(param) and level(param) are those of the only legal levtype, if there is one.
        failures += (typeOfLevel(param) != (legal == 1 ? only : std::nullopt)) ? 1 : 0;
        failures += (level(param) != (legal == 1 ? onlyLevel : std::nullopt)) ? 1 : 0;
        if (legal == 1) {
            ++fixed;  // a param with a free level is legal on (almost) every levtype
            withLevel += onlyLevel.has_value() ? 1 : 0;
            continue;
        }
        failures += onlyLevel.has_value() ? 1 : 0;  // a param with a free level has no level values
        // A param with a free level has the default typeOfLevel on each legal levtype.
        illegal += std::size(kAllLevtypes) - legal;
        for (const L levtype : kAllLevtypes) {
            const auto typeOfLevelOn = typeOfLevel(param, levtype);
            failures += (typeOfLevelOn && typeOfLevelOn != defaultTypeOfLevel(levtype)) ? 1 : 0;
        }
    }

    eckit::Log::info() << known << " known params, " << fixed << " with a fixed level (" << withLevel
                       << " with level values), " << illegal << " illegal levtypes of params with a free level"
                       << std::endl;
    EXPECT(known > 0);
    EXPECT(fixed > 0);
    EXPECT(withLevel > 0);
    EXPECT(illegal > 0);
    EXPECT_EQUAL(failures, 0);
}

//----------------------------------------------------------------------------------------------------------------------

// Checks the mappings against ecCodes itself: a GRIB2 message with param and, if its level is free, the default
// typeOfLevel of a levtype, decodes as param, levtype and typeOfLevel exactly when the mappings say it is legal; a
// message with a param with fixed level values has those values.

struct HandleDeleter {
    void operator()(codes_handle* h) const { codes_handle_delete(h); }
};
using Handle = std::unique_ptr<codes_handle, HandleDeleter>;

std::string getString(codes_handle* h, const char* key) {
    char value[256] = {};
    size_t length   = sizeof(value);
    return codes_get_string(h, key, value, &length) == CODES_SUCCESS ? std::string(value) : std::string();
}

long getLong(codes_handle* h, const char* key) {
    long value = -1;
    return codes_get_long(h, key, &value) == CODES_SUCCESS ? value : -1;
}

// The value of a surface ("First" or "Second") of a message, as ecCodes stores it: scaledValue * 10^-scaleFactor, or
// nullopt if it is missing.
std::optional<double> surfaceValue(codes_handle* h, const std::string& surface) {
    const std::string factorKey = "scaleFactorOf" + surface + "FixedSurface";
    const std::string valueKey  = "scaledValueOf" + surface + "FixedSurface";
    int missing                 = 0;
    if (codes_is_missing(h, factorKey.c_str(), &missing) != CODES_SUCCESS || missing != 0 ||
        codes_is_missing(h, valueKey.c_str(), &missing) != CODES_SUCCESS || missing != 0) {
        return std::nullopt;
    }
    const long factor = getLong(h, factorKey.c_str());
    double power      = 1;
    for (long i = 0; i < (factor < 0 ? -factor : factor); ++i) {
        power *= 10;
    }
    const auto value = static_cast<double>(getLong(h, valueKey.c_str()));
    return factor < 0 ? value * power : value / power;
}

// A generic level value for the default typeOfLevel of levtype (not one that ecCodes decodes as another levtype),
// or nullopt if it has no value.
std::optional<long> genericLevel(L levtype) {
    switch (levtype) {
        case L::PL:
            return 500;
        case L::ML:
        case L::HHL:
        case L::HPL:
        case L::O3D:
            return 10;
        case L::PT:
            return 320;
        case L::PV:
            return 2000;
        case L::HL:
        case L::FL:
            return 100;
        case L::SOL:
            return 1;
        case L::SFC:
        case L::O2D:
        case L::AL:
            return std::nullopt;
    }
    return std::nullopt;
}

CASE("ecCodes decodes legal combinations as such, and illegal ones as something else") {
    Handle sample{codes_grib_handle_new_from_samples(nullptr, "GRIB2")};
    EXPECT(sample != nullptr);
    // The latest tables: with tablesVersion <= 33, ecCodes uses other levtype definitions.
    EXPECT(codes_set_long(sample.get(), "tablesVersion", getLong(sample.get(), "tablesVersionLatest")) == CODES_SUCCESS);

    std::size_t checked       = 0;
    std::size_t checkedLevels = 0;
    std::size_t notSettable   = 0;
    std::size_t failures   = 0;
    auto failure           = [&failures](Param param, const std::string& what) {
        if (++failures <= 20) {
            eckit::Log::info() << "param " << param << ": " << what << std::endl;
        }
    };

    for (Param param = 1; param < kMaxParam; ++param) {
        std::size_t legal = 0;
        for (const L levtype : kAllLevtypes) {
            legal += typeOfLevel(param, levtype).has_value() ? 1 : 0;
        }
        if (legal == 0) {
            continue;
        }

        // Params that ecCodes cannot encode on the sample (e.g. other templates or chemsplit tables) are skipped.
        Handle h{codes_handle_clone(sample.get())};
        if (codes_set_long(h.get(), "paramId", param) != CODES_SUCCESS || getLong(h.get(), "paramId") != param) {
            ++notSettable;
            continue;
        }
        if (getLong(h.get(), "discipline") == 192) {
            failure(param, "is encoded with discipline 192 (a GRIB1 param in GRIB2)");
        }

        if (legal == 1) {
            // Fixed level: setting the param sets its level, and its level values if it has any.
            ++checked;
            for (const L levtype : kAllLevtypes) {
                if (const auto typeOfLevelOn = typeOfLevel(param, levtype)) {
                    if (getString(h.get(), "levtype") != name(levtype) ||
                        getString(h.get(), "typeOfLevel") != name(*typeOfLevelOn)) {
                        failure(param, "decodes as " + getString(h.get(), "levtype") + " " +
                                           getString(h.get(), "typeOfLevel") + ", not " + std::string(name(levtype)) +
                                           " " + std::string(name(*typeOfLevelOn)));
                    }
                    if (const auto levelOn = level(param, levtype)) {
                        ++checkedLevels;
                        if (surfaceValue(h.get(), "First") != levelOn->first ||
                            (levelOn->second && surfaceValue(h.get(), "Second") != levelOn->second)) {
                            failure(param, "level values differ from ecCodes");
                        }
                    }
                }
            }
            continue;
        }

        // Free level: every levtype, legal or not.
        ++checked;
        for (const L levtype : kAllLevtypes) {
            const auto defaultType = *defaultTypeOfLevel(levtype);
            Handle hl{codes_handle_clone(h.get())};
            bool decodesAsIs = codes_set_string(hl.get(), "typeOfLevel", std::string(name(defaultType)).c_str(),
                                                nullptr) == CODES_SUCCESS;
            if (decodesAsIs) {
                if (const auto level = genericLevel(levtype)) {
                    decodesAsIs = codes_set_long(hl.get(), "level", *level) == CODES_SUCCESS;
                }
            }
            decodesAsIs = decodesAsIs && getLong(hl.get(), "paramId") == param &&
                          getString(hl.get(), "levtype") == name(levtype) &&
                          getString(hl.get(), "typeOfLevel") == name(defaultType);
            if (decodesAsIs != typeOfLevel(param, levtype).has_value()) {
                failure(param, std::string(name(levtype)) + ": " + (decodesAsIs ? "legal" : "not legal") +
                                   " in ecCodes (decodes as " + std::to_string(getLong(hl.get(), "paramId")) + " " +
                                   getString(hl.get(), "levtype") + " " + getString(hl.get(), "typeOfLevel") +
                                   "), not in the mappings");
            }
        }
    }

    eckit::Log::info() << checked << " params checked against ecCodes (" << checkedLevels << " with level values), "
                       << notSettable << " not settable on the GRIB2 sample" << std::endl;
    EXPECT(checked > 0);
    EXPECT(checkedLevels > 0);
    EXPECT_EQUAL(failures, 0);
}

//----------------------------------------------------------------------------------------------------------------------

}  // namespace metkit::mappings::test

int main(int argc, char** argv) {
    return eckit::testing::run_tests(argc, argv);
}
