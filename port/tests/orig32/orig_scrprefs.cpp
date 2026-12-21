#include "scr_break.h"
#include "../scrprefs_fixture.h"
namespace scr { inline void Print(const std::string& s) { std::puts(s.c_str()); } }

namespace scrprefs {
static U& W(U p) { return *reinterpret_cast<U*>(p); }
static U table[15]{},prefs[29]{},out[4]{};
static U __thiscall ReadList(U self,U result,scr::Text* key,U fallback) {
    Check(self==P(prefs) && !W(fallback+8));
    Read(scr::Read(*key));
    Call(0x4ea3c0,{0,0,0,0,result});
    for (auto& s:values) {
        scr::Temp text(s);
        Call(0x4ea420,{P(&text)},{result});
    }
    return result;
}
static void __thiscall WriteList(U self,scr::Text* key,U list) {
    Check(self==P(prefs));
    Values items;
    U head=W(list+4);
    for (U node=W(head);node!=head;node=W(node))
        items.push_back(scr::Read(*reinterpret_cast<scr::Text*>(node+8)));
    Check(items.size()==W(list+8));
    Write(scr::Read(*key),items);
}
static void __thiscall Save(U self) { Check(self==P(prefs));Saved(); }
static void Start() {
    for (U a:{0x1066050u,0x1066060u,0x10660a0u,0x10660b0u,0x10660c0u,0x10660d0u,0x10660e0u}) Call(a);
    Check(W(0x18cdd14)==W(0x18cdd24) && W(0x18cdd18)==W(0x18cdd20));
    Call(0x4eae70);
    struct { U links[2]; scr::Text value; } node{};
    stats32::Init(node.value,"a stored breakpoint");
    Call(0x4ee370,{0,0,0,0,P(&node)});
    Check(!node.value.size && node.value.capacity==15);
    table[8]=P(reinterpret_cast<void*>(ReadList));
    table[14]=P(reinterpret_cast<void*>(WriteList));
    prefs[0]=P(table);
    W(0x18f1c90)=P(prefs);
    W(0x18f207c)=P(prefs);
    HookJump(0xacaa50,reinterpret_cast<void*>(Save));
    for (U fn:{0x4ea3e0u,0x4eaf30u}) {
        U list[3]{};
        Call(0x4ea3c0,{0,0,0,0,P(list)});
        Call(fn,{0,0,0,0,P(list)});
        Check(!list[1]);
    }
}
static void Finish() {
    U it=0;
    Call(0x4eb9b0,{},{P(out),P(&it),out[1],out[2]});
    if (out[1]) Call(0xbbc8a0,{},{out[1]});
    Call(0x109ba50);
    Call(0x109ba30);
    Check(!W(0x18cdd0c) && !W(0x18cdd10));
}
static void Act(U op,const std::string& path,int line,bool enable) {
    prefs[13]=hasFile;
    scr::Point p(path,line);
    p.enabled=enable;
    switch (op) {
        case 0: Call(0x4e8dc0,{0,P(&p)}); break;
        case 1: Call(0x4e8fc0,{},{P(&p)}); break;
        case 2: Call(0x4e8e50,{},{P(&p),U(enable)}); break;
        case 3: Call(0x4e8ee0,{},{U(enable)}); break;
        case 5: Call(0x4e9050); break;
        case 6: Call(0x4e9e70); break;
        case 7: Call(0x4ea040); break;
    }
    std::printf(" %u %d",W(0x18cdd10),int(W(0x18c97a0)&255));
}
static void Show(const std::string& path) {
    scr::Temp name(path);
    Call(0x4e9100,{0,0,0,0,0,P(&name)},{P(out)});
    std::printf(" %u",U((out[2]-out[1])/sizeof(scr::Point)));
    for (auto ptr=out[1];ptr!=out[2];ptr+=sizeof(scr::Point))
        std::printf("|%s",reinterpret_cast<const scr::Point*>(ptr)->Format().c_str());
}
} // namespace scrprefs
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    ClassicLocale32 locale;
    stats32::PrepareValues(true);
    return scrprefs::Run(argc>1?unsigned(std::atoi(argv[1])):1024);
}
