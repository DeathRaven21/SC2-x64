#pragma once
#include "GSMConnectionAdapter.h"
#include "GSMConnection.h"
#include "gsmtrees_fixture.h"

namespace gsmtrees {
struct Peer final : Moho::INetConnection {
    U Address() const override { return 0; }
    unsigned short Port() const override { return 0; }
    float Latency() const override { return 0; }
    float LastReceiveAge() const override { return 0; }
    void Send(const Moho::CMessage&) override { Check(false); }
    void CloseSend() override {}
    std::string AddressString() const override { return {}; }
    void Disconnect() override { Check(false); }
    std::uint64_t SteamId() const override { return 0; }
};
} // namespace gsmtrees
