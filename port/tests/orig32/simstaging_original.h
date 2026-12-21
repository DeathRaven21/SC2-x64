#pragma once
#include "simload_original.h"
#include "entity_category.h"
#include "../simstaging_fixture.h"

namespace staging {
struct Platform : World {
    using World::World;
    struct Match {
        U vt=P(methods),methods[51]{};
        category32::Category platform{},empty{};
        bool carrier=false,transportation=false;
        static U __thiscall Lookup(Match* self,const char* name) {
            return P((!std::strcmp(name,"AIRSTAGINGPLATFORM") ||
                      (self->transportation && !std::strcmp(name,"TRANSPORTATION")) ||
                      (self->carrier && !std::strcmp(name,"CARRIER"))) ? &self->platform:&self->empty);
        }
        Match() { platform.Init();empty.Init(); }
        ~Match() { platform.Reset();empty.Reset(); }
    } match;
    U pad[0x980/4]{},guest=drive.game.u[2].Obj(),entries[4]{},later[0x190/4]{};
    bool queued=false;
    void Pending() {
        U result[2]{};
        Call(0x630920,{p+0xe8},{P(result),u});
    }
    void Configure(bool carrier) {
        std::memcpy(match.methods,rules,sizeof rules);
        match.methods[50]=P(reinterpret_cast<void*>(Match::Lookup));
        Word(s+0x8cc)=P(&match);
        drive.bp[0xb4/4]=Bits(1);
        Byte(P(drive.bp)+0x800)=1;
        std::memcpy(pad,drive.bp,sizeof pad);
        pad[0x5c/4]=1;
        Word(v+0x19c)=P(pad);
        match.carrier=carrier;
    }
    void Install() {
        match.platform.Add(1);
        Call(0x6a6cd0,{0,p},{1});
        p=Call(0x6a7240,{},{v});Word(v+0x864)=p;
        Check(Call(0x6a4520,{0,p})&255);
    }
};
} // namespace staging
