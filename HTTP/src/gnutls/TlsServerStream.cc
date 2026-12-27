/*
 * Copyright (C) 2021-2026 Frank Mertens.
 *
 * Distribution and use is allowed under the terms of the Apache License version 2.0
 * (see CoreComponents/LICENSE-Apache-2.0).
 *
 */

#include <cc/TlsServerStream>
#include <cc/TlsHelloContext>
#include <cc/gnutls/TlsServerOptionsState>
#include <cc/gnutls/TlsSessionCacheState>
#include <cc/gnutls/TlsStreamState>
#include <cassert>

namespace cc {

/** \internal
  * \brief GnuTLS server-side TLS stream
  *
  * Resolves the service by server name in a post-client-hello hook and applies
  * that service's credentials to the session. The hook runs on the same thread
  * as the handshake, so the thread-local \ref cc::TlsHelloContext works.
  */
struct TlsServerStream::State final: public TlsStream::State
{
    State(const Stream &stream, const SocketAddress &peerAddress, const TlsServerOptions &options, const TlsSessionCache &sessionCache):
        TlsStream::State{stream},
        peerAddress_{peerAddress},
        options_{options},
        sessionCache_{sessionCache}
    {
        {
            gnutls::call(gnutls_init(&session_, GNUTLS_SERVER));
            gnutls::call(gnutls_set_default_priority(session_));
            options_->establish(session_, peerAddress);
        }

        gnutls_handshake_set_post_client_hello_function(session_, onClientHello);

        initTransport();

        sessionCache_->prepareSessionResumption(session_);
    }

    void handshake(TlsServiceSelector &&serviceSelector, int timeout)
    {
        TlsHelloContext{}.init(peerAddress_, std::move(serviceSelector));
        timeout_ = timeout;

        while (true) {
            int ret = gnutls_handshake(session_);
            io_.checkError();
            if (ret == GNUTLS_E_SUCCESS) {
                established_ = true;
                break;
            }
            if (ret < 0 && gnutls_error_is_fatal(ret)) throw TlsError{ret};
        }
    }

    /** \brief Post-client-hello hook: select the service for the requested
      * server name and apply its credentials to the session
      * \return 0 on success
      */
    static int onClientHello(gnutls_session_t session)
    {
        size_t size = 0;
        unsigned type = 0;
        int ret = gnutls_server_name_get(session, nullptr, &size, &type, 0);
        if (type != GNUTLS_NAME_DNS) return 0;
        assert(ret == GNUTLS_E_SHORT_MEMORY_BUFFER);

        String serverName = String::allocate(size);
        ret = gnutls_server_name_get(session, serverName, &size, &type, 0);
        if (ret != GNUTLS_E_SUCCESS) serverName = "";

        if (serverName.count() > 0) {
            if (serverName.at(serverName.count() - 1) == 0) {
                serverName.truncate(serverName.count() - 1);
            }
            TlsServerOptions tlsOptions = TlsHelloContext{}.selectService(serverName);
            if (tlsOptions) {
                tlsOptions->establish(session, TlsHelloContext{}.peerAddress());
            }
        }
        return 0;
    }

    SocketAddress peerAddress_;
    TlsServerOptions options_;
    TlsSessionCache sessionCache_;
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