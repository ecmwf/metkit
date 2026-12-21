// SPDX-FileCopyrightText: 2025- European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0

#include <pybind11/pybind11.h>
#include <pybind11/pytypes.h>
#include <pybind11/stl.h>
#include <memory>
#include <sstream>

#include "eckit/config/LocalConfiguration.h"
#include "eckit/exception/Exceptions.h"
#include "eckit/runtime/Main.h"
#include "eckit/system/Library.h"
#include "eckit/system/LibraryManager.h"

#include "metkit/mars/MarsRequest.h"
#include "metkit/mars2mars/api/Mars2Mars.h"
#include "metkit/metkit_version.h"

namespace py = pybind11;

using metkit::mars2mars::Mars2Mars;

static eckit::LocalConfiguration dictToLocalConfig(const py::dict& dict) {
    eckit::LocalConfiguration config;
    for (auto item : dict) {
        const auto key   = item.first.cast<std::string>();
        const auto value = item.second;
        if (py::isinstance<py::str>(value)) {
            config.set(key, value.cast<std::string>());
        }
        else if (py::isinstance<py::bool_>(value)) {
            config.set(key, value.cast<bool>());
        }
        else if (py::isinstance<py::int_>(value)) {
            config.set(key, value.cast<long>());
        }
        else if (py::isinstance<py::float_>(value)) {
            config.set(key, value.cast<double>());
        }
        else if (py::isinstance<py::dict>(value)) {
            config.set(key, dictToLocalConfig(value.cast<py::dict>()));
        }
        else if (py::isinstance<py::list>(value)) {
            const py::list list = value.cast<py::list>();
            if (list.empty()) {
                config.set(key, std::vector<long>{});
            }
            else {
                bool hasFloat = false;
                for (const auto& item : list) {
                    if (py::isinstance<py::float_>(item)) {
                        hasFloat = true;
                    }
                    else if (!py::isinstance<py::int_>(item)) {
                        throw eckit::Exception{"Unsupported type in list for key '" + key + "'", Here()};
                    }
                    // else it's an int, just fall through...
                }
                if (hasFloat) {
                    std::vector<double> vector;
                    vector.reserve(list.size());
                    for (const auto& item : list) {
                        vector.push_back(item.cast<double>());
                    }
                    config.set(key, vector);
                }
                else {
                    std::vector<long> vector;
                    vector.reserve(list.size());
                    for (const auto& item : list) {
                        vector.push_back(item.cast<long>());
                    }
                    config.set(key, vector);
                }
            }
        }
        else {
            throw eckit::Exception{"Unsupported type for key '" + key + "'", Here()};
        }
    }
    return config;
}

py::dict to_dict(const eckit::LocalConfiguration& local_config) {

    py::dict result{};

    const auto& keys = local_config.keys();

    for (const auto& key : keys) {
        if (local_config.isIntegral(key)) {
            result[key.c_str()] = local_config.getInt64(key);
        }
        else if (local_config.isBoolean(key)) {
            result[key.c_str()] = local_config.getBool(key);
        }
        else if (local_config.isFloatingPoint(key)) {
            result[key.c_str()] = local_config.getDouble(key);
        }
        else if (local_config.isString(key)) {
            result[key.c_str()] = local_config.getString(key);
        }
        else if (local_config.isFloatingPointList(key)) {
            result[key.c_str()] = local_config.getFloatVector(key);
        }
        else if (local_config.isIntegralList(key)) {
            result[key.c_str()] = local_config.getInt64Vector(key);
        }
        else {
            throw eckit::NotImplemented("Unexpected type for '" + key + "'", Here());
        }
    }

    return result;
}

py::dict to_dict(const metkit::mars::MarsRequest& mars_request) {

    py::dict result{};

    const auto& keys = mars_request;

    for (const auto& key : keys) {
        const auto& values = key.values();

        result[key.name().c_str()] = values;
    }

    return result;
}


PYBIND11_MODULE(mars2mars_bindings, m) {
    py::module_::import("pymetkit_bindings");

    m.def("init_bindings", []() {
        const char* args[] = {"mars2mars", ""};
        eckit::Main::initialise(1, const_cast<char**>(args));
    });

    m.def("version_info", []() {
        std::vector<std::tuple<std::string, std::string, std::string, std::string>> dependencyInformation;

        for (const std::string& libname : eckit::system::LibraryManager::list()) {
            const eckit::system::Library& lib = eckit::system::LibraryManager::lookup(libname);
            dependencyInformation.emplace_back(lib.name(), lib.version(), lib.gitsha1(), lib.libraryPath());
        }

        return dependencyInformation;
    });

    // Compile-time mars2mars version
    m.attr("__mars2mars_build_version__") = metkit_VERSION_STR;

    auto mars2mars = py::class_<metkit::mars2mars::Mars2Mars>(m, "Mars2Mars")
                         .def(py::init<>())
                         .def(py::init([](py::dict dict) {
                             return std::make_unique<metkit::mars2mars::Mars2Mars>(dictToLocalConfig(dict));
                         }))
                         .def("convert",
                              [](Mars2Mars& mars2mars, py::dict& dict) {
                                  const auto& result = mars2mars.convert(dictToLocalConfig(dict));
                                  return std::make_pair(to_dict(result.mars), to_dict(result.misc));
                              })
                         .def("convert", [](Mars2Mars& mars2mars, const metkit::mars::MarsRequest& mars_request) {
                             const metkit::mars2mars::Mars2MarsResult<metkit::mars::MarsRequest> result =
                                 mars2mars.convert(mars_request);

                             return std::pair(to_dict(result.mars), to_dict(result.misc));
                         });

    // Outcome of is_request_valid_for_conversion: falsy when the field has no counterpart after the conversion
    py::class_<metkit::mars2mars::RequestValidity>(m, "RequestValidity")
        .def_readonly("valid", &metkit::mars2mars::RequestValidity::valid)
        .def_readonly("reason", &metkit::mars2mars::RequestValidity::reason)
        .def("__bool__", [](const metkit::mars2mars::RequestValidity& validity) { return validity.valid; })
        .def("__repr__", [](const metkit::mars2mars::RequestValidity& validity) {
            return validity.valid ? std::string{"RequestValidity(valid=True)"}
                                  : "RequestValidity(valid=False, reason='" + validity.reason + "')";
        });

    m.def("is_request_valid_for_conversion",
          [](const py::dict& dict) { return metkit::mars2mars::isRequestValidForConversion(dictToLocalConfig(dict)); });
    m.def("is_request_valid_for_conversion", [](const metkit::mars::MarsRequest& mars_request) {
        return metkit::mars2mars::isRequestValidForConversion(mars_request);
    });
}
