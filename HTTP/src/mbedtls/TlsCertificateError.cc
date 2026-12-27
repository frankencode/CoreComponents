/*
 * Copyright (C) 2021-2026 Frank Mertens.
 *
 * Distribution and use is allowed under the terms of the Apache License version 2.0
 * (see CoreComponents/LICENSE-Apache-2.0).
 *
 */

#include <cc/TlsCertificateError>
#include <cc/Format>
#include <mbedtls/x509_crt.h>

namespace cc {

TlsCertificateError::TlsCertificateError(unsigned errorCode):
    errorCode_{errorCode}
{}

String TlsCertificateError::message() const
{
    static const struct { uint32_t flag; const char *name; } table[] =
    {
        { MBEDTLS_X509_BADCERT_EXPIRED,        "bad-crt-expired"                 },
        { MBEDTLS_X509_BADCERT_FUTURE,         "bad-crt-future"                  },
        { MBEDTLS_X509_BADCERT_REVOKED,        "bad-crt-revoked"                 },
        { MBEDTLS_X509_BADCERT_CN_MISMATCH,    "bad-crt-name-mismatch"           },
        { MBEDTLS_X509_BADCERT_NOT_TRUSTED,    "bad-crt-not-trusted"             },
        { MBEDTLS_X509_BADCERT_MISSING,        "bad-crt-missing"                 },
        { MBEDTLS_X509_BADCERT_SKIP_VERIFY,    "bad-crt-verify-skipped"          },
        { MBEDTLS_X509_BADCERT_KEY_USAGE,      "bad-crt-key-usage"               },
        { MBEDTLS_X509_BADCERT_EXT_KEY_USAGE,  "bad-crt-ext-key-usage"           },
        { MBEDTLS_X509_BADCERT_NS_CERT_TYPE,   "bad-crt-ns-cert-type"            },
        { MBEDTLS_X509_BADCERT_BAD_MD,         "bad-crt-bad-hash"                },
        { MBEDTLS_X509_BADCERT_BAD_PK,         "bad-crt-bad-signature-algorithm" },
        { MBEDTLS_X509_BADCERT_BAD_KEY,        "bad-crt-bad-key"                 },
        { MBEDTLS_X509_BADCRL_BAD_PK,          "bad-crl-bad-signature-algorithm" },
        { MBEDTLS_X509_BADCRL_NOT_TRUSTED,     "bad-crl-not-trusted"             },
        { MBEDTLS_X509_BADCRL_EXPIRED,         "bad-crl-expired"                 },
        { MBEDTLS_X509_BADCRL_FUTURE,          "bad-crl-future"                  },
        { MBEDTLS_X509_BADCRL_BAD_MD,          "bad-crl-bad-hash"                },
        { MBEDTLS_X509_BADCRL_BAD_KEY,         "bad-crl-bad-key"                 }
    };

    List<String> parts;
    for (const auto &entry: table) {
        if (errorCode_ & entry.flag) parts.append(entry.name);
    }
    if (parts.count() == 0) return "bad-crt-other";
    return Format{"Certificate verification failed (%%)"} << parts.join(", ");
}

} // namespace cc
