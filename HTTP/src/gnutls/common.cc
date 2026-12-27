/*
 * Copyright (C) 2021-2026 Frank Mertens.
 *
 * Distribution and use is allowed under the terms of the Apache License version 2.0
 * (see CoreComponents/LICENSE-Apache-2.0).
 *
 */

#include <cc/gnutls/common>
#include <cc/IanaNames>
#include <cc/Format>
#include <cc/exceptions>
#include <cstdlib>
#include <cstring>

namespace cc::gnutls {

String errorString(int errorCode)
{
    const char *s = gnutls_strerror_name(errorCode);
    return (s) ? String{s} : String{Format{"gnutls error %%"} << errorCode};
}

/*
 * Cipher selection
 *
 * A GnuTLS priority string selects suites by their *components* -- key
 * exchange, cipher and MAC -- and offers no way to name a suite: the parser
 * (lib/priority.c, gnutls_priority_init()) recognises only the token families
 * VERS-, CIPHER-, MAC-, KX-, GROUP-, SIGN- and CTYPE-, plus the level
 * keywords, and falls through to GNUTLS_E_INVALID_REQUEST for anything else.
 * Neither the IANA name ("TLS_AES_256_GCM_SHA384") nor the numeric ID
 * (0x1302) is accepted; both were verified to be rejected with
 * GNUTLS_E_INVALID_REQUEST against 3.8.14.
 *
 * A configured suite is therefore translated into the component tokens it is
 * made of. The spellings come from the tables in the GnuTLS source:
 * lib/algorithms/kx.c ("ECDHE-RSA"), lib/algorithms/ciphers.c
 * ("AES-256-GCM") and lib/algorithms/mac.c ("SHA384", "AEAD" -- the MAC names
 * carry no dash).
 */

/** \brief Component tokens of one IANA cipher suite
  */
struct CipherComponents
{
    const char *kx; ///< +KX- token, or 0 when the suite has no key exchange (TLS 1.3)
    const char *cipher; ///< +CIPHER- token
    const char *mac; ///< +MAC- token
};

/** \brief Look up the component tokens of IANA suite \a cipherId
  * \return %Null when the suite is not known
  */
const CipherComponents *cipherComponentsOf(int cipherId)
{
    static const struct { int id; CipherComponents components; } table[] =
    {
        /* TLS 1.3 (preferred; AEAD only, no key exchange of its own) */
        { 0x1301, { 0, "AES-128-GCM",          "SHA256" } },
        { 0x1302, { 0, "AES-256-GCM",          "SHA384" } },
        { 0x1303, { 0, "CHACHA20-POLY1305",    "AEAD"   } },

        /* TLS 1.2 ECDHE ECDSA (AEAD) */
        { 0xC02B, { "ECDHE-ECDSA", "AES-128-GCM",       "AEAD" } },
        { 0xC02C, { "ECDHE-ECDSA", "AES-256-GCM",       "AEAD" } },
        { 0xCCA9, { "ECDHE-ECDSA", "CHACHA20-POLY1305", "AEAD" } },

        /* TLS 1.2 ECDHE RSA (AEAD) */
        { 0xC02F, { "ECDHE-RSA", "AES-128-GCM",       "AEAD" } },
        { 0xC030, { "ECDHE-RSA", "AES-256-GCM",       "AEAD" } },
        { 0xCCA8, { "ECDHE-RSA", "CHACHA20-POLY1305", "AEAD" } },

        /* TLS 1.2 ECDHE PSK, for PSK peers that do not support TLS 1.3 */
        { 0xC037, { "ECDHE-PSK", "AES-128-CBC", "SHA256" } },
        { 0xCCAC, { "ECDHE-PSK", "CHACHA20-POLY1305", "AEAD" } }
    };

    for (const auto &entry: table) {
        if (entry.id == cipherId) return &entry.components;
    }
    return nullptr;
}

String readCiphers(const List<Variant> &ciphers)
{
    List<String> tokens;
    for (const Variant &item: ciphers) {
        int cipherId = 0;
        if (item.is<long>()) cipherId = item.to<long>();
        else if (item.is<String>()) cipherId = IanaNames::idOfCipherSuite(item.to<String>());
        if (cipherId == 0) {
            throw UsageError{Format{"Unsupport cipher suite: \"%%\""} << item};
        }
        const CipherComponents *c = cipherComponentsOf(cipherId);
        if (!c) {
            throw UsageError{Format{"Unsupport cipher suite: \"%%\""} << item};
        }
        if (c->kx) tokens.append(String{"+KX-"} + c->kx);
        tokens.append(String{"+CIPHER-"} + c->cipher);
        tokens.append(String{"+MAC-"} + c->mac);
    }
    if (tokens.count() == 0) return String{};

    /* Anchor on NORMAL: GnuTLS rejects a string that leaves no protocol
       version or certificate type set ("No or insufficient priorities were
       set", verified), and a bare component list would also lose the default
       signature algorithms and groups. The explicit tokens therefore
       *restrict* NORMAL instead of replacing it.
    */
    return String{"NORMAL:"} + tokens.join(":");
}

ssize_t IoContext::pull(gnutls_transport_ptr_t context, void *data, size_t size)
{
    IoContext &io = *static_cast<IoContext *>(context);
    try {
        io.scratch_.wrapAround(data, static_cast<long>(size));
        return io.stream_.read(&io.scratch_);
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

ssize_t IoContext::pushVector(gnutls_transport_ptr_t context, const giovec_t *iov, int iovCount)
{
    IoContext &io = *static_cast<IoContext *>(context);
    try {
        io.stream_.write(iov, iovCount);
        ssize_t n = 0;
        for (int i = 0; i < iovCount; ++i) {
            n += iov[i].iov_len;
        }
        return n;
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

struct Init
{
    Init()
    {
        int ret = gnutls_global_init();
        if (ret < 0) throw TlsError{ret};
    }
};

namespace { Init init; }

} // namespace cc::gnutls