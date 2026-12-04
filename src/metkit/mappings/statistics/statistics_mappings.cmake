# SPDX-FileCopyrightText: 2026- European Centre for Medium-Range Weather Forecasts (ECMWF)
# SPDX-License-Identifier: Apache-2.0

# Included from mappings/mappings.cmake, which defines METKIT_SH_EXECUTABLE, _eccodes_definitions and
# metkit_check_definition_files; source paths below are relative to src/metkit.

# Param statistics mappings: the table of param variants is generated from the ecCodes GRIB2 paramId definitions.
# WMO and ECMWF local GRIB2 paramId definitions (e.g. total precipitation, 228, is ECMWF local).
set( _paramid_definitions
    ${_eccodes_definitions}/grib2/paramId.def
    ${_eccodes_definitions}/grib2/paramId.chemsplit.def
    ${_eccodes_definitions}/grib2/localConcepts/ecmf/paramId.def
    ${_eccodes_definitions}/grib2/localConcepts/ecmf/paramId.chemsplit.def
)
metkit_check_definition_files( ${_paramid_definitions} )

set( _statistics_generator ${CMAKE_CURRENT_LIST_DIR}/generate_statistics_mappings.sh )
set( _statistics_table     ${CMAKE_CURRENT_BINARY_DIR}/mappings/statistics/StatisticsMappingsTable.inc )
add_custom_command(
    OUTPUT  ${_statistics_table}
    COMMAND ${CMAKE_COMMAND} -E make_directory ${CMAKE_CURRENT_BINARY_DIR}/mappings/statistics
    COMMAND ${METKIT_SH_EXECUTABLE} ${_statistics_generator} ${_statistics_table} ${_paramid_definitions}
    DEPENDS ${_statistics_generator} ${_paramid_definitions}
    COMMENT "Generating param statistics mappings from ecCodes definitions"
    VERBATIM )

list( APPEND metkit_srcs
    mappings/statistics/StatisticsMappings.cc
    mappings/statistics/StatisticsMappings.h
    ${_statistics_table}
)
