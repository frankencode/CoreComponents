/*
 * Copyright (C) 2021-2026 Frank Mertens.
 *
 * Distribution and use is allowed under the terms of the Apache License version 2.0
 * (see CoreComponents/LICENSE-Apache-2.0).
 *
 */

#include <cc/mbedtls/common>
#include <cc/IanaNames>
#include <cc/Format>
#include <cc/exceptions>

namespace cc::mbedtls {

String errorString(int errorCode)
{
    String buffer = String::allocate(127);
    mbedtls_strerror(errorCode, buffer.chars(), buffer.count());
    return buffer;
}

/** \name Security policy
  *
  * The port defaults to TLS 1.3 while still supporting TLS 1.2 as a fallback,
  * and uses an explicit strong ciphersuite/curve/signature list rather than
  * the broader Mbed TLS default. See the port plan.
  */
///@{

/** \brief TLS ciphersuites offered by both client and server, in order of preference
  *
  * TLS 1.3 suites are auth-agnostic, so the RSA/ECDSA distinction only
  * matters for the TLS 1.2 fallback suites. X25519 is excluded from the group
  * list below; no pure-PSK (non-forward-secret) suite is offered.
  */
const int *ciphersuites()
{
    static const int suites[] = {
        // TLS 1.3 (preferred; AEAD only, auth-agnostic):
        MBEDTLS_TLS1_3_AES_256_GCM_SHA384,
        MBEDTLS_TLS1_3_AES_128_GCM_SHA256,
        MBEDTLS_TLS1_3_CHACHA20_POLY1305_SHA256,
        // TLS 1.2 ECDHE ECDSA (AEAD):
        MBEDTLS_TLS_ECDHE_ECDSA_WITH_AES_256_GCM_SHA384,
        MBEDTLS_TLS_ECDHE_ECDSA_WITH_AES_128_GCM_SHA256,
        MBEDTLS_TLS_ECDHE_ECDSA_WITH_CHACHA20_POLY1305_SHA256,
        // TLS 1.2 ECDHE RSA (AEAD):
        MBEDTLS_TLS_ECDHE_RSA_WITH_AES_256_GCM_SHA384,
        MBEDTLS_TLS_ECDHE_RSA_WITH_AES_128_GCM_SHA256,
        MBEDTLS_TLS_ECDHE_RSA_WITH_CHACHA20_POLY1305_SHA256,
        // TLS 1.2 ECDHE PSK (for PSK peers that do not support TLS 1.3):
        MBEDTLS_TLS_ECDHE_PSK_WITH_AES_128_CBC_SHA256,
        MBEDTLS_TLS_ECDHE_PSK_WITH_CHACHA20_POLY1305_SHA256,
        0
    };
    return suites;
}

/** \brief Elliptic curves offered by both client and server, ordered by decreasing preference
  *
  * X25519 is deliberately excluded. \c MBEDTLS_SSL_IANA_TLS_GROUP_NONE
  * terminates the list, as \c mbedtls_ssl_conf_groups() requires.
  */
const uint16_t *groups()
{
    static const uint16_t list[] = {
        MBEDTLS_SSL_IANA_TLS_GROUP_SECP521R1,
        MBEDTLS_SSL_IANA_TLS_GROUP_BP512R1,
        MBEDTLS_SSL_IANA_TLS_GROUP_SECP384R1,
        MBEDTLS_SSL_IANA_TLS_GROUP_SECP256R1,
        MBEDTLS_SSL_IANA_TLS_GROUP_SECP256K1,
        MBEDTLS_SSL_IANA_TLS_GROUP_NONE
    };
    return list;
}

/** \brief Signature algorithms offered for TLS 1.3 key exchange and TLS 1.2 key exchange
  *
  * RSA is listed alongside ECDSA so that RSA-based server certificates work
  * with TLS 1.3; RSASSA-PSS is preferred over PKCS#1 v1.5.
  * \c MBEDTLS_TLS1_3_SIG_NONE terminates the list.
  */
const uint16_t *signatureAlgorithms()
{
    static const uint16_t list[] = {
        MBEDTLS_TLS1_3_SIG_ECDSA_SECP256R1_SHA256,
        MBEDTLS_TLS1_3_SIG_ECDSA_SECP384R1_SHA384,
        MBEDTLS_TLS1_3_SIG_ECDSA_SECP521R1_SHA512,
        MBEDTLS_TLS1_3_SIG_RSA_PSS_RSAE_SHA256,
        MBEDTLS_TLS1_3_SIG_RSA_PSS_RSAE_SHA384,
        MBEDTLS_TLS1_3_SIG_RSA_PSS_RSAE_SHA512,
        MBEDTLS_TLS1_3_SIG_RSA_PKCS1_SHA256,
        MBEDTLS_TLS1_3_SIG_RSA_PKCS1_SHA384,
        MBEDTLS_TLS1_3_SIG_RSA_PKCS1_SHA512,
        MBEDTLS_TLS1_3_SIG_NONE
    };
    return list;
}

/** \brief %Return the TLS 1.3 key exchange modes for \a pskConfigured
  *
  * \c EPHEMERAL is always offered; \c PSK_EPHEMERAL is added whenever a
  * pre-shared key is configured, so that a PSK can negotiate TLS 1.3 with
  * forward secrecy. Pure \c PSK (no forward secrecy) is deliberately not
  * enabled.
  */
int tls13KeyExchangeModes(bool pskConfigured)
{
    int kexModes = MBEDTLS_SSL_TLS1_3_KEY_EXCHANGE_MODE_EPHEMERAL;
    if (pskConfigured) {
        kexModes |= MBEDTLS_SSL_TLS1_3_KEY_EXCHANGE_MODE_PSK_EPHEMERAL;
    }
    return kexModes;
}

Array<int> readCiphers(const List<Variant> &ciphers)
{
    Array<int> ids;
    ids.resize(ciphers.count() + 1);
    long target = 0;
    for (const Variant &item: ciphers) {
        int cipherId = 0;
        if (item.is<long>()) cipherId = item.to<long>();
        else if (item.is<String>()) cipherId = IanaNames::idOfCipherSuite(item.to<String>());
        if (cipherId == 0) {
            throw UsageError{Format{"Unsupport cipher suite: \"%%\""} << item};
        }
        ids[target++] = cipherId;
    }
    ids[target++] = 0;
    return ids;
}

void configureSecurityPolicy(mbedtls_ssl_config &conf, bool pskConfigured, Array<int> ciphers)
{
    /* mbedtls_ssl_config_init() zeroes the whole config, which leaves
       cert_profile NULL, and mbedtls_x509_crt_verify_with_profile() rejects a
       NULL profile with MBEDTLS_ERR_X509_BAD_INPUT_DATA ("X509 - Input
       invalid"). mbedtls_ssl_conf_preset() would normally set this, but the
       port configures the version/ciphersuite lists explicitly, so the
       profile has to be set here. This is the same default profile that
       mbedtls_ssl_conf_preset(MBEDTLS_SSL_PRESET_DEFAULT) installs.
    */
    mbedtls_ssl_conf_cert_profile(&conf, &mbedtls_x509_crt_profile_default);

    if (ciphers.count() > 1)
        mbedtls_ssl_conf_ciphersuites(&conf, ciphers.items());
    else
        mbedtls_ssl_conf_ciphersuites(&conf, ciphersuites());

    mbedtls_ssl_conf_groups(&conf, groups());
    mbedtls_ssl_conf_sig_algs(&conf, signatureAlgorithms());

    mbedtls_ssl_conf_min_tls_version(&conf, MBEDTLS_SSL_VERSION_TLS1_2);
    mbedtls_ssl_conf_max_tls_version(&conf, MBEDTLS_SSL_VERSION_TLS1_3);

    mbedtls_ssl_conf_tls13_key_exchange_modes(&conf, tls13KeyExchangeModes(pskConfigured));
}

int IoContext::send(void *ctx, const unsigned char *buffer, size_t length)
{
    IoContext &io = *static_cast<IoContext *>(ctx);
    try {
        io.scratch_.wrapAround(const_cast<unsigned char *>(buffer), static_cast<long>(length));
        io.stream_.write(io.scratch_);
        return static_cast<int>(length);
    }
    catch (SystemError &error) {
        io.errorCode_ = error.errorCode();
        return -1;
    }
    catch (...) {
        io.errorCode_ = EIO;
        return -1;
    }
}

int IoContext::recv(void *ctx, unsigned char *buffer, size_t length)
{
    IoContext &io = *static_cast<IoContext *>(ctx);
    try {
        io.scratch_.wrapAround(buffer, static_cast<long>(length));
        long n = io.stream_.read(&io.scratch_);
        if (n == 0) return MBEDTLS_ERR_SSL_CONN_EOF;
        return static_cast<int>(n);
    }
    catch (SystemError &error) {
        io.errorCode_ = error.errorCode();
        return -1;
    }
    catch (...) {
        io.errorCode_ = EIO;
        return -1;
    }
}

///@}

struct Init
{
    Init()
    {
        int ret = psa_crypto_init();
        if (ret != 0) throw TlsError{ret};
    }
};

namespace { Init init; }

} // namespace cc::mbedtls
