/*
 * Copyright (C) 2021-2026 Frank Mertens.
 *
 * Distribution and use is allowed under the terms of the Apache License version 2.0
 * (see CoreComponents/LICENSE-Apache-2.0).
 *
 */

#include <cc/TlsServerStream>
#include <cc/TlsHelloContext>
#include <cc/mbedtls/TlsStreamState>
#include <cc/mbedtls/TlsServerOptionsState>
#include <cc/mbedtls/TlsSessionCacheState>
#include <cc/mbedtls/common>
#include <cassert>

namespace cc {

struct TlsServerStream::State final: public TlsStream::State
{
    State(const Stream &stream, const SocketAddress &peerAddress, const TlsServerOptions &options, const TlsSessionCache &sessionCache):
        TlsStream::State{stream},
        peerAddress_{peerAddress},
        options_{options},
        sessionCache_{sessionCache}
    {
        mbedtls_ssl_config_init(&config_);
        mbedtls_ssl_conf_endpoint(&config_, MBEDTLS_SSL_IS_SERVER);

        /* Resolve the service by SNI name during the handshake and apply that
           service's certificate. This replaces the GnuTLS
           post-client-hello hook; the callback runs on the same thread as the
           handshake, so the thread-local TlsHelloContext still works.
        */
        mbedtls_ssl_conf_sni(&config_, onServerName, this);

        options_->establish(config_, peerAddress_);

        /* Bind the session to its configuration. This must happen after the
           configuration (including the security policy) is complete, and
           before the transport is wired up; mbedtls_ssl_setup() allocates the
           per-handshake state that the handshake needs.
        */
        mbedtls::call(mbedtls_ssl_setup(&session_, &config_));

        initTransport();

        sessionCache_->prepareSessionResumption(config_);
    }

    ~State()
    {
        mbedtls_ssl_config_free(&config_);
    }

    void handshake(TlsServiceSelector &&serviceSelector, int timeout)
    {
        TlsHelloContext{}.init(peerAddress_, std::move(serviceSelector));
        timeout_ = timeout;

        while (true) {
            int ret = mbedtls_ssl_handshake(&session_);
            io_.checkError();
            if (ret == 0) {
                established_ = true;
                break;
            }
            if (mbedtls::IoContext::isRetry(ret)) continue;
            throw TlsError{ret, peerAddress_};
        }
    }

    /** \brief SNI callback: select the service for \a serverName and apply its certificate
      * \return 0 on success, a negative error code to abort the handshake
      */
    static int onServerName(void *context, mbedtls_ssl_context *ssl, const unsigned char *serverName, size_t serverNameCount)
    {
        String name { union_cast<const char *>(serverName), static_cast<long>(serverNameCount) };

        if (name.count() > 0 && name.at(name.count() - 1) == 0) {
            name.truncate(name.count() - 1);
        }

        if (name.count() == 0) return 0;

        TlsServerOptions tlsOptions = TlsHelloContext{}.selectService(name);
        if (!tlsOptions) return 0;

        if (tlsOptions->hasCredentials_) {
            int ret = mbedtls_ssl_set_hs_own_cert(ssl, &tlsOptions->ownCert_, &tlsOptions->ownKey_);
            if (ret != 0) return ret;
        }

        return 0;
    }

    SocketAddress peerAddress_;
    TlsServerOptions options_;
    TlsSessionCache sessionCache_;
    mbedtls_ssl_config config_;
};

TlsServerStream::TlsServerStream(const Stream &stream, const SocketAddress &peerAddress, const TlsServerOptions &options, const TlsSessionCache &sessionCache):
    TlsStream{new State{stream, peerAddress, options, sessionCache}}
{}

void TlsServerStream::handshake(TlsServiceSelector &&serviceSelector, int timeout)
{
    me().handshake(std::move(serviceSelector), timeout);
}

TlsServerStream::State &TlsServerStream::me()
{
    return Object::me.as<State>();
}

const TlsServerStream::State &TlsServerStream::me() const
{
    return Object::me.as<State>();
}

} // namespace cc
