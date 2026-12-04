// SPDX-FileCopyrightText: 2026- European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include <cstdint>
#include <optional>
#include <string_view>

#include "metkit/mappings/Param.h"

namespace metkit::mappings {


// MARS levtypes, named as in MARS (see name()).
enum class Levtype : std::uint8_t {
    SFC,
    PL,
    ML,
    PT,
    PV,
    HL,
    HHL,
    HPL,
    SOL,
    O2D,
    O3D,
    AL,
    FL,
};

// GRIB2 typeOfLevel, named as in ecCodes (see name()): all names of the ecCodes typeOfLevel concept, WMO and
// ECMWF local, except unknown.
enum class TypeOfLevel : std::uint8_t {
    Surface,
    Troposphere,
    EntireAtmosphere,
    EntireOcean,
    EntireLake,
    CloudBase,
    CloudTop,
    IsothermZero,
    AdiabaticCondensation,
    MaxWind,
    Tropopause,
    Stratopause,
    Hygropause,
    Stratosphere,
    NominalTop,
    SeaBottom,
    Atmosphere,
    CumulonimbusBase,
    CumulonimbusTop,
    FreeConvection,
    ConvectiveCondensation,
    NeutralBuoyancy,
    MostUnstableParcel,
    MixedLayerParcel,
    EffectiveInflowLayerBase,
    EffectiveInflowLayerTop,
    EffectiveInflowLayer,
    LowestLevelOfCloudCoverExceedance,
    Isothermal,
    IsobaricInPa,
    IsobaricInhPa,
    IsobaricLayer,
    LowCloudLayer,
    MediumCloudLayer,
    HighCloudLayer,
    MeanSea,
    HeightAboveSea,
    HeightAboveSeaLayer,
    HeightAboveGround,
    HeightAboveGroundLayer,
    Sigma,
    SigmaLayer,
    Hybrid,
    HybridLayer,
    DepthBelowLand,
    DepthBelowLandLayer,
    Theta,
    ThetaLayer,
    PressureFromGround,
    PressureFromGroundLayer,
    PotentialVorticity,
    Eta,
    Snow,
    SnowLayer,
    MixedLayerDepthGeneric,
    HybridHeight,
    HybridPressure,
    GeneralVertical,
    GeneralVerticalLayer,
    Soil,
    SoilLayer,
    SeaIce,
    SeaIceLayer,
    DepthBelowSea,
    OceanSurface,
    DepthBelowSeaLayer,
    OceanSurfaceToBottom,
    LakeBottom,
    MixingLayer,
    OceanModel,
    OceanModelLayer,
    MixedLayerDepthByDensity,
    MixedLayerDepthByTemperature,
    MixedLayerDepthByDiffusivity,
    SnowTopOverIceOnWater,
    SnowLayerOverIceOnWater,
    IceTopOnWater,
    IceLayerOnWater,
    IceTopUnderSnowOnWater,
    IceLayerUnderSnowOnWater,
    IceBottomOnWater,
    IndefiniteSoilDepth,
    MeltPondTop,
    MeltPondBottom,
    EntireMeltPond,
    IceLayerAboveWaterSurface,
    WaterSurfaceToIsothermalOceanLayer,
    TotalSoilLayer,
    RootZone,
    Roof,
    RoofLayer,
    Wall,
    WallLayer,
    Road,
    RoadLayer,
    UrbanCanyon,
    AbstractSingleLevel,
    AbstractMultipleLevels,
    FlightLevel,
    AbstractLevel,
};
// When adding an enumerator, add its name to levtype_names or type_of_level_names in generate_level_mappings.sh
// and a case to nameOf() in LevelMappings.cc; the build checks that the three agree.

// The typeOfLevel of params on levtypes, and which combinations are legal.
//
// The mappings are constant tables generated at build time from the ecCodes GRIB2 paramId, typeOfLevel and
// MARS levtype definitions, WMO and ECMWF local (see generate_level_mappings.sh): no initialisation, no
// allocation, safe to call from any thread. A param is known if it is in the paramId definitions, except the
// ECMWF local encoding of GRIB1 params in GRIB2 (discipline 192, e.g. 4): only params that exist in GRIB2
// are mapped.
//
// Legal combinations follow ecCodes:
//   - a param whose definitions set level keys (e.g. 2t, 167: 2 m above ground) has a fixed level: the
//     levtype and typeOfLevel that ecCodes decodes from those keys are its only legal combination
//     (2t: sfc, heightAboveGround);
//   - a param whose definitions set no level keys (e.g. t, 130) has a free level: it is legal on a levtype
//     with the default typeOfLevel of that levtype (see defaultTypeOfLevel), unless ecCodes would decode
//     such a field as another param, levtype or typeOfLevel (e.g. pressure, 54, on sfc: it would decode as
//     surface pressure, 134). ecCodes knows nothing more about which levels a param exists on: t on o3d is
//     legal.
// ecCodes decodes some level values of a levtype as another levtype, which these functions cannot see: on hl,
// heights of 0, 2 and 10 m decode as sfc; on pt, 273.15, 274.15 and 274.65 K decode as sfc.
//
// A param with a fixed level may also have fixed level values (e.g. 2t: 2 m; see level()).
//
// typeOfLevel to levtype is not provided: it is not unique, as it also depends on the level value, the
// discipline, backgroundProcess, the grid and tablesVersion.

// The name of levtype in MARS ("sfc", ...), or an empty string if levtype is not an enumerator.
std::string_view name(Levtype levtype) noexcept;

// The name of typeOfLevel in ecCodes ("heightAboveGround", ...), or an empty string if typeOfLevel is not an
// enumerator.
std::string_view name(TypeOfLevel typeOfLevel) noexcept;

// The levtype or typeOfLevel of a name, or nullopt if there is none (names are case sensitive).
std::optional<Levtype> levtypeFromName(std::string_view name) noexcept;
std::optional<TypeOfLevel> typeOfLevelFromName(std::string_view name) noexcept;

// The typeOfLevel of params with a free level on levtype, or nullopt if levtype is not an enumerator:
//   sfc: surface, pl: isobaricInhPa, ml: hybrid, pt: theta, pv: potentialVorticity, hl: heightAboveGround,
//   hhl: hybridHeight, hpl: hybridPressure, sol: soil, o2d: oceanSurface, o3d: oceanModel,
//   al: abstractSingleLevel, fl: flightLevel.
std::optional<TypeOfLevel> defaultTypeOfLevel(Levtype levtype) noexcept;

// The typeOfLevel of param on levtype, or nullopt if param is unknown or not legal on levtype (e.g. 2t on pl), or
// if its typeOfLevel is not in TypeOfLevel (generate_level_mappings.sh warns about such params).
// For a param with a fixed level, it is its typeOfLevel on its levtype; for a param with a free level, the
// default typeOfLevel of levtype.
std::optional<TypeOfLevel> typeOfLevel(Param param, Levtype levtype) noexcept;

// The typeOfLevel of param if it is legal on one levtype only (e.g. 2t: heightAboveGround), or nullopt if
// param is unknown or legal on several levtypes (e.g. t).
std::optional<TypeOfLevel> typeOfLevel(Param param) noexcept;

// The fixed level of a param: the value of its surface or, for a layer, of its first and second surfaces, in the
// units of GRIB2 code table 4.5 for its typeOfLevel (e.g. m for heightAboveGround, K for theta, Pa for pressure:
// not the hPa of MARS levelist), as set by scaleFactorOf/scaledValueOf{First,Second}FixedSurface.
struct Level {
    double first;                  // the value of the (first) surface
    std::optional<double> second;  // the value of the second surface of a layer, if it is fixed
};

constexpr bool operator==(const Level& a, const Level& b) noexcept {
    return a.first == b.first && a.second == b.second;
}

constexpr bool operator!=(const Level& a, const Level& b) noexcept {
    return !(a == b);
}

// The level of param on levtype if it is fixed (e.g. 2t on sfc: {2}, 151127 on o2d: {0, 300}), or nullopt if
// typeOfLevel(param, levtype) is nullopt or the definitions of param fix no value of its (first) surface (e.g. t on
// any levtype, or lnsp, 152, on ml).
std::optional<Level> level(Param param, Levtype levtype) noexcept;

// The level of param if it is legal on one levtype only and its level is fixed there (e.g. 2t: {2}), or nullopt.
std::optional<Level> level(Param param) noexcept;


}  // namespace metkit::mappings
