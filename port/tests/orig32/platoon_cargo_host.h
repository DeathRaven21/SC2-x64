#pragma once
#include "platoon_order_host.h"
#include "skirm_resource.h"
#include "../platoon_cargo_fixture.h"

namespace pcargo {
using namespace platoon32;
struct Original : porder::Original {
    Case test;
    Category selected{},transport{};
    Platoon pool;
    U ships[N][14]{},methods[39]{};
    static Original& Get() { return *static_cast<Original*>(current); }
    static U __thiscall CategoryLookup(void* arg,const char* name) {
        if (!std::strcmp(name,"ALLUNITS")) return P(&Get().selected);
        if (!std::strcmp(name,"TRANSPORTATION")) return P(&Get().transport);
        return LookupSet(arg,name);
    }
    static U __thiscall Parse(void*,Category* out,const char* name) {
        bool normal=!std::strcmp(name,"TRANSPORTATION -EXPERIMENTAL");
        bool cargo=!std::strcmp(name,"ALLUNITS -TRANSPORTATION");
        Check(normal || cargo || !std::strcmp(name,"TRANSPORTATION EXPERIMENTAL"));
        out->Init();
        for (int i=0;i<N;++i) {
            auto carrier=Get().test.Carrier(i);
            if (normal?carrier:cargo&&!carrier) out->Add(i+32);
        }
        return P(out);
    }
    static bool __thiscall CanLoad(void* ship,U unit) {
        int i=(P(ship)-P(Get().ships))/sizeof(Get().ships[0]);
        int j=int(Word(unit+0x198))-1;
        Value(0xc000+i*16+j);
        return Get().test.Loadable(i,j);
    }
    explicit Original(Case q) : porder::Original(Trial{11}),test(q) {
        rules.vt[50]=P(reinterpret_cast<void*>(CategoryLookup));
        rules.vt[51]=P(reinterpret_cast<void*>(Parse));
        selected.Init();transport.Init();
        pool.Init(world,"ArmyPool","AI","pattern");pool.At(0x34)=sim;
        std::memcpy(methods,reinterpret_cast<void*>(0x1368974),sizeof(methods));
        methods[10]=P(reinterpret_cast<void*>(CanLoad));
        for (int i=0;i<N;++i) {
            auto u=units[i].Obj();
            if (q.Carrier(i)) transport.Add(i+32);
            if (q.Eligible(i)) selected.Add(i+32);
            auto pos=q.Position(i);
            std::memcpy(reinterpret_cast<void*>(u+0xb0),&pos,12);
            Word(u+0x18c)=(q.Dead(i)?256:0)+!q.Built(i);
            Word(u+0x738)=q.Allowed(i)?~0u:0;
            Word(types[i].Obj()+0x7f8)=q.Required(i);
            Word(u+0x35c)=q.Carrier(i)?5:1;
            if (q.Has(i)) {
                auto* data=ships[i];
                data[0]=P(methods);data[11]=q.Used(i);data[12]=q.Reserved(i);data[13]=q.Slots(i);
                Word(u+0x864)=P(data);
            }
            auto& owner=q.flight && q.Carrier(i)?pool:platoon;
            Call(0x8421d0,{0,0,0,0,0,U(q.Squad(i))},{owner.Obj(),u});
        }
    }
    ~Original() {
        selected.Reset();transport.Reset();
        for (auto& u:units) Word(u.Obj()+0x864)=0;
    }
    void Commands(cmdlist32::Vector& out) {
        Value(out.Size());
        for (U i=0;i<out.Size();++i) Value(Word(out.At(i)+0x40));
        Call(0x65a090,{0,0,0,0,P(&out)});
    }
    void Load() {
        cmdlist32::Vector out{};
        Check(Call(0x846af0,{},{platoon.Obj(),P(&out),P(&selected)})==P(&out));
        Commands(out);
    }
    void Unload(Point p) {
        cmdlist32::Vector out{};
        Check(Call(0x903410,{},{P(&out),platoon.Obj(),P(&p)})==P(&out));
        Commands(out);
    }
    void Return(Point p) { Call(0x907aa0,{0,platoon.Obj()},{Bits(p.x),Bits(p.y),Bits(p.z)}); }
    void Describe() {
        for (auto& u:units) {
            Value(Call(0x841720,{platoon.Obj()},{u.Obj()})&255);
            Value(Call(0x842110,{platoon.Obj()},{u.Obj()}));
            Value(Call(0x841720,{pool.Obj()},{u.Obj()})&255);
        }
    }
};
} // namespace pcargo
