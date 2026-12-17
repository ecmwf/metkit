// SPDX-FileCopyrightText: 2026- European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0

/// @file requestValidity.h
/// @brief Check on the pre-MTG2 keys that a field has a counterpart after the conversion.
#pragma once

#include <algorithm>
#include <cctype>
#include <optional>
#include <string>
#include <string_view>

#include "metkit/mars2mars/api/RequestValidity.h"
#include "metkit/mars2mars/mappings/rules/common.h"
#include "metkit/mars2mars/mappings/rules/incremental.h"
#include "metkit/mars2mars/mappings/rules/windowedStatistics.h"
#include "metkit/mars2mars/utils/dictionary_traits/dictionary_access_traits.h"
#include "metkit/mars2mars/utils/mars2marsExceptions.h"

namespace metkit::mars2mars::rules::impl {

/// @brief End step of a pre-MTG2 `step`: the step itself, or the end of a range `<start>-<end>`.
template <class InDict_t>
inline std::optional<long> endStepOf(const InDict_t& in) {
    using metkit::mars2mars::utils::dict_traits::get_opt;
    using metkit::mars2mars::utils::dict_traits::get_or_throw;
    using metkit::mars2mars::utils::dict_traits::has;

    if (!has(in, "step")) {
        return std::nullopt;
    }

    // Read as a string first: string-based dictionaries (MarsRequest) cannot read a range as long
    const auto stepString = get_opt<std::string>(in, "step");
    if (!stepString) {
        return get_or_throw<long>(in, "step");
    }

    if (const auto range = detail::parseStepRange(*stepString)) {
        return range->second;
    }
    return std::stol(*stepString);
}

/// @brief True for a fixed window of whole hours, `<n>h`.
inline bool isFixedWindow(std::string_view timespan) {
    if (timespan.size() < 2 || timespan.back() != 'h') {
        return false;
    }
    const std::string_view hours{timespan.data(), timespan.size() - 1};
    return std::all_of(hours.begin(), hours.end(), [](unsigned char c) { return std::isdigit(c) != 0; });
}

/// @brief Check that a pre-MTG2 request describing one field can be converted.
///
/// A statistic over a time window does not exist at step 0, because no window ends there. That covers the legacy
/// params of `windowedStatistic` (fixed windows and "since previous post-processing"), also behind the difference
/// param of a model-error or increment type (`differenceBaseParam`), and an explicit fixed `timespan`.
/// Accumulations since the start (`fs`) and instantaneous fields keep step 0.
template <class InDict_t>
inline RequestValidity requestValidityForConversion(const InDict_t& in) {
    using metkit::mars2mars::utils::dict_traits::get_opt;
    using metkit::mars2mars::utils::dict_traits::get_or_throw;
    using metkit::mars2mars::utils::dict_traits::has;
    using metkit::mars2mars::utils::exceptions::Mars2marsGenericException;

    try {
        // Without a param there is no field (e.g. tropical cyclone tracks, type=tf)
        if (!has(in, "param")) {
            return {};
        }

        const auto endStep = endStepOf(in);
        if (!endStep || *endStep != 0) {
            return {};
        }

        // The param as the conversion rules see it: the base param of a model-error or increment field
        const long marsParam = get_or_throw<long>(in, "param");
        const long param     = differenceBaseParam(in).value_or(marsParam);

        if (const auto statistic = windowedStatistic(param)) {
            const std::string window = statistic->sinceLastPostProcessing()
                                           ? std::string{"since the previous post-processing step"}
                                           : "over a " + std::string{statistic->timespan} + " window";
            return {false, "param=" + std::to_string(marsParam) + " is a statistic " + window +
                               ", and no window ends at step 0"};
        }

        if (const auto timespan = get_opt<std::string>(in, "timespan"); timespan && isFixedWindow(*timespan)) {
            return {false, "timespan=" + *timespan + " is a time window, and no window ends at step 0"};
        }

        return {};
    }
    catch (...) {
        std::throw_with_nested(
            Mars2marsGenericException("Failed to check that the request is valid for conversion", Here()));
    }
}

}  // namespace metkit::mars2mars::rules::impl
