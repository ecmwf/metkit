// SPDX-FileCopyrightText: 1996- European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0

#include "metkit/mars/TypeParam.h"

#include "eckit/config/Resource.h"
#include "eckit/io/FileLock.h"
#include "eckit/log/Log.h"
#include "eckit/parser/YAMLParser.h"
#include "eckit/thread/AutoLock.h"
#include "eckit/types/Types.h"
#include "eckit/utils/StringTools.h"
#include "eckit/utils/Tokenizer.h"

#include "metkit/config/LibMetkit.h"
#include "metkit/mars/MMapFileReader.h"
#include "metkit/mars/MarsLanguage.h"
#include "metkit/mars/TypesFactory.h"

#include <algorithm>
#include <fstream>
#include <limits>
#include <set>
#include <sstream>
#include <string>
#include <unordered_map>
#include <unordered_set>

using eckit::Log;
using metkit::LibMetkit;

// paramid -> shortname aliases, as read from paramids.yaml
using ParamIdAliases = std::unordered_map<uint32_t, std::vector<std::string>>;

namespace {

static eckit::Mutex* local_mutex = 0;
static pthread_once_t once       = PTHREAD_ONCE_INIT;

/// the paramids as a single value: "id" or, for several paramids, the alternatives "id1|id2|..."
std::string join(const std::vector<uint32_t>& values) {

    if (values.size() == 1) {
        return std::to_string(values.front());
    }

    static const std::string sep = "|";
    std::ostringstream out;
    bool first = true;
    for (const auto& value : values) {
        if (!first) {
            out << sep;
        }
        out << value;
        first = false;
    }
    return out.str();
}

class Matcher {

    std::string name_;
    metkit::mars::MarsKeyword
        key_;  // the keyword of name_, to look the values up in a request without converting the name
    std::vector<std::string> values_;

    friend class Rule;

public:

    Matcher(const std::string& name, std::vector<std::string>&& values);
    Matcher(metkit::mars::MMapFileReader& file);

    bool match(const metkit::mars::MarsRequest& request, bool partial = false) const;

    void write(std::ofstream& out) const;
    void print(std::ostream& out) const;

    friend std::ostream& operator<<(std::ostream& out, const Matcher& matcher) {
        matcher.print(out);
        return out;
    }
};

Matcher::Matcher(const std::string& name, std::vector<std::string>&& values) :
    name_(name), key_(metkit::mars::MarsLanguage::keyword(name)), values_(std::move(values)) {}

Matcher::Matcher(metkit::mars::MMapFileReader& file) {
    name_             = file.readString();
    key_              = metkit::mars::MarsLanguage::keyword(name_);
    uint8_t numValues = file.read8();
    values_.reserve(numValues);
    for (uint32_t i = 0; i < numValues; i++) {
        values_.emplace_back(file.readString());
    }
}

bool Matcher::match(const metkit::mars::MarsRequest& request, bool partial) const {

    const std::vector<std::string>& vals = request.values(key_, true);
    if (vals.empty()) {
        return partial;
    }

    for (const auto& v : values_) {
        if (v == vals[0]) {
            return true;
        }
    }

    return false;
}

void Matcher::write(std::ofstream& out) const {
    metkit::mars::writeString(out, name_);
    metkit::mars::write8(out, values_.size());
    for (const auto& v : values_) {
        metkit::mars::writeString(out, v);
    }
}

void Matcher::print(std::ostream& out) const {
    out << name_ << "=[";
    std::string separator{};
    for (const auto& v : values_) {
        out << separator << v;
        separator = ",";
    }
    out << "]";
}

//----------------------------------------------------------------------------------------------------------------------

class Rule {

    std::vector<Matcher> matchers_;

    std::unordered_set<uint32_t> values_;
    std::map<std::string, std::vector<uint32_t>> name2paramid_;
    // short param number (no table) -> paramId of the only table holding that number in this context
    std::map<uint32_t, uint32_t> param2paramid_;

