// SPDX-FileCopyrightText: 2026- European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0

/// @file incremental.h
/// @brief Conversion rules used by the mars2mars mapper.
#pragma once

#include <string>
#include "eckit/config/LocalConfiguration.h"
#include "metkit/mars2mars/utils/dictionary_traits/dictionary_access_traits.h"
#include "metkit/mars2mars/utils/mars2marsExceptions.h"

namespace metkit::mars2mars::rules::impl {


/// @brief Convert incremental fields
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

            case 200139:
                // Soil temperature level 1 (139), archived on levtype=ml with levelist=1: as convertSFC2SOL does
                // for 139, which runs before this rule and does not see the 200xxx param
                set_or_throw<long>(out, "param", 260360);
                set_or_throw<std::string>(out, "levtype", "sol");
                set_or_throw<long>(out, "levelist", 1);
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
