// SPDX-FileCopyrightText: 2025- European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0

///
/// @file typeOfProcessedData.h
/// @brief Deduction of the GRIB `typeOfProcessedData` identifier.
///
/// This header defines the deduction responsible for resolving the
/// GRIB `typeOfProcessedData` key (GRIB2 Code Table 4.10).
///
/// The value may be explicitly provided via parametrization or,
/// if absent, deterministically deduced from MARS metadata.
///
/// Deductions:
/// - extract values from input dictionaries
/// - apply deterministic resolution logic
/// - emit structured diagnostic logging
///
/// Deductions do NOT:
/// - infer missing values beyond documented rules
/// - guess semantics not defined by policy
/// - apply implicit defaults without explicit mapping
///
/// Error handling follows a strict fail-fast strategy with nested
/// exception propagation to preserve full diagnostic context.
///
/// Logging policy:
/// - OVERRIDE: explicit value provided via parameter dictionary
/// - RESOLVE: value deduced from MARS metadata
///
/// @section References
/// Concept:
/// - @ref dataTypeEncoding.h
///
/// Related deductions:
/// - @ref productionStatusOfProcessedData.h
///
/// @ingroup mars2grib_backend_deductions
///
#pragma once

// System includes
#include <string>

// Tables includes
#include "metkit/mars2grib/backend/tables/typeOfProcessedData.h"
#include "metkit/mars2grib/utils/dictionary_traits/dictionary_access_traits.h"
#include "metkit/mars2grib/utils/generalUtils.h"

// Core deduction includes
#include "metkit/config/LibMetkit.h"
#include "metkit/mars2grib/utils/logUtils.h"
#include "metkit/mars2grib/utils/mars2gribExceptions.h"

