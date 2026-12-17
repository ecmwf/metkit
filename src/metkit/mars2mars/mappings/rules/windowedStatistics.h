// SPDX-FileCopyrightText: 2026- European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0

/// @file windowedStatistics.h
/// @brief The legacy params that are statistics over a time window, and what they become.
#pragma once

#include <optional>
#include <string_view>

namespace metkit::mars2mars::rules::impl {

/// @brief Target of a legacy statistic over a time window.
///
/// `timespan` is the fixed window of the legacy param (e.g. `6h` for mx2t6). It is empty for the "since previous
/// post-processing" params (10fg, mx2t, mn2t, mxtpr, mntpr), whose window is the output interval of the model.
struct WindowedStatistic {
    long param;
    std::string_view timespan;

    bool sinceLastPostProcessing() const { return timespan.empty(); }
};

/// @brief Look up a legacy param in the table of statistics over a time window.
///
/// This is the single source for both the conversion (`fixTimespan`) and the validity check
/// (`requestValidityForConversion`): a window cannot end at step 0, so none of these params exists at step 0.
inline std::optional<WindowedStatistic> windowedStatistic(long param) {
    switch (param) {
        // Mean 2t and mean 2d over the last 24 h (mean2t24, mn2d24; ECC-1806)
        case 55:
            return WindowedStatistic{228004, "24h"};
        case 56:
            return WindowedStatistic{235168, "24h"};

        // Max 2t
        case 121:
            return WindowedStatistic{237167, "6h"};
        case 228026:
            return WindowedStatistic{237167, "3h"};
        case 201:
            return WindowedStatistic{237167, ""};

        // Max 6h CAPE
        case 228035:
            return WindowedStatistic{237117, "6h"};

        // Max 6h CAPES
        case 228036:
            return WindowedStatistic{237321, "6h"};

        // Max precipitation
        case 228222:
            return WindowedStatistic{237055, "3h"};
        case 228224:
            return WindowedStatistic{237055, "6h"};
        case 228226:
            return WindowedStatistic{237055, ""};

        // Max wind gust
        case 123:
            return WindowedStatistic{237318, "6h"};
        case 228028:
            return WindowedStatistic{237318, "3h"};
        case 49:
            return WindowedStatistic{237318, ""};

        // Mean flash density ?
        case 228051:
            return WindowedStatistic{235326, "1h"};
        case 228057:
            return WindowedStatistic{235326, "3h"};
        case 228058:
            return WindowedStatistic{235326, "6h"};

        // Min 2t
        case 122:
            return WindowedStatistic{238167, "6h"};
        case 228027:
            return WindowedStatistic{238167, "3h"};
        case 202:
            return WindowedStatistic{238167, ""};

        // Min precipitation
        case 228223:
            return WindowedStatistic{238055, "3h"};
        case 228225:
            return WindowedStatistic{238055, "6h"};
        case 228227:
            return WindowedStatistic{238055, ""};

        // Most frequent precipitation type
        case 260320:
            return WindowedStatistic{260683, "1h"};
        case 260321:
            return WindowedStatistic{260683, "3h"};
        case 260339:
            return WindowedStatistic{260683, "6h"};

        // Most severe precipitation type
        case 260318:
            return WindowedStatistic{260682, "1h"};
        case 260319:
            return WindowedStatistic{260682, "3h"};
        case 260338:
            return WindowedStatistic{260682, "6h"};

        default:
            return std::nullopt;
    }
}

}  // namespace metkit::mars2mars::rules::impl
