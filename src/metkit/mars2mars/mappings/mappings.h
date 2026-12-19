// SPDX-FileCopyrightText: 2026- European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0

/// @file all.h
/// @brief Conversion rules used by the mars2mars mapper.
#pragma once

#include "metkit/mars2mars/mappings/Mars2MarsReturnValue.h"
#include "metkit/mars2mars/mappings/rules/removeNumber.h"
#include "metkit/mars2mars/utils/dictionary_traits/dictionary_access_traits.h"
#include "metkit/mars2mars/utils/mars2marsExceptions.h"

// All the rules
#include "metkit/mars2mars/mappings/rules/chemical.h"
#include "metkit/mars2mars/mappings/rules/ecc-1806.h"
#include "metkit/mars2mars/mappings/rules/incremental.h"
#include "metkit/mars2mars/mappings/rules/local2wmo.h"
#include "metkit/mars2mars/mappings/rules/misc-params.h"
#include "metkit/mars2mars/mappings/rules/requestValidity.h"
#include "metkit/mars2mars/mappings/rules/sfc2sol.h"
#include "metkit/mars2mars/mappings/rules/shiftOfTails.h"
#include "metkit/mars2mars/mappings/rules/timespan.h"
#include "metkit/mars2mars/mappings/rules/waveStreams.h"
#include "metkit/mars2mars/mappings/rules/windspeed.h"

namespace metkit::mars2mars::rules {

/// @brief Apply the conversion rules, in sequence, to the pre-MTG2 keys of one field.
template <class InDict_t, class OutDict_t, class OptDict_t>
Mars2MarsResult<OutDict_t> convertRules(const InDict_t& in, const OptDict_t& opts) {

    using metkit::mars2mars::utils::dict_traits::clone_or_throw;

    std::unique_ptr<OutDict_t> out                  = clone_or_throw(in);
    std::unique_ptr<eckit::LocalConfiguration> misc = std::make_unique<eckit::LocalConfiguration>();

    impl::convertWaveStreams(in, *out, *misc, opts);
    impl::convertECC1806(in, *out, *misc, opts);
    impl::convertSFC2SOL(in, *out, *misc, opts);
    impl::convertLocal2WMO(in, *out, *misc, opts);
    impl::fixTimespan(in, *out, opts);
    impl::fixWindspeed(in, *out, *misc, opts);
    impl::convertChemical(in, *out, *misc, opts);
    impl::convertIncremental(in, *out, *misc, opts);
    impl::convertMiscParams(in, *out, *misc, opts);
    impl::convertShiftOfTails(in, *out, *misc, opts);
    impl::removeNumber(in, *out, *misc, opts);

    return Mars2MarsResult<OutDict_t>{std::move(*out), std::move(*misc)};
}

/// @brief Apply all registered conversion rules and return a result object.
template <class InDict_t, class OutDict_t, class OptDict_t>
Mars2MarsResult<OutDict_t> convertAll(const InDict_t& in, const OptDict_t& opts) {

    using metkit::mars2mars::utils::dict_traits::clone_or_throw;
    using metkit::mars2mars::utils::dict_traits::has;
    using metkit::mars2mars::utils::exceptions::Mars2marsGenericException;

    try {
        // Without a param there is no field to convert (e.g. tropical cyclone tracks, type=tf)
        if (!has(in, "param")) {
            return Mars2MarsResult<OutDict_t>{std::move(*clone_or_throw(in)), eckit::LocalConfiguration{}};
        }

        // A field without a counterpart in the converted archive cannot be converted. Callers are expected to
        // ask isRequestValidForConversion first; this is the safety net.
        if (const auto validity = impl::requestValidityForConversion(in); !validity.valid) {
            throw Mars2marsGenericException("The request is not valid for conversion: " + validity.reason, Here());
        }

        // Model-error and increment types: the base param replaces the difference param before any other rule,
        // so that every rule below sees the base param
        if (const auto base = impl::convertDifferenceParam(in)) {
            return convertRules<InDict_t, OutDict_t, OptDict_t>(*base, opts);
        }

        return convertRules<InDict_t, OutDict_t, OptDict_t>(in, opts);
    }
    catch (...) {
        // Rethrow nested exceptions
        std::throw_with_nested(Mars2marsGenericException("Failed to convertAll input dictionaries", Here()));
    }
}


}  // namespace metkit::mars2mars::rules