    static std::unordered_set<uint32_t> defaultValues_;
    static std::map<std::string, std::vector<uint32_t>> defaultMapping_;

public:

    static void init();

    bool match(const metkit::mars::MarsRequest& request, bool partial = false) const;
    std::string lookupAlternatives(const std::string& s) const;
    std::string lookup(const std::string& s) const;

    Rule(const eckit::Value& matchers, const ParamIdAliases& ids, const std::vector<uint32_t>& values = {},
         const std::map<uint32_t, uint32_t>& param2paramid = {});
    Rule(metkit::mars::MMapFileReader& file);

    static void setDefault(const eckit::Value& setters, const ParamIdAliases& ids);

    void write(std::ofstream& out) const;
    void print(std::ostream& out) const;

    friend std::ostream& operator<<(std::ostream& out, const Rule& rule) {
        rule.print(out);
        return out;
    }

private:

    /// Registers `first` for each alias, honouring the precedence of the alias position: an alias at an earlier
    /// position replaces what was registered before, a later one is ignored, at the same position the paramid is added
    /// to the previous ones if multi-valued params are enabled (see LibMetkit::isMultiParam).
    static void mapping(const std::vector<std::string>& aliases, uint32_t first,
                        std::map<std::string, std::vector<uint32_t>>& mapping,
                        std::map<std::string, size_t>& precedence);
};

static void initRules() {
    Rule::init();
}

std::unordered_set<uint32_t> Rule::defaultValues_{};
std::map<std::string, std::vector<uint32_t>> Rule::defaultMapping_{};

void Rule::mapping(const std::vector<std::string>& aliases, const uint32_t first,
                   std::map<std::string, std::vector<uint32_t>>& mapping, std::map<std::string, size_t>& precedence) {

    for (size_t j = 0; j < aliases.size(); ++j) {
        const std::string& v = aliases[j];

        auto it = mapping.find(v);
        if (it != mapping.end()) {
            if (j < precedence[v]) {
                LOG_DEBUG_LIB(LibMetkit) << "Redefinition of param " << v << "='" << first
                                         << "', overriding previous value of '" << join(it->second) << "' "
                                         << std::endl;
            }
            else {
                if (precedence[v] < j) {
                    LOG_DEBUG_LIB(LibMetkit)
                        << "Redefinition ignored: param " << v << "='" << first << "', keeping previous value of '"
                        << join(it->second) << "' " << std::endl;
                }
                else if (LibMetkit::isMultiParam()) {  // same precedence: keep all the paramids
                    if (std::find(it->second.begin(), it->second.end(), first) == it->second.end()) {
                        it->second.insert(it->second.begin(), first);
                    }
                }
                continue;
            }
        }
        precedence[v] = j;
        mapping[v]    = {first};
    }
}

void Rule::setDefault(const eckit::Value& values, const ParamIdAliases& ids) {

    std::map<std::string, size_t> precedence;

    for (size_t i = 0; i < values.size(); ++i) {

        const eckit::Value& id = values[i];

        std::string first = id;
        uint32_t paramid  = static_cast<uint32_t>(std::stoul(first));
        defaultValues_.insert(paramid);

        auto it = ids.find(paramid);
        if (it == ids.end()) {

            LOG_DEBUG_LIB(LibMetkit) << "No aliases for " << id << std::endl;
            continue;
        }

        Rule::mapping(it->second, paramid, defaultMapping_, precedence);
    }
}

Rule::Rule(const eckit::Value& matchers, const ParamIdAliases& ids, const std::vector<uint32_t>& values,
           const std::map<uint32_t, uint32_t>& param2paramid) :
    values_(values.begin(), values.end()), param2paramid_(param2paramid) {

    std::map<std::string, size_t> precedence;

    const eckit::Value& keys = matchers.keys();
    for (size_t i = 0; i < keys.size(); ++i) {
        std::string name = keys[i];

        auto rawValues = matchers[name];
        std::vector<std::string> mvalues;
        if (!rawValues.isList()) {
            mvalues.push_back(rawValues);
        }
        else {
            for (size_t j = 0; j < rawValues.size(); j++) {
                std::string v = rawValues[j];
                mvalues.push_back(v);
            }
        }

        matchers_.emplace_back(name, std::move(mvalues));
    }

    // the order of the values decides which paramid wins when several share an alias at the same position
    for (uint32_t paramid : values) {

        auto it = ids.find(paramid);
        if (it == ids.end() || it->second.empty()) {

            LOG_DEBUG_LIB(LibMetkit) << "No aliases for " << paramid << " " << *this << std::endl;
            continue;
        }

        Rule::mapping(it->second, paramid, name2paramid_, precedence);
    }
}

Rule::Rule(metkit::mars::MMapFileReader& file) {
    uint8_t numMatchers = file.read8();
    matchers_.reserve(numMatchers);
    for (uint8_t i = 0; i < numMatchers; ++i) {
        matchers_.emplace_back(file);
    }
    uint16_t numValues = file.read16();
    for (uint16_t i = 0; i < numValues; ++i) {
        values_.insert(file.read32());
    }
    uint16_t numMappings = file.read16();
    for (uint16_t i = 0; i < numMappings; ++i) {
        std::string key{file.readString()};
        uint8_t numIds = file.read8();
        std::vector<uint32_t> ids;
        ids.reserve(numIds);
        for (uint8_t k = 0; k < numIds; ++k) {
            ids.push_back(file.read32());
        }
        name2paramid_.emplace(std::move(key), std::move(ids));
    }
    uint16_t numBareIds = file.read16();
    for (uint16_t i = 0; i < numBareIds; ++i) {
        const uint32_t number = file.read16();  // 16 bits are enough since it stores only 3 decimal digits
        param2paramid_.emplace(number, file.read32());
    }
}

bool Rule::match(const metkit::mars::MarsRequest& request, bool partial) const {
    for (std::vector<Matcher>::const_iterator j = matchers_.begin(); j != matchers_.end(); ++j) {
        if (!(*j).match(request, partial)) {
            return false;
        }
    }
    return true;
}

/// looks up a param given as a list of alternatives, e.g. "228|2t": each alternative is looked up on its own
std::string Rule::lookupAlternatives(const std::string& s) const {
    static const eckit::Tokenizer tokenize{"|"};

    std::vector<std::string> vv;
    tokenize(s, vv);

    if (vv.empty()) {
        throw eckit::UserError("Cannot match parameter '" + s + "'", Here());
    }

    std::string out;
    std::string separator;
    for (const auto& v : vv) {
        out += separator + lookup(v);
        separator = "|";
    }
    return out;
}

std::string Rule::lookup(const std::string& s) const {

    size_t table = 0;
    size_t param = 0;
    size_t* n    = &param;
    bool numeric = true;

    for (std::string::const_iterator k = s.begin(); k != s.end(); ++k) {
        switch (*k) {
            case '0':
            case '1':
            case '2':
            case '3':
            case '4':
            case '5':
            case '6':
            case '7':
            case '8':
            case '9':
                (*n) *= 10;
                (*n) += (*k) - '0';
                break;

            case '.':
                if (n == &param) {
                    n = &table;
                }
                else {
                    numeric = false;
                }
                break;

            default:
                numeric = false;
                break;
        }
    }

    if (numeric && param > 0) {
        if (table == 128) {
            table = 0;
        }

        if (table > 0 && param >= 1000) {
            throw eckit::UserError("Unrecognised format for parameter " + s, Here());
        }

        constexpr size_t maxParamId = std::numeric_limits<uint32_t>::max();
        if (param > maxParamId || table > (maxParamId - param) / 1000) {
            throw eckit::UserError("Cannot match parameter " + s, Here());
        }
        uint32_t pp = static_cast<uint32_t>(table * 1000 + param);

        // a bare number: no explicit table given
        if (pp < 1000 && n == &param) {
            const auto it = param2paramid_.find(pp);
            if (it != param2paramid_.end()) {
                return std::to_string(it->second);
            }
        }

        auto it = values_.find(pp);
        if (it == values_.end()) {
            it = defaultValues_.find(pp);
            if (it == defaultValues_.end()) {
                std::ostringstream ss;
                ss << "Cannot match parameter " << pp;
                throw eckit::UserError(ss.str(), Here());
            }
        }

        return std::to_string(pp);
    }

    std::string pp = eckit::StringTools::lower(s);

    // not numeric: check the aliases (shortnames) - we do not accept fuzzy matching in the list of params
    auto it = name2paramid_.find(pp);
    if (it == name2paramid_.end()) {
        it = defaultMapping_.find(pp);
        if (it == defaultMapping_.end()) {
            throw eckit::UserError("Cannot match parameter " + s, Here());
        }
    }
    return join(it->second);
}

void Rule::write(std::ofstream& out) const {

    metkit::mars::write8(out, matchers_.size());
    for (const auto& m : matchers_) {
        m.write(out);
    }
    metkit::mars::write16(out, values_.size());
    for (const auto& v : values_) {
        metkit::mars::write32(out, v);
    }
    metkit::mars::write16(out, name2paramid_.size());
    for (const auto& [name, ids] : name2paramid_) {
        metkit::mars::writeString(out, name);
        metkit::mars::write8(out, ids.size());
        for (const auto id : ids) {
            metkit::mars::write32(out, id);
        }
    }
    metkit::mars::write16(out, param2paramid_.size());
    for (const auto& [number, id] : param2paramid_) {
        metkit::mars::write16(
            out, static_cast<uint16_t>(number));  // 16 bits are enough since it is only storing 3 decimal digits
        metkit::mars::write32(out, id);
    }
}

void Rule::print(std::ostream& out) const {
    out << "matchers=[";
    std::string sep = "";
    for (const auto& m : matchers_) {
        out << sep << m;
        sep = ",";
    }
    out << "],values=[";
    sep = "";
    for (const auto& v : values_) {
        out << sep << v;
        sep = ",";
    }
    out << "],aliases=[";
    sep = "";
    for (const auto& [s, k] : name2paramid_) {
        out << sep << s << "->" << join(k);
        sep = ",";
    }
    out << "]";
    if (!param2paramid_.empty()) {
        out << ",bareIds=[";
        sep = "";
        for (const auto& [number, id] : param2paramid_) {
            out << sep << number << "->" << id;
            sep = ",";
        }
        out << "]";
    }
}

static std::vector<Rule>* rules = nullptr;

/// Like MARS, a param number given without a table (e.g. 246) that no table-128 param of this context has is
/// read from the only other table of the context holding that number (e.g. 246 at levtype=sfc is 228246).
/// When several other tables hold the number, table 228 takes precedence (e.g. 227 at levtype=sfc is 228227,
/// not 260227); any other ambiguity is left to the default lookup.
std::map<uint32_t, uint32_t> computeParam2ParamId(const std::unordered_set<uint32_t>& ids) {
    std::map<uint32_t, std::vector<uint32_t>> candidates;
    for (const auto id : ids) {
        const uint32_t table  = id / 1000;
        const uint32_t number = id % 1000;
        if (table != 0 && table != 128 && number != 0) {
            candidates[number].push_back(id);
        }
    }

    std::map<uint32_t, uint32_t> param2paramid;
    for (const auto& [number, paramids] : candidates) {
        if (ids.find(number) != ids.end()) {
            continue;
        }
        if (paramids.size() == 1) {
            param2paramid.emplace(number, paramids.front());
            continue;
        }
        const auto table228 = std::find(paramids.begin(), paramids.end(), 228000 + number);
        if (table228 != paramids.end()) {
            param2paramid.emplace(number, *table228);
        }
    }
    return param2paramid;
}

void Rule::init() {

    static bool metkitForceBinfileCreation = eckit::Resource<bool>("$METKIT_FORCE_BINFILE_CREATION", false);
    static bool metkitLegacyParamCheck =
        eckit::Resource<bool>("metkitLegacyParamCheck;$METKIT_LEGACY_PARAM_CHECK", false);
    static bool metkitRawParam = eckit::Resource<bool>("metkitRawParam;$METKIT_RAW_PARAM", false);

    local_mutex = new eckit::Mutex();
    rules       = new std::vector<Rule>();

    if (!metkitForceBinfileCreation && !metkitLegacyParamCheck && !metkitRawParam) {
        eckit::PathName paramBinFile = LibMetkit::paramsBinaryFile();
        if (paramBinFile.exists()) {
            metkit::mars::MMapFileReader file(paramBinFile.localPath());

            try {
                std::string header{file.readString(4)};
                uint16_t version = file.read16();

                LOG_DEBUG_LIB(LibMetkit) << "Reading parameter binary file header: " << header
                                         << " version: " << version << std::endl;

                if ("PARA" == header && version == LibMetkit::binaryFilesVersion()) {
                    // read defaultValues_
                    uint32_t numDefaultValues = file.read32();
                    for (uint32_t i = 0; i < numDefaultValues; i++) {
                        defaultValues_.insert(file.read32());
                    }
                    // read defaultMapping_
                    uint32_t numDefaultMappings = file.read32();
                    for (uint32_t i = 0; i < numDefaultMappings; i++) {
                        std::string key{file.readString()};
                        uint8_t numIds = file.read8();
                        std::vector<uint32_t> ids;
                        ids.reserve(numIds);
                        for (uint8_t k = 0; k < numIds; ++k) {
                            ids.push_back(file.read32());
                        }
                        defaultMapping_.emplace(std::move(key), std::move(ids));
                    }
                    // read rules
                    uint32_t numRules = file.read32();
                    rules->reserve(numRules);
                    for (uint32_t ruleIdx = 0; ruleIdx < numRules; ruleIdx++) {
                        rules->emplace_back(file);
                    }
                    if (!file.atEnd()) {  // the whole file must have been consumed, or the format does not match
                        std::ostringstream ss;
                        ss << "Error reading parameter binary file: " << paramBinFile << " - File not fully read";
                        throw eckit::SeriousBug(ss.str(), Here());
                    }
                    return;
                }

                eckit::Log::error() << "Incompatible version of parameter binary file '" << paramBinFile.asString()
                                    << "' - version expected: " << LibMetkit::binaryFilesVersion()
                                    << " found: " << version << " - using slow config file parsing" << std::endl;
            }
            catch (const std::exception& e) {
                defaultMapping_.clear();
                defaultValues_.clear();
                rules->clear();
                eckit::Log::error() << "Error reading parameter binary file '" << paramBinFile.asString()
                                    << "': " << e.what() << " - using slow config file parsing" << std::endl;
            }
        }
        else {
            eckit::Log::error() << "Parameter binary file '" << paramBinFile.asString()
                                << "' missing - using slow config file parsing" << std::endl;
        }
    }

    const eckit::Value rawIds = eckit::YAMLParser::decodeFile(LibMetkit::paramIDYamlFile());
    ASSERT(rawIds.isOrderedMap());
    auto keys = rawIds.keys();
    ParamIdAliases ids;
    ASSERT(keys.isList());
    for (size_t i = 0; i < keys.size(); ++i) {
        uint32_t id     = keys[i];
        auto rawAliases = rawIds[keys[i]];
        std::vector<std::string> aliases;
        for (size_t j = 0; j < rawAliases.size(); j++) {
            std::string alias = rawAliases[j];
            // add only shortnames - ignore 2nd alias (descriptions) and strings too long or containing blanks
            if (j != 1 && alias.size() < 20 && alias.find(" ") == std::string::npos) {
                aliases.push_back(alias);
            }
        }
        ids.emplace(id, aliases);
    }

    eckit::ValueMap merge;

    if (metkitLegacyParamCheck || (!metkitRawParam)) {
        eckit::Value r = eckit::YAMLParser::decodeFile(LibMetkit::paramYamlFile());
        ASSERT(r.isList());

        const eckit::Value rs = eckit::YAMLParser::decodeFile(LibMetkit::paramStaticYamlFile());
        ASSERT(rs.isList());

        // merge r and rs
        for (size_t i = 0; i < r.size(); ++i) {
            const eckit::Value& rule = r[i];

            if (!rule.isList()) {
                rule.dump(Log::error()) << std::endl;
            }
            ASSERT(rule.isList());
            ASSERT(rule.size() == 2);

            merge.emplace(rule[0], rule[1]);
        }

        for (size_t i = 0; i < rs.size(); ++i) {
            const eckit::Value& rule = rs[i];

            if (!rule.isList()) {
                rule.dump(Log::error()) << std::endl;
            }
            ASSERT(rule.isList());
            ASSERT(rule.size() == 2);

            auto it = merge.find(rule[0]);
            if (it == merge.end()) {
                merge.emplace(rule[0], rule[1]);
            }
            else {
                it->second += rule[1];
            }
        }
    }

    if (metkitLegacyParamCheck) {
        for (const auto& [matcher, values] : merge) {
            std::vector<uint32_t> vv;
            for (size_t i = 0; i < values.size(); ++i) {
                vv.push_back(static_cast<uint32_t>(std::stoul(std::string(values[i]))));
            }
            (*rules).push_back(Rule(matcher, ids, vv, computeParam2ParamId({vv.begin(), vv.end()})));
        }
        return;
    }

    Rule::setDefault(keys, ids);

    if (metkitRawParam) {
        // empty rule, to enable default
        (*rules).push_back(Rule(eckit::Value::makeMap(), ParamIdAliases{}));
        return;
    }

    std::set<std::string> shortnames;
    std::unordered_set<uint32_t> associatedIDs;

    const eckit::Value pc = eckit::YAMLParser::decodeFile(LibMetkit::shortnameContextYamlFile());
    ASSERT(pc.isList());

    for (size_t i = 0; i < pc.size(); i++) {
        shortnames.emplace(pc[i]);
    }

    for (size_t i = 0; i < keys.size(); i++) {
        auto el = rawIds.element(keys[i]);
        for (size_t j = 0; j < el.size(); j++) {
            if (shortnames.find(el[j]) != shortnames.end()) {
                associatedIDs.emplace(std::stoul(std::string(keys[i])));
            }
        }
    }

    for (const auto& [matcher, values] : merge) {
        std::vector<uint32_t> listIDs;

        // values to uint32_t, keeping their order
        std::vector<uint32_t> vv;
        for (size_t i = 0; i < values.size(); ++i) {
            vv.push_back(static_cast<uint32_t>(std::stoul(std::string(values[i]))));
        }

        // filter values based on associatedIDs (not unique shortname -> paramId mapping)
        for (const auto id : vv) {
            if (associatedIDs.find(id) != associatedIDs.end()) {
                listIDs.push_back(id);
            }
        }

        const std::map<uint32_t, uint32_t> param2paramid = computeParam2ParamId({vv.begin(), vv.end()});

        if (listIDs.size() > 0 || param2paramid.size() > 0) {
            (*rules).push_back(Rule{matcher, ids, listIDs, param2paramid});
        }
    }

    (*rules).push_back(Rule{eckit::Value::makeMap(), ParamIdAliases{}});

    if (metkitForceBinfileCreation && !metkitLegacyParamCheck && !metkitRawParam) {  // creating the binary file
        eckit::PathName paramBinFile = LibMetkit::paramsBinaryFile();
        if (!paramBinFile.exists()) {

            // serialise across processes: only one writer generates params.bin at a time
            eckit::FileLock lock(paramBinFile.asString() + ".lock");
            eckit::AutoLock<eckit::FileLock> locker(lock);

            if (!paramBinFile.exists()) {  // another process may have written it while we were waiting for the lock

                // write to a sibling temp file and rename, so readers never see a partial file
                auto tmpFile = eckit::PathName::unique(paramBinFile.asString());
                {
                    std::ofstream file{tmpFile.localPath(), std::ios::binary};

                    try {
                        file.exceptions(std::fstream::failbit | std::fstream::badbit | std::fstream::eofbit);

                        const char* header = "PARA";
                        file.write(header, 4);
                        metkit::mars::write16(file, LibMetkit::binaryFilesVersion());

                        metkit::mars::write32(file, Rule::defaultValues_.size());
                        for (auto v : defaultValues_) {
                            metkit::mars::write32(file, v);
                        }
                        metkit::mars::write32(file, Rule::defaultMapping_.size());
                        for (const auto& [name, ids] : defaultMapping_) {
                            metkit::mars::writeString(file, name);
                            metkit::mars::write8(file, ids.size());
                            for (auto v : ids) {
                                metkit::mars::write32(file, v);
                            }
                        }
                        metkit::mars::write32(file, rules->size());
                        for (const auto& r : *rules) {
                            r.write(file);
                        }
                        file.flush();
                        file.close();
                        eckit::PathName::rename(tmpFile, paramBinFile);
                    }
                    catch (const std::exception& e) {
                        std::ostringstream ss;
                        ss << "Error writing " << paramBinFile << ": " << e.what() << std::endl;
                        throw eckit::SeriousBug(ss.str(), Here());
                    }
                }
            }
        }
    }
}

}  // namespace

