/*
 * Copyright (C) 2026 Frank Mertens.
 *
 * Distribution and use is allowed under the terms of the Apache License version 2.0
 * (see CoreComponents/LICENSE-Apache-2.0).
 *
 */

#include <cc/IanaNames>

namespace cc {

const IanaNames::Record IanaNames::cipherSuites_[] =
{
    // TLS 1.3 Cipher Suites
    { "TLS_AES_128_GCM_SHA256", 0x1301 },
    { "TLS_AES_256_GCM_SHA384", 0x1302 },
    { "TLS_CHACHA20_POLY1305_SHA25", 0x1303 },

    // TLS 1.2 ECDHE ECDSA (AEAD)
    { "TLS_ECDHE_ECDSA_WITH_AES_128_GCM_SHA256", 0xC02B },
    { "TLS_ECDHE_ECDSA_WITH_AES_256_GCM_SHA384", 0xC02C },
    { "TLS_ECDHE_ECDSA_WITH_CHACHA20_POLY1305_SHA256", 0xCCA9 },

    // TLS 1.2 ECDHE RSA (AEAD)
    { "TLS_ECDHE_RSA_WITH_AES_128_GCM_SHA256", 0xC02F },
    { "TLS_ECDHE_RSA_WITH_AES_256_GCM_SHA384", 0xC030 },
    { "TLS_ECDHE_RSA_WITH_CHACHA20_POLY1305_SHA256", 0xCCA8 },

    // TLS 1.2 ECDHE PSK
    { "TLS_ECDHE_PSK_WITH_AES_128_CBC_SHA256", 0xC037 },
    { "TLS_ECDHE_PSK_WITH_CHACHA20_POLY1305_SHA256", 0xCCAC }
};


int IanaNames::idOfCipherSuite(const String &name)
{
    int id = 0;

    if (!name.read<int>(&id))
    {
        for (const Record &record: cipherSuites_) {
            if (record.name_ == name) {
                id = record.id_;
                break;
            }
        }
    }

    return id;
}

} // namespace
