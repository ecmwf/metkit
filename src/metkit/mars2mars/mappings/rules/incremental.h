// SPDX-FileCopyrightText: 2026- European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0

/// @file incremental.h
/// @brief Conversion rules used by the mars2mars mapper.
#pragma once

#include <memory>
#include <optional>
#include <string>
#include "eckit/config/LocalConfiguration.h"
#include "metkit/mars2mars/utils/dictionary_traits/dictionary_access_traits.h"
#include "metkit/mars2mars/utils/mars2marsExceptions.h"

namespace metkit::mars2mars::rules::impl {


/// @brief Base param of the "difference" param of a model-error or increment field.
///
/// type=me, 4i and eme fields are archived under the difference params of GRIB1 table 200 (200001-200255, e.g.
/// 200130 `tdiff`), which only exist as local discipline-192 params in GRIB2. In MTG2 the type says that the field
/// is an error or an increment, and the param is the base param (130).
///
/// @return The base param, or nothing when the request is of another type or its param is not a difference param.
template <class InDict_t>
inline std::optional<long> differenceBaseParam(const InDict_t& in) {
    using metkit::mars2mars::utils::dict_traits::get_opt;
    using metkit::mars2mars::utils::dict_traits::get_or_throw;

    const auto type = get_opt<std::string>(in, "type");
    if (!type || (*type != "me" && *type != "4i" && *type != "eme")) {
        return std::nullopt;
    }

    // GRIB1 table 200 holds params 1-255
    const long param = get_or_throw<long>(in, "param");
    if (param < 200001 || param > 200255) {
        return std::nullopt;
    }

    return param - 200000;
}

/// @brief Replace the "difference" param of a model-error or increment field by its base param.
///
/// This is a param-to-param mapping (see `differenceBaseParam`), so it lives here and not in the tools; it is
/// applied before every other rule, so that the base param is then converted like any other (e.g. 200139 -> 139 ->
/// 260360 on levtype=sol). The validity check (`requestValidityForConversion`) judges the same base param.
///
/// @return The pre-MTG2 keys with the base param, or a null pointer when the rule does not apply.
template <class InDict_t>
inline std::unique_ptr<InDict_t> convertDifferenceParam(const InDict_t& in) {
    using metkit::mars2mars::utils::dict_traits::clone_or_throw;
    using metkit::mars2mars::utils::dict_traits::set_or_throw;
    using metkit::mars2mars::utils::exceptions::Mars2marsGenericException;

    try {
        const auto baseParam = differenceBaseParam(in);
        if (!baseParam) {
            return nullptr;
        }

        auto base = clone_or_throw(in);
        set_or_throw<long>(*base, "param", *baseParam);
        return base;
    }
    catch (...) {
        // Rethrow nested exceptions
        std::throw_with_nested(
            Mars2marsGenericException("Failed to convert input dictionary in convertDifferenceParam", Here()));
    }
}

/// @brief Convert incremental fields
///
/// These difference params become their base param whatever the type. For type=me, 4i and eme this rule never
/// applies: `convertDifferenceParam` has already replaced every difference param by its base param.
template <class InDict_t, class OutDict_t, class OptDict_t>
inline void convertIncremental(const InDict_t& in, OutDict_t& out, eckit::LocalConfiguration& misc,
                               const OptDict_t& opts) {

    using metkit::mars2mars::utils::dict_traits::get_or_throw;
    using metkit::mars2mars::utils::dict_traits::set_or_throw;
    using metkit::mars2mars::utils::exceptions::Mars2marsGenericException;

    try {
        (void)opts;
        const auto param = get_or_throw<long>(in, "param");
        switch (param) {
            case 200130:
                set_or_throw<long>(out, "param", 130);
                break;

            case 200133:
                set_or_throw<long>(out, "param", 133);
                break;

            case 200138:
                set_or_throw<long>(out, "param", 138);
                break;

            case 200152:
                set_or_throw<long>(out, "param", 152);
                break;

            case 200155:
                set_or_throw<long>(out, "param", 155);
                break;

            case 200203:
                set_or_throw<long>(out, "param", 203);
                break;

            default:
                break;
        }
    }
    catch (...) {
        // Rethrow nested exceptions
        std::throw_with_nested(
            Mars2marsGenericException("Failed to convert input dictionary in convertIncremental", Here()));
    }
}

}  // namespace metkit::mars2mars::rules::impl