namespace metkit::mars2grib::backend::deductions {

///
/// @brief Resolve the GRIB `typeOfProcessedData` key.
///
/// This deduction determines the value of the GRIB
/// `typeOfProcessedData` key using the following precedence:
///
/// 1. **User override (parameter dictionary)**
/// If the key `typeOfProcessedData` is present in the parameter
/// dictionary, its value is taken as authoritative. The value may
/// be provided either as:
/// - a numeric GRIB code (`long`)
/// - a symbolic GRIB name (`string`)
///
/// 2. **Automatic deduction (MARS dictionary)**
/// If no override is provided, the value is deduced from
/// `mars::type` using a fixed, explicitly defined mapping.
///
/// Unsupported or unmapped MARS types result in the value
/// `TypeOfProcessedData::Missing`.
///
/// @tparam MarsDict_t Type of the MARS dictionary
/// @tparam ParDict_t  Type of the parameter dictionary
/// @tparam OptDict_t  Type of the options dictionary (unused)
///
/// @param[in] mars MARS dictionary providing `class`, `type`, and `stream`
/// @param[in] par  Parameter dictionary providing optional override
/// @param[in] opt  Options dictionary (unused)
///
/// @return The resolved `TypeOfProcessedData` enumeration value
///
/// @throws metkit::mars2grib::utils::exceptions::Mars2GribDeductionException
/// If:
/// - override value is present but invalid
/// - dictionary access fails
/// - any unexpected error occurs during deduction
///
template <class MarsDict_t, class ParDict_t, class OptDict_t>
tables::TypeOfProcessedData resolve_TypeOfProcessedData_or_throw(const MarsDict_t& mars, const ParDict_t& par,
                                                                 const OptDict_t& opt) {

    using metkit::mars2grib::utils::dict_traits::get_or_throw;
    using metkit::mars2grib::utils::dict_traits::has;
    using metkit::mars2grib::utils::exceptions::Mars2GribDeductionException;

    try {

        // Retrieve mandatory class from MARS dictionary
        std::string marsClass = get_or_throw<std::string>(mars, "class");

        // Retrieve mandatory type from MARS dictionary
        std::string marsType = get_or_throw<std::string>(mars, "type");

        // Retrieve mandatory stream from MARS dictionary
        std::string marsStream = get_or_throw<std::string>(mars, "stream");

        // Return value
        tables::TypeOfProcessedData result = tables::TypeOfProcessedData::Missing;

        if (has(par, "typeOfProcessedData")) {

            // Retrieve mandatory override from parameter dictionary
            if (has<long>(par, "typeOfProcessedData")) {
                long typeOfProcessedDataVal = get_or_throw<long>(par, "typeOfProcessedData");

                // Convert long to enum (validate)
                result = tables::long2enum_TypeOfProcessedData_or_throw(typeOfProcessedDataVal);
            }
            else if (has<std::string>(par, "typeOfProcessedData")) {
                std::string typeOfProcessedDataVal = get_or_throw<std::string>(par, "typeOfProcessedData");

                // Convert string to enum (validate)
                result = tables::name2enum_TypeOfProcessedData_or_throw(typeOfProcessedDataVal);
            }
            else {
                throw Mars2GribDeductionException(
                    "Key `typeOfProcessedData` is not of expected type `long` or `string`", Here());
            }

            // Emit OVERRIDE log entry
            MARS2GRIB_LOG_OVERRIDE([&]() {
                std::string logMsg = "`typeOfProcessedData` overridden from parameter dictionary: value='";
                logMsg += enum2name_TypeOfProcessedData_or_throw(result);
                logMsg += "'";
                return logMsg;
            }());
        }
        else {
            const bool isSeasonalEnsemble = (marsClass == "od" || marsClass == "rd" || marsClass == "c3") &&
                                            (marsStream == "sfdd" || marsStream == "sfmd" || marsStream == "shdd" ||
                                             marsStream == "shmd" || marsStream == "sfdp" || marsStream == "shdp");
            if (isSeasonalEnsemble) {
                result = tables::TypeOfProcessedData::PerturbedForecastProducts;
            }
            // Deduce typeOfProcessedData from mars class and type
            else if (marsClass == "ai") {  // Mars class only for AI output
                result = tables::TypeOfProcessedData::MlBasedForecast;
            }
            else {  // Mars type for everything else
                if (marsType == "an" || marsType == "me" || marsType == "eme" || marsType == "4i" || marsType == "4v") {
                    result = tables::TypeOfProcessedData::AnalysisProducts;
                }
                else if (marsType == "ssd") {
                    // Simulated satellite images: of the control forecast in stream=oper of class=od and class=rd
                    // (DPRODGOV-151), of a deterministic forecast otherwise (e.g. stream=lwda)
                    result = ((marsClass == "od" || marsClass == "rd") && marsStream == "oper")
                                 ? tables::TypeOfProcessedData::ControlForecastProducts
                                 : tables::TypeOfProcessedData::ForecastProducts;
                }
                else if (marsType == "pf") {
                    result = tables::TypeOfProcessedData::PerturbedForecastProducts;
                }
                else if (marsType == "gbf" || marsType == "gwt") {
                    // ecPoint follows the forecast it is based on: the control forecast in stream=oper of class=od
                    // and class=rd, a deterministic forecast in stream=oper of any other class, a perturbed member
                    // otherwise (e.g. enfo)
                    if (marsStream == "oper") {
                        result = (marsClass == "od" || marsClass == "rd")
                                     ? tables::TypeOfProcessedData::ControlForecastProducts
                                     : tables::TypeOfProcessedData::ForecastProducts;
                    }
                    else {
                        result = tables::TypeOfProcessedData::PerturbedForecastProducts;
                    }
                }
                else if (marsType == "efi" || marsType == "sot" || marsType == "cm" || marsType == "cr") {
                    // Index products computed from the control and the perturbed members, as well as cluster products
                    result = tables::TypeOfProcessedData::ControlAndPerturbedForecastProducts;
                }
                else if (marsType == "em" || marsType == "es") {
                    // Ensemble mean and standard deviation: derived from the control and the perturbed members
                    result = tables::TypeOfProcessedData::ControlAndPerturbedForecastProducts;
                }
                else if (marsType == "ep") {
                    result = tables::TypeOfProcessedData::EventProbability;
                }
                else if (marsType == "efic") {
                    // EFI of the control forecast
                    result = tables::TypeOfProcessedData::ControlForecastProducts;
                }
                else if (marsType == "icp") {
                    result = tables::TypeOfProcessedData::PerturbedForecastProducts;
                }
                else if (marsType == "fc" && has(mars, "number") && get_or_throw<long>(mars, "number") != 0) {
                    // Forecast of a perturbed ensemble member (e.g. stream=elda): member 0 is the control
                    result = tables::TypeOfProcessedData::PerturbedForecastProducts;
                }
                else if (marsType == "fc" || marsType == "cf") {
                    result = tables::TypeOfProcessedData::ControlForecastProducts;
                }
                else if (marsType == "gsd") {
                    result = tables::TypeOfProcessedData::ProcessedSatelliteObservations;
                }
                else {
                    result = tables::TypeOfProcessedData::Missing;
                }
            }

            // Emit OVERRIDE log entry
            MARS2GRIB_LOG_RESOLVE([&]() {
                std::string logMsg = "`typeOfProcessedData` resolved from input dictionaries: value='";
                logMsg += enum2name_TypeOfProcessedData_or_throw(result);
                logMsg += "'";
                return logMsg;
            }());
        }

        // Success exit point
        return result;
    }
    catch (...) {

        // Rethrow nested exceptions
        std::throw_with_nested(
            Mars2GribDeductionException("Failed to resolve `typeOfProcessedData` from input dictionaries", Here()));
    }
};


}  // namespace metkit::mars2grib::backend::deductions
