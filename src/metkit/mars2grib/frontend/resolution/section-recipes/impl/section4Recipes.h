//------------------------------------------------------------------------------
// Section 4 Recipes (runtime, static inline)
//------------------------------------------------------------------------------

// All elements needed to used the "dsl" objects to define recipes
#include "metkit/mars2grib/backend/sections/resolver/dsl.h"
#include "metkit/mars2grib/utils/generalUtils.h"

namespace metkit::mars2grib::frontend::resolution::recipes::impl {

using namespace metkit::mars2grib::backend::concepts_;
using namespace metkit::mars2grib::backend::sections::resolver::dsl;

// clang-format off

//------------------------------------------------------------------------------
// Section 4 – Individual Recipes
//------------------------------------------------------------------------------

inline const Recipe S4_R0 =
    make_recipe<0,
        Select<GeneratingProcessConcept>,
        Select<PointInTimeConcept>,
        Select<LevelConcept>,
        Select<ParamConcept>
    >();

inline const Recipe S4_R1 =
    make_recipe<1,
        Select<GeneratingProcessConcept>,
        Select<PointInTimeConcept>,
        Select<LevelConcept>,
        Select<ParamConcept>,
        Select<EnsembleConcept, EnsembleType::Individual>
    >();

inline const Recipe S4_R2 =
    make_recipe<2,
        Select<GeneratingProcessConcept>,
        Select<PointInTimeConcept>,
        Select<LevelConcept>,
        Select<ParamConcept>,
        Select<DerivedConcept>
    >();

inline const Recipe S4_R3 =
    make_recipe<3,
    Select<GeneratingProcessConcept>,
    Select<PointInTimeConcept>,
    Select<LevelConcept>,
    Select<ParamConcept>,
    Select<DerivedConcept>,
    Select<ClusterConcept, ClusterType::Rectangular>
    >();

inline const Recipe S4_R5 =
    make_recipe<5,
        Select<GeneratingProcessConcept>,
        Select<PointInTimeConcept>,
        Select<LevelConcept>,
        Select<ParamConcept>,
        Select<ProbabilityConcept>
    >();

inline const Recipe S4_R8 =
    make_recipe<8,
        Select<GeneratingProcessConcept>,
        Select<StatisticsConcept>,
        Select<LevelConcept>,
        Select<ParamConcept>
    >();


inline const Recipe S4_R9 =
    make_recipe<9,
        Select<GeneratingProcessConcept>,
        Select<StatisticsConcept>,
        Select<LevelConcept>,
        Select<ParamConcept>,
        Select<ProbabilityConcept>
    >();

inline const Recipe S4_R11 =
    make_recipe<11,
        Select<GeneratingProcessConcept>,
        Select<StatisticsConcept>,
        Select<LevelConcept>,
        Select<ParamConcept>,
        Select<EnsembleConcept, EnsembleType::Individual>
    >();

inline const Recipe S4_R12 =
    make_recipe<12,
        Select<GeneratingProcessConcept>,
        Select<StatisticsConcept>,
        Select<LevelConcept>,
        Select<ParamConcept>,
        Select<DerivedConcept>
    >();

// Simulated (synthetic) satellite data with channel, bandwidth and polarisation (WMO FT2026-1, ecCodes ECC-2272)
inline const Recipe S4_R204 =
    make_recipe<204,
        Select<GeneratingProcessConcept>,
        Select<PointInTimeConcept>,
        Select<SatelliteConcept>,
        Select<ParamConcept>
    >();

inline const Recipe S4_R205 =
    make_recipe<205,
        Select<GeneratingProcessConcept>,
        Select<PointInTimeConcept>,
        Select<SatelliteConcept>,
        Select<ParamConcept>,
        Select<EnsembleConcept, EnsembleType::Individual>
    >();

inline const Recipe S4_R40 =
    make_recipe<40,
        Select<GeneratingProcessConcept>,
        Select<PointInTimeConcept>,
        Select<LevelConcept>,
        Select<CompositionConcept, CompositionType::Chem>,
        Select<ParamConcept>
    >();

inline const Recipe S4_R41 =
    make_recipe<41,
        Select<GeneratingProcessConcept>,
        Select<PointInTimeConcept>,
        Select<LevelConcept>,
        Select<CompositionConcept, CompositionType::Chem>,
        Select<ParamConcept>,
        Select<EnsembleConcept, EnsembleType::Individual>
    >();

inline const Recipe S4_R42 =
    make_recipe<42,
        Select<GeneratingProcessConcept>,
        Select<StatisticsConcept>,
        Select<LevelConcept>,
        Select<CompositionConcept, CompositionType::Chem>,
        Select<ParamConcept>
    >();

inline const Recipe S4_R43 =
    make_recipe<43,
        Select<GeneratingProcessConcept>,
        Select<StatisticsConcept>,
        Select<LevelConcept>,
        Select<CompositionConcept, CompositionType::Chem>,
        Select<ParamConcept>,
        Select<EnsembleConcept, EnsembleType::Individual>
    >();

inline const Recipe S4_R50 =
    make_recipe<50,
        Select<GeneratingProcessConcept>,
        Select<PointInTimeConcept>,
        Select<LevelConcept>,
        Select<CompositionConcept, CompositionType::Aerosol>,
        Select<ParamConcept>
    >();

inline const Recipe S4_R45 =
    make_recipe<45,
        Select<GeneratingProcessConcept>,
        Select<PointInTimeConcept>,
        Select<LevelConcept>,
        Select<CompositionConcept, CompositionType::Aerosol>,
        Select<ParamConcept>,
        Select<EnsembleConcept, EnsembleType::Individual>
    >();

inline const Recipe S4_R46 =
    make_recipe<46,
        Select<GeneratingProcessConcept>,
        Select<StatisticsConcept>,
        Select<LevelConcept>,
        Select<CompositionConcept, CompositionType::Aerosol>,
        Select<ParamConcept>
    >();

inline const Recipe S4_R85 =
    make_recipe<85,
        Select<GeneratingProcessConcept>,
        Select<StatisticsConcept>,
        Select<LevelConcept>,
        Select<CompositionConcept, CompositionType::Aerosol>,
        Select<ParamConcept>,
        Select<EnsembleConcept, EnsembleType::Individual>
    >();

inline const Recipe S4_R48 =
    make_recipe<48,
        Select<GeneratingProcessConcept>,
        Select<PointInTimeConcept>,
        Select<LevelConcept>,
        Select<CompositionConcept, CompositionType::AerosolOptical>,
        Select<ParamConcept>
    >();

inline const Recipe S4_R49 =
    make_recipe<49,
        Select<GeneratingProcessConcept>,
        Select<StatisticsConcept>,
        Select<LevelConcept>,
        Select<CompositionConcept, CompositionType::AerosolOptical>,
        Select<ParamConcept>,
        Select<EnsembleConcept, EnsembleType::Individual>
    >();

inline const Recipe S4_R60 =
    make_recipe<60,
        Select<GeneratingProcessConcept>,
        Select<ReferenceTimeConcept, ReferenceTimeType::Reforecast>,
        Select<PointInTimeConcept>,
        Select<LevelConcept>,
        Select<ParamConcept>,
        Select<EnsembleConcept, EnsembleType::Individual>
    >();

inline const Recipe S4_R61 =
    make_recipe<61,
        Select<GeneratingProcessConcept>,
        Select<ReferenceTimeConcept, ReferenceTimeType::Reforecast>,
        Select<StatisticsConcept>,
        Select<LevelConcept>,
        Select<ParamConcept>,
        Select<EnsembleConcept, EnsembleType::Individual>
    >();

inline const Recipe S4_R76 =
    make_recipe<76,
        Select<GeneratingProcessConcept>,
        Select<PointInTimeConcept>,
        Select<LevelConcept>,
        // paramId before chemId: the ECMWF-local sector params (412000, 463000, 465000, ...) set localTablesVersion 2,
        // a local chem (e.g. 99, 919) needs 1; setting chemId last keeps both decodable (as the CAMS reanalysis a5)
        Select<ParamConcept>,
        Select<CompositionConcept, CompositionType::ChemicalSource>
    >();

inline const Recipe S4_R77 =
    make_recipe<77,
        Select<GeneratingProcessConcept>,
        Select<PointInTimeConcept>,
        Select<LevelConcept>,
        // paramId before chemId: the ECMWF-local sector params (412000, 463000, 465000, ...) set localTablesVersion 2,
        // a local chem (e.g. 99, 919) needs 1; setting chemId last keeps both decodable (as the CAMS reanalysis a5)
        Select<ParamConcept>,
        Select<CompositionConcept, CompositionType::ChemicalSource>,
        Select<EnsembleConcept, EnsembleType::Individual>
    >();

inline const Recipe S4_R78 =
    make_recipe<78,
        Select<GeneratingProcessConcept>,
        Select<StatisticsConcept>,
        Select<LevelConcept>,
        // paramId before chemId: the ECMWF-local sector params (412000, 463000, 465000, ...) set localTablesVersion 2,
        // a local chem (e.g. 99, 919) needs 1; setting chemId last keeps both decodable (as the CAMS reanalysis a5)
        Select<ParamConcept>,
        Select<CompositionConcept, CompositionType::ChemicalSource>
    >();

inline const Recipe S4_R80 =
    make_recipe<79,
        Select<GeneratingProcessConcept>,
        Select<PointInTimeConcept>,
        Select<LevelConcept>,
        Select<CompositionConcept, CompositionType::AerosolOpticalSource>,
        Select<ParamConcept>
    >();

inline const Recipe S4_R79 =
    make_recipe<79,
        Select<GeneratingProcessConcept>,
        Select<StatisticsConcept>,
        Select<LevelConcept>,
        // paramId before chemId: the ECMWF-local sector params (412000, 463000, 465000, ...) set localTablesVersion 2,
        // a local chem (e.g. 99, 919) needs 1; setting chemId last keeps both decodable (as the CAMS reanalysis a5)
        Select<ParamConcept>,
        Select<CompositionConcept, CompositionType::ChemicalSource>,
        Select<EnsembleConcept, EnsembleType::Individual>
    >();

inline const Recipe S4_R71 =
    make_recipe<71,
        Select<GeneratingProcessConcept>,
        Select<PointInTimeConcept>,
        Select<LevelConcept>,
        Select<ParamConcept>,
        Select<EnsembleConcept, EnsembleType::Individual>,
        Select<PostProcessingConcept>
    >();

inline const Recipe S4_R73 =
    make_recipe<73,
        Select<GeneratingProcessConcept>,
        Select<StatisticsConcept>,
        Select<LevelConcept>,
        Select<ParamConcept>,
        Select<EnsembleConcept, EnsembleType::Individual>,
        Select<PostProcessingConcept>
    >();

inline const Recipe S4_R86 =
    make_recipe<86,
        Select<GeneratingProcessConcept>,
        Select<PointInTimeConcept>,
        Select<LevelConcept>,
        Select<ParamConcept>,
        Select<QuantileConcept>
    >();

inline const Recipe S4_R87 =
    make_recipe<87,
        Select<GeneratingProcessConcept>,
        Select<StatisticsConcept>,
        Select<LevelConcept>,
        Select<ParamConcept>,
        Select<QuantileConcept>
    >();

inline const Recipe S4_R89 =
    make_recipe<89,
        Select<GeneratingProcessConcept>,
        Select<PointInTimeConcept>,
        Select<LevelConcept>,
        Select<ParamConcept>,
        Select<QuantileConcept>,
        Select<PostProcessingConcept>
    >();

inline const Recipe S4_R90 =
    make_recipe<90,
        Select<GeneratingProcessConcept>,
        Select<StatisticsConcept>,
        Select<LevelConcept>,
        Select<ParamConcept>,
        Select<QuantileConcept>,
        Select<PostProcessingConcept>
    >();

inline const Recipe S4_R99 =
    make_recipe<99,
        Select<GeneratingProcessConcept>,
        Select<PointInTimeConcept>,
        Select<ParamConcept>,
        Select<WaveConcept, WaveType::Spectra>
    >();

inline const Recipe S4_R100 =
    make_recipe<100,
        Select<GeneratingProcessConcept>,
        Select<PointInTimeConcept>,
        Select<ParamConcept>,
        Select<WaveConcept, WaveType::Spectra>,
        Select<EnsembleConcept, EnsembleType::Individual>
    >();

inline const Recipe S4_R103 =
    make_recipe<103,
        Select<GeneratingProcessConcept>,
        Select<PointInTimeConcept>,
        Select<LevelConcept>,
        Select<ParamConcept>,
        Select<WaveConcept, WaveType::Period>
    >();

inline const Recipe S4_R104 =
    make_recipe<104,
        Select<GeneratingProcessConcept>,
        Select<PointInTimeConcept>,
        Select<LevelConcept>,
        Select<ParamConcept>,
        Select<WaveConcept, WaveType::Period>,
        Select<EnsembleConcept, EnsembleType::Individual>
    >();

inline const Recipe S4_R140 =
    make_recipe<140,
        Select<GeneratingProcessConcept>,
        Select<ReferenceTimeConcept, ReferenceTimeType::Reforecast>,
        Select<PointInTimeConcept>,
        Select<LevelConcept>,
        Select<ParamConcept>,
        Select<WaveConcept, WaveType::Period>,
        Select<EnsembleConcept, EnsembleType::Individual>
    >();

inline const Recipe S4_R142 =
    make_recipe<142,
        Select<GeneratingProcessConcept>,
        Select<ReferenceTimeConcept, ReferenceTimeType::Reforecast>,
        Select<PointInTimeConcept>,
        Select<ParamConcept>,
        Select<WaveConcept, WaveType::Spectra>,
        Select<EnsembleConcept, EnsembleType::Individual>
    >();

inline const Recipe S4_R144 =
    make_recipe<144,
        Select<GeneratingProcessConcept>,
        Select<StatisticsConcept>,
        Select<LevelConcept>,
        Select<ParamConcept>,
        Select<WaveConcept, WaveType::Period>
    >();

inline const Recipe S4_R145 =
    make_recipe<145,
        Select<GeneratingProcessConcept>,
        Select<StatisticsConcept>,
        Select<LevelConcept>,
        Select<ParamConcept>,
        Select<WaveConcept, WaveType::Period>,
        Select<EnsembleConcept, EnsembleType::Individual>
    >();

inline const Recipe S4_R106 =
    make_recipe<106,
        Select<GeneratingProcessConcept>,
        Select<StatisticsConcept>,
        Select<LevelConcept>,
        Select<ParamConcept>,
        Select<EnsembleConcept, EnsembleType::Individual>,
        Select<ReferencePeriodConcept>
    >();

inline const Recipe S4_R107 =
    make_recipe<107,
        Select<GeneratingProcessConcept>,
        Select<StatisticsConcept>,
        Select<LevelConcept>,
        Select<ParamConcept>,
        Select<DerivedConcept>,
        Select<ReferencePeriodConcept>
    >();

inline const Recipe S4_R112 =
    make_recipe<112,
        Select<GeneratingProcessConcept>,
        Select<StatisticsConcept>,
        Select<LevelConcept>,
        Select<ProbabilityConcept>,
        Select<ParamConcept>,
        Select<ReferencePeriodConcept>
    >();

inline const Recipe S4_R121 =
    make_recipe<121,
        Select<GeneratingProcessConcept>,
        Select<PointInTimeConcept>,
        Select<LevelConcept>,
        Select<ParamConcept>,
        Select<EnsembleConcept, EnsembleType::LargeEnsemble>,
        Select<ProbabilityConcept>,
        Select<FocalStatisticsConcept>
    >();

inline const Recipe S4_R122 =
    make_recipe<122,
        Select<GeneratingProcessConcept>,
        Select<StatisticsConcept>,
        Select<LevelConcept>,
        Select<ParamConcept>,
        Select<EnsembleConcept, EnsembleType::LargeEnsemble>,
        Select<ProbabilityConcept>,
        Select<FocalStatisticsConcept>
    >();

inline const Recipe S4_R131 =
    make_recipe<131,
        Select<GeneratingProcessConcept>,
        Select<PointInTimeConcept>,
        Select<LevelConcept>,
        Select<ProbabilityConcept>,
        Select<ParamConcept>,
        Select<ReferencePeriodConcept>
    >();

inline const Recipe S4_R132 =
    make_recipe<132,
        Select<GeneratingProcessConcept>,
        Select<PointInTimeConcept>,
        Select<LevelConcept>,
        Select<ParamConcept>,
        Select<ReferencePeriodConcept>,
        Select<QuantileConcept>
    >();

inline const Recipe S4_R134 =
    make_recipe<134,
        Select<GeneratingProcessConcept>,
        Select<StatisticsConcept>,
        Select<LevelConcept>,
        Select<ParamConcept>,
        Select<ReferencePeriodConcept>,
        Select<QuantileConcept>
    >();

inline const Recipe S4_R133 =
    make_recipe<133,
        Select<GeneratingProcessConcept>,
        Select<PointInTimeConcept>,
        Select<LevelConcept>,
        Select<ParamConcept>,
        Select<ReferencePeriodConcept>,
        Select<QuantileConcept>,
        Select<PostProcessingConcept>
    >();

inline const Recipe S4_R135 =
    make_recipe<135,
        Select<GeneratingProcessConcept>,
        Select<StatisticsConcept>,
        Select<LevelConcept>,
        Select<ParamConcept>,
        Select<ReferencePeriodConcept>,
        Select<QuantileConcept>,
        Select<PostProcessingConcept>
    >();

inline const Recipe S4_R152 =
    make_recipe<152,
        Select<GeneratingProcessConcept>,
        Select<ReferenceTimeConcept, ReferenceTimeType::Reforecast>,
        Select<PointInTimeConcept>,
        Select<LevelConcept>,
        Select<CompositionConcept, CompositionType::Chem>,
        Select<ParamConcept>,
        Select<EnsembleConcept, EnsembleType::Individual>
    >();

inline const Recipe S4_R153 =
    make_recipe<153,
        Select<GeneratingProcessConcept>,
        Select<ReferenceTimeConcept, ReferenceTimeType::Reforecast>,
        Select<StatisticsConcept>,
        Select<LevelConcept>,
        Select<CompositionConcept, CompositionType::Chem>,
        Select<ParamConcept>,
        Select<EnsembleConcept, EnsembleType::Individual>
    >();

//------------------------------------------------------------------------------
// Section 4 – Aggregated Recipes
//------------------------------------------------------------------------------

inline const Recipes Section4Recipes{ 4,
    std::vector<const Recipe*>{
        &S4_R0,  &S4_R1,  &S4_R2, &S4_R3, &S4_R5, &S4_R9,
        &S4_R8,  &S4_R11, &S4_R12,
        &S4_R40, &S4_R41, &S4_R42, &S4_R43,
        &S4_R50, &S4_R45, &S4_R46, &S4_R85,
        &S4_R48, &S4_R49,
        &S4_R60, &S4_R61, &S4_R71, &S4_R73,
        &S4_R76, &S4_R77, &S4_R78, &S4_R79, &S4_R80,
        &S4_R86, &S4_R87, &S4_R89, &S4_R90,
        &S4_R99, &S4_R100,
        &S4_R103, &S4_R104, &S4_R106, &S4_R107, &S4_R112,
        &S4_R140, &S4_R142,
        &S4_R121, &S4_R122, &S4_R131,
        &S4_R132, &S4_R133, &S4_R134, &S4_R135,
        &S4_R144, &S4_R145,
        &S4_R152, &S4_R153,
        &S4_R204, &S4_R205
    }
};

// clang-format on

}  // namespace metkit::mars2grib::frontend::resolution::recipes::impl
