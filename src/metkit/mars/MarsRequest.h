// SPDX-FileCopyrightText: 1996- European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0

/// @author Manuel Fuentes
/// @author Baudouin Raoult
/// @author Tiago Quintino

/// @date Sep 96

#pragma once

#include <algorithm>
#include <array>
#include <cstddef>  // for size_t
#include <functional>
#include <iosfwd>
#include <iterator>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

#include "eckit/utils/Translator.h"
#include "eckit/value/Value.h"

#include "metkit/mars/MarsKeyword.h"
#include "metkit/mars/MarsVerb.h"
#include "metkit/mars/Parameter.h"

namespace eckit {
class MD5;
class Stream;
namespace message {
class Message;
}
}  // namespace eckit

struct metkit_marsrequest_t;

namespace metkit::mars {

class MarsLanguage;
class Type;

//----------------------------------------------------------------------------------------------------------------------

/// The data keywords (the axes of the datacube) of a request, with the verb that defines their types.
/// It is a part of MarsRequest, which holds the other keywords.
class MarsDataCube {
public:  // methods

    MarsDataCube(MarsVerb verb);

    MarsVerb verb() const;
    void verb(MarsVerb id);

    using iterator       = std::vector<Parameter>::iterator;
    using const_iterator = std::vector<Parameter>::const_iterator;

    std::vector<Parameter>::const_iterator begin() const { return data_.begin(); }
    std::vector<Parameter>::const_iterator end() const { return data_.end(); }

    size_t size() const { return data_.size(); }
    bool empty() const { return data_.empty(); }

    /// The number of fields the datacube refers to
    size_t count() const;

    const std::vector<std::string>& get(MarsKeyword key) const;
    void set(MarsKeyword key, const std::vector<std::string>& value);
    void set(MarsKeyword key, std::vector<std::string>&& value);
    void unset(MarsKeyword key);
    bool has(MarsKeyword key) const;
    void merge(const MarsDataCube& other);

private:  // members

    friend class MarsRequest;

    // each verb can have a different set of types, potentially with a different behaviour
    // e.g. retrieve requires a single levtype while list can accept multiple ones
    MarsVerb verb_;
    std::optional<std::reference_wrapper<const MarsLanguage>> lang_ = std::nullopt;

    std::vector<Parameter> data_;
};

//----------------------------------------------------------------------------------------------------------------------

/// Random access iterator over the parameters of a request in category order, skipping absent categories
/// (each category in the order its parameters were added).
/// @tparam Const if true, the parameters are const
template <bool Const>
class BasicParameterIterator {
    template <typename T>
    using Maybe = std::conditional_t<Const, const T, T>;

    using Containers = std::array<Maybe<std::vector<Parameter>>*, 5>;

public:  // types

    using iterator_category = std::random_access_iterator_tag;
    using value_type        = Parameter;
    using difference_type   = std::ptrdiff_t;
    using pointer           = Maybe<value_type>*;
    using reference         = Maybe<value_type>&;

public:  // methods

    BasicParameterIterator() = default;

    /// @param end if true, the iterator is the one past the last parameter
    BasicParameterIterator(Maybe<std::vector<Parameter>>& data, Maybe<std::array<std::vector<Parameter>, 4>>& other,
                           bool end = false) {
        containers_[0] = &data;
        for (size_t cat = 0; cat < other.size(); ++cat) {
            containers_[cat + 1] = &other[cat];
        }
        if (end) {
            for (auto* container : containers_) {
                index_ += container ? container->size() : 0;
            }
        }
    }

    /// Conversion from the non-const to the const iterator
    template <bool C = Const, typename = std::enable_if_t<C>>
    BasicParameterIterator(const BasicParameterIterator<false>& other) : index_(other.index_) {
        std::copy(other.containers_.begin(), other.containers_.end(), containers_.begin());
    }

    reference operator*() const { return at(index_); }
    pointer operator->() const { return &at(index_); }
    reference operator[](difference_type n) const { return at(index_ + n); }

    BasicParameterIterator& operator++() { return *this += 1; }
    BasicParameterIterator& operator--() { return *this -= 1; }
    BasicParameterIterator operator++(int) { return std::exchange(*this, *this + 1); }
    BasicParameterIterator operator--(int) { return std::exchange(*this, *this - 1); }

    BasicParameterIterator& operator+=(difference_type n) {
        index_ += n;
        return *this;
    }
    BasicParameterIterator& operator-=(difference_type n) { return *this += -n; }

    friend BasicParameterIterator operator+(BasicParameterIterator it, difference_type n) { return it += n; }
    friend BasicParameterIterator operator+(difference_type n, BasicParameterIterator it) { return it += n; }
    friend BasicParameterIterator operator-(BasicParameterIterator it, difference_type n) { return it -= n; }
    friend difference_type operator-(const BasicParameterIterator& a, const BasicParameterIterator& b) {
        return static_cast<difference_type>(a.index_) - static_cast<difference_type>(b.index_);
    }

