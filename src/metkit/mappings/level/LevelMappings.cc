// SPDX-FileCopyrightText: 2026- European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0

#include "metkit/mappings/level/LevelMappings.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <iterator>

namespace metkit::mappings {

namespace {

struct LevelEntry {
    std::int32_t param;
    std::uint16_t levtypes;    // the levtypes param is legal on: bit i for kLevtypeNames[i]
    std::uint8_t typeOfLevel;  // index into kTypeOfLevelNames, kFree or kUnsupported
    std::uint8_t level;        // index into kLevels, or kNoLevel
};

// The level of the param is free: its typeOfLevel on a legal levtype is the default of that levtype.
constexpr std::uint8_t kFree = UINT8_MAX;
// The level of the param is fixed, on a typeOfLevel that is not in TypeOfLevel (or the param has no legal level).
constexpr std::uint8_t kUnsupported = UINT8_MAX - 1;
// The param has no fixed level values.
constexpr std::uint8_t kNoLevel = UINT8_MAX;

// Defines kLevtypeNames, kTypeOfLevelNames, kLevtypesByName, kTypeOfLevelsByName, kDefaultTypeOfLevel, kLevels and
// kParams,
// generated at build time from the ecCodes definitions (see generate_level_mappings.sh and level_mappings.cmake).
#include "metkit/mappings/level/LevelMappingsTable.inc"

// One case per enumerator and no default, so that the compiler (-Wswitch) warns when an enumerator is added to the
// enum but not here.
constexpr std::string_view nameOf(Levtype levtype) {
    switch (levtype) {
        case Levtype::SFC:
            return "sfc";
        case Levtype::PL:
            return "pl";
        case Levtype::ML:
            return "ml";
        case Levtype::PT:
            return "pt";
        case Levtype::PV:
            return "pv";
        case Levtype::HL:
            return "hl";
        case Levtype::HHL:
            return "hhl";
        case Levtype::HPL:
            return "hpl";
        case Levtype::SOL:
            return "sol";
        case Levtype::O2D:
            return "o2d";
        case Levtype::O3D:
            return "o3d";
        case Levtype::AL:
            return "al";
        case Levtype::FL:
            return "fl";
    }
    return {};
}

constexpr std::string_view nameOf(TypeOfLevel typeOfLevel) {
    switch (typeOfLevel) {
        case TypeOfLevel::Surface:
            return "surface";
        case TypeOfLevel::Troposphere:
            return "troposphere";
        case TypeOfLevel::EntireAtmosphere:
            return "entireAtmosphere";
        case TypeOfLevel::EntireOcean:
            return "entireOcean";
        case TypeOfLevel::EntireLake:
            return "entireLake";
        case TypeOfLevel::CloudBase:
            return "cloudBase";
        case TypeOfLevel::CloudTop:
            return "cloudTop";
        case TypeOfLevel::IsothermZero:
            return "isothermZero";
        case TypeOfLevel::AdiabaticCondensation:
            return "adiabaticCondensation";
        case TypeOfLevel::MaxWind:
            return "maxWind";
        case TypeOfLevel::Tropopause:
            return "tropopause";
        case TypeOfLevel::Stratopause:
            return "stratopause";
        case TypeOfLevel::Hygropause:
            return "hygropause";
        case TypeOfLevel::Stratosphere:
            return "stratosphere";
        case TypeOfLevel::NominalTop:
            return "nominalTop";
        case TypeOfLevel::SeaBottom:
            return "seaBottom";
        case TypeOfLevel::Atmosphere:
            return "atmosphere";
        case TypeOfLevel::CumulonimbusBase:
            return "cumulonimbusBase";
        case TypeOfLevel::CumulonimbusTop:
            return "cumulonimbusTop";
        case TypeOfLevel::FreeConvection:
            return "freeConvection";
        case TypeOfLevel::ConvectiveCondensation:
            return "convectiveCondensation";
        case TypeOfLevel::NeutralBuoyancy:
            return "neutralBuoyancy";
        case TypeOfLevel::MostUnstableParcel:
            return "mostUnstableParcel";
        case TypeOfLevel::MixedLayerParcel:
            return "mixedLayerParcel";
        case TypeOfLevel::EffectiveInflowLayerBase:
            return "EffectiveInflowLayerBase";
        case TypeOfLevel::EffectiveInflowLayerTop:
            return "EffectiveInflowLayerTop";
        case TypeOfLevel::EffectiveInflowLayer:
            return "EffectiveInflowLayer";
        case TypeOfLevel::LowestLevelOfCloudCoverExceedance:
            return "lowestLevelOfCloudCoverExceedance";
        case TypeOfLevel::Isothermal:
            return "isothermal";
        case TypeOfLevel::IsobaricInPa:
            return "isobaricInPa";
        case TypeOfLevel::IsobaricInhPa:
            return "isobaricInhPa";
        case TypeOfLevel::IsobaricLayer:
            return "isobaricLayer";
        case TypeOfLevel::LowCloudLayer:
            return "lowCloudLayer";
        case TypeOfLevel::MediumCloudLayer:
            return "mediumCloudLayer";
        case TypeOfLevel::HighCloudLayer:
            return "highCloudLayer";
        case TypeOfLevel::MeanSea:
            return "meanSea";
        case TypeOfLevel::HeightAboveSea:
            return "heightAboveSea";
        case TypeOfLevel::HeightAboveSeaLayer:
            return "heightAboveSeaLayer";
        case TypeOfLevel::HeightAboveGround:
            return "heightAboveGround";
        case TypeOfLevel::HeightAboveGroundLayer:
            return "heightAboveGroundLayer";
        case TypeOfLevel::Sigma:
            return "sigma";
        case TypeOfLevel::SigmaLayer:
            return "sigmaLayer";
        case TypeOfLevel::Hybrid:
            return "hybrid";
        case TypeOfLevel::HybridLayer:
            return "hybridLayer";
        case TypeOfLevel::DepthBelowLand:
            return "depthBelowLand";
        case TypeOfLevel::DepthBelowLandLayer:
            return "depthBelowLandLayer";
        case TypeOfLevel::Theta:
            return "theta";
        case TypeOfLevel::ThetaLayer:
            return "thetaLayer";
        case TypeOfLevel::PressureFromGround:
            return "pressureFromGround";
        case TypeOfLevel::PressureFromGroundLayer:
            return "pressureFromGroundLayer";
        case TypeOfLevel::PotentialVorticity:
            return "potentialVorticity";
        case TypeOfLevel::Eta:
            return "eta";
        case TypeOfLevel::Snow:
            return "snow";
        case TypeOfLevel::SnowLayer:
            return "snowLayer";
        case TypeOfLevel::MixedLayerDepthGeneric:
            return "mixedLayerDepthGeneric";
        case TypeOfLevel::HybridHeight:
            return "hybridHeight";
        case TypeOfLevel::HybridPressure:
            return "hybridPressure";
        case TypeOfLevel::GeneralVertical:
            return "generalVertical";
        case TypeOfLevel::GeneralVerticalLayer:
            return "generalVerticalLayer";
        case TypeOfLevel::Soil:
            return "soil";
        case TypeOfLevel::SoilLayer:
            return "soilLayer";
        case TypeOfLevel::SeaIce:
            return "seaIce";
        case TypeOfLevel::SeaIceLayer:
            return "seaIceLayer";
        case TypeOfLevel::DepthBelowSea:
            return "depthBelowSea";
        case TypeOfLevel::OceanSurface:
            return "oceanSurface";
        case TypeOfLevel::DepthBelowSeaLayer:
            return "depthBelowSeaLayer";
        case TypeOfLevel::OceanSurfaceToBottom:
            return "oceanSurfaceToBottom";
        case TypeOfLevel::LakeBottom:
            return "lakeBottom";
        case TypeOfLevel::MixingLayer:
            return "mixingLayer";
        case TypeOfLevel::OceanModel:
            return "oceanModel";
        case TypeOfLevel::OceanModelLayer:
            return "oceanModelLayer";
        case TypeOfLevel::MixedLayerDepthByDensity:
            return "mixedLayerDepthByDensity";
        case TypeOfLevel::MixedLayerDepthByTemperature:
            return "mixedLayerDepthByTemperature";
        case TypeOfLevel::MixedLayerDepthByDiffusivity:
            return "mixedLayerDepthByDiffusivity";
        case TypeOfLevel::SnowTopOverIceOnWater:
            return "snowTopOverIceOnWater";
        case TypeOfLevel::SnowLayerOverIceOnWater:
            return "snowLayerOverIceOnWater";
        case TypeOfLevel::IceTopOnWater:
            return "iceTopOnWater";
        case TypeOfLevel::IceLayerOnWater:
            return "iceLayerOnWater";
        case TypeOfLevel::IceTopUnderSnowOnWater:
            return "iceTopUnderSnowOnWater";
        case TypeOfLevel::IceLayerUnderSnowOnWater:
            return "iceLayerUnderSnowOnWater";
        case TypeOfLevel::IceBottomOnWater:
            return "iceBottomOnWater";
        case TypeOfLevel::IndefiniteSoilDepth:
            return "indefiniteSoilDepth";
        case TypeOfLevel::MeltPondTop:
            return "meltPondTop";
        case TypeOfLevel::MeltPondBottom:
            return "meltPondBottom";
        case TypeOfLevel::EntireMeltPond:
            return "entireMeltPond";
        case TypeOfLevel::IceLayerAboveWaterSurface:
            return "iceLayerAboveWaterSurface";
        case TypeOfLevel::WaterSurfaceToIsothermalOceanLayer:
            return "waterSurfaceToIsothermalOceanLayer";
        case TypeOfLevel::TotalSoilLayer:
            return "totalSoilLayer";
        case TypeOfLevel::RootZone:
            return "rootZone";
        case TypeOfLevel::Roof:
            return "roof";
        case TypeOfLevel::RoofLayer:
            return "roofLayer";
        case TypeOfLevel::Wall:
            return "wall";
        case TypeOfLevel::WallLayer:
            return "wallLayer";
        case TypeOfLevel::Road:
            return "road";
        case TypeOfLevel::RoadLayer:
            return "roadLayer";
        case TypeOfLevel::UrbanCanyon:
            return "urbanCanyon";
        case TypeOfLevel::AbstractSingleLevel:
            return "abstractSingleLevel";
        case TypeOfLevel::AbstractMultipleLevels:
            return "abstractMultipleLevels";
        case TypeOfLevel::FlightLevel:
            return "flightLevel";
        case TypeOfLevel::AbstractLevel:
            return "abstractLevel";
    }
    return {};
}

// Checked at compile time: the enumerators of Enum, in order, are the generated names, and there are no others.
template <typename Enum, std::size_t N>
constexpr bool namesMatchEnum(const std::string_view (&names)[N]) {
    for (std::size_t i = 0; i < N; ++i) {
        if (nameOf(static_cast<Enum>(i)) != names[i]) {
            return false;
        }
    }
    return nameOf(static_cast<Enum>(N)).empty();
}

// Checked at compile time: byName holds the indices of names, in strictly increasing order of name.
template <std::size_t N>
constexpr bool sortedByName(const std::uint8_t (&byName)[N], const std::string_view (&names)[N]) {
    for (std::size_t i = 0; i < N; ++i) {
        if (byName[i] >= N || (i > 0 && !(names[byName[i - 1]] < names[byName[i]]))) {
            return false;
        }
    }
    return true;
}

constexpr bool defaultsAreValid() {
    if (std::size(kDefaultTypeOfLevel) != std::size(kLevtypeNames)) {
        return false;
    }
    for (const auto index : kDefaultTypeOfLevel) {
        if (index >= std::size(kTypeOfLevelNames)) {
            return false;
        }
    }
    return true;
}

constexpr unsigned bitCount(unsigned bits) {
    unsigned count = 0;
    for (; bits != 0; bits &= bits - 1) {
        ++count;
    }
    return count;
}

// Checked at compile time: kParams is sorted by paramId without duplicates, its levtypes, typeOfLevels and levels are
// in range, a param with a fixed level is legal on one levtype only, and only such a param has level values.
constexpr bool tablesAreConsistent() {
    for (std::size_t i = 0; i < std::size(kParams); ++i) {
        const auto& entry = kParams[i];
        if (entry.param <= 0 || (i > 0 && kParams[i - 1].param >= entry.param)) {
            return false;
        }
        if ((entry.levtypes >> std::size(kLevtypeNames)) != 0) {
            return false;
        }
        const bool supported = entry.typeOfLevel != kFree && entry.typeOfLevel != kUnsupported;
        if (supported && (entry.typeOfLevel >= std::size(kTypeOfLevelNames) || bitCount(entry.levtypes) != 1)) {
            return false;
        }
        if (entry.level != kNoLevel && (!supported || entry.level >= std::size(kLevels))) {
            return false;
        }
    }
    return true;
}

static_assert(namesMatchEnum<Levtype>(kLevtypeNames),
              "levtype_names in generate_level_mappings.sh does not match the enumerators of Levtype");
static_assert(namesMatchEnum<TypeOfLevel>(kTypeOfLevelNames),
              "type_of_level_names in generate_level_mappings.sh does not match the enumerators of TypeOfLevel");
static_assert(std::size(kLevtypeNames) <= 16, "LevelEntry::levtypes too small for the number of levtypes");
static_assert(std::size(kTypeOfLevelNames) < kUnsupported, "LevelEntry::typeOfLevel too small for the typeOfLevels");
static_assert(sortedByName(kLevtypesByName, kLevtypeNames), "kLevtypesByName is not sorted by name");
static_assert(sortedByName(kTypeOfLevelsByName, kTypeOfLevelNames), "kTypeOfLevelsByName is not sorted by name");
static_assert(defaultsAreValid(), "invalid kDefaultTypeOfLevel");
static_assert(std::size(kLevels) < kNoLevel, "LevelEntry::level too small for the number of levels");
static_assert(std::size(kParams) > 0, "no param level mappings generated");
// Evaluating tablesAreConsistent() at compile time takes several GB of memory with GCC 8 and 9, so it is only done
// with compilers known to handle it; tests/test_level_mappings.cc checks the tables with every compiler.
#if defined(__clang__) || defined(__INTEL_COMPILER) || defined(__INTEL_LLVM_COMPILER) || \
    (defined(__GNUC__) && __GNUC__ >= 14)
static_assert(tablesAreConsistent(), "inconsistent generated param level mappings");
#endif

const LevelEntry* find(Param param) noexcept {
    const auto* const end = std::end(kParams);
    const auto* const it  = std::lower_bound(std::begin(kParams), end, param,
                                             [](const LevelEntry& entry, Param p) { return entry.param < p; });
    return it != end && it->param == param ? it : nullptr;
}

// The only levtype entry is legal on, or nullopt if it is legal on none or several (or entry is nullptr).
std::optional<Levtype> onlyLevtype(const LevelEntry* entry) noexcept {
    if (entry == nullptr || bitCount(entry->levtypes) != 1) {
        return std::nullopt;
    }
    std::size_t index = 0;
    while (((entry->levtypes >> index) & 1U) == 0) {
        ++index;
    }
    return static_cast<Levtype>(index);
}

// The index of name in names, found with byName, or nullopt.
template <std::size_t N>
std::optional<std::size_t> indexOf(std::string_view name, const std::uint8_t (&byName)[N],
                                   const std::string_view (&names)[N]) noexcept {
    const auto* const end = std::end(byName);
    const auto* const it  = std::lower_bound(std::begin(byName), end, name,
                                             [&names](std::uint8_t index, std::string_view n) { return names[index] < n; });
    if (it != end && names[*it] == name) {
        return *it;
    }
    return std::nullopt;
}

}  // namespace


std::string_view name(const Levtype levtype) noexcept {
    return nameOf(levtype);
}

std::string_view name(const TypeOfLevel typeOfLevel) noexcept {
    return nameOf(typeOfLevel);
}

std::optional<Levtype> levtypeFromName(const std::string_view name) noexcept {
    if (const auto index = indexOf(name, kLevtypesByName, kLevtypeNames)) {
        return static_cast<Levtype>(*index);
    }
    return std::nullopt;
}

std::optional<TypeOfLevel> typeOfLevelFromName(const std::string_view name) noexcept {
    if (const auto index = indexOf(name, kTypeOfLevelsByName, kTypeOfLevelNames)) {
        return static_cast<TypeOfLevel>(*index);
    }
    return std::nullopt;
}

std::optional<TypeOfLevel> defaultTypeOfLevel(const Levtype levtype) noexcept {
    const auto index = static_cast<std::size_t>(levtype);
    if (index >= std::size(kDefaultTypeOfLevel)) {
        return std::nullopt;
    }
    return static_cast<TypeOfLevel>(kDefaultTypeOfLevel[index]);
}

std::optional<TypeOfLevel> typeOfLevel(const Param param, const Levtype levtype) noexcept {
    const auto index        = static_cast<std::size_t>(levtype);
    const auto* const entry = find(param);
    if (index >= std::size(kLevtypeNames) || entry == nullptr || ((entry->levtypes >> index) & 1U) == 0) {
        return std::nullopt;
    }
    if (entry->typeOfLevel == kFree) {
        return static_cast<TypeOfLevel>(kDefaultTypeOfLevel[index]);
    }
    if (entry->typeOfLevel == kUnsupported) {
        return std::nullopt;
    }
    return static_cast<TypeOfLevel>(entry->typeOfLevel);
}

std::optional<TypeOfLevel> typeOfLevel(const Param param) noexcept {
    if (const auto levtype = onlyLevtype(find(param))) {
        return typeOfLevel(param, *levtype);
    }
    return std::nullopt;
}

std::optional<Level> level(const Param param, const Levtype levtype) noexcept {
    // Only a param with a fixed level, on a supported typeOfLevel, has level values (see tablesAreConsistent).
    const auto index        = static_cast<std::size_t>(levtype);
    const auto* const entry = find(param);
    if (index >= std::size(kLevtypeNames) || entry == nullptr || ((entry->levtypes >> index) & 1U) == 0 ||
        entry->level == kNoLevel) {
        return std::nullopt;
    }
    return kLevels[entry->level];
}

std::optional<Level> level(const Param param) noexcept {
    if (const auto levtype = onlyLevtype(find(param))) {
        return level(param, *levtype);
    }
    return std::nullopt;
}

}  // namespace metkit::mappings
