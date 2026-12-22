#include "gsm_adapter.h"
#include "console_args.h"
#include "../gsmcallbacks_fixture.h"

namespace gsmcallbacks {
using namespace gsmadapter32;
void __cdecl Log(const char* text,...) { Logged(text); }
void __cdecl Report(U success,U value) { Host(bool(success&255),value); }
void __thiscall Pending(void*,U id) { Event(id); }
void __thiscall Receive(void*,U id,U* bytes) {
    Payload(id,reinterpret_cast<const char*>(bytes[2]),bytes[3]-bytes[2]);
}
void __thiscall Mismatch(void* self,U tick,U proxy,U begin,U end,U cap) {
    std::vector<std::string> names;
    for (auto* p=reinterpret_cast<console32::Text*>(begin);P(p)!=end;++p)
        names.emplace_back(p->c_str(),p->size);
    Names(tick,names);
    Call(0xadc2d0,{0,P(self)},{tick,proxy,begin,end,cap});
}
template<U id> void __thiscall Notice(void*) { Event(id); }

struct Original {
    Adapter adapter;
    void Show() {
        Requests(Call(0xaf0650)&255,Call(0xaf0670)&255);
    }
    void Menu(Trial t) {
        Call(0xaf0460);
        Call(0xaf04f0);
        Check(Field(0x3c)==0xc59470 && Field(0x40)==0xc59560);
        Call(0xaf0610,{},{U(t.Accept())});
        Show();
        U control[]={0,U(t.ActiveConnector())};
        Field(0x30)=P(control);
        Field(0xc)=1;
        Show();
        Field(0xc)=0;
        Show();
        Field(0x30)=0;
        if (t.External()) {
            Field(0x3c)=P(reinterpret_cast<void*>(Report));
            Field(0x40)=P(reinterpret_cast<void*>(Report));
        }
        Call(0xaf04a0);
        Call(0xaf0530);
        Check(bool(Field(0x3c))==t.External() && bool(Field(0x40))==t.External());
        Field(0x3c)=Field(0x40)=0;
        Call(0xaf0610,{},{0});
        Show();
    }
    void World(Trial t) {
        U manager=Call(0xad53c0);
        Check(Call(0xad4eb0,{0,manager},{0,P(reinterpret_cast<void*>(Report))})&255);
        if (t.Attached()) Field(0x28)=manager;
        U reason=t.Id();
        Call(0xaf06a0,{0,0,0,0,0,P(&reason)},{U(t.Accept())});

        U slots[26]{},child=P(slots);
        if (t.Child()) {
            slots[16]=P(reinterpret_cast<void*>(Pending));
            slots[17]=P(reinterpret_cast<void*>(Receive));
            slots[18]=P(reinterpret_cast<void*>(Mismatch));
            slots[22]=P(reinterpret_cast<void*>(Notice<1>));
            slots[23]=P(reinterpret_cast<void*>(Notice<2>));
            slots[24]=P(reinterpret_cast<void*>(Notice<3>));
            slots[25]=P(reinterpret_cast<void*>(Notice<4>));
            Field(0x28)=P(&child);
        }
        if (U current=Field(0x28)) Call(bvser32::Slot(current,16),{0,current},{t.Id()});
        auto bytes=t.Bytes();
        U view[]={0,0,P(bytes.data()),P(bytes.data()+bytes.size())};
        U client[10]{};
        client[9]=t.Id();
        Call(0xa80de0,{},{P(client),P(view)});
        console32::TempArgs names;
        for (const auto& s:t.Names()) names.Push(s.c_str());
        U copy[4]{};
        Call(0x4231a0,{},{P(copy),P(&names)});
        Call(0xaf10a0,{},{t.Tick(),copy[0],copy[1],copy[2],copy[3]});
        Call(0xaf1160);
        Call(0xaf11d0);
        Call(0xaf12b0);
        Call(0xaf1330);
        Field(0x28)=0;
        Call(bvser32::Slot(manager,2),{0,manager},{1});
    }
};
} // namespace gsmcallbacks
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    gsmadapter32::Prepare();
    HookJump(0xb7d2b0,reinterpret_cast<void*>(gsmcallbacks::Log));
    return gsmcallbacks::Run<gsmcallbacks::Original>(argc,argv);
}