    bool operator==(const BasicParameterIterator& other) const { return index_ == other.index_; }
    bool operator!=(const BasicParameterIterator& other) const { return index_ != other.index_; }
    bool operator<(const BasicParameterIterator& other) const { return index_ < other.index_; }
    bool operator>(const BasicParameterIterator& other) const { return index_ > other.index_; }
    bool operator<=(const BasicParameterIterator& other) const { return index_ <= other.index_; }
    bool operator>=(const BasicParameterIterator& other) const { return index_ >= other.index_; }

private:  // methods

    /// @param i position in the concatenation of the containers
    reference at(size_t i) const {
        for (auto* container : containers_) {
            if (container && i < container->size()) {
                return (*container)[i];
            }
            i -= container ? container->size() : 0;
        }
        throw eckit::SeriousBug("ParameterIterator index out of range", Here());
    }

private:  // members

    friend class BasicParameterIterator<!Const>;

    Containers containers_{};
    size_t index_ = 0;
};

using ParameterIterator      = BasicParameterIterator<false>;
using ConstParameterIterator = BasicParameterIterator<true>;

//----------------------------------------------------------------------------------------------------------------------

/// A MARS request: a verb and a list of parameters (keywords and their values).
///
/// The parameters are held in three containers: the ones whose type is of category Data, the ones of category
/// PostProc, and the others (including the untyped ones). The axes (the keywords from 1 to
/// MarsLanguage::maxDataKeyword() - 1) are always held with the data ones, typed or not. parameters() iterates over
/// the containers in that order, and in the order the parameters were added within each one.
///
/// The parameters of a request that was just parsed or created are untyped. The expansion (see MarsLanguage and
/// MarsExpansion) produces requests whose parameters are typed.
///
/// Keywords can be given by name or by id (see MarsLanguage::keyword()). The id is faster for typed parameters, which
/// know theirs. Names of registered keywords are case insensitive, custom names are compared as they are.
///
/// @note Pointers and references returned by find() and values() (and the ones to the parameters) are valid until the
/// request is modified (a value set, a parameter added or removed), or destroyed.
class MarsRequest {
public:  // methods

    using iterator       = ParameterIterator;
    using const_iterator = ConstParameterIterator;

    /// @note Modifying a parameter through an iterator bypasses the checks of the request: use values() to add,
    /// remove or rename one.
    ParameterIterator begin() { return ParameterIterator(cube_.data_, params_); }
    ParameterIterator end() { return ParameterIterator(cube_.data_, params_, true); }
    ConstParameterIterator begin() const { return ConstParameterIterator(cube_.data_, params_); }
    ConstParameterIterator end() const { return ConstParameterIterator(cube_.data_, params_, true); }
    ConstParameterIterator cbegin() const { return begin(); }
    ConstParameterIterator cend() const { return end(); }

    size_t size() const;
    bool empty() const { return size() == 0; }

    /// The number of fields the request refers to
    size_t count() const { return cube_.count(); }

    MarsRequest();
    explicit MarsRequest(MarsVerb verb);
    explicit MarsRequest(const std::string& verb);
    MarsRequest(const std::string& verb, const std::map<std::string, std::string>& vals);
    MarsRequest(const std::string&, const std::map<std::string, std::vector<std::string>>&);
    MarsRequest(const std::string& verb, const eckit::Value& vals);
    MarsRequest(const eckit::message::Message& message);

    /// @param validate if true, every parameter is checked against the language of the verb and typed
    /// @param lowercase if true, the verb and the names of the parameters are converted to lowercase
    explicit MarsRequest(eckit::Stream& s, bool validate = false);

    MarsRequest(const MarsRequest& request)              = default;
    MarsRequest(MarsRequest&& other) noexcept            = default;
    MarsRequest& operator=(const MarsRequest& other)     = default;
    MarsRequest& operator=(MarsRequest&& other) noexcept = default;

    ~MarsRequest() noexcept = default;

    const std::string& operator[](const std::string&) const;

    MarsVerb verb() const;
    const std::string& verbStr() const { return verbName_; }

    void verb(MarsVerb id);
    void verb(const std::string& name);

    /// @return the number of values of the parameter (0 if absent), whether or not its type is flattened: e.g. 2 for
    /// grid=0.1/0.1. It is not the number of requests the parameter expands to (see Parameter::count()).
    size_t countValues(MarsKeyword key) const;
    size_t countValues(const std::string& name) const;

    bool has(MarsKeyword key) const;
    bool has(const std::string& name) const;

    template <class T>
    size_t getValues(MarsKeyword, std::vector<T>& v, bool emptyOk = false) const;
    template <class T>
    size_t getValues(const std::string& name, std::vector<T>& v, bool emptyOk = false) const;

    // getters
    // Returns reference to values or nullopt if not found
    std::optional<std::reference_wrapper<const std::vector<std::string>>> get(const std::string& keyword) const;

    /// @throws UserError if there is no such parameter, unless @p emptyOk
    const std::vector<std::string>& values(MarsKeyword key, bool emptyOk = false) const;
    const std::vector<std::string>& values(const std::string& name, bool emptyOk = false) const;

    std::vector<std::string> params() const;

    /// @deprecated use params()
    void getParams(std::vector<std::string>& p) const { p = params(); }

