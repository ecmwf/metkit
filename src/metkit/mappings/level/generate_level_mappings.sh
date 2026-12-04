#!/bin/sh
# SPDX-FileCopyrightText: 2026- European Centre for Medium-Range Weather Forecasts (ECMWF)
# SPDX-License-Identifier: Apache-2.0
#
# Generate the param level tables used by LevelMappings.cc.
#
# Reads ecCodes GRIB2 definition files, recognised by their names:
#   typeOfLevelConcept.def                         the typeOfLevel concept;
#   marsLevtypeConcept.def                         the MARS levtype concept;
#   marsLevtypeConcept.chemsplit.def               the same, for the chemsplit paramIds (MTG2Switch=2);
#   paramId.def, paramId.chemsplit.def             the paramId concept, default and chemsplit.
# Files of one concept must be given in the order ecCodes loads them: ECMWF local before WMO.
# paramId entries with discipline 192 are skipped: they are the ECMWF local encoding of GRIB1 params in
# GRIB2 (parameterCategory is the GRIB1 table, parameterNumber the GRIB1 parameter), and only params that
# exist in GRIB2 are mapped.
#
# Re-implements how ecCodes reads a concept: an entry matches if all its conditions hold, the entry with
# the most conditions wins and, of those, the last one. Keys the evaluated message does not set take
# these values: typeOfSecondFixedSurface 255, the scale factor and value of a second surface missing if
# there is none, backgroundProcess 255, pressureUnits hPa; the scale factor and value of the first surface
# are tried as a generic level value, then as missing (surfaces without a value); other keys are absent.
#
# For each paramId:
#   - if its entries set level keys (*FixedSurface), its level is fixed: the levtype and typeOfLevel of
#     those keys are its only legal combination, provided that they decode back to the paramId; if they
#     also set the scale factor and scaled value of the first surface (and of the second, for a layer),
#     those values are its level;
#   - otherwise its level is free: it is legal on a levtype if a message with the keys of the paramId and
#     of the default typeOfLevel of that levtype (level_defaults below, the keys of the first ecCodes
#     entry of that typeOfLevel, as ecCodes sets them) decodes back to the same paramId, levtype and
#     typeOfLevel. For example, pressure (54) is not legal on sfc: it would decode as surface pressure.
# A paramId in both paramId.def and paramId.chemsplit.def must be legal in both.
#
# With a warning:
#   - names of the definitions that are not in levtype_names or type_of_level_names below (paramIds
#     fixed on them are recorded without a legal level, or as unsupported);
#   - paramIds whose entries disagree on their level, or do not decode back to themselves, are recorded
#     without a legal level; paramIds whose entries disagree on their level values, without level values;
#   - free paramIds that are not legal on some levtypes are listed.
# Fails if a name of levtype_names or type_of_level_names is not in the definitions, or if a default
# typeOfLevel does not decode as its levtype.
#
# The output, to be included in LevelMappings.cc after the definitions of LevelEntry, kFree, kUnsupported
# and kNoLevel, defines:
#   kLevtypeNames, kTypeOfLevelNames:      the names of levtype_names and type_of_level_names;
#   kLevtypesByName, kTypeOfLevelsByName:  their indices, sorted by name;
#   kDefaultTypeOfLevel:                   the index of the default typeOfLevel of each levtype;
#   kLevels:                               the distinct Level {first, second surface value} of the
#                                          paramIds with fixed level values;
#   kParams:                               one LevelEntry {paramId, legal levtypes (bit i: levtype i),
#                                          typeOfLevel index, kFree or kUnsupported, kLevels index or
#                                          kNoLevel} per paramId, sorted by paramId.
#
# Usage: generate_level_mappings.sh OUTPUT DEFINITION_FILE [DEFINITION_FILE ...]
#
# Only POSIX sh, awk, sort and cut are used.

set -e

name=generate_level_mappings.sh

# Names of the enumerators of metkit::mappings::Levtype and metkit::mappings::TypeOfLevel, in their order.
# Keep in step with LevelMappings.h; LevelMappings.cc checks this at compile time.
levtype_names="sfc pl ml pt pv hl hhl hpl sol o2d o3d al fl"
type_of_level_names="surface troposphere entireAtmosphere entireOcean entireLake cloudBase cloudTop
    isothermZero adiabaticCondensation maxWind tropopause stratopause hygropause stratosphere nominalTop
    seaBottom atmosphere cumulonimbusBase cumulonimbusTop freeConvection convectiveCondensation
    neutralBuoyancy mostUnstableParcel mixedLayerParcel EffectiveInflowLayerBase EffectiveInflowLayerTop
    EffectiveInflowLayer lowestLevelOfCloudCoverExceedance isothermal isobaricInPa isobaricInhPa
    isobaricLayer lowCloudLayer mediumCloudLayer highCloudLayer meanSea heightAboveSea heightAboveSeaLayer
    heightAboveGround heightAboveGroundLayer sigma sigmaLayer hybrid hybridLayer depthBelowLand
    depthBelowLandLayer theta thetaLayer pressureFromGround pressureFromGroundLayer potentialVorticity eta
    snow snowLayer mixedLayerDepthGeneric hybridHeight hybridPressure generalVertical generalVerticalLayer
    soil soilLayer seaIce seaIceLayer depthBelowSea oceanSurface depthBelowSeaLayer oceanSurfaceToBottom
    lakeBottom mixingLayer oceanModel oceanModelLayer mixedLayerDepthByDensity mixedLayerDepthByTemperature
    mixedLayerDepthByDiffusivity snowTopOverIceOnWater snowLayerOverIceOnWater iceTopOnWater
    iceLayerOnWater iceTopUnderSnowOnWater iceLayerUnderSnowOnWater iceBottomOnWater indefiniteSoilDepth
    meltPondTop meltPondBottom entireMeltPond iceLayerAboveWaterSurface waterSurfaceToIsothermalOceanLayer
    totalSoilLayer rootZone roof roofLayer wall wallLayer road roadLayer urbanCanyon abstractSingleLevel
    abstractMultipleLevels flightLevel abstractLevel"

# Default typeOfLevel of each levtype, for paramIds whose level is free: single level, as ecCodes reads it.
level_defaults="sfc:surface pl:isobaricInhPa ml:hybrid pt:theta pv:potentialVorticity hl:heightAboveGround
    hhl:hybridHeight hpl:hybridPressure sol:soil o2d:oceanSurface o3d:oceanModel al:abstractSingleLevel
    fl:flightLevel"

