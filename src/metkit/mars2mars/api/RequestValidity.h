// SPDX-FileCopyrightText: 2026- European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0

/// @file RequestValidity.h
/// @brief Whether a pre-MTG2 MARS request (one field) has a counterpart after the MTG2 conversion.
#pragma once

#include <string>

#include "eckit/config/LocalConfiguration.h"
#include "metkit/mars/MarsRequest.h"

namespace metkit::mars2mars {

/// @brief Outcome of `isRequestValidForConversion`.
struct RequestValidity {
    /// False when the field has no counterpart in the converted (MTG2) archive.
    bool valid = true;
    /// Why the request is not valid; empty when it is.
    std::string reason{};

    explicit operator bool() const { return valid; }
};

/// @brief Check that a pre-MTG2 MARS request describing one field can be converted.
///
/// The request is a perfectly good pre-MTG2 request; "not valid for conversion" means that the field it
/// describes cannot exist after the conversion. Today that is a statistic over a time window at step 0
/// (e.g. mx2t6 or 10fg at step 0): no window ends at step 0.
///
/// The check only reads the pre-MTG2 keys (`type`, `param`, `step`, `timespan`) and needs no options. Every tool that
/// converts requests or data is expected to call it before `Mars2Mars::convert`, which throws for a request that
/// is not valid for conversion.
///
/// @param mars Pre-MTG2 MARS keys of one field (a single `param` and a single `step` or step range).
/// @return `valid == true`, or `valid == false` with the reason.
/// @throws eckit::UserError if `param` or `step` cannot be read, as `Mars2Mars::convert` does.
RequestValidity isRequestValidForConversion(const eckit::LocalConfiguration& mars);
RequestValidity isRequestValidForConversion(const metkit::mars::MarsRequest& mars);

}  // namespace metkit::mars2mars
