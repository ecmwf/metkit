// SPDX-FileCopyrightText: 2025- European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0

///
/// @file ensembleMatcher.h
/// @brief Entry-level matcher for the GRIB `ensemble` concept.
///
/// This header defines the runtime matcher used by the concept registry to
/// decide whether ensemble-member metadata is active for a MARS request.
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
#include <string>

// Utils
#include "metkit/mars2grib/backend/concepts/ensemble/ensembleEnum.h"
#include "metkit/mars2grib/utils/dictionary_traits/dictionary_access_traits.h"
#include "metkit/mars2grib/utils/generalUtils.h"
#include "metkit/mars2grib/utils/mars2gribExceptions.h"
#include "metkit/mars2grib/utils/paramMatcher.h"

namespace metkit::mars2grib::backend::concepts_ {

///
/// @brief Match the `ensemble` concept variant.
///
/// The concept is active as `EnsembleType::Individual` when the MARS request
/// contains `number`.
///
/// @tparam MarsDict_t Type of the MARS input dictionary
/// @tparam OptDict_t  Type of the options dictionary
///
/// @param[in] mars MARS input dictionary
/// @param[in] opt  Options dictionary
///
/// @return Local variant index for `EnsembleType::Individual`, or
/// `compile_time_registry_engine::MISSING` when the concept is inactive.
///
/// @throws metkit::mars2grib::utils::exceptions::Mars2GribMatcherException
/// If matcher evaluation fails. Lower-level exceptions are preserved through
/// `std::throw_with_nested`.
///
template <class MarsDict_t, class OptDict_t>
std::size_t ensembleMatcher(const MarsDict_t& mars, const OptDict_t& opt) {

    // Skip model-error products: in that case "number" identifies the
    // model-error realization, not an ensemble member.
    try {
        using metkit::mars2grib::util::param_matcher::matchAny;
        using metkit::mars2grib::util::param_matcher::range;
        using metkit::mars2grib::utils::dict_traits::get_or_throw;
        using metkit::mars2grib::utils::dict_traits::has;

        const auto klass  = get_or_throw<std::string>(mars, "class");
        const auto stream = get_or_throw<std::string>(mars, "stream");
        const auto type   = get_or_throw<std::string>(mars, "type");

        // Control forecasts carry no MARS `number`; it is implied to be 0, and they are encoded as ensemble member 0
        // rather than as deterministic fields
        // Note: stream=oper,type=fc of class=od and class=rd is a control forecast, and so are its ecPoint
        // (type=gbf/gwt) and its simulated satellite images (type=ssd, DPRODGOV-151). Other classes are not
        // ensemble systems (e.g. class=mc).
        if (type == "cf" || ((klass == "od" || klass == "rd") && stream == "oper" &&
                             (type == "fc" || type == "gbf" || type == "gwt" || type == "ssd"))) {
            return static_cast<std::size_t>(EnsembleType::Individual);
        }

        if (has(mars, "number") &&
            !(type == "me" || type == "efi" || type == "efic" || type == "sot" || type == "cm" || type == "cr")) {
            return static_cast<std::size_t>(EnsembleType::Individual);
        }
        else if (type == "ep") {
            // Only the strike probabilities use the large-ensemble templates (PDT 4.121/4.122). The other
            // probabilities (PDT 4.5/4.9/4.112/4.131) carry no ensemble metadata.
            const long param = get_or_throw<long>(mars, "param");
            if (matchAny(param, 131089, 131090, 131091)) {
                return static_cast<std::size_t>(EnsembleType::LargeEnsemble);
            }
            else {
                return compile_time_registry_engine::MISSING;
            }
        }
        else {
            return compile_time_registry_engine::MISSING;
        }
    }
    catch (...) {
        std::throw_with_nested(
            utils::exceptions::Mars2GribMatcherException("Unable to match `ensemble` concept", Here()));
    }
}

}  // namespace metkit::mars2grib::backend::concepts_
