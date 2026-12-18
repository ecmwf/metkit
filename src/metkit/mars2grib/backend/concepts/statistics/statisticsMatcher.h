// SPDX-FileCopyrightText: 2025- European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0

///
/// @file statisticsMatcher.h
/// @brief Entry-level matcher for the GRIB `statistics` concept.
///
/// This header defines the runtime matcher used by the concept registry to
/// identify statistical-processing semantics from the MARS parameter code.
///
/// The matcher follows the standard mars2grib matching contract:
/// - return a local concept variant index when the concept is active,
/// - return `compile_time_registry_engine::MISSING` when it is not active,
/// - wrap runtime failures as nested `Mars2GribMatcherException` instances.
///
/// @ingroup mars2grib_backend_concepts
///
#pragma once

// System include
#include <cstddef>
#include <exception>
#include <optional>
#include <string>

// Mappings
#include "eccodes/mappings/statistics/StatisticsMappings.h"

// Utils
#include "metkit/mars2grib/backend/compile-time-registry-engine/common.h"
#include "metkit/mars2grib/backend/concepts/statistics/statisticsEnum.h"
#include "metkit/mars2grib/utils/dictionary_traits/dictionary_access_traits.h"
#include "metkit/mars2grib/utils/generalUtils.h"
#include "metkit/mars2grib/utils/mars2gribExceptions.h"
#include "metkit/mars2grib/utils/paramMatcher.h"

namespace metkit::mars2grib::backend::concepts_ {

namespace {

template <class MarsDict_t>
bool isTimeRange(const MarsDict_t& mars) {
    using metkit::mars2grib::utils::dict_traits::get_opt;
    return get_opt<std::string>(mars, "timespan").value_or("none") != "none";
}

// The `StatisticsType` of a typeOfStatisticalProcessing from the param statistics mappings, or nullopt for
// Instant. One case per enumerator and no default, so that the compiler (-Wswitch) warns when one is added.
inline std::optional<StatisticsType> toStatisticsType(const eccodes::mappings::TypeOfStatisticalProcessing tosp) {
    using eccodes::mappings::TypeOfStatisticalProcessing;
    switch (tosp) {
        case TypeOfStatisticalProcessing::Average:
            return StatisticsType::Average;
        case TypeOfStatisticalProcessing::Accumulation:
            return StatisticsType::Accumulation;
        case TypeOfStatisticalProcessing::Maximum:
            return StatisticsType::Maximum;
        case TypeOfStatisticalProcessing::Minimum:
            return StatisticsType::Minimum;
        case TypeOfStatisticalProcessing::StandardDeviation:
            return StatisticsType::StandardDeviation;
        case TypeOfStatisticalProcessing::Severity:
            return StatisticsType::Severity;
        case TypeOfStatisticalProcessing::Mode:
            return StatisticsType::Mode;
        case TypeOfStatisticalProcessing::Instant:
            return std::nullopt;
    }
    return std::nullopt;
}

}  // namespace

///
/// @brief Match the `statistics` concept variant.
///
/// The matcher maps statistical MARS parameter codes onto the appropriate
/// local `StatisticsType` variant for the innermost operation. The variant is
/// taken from the param statistics mappings (`metkit/mappings/statistics`),
/// generated from the ecCodes GRIB2 paramId definitions, except for:
/// - event probability products whose definitions carry no statistical
///   processing, or whose processing depends on `timespan`;
/// - index products, which use the operation of their underlying field; their
///   outer IndexProcessing window is supplied by the ProductTimeSpec shape;
/// - params that are not in the mappings.
///
/// @tparam MarsDict_t Type of the MARS input dictionary
/// @tparam OptDict_t  Type of the options dictionary
///
/// @param[in] mars MARS input dictionary
/// @param[in] opt  Options dictionary
///
/// @return Local statistics variant index, or
/// `compile_time_registry_engine::MISSING` when no statistical-processing
/// concept is active.
///
/// @throws metkit::mars2grib::utils::exceptions::Mars2GribMatcherException
/// If the required parameter metadata cannot be read or lower-level matcher
/// evaluation fails. Lower-level exceptions are preserved through
/// `std::throw_with_nested`.
///
template <class MarsDict_t, class OptDict_t>
std::size_t statisticsMatcher(const MarsDict_t& mars, const OptDict_t& opt) {
    try {
        using metkit::mars2grib::util::param_matcher::matchAny;
        using metkit::mars2grib::util::param_matcher::range;
        using metkit::mars2grib::utils::dict_traits::get_opt;
        using metkit::mars2grib::utils::dict_traits::get_or_throw;
        using metkit::mars2grib::utils::dict_traits::has;

        const auto param = get_or_throw<long>(mars, "param");

        // TODO (DGOV): Add typeOfStatisticalProcessing to these param definitions
        // Probabilities of anomalies over a time window: 2t, skt, msl (eefo, sfc) and temperature (enfo, pl) means.
        // Their ecCodes definitions carry no typeOfStatisticalProcessing.
        if (matchAny(param, range(131001, 131005), 131009, 131010)) {
            return static_cast<std::size_t>(StatisticsType::Average);
        }

        // TODO (DGOV): Add typeOfStatisticalProcessing to these param definitions
        // Event probability products with average input. Their ecCodes definitions carry no
        // typeOfStatisticalProcessing.
        if (matchAny(param, 131020, 131021)) {
            return static_cast<std::size_t>(StatisticsType::Average);
        }

        // TODO (DGOV): Split these params in instant and statistical variants
        // Event probability products with minimum (131073) or maximum input over a time range; point-in-time
        // without `timespan` (see the `pointInTime` matcher).
        if (matchAny(param, range(131073, 131081))) {
            if (!isTimeRange(mars)) {
                return compile_time_registry_engine::MISSING;
            }
            return static_cast<std::size_t>(param == 131073 ? StatisticsType::Minimum : StatisticsType::Maximum);
        }

        // Index products: the variant is the innermost operation. The ProductTimeSpec
        // shape supplies the implicit outer IndexProcessing window.
        if (matchAny(param, 132045, 132165, 132167)) {
            return static_cast<std::size_t>(StatisticsType::Average);
        }
        if (matchAny(param, 132144, 132228)) {
            return static_cast<std::size_t>(StatisticsType::Accumulation);
        }
        if (matchAny(param, 132044, 132049, 132059, 132201, 132216)) {
            return static_cast<std::size_t>(StatisticsType::Maximum);
        }
        if (matchAny(param, 132202)) {
            return static_cast<std::size_t>(StatisticsType::Minimum);
        }

        // Params in the ecCodes GRIB2 definitions: statistical if their typeOfStatisticalProcessing is not Instant
        if (eccodes::mappings::isKnownParam(param)) {
            if (const auto tosp = eccodes::mappings::typeOfStatisticalProcessing(param)) {
                if (const auto type = toStatisticsType(*tosp)) {
                    return static_cast<std::size_t>(*type);
                }
            }
            return compile_time_registry_engine::MISSING;
        }

        // TODO: Remove these params?
        // Params that are not in the ecCodes GRIB2 definitions
        if (matchAny(param, range(222001, 222256), range(233032, 233035))) {
            return static_cast<std::size_t>(StatisticsType::Accumulation);
        }
        if (matchAny(param, 228053, 228059, 228060, range(235062, 235064))) {
            return static_cast<std::size_t>(StatisticsType::Average);
        }

        return compile_time_registry_engine::MISSING;
    }
    catch (...) {
        std::throw_with_nested(
            utils::exceptions::Mars2GribMatcherException("Unable to match `statistics` concept", Here()));
    }
}

}  // namespace metkit::mars2grib::backend::concepts_
