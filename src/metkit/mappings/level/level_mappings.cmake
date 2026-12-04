# SPDX-FileCopyrightText: 2026- European Centre for Medium-Range Weather Forecasts (ECMWF)
# SPDX-License-Identifier: Apache-2.0

# Included from mappings/mappings.cmake, which defines METKIT_SH_EXECUTABLE, _eccodes_definitions and
# metkit_check_definition_files; source paths below are relative to src/metkit.

# Param level mappings: the table of the legal levtypes and typeOfLevels of params is generated from the ecCodes
# GRIB2 paramId, typeOfLevel and MARS levtype definitions. Files of one concept are in the order ecCodes loads
# them: ECMWF local before WMO.
set( _level_definitions
    ${_eccodes_definitions}/grib2/localConcepts/ecmf/typeOfLevelConcept.def
    ${_eccodes_definitions}/grib2/typeOfLevelConcept.def
    ${_eccodes_definitions}/grib2/localConcepts/ecmf/marsLevtypeConcept.def
    ${_eccodes_definitions}/grib2/marsLevtypeConcept.def
    ${_eccodes_definitions}/grib2/localConcepts/ecmf/marsLevtypeConcept.chemsplit.def
    ${_eccodes_definitions}/grib2/marsLevtypeConcept.chemsplit.def
    ${_eccodes_definitions}/grib2/localConcepts/ecmf/paramId.def
    ${_eccodes_definitions}/grib2/paramId.def
    ${_eccodes_definitions}/grib2/localConcepts/ecmf/paramId.chemsplit.def
    ${_eccodes_definitions}/grib2/paramId.chemsplit.def
)
metkit_check_definition_files( ${_level_definitions} )

set( _level_generator ${CMAKE_CURRENT_LIST_DIR}/generate_level_mappings.sh )
set( _level_table     ${CMAKE_CURRENT_BINARY_DIR}/mappings/level/LevelMappingsTable.inc )
add_custom_command(
    OUTPUT  ${_level_table}
    COMMAND ${CMAKE_COMMAND} -E make_directory ${CMAKE_CURRENT_BINARY_DIR}/mappings/level
    COMMAND ${METKIT_SH_EXECUTABLE} ${_level_generator} ${_level_table} ${_level_definitions}
    DEPENDS ${_level_generator} ${_level_definitions}
    COMMENT "Generating param level mappings from ecCodes definitions"
    VERBATIM )

list( APPEND metkit_srcs
    mappings/level/LevelMappings.cc
    mappings/level/LevelMappings.h
    ${_level_table}
)
