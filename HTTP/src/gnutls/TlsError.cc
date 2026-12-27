/*
 * Copyright (C) 2021 Frank Mertens.
 *
 * Distribution and use is allowed under the terms of the Apache License version 2.0
 * (see CoreComponents/LICENSE-Apache-2.0).
 *
 */

#include <cc/TlsError>
#include <cc/gnutls/common>
#include <cc/Format>
#include <gnutls/gnutls.h>

namespace cc {

TlsError::TlsError(int errorCode, const SocketAddress &peerAddress):
    errorCode_{errorCode},
    peerAddress_{peerAddress}
{}

String TlsError::message() const
{
    String s = gnutls::errorString(errorCode_);
    if (peerAddress_) return Format{} << peerAddress_ << ": " << s;
    return s;
}

} // namespace cc