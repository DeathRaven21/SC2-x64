#pragma once
#include "stock_skirmish_native.h"
#include "../src/moho/LocalPeer.h"
#include "../src/moho/SimChecksum.h"
#include "../src/moho/SkirmishSetup.h"
#include <algorithm>
#include <chrono>
#include <functional>
#include <stdexcept>
#include <thread>

namespace stockpeer {
using namespace Moho;
using Match=stockskirmish::Match;
using Client=freshproduction::LocalClient;
using stockskirmish::Require;

namespace detail {
// This local startup message travels in the existing client payload channel.
// Neither a path nor script data from a peer is accepted as a launch record.
inline void Resolve(const SkirmishSetup& catalog,Match& choice) {
    Require(choice.sides.size()==2,"expected two human seats");
    choice.Validate(false);
    auto* map=catalog.FindMap(choice.id);
    Require(map && map->starts.size()>=2,"unknown two-player map");
    choice.id=map->id;
    for (auto& side:choice.sides) {
        Require(side.personality.empty() && unsigned(side.faction)<=catalog.Factions().size(),
                "invalid human faction");
        Require(std::any_of(map->starts.begin(),map->starts.end(),
            [&](const auto& start){ return start.army==side.army; }),"unknown start");
    }
    for (const auto& item:choice.settings) {
        if (item.first=="Timeouts") {
            choice.Timeouts();
            continue;
        }
        const auto& options=catalog.Options();
        auto match=std::find_if(options.begin(),options.end(),
            [&](const auto& opt){ return opt.key==item.first; });
        Require(match!=options.end() && std::any_of(match->values.begin(),match->values.end(),
            [&](const auto& v){ return v.key==item.second; }),"unknown game option");
    }
}

inline std::string Encode(const Match& choice) {
    std::string bytes="SC2Local1";
    auto put=[&](unsigned n) {
        Require(n<=255,"local field too large");
        bytes.push_back(char(n));
    };
    auto text=[&](const std::string& s) {
        Require(!s.empty() && s.size()<=96 && s.find('\0')==s.npos,"invalid local field");
        put(unsigned(s.size()));
        bytes+=s;
    };
    text(choice.id);
    for (unsigned i=0;i<32;i+=8) put(choice.seed>>i&255);
    for (auto& side:choice.sides) {
        text(side.army);
        put(unsigned(side.faction));
        put(unsigned(side.team));
        put(side.color);
    }
    put(unsigned(choice.settings.size()));
    for (auto& [key,value]:choice.settings) { text(key); text(value); }
    Require(bytes.size()<=4096,"local setup too large");
    return bytes;
}

inline Match Decode(const std::string& bytes,const SkirmishSetup& catalog) {
    Require(bytes.size()<=4096 && bytes.compare(0,9,"SC2Local1")==0,"unknown local setup");
    std::size_t pos=9;
    auto get=[&]() -> unsigned {
        Require(pos<bytes.size(),"short local setup");
        return static_cast<unsigned char>(bytes[pos++]);
    };
    auto text=[&] {
        unsigned length=get();
        Require(length && length<=96 && length<=bytes.size()-pos,"invalid local setup text");
        std::string s=bytes.substr(pos,length);
        Require(s.find('\0')==s.npos,"invalid local setup character");
        pos+=length;
        return s;
    };
    Match choice;
    choice.id=text();
    choice.seed=0;
    for (unsigned i=0;i<32;i+=8) choice.seed|=get()<<i;
    for (auto& side:choice.sides) {
        side.army=text();
        side.faction=int(get());
        side.team=int(get());
        side.color=get();
        side.personality.clear();
    }
    auto count=get();
    Require(count<=catalog.Options().size()+1,"invalid option count");
    for (unsigned i=0;i<count;++i) {
        auto key=text();
        Require(choice.settings.emplace(key,text()).second,"duplicate local option");
    }
    Require(pos==bytes.size(),"extra local setup bytes");
    Resolve(catalog,choice);
    return choice;
}

inline void CheckPoll(bool ok,LocalPeer& link) {
    if (!ok) throw std::runtime_error(link.LastError().empty() ?
            "Local game closed." : link.LastError());
}
} // namespace detail

// Resolve both copies against their own mounted catalogs. The joiner echoes
// the normalized selection so the host can verify all fields before boot.
inline void Exchange(LocalPeer& link,const SkirmishSetup& catalog,Match& selected) {
    std::string inbound;
    struct Clear {
        LocalPeer& link;
        ~Clear() { link.SetPayloadHandler({}); }
    } clear{link};
    link.SetPayloadHandler([&](const gpg::MemBuffer<const char>& bytes) {
        Require(bytes.Size()<=4097 && inbound.empty(),"unexpected local data");
        inbound.assign(bytes.mBegin,bytes.Size());
    });
    detail::CheckPoll(link.WaitReady(),link);
    const bool host=!link.Seat();
    std::string proposed;
    if (host) {
        detail::Resolve(catalog,selected);
        proposed=detail::Encode(selected);
        Require(link.SendPayload(proposed.data(),unsigned(proposed.size())),"local setup submission");
    }
    auto deadline=std::chrono::steady_clock::now()+std::chrono::milliseconds(link.TimeoutMs());
    while (inbound.empty()) {
        detail::CheckPoll(link.Poll(),link);
        if (std::chrono::steady_clock::now()>=deadline) {
            link.Cancel();
            throw std::runtime_error("The other player did not confirm the local settings.");
        }
        if (inbound.empty()) std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    if (host) Require(inbound=="="+proposed,"local setup mismatch");
    else {
        auto choice=detail::Decode(inbound,catalog);
        auto echo="="+detail::Encode(choice);
        Require(link.SendPayload(echo.data(),unsigned(echo.size())),"local setup acknowledgement");
        selected=std::move(choice);
    }
}

// TryAdvance sends once, then polls until both clients have acknowledged the
// next beat. Advance can be used for the finite initial frame preparation.
inline int Run(LocalPeer& link,const Match& match,std::function<void(Sim&,Client&)> observe,
               const char* gameData=nullptr,const char* shaders=nullptr,
               CD3DDeviceResources* devices=nullptr,
               const std::function<void(LaunchInfoNew&)>& capture={}) {
    Require(link.Ready() && match.sides.size()==2,"local launch not ready");
    auto session=[&](Sim& sim,Client& client) {
        Require(client.clients.LocalClient()->mCommandSource==link.Seat(),"incorrect local player");
        client.peerBeat=[&,sent=0u](unsigned next) mutable {
            if (sent!=next) {
                if (next>1 && (next-2)%SIM_ChecksumPeriod(sim)==0)
                    client.send.CheckSync(SIM_Control(sim).history[(next-2)&127],next-2);
                client.send.Advance(1);
                sent=next;
            }
            bool available=link.PollBeat(next);
            if (link.Disconnected()) detail::CheckPoll(false,link);
            return available;
        };
        observe(sim,client);
        client.onFrame={};
        client.peerBeat={};
        if (link.Ready()) link.Close();
    };
    return stockskirmish::Run(false,session,gameData,shaders,devices,false,&match,
                              capture,{},[&] { return link.TakeClients(); });
}
} // namespace stockpeer
