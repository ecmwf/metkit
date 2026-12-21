// SPDX-FileCopyrightText: 2026- European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0

/// @file common.h
/// @brief Shared utilities to make conversion rules easier to implement.
/// @todo: utils/paramMatcher.h needs to be merged into this file.
#pragma once

#include <algorithm>
#include <cctype>
#include <optional>
#include <string>
#include <string_view>
#include <utility>

#include "metkit/mars2mars/mappings/Mars2MarsReturnValue.h"
#include "metkit/mars2mars/utils/dictionary_traits/dictionary_access_traits.h"
#include "metkit/mars2mars/utils/mars2marsExceptions.h"
#include "metkit/mars2mars/utils/paramMatcher.h"

namespace metkit::mars2mars::rules::impl::detail {

/// @brief Assign `param`, `levtype`, and `levelist` together.
template <class OutDict_t>
inline void setParamLevel(OutDict_t& out, long param, const std::string& levtype, long levelist) {

    using metkit::mars2mars::utils::dict_traits::set_or_throw;
    using metkit::mars2mars::utils::exceptions::Mars2marsGenericException;

    try {
        set_or_throw<long>(out, "param", param);
        set_or_throw<std::string>(out, "levtype", levtype);
        set_or_throw<long>(out, "levelist", levelist);
    }
    catch (...) {
        // Rethrow nested exceptions
        std::throw_with_nested(Mars2marsGenericException("Failed to setParamLevel to input dictionaries", Here()));
    }
}

/// @brief Start and end of a pre-MTG2 step range, strictly `<digits>-<digits>`; nothing for any other step.
inline std::optional<std::pair<long, long>> parseStepRange(std::string_view step) {
    const auto isAllDigits = [](std::string_view v) {
        return !v.empty() && std::all_of(v.begin(), v.end(), [](unsigned char c) { return std::isdigit(c) != 0; });
    };

    const auto dash = step.find('-');
    if (dash == std::string_view::npos) {
        return std::nullopt;
    }

    const std::string_view start = step.substr(0, dash);
    const std::string_view end   = step.substr(dash + 1);
    if (!isAllDigits(start) || !isAllDigits(end)) {
        return std::nullopt;
    }

    return std::pair{std::stol(std::string{start}), std::stol(std::string{end})};
}

}  // namespace metkit::mars2mars::rules::impl::detail
