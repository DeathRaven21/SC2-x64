#pragma once
#include "LanConnObject.h"
#include "gpg/Log.h"
#include "lanprovider_fixture.h"
#include <cstring>

namespace lanprovider {
using namespace Moho;
struct Native : gpg::LogTarget {
    Trial trial;
    LanConnObject::Worker workers[2];
    U remaining=0;
    LanConnObject lan;
    struct Socket final : INetDatagramSocket {
        Native& host;
        explicit Socket(Native& h):host(h) {}
        ~Socket() override { std::printf(" release"); }
        void Send(const NetDatagram& p,unsigned short port) override { Send(p,~0u,port); }
        void Send(const NetDatagram& p,U addr,unsigned short port) override {
            lanprovider::Send(p.begin(),U(p.size()),addr,port);
        }
        void Pull() override {
            std::printf(" pull");
            if (host.lan.Current()==LanConnObject::State::Hosting) host.Inject(0xf5);
        }
        void* GetEvent() override { std::printf(" event");return this; }
    };
    LanConnObject::Services Services() {
        LanConnObject::Services s;
        s.launch=[this](LanConnObject::Worker worker) {
            std::printf(" start");
            U slot=workers[0]?1:0;
            workers[slot]=std::move(worker);
            return [this,slot] { std::printf(" join");workers[slot]={}; };
        };
        s.open=[this](unsigned short port,INetDatagramHandler&) {
            std::printf(" open%u",unsigned(port));
            return trial.Success()?std::make_unique<Socket>(*this):nullptr;
        };
        s.watch=[](void*,bool add) { std::printf(" %s",add?"add":"remove"); };
        s.wait=[this](unsigned ms) {
            std::printf(" wait%u",ms);
            return --remaining!=0;
        };
        s.readGame=[this](GSMGameData& g) {
            std::printf(" read");
            if (!trial.Game()) return false;
            g.mUnknown30=Bits(trial.i,0x30);
            g.mUnknown44=trial.GamePort();
            g.mUnknown14=trial.Id();
            return true;
        };
        return s;
    }
    explicit Native(Trial t):trial(t),lan(Services()) { gpg::GetLogBuffer()->AddTarget(this); }
    void OnMessage(int,const std::string& text,const std::vector<std::string>&,int) override {
        Log(text.c_str());
    }
    void Address() {
        GSMGameData game;
        game.mUnknown38=(std::uint64_t(trial.Id())<<32)|trial.Address();
        game.mUnknown44=trial.GamePort();
        U ip=0;
        unsigned short port=0;
        Check(lan.Address(game,ip,port));
        std::printf(" ip%x:%u",ip,unsigned(port));
    }
    void Show() {
        auto first=lan.Acknowledge();
        auto second=lan.Acknowledge();
        std::printf(" state%u.%u.%u",unsigned(lan.Current()),unsigned(first),unsigned(second));
    }
    void Find(bool present) {
        bool ok=lan.StartFind(present?this:nullptr,{},trial.Type());
        std::printf(" find%d",ok);
    }
    void Stop() { lan.StopFind(); }
    void Begin() {
        GSMGameData game;
        game.mUnknown44=trial.GamePort();
        bool ok=lan.StartHost(game,trial.Type());
        std::printf(" host%d",ok);
    }
    void Pump(bool) {
        remaining=trial.Rounds();
        bool ok=workers[0]();
        std::printf(" run%d",ok);
    }
    void Close() { lan.Close(); }
    void Inject(U type) {
        NetDatagram packet;
        packet.resize(3,0);
        packet[0]=char(type);
        packet[1]=3;
        InjectPacket(packet,trial.Address(),trial.Port());
    }
    void InjectPacket(const NetDatagram& packet,U ip,unsigned short port) {
        struct Input final : INetDatagramSocket {
            void Send(const NetDatagram&,unsigned short) override { Check(false); }
            void Send(const NetDatagram&,U,unsigned short) override { Check(false); }
            void Pull() override { Check(false); }
            void* GetEvent() override { Check(false); return nullptr; }
        } input;
        lan.OnDatagram(packet,input,ip,port);
    }
};
} // namespace lanprovider