    [[deprecated("iterate directly over the MarsRequest")]]
    MarsRequest& parameters() const {
        return *const_cast<MarsRequest*>(this);
    }

    template <class T>
    void setValue(MarsKeyword key, const T& value);
    template <class T>
    void setValue(const std::string& name, const T& value);

    // setters
    // They set the values of the parameter, which is created (untyped) if needed
    void values(MarsKeyword key, const std::vector<std::string>& v);
    void values(const std::string& name, const std::vector<std::string>& v);
    void values(MarsKeyword key, std::vector<std::string>&& v);
    void values(const std::string& name, std::vector<std::string>&& v);

    void unsetValues(const std::string& name) { erase(name); }

    void erase(MarsKeyword key);
    void erase(const std::string& name);

    /// Splits a MARS request into multiple requests along the indicated keys
    std::vector<MarsRequest> split(const std::vector<std::string>& keys) const;

    /// Merges one MarsRequest into another
    // parameters existing in the other request but not present in the current request will be ignored
    void merge(const MarsRequest& other);

    /// Create a new MarsRequest from this one with only the given set of keys
    MarsRequest subset(const std::set<std::string>&) const;

    void json(eckit::JSON&, bool array = false) const;

    void md5(eckit::MD5&) const;

    void dump(std::ostream& s, const char* cr = "\n", const char* tab = "\t", bool verb = true) const;

    [[deprecated("use setValuesTyped overload accepting Type reference")]]
    void setValuesTyped(const Type* type, const std::vector<std::string>& values);
    void setValuesTyped(const Type& type, const std::vector<std::string>& values);

    bool filter(const MarsRequest& filter);
    bool matches(const MarsRequest& other) const;

    bool operator<(const MarsRequest& other) const;

    const MarsDataCube& data() const { return cube_; }
    /// Returns the parameters in a category, or an empty vector if the category is absent.
    const std::vector<Parameter>& params(Category c) const;
    [[deprecated("extract is deprecated, use data() or postproc() instead")]]
    MarsRequest extract(const std::string& category) const;
    MarsRequest expandAlternatives() const;

    // void erase(const std::string& param);

    std::string asString() const;

    const Parameter* find(MarsKeyword key) const;
    const Parameter* find(const std::string& name) const;

public:  // static methods

    static MarsRequest parse(const std::string& s, bool strict = false);
    static std::vector<MarsRequest> parse(std::istream&, bool strict = false);

    /// Implementation in api/metkit_c.cc
    static const MarsRequest& fromOpaque(const metkit_marsrequest_t* request);

private:  // methods

    void print(std::ostream& s) const;
    void encode(eckit::Stream& s) const;

    /// Where a parameter is held: the container (0 data, 1 postproc, 2 other) and the index in it
    struct Position {
        Category category = Category::Unknown;
        size_t index      = 0;
        explicit operator bool() const { return category != Category::Unknown; }
    };

    /// @return the position of the parameter, or a false Position if there is no such parameter
    Position locate(MarsKeyword key) const;
    Position locate(const std::string& name) const;

    std::vector<Parameter>& params(Category c);

    /// Adds the parameter to the container that corresponds to its keyword @p key (0 if not registered) and type
    void add(Parameter&& p);

    // -- Class members

    static eckit::ClassSpec classSpec_;
    static eckit::Reanimator<MarsRequest> reanimator_;

    friend std::ostream& operator<<(std::ostream& s, const MarsRequest& r) {
        r.print(s);
        return s;
    }

    friend eckit::JSON& operator<<(eckit::JSON& s, const MarsRequest& r) {
        r.json(s);
        return s;
    }

    friend eckit::Stream& operator<<(eckit::Stream& s, const MarsRequest& r) {
        r.encode(s);
        return s;
    }

private:  // members

    MarsDataCube cube_;  // the data keywords, and the verb that defines their types
    std::string verbName_;
    std::array<std::vector<Parameter>, 4> params_;
};

template <class T>
size_t MarsRequest::getValues(MarsKeyword key, std::vector<T>& values, bool emptyOk) const {

    eckit::Translator<std::string, T> t;

    const auto& vv = this->values(key, emptyOk);

    values.clear();
    values.reserve(vv.size());

    for (const auto& v : vv) {
        values.push_back(t(v));
    }

    return values.size();
}
template <class T>
size_t MarsRequest::getValues(const std::string& name, std::vector<T>& val, bool emptyOk) const {

    eckit::Translator<std::string, T> t;

    const auto& vv = values(name, emptyOk);

    val.clear();
    val.reserve(vv.size());

    for (const auto& v : vv) {
        val.push_back(t(v));
    }

    return val.size();
}

template <class T>
void MarsRequest::setValue(MarsKeyword key, const T& value) {
    eckit::Translator<T, std::string> t;
    values(key, std::vector<std::string>{t(value)});
}
template <class T>
void MarsRequest::setValue(const std::string& name, const T& value) {
    eckit::Translator<T, std::string> t;
    values(name, std::vector<std::string>{t(value)});
}

//----------------------------------------------------------------------------------------------------------------------

}  // namespace metkit::mars
