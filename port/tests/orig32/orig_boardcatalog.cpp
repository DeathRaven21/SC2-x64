#include "bvser.h"
#include "statvalues.h"
#include "../boardcatalog_fixture.h"

namespace boardcatalog {
using bvser32::Word;
using Id=std::uint64_t;
static unsigned char& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }
static U slots[29]{},service=P(slots),appSlots[5]{},app=P(appSlots);
static U __cdecl NoAccount() { return 0; }
static U __cdecl Stats() { return P(&service); }
static U __cdecl Apps() { return P(&app); }
static const char* __thiscall Locale(U) { return Language(); }
static Id __thiscall Find(U,const char* name,U order,U display) {
    Search(name,order,display);
    return 0;
}
static U __cdecl Setup() { return 0x18f95a0; }
static U __stdcall LoadCatalog(U owner,U a,U b) {
    Check(owner==0x18f95a0);
    Load(a,b);
    return 0;
}
static char* __cdecl Copy(char* out,const char* name,U count) {
    return std::strncpy(out,name,count);
}
static char* __cdecl Append(char* out,const char* name,U count) {
    return std::strncat(out,name,count);
}
static void Redirect() {
    slots[20]=P((void*)Find);
    appSlots[4]=P((void*)Locale);
    SetImport(0x10c5b30,(void*)NoAccount);
    SetImport(0x10c5b14,(void*)Stats);
    SetImport(0x10c5b2c,(void*)Apps);
    HookJump(0xaff250,(void*)Setup);
    HookJump(0xac1c80,(void*)LoadCatalog);
    HookJump(0xf055c0,(void*)Copy);
    HookJump(0xf057c0,(void*)Append);
}
struct Original {
    U owner[16]{},self=P(owner);
    U records[4][0x114/4]{};
    stats32::Text& Text(U i) { return *reinterpret_cast<stats32::Text*>(records[i]); }
    Original() {
        Byte(0x18ca670)=Byte(0x18f2341)=0;
        Byte(0x18f2340)=Enabled();
        Word(0x18f959c)=1;
        Word(0x18f95a4)=P(records);
        Word(0x18f95a8)=P(records)+Maps()*0x114;
        for (U i=0;i<Maps();++i) stats32::Init(Text(i),MapName(i).c_str());
        Check(Call(0xb06530,{},{self})==self);
    }
    ~Original() {
        Clear();
        for (U group=0;group<5;++group) Call(0xb06630,{self+group*12});
        for (U i=0;i<Maps();++i) stats32::Take(Text(i));
        Word(0x18f959c)=Word(0x18f95a4)=Word(0x18f95a8)=0;
    }
    void RequestMaps() {
        if (trial%2) Call(0xb09870,{self});
        else {
            U platform[0x660/4]{};
            Call(0xb05110,{P(platform)});
            Word(P(platform)+0x65c)=self;
            Call(0xb05110,{P(platform)});
        }
    }
    void RequestAll(bool active) {
        Byte(0x18f2340)=active;
        Call(0xb09800,{0,0,0,0,self});
    }
    void Clear() { Call(0xb06660,{},{self}); }
    void Show() {
        for (U group=0;group<5;++group) {
            std::vector<std::string> names;
            U table=self+group*12,end=Word(table+4),it=Word(end);
            while (it!=end) {
                U handle=Word(it+16);
                // Verify the original tree node constructor on this exact pair.
                U node[6]{0,0,0,0,0,~0u};
                Call(0xb0e850,{P(node),it+12},{Word(it),Word(it+4),Word(it+8)});
                Check(!std::memcmp(node,reinterpret_cast<void*>(it),20) && !(node[5]&65535));
                const char* key=reinterpret_cast<const char*>(Word(it+12));
                const char* name=reinterpret_cast<const char*>(Call(0xb0b170,{handle}));
                names.push_back(std::string(key)+"="+name);
                Call(0xb0df00,{0,0,P(&it)});
            }
            Check(Word(table+8)==names.size());
            Table(names);
        }
        bool previous=Byte(self+0x3c);
        bool ready=Call(0xb0ab50,{0,0,0,0,self})&255;
        State(previous,Byte(self+0x3d),ready);
    }
};
} // namespace boardcatalog
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    boardcatalog::Redirect();
    return boardcatalog::Run<boardcatalog::Original>(argc,argv);
}
