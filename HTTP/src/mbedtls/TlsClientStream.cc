/*
 * Copyright (C) 2021-2026 Frank Mertens.
 *
 * Distribution and use is allowed under the terms of the Apache License version 2.0
 * (see CoreComponents/LICENSE-Apache-2.0).
 *
 */

#include <cc/TlsClientStream>
#include <cc/mbedtls/TlsClientOptionsState>
#include <cc/mbedtls/TlsStreamState>
#include <cc/mbedtls/common>
#include <cassert>

namespace cc {

struct TlsClientStream::State final: public TlsStream::State
{
    State(const Stream &stream, const TlsClientOptions &options):
        TlsStream::State{stream},
        options_{options}
    {
        mbedtls_ssl_config_init(&config_);
        mbedtls_ssl_conf_endpoint(&config_, MBEDTLS_SSL_IS_CLIENT); // returns void

        /* Apply the client credentials and the security policy first: these are
           all configuration changes, and mbedtls_ssl_setup() reads the config.
        */
        options_->establish(config_, session_);

        /* Bind the session to its configuration. mbedtls_ssl_setup() copies
           max_tls_version out of the config into the context and allocates the
           per-handshake state, so it must run after the configuration is
           complete and before the transport is wired up. Without it,
           mbedtls_ssl_handshake() fails immediately.
        */
        mbedtls::call(mbedtls_ssl_setup(&session_, &config_));

        initTransport();
    }

    ~State()
    {
        mbedtls_ssl_config_free(&config_);
    }

    void handshake()
    {
        while (true) {
            int ret = mbedtls_ssl_handshake(&session_);
            io_.checkError();
            if (ret == 0) {
                established_ = true;
                break;
            }
            if (mbedtls::IoContext::isRetry(ret)) continue;
            throw TlsError{ret};
        }

        uint32_t status = mbedtls_ssl_get_verify_result(&session_);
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
    mbedtls_ssl_config config_;
};

TlsClientStream::TlsClientStream(const Stream &stream, const TlsClientOptions &options):
    TlsStream{new State{stream, options}}
{}

TlsClientStream::State &TlsClientStream::me()
{
    return Object::me.as<State>();
}

} // namespace cc
