#include "script_state.h"
#include "bvser.h"
#include "../replaysession_fixture.h"

namespace replaysession {
using bvser32::Word;
static U ui;
static U streams[1],clients[4];
struct File {
    U table=P(streams),start=0,position=0,end=0,write[3]{};
    std::string bytes;
    explicit File(const char* path) : bytes(Bytes(path)) {
        start=position=P(bytes.data());
        end=start+U(bytes.size());
    }
    ~File() { Released(); }
};
struct Manager {
    U table=P(clients);
    File* file=nullptr;
    std::string name;
    ~Manager() { delete file; }
};
static U __cdecl UI() { return ui; }
static void __cdecl Log(const char*,...) {}
static void __thiscall Release(File* file,U flags) { Check(flags==1);delete file; }
static U* Open(U* out,const char* path,U mode) {
    *out=Opening(path,mode)?P(new File(path)):0;
    return out;
}
static U* __cdecl Read(U* out,const char* path) { return Open(out,path,1); }
static U* __cdecl Write(U* out,const char* path) { return Open(out,path,2); }
static Manager* __cdecl Create(U n,U speed,U ready,U a,U b) {
    Check(n==2 && !speed && ready==1 && !a && !b);
    return new Manager;
}
static void __thiscall Destroy(Manager* self,U flags) { Check(flags==1);delete self; }
static void __thiscall Local(Manager* self,const char* name,U i,U id,U cmd) {
    Check(self->file && i==1 && id==1 && cmd==255);
    self->name=name;
}
static void __thiscall Replay(Manager* self,File** file,U sources) {
    Check(file && *file && !self->file && (*file)->table==P(streams));
    self->file=*file;
    *file=nullptr;
    U seen=0;
    for (U p=Word(sources+8);p<Word(sources+12);p+=4)
        for (U j=0;j<32;++j) seen+=(Word(p)>>j)&1;
    Check(seen==Sources());
}

struct Original {
    script32::State vm;
    Original() {
        ui=P(vm.wrapper);
        Call(0x1066560);
        Call(0x108cd80);
        auto form=Word(0x1528298);
        Check(form==0x18f0370);
        Registration(reinterpret_cast<char*>(Word(form+4)),reinterpret_cast<char*>(Word(form+12)));
        Call(bvser32::Slot(form,0),{0,form},{ui});
        Check(!vm.Run(Setup));
        U launch=Call(0xefe00e,{},{52});
        Check(Call(0xa73690,{launch})==launch);
        Check(!Word(launch+20) && Word(launch+24)==15 && !Word(launch+28) && !Word(launch+32));
        Check((Word(launch+36)&0xffffff)==1 && !Word(launch+40) && !Word(launch+44) && Word(launch+48)==255);
        Call(0xa75020,{P(&launch)});
    }
    ~Original() {
        U owner=Word(0x18f069c);
        Word(0x18f069c)=0;
        Call(0xa75020,{P(&owner)});
    }
    void Probe(const char* path,U mode) {
        U f=0;
        Check(Call(0xa737b0,{0,mode},{P(&f),P(path)})==P(&f));
        std::printf("=%u",U(f!=0));
        Call(0xa75070,{P(&f)});
    }
    bool Launch(const char* script) {
        Word(0x18ca630)=11;
        Check(!vm.Run(script));
        Call(0x46f8c0,{},{vm.Get(),P("ok")});
        U top=Word(vm.Get()+32);
        Check(Word(top-8)==1);
        bool result=Word(top-4)!=0;
        Call(0x426690,{},{vm.Get(),1});
        return result;
    }
    void State(bool accepted) {
        std::printf("P%u",Word(0x18ca630));
        U p=Call(0xa82a80);
        if (!p) return;
        auto* manager=reinterpret_cast<Manager*>(Word(p+0x28));
        auto* file=manager->file;
        Check(file->end-file->position==4 && !std::memcmp(reinterpret_cast<char*>(file->position),"NEXT",4));
        auto* name=reinterpret_cast<char*>(Word(p+24)<16?p+4:Word(p+4));
        U launch=Word(p+0x1c);
        Check(launch && (Word(p+0x24)&0xffffff)==0x100 && Word(p+0x30)==255);
        Check(Word(Word(p+0x20)+4)==1);
        U seed=Word(launch+0xb0);
        U sources=(Word(launch+0x5c)-Word(launch+0x58))/36;
        if (accepted) Check(seed==Seed() && name==Name() && sources==Sources());
        std::printf("H[%s]S%xC%u[%s]",name,seed,sources,manager->name.c_str());
    }
};
static void Prepare() {
    bvser32::Redirect();
    for (U a:{0xb5ea60,0x1068a30,0x106a780,0x106a7a0,0x106a7e0,0x106a800,
              0x106a840,0x106a860,0x106a8a0,0xb661b0}) Call(a);
    streams[0]=U(Release);
    clients[0]=U(Destroy);clients[1]=U(Local);clients[3]=U(Replay);
    HookJump(0xb7d2b0,reinterpret_cast<void*>(Log));
    HookJump(0x475120,reinterpret_cast<void*>(Write));
    HookJump(0x475190,reinterpret_cast<void*>(Read));
    HookJump(0x5e03d0,reinterpret_cast<void*>(Create));
    HookJump(0xac1100,reinterpret_cast<void*>(UI));
}
} // namespace replaysession
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    replaysession::Prepare();
    return replaysession::Run<replaysession::Original>(argc,argv);
}
