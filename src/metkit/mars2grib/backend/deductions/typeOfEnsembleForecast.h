// SPDX-FileCopyrightText: 2025- European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0

///
/// @file typeOfEnsembleForecast.h
/// @brief Deduction of the GRIB `typeOfEnsembleForecast` identifier.
///
/// This header defines the deduction responsible for resolving the
/// GRIB `typeOfEnsembleForecast` key (Code Table 4.6), which describes
/// the nature of ensemble perturbations.
///
/// The value may be provided explicitly via parametrization or
/// deduced deterministically from MARS metadata.
///
/// Deductions:
/// - extract values from input dictionaries
/// - apply deterministic resolution logic
/// - emit structured diagnostic logging
///
/// Deductions do NOT:
/// - infer missing values beyond defined rules
/// - apply silent fallbacks
/// - rely on pre-existing GRIB header state
///
/// Error handling follows a strict fail-fast strategy with nested
/// exception propagation to preserve full diagnostic context.
///
/// Logging policy:
/// - RESOLVE: value deduced from input dictionaries
/// - OVERRIDE: explicit user override via parameter dictionary
///
/// @section References
/// Concept:
/// - @ref ensembleEncoding.h
///
/// Related deductions:
/// - @ref perturbationNumber.h
/// - @ref numberOfForecastsInEnsemble.h
///
/// @ingroup mars2grib_backend_deductions
///
#pragma once

// System includes
#include <string>

// Tables includes
#include "metkit/mars2grib/backend/deductions/perturbationNumber.h"
#include "metkit/mars2grib/backend/tables/typeOfEnsembleForecast.h"
#include "metkit/mars2grib/utils/dictionary_traits/dictionary_access_traits.h"
#include "metkit/mars2grib/utils/generalUtils.h"

// Core deduction includes
#include "metkit/config/LibMetkit.h"
#include "metkit/mars2grib/utils/logUtils.h"
#include "metkit/mars2grib/utils/mars2gribExceptions.h"

