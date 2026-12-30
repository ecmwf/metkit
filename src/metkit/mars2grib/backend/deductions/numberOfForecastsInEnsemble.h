// SPDX-FileCopyrightText: 2025- European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0

///
/// @file numberOfForecastsInEnsemble.h
/// @brief Deduction of the GRIB `numberOfForecastsInEnsemble` key.
///
/// This header defines deduction utilities used by the mars2grib backend
/// to resolve the **total number of forecasts in an ensemble**.
///
/// The value cannot in general be inferred from the MARS request alone: it is
/// taken from the parameter dictionary, with a default of 51 when not provided.
/// The exception is `type=ssd` (simulated satellite images), which exist for the
/// control forecast only and always resolve to an ensemble of one member.
///
/// The MARS key `number` (perturbation number) is used exclusively for
/// consistency validation and does not affect the returned value.
///
/// Error handling follows a strict fail-fast strategy:
/// - missing or invalid inputs cause immediate failure
/// - errors are reported using domain-specific deduction exceptions
/// - original errors are preserved via nested exception propagation
///
/// Logging follows the mars2grib deduction policy:
/// - RESOLVE: value resolved from one or more input dictionaries
///
/// @section References
/// Concept:
/// - @ref ensembleEncoding.h
///
/// Related deductions:
/// - @ref perturbationNumber.h
/// - @ref typeOfEnsembleForecast.h
///
/// @ingroup mars2grib_backend_deductions
///
#pragma once

#include <string>

#include "eckit/log/Log.h"
#include "metkit/mars2grib/utils/dictionary_traits/dictionary_access_traits.h"
#include "metkit/mars2grib/utils/generalUtils.h"

#include "metkit/config/LibMetkit.h"
#include "metkit/mars2grib/utils/logUtils.h"
#include "metkit/mars2grib/utils/mars2gribExceptions.h"

namespace metkit::mars2grib::backend::deductions {

///
/// @brief Resolve the GRIB `numberOfForecastsInEnsemble` key.
///
/// @section Deduction contract
/// - Reads: `mars["type"]`, `par["numberOfForecastsInEnsemble"]`, `mars["number"]`
/// - Writes: none
/// - Side effects: logging (RESOLVE)
/// - Failure mode: throws
///
/// This deduction resolves the total number of ensemble forecasts.
///
/// Resolution follows a strict precedence order:
///
/// 1. `mars::type == "ssd"` → 1, whatever `par::numberOfForecastsInEnsemble` says:
///    simulated satellite images exist for the control forecast only (DPRODGOV-151)
/// 2. `par::numberOfForecastsInEnsemble`, if present, taken verbatim
/// 3. Default: 51
///
/// The MARS perturbation number (`mars["number"]`) is optional and
/// used only for consistency validation.
///
/// @tparam MarsDict_t
/// Type of the MARS dictionary. Optionally provide `type` and `number`.
///
/// @tparam ParDict_t
/// Type of the parameter dictionary. Optionally provide `numberOfForecastsInEnsemble`.
///
/// @tparam OptDict_t
/// Type of the options dictionary (unused).
///
/// @param[in] mars
/// MARS dictionary providing the type and the perturbation number.
///
/// @param[in] par
/// Parameter dictionary providing the ensemble size (ignored for `type=ssd`).
///
/// @param[in] opt
/// Options dictionary (unused).
///
/// @return
/// The total number of forecasts in the ensemble.
///
/// @throws metkit::mars2grib::utils::exceptions::Mars2GribDeductionException
/// If the perturbation number is negative or bigger than the resolved
/// ensemble size, or if any unexpected error occurs during deduction.
///
/// @note
/// This deduction is fully deterministic and does not depend on
/// pre-existing GRIB header state.
///
template <class MarsDict_t, class ParDict_t, class OptDict_t>
long resolve_NumberOfForecastsInEnsemble_or_throw(const MarsDict_t& mars, const ParDict_t& par, const OptDict_t& opt) {

    using metkit::mars2grib::utils::dict_traits::get_opt;
    using metkit::mars2grib::utils::dict_traits::get_or_throw;
    using metkit::mars2grib::utils::dict_traits::has;
    using metkit::mars2grib::utils::exceptions::Mars2GribDeductionException;

    try {

        // Simulated satellite images (type=ssd) exist for the control forecast only: an ensemble of one member
        // (DPRODGOV-151), whatever the size of the ensemble the control belongs to.
        // Otherwise read from misc, or default to 51
        const auto numberOfForecastsInEnsemble = (get_opt<std::string>(mars, "type").value_or("") == "ssd")
                                                     ? 1L
                                                     : get_opt<long>(par, "numberOfForecastsInEnsemble").value_or(51L);
        const auto perturbationNumber          = get_opt<long>(mars, "number");

        // Basic validation
        if (perturbationNumber.has_value()) {
            if (*perturbationNumber < 0) {
                std::string errMsg = "`perturbationNumber` (";
                errMsg += std::to_string(*perturbationNumber);
                errMsg += ") is negative";
                throw Mars2GribDeductionException(errMsg, Here());
            }
            if (*perturbationNumber > numberOfForecastsInEnsemble) {
                std::string errMsg = "`perturbationNumber` (";
                errMsg += std::to_string(*perturbationNumber);
                errMsg += ") is bigger than `numberOfForecastsInEnsemble` (";
                errMsg += std::to_string(numberOfForecastsInEnsemble);
                errMsg += ")";
                throw Mars2GribDeductionException(errMsg, Here());
            }
        }

        // Logging of the par::numberOfForecastsInEnsemble
        MARS2GRIB_LOG_RESOLVE([&]() {
            std::string logMsg = "`numberOfForecastsInEnsemble` resolved from input dictionaries: value='";
            logMsg += std::to_string(numberOfForecastsInEnsemble);
            logMsg += "'";
            return logMsg;
        }());

        return numberOfForecastsInEnsemble;
    }
    catch (...) {

        // Rethrow nested exceptions
        std::throw_with_nested(Mars2GribDeductionException(
            "Failed to resolve `numberOfForecastsInEnsemble` from input dictionaries", Here()));
    };

    // Remove compiler warning
    mars2gribUnreachable();
};


}  // namespace metkit::mars2grib::backend::deductions
