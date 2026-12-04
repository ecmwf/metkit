# SPDX-FileCopyrightText: 2026- European Centre for Medium-Range Weather Forecasts (ECMWF)
# SPDX-License-Identifier: Apache-2.0

# Included from src/metkit/CMakeLists.txt (not added with add_subdirectory) so that the generated tables are sources
# of the metkit target in the same directory scope; source paths are relative to src/metkit.

# The mappings tables are generated from the ecCodes GRIB2 definitions by POSIX shell scripts (sh, awk, sort, cut).
# Defaults to the definitions of the ecCodes found; set METKIT_ECCODES_DEFINITION_PATH to use others.
find_program( METKIT_SH_EXECUTABLE NAMES sh )
if( NOT METKIT_SH_EXECUTABLE )
    message( FATAL_ERROR "metkit: cannot find 'sh', needed to generate the param mappings" )
endif()

set( METKIT_ECCODES_DEFINITION_PATH "" CACHE PATH
     "ecCodes definitions directory for the param mappings (default: the one of the ecCodes found)" )
if( METKIT_ECCODES_DEFINITION_PATH )
    set( _eccodes_definitions ${METKIT_ECCODES_DEFINITION_PATH} )
else()
    set( _eccodes_definitions ${ECCODES_DEFINITION_PATH} )
endif()
ecbuild_info( "metkit: param mappings generated from ${_eccodes_definitions}" )

# Fails if one of the given definition files is missing.
function( metkit_check_definition_files )
    foreach( _file ${ARGN} )
        if( NOT EXISTS ${_file} )
            message( FATAL_ERROR "metkit: cannot find ecCodes definition file '${_file}', needed to generate the "
                                 "param mappings. Set METKIT_ECCODES_DEFINITION_PATH to an ecCodes definitions "
                                 "directory." )
        endif()
    endforeach()
endfunction()

list( APPEND metkit_srcs mappings/Param.h )

include( ${CMAKE_CURRENT_LIST_DIR}/statistics/statistics_mappings.cmake )
include( ${CMAKE_CURRENT_LIST_DIR}/level/level_mappings.cmake )
