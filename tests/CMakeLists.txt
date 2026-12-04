# SPDX-FileCopyrightText: 1996- European Centre for Medium-Range Weather Forecasts (ECMWF)
# SPDX-License-Identifier: Apache-2.0

list(APPEND metkit_env "METKIT_HOME=${CMAKE_BINARY_DIR}")

if( DEFINED ECCODES_DEFINITION_PATH )
  list(APPEND metkit_env "ECCODES_DEFINITION_PATH=${ECCODES_DEFINITION_PATH}")
elseif( IS_DIRECTORY "${CMAKE_BINARY_DIR}/share/eccodes/definitions" )
  list(APPEND metkit_env "ECCODES_DEFINITION_PATH=${CMAKE_BINARY_DIR}/share/eccodes/definitions")
endif()

if( DEFINED ECCODES_SAMPLES_PATH )
      list(APPEND metkit_env "ECCODES_SAMPLES_PATH=${ECCODES_SAMPLES_PATH}")
endif()


ecbuild_get_test_multidata( TARGET grib_get_data
                            DIRNAME grib-api/test-data/data
                            NAMES latlon.grib
                                  synthetic_2msgs.grib )

ecbuild_get_test_multidata( TARGET metkit_get_odb_data
                            NAMES multiodb.odb
                                  multiodb2.odb
                            NOCHECK )

configure_file(pl.grib pl.grib COPYONLY)
configure_file(sol.grib sol.grib COPYONLY)

add_custom_target(soft_link_expand_test_data ALL
                  COMMAND ${CMAKE_COMMAND} -E create_symlink "${CMAKE_CURRENT_SOURCE_DIR}/expand" "${CMAKE_CURRENT_BINARY_DIR}/expand")

ecbuild_add_test( TARGET        metkit_test_multihandle
                  CONDITION     HAVE_GRIB
                  INCLUDES      "${ECCODES_INCLUDE_DIRS}"
                  SOURCES       test_multihandle.cc
                  LIBS          metkit
                  NO_AS_NEEDED
                  TEST_DEPENDS  grib_get_data
                  ENVIRONMENT   "${metkit_env}"
)

ecbuild_add_test( TARGET      "metkit_test_codes_decoder"
                  CONDITION   HAVE_GRIB OR HAVE_BUFR
                  SOURCES     "test_codes_decoder.cc"
                  INCLUDES    "${ECKIT_INCLUDE_DIRS}" "${ECCODES_INCLUDE_DIR}"
                  LIBS        metkit
                  NO_AS_NEEDED
                  ENVIRONMENT "${metkit_env}"
)

ecbuild_add_test( TARGET        metkit_test_odbsplitter
                  CONDITION     HAVE_ODB
                  SOURCES       test_odbsplitter.cc
                  INCLUDES      "${ECKIT_INCLUDE_DIRS}"
                  TEST_DEPENDS  metkit_get_odb_data
                  NO_AS_NEEDED
                  LIBS          metkit )

ecbuild_add_test( TARGET       metkit_test_codes_api
                  CONDITION    HAVE_GRIB OR HAVE_BUFR
                  SOURCES      test_codes_api.cc
                  INCLUDES     "${ECKIT_INCLUDE_DIRS}"
                  ENVIRONMENT  "${metkit_env}"
                  NO_AS_NEEDED
                  LIBS         metkit)

ecbuild_add_test( TARGET       metkit_test_statistics_mappings
                  CONDITION    HAVE_GRIB
                  SOURCES      test_statistics_mappings.cc
                  INCLUDES     "${ECKIT_INCLUDE_DIRS}"
                  NO_AS_NEEDED
                  LIBS         metkit)

ecbuild_add_test( TARGET       metkit_test_level_mappings
                  CONDITION    HAVE_GRIB
                  SOURCES      test_level_mappings.cc
                  INCLUDES     "${ECKIT_INCLUDE_DIRS}" "${ECCODES_INCLUDE_DIRS}"
                  ENVIRONMENT  "${metkit_env}"
                  NO_AS_NEEDED
                  LIBS         metkit)

foreach( test
        c_api
        context
        date
        dictionary
        expand
        filter
        hypercube
        integer_range
        matcher
        language
        mars_language
        mars_language_strict
        obstype
        param_axis
        request
        serialize
        step
        steprange_axis
        time
        type_levelist
        type_threads
        typesfactory )
    ecbuild_add_test( TARGET       "metkit_test_${test}"
                      SOURCES      "test_${test}.cc"
                      INCLUDES     "${ECKIT_INCLUDE_DIRS}"
                      ENVIRONMENT  "${metkit_env}"
                      NO_AS_NEEDED
                      LIBS         metkit)
endforeach()

# keyword registration: once with the language served from language.bin, once parsing the YAML only
ecbuild_add_test( TARGET       metkit_test_language_registration
                  SOURCES      test_language_registration.cc
                  INCLUDES     "${ECKIT_INCLUDE_DIRS}"
                  ENVIRONMENT  "${metkit_env}"
                  NO_AS_NEEDED
                  LIBS         metkit )

ecbuild_add_test( TARGET       metkit_test_language_registration_yaml
                  COMMAND      metkit_test_language_registration
                  ENVIRONMENT  "${metkit_env}" "METKIT_FORCE_BINFILE_CREATION=1" )

# a METKIT_HOME without language.yaml: the language can only be loaded from language.bin
if( HAVE_METKIT_CONFIG )
    set( _binary_only_home ${CMAKE_CURRENT_BINARY_DIR}/binary_only_home )
    file( MAKE_DIRECTORY ${_binary_only_home}/share/metkit )
    file( GLOB _metkit_config_files RELATIVE ${PROJECT_SOURCE_DIR}/share/metkit ${PROJECT_SOURCE_DIR}/share/metkit/*.yaml )
    list( REMOVE_ITEM _metkit_config_files language.yaml )
    foreach( _file ${_metkit_config_files} language.bin )
        file( CREATE_LINK ${CMAKE_BINARY_DIR}/share/metkit/${_file} ${_binary_only_home}/share/metkit/${_file} SYMBOLIC )
    endforeach()

    ecbuild_add_test( TARGET       metkit_test_language_binary_first_use
                      SOURCES      test_language_binary_first_use.cc
                      INCLUDES     "${ECKIT_INCLUDE_DIRS}"
                      ENVIRONMENT  "METKIT_HOME=${_binary_only_home}"
                      NO_AS_NEEDED
                      LIBS         metkit )
endif()

# Compile C test
ecbuild_add_test( TARGET        metkit_test_c_compiled
                  SOURCES       test_c_api.c
                  INCLUDES      "${ECKIT_INCLUDE_DIRS}"
                  LIBS          metkit
                  NO_AS_NEEDED
                  ENVIRONMENT   "${metkit_env}")

# if ( HAVE_NETCDF )
#    add_subdirectory(netcdf)
# endif()

add_subdirectory(regressions)
add_subdirectory(marsgen)
add_subdirectory(tools)

if(HAVE_MARS2GRIB)
    add_subdirectory(mars2grib)
endif()
if(HAVE_MARS2MARS)
    add_subdirectory(mars2mars)
endif()
if(HAVE_GRIB2MARS AND HAVE_MARS2GRIB)
    add_subdirectory(grib2grib)
endif()

if( HAVE_PYTHON_METKIT_INTERFACE )
    add_subdirectory(pymetkit)
endif()
