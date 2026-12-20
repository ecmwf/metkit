// SPDX-FileCopyrightText: 2026- European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0

///
/// @file AIFSFromStartSingleLoopAtZero.h
/// @brief Matcher, builders, and checker for the AIFSFromStartSingleLoopAtZero shape.
///
/// This header is the authoritative implementation of the
/// `AIFSFromStartSingleLoopAtZero` shape case. It keeps recognition,
/// construction, and validation together so that the complete case can be
/// reviewed without following a dispatch chain.
///
/// The matcher states every identifying condition as a named Boolean and
/// returns their explicit conjunction. The stage-1 builder keeps the outer time
/// range deferred for this case. The final builder constructs the one canonical
/// from-start AIFS statistical window from visible local members. The checker
/// validates that the resolved shape remains consistent with both the input
/// semantics and the stage artifacts.
///
/// Every function catches all failures and rethrows a nested
/// `Mars2GribModelException` with the serialized input state.
///
/// @ingroup mars2grib_product_time_spec_shapes
///
#pragma once

#include "metkit/mars2grib/backend/deductions/common.h"
#include "metkit/mars2grib/backend/models/product-time-spec/ProductTimeSpecClassification.h"
#include "metkit/mars2grib/backend/models/product-time-spec/ProductTimeSpecInput.h"
#include "metkit/mars2grib/backend/models/product-time-spec/anchors/AnchorDataTypes.h"
#include "metkit/mars2grib/backend/models/product-time-spec/detail/ForecastLeadUtils.h"
#include "metkit/mars2grib/backend/models/product-time-spec/detail/TimeIncrement.h"
#include "metkit/mars2grib/backend/models/product-time-spec/domains/DomainDataTypes.h"
#include "metkit/mars2grib/backend/models/product-time-spec/shapes/ShapeDataTypes.h"
#include "metkit/mars2grib/utils/TemporalArithmetic.h"
#include "metkit/mars2grib/utils/generalUtils.h"
#include "metkit/mars2grib/utils/mars2gribExceptions.h"

