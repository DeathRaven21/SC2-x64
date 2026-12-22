#include "vector_length.h"
#include "custom_ai_owners.h"
#include "campaign_menu.h"
#include "../customainames_fixture.h"

namespace customainames {
struct Original {
    script32::State vm;
    U manager[0x50/4]{};
    Tree outer{P(manager)+0x44,0xc82230,0xc832b0,0xc848a0,0xc84900,0xc84b00,0xc84ae0};
    Original() {
        campaignmenu::wrapper=P(vm.wrapper);
        HookJump(0xac1100,reinterpret_cast<void*>(campaignmenu::State));
        HookJump(0xa31570,reinterpret_cast<void*>(Draw));
        Script(setup);
    }
    void Script(const std::string& text) { Check(!vm.Run(text.c_str()) && !vm.Top()); }
    void Start(U i) {
        if (i%2) Call(0xc83370,{0,0,0,0,outer.object});
        else Check(Call(0xc81990,{},{outer.object})==outer.object);
    }
    void Load() { Call(0xc7a420,{},{P(manager)});Check(!vm.Top()); }
    std::string Pick(int id) {
        S out{};
        Check(Call(0xc7ac10,{},{P(manager),P(&out),U(id)})==P(&out));
        auto result=Read(P(&out));
        Call(0x4034a0,{0,P(&out)});
        return result;
    }
    void Release(int id,const std::string& name) {
        U args[8]{};
        args[6]=15;
        Set(P(args),name);
        args[7]=U(id);
        Regs r{0,P(manager)};
        call_orig(0xc7ad80,&r,args,8);
    }
    void Assign(U target,U source) {
        U dest=Call(0xc819f0,{},{outer.object,P(&target)});
        U flags=Call(0xc819f0,{},{outer.object,P(&source)});
        Check(Call(0xc7abe0,{dest},{flags})==dest);
    }
    U Size() const { return outer.Size(); }
    void Insert(U key,U from,U hint) {
        U flags=Call(0xc819f0,{},{outer.object,P(&from)});
        U pair[4]{};
        Check(Call(0xc82870,{0,0,flags},{P(pair),P(&key)})==P(pair));
        U pos=outer.Insert(hint==0?0:hint==1?outer.Size():outer.Size()/2,P(pair));
        Check(Field(pos+12)==key);
        Call(0x95f720,{P(pair+1)});
    }
    void Erase(U start,U end) {
        U pos=outer.Erase(start,end);
        std::printf(" next%08x",pos==outer.End()?~0u:Field(pos+12));
    }
    void Visit(U node,U end) {
        if (node==end) return;
        Visit(Field(node),end);
        Name(Read(node+12),bool(Field(node+40)&255));
        Visit(Field(node+8),end);
    }
    void Dump() {
        outer.Each([&](U n) {
            Group(Field(n+12),Field(n+24));
            U end=Field(n+20);
            Visit(Field(end+4),end);
        });
    }
    void Stop(U i) {
        Call(i%2?0xc82390:0xc81ad0,{outer.object});
        Check(!outer.End() && !Size());
    }
};
} // namespace customainames

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    bvser32::Redirect();
    customaioptions::MapCleanup(0xc83b60,0xc83be4,0x969250);
    customaioptions::MapCleanup(0xc83c00,0xc83c97,0x96bc50);
    customaioptions::MapCleanup(0xc84210,0xc84297);
    customaioptions::MapCleanup(0xc842b0,0xc84326);
    int result=customainames::Run<customainames::Original>(argc,argv);
    HookJump(0xf0dc2a,reinterpret_cast<void*>(vector32::CaptureThrow));
    vector32::expectedMessage="map/set<T> too long";
    unsigned full[]={0,0,0xffffffeu};
    Call(0xc833a0,{0,0,0,0,0,P(full)},{0,1,0});
    customainames::Check(vector32::captured);
    std::puts(vector32::expectedMessage);
    return result;
}