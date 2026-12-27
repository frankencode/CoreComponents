/*
 * Copyright (C) 2021-2026 Frank Mertens.
 *
 * Distribution and use is allowed under the terms of the Apache License version 2.0
 * (see CoreComponents/LICENSE-Apache-2.0).
 *
 */

#include <cc/TlsClientStream>
#include <cc/gnutls/TlsClientOptionsState>
#include <cc/gnutls/TlsStreamState>
#include <cassert>

namespace cc {

/** \internal
  * \brief GnuTLS client-side TLS stream
  */
struct TlsClientStream::State final: public TlsStream::State
{
    State(const Stream &stream, const TlsClientOptions &options):
        TlsStream::State{stream},
        options_{options}
    {
        gnutls::call(gnutls_init(&session_, GNUTLS_CLIENT));
        options_->establish(session_);

        if (options_.serverName() != "") {
            gnutls::call(
                gnutls_server_name_set(
                    session_, GNUTLS_NAME_DNS,
                    options_.serverName().chars(), options_.serverName().count()
                )
            );
        }

        initTransport();
    }

    void handshake()
    {
        while (true) {
            int ret = gnutls_handshake(session_);
            io_.checkError();
            if (ret == GNUTLS_E_SUCCESS) {
                established_ = true;
                break;
            }
            if (ret < 0) {
                if (gnutls_error_is_fatal(ret)) throw TlsError{ret};
                /* A non-fatal error (a warning alert, a missing extension)
                   does not abort the handshake; call again.
                */
            }
        }

        unsigned status = 0;
        const char *hostName = nullptr;
        if (options_.serverName() != "" && options_.serverName() != "127.0.0.1") {
            hostName = options_.serverName();
        }
        gnutls::call(gnutls_certificate_verify_peers3(session_, hostName, &status));
        if (status != 0) throw TlsCertificateError{status};
    }

    bool waitEstablished(int timeout) override
    {
        if (io_.stream_.waitEstablished(timeout)) {
            timeout_ = timeout;
            handshake();
            return true;
        }
        return false;
    }

    TlsClientOptions options_;
};

TlsClientStream::TlsClientStream(const Stream &stream, const TlsClientOptions &options):
    TlsStream{new State{stream, options}}
{}

TlsClientStream::State &TlsClientStream::me()
{
    return Object::me.as<State>();
}

} // namespace cc