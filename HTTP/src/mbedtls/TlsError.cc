/*
 * Copyright (C) 2021 Frank Mertens.
 *
 * Distribution and use is allowed under the terms of the Apache License version 2.0
 * (see CoreComponents/LICENSE-Apache-2.0).
 *
 */

#include <cc/TlsError>
#include <cc/mbedtls/common>
#include <cc/Format>

namespace cc {

TlsError::TlsError(int errorCode, const SocketAddress &peerAddress):
    errorCode_{errorCode},
    peerAddress_{peerAddress}
{}

String TlsError::message() const
{
    // NOTE: This used to report a GnuTLS error *name* via
    // gnutls_strerror_name(). Mbed TLS has no such function; mbedtls_strerror
    // renders a human-readable string instead.
    String s = mbedtls::errorString(errorCode_);
    if (peerAddress_) return Format{} << peerAddress_ << ": " << s;
    return s;
}

} // namespace cc