namespace metkit::mars {

//----------------------------------------------------------------------------------------------------------------------

TypeParam::TypeParam(const std::string& type, MarsKeyword key, const eckit::Value& val) : Type(type, key, val) {}
TypeParam::TypeParam(const std::string& type, MarsKeyword key, MMapFileReader& file) : Type(type, key, file) {}

void TypeParam::print(std::ostream& out) const {
    out << "TypeParam[name=" << name() << "]";
}

void TypeParam::pass2(MarsRequest& request) const {

    pthread_once(&once, initRules);

    const Rule* rule                = nullptr;
    std::vector<std::string> values = request.values(id_, true);

    if (values.size() == 1 && values[0] == "all") {
        return;
    }

    eckit::AutoLock<eckit::Mutex> lock(local_mutex);
    for (const auto& r : *rules) {
        if (!r.match(request)) {
            continue;
        }
        if (!rule) {
            rule = &r;
        }
    }

    if (!rule) {
        Log::warning() << "TypeParam: cannot find a context to expand 'param' in " << request << std::endl;

        if (firstRule()) {
            bool found = false;
            for (const auto& r : *rules) {
                if (r.match(request, true)) {
                    for (std::vector<std::string>::iterator j = values.begin(); j != values.end() && !rule; ++j) {
                        std::string& s = (*j);
                        try {
                            s    = r.lookupAlternatives(s);
                            rule = &r;
                            Log::warning() << "TypeParam: using 'first matching rule' option " << r << std::endl;
                        }
                        catch (...) {
                        }
                    }
                }
            }
        }
        if (!rule) {
            std::ostringstream oss;
            oss << "TypeParam: cannot find a context to expand 'param' in " << request;
            throw eckit::SeriousBug(oss.str());
        }
    }


    for (std::vector<std::string>::iterator j = values.begin(); j != values.end(); ++j) {
        std::string& s = (*j);
        try {
            s = rule->lookupAlternatives(s);
        }
        catch (...) {
            Log::error() << *rule << std::endl;
            throw;
        }
    }

    request.setValuesTyped(this, values);
}

bool TypeParam::expand(std::string&, const MarsRequest&) const {
    // Work done on pass2()
    return true;
}

static TypeBuilder<TypeParam> type("param");

//----------------------------------------------------------------------------------------------------------------------

}  // namespace metkit::mars
