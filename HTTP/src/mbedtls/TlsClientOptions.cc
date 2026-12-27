/*
 * Copyright (C) 2021-2026 Frank Mertens.
 *
 * Distribution and use is allowed under the terms of the Apache License version 2.0
 * (see CoreComponents/LICENSE-Apache-2.0).
 *
 */

#include <cc/mbedtls/TlsClientOptionsState>

namespace cc {

void TlsClientOptions::setServerName(const String &serverName)
{
    me().serverName_ = serverName;
}

void TlsClientOptions::setCredentials(const String &certPath, const String &keyPath)
{
    me().setCredentials(certPath, keyPath);
}

void TlsClientOptions::setTrustFilePath(const String &filePath)
{
    me().setTrustFilePath(filePath);
}

void TlsClientOptions::setCiphers(const List<Variant> &ciphers)
{
    me().setCiphers(ciphers);
}

void TlsClientOptions::setPsk(const Bytes &key, const Bytes &identifier)
{
    me().setPsk(key, identifier);
}

String TlsClientOptions::serverName() const
{
    return (Object::me) ? me().serverName_ : String{};
}

String TlsClientOptions::certPath() const
{
    return (Object::me) ? me().certPath_ : String{};
}

String TlsClientOptions::keyPath() const
{
    return (Object::me) ? me().keyPath_ : String{};
}

String TlsClientOptions::trustFilePath() const
{
    return (Object::me) ? me().trustFilePath_ : String{};
}

Bytes TlsClientOptions::pskKey() const
{
    return (Object::me) ? me().pskKey_ : Bytes{};
}

Bytes TlsClientOptions::pskIdentifier() const
{
    return (Object::me) ? me().pskIdentifier_ : Bytes{};
}

const TlsClientOptions::State &TlsClientOptions::me() const
{
    return Object::me.as<State>();
}

TlsClientOptions::State &TlsClientOptions::me()
{
    if (!Object::me) Object::me = new State;
    return Object::me.as<State>();
}

} // namespace cc