if [ $# -lt 2 ]; then
    echo "usage: $name OUTPUT DEFINITION_FILE [DEFINITION_FILE ...]" >&2
    exit 1
fi

output=$1
shift

for file in "$@"; do
    if [ ! -r "$file" ]; then
        echo "$name: error: cannot read '$file'" >&2
        exit 1
    fi
done

rows=$output.rows.tmp
defaults=$output.defaults.tmp
levels=$output.levels.tmp
trap 'rm -f "$rows" "$defaults" "$levels"' EXIT

# Writes to $rows one line per paramId:
#   "<paramId> <legal levtypes mask> <typeOfLevel index|kFree|kUnsupported> <level index|kNoLevel>",
# to $defaults the typeOfLevel index of the default of each levtype, and to $levels one line per distinct
# level: "<first surface value> <second surface value|std::nullopt>".
awk -v name="$name" -v levtype_names="$levtype_names" -v type_of_level_names="$type_of_level_names" \
    -v level_defaults="$level_defaults" -v rows="$rows" -v defaults="$defaults" -v levels="$levels" '
function trim(s) {
    sub(/^[ \t\r\n]+/, "", s)
    sub(/[ \t\r\n]+$/, "", s)
    return s
}

function warn(message) {
    print name ": warning: " message | "cat 1>&2"
}

function fail(message) {
    print name ": error: " message | "cat 1>&2"
    failed = 1
}

# Record an entry of concept tag, whose conditions are the text between the braces.
function entry(tag, entryName, body,    n, parts, i, eq, key, value, e, c, triple) {
    n = split(body, parts, ";")
    if (tag ~ /^PAR/) {
        for (i = 1; i <= n; i++) {
            eq = index(parts[i], "=")
            if (eq > 0 && trim(substr(parts[i], 1, eq - 1)) == "discipline" && trim(substr(parts[i], eq + 1)) == "192") {
                return  # a GRIB1 param in GRIB2, see above
            }
        }
    }
    e = ++N[tag]
    NAME[tag, e] = entryName
    c = 0
    for (i = 1; i <= n; i++) {
        eq = index(parts[i], "=")
        if (eq == 0) continue
        key = trim(substr(parts[i], 1, eq - 1))
        value = substr(parts[i], eq + 1)
        gsub(/[ \t\r\n\047]/, "", value)
        if (value == "missing()") value = MISSING
        K[tag, e, ++c] = key
        V[tag, e, c] = value
        KV[tag, e, key] = value
        if (tag !~ /^PAR/) usedKey[key] = 1
    }
    NC[tag, e] = c
    if (tag ~ /^PAR/) {
        # Index the paramId entries by discipline, category and number, to find the candidates of a message.
        if ((tag, e, "discipline") in KV && (tag, e, "parameterCategory") in KV && (tag, e, "parameterNumber") in KV) {
            triple = KV[tag, e, "discipline"] SUBSEP KV[tag, e, "parameterCategory"] SUBSEP KV[tag, e, "parameterNumber"]
            candidates[tag, triple] = candidates[tag, triple] " " e
        } else {
            others[tag] = others[tag] " " e
        }
        variant = substr(tag, 4)
        if (!((variant, entryName) in entriesOf)) {
            paramsOf[variant, ++nparams[variant]] = entryName
            if (!(entryName in known)) {
                known[entryName] = 1
                allParams[++nall] = entryName
            }
        }
        entriesOf[variant, entryName] = entriesOf[variant, entryName] " " e
    }
}

# The value of key in the evaluated message S, with mode the scale factor and value of a first surface not in S.
function val(key, mode) {
    if (key in S) return S[key]
    if (key == "typeOfSecondFixedSurface") return "255"
    if (key == "scaleFactorOfSecondFixedSurface" || key == "scaledValueOfSecondFixedSurface")
        return (val("typeOfSecondFixedSurface", mode) == "255") ? MISSING : mode
    if (key == "scaleFactorOfFirstFixedSurface" || key == "scaledValueOfFirstFixedSurface") return mode
    if (key == "backgroundProcess") return "255"
    if (key == "pressureUnits") return "hPa"
    return ABSENT
}

function matches(tag, e, mode,    c, n) {
    n = NC[tag, e]
    for (c = 1; c <= n; c++) {
        if (val(K[tag, e, c], mode) != V[tag, e, c]) return 0
    }
    return 1
}

# The value of concept tag for S, or "" if no entry matches.
function best(tag, mode,    e, most, result) {
    most = -1
    result = ""
    for (e = 1; e <= N[tag]; e++) {
        if (NC[tag, e] >= most && matches(tag, e, mode)) {
            most = NC[tag, e]
            result = NAME[tag, e]
        }
    }
    return result
}

# The paramId of S in variant, or "".
function bestParam(variant, mode,    tag, triple, list, n, ids, i, e, most, last, result) {
    tag = "PAR" variant
    triple = (("discipline" in S) ? S["discipline"] : "") SUBSEP (("parameterCategory" in S) ? S["parameterCategory"] : "") \
             SUBSEP (("parameterNumber" in S) ? S["parameterNumber"] : "")
    list = (((tag, triple) in candidates) ? candidates[tag, triple] : "") others[tag]
    n = split(list, ids, " ")
    most = -1
    last = 0
    result = ""
    for (i = 1; i <= n; i++) {
        e = ids[i] + 0
        if ((NC[tag, e] > most || (NC[tag, e] == most && e > last)) && matches(tag, e, mode)) {
            most = NC[tag, e]
            last = e
            result = NAME[tag, e]
        }
    }
    return result
}

# Decode S in variant with mode: sets decodedLevtype, decodedTypeOfLevel and decodedParam.
function decode(variant, mode,    key, i) {
    # The levtype and typeOfLevel depend only on the keys used by their concepts: cache them.
    key = variant SUBSEP mode
    for (i = 1; i <= nused; i++) key = key SUBSEP ((usedKeys[i] in S) ? S[usedKeys[i]] : ABSENT)
    if (!(key in cachedLevtype)) {
        cachedLevtype[key] = best("LEV" variant, mode)
        cachedTypeOfLevel[key] = best("TOL", mode)
    }
    decodedLevtype = cachedLevtype[key]
    decodedTypeOfLevel = cachedTypeOfLevel[key]
    decodedParam = (nparams[variant] > 0) ? bestParam(variant, mode) : ""
}

function clearMessage(    k) {
    for (k in S) delete S[k]
}

# Set in S the keys of entry e of tag; with levelKeys == 0, without its level keys.
function setEntry(tag, e, levelKeys,    c) {
    for (c = 1; c <= NC[tag, e]; c++) {
        if (levelKeys || K[tag, e, c] !~ /FixedSurface$/) S[K[tag, e, c]] = V[tag, e, c]
    }
}

# value * 10^-factor as a C++ floating-point literal, or "" if factor or value is not an integer (e.g. missing).
function decimal(factor, value,    sign, digits, i) {
    if (factor !~ /^-?[0-9]+$/ || value !~ /^-?[0-9]+$/) return ""
    sign = ""
    if (value ~ /^-/) {
        sign = "-"
        value = substr(value, 2)
    }
    factor += 0
    if (factor <= 0) {
        for (i = 0; i < -factor; i++) value = value "0"
        return sign value ".0"
    }
    while (length(value) <= factor) value = "0" value
    digits = length(value)
    return sign substr(value, 1, digits - factor) "." substr(value, digits - factor + 1)
}

# The level values of entry e of tag: "<first> <second|std::nullopt>", or "" if it sets no value of the first surface.
function levelValues(tag, e,    first, second) {
    first = decimal(KV[tag, e, "scaleFactorOfFirstFixedSurface"], KV[tag, e, "scaledValueOfFirstFixedSurface"])
    second = decimal(KV[tag, e, "scaleFactorOfSecondFixedSurface"], KV[tag, e, "scaledValueOfSecondFixedSurface"])
    if (first == "") return ""
    return first " " (second == "" ? "std::nullopt" : second)
}

function isFixed(tag, e,    c) {
    for (c = 1; c <= NC[tag, e]; c++) {
        if (K[tag, e, c] ~ /FixedSurface$/) return 1
    }
    return 0
}

BEGIN {
    MISSING = "MISSING"
    GENERIC = "\001generic"
    ABSENT = "\001absent"
    nlevtypes = split(levtype_names, levtypes, " ")
    for (i = 1; i <= nlevtypes; i++) levtypeIndex[levtypes[i]] = i - 1
    ntypes = split(type_of_level_names, types, " ")
    for (i = 1; i <= ntypes; i++) typeIndex[types[i]] = i - 1
    n = split(level_defaults, parts, " ")
    for (i = 1; i <= n; i++) {
        split(parts[i], pair, ":")
        if (!(pair[1] in levtypeIndex) || !(pair[2] in typeIndex)) fail("unknown level_defaults entry " parts[i])
        defaultOf[pair[1]] = pair[2]
    }
    for (i = 1; i <= nlevtypes; i++) {
        if (!(levtypes[i] in defaultOf)) fail("no default typeOfLevel for levtype " levtypes[i])
    }
    pow2[0] = 1
    for (i = 1; i <= nlevtypes; i++) pow2[i] = 2 * pow2[i - 1]
    inside = 0
}

FNR == 1 {
    if (FILENAME ~ /typeOfLevelConcept\.def$/) tag = "TOL"
    else if (FILENAME ~ /marsLevtypeConcept\.chemsplit\.def$/) tag = "LEVchemsplit"
    else if (FILENAME ~ /marsLevtypeConcept\.def$/) tag = "LEVdefault"
    else if (FILENAME ~ /paramId\.chemsplit\.def$/) tag = "PARchemsplit"
    else if (FILENAME ~ /paramId\.def$/) tag = "PARdefault"
    else fail("do not know what definition file " FILENAME " is")
    inside = 0
}

{ sub(/#.*/, "") }

# Inside an entry: collect its lines (this rule comes first, so it skips the opening line).
inside {
    body = body "\n" $0
}

# Opening line of an entry: the quoted name followed by "= {"
!inside && /^[ \t]*\047[^\047]+\047[ \t]*=[ \t]*\{/ {
    entryName = $0
    sub(/^[ \t]*\047/, "", entryName)
    sub(/\047.*$/, "", entryName)
    body = substr($0, index($0, "{") + 1)
    inside = 1
}

# Closing brace: record the entry.
inside && index(body, "}") > 0 {
    entry(tag, entryName, substr(body, 1, index(body, "}") - 1))
    inside = 0
}

END {
    if (failed) exit 1
    nvariants = 0
    if (nparams["default"] > 0) variants[++nvariants] = "default"
    if (nparams["chemsplit"] > 0) variants[++nvariants] = "chemsplit"
    if (N["TOL"] == 0) fail("no typeOfLevelConcept.def given")
    for (v = 1; v <= nvariants; v++) {
        if (N["LEV" variants[v]] == 0) fail("no marsLevtypeConcept file for the " variants[v] " paramIds given")
    }
    if (nvariants == 0) fail("no paramId definitions given")
    if (failed) exit 1
    nused = 0
    for (k in usedKey) usedKeys[++nused] = k

    # The names of the lists and of the definitions must agree.
    for (e = 1; e <= N["TOL"]; e++) typeSeen[NAME["TOL", e]] = 1
    for (v = 1; v <= nvariants; v++) for (e = 1; e <= N["LEV" variants[v]]; e++) levtypeSeen[NAME["LEV" variants[v], e]] = 1
    for (i = 1; i <= ntypes; i++) if (!(types[i] in typeSeen)) fail("typeOfLevel " types[i] " is not in the definitions")
    for (i = 1; i <= nlevtypes; i++) if (!(levtypes[i] in levtypeSeen)) fail("levtype " levtypes[i] " is not in the definitions")
    for (t in typeSeen) if (t != "unknown" && !(t in typeIndex)) warn("typeOfLevel " t " is not in TypeOfLevel")
    for (l in levtypeSeen) if (!(l in levtypeIndex)) warn("levtype " l " is not in Levtype")

    # The keys of the first entry of each typeOfLevel: those ecCodes sets for it.
    for (e = N["TOL"]; e >= 1; e--) firstEntry[NAME["TOL", e]] = e

    # Each default typeOfLevel must decode as its levtype.
    for (v = 1; v <= nvariants; v++) {
        for (i = 1; i <= nlevtypes; i++) {
            l = levtypes[i]
            t = defaultOf[l]
            ok = 0
            for (m = 1; m <= 2 && !ok; m++) {
                clearMessage()
                setEntry("TOL", firstEntry[t], 1)
                decode(variants[v], m == 1 ? GENERIC : MISSING)
                ok = decodedLevtype == l && decodedTypeOfLevel == t
            }
            if (!ok && !(l in wrongDefault)) {
                wrongDefault[l] = 1
                fail("default typeOfLevel " t " of levtype " l " decodes as levtype " decodedLevtype)
            }
        }
    }
    if (failed) exit 1

    # Legal levels of each paramId, in each variant.
    for (v = 1; v <= nvariants; v++) {
        variant = variants[v]
        tag = "PAR" variant
        for (p = 1; p <= nparams[variant]; p++) {
            param = paramsOf[variant, p]
            n = split(entriesOf[variant, param], ids, " ")
            fixed = 0
            for (i = 1; i <= n; i++) fixed += isFixed(tag, ids[i])
            if (fixed > 0 && fixed < n) {
                result[variant, param] = "conflict"
                warn("paramId " param " has entries with and without level keys")
                continue
            }
            if (fixed) {
                level = ""
                roundTrip = 0
                values = levelValues(tag, ids[1])
                for (i = 2; i <= n; i++) {
                    if (levelValues(tag, ids[i]) != values) {
                        warn("paramId " param ": its entries disagree on its level values; recorded without them")
                        values = "conflict"
                        break
                    }
                }
                valuesOf[variant, param] = values
                for (i = 1; i <= n; i++) {
                    for (m = 1; m <= 2; m++) {
                        clearMessage()
                        setEntry(tag, ids[i], 1)
                        decode(variant, m == 1 ? GENERIC : MISSING)
                        if (decodedLevtype != "" && decodedTypeOfLevel != "") break
                    }
                    found = decodedLevtype " " decodedTypeOfLevel
                    if (decodedLevtype == "" || decodedTypeOfLevel == "" || (level != "" && found != level)) {
                        level = "conflict"
                        break
                    }
                    level = found
                    roundTrip += decodedParam == param
                }
                if (level == "conflict") {
                    warn("paramId " param ": its level keys decode to no or several levtypes and typeOfLevels")
                } else if (!roundTrip) {
                    warn("paramId " param ": its level keys (" level ") decode as another paramId")
                    level = "conflict"
                }
                result[variant, param] = level
                continue
            }
            result[variant, param] = "free"
            for (j = 1; j <= nlevtypes; j++) {
                l = levtypes[j]
                t = defaultOf[l]
                ok = 0
                for (i = 1; i <= n && !ok; i++) {
                    for (m = 1; m <= 2 && !ok; m++) {
                        clearMessage()
                        setEntry(tag, ids[i], 0)
                        setEntry("TOL", firstEntry[t], 1)
                        decode(variant, m == 1 ? GENERIC : MISSING)
                        ok = decodedParam == param && decodedLevtype == l && decodedTypeOfLevel == t
                    }
                }
                legal[variant, param, j - 1] = ok
            }
        }
    }

    # Combine the variants and write the rows.
    for (p = 1; p <= nall; p++) {
        param = allParams[p]
        level = ""
        for (v = 1; v <= nvariants; v++) {
            if (!((variants[v], param) in result)) continue
            r = result[variants[v], param]
            if (level == "") level = r
            else if (r != level) level = "conflict"
        }
        if (level == "conflict") {
            if (nvariants > 1) warn("paramId " param ": recorded without a legal level")
            print param, 0, "kUnsupported", "kNoLevel" > rows
            continue
        }
        if (level == "free") {
            mask = 0
            for (j = 0; j < nlevtypes; j++) {
                ok = 1
                for (v = 1; v <= nvariants; v++) {
                    if ((variants[v], param) in result && !legal[variants[v], param, j]) ok = 0
                }
                if (ok) mask += pow2[j]
                else illegal[j] = illegal[j] " " param
            }
            print param, mask, "kFree", "kNoLevel" > rows
            continue
        }
        values = ""
        for (v = 1; v <= nvariants; v++) {
            if (!((variants[v], param) in valuesOf)) continue
            r = valuesOf[variants[v], param]
            if (values == "") values = r
            else if (r != values) {
                warn("paramId " param ": its level values differ between paramId files; recorded without them")
                values = "conflict"
            }
        }
        levelIndex = "kNoLevel"
        if (values != "" && values != "conflict") {
            if (!(values in levelIndexOf)) {
                levelIndexOf[values] = nlevels++
                print values > levels
            }
            levelIndex = levelIndexOf[values]
        }
        split(level, lt, " ")
        if (!(lt[1] in levtypeIndex)) {
            warn("paramId " param " is on levtype " lt[1] ", which is not in Levtype; recorded without a legal level")
            print param, 0, "kUnsupported", "kNoLevel" > rows
        } else if (!(lt[2] in typeIndex)) {
            warn("paramId " param " is on typeOfLevel " lt[2] ", which is not in TypeOfLevel; recorded as unsupported")
            print param, pow2[levtypeIndex[lt[1]]], "kUnsupported", "kNoLevel" > rows
        } else {
            print param, pow2[levtypeIndex[lt[1]]], typeIndex[lt[2]], levelIndex > rows
        }
    }
    for (j = 0; j < nlevtypes; j++) {
        if (j in illegal) {
            warn("paramIds without level keys not legal on levtype " levtypes[j + 1] " (with " defaultOf[levtypes[j + 1]] \
                 " they decode as another paramId, levtype or typeOfLevel):" illegal[j])
        }
    }

    line = ""
    for (i = 1; i <= nlevtypes; i++) line = line (i > 1 ? ", " : "") typeIndex[defaultOf[levtypes[i]]]
    print line > defaults
}
' "$@"

if [ ! -s "$rows" ]; then
    echo "$name: error: no paramIds found in $*" >&2
    exit 1
fi
if [ ! -s "$levels" ]; then
    echo "$name: error: no paramIds with level values found in $*" >&2
    exit 1
fi

# The quoted names of a list, comma-separated.
quoted() {
    for n in $1; do
        printf '"%s", ' "$n"
    done | sed 's/, $//'
}

# The indices of the names of a list, sorted by name, comma-separated.
by_name() {
    i=0
    for n in $1; do
        echo "$n $i"
        i=$((i + 1))
    done | LC_ALL=C sort -k1,1 | cut -d' ' -f2 | awk '{ line = line (NR > 1 ? ", " : "") $1 } END { print line }'
}

{
    echo "// Generated by $name, do not edit."
    echo "// Source files:"
    for file in "$@"; do
        echo "//   ${file#*/definitions/}"
    done
    echo "// clang-format off"
    echo
    echo "constexpr std::string_view kLevtypeNames[] = {$(quoted "$levtype_names")};"
    echo
    echo "constexpr std::string_view kTypeOfLevelNames[] = {"
    for n in $type_of_level_names; do
        echo "    \"$n\","
    done
    echo "};"
    echo
    echo "// Indices into kLevtypeNames and kTypeOfLevelNames, sorted by name."
    echo "constexpr std::uint8_t kLevtypesByName[] = {$(by_name "$levtype_names")};"
    echo "constexpr std::uint8_t kTypeOfLevelsByName[] = {$(by_name "$type_of_level_names")};"
    echo
    echo "// Index into kTypeOfLevelNames of the default typeOfLevel of each levtype."
    echo "constexpr std::uint8_t kDefaultTypeOfLevel[] = {$(cat "$defaults")};"
    echo
    echo "// {first, second} surface value of the paramIds with fixed level values."
    echo "constexpr Level kLevels[] = {"
    awk '{ print "    {" $1 ", " $2 "}," }' "$levels"
    echo "};"
    echo
    echo "// {paramId, legal levtypes (bit i: kLevtypeNames[i]), index into kTypeOfLevelNames, kFree or kUnsupported,"
    echo "// index into kLevels or kNoLevel}, sorted by paramId."
    echo "constexpr LevelEntry kParams[] = {"
    sort -n "$rows" | awk '{ printf "    {%s, 0x%04x, %s, %s},\n", $1, $2, $3, $4 }'
    echo "};"
    echo
    echo "// clang-format on"
} > "$output"
