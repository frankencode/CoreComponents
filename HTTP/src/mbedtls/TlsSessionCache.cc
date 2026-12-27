/*
 * Copyright (C) 2021-2026 Frank Mertens.
 *
 * Distribution and use is allowed under the terms of the Apache License version 2.0
 * (see CoreComponents/LICENSE-Apache-2.0).
 *
 */

#include <cc/mbedtls/TlsSessionCacheState>

namespace cc {

TlsSessionCache::TlsSessionCache(double refreshInterval):
    Object{new State{refreshInterval}}
{}

TlsSessionCache::State *TlsSessionCache::operator->()
{
    return &me();
}

TlsSessionCache::State &TlsSessionCache::me()
{
    return Object::me.as<State>();
}

} // namespace cc
