# SPDX-FileCopyrightText: 2026- European Centre for Medium-Range Weather Forecasts (ECMWF)
# SPDX-License-Identifier: Apache-2.0

# Included from src/metkit/CMakeLists.txt (not added with add_subdirectory) so that the generated table is a source
# of the metkit target in the same directory scope; source paths below are relative to src/metkit.

# Param statistics mappings: the table of param variants is generated from the ecCodes GRIB2 paramId definitions
# by a POSIX shell script (sh, awk, sort, cut). Defaults to the definitions of the ecCodes found; set
# METKIT_ECCODES_DEFINITION_PATH to use others.
find_program( METKIT_SH_EXECUTABLE NAMES sh )
if( NOT METKIT_SH_EXECUTABLE )
    message( FATAL_ERROR "metkit: cannot find 'sh', needed to generate the param statistics mappings" )
endif()

set( METKIT_ECCODES_DEFINITION_PATH "" CACHE PATH
     "ecCodes definitions directory for the param statistics mappings (default: the one of the ecCodes found)" )
if( METKIT_ECCODES_DEFINITION_PATH )
    set( _eccodes_definitions ${METKIT_ECCODES_DEFINITION_PATH} )
else()
    set( _eccodes_definitions ${ECCODES_DEFINITION_PATH} )
endif()

# WMO and ECMWF local GRIB2 paramId definitions (e.g. total precipitation, 228, is ECMWF local).
set( _paramid_definitions
    ${_eccodes_definitions}/grib2/paramId.def
    ${_eccodes_definitions}/grib2/paramId.chemsplit.def
    ${_eccodes_definitions}/grib2/localConcepts/ecmf/paramId.def
    ${_eccodes_definitions}/grib2/localConcepts/ecmf/paramId.chemsplit.def
)
foreach( _file ${_paramid_definitions} )
    if( NOT EXISTS ${_file} )
        message( FATAL_ERROR "metkit: cannot find ecCodes definition file '${_file}', needed to generate the "
                             "param statistics mappings. Set METKIT_ECCODES_DEFINITION_PATH to an ecCodes "
                             "definitions directory." )
    endif()
endforeach()
ecbuild_info( "metkit: param statistics mappings generated from ${_eccodes_definitions}" )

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
