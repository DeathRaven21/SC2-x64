#include "statvalues.h"
#include "script_state.h"
#include "bvser.h"
#include "../skirmishmaps_fixture.h"

namespace skirmishmaps {
using bvser32::Word;
using stats32::Text;
static script32::State* state;
static void Script(const std::string& text) {
    if (state->Run(text.c_str(),"@skirmish")) {
        std::fprintf(stderr,"%s\n",reinterpret_cast<const char*>(Call(0x41b060,{},{state->Get(),U(-1)})));
        std::abort();
    }
}
static U __cdecl NoPlatform() { return 0; }
static U __cdecl Lua() { return P(state->wrapper); }
static void __cdecl Once() {}
static U __cdecl Matches() {
    static U data[9]{};
    return P(data);
}
static U query=0;
static U __stdcall Match(U* out) {
    *out=Eligible(query/2+1,query%2);
    ++query;
    return P(out);
}
static U pref[29]{},vtable[15]{},reads;
static int __thiscall Profile(U self,Text* key,int fallback) {
    if (self!=P(pref) || std::strcmp(key->c_str(),"profile.current") || fallback) std::abort();
    ++reads;
    return int(seed%17);
}
static U __thiscall Scenario(U self,Text* out,Text* key,Text* fallback) {
    auto path="profile.profiles."+std::to_string(seed%17)+".options.LastScenario";
    if (self!=P(pref) || path!=key->c_str() || fallback->size) std::abort();
    ++reads;
    stats32::Init(*out,Previous().c_str());
    return P(out);
}
static void __thiscall Files(void*,const char* path,const char* mask,U recurse,U* list) {
    if (std::strcmp(path,"/maps") || std::strcmp(mask,"*_scenario.lua") || !recurse) std::abort();
    for (auto& name:Paths()) {
        Text text{};
        stats32::Init(text,name.c_str());
        Call(0x414940,{P(list)},{P(&text)});
        Call(0x4034a0,{0,P(&text)});
    }
}
static Text* __thiscall Resolve(void*,Text* text,const char* name,U) {
    stats32::Init(*text,name);
    return text;
}
static void __cdecl Read(U,U,U,U first,U last,U) {
    if (last-first!=2*sizeof(Text)) std::abort();
    auto* files=reinterpret_cast<Text*>(first);
    Script(std::string("doscript('")+files[1].c_str()+"',current)");
    Call(0x40f330,{first,0,0,0,0,last},{0});
    Call(0xbbc8a0,{},{first});
}

struct Original {
    U disk[24]{},table[7]{},vt=P(table);
    U* owner=nullptr;
    script32::State vm;
    Original() {
        state=&vm;
        table[3]=P(reinterpret_cast<void*>(&Resolve));
        table[6]=P(reinterpret_cast<void*>(&Files));
        disk[0x58/4]=P(&vt);
        Word(0x18ca488)=P(disk);
        owner=reinterpret_cast<U*>(Call(0xac1650));
        if (P(owner)!=0x18f95a0 || owner[1] || owner[2] || owner[3] ||
            owner[5] || owner[6] || owner[7] || !owner[9] || owner[10] || owner[11])
            std::abort();
        vtable[4]=P(reinterpret_cast<void*>(Profile));
        vtable[7]=P(reinterpret_cast<void*>(Scenario));
        pref[0]=P(vtable);
        Word(0x18f1c90)=P(pref);
    }
    ~Original() {
        for (auto index:{0,4}) {
            auto* list=owner+index;
            for (U m=list[1];m!=list[2];m+=0x114) Call(0xac36a0,{0,0,0,0,m});
            if (list[1]) Call(0xbbc8a0,{},{list[1]});
        }
        Call(0x5e0110,{P(owner+8)});
        Word(0x18ca488)=0;
        Word(0x18f1c90)=0;
        state=nullptr;
    }
    void Script(const std::string& text) { skirmishmaps::Script(text); }
    void Read() {
        query=0;
        Call(0xac1c80,{},{P(owner),1,0});
        if (query!=14) std::abort();
        for (auto index:{0,4}) {
            auto* list=owner+index;
            std::printf("%u ",(list[2]-list[1])/0x114);
            for (U m=list[1];m!=list[2];m+=0x114) {
                auto* strings=reinterpret_cast<Text*>(m);
                auto* armies=reinterpret_cast<Text*>(Word(m+0xf0));
                auto* points=reinterpret_cast<double*>(Word(m+0x100));
                U count=Word(m+0xe8);
                if (count>8 || (Word(m+0xf4)-Word(m+0xf0))/28!=count || (Word(m+0x104)-Word(m+0x100))/16!=count) std::abort();
                Header(strings[0].c_str(),strings[4].c_str(),strings[2].c_str(),strings[3].c_str(),
                       strings[6].c_str(),strings[7].c_str(),Word(m+0xe0),Word(m+0xe4),Word(m+0x10c),count);
                for (U i=0;i<count;++i) Start(armies[i].c_str(),int(points[2*i]),int(points[2*i+1]));
                std::printf("%u%u ",Word(m+0x110)&255,Word(m+0x110)>>8&255);
            }
        }
    }
    void Empty() {
        if ((Call(0xac1a50,{},{P(owner)})&255) || owner[11]) std::abort();
        U item[69]{};
        Call(0xac14d0,{},{P(item)});
        if (Call(0xac1810,{},{P(owner),0,0,0,P(item)})&255) std::abort();
        Call(0xac36a0,{0,0,0,0,P(item)});
    }
    void Select() {
        reads=0;
        if (!(Call(0xac1a50,{},{P(owner)})&255) || !owner[11] || reads!=2) std::abort();
        std::printf("last=%s ",reinterpret_cast<Text*>(owner[11])->c_str());
        Call(0x411580,{RandomSeed(),0,0x18cb2e8});
        U item[69]{};
        auto* fields=reinterpret_cast<Text*>(item);
        Call(0xac14d0,{},{P(item)});
        for (auto pool:{0u,1u,2u,3u,~0u,2u,1u}) {
            bool ok=Call(0xac1810,{},{P(owner),0x20304050,0x708090a0,pool,P(item)})&255;
            U m=P(item),count=item[0xe8/4];
            auto* armies=reinterpret_cast<Text*>(Word(m+0xf0));
            auto* points=reinterpret_cast<double*>(Word(m+0x100));
            std::printf("pick=%d %s %u %u%u %u ",ok,fields[0].c_str(),item[0x10c/4],
                        item[0x110/4]&255,item[0x110/4]>>8&255,count);
            for (U i=0;i<count;++i) Start(armies[i].c_str(),int(points[2*i]),int(points[2*i+1]));
            if (ok) {
                Call(0x4034a0,{0,P(armies)});
                stats32::Init(*armies,"retained");
            }
        }
        std::printf("%u",Call(0x537600));
        Call(0xac36a0,{0,0,0,0,P(item)});
    }
};
} // namespace skirmishmaps

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    using namespace skirmishmaps;
    script32::Runtime runtime;
    bvser32::Redirect();
    stats32::PrepareValues(true);
    // The game enumerates synthetic scenarios through an offline file service.
    // Synthetic preferences and match lists, no external platform or command line override.
    SetImport(0x10c5b2c,reinterpret_cast<void*>(&NoPlatform));
    HookJump(0x47b920,reinterpret_cast<void*>(Once));
    HookJump(0xac1100,reinterpret_cast<void*>(Lua));
    HookJump(0x503590,reinterpret_cast<void*>(Read));
    HookJump(0xabe930,reinterpret_cast<void*>(Matches));
    HookJump(0xabf5b0,reinterpret_cast<void*>(Match));
    HookJump(0x41f790,reinterpret_cast<void*>(NoPlatform));
    return Run<Original>(argc,argv);
}
