/*
 * Copyright (C) 2021 Frank Mertens.
 *
 * Distribution and use is allowed under the terms of the Apache License version 2.0
 * (see CoreComponents/LICENSE-Apache-2.0).
 *
 */

#include <cc/TlsCertificateError>
#include <cc/gnutls/common>
#include <gnutls/gnutls.h>

namespace cc {

TlsCertificateError::TlsCertificateError(unsigned errorCode):
    errorCode_{errorCode}
{}

String TlsCertificateError::message() const
{
    /* GnuTLS renders the verification status itself.
    */
    String s;
    gnutls_datum_t datum { nullptr, 0 };
    if (
        gnutls_certificate_verification_status_print(
            errorCode_, GNUTLS_CRT_X509, &datum, 0
        ) == GNUTLS_E_SUCCESS
    ) {
        s = String{reinterpret_cast<const char *>(datum.data)};
        gnutls_free(datum.data);
    }
    return s;
}

} // namespace cc