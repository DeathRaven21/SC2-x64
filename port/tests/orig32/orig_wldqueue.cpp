#include "script_state.h"
#include "bvser.h"
#include "../wldqueue_fixture.h"
#include <cstdarg>

namespace wldqueue {
using bvser32::Word;
using bvser32::Slot;
static bool interlocked;
static U loader,aborted;
static bool Byte(U p) { return *reinterpret_cast<unsigned char*>(p)!=0; }
static std::string Read(U p) {
    return {reinterpret_cast<const char*>(Word(p+24)<16 ? p+4:Word(p+4)),Word(p+20)};
}
struct Text {
    U v[7]{};
    explicit Text(const std::string& s) {
        v[6]=15;
        Call(0x405770,{0,P(v)},{P(s.data()),U(s.size())});
    }
    ~Text() { Call(0x4034a0,{0,P(v)}); }
};
static bool __cdecl Option(const char* name,U n) {
    Require(!std::strcmp(name,"/interlocked") && !n);
    return interlocked;
}
static bool __thiscall LoadMap(void* entry,U* control) {
    U p=P(entry);
    Require(interlocked==!*control);
    auto name=Read(p+8);
    if (name=="hold") {
        Require(*control && Byte(*control+0x51));
        ++aborted;
        return false;
    }
    if (name=="tiny" || name=="hot") {
        U root=P(std::calloc(8,4));
        Call(0x46fa80,{},{root,4});
        Word(p+0x4c)=root;
    }
    return Load(name,Read(p+0x24));
}
static void __cdecl Logging(const char* fmt,...) {
    if (std::strcmp(fmt,"Error loading %s:\n")) return;
    va_list ap;
    va_start(ap,fmt);
    std::printf("E%s ",va_arg(ap,const char*));
    va_end(ap);
}

// Keep the original task constructor, control and worker. Launch only
// records the worker so each checkpoint can be advanced deterministically.
struct Worker { U proc,state,done; };
static Worker* __stdcall Launch(Worker* worker,U proc,U state) {
    Require(proc==0x415240);
    *worker={proc,state,0};
    return worker;
}
static void __thiscall Join(Worker* worker) {
    if (!worker->done) {
        worker->done=1;
        Call(worker->proc,{},{worker->state});
    }
}
static void __thiscall Destroy(Worker*) {}
static U profile[4];
static U __cdecl Profile() { return P(profile); }
static void __fastcall ThreadName(const char*) {}

struct Original {
    script32::State vm;
    Original() {
        U form=Word(0x1528298);
        Require(form==0x18f0660);
        Header(reinterpret_cast<char*>(Word(form+4)),reinterpret_cast<char*>(Word(form+12)));
        Call(Slot(form,0),{0,form},{P(vm.wrapper)});
        loader=Call(0xa7eca0);
        Require(loader==0x18f967c && Call(0xa7eca0)==loader);
    }
    void Begin(bool sync) {
        interlocked=sync;
        aborted=0;
        Word(loader+16)=Word(loader+20)=0;
        Require(Call(0xa7ecf0)==loader);
        Call(Slot(loader,0),{0,loader});
        Show();
    }
    bool Ready() { return (Call(Slot(loader,3),{0,loader})&255)!=0; }
    void Show() {
        std::printf("{%d%d%d%d",Byte(loader+4),Byte(loader+5),Byte(loader+6),Ready());
        U prev=loader+8;
        for (U p=Word(loader+12);p!=loader+8;p=Word(p+4)) {
            Require(Word(p)==prev);
            prev=p;
            U task=Word(p+0x44);
            Entry(Read(p+8),Read(p+0x24),p==Word(loader+16),p==Word(loader+20),
                  Byte(p+0x40),Byte(p+0x41),task ? int(Word(Word(task)+0x48)):-1);
        }
        Require(Word(loader+8)==prev);
        std::printf("} ");
    }
    void Command(U i,const std::string& name,U id) {
        U source[9]{};
        Require(Call(0xa7ebc0,{i,0,0,0,P(source)},{P(name.c_str()),id})==P(source));
        Source(source[0],Read(P(source)+4),source[8]);
        Call(0x4034a0,{0,P(source)+4});
    }
    void Script(const char* code) { Require(!vm.Run(code) && !vm.Top()); Show(); }
    void Prefetch(const char* path,const std::string& mods,bool high) {
        Text data(mods);
        Call(Slot(loader,1),{0,loader},{P(path),P(&data),U(high)});
        Show();
    }
    void Request(const char* path,const std::string& mods) {
        Text data(mods);
        Call(Slot(loader,2),{0,loader},{P(path),P(&data)});
        Show();
    }
    void PauseUpdate() { Call(Slot(loader,5),{0,loader}); }
    void Update() { Call(Slot(loader,5),{0,loader}); Show(); }
    U Task(const char* path) {
        for (U p=Word(loader+12);p!=loader+8;p=Word(p+4))
            if (Read(p+8)==path) return Word(p+0x44);
        std::abort();
    }
    void Paused(const char* path) {
        U state=Word(Task(path));
        Require(Byte(state+0x50) && Word(state+0x48)==2);
        Word(state+0x48)=1;
    }
    void Finish(const char* path) {
        U task=Task(path),state=Word(task);
        Require(!Byte(state+0x50) && Word(state+0x48)==2);
        Join(reinterpret_cast<Worker*>(Word(task+4)));
        Require(Word(state+0x48)==4);
    }
    void Take() {
        Require(Ready());
        U out[3]{},moved[3]{};
        Require(Call(Slot(loader,4),{0,loader},{P(out)})==P(out));
        Call(0xa7f190,{P(moved),P(out)});
        Require(!out[0] && !out[1] && !out[2]);
        std::printf("T%d%d%d ",!!moved[0],!!moved[1],!!moved[2]);
        Call(0xa7f110,{},{P(moved)});
        Update();
    }
    void End() {
        Call(Slot(loader,6),{0,loader});
        Call(Slot(loader,6),{0,loader});
        Require(Byte(loader+6) && Word(loader+12)==loader+8);
        Call(0xa7ed50);
        Require(Word(loader)==0x139d1dc);
        std::printf("Z%u\n",aborted);
    }
};
static void Prepare() {
    bvser32::Redirect();
    Call(0x1066560);
    Call(0x108d0a0);
    Call(0xb661b0);
    Word(0x18ca4d0)=P(profile);
    HookJump(0xb7d2b0,reinterpret_cast<void*>(Logging));
    HookJump(0x41f790,reinterpret_cast<void*>(Option));
    HookJump(0xa7f820,reinterpret_cast<void*>(LoadMap));
    HookJump(0x518ce0,reinterpret_cast<void*>(Profile));
    HookJump(0xb83ba0,reinterpret_cast<void*>(ThreadName));
    HookJump(0x4154f0,reinterpret_cast<void*>(Launch));
    HookJump(0xefd8b0,reinterpret_cast<void*>(Join));
    HookJump(0xefd710,reinterpret_cast<void*>(Destroy));
}
} // namespace wldqueue

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    wldqueue::Prepare();
    return wldqueue::Run<wldqueue::Original>(argc,argv);
}