namespace metkit::mars2grib::backend::models::product_time_spec::shape::detail {

/**
 * @brief Return true only when input matches the AIFSFromStartSingleLoopAtZero shape.
 *
 * - the parameter does not identify index statistics;
 * - the regime is AIFS;
 * - the product is forecast;
 * - the product does not satisfy both the seasonal class/stream discriminator
 *   and the seasonal lead discriminator;
 * - the product is not synoptic;
 * - the source increment is missing;
 * - `timespan` uses from-start semantics;
 * - no outer `stattype` blocks are present;
 * - step is zero;
 * - zero-length from-start windows are enabled;
 * - the innermost statistical processing is allowed at step zero.
 *
 * @param[in] input Fully normalized ProductTimeSpec input snapshot.
 * @return `true` only when all documented conditions are satisfied; otherwise `false`.
 * @throws Mars2GribModelException If evaluating the shape matcher fails unexpectedly.
 */
inline bool match_AIFSFromStartSingleLoopAtZero_Shape(const ProductTimeSpecInput& input) {
    using metkit::mars2grib::backend::deductions::SimulationRegime;
    using metkit::mars2grib::backend::deductions::SimulationType;
    using metkit::mars2grib::backend::deductions::TimespanKind;
    using metkit::mars2grib::backend::models::product_time_spec::detail::stepIsZero;
    using metkit::mars2grib::utils::exceptions::Mars2GribModelException;

    try {
        const bool isNotIndexStatistics = !input.isIndexStatistics;
        const bool isAifs               = input.regime == SimulationRegime::AIFS;
        const bool isForecast           = input.simulationType == SimulationType::Forecast;
        const bool hasSeasonalClassStream =
            (input.marsClass == "od" || input.marsClass == "rd" || input.marsClass == "c3") &&
            (input.marsStream == "sfmd" || input.marsStream == "shmd" || input.marsStream == "sfdd");
        const bool hasSeasonalLeadSemantics = !input.step.has_value() && input.marsFcmonth.has_value();
        const bool isNotSeasonal            = !(hasSeasonalClassStream && hasSeasonalLeadSemantics);
        const bool isNotSynoptic            = !input.isSynoptic;
        const bool sourceIncrementIsMissing = !input.timeIncrement.has_value();
        const bool usesFromStartTimespan    = input.timespan.kind == TimespanKind::FromStart;
        const bool hasNoStattypeBlocks      = input.stattype.empty();
        const bool hasZeroStep              = stepIsZero(input);
        const bool stepZeroIsAllowed        = input.allowZeroLengthFsWindow;
        const bool operationIsAllowed       = input.isAllowedInnerTypeOfStatisticalProcessingAtStepZero;

        return isNotIndexStatistics && isAifs && isForecast && isNotSeasonal && isNotSynoptic &&
               sourceIncrementIsMissing && usesFromStartTimespan && hasNoStattypeBlocks && hasZeroStep &&
               stepZeroIsAllowed && operationIsAllowed;
    }
    catch (...) {
        std::throw_with_nested(Mars2GribModelException("Failed to execute `match_AIFSFromStartSingleLoopAtZero_Shape`",
                                                       input.to_json(), Here()));
    }
}

/**
 * @brief Construct the stage-1 outer range for the AIFSFromStartSingleLoopAtZero shape.
 *
 * In this case:
 * - the final range depends on the resolved absolute domain span;
 * - the stage-1 outer time range therefore remains deferred.
 *
 * @param[in] input Fully normalized ProductTimeSpec input snapshot.
 * @param[in] classification Full resolved ProductTimeSpec classification bundle.
 * @return Constructed stage-1 outer time range for this unique case.
 * @throws Mars2GribModelException If construction detects an invalid or inconsistent state.
 */
inline ProductTimeSpecOuterTimeRange build_AIFSFromStartSingleLoopAtZero_ShapeOuterTimeRange(
    const metkit::mars2grib::backend::models::product_time_spec::ProductTimeSpecInput& input,
    const metkit::mars2grib::backend::models::product_time_spec::ProductTimeSpecClassification& classification) {
    using metkit::mars2grib::backend::models::product_time_spec::shape::ProductTimeSpecOuterTimeRange;
    using metkit::mars2grib::backend::models::product_time_spec::shape::ProductTimeSpecOuterTimeRangeAvailability;
    using metkit::mars2grib::utils::exceptions::Mars2GribModelException;

    try {
        (void)classification;

        const auto availability = ProductTimeSpecOuterTimeRangeAvailability::Deferred;

        return ProductTimeSpecOuterTimeRange{availability, std::nullopt};
    }
    catch (...) {
        std::throw_with_nested(Mars2GribModelException(
            "Failed to execute `build_AIFSFromStartSingleLoopAtZero_ShapeOuterTimeRange`", input.to_json(), Here()));
    }
}

/**
 * @brief Construct the canonical AIFS from-start zero-step window.
 *
 * In this case:
 * - the canonical time range is the resolved domain span;
 * - the statistical processing type is the innermost normalized processing;
 * - the canonical time increment kind is missing;
 * - the canonical time increment value is missing;
 * - exactly one canonical window is produced.
 *
 * @param[in] input Fully normalized ProductTimeSpec input snapshot.
 * @param[in] classification Full resolved ProductTimeSpec classification bundle.
 * @param[in] anchor Previously constructed ProductTimeSpec anchor.
 * @param[in] outerTimeRange Previously constructed stage-1 outer time range.
 * @param[in] domain Previously constructed ProductTimeSpec domain.
 * @return Constructed ProductTimeSpec shape for this unique case.
 * @throws Mars2GribModelException If construction detects an invalid or inconsistent state.
 */
inline ProductTimeSpecShape build_AIFSFromStartSingleLoopAtZero_ShapeWindows(
    const metkit::mars2grib::backend::models::product_time_spec::ProductTimeSpecInput& input,
    const metkit::mars2grib::backend::models::product_time_spec::ProductTimeSpecClassification& classification,
    const metkit::mars2grib::backend::models::product_time_spec::anchor::ProductTimeSpecAnchor& anchor,
    const ProductTimeSpecOuterTimeRange& outerTimeRange,
    const metkit::mars2grib::backend::models::product_time_spec::domain::ProductTimeSpecDomain& domain) {
    using metkit::mars2grib::backend::deductions::TimeDuration;
    using metkit::mars2grib::backend::models::product_time_spec::detail::missingIncrement;
    using metkit::mars2grib::backend::models::product_time_spec::detail::missingTypeOfTimeIncrement;
    using metkit::mars2grib::backend::models::product_time_spec::shape::ProductTimeSpecOuterTimeRangeAvailability;
    using metkit::mars2grib::utils::exceptions::Mars2GribModelException;
    using metkit::mars2grib::utils::time_arithmetic::durationBetween;

    try {
        (void)classification;
        (void)anchor;

        const bool outerTimeRangeIsDeferred =
            outerTimeRange.availability == ProductTimeSpecOuterTimeRangeAvailability::Deferred;

        if (!outerTimeRangeIsDeferred || outerTimeRange.timeRange.has_value()) {
            throw Mars2GribModelException("AIFSFromStartSingleLoopAtZero requires a deferred outer time range",
                                          input.to_json(), Here());
        }

        if (input.timeIncrement.has_value()) {
            throw Mars2GribModelException("AIFS statistics require timeIncrementInSeconds to be missing",
                                          input.to_json(), Here());
        }

        const TimeDuration timeRange = durationBetween(domain.domainStartDateTime, domain.domainEndDateTime);

        // This case carries the normalized innermost statistical processing
        // directly into the one canonical window.
        const auto typeOfStatisticalProcessing = input.innerMostTypeOfStatisticalProcessing;

        // Pure AIFS from-start products always encode missing increment-kind semantics.
        const auto typeOfTimeIncrement = missingTypeOfTimeIncrement();

        // The canonical range is the real domain span for the zero-step from-start case.
        const auto canonicalTimeRange = timeRange;

        // Pure AIFS from-start products always encode a missing increment value.
        const auto timeIncrement = missingIncrement();

        ProductTimeSpecWindow window{typeOfStatisticalProcessing, typeOfTimeIncrement, canonicalTimeRange,
                                     timeIncrement};

        return ProductTimeSpecShape{{window}};
    }
    catch (...) {
        std::throw_with_nested(Mars2GribModelException(
            "Failed to execute `build_AIFSFromStartSingleLoopAtZero_ShapeWindows`", input.to_json(), Here()));
    }
}

/**
 * @brief Validate one resolved AIFSFromStartSingleLoopAtZero shape against its source input and stage artifacts.
 *
 * This checker verifies:
 * - the resolved shape classification is `AIFSFromStartSingleLoopAtZero`;
 * - the originating input still satisfies the case semantics;
 * - the stage-1 outer time range remains deferred;
 * - the resolved shape contains exactly one canonical window;
 * - that window matches the locally recomputed zero-step from-start AIFS semantics.
 *
 * @param[in] input Fully normalized ProductTimeSpec input snapshot.
 * @param[in] classification Full resolved ProductTimeSpec classification bundle.
 * @param[in] anchor Previously constructed ProductTimeSpec anchor.
 * @param[in] outerTimeRange Previously constructed stage-1 outer time range.
 * @param[in] domain Previously constructed ProductTimeSpec domain.
 * @param[in] shape Resolved shape artifact produced by the builder.
 * @return `true` when the shape is valid for the AIFSFromStartSingleLoopAtZero case.
 * @throws Mars2GribModelException if the resolved shape is inconsistent with
 *         the input, classification, or case semantics.
 */
inline bool check_AIFSFromStartSingleLoopAtZero_Shape(
    const ProductTimeSpecInput& input,
    const metkit::mars2grib::backend::models::product_time_spec::ProductTimeSpecClassification& classification,
    const metkit::mars2grib::backend::models::product_time_spec::anchor::ProductTimeSpecAnchor& anchor,
    const ProductTimeSpecOuterTimeRange& outerTimeRange,
    const metkit::mars2grib::backend::models::product_time_spec::domain::ProductTimeSpecDomain& domain,
    const ProductTimeSpecShape& shape) {
    using metkit::mars2grib::backend::deductions::SimulationRegime;
    using metkit::mars2grib::backend::deductions::SimulationType;
    using metkit::mars2grib::backend::deductions::TimeDuration;
    using metkit::mars2grib::backend::deductions::TimespanKind;
    using metkit::mars2grib::backend::models::product_time_spec::detail::missingIncrement;
    using metkit::mars2grib::backend::models::product_time_spec::detail::missingTypeOfTimeIncrement;
    using metkit::mars2grib::backend::models::product_time_spec::detail::stepIsZero;
    using metkit::mars2grib::backend::models::product_time_spec::shape::ProductTimeSpecOuterTimeRangeAvailability;
    using metkit::mars2grib::backend::models::product_time_spec::shape::ProductTimeSpecShapeKind;
    using metkit::mars2grib::backend::models::product_time_spec::shape::ProductTimeSpecWindow;
    using metkit::mars2grib::utils::exceptions::Mars2GribModelException;
    using metkit::mars2grib::utils::time_arithmetic::compareTimeDuration;
    using metkit::mars2grib::utils::time_arithmetic::durationBetween;

    try {
        (void)anchor;

        if (classification.shapeType != ProductTimeSpecShapeKind::AIFSFromStartSingleLoopAtZero) {
            throw Mars2GribModelException("Shape classification mismatch: expected AIFSFromStartSingleLoopAtZero",
                                          input.to_json(), Here());
        }

        const bool isNotIndexStatistics = !input.isIndexStatistics;
        const bool isAifs               = input.regime == SimulationRegime::AIFS;
        const bool isForecast           = input.simulationType == SimulationType::Forecast;
        const bool hasSeasonalClassStream =
            (input.marsClass == "od" || input.marsClass == "rd" || input.marsClass == "c3") &&
            (input.marsStream == "sfmd" || input.marsStream == "shmd");
        const bool hasSeasonalLeadSemantics = !input.step.has_value() && input.marsFcmonth.has_value();
        const bool isNotSeasonal            = !(hasSeasonalClassStream && hasSeasonalLeadSemantics);
        const bool isNotSynoptic            = !input.isSynoptic;
        const bool sourceIncrementIsMissing = !input.timeIncrement.has_value();
        const bool usesFromStartTimespan    = input.timespan.kind == TimespanKind::FromStart;
        const bool hasNoStattypeBlocks      = input.stattype.empty();
        const bool hasZeroStep              = stepIsZero(input);
        const bool stepZeroIsAllowed        = input.allowZeroLengthFsWindow;
        const bool operationIsAllowed       = input.isAllowedInnerTypeOfStatisticalProcessingAtStepZero;

        if (!isNotIndexStatistics || !isAifs || !isForecast || !isNotSeasonal || !isNotSynoptic ||
            !sourceIncrementIsMissing || !usesFromStartTimespan || !hasNoStattypeBlocks || !hasZeroStep ||
            !stepZeroIsAllowed || !operationIsAllowed) {
            throw Mars2GribModelException("AIFSFromStartSingleLoopAtZero input semantics are not satisfied",
                                          input.to_json(), Here());
        }

        if (domain.isSynoptic) {
            throw Mars2GribModelException(
                "AIFSFromStartSingleLoopAtZero shape must not be paired with a synoptic domain", input.to_json(),
                Here());
        }

        const bool outerTimeRangeIsDeferred =
            outerTimeRange.availability == ProductTimeSpecOuterTimeRangeAvailability::Deferred;

        if (!outerTimeRangeIsDeferred || outerTimeRange.timeRange.has_value()) {
            throw Mars2GribModelException("AIFSFromStartSingleLoopAtZero requires a deferred outer time range",
                                          input.to_json(), Here());
        }

        const TimeDuration expectedTimeRange = durationBetween(domain.domainStartDateTime, domain.domainEndDateTime);

        if (shape.values.size() != 1) {
            throw Mars2GribModelException("AIFSFromStartSingleLoopAtZero shape must contain exactly one window",
                                          input.to_json(), Here());
        }

        const ProductTimeSpecWindow& window = shape.values.front();

        if (window.typeOfStatisticalProcessing != input.innerMostTypeOfStatisticalProcessing) {
            throw Mars2GribModelException(
                "AIFSFromStartSingleLoopAtZero window statistical processing does not match the innermost input "
                "processing",
                input.to_json(), Here());
        }

        if (window.typeOfTimeIncrement != missingTypeOfTimeIncrement()) {
            throw Mars2GribModelException("AIFSFromStartSingleLoopAtZero window typeOfTimeIncrement is inconsistent",
                                          input.to_json(), Here());
        }

        if (!compareTimeDuration(window.timeRange, expectedTimeRange)) {
            throw Mars2GribModelException("AIFSFromStartSingleLoopAtZero window timeRange is inconsistent",
                                          input.to_json(), Here());
        }

        if (!compareTimeDuration(window.timeIncrement, missingIncrement())) {
            throw Mars2GribModelException("AIFSFromStartSingleLoopAtZero window timeIncrement must be missing",
                                          input.to_json(), Here());
        }

        return true;
    }
    catch (...) {
        std::throw_with_nested(Mars2GribModelException("Failed to execute `check_AIFSFromStartSingleLoopAtZero_Shape`",
                                                       input.to_json(), Here()));
    }
}

}  // namespace metkit::mars2grib::backend::models::product_time_spec::shape::detail
