// SPDX-FileCopyrightText: 1996- European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0

// File MarsRequestHandle.cc
// Baudouin Raoult - (c) ECMWF Feb 12

#include "metkit/mars/MarsRequestHandle.h"

#include "eckit/types/Types.h"
#include "eckit/utils/StringTools.h"

#include "metkit/config/LibMetkit.h"
#include "metkit/mars/MarsLanguage.h"

namespace metkit::mars {

static eckit::Reanimator<MarsRequestHandle> marsRequestHandleReanimator;


const eckit::ReanimatorBase& MarsRequestHandle::reanimator() const {
    return marsRequestHandleReanimator;
}

const eckit::ClassSpec& MarsRequestHandle::classSpec() {
    static eckit::ClassSpec spec = {&eckit::DataHandle::classSpec(), "MarsRequestHandle"};
    return spec;
}


bool shortName(const std::string& prefix, const std::string& s) {
    if (prefix.size() > s.size())
        return false;
    return std::equal(prefix.begin(), prefix.end(), s.begin());
}

MarsRequestHandle::MarsRequestHandle(eckit::Stream& s) :
    eckit::DataHandle(s), request_(s), protocol_(eckit::Reanimator<BaseProtocol>::reanimate(s)), opened_(false) {}

MarsRequestHandle::MarsRequestHandle(const MarsRequest& request, BaseProtocol* protocol) :
    request_(request), protocol_(protocol), opened_(false) {
    LOG_DEBUG_LIB(LibMetkit) << "MarsRequestHandle::MarsRequestHandle: request: " << request
                             << " protocol: " << protocol << std::endl;
    ASSERT(protocol);
}

MarsRequestHandle::MarsRequestHandle(const metkit::mars::MarsRequest& request, const eckit::Configuration& database) :
    request_(request.verb()), protocol_(ProtocolFactory::build(database)), opened_(false) {

    for (const auto& p : request) {
        request_.values(p.name(), p.values());
    }
}

MarsRequestHandle::~MarsRequestHandle() {
    if (opened_) {
        close();
    }
}

const eckit::StringDict& MarsRequestHandle::stats() const {
    return protocol_->stats();
}

eckit::Length MarsRequestHandle::openForRead() {
    static const MarsVerb retrieve = MarsLanguage::verb("retrieve");
    static const MarsVerb stage    = MarsLanguage::verb("stage");
    static const MarsVerb list     = MarsLanguage::verb("list");
    static const MarsVerb get      = MarsLanguage::verb("get");

    eckit::Log::info() << "MarsRequestHandle::openForRead[" << request_ << "]" << std::endl;

    ASSERT(!opened_);
    opened_ = true;

    const auto v = request_.verb();
    ASSERT(v == retrieve || v == stage || v == list || v == get);

    return protocol_->retrieve(request_);
}

void MarsRequestHandle::openForWrite(const eckit::Length& size) {
    static const MarsVerb archive = MarsLanguage::verb("archive");

    eckit::Log::info() << "MarsRequestHandle::openForWrite[" << request_ << "]" << std::endl;

    ASSERT(!opened_);
    opened_ = true;

    ASSERT(request_.verb() == archive);
    protocol_->archive(request_, size);
}

void MarsRequestHandle::openForAppend(const eckit::Length&) {
    eckit::Log::info() << "MarsRequestHandle::openForAppend[" << request_ << "]" << std::endl;
    ASSERT(!opened_);
    opened_ = true;
    NOTIMP;
}

long MarsRequestHandle::read(void* buffer, long len) {
    ASSERT(opened_);
    try {
        return protocol_->read(buffer, len);
    }
    catch (eckit::Exception& e) {
        std::ostringstream oss;
        oss << "Exception " << e.what() << " caught in MarsRequestHandle::read(" << *protocol_ << ")";
        eckit::Log::error() << oss.str() << std::endl;
        throw RetryTransfer(oss.str());
    }
}

long MarsRequestHandle::write(const void* buffer, long len) {
    ASSERT(opened_);
    return protocol_->write(buffer, len);
}

void MarsRequestHandle::close() {
    eckit::Log::info() << "MarsRequestHandle::close[" << request_ << "]" << std::endl;
    opened_ = false;
    protocol_->cleanup();
}

void MarsRequestHandle::print(std::ostream& s) const {
    s << "MarsRequestHandle[" << *protocol_ << "," << request_ << "]";
}

void MarsRequestHandle::encode(eckit::Stream& s) const {
    eckit::DataHandle::encode(s);
    s << request_;
    s << *protocol_;
}

bool MarsRequestHandle::canSeek() const {
    return false;
}

}  // namespace metkit::mars
