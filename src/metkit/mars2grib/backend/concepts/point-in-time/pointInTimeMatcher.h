// SPDX-FileCopyrightText: 2025- European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0

///
/// @file pointInTimeMatcher.h
/// @brief Entry-level matcher for the GRIB `pointInTime` concept.
///
/// This header defines the runtime matcher used by the concept registry to
/// identify products that use point-in-time forecast semantics.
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

// Mappings
#include "eccodes/mappings/statistics/StatisticsMappings.h"

// Utils
#include "metkit/mars2grib/backend/concepts/point-in-time/pointInTimeEnum.h"
#include "metkit/mars2grib/utils/dictionary_traits/dictionary_access_traits.h"
#include "metkit/mars2grib/utils/generalUtils.h"
#include "metkit/mars2grib/utils/mars2gribExceptions.h"
#include "metkit/mars2grib/utils/paramMatcher.h"

namespace metkit::mars2grib::backend::concepts_ {

namespace {

template <class MarsDict_t>
bool isPointInTime(const MarsDict_t& mars) {
    using metkit::mars2grib::utils::dict_traits::get_opt;
    return get_opt<std::string>(mars, "timespan").value_or("none") == "none";
}

}  // namespace

///
/// @brief Match the `pointInTime` concept variant.
///
/// The matcher classifies instantaneous parameters as `PointInTimeType::Default`.
/// A parameter is instantaneous if the param statistics mappings
/// (`metkit/mappings/statistics`), generated from the ecCodes GRIB2 paramId
/// definitions, give it no statistical processing, except for:
/// - event probability products whose definitions carry no statistical
///   processing but which are statistical, or whose processing depends on
///   `timespan` (see the `statistics` matcher);
/// - params that are not in the mappings.
///
/// @tparam MarsDict_t Type of the MARS input dictionary
/// @tparam OptDict_t  Type of the options dictionary
///
/// @param[in] mars MARS input dictionary
/// @param[in] opt  Options dictionary
///
/// @return Local variant index for `PointInTimeType::Default`, or
/// `compile_time_registry_engine::MISSING` when the concept is inactive.
///
/// @throws metkit::mars2grib::utils::exceptions::Mars2GribMatcherException
/// If the required parameter metadata cannot be read or lower-level matcher
/// evaluation fails. Lower-level exceptions are preserved through
/// `std::throw_with_nested`.
///
template <class MarsDict_t, class OptDict_t>
std::size_t pointInTimeMatcher(const MarsDict_t& mars, const OptDict_t& opt) {
    try {

        using metkit::mars2grib::util::param_matcher::matchAny;
        using metkit::mars2grib::util::param_matcher::range;
        using metkit::mars2grib::utils::dict_traits::get_opt;
        using metkit::mars2grib::utils::dict_traits::get_or_throw;

        const auto param = get_or_throw<long>(mars, "param");

        // TODO (DGOV): Add typeOfStatisticalProcessing to these param definitions
        // Probabilities of anomalies over a time window and event probability products with average input, whose
        // ecCodes definitions carry no typeOfStatisticalProcessing (see the `statistics` matcher)
        if (matchAny(param, range(131001, 131005), 131009, 131010, 131020, 131021)) {
            return compile_time_registry_engine::MISSING;
        }

        // TODO (DGOV): Split these params in instant and statistical variants
        // Event probability products: point-in-time without `timespan`, minimum or maximum over a time range
        // otherwise (see the `statistics` matcher)
        if (matchAny(param, range(131073, 131081))) {
            if (!isPointInTime(mars)) {
                return compile_time_registry_engine::MISSING;
            }
            return static_cast<std::size_t>(PointInTimeType::Default);
        }

        // Params in the ecCodes GRIB2 definitions: point-in-time if they have no statistical processing
        if (eccodes::mappings::isKnownParam(param)) {
            if (!eccodes::mappings::isInstant(param)) {
                return compile_time_registry_engine::MISSING;
            }
            return static_cast<std::size_t>(PointInTimeType::Default);
        }

        // TODO: Remove these?
        // Params that are not in the mappings: ECMWF local encoding of GRIB1 params in GRIB2 (discipline 192)
        if (matchAny(param, 129172, 200199)) {
            return static_cast<std::size_t>(PointInTimeType::Default);
        }

        return compile_time_registry_engine::MISSING;
    }
    catch (...) {
        std::throw_with_nested(
            utils::exceptions::Mars2GribMatcherException("Unable to match `pointInTime` concept", Here()));
    }
}

}  // namespace metkit::mars2grib::backend::concepts_