namespace metkit::mars2grib::backend::deductions {

///
/// @brief Resolve the GRIB `typeOfEnsembleForecast` key.
///
/// Resolution follows a strict precedence order:
///
/// 1. **Explicit override**
/// If `par::typeOfEnsembleForecast` is present, its value is taken
/// as authoritative and validated against GRIB Code Table 4.6.
///
/// 2. **Automatic deduction**
/// If no override is provided, the value is deduced from `mars::type`:
/// - `"cf"` → `Unperturbed`
/// - `"ssd"` → `Unperturbed` (simulated satellite images of the control forecast: `stream=oper` of `class=od`
///   and `class=rd`, DPRODGOV-151)
/// - `"pf"` → `Perturbed`
/// - `"fc"`, `"gbf"`, `"gwt"`, `"an"`, `"4v"`, `"4i"`, `"eme"` → `Unperturbed` for member 0, `Perturbed` otherwise
///   (seasonal `"fc"` streams use the model-physics variants)
/// - `"icp"` → `InitialConditionsPerturbations`
/// - `"ep"` → `Perturbed`
///
/// Any unsupported input results in a deduction failure.
///
/// @tparam MarsDict_t Type of the MARS dictionary
/// @tparam ParDict_t  Type of the parameter dictionary
/// @tparam OptDict_t  Type of the options dictionary (unused)
///
/// @param[in] mars MARS dictionary
/// @param[in] par  Parameter dictionary
/// @param[in] opt  Options dictionary (unused)
///
/// @return The resolved `TypeOfEnsembleForecast` enumeration value
///
/// @throws metkit::mars2grib::utils::exceptions::Mars2GribDeductionException
/// If the value cannot be resolved
///
/// @note
/// This deduction is deterministic and authoritative for
/// `typeOfEnsembleForecast`.
///
template <class MarsDict_t, class ParDict_t, class OptDict_t>
tables::TypeOfEnsembleForecast resolve_TypeOfEnsembleForecast_or_throw(const MarsDict_t& mars, const ParDict_t& par,
                                                                       const OptDict_t& opt) {

    using metkit::mars2grib::utils::dict_traits::get_or_throw;
    using metkit::mars2grib::utils::dict_traits::has;
    using metkit::mars2grib::utils::exceptions::Mars2GribDeductionException;

    try {
        // Get mars type from dictionary

        if (has(par, "typeOfEnsembleForecast")) {

            // Retrieve mandatory typeOfEnsembleForecast from parameter dictionary
            const auto typeOfEnsembleForecastVal = get_or_throw<long>(par, "typeOfEnsembleForecast");

            // Get the enum value
            const auto typeOfEnsembleForecast =
                tables::long2enum_TypeOfEnsembleForecast_or_throw(typeOfEnsembleForecastVal);

            // Emit RESOLVE log entry
            MARS2GRIB_LOG_OVERRIDE([&]() {
                std::string logMsg = "`typeOfEnsembleForecast` overridden from parameter dictionary: value='";
                logMsg += tables::enum2name_TypeOfEnsembleForecast_or_throw(typeOfEnsembleForecast);
                logMsg += "'";
                return logMsg;
            }());

            // Success exit point
            return typeOfEnsembleForecast;
        }
        else {
            tables::TypeOfEnsembleForecast typeOfEnsembleForecast = tables::TypeOfEnsembleForecast::Missing;

            const auto type = get_or_throw<std::string>(mars, "type");

            if (type == "fc") {
                const auto klass              = get_or_throw<std::string>(mars, "class");
                const auto stream             = get_or_throw<std::string>(mars, "stream");
                const auto perturbationNumber = resolve_PerturbationNumber_or_throw(mars, par, opt);

                const bool isSeasonalEnsemble = (klass == "od" || klass == "rd" || klass == "c3") &&
                                                (stream == "sfdd" || stream == "sfmd" || stream == "shdd" ||
                                                 stream == "shmd" || stream == "sfdp" || stream == "shdp");

                if (isSeasonalEnsemble) {
                    if (perturbationNumber == 0) {
                        typeOfEnsembleForecast = tables::TypeOfEnsembleForecast::ModelPhysicsPerturbations;
                    }
                    else {
                        typeOfEnsembleForecast = tables::TypeOfEnsembleForecast::InitialAndModelPhysicsPerturbations;
                    }
                }
                else {
                    if (perturbationNumber == 0) {
                        typeOfEnsembleForecast = tables::TypeOfEnsembleForecast::Unperturbed;
                    }
                    else {
                        typeOfEnsembleForecast = tables::TypeOfEnsembleForecast::Perturbed;
                    }
                }
            }
            else if (type == "cf" || type == "ssd") {
                // type=ssd: simulated satellite images of the control forecast (stream=oper of class=od and class=rd;
                // DPRODGOV-151), the only case in which they are encoded as an ensemble member
                typeOfEnsembleForecast = tables::TypeOfEnsembleForecast::Unperturbed;
            }
            else if (type == "pf") {
                typeOfEnsembleForecast = tables::TypeOfEnsembleForecast::Perturbed;
            }
            else if (type == "an" || type == "4v" || type == "4i" || type == "eme") {
                // Analysis products (and model errors) of an individual member of an ensemble of data assimilations
                // (e.g. stream=elda): as the forecast of that member. Code Table 4.6 has no analysis-specific entries.
                const auto perturbationNumber = resolve_PerturbationNumber_or_throw(mars, par, opt);
                typeOfEnsembleForecast        = (perturbationNumber == 0) ? tables::TypeOfEnsembleForecast::Unperturbed
                                                                          : tables::TypeOfEnsembleForecast::Perturbed;
            }
            else if (type == "gbf" || type == "gwt") {
                // ecPoint (weather-type subgrid-calibration) of an individual ensemble member: as the member itself
                const auto perturbationNumber = resolve_PerturbationNumber_or_throw(mars, par, opt);
                typeOfEnsembleForecast        = (perturbationNumber == 0) ? tables::TypeOfEnsembleForecast::Unperturbed
                                                                          : tables::TypeOfEnsembleForecast::Perturbed;
            }
            else if (type == "icp") {
                typeOfEnsembleForecast = tables::TypeOfEnsembleForecast::InitialConditionsPerturbations;
            }
            else if (type == "ep") {
                typeOfEnsembleForecast = tables::TypeOfEnsembleForecast::Perturbed;
            }
            else {
                throw Mars2GribDeductionException(
                    "`type` value '" + type + "' is not mapped to any known `typeOfEnsembleForecast`", Here());
            }

            // Emit RESOLVE log entry
            MARS2GRIB_LOG_RESOLVE([&]() {
                std::string logMsg = "`typeOfEnsembleForecast` resolved from input dictionaries: value='";
                logMsg += tables::enum2name_TypeOfEnsembleForecast_or_throw(typeOfEnsembleForecast);
                logMsg += "'";
                return logMsg;
            }());

            // Success exit point
            return typeOfEnsembleForecast;
        }
    }
    catch (...) {

        // Rethrow nested exceptions
        std::throw_with_nested(
            Mars2GribDeductionException("Failed to resolve `typeOfEnsembleForecast` from input dictionaries", Here()));
    };

    // Remove compiler warning
    mars2gribUnreachable();
};


}  // namespace metkit::mars2grib::backend::deductions
