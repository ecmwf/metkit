#!/bin/bash
# SPDX-FileCopyrightText: 1996- European Centre for Medium-Range Weather Forecasts (ECMWF)
# SPDX-License-Identifier: Apache-2.0

# Installed as bin/<tool>: runs stack/bin/<tool> against the libraries and eccodes
# definitions deployed with it, whatever else is loaded.
set -euo pipefail
stack="$(cd "$(dirname "$(readlink -f "${BASH_SOURCE[0]}")")/../stack" && pwd)"
export LD_LIBRARY_PATH="${stack}/lib64:${stack}/lib${LD_LIBRARY_PATH:+:${LD_LIBRARY_PATH}}"
export ECCODES_DEFINITION_PATH="${stack}/share/eccodes/definitions"
export ECCODES_SAMPLES_PATH="${stack}/share/eccodes/samples"
exec "${stack}/bin/$(basename "${BASH_SOURCE[0]}")" "$@"
