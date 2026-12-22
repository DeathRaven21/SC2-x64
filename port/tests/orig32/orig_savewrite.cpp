#include "saved_game.h"
#include "session_save.h"
#include "gsm_game.h"
#include "disk.h"
#include "script_state.h"
#include "../savewrite_fixture.h"

namespace savewrite {
using bvser32::Slot;
using bvser32::Word;
static std::wstring Target() { return std::wstring(destination.begin(),destination.end()); }
static FILE* __cdecl Open(const wchar_t* path,const wchar_t* mode) {
    Check(Target()+L".NEW"==path && !std::wcscmp(mode,L"wb"));
    return _wfopen(path,mode);
}
static BOOL WINAPI Publish(const wchar_t* from,const wchar_t* to,DWORD flags) {
    Check(Target()+L".NEW"==from && Target()==to && flags==MOVEFILE_REPLACE_EXISTING);
    return MoveFileExW(from,to,flags);
}
static BOOL WINAPI Delete(const wchar_t* path) {
    Check(Target()+L".NEW"==path);
    return DeleteFileW(path);
}
static void __cdecl Completed(U ok,U text) { Done(ok&255,saveheader::Text(text)); }
static stats32::Text* __thiscall Resolve(void*,stats32::Text* out,const char* name,U flag) {
    Check(!flag && std::string(name)=="/coderes/engine/boxart_neutral.png");
    stats32::Init(*out,preview.c_str());
    return out;
}
static void Global(script32::State& state,const char* name,U obj) {
    U L=state.Get();
    Call(0x46f8c0,{},{L,P(name)});
    Call(0x46f450,{0,obj},{P(state.wrapper),U(-1)});
    Call(0x426690,{},{L,1});
}

// Retain the allocated pointer for the test if Begin returns false. That
// path does not hand the request to the driver or release it in this build.
extern "C" { U observedWriter=0; }
static __attribute__((naked)) void Begin() {
    asm volatile("movl 4(%esp),%eax; movl %eax,_observedWriter;"
                 "pushl %ebp; movl %esp,%ebp; andl $-8,%esp; pushl $0xa78946; ret");
}
static U queued=0,dirError=0;
static void __thiscall Request(U,U r) {
    Check(!queued && r==observedWriter);
    queued=r;
}
static U __thiscall Folder(U p) {
    Word(p+0x18)=15;
    Word(p+0x14)=0;
    saveheader::Assign(p,"savegames\\");
    return p;
}
static int __stdcall Create(const wchar_t* path,void* options) {
    Check(!options);
    dirError=Directory(path);
    return !dirError;
}
static U __stdcall LastError() { return dirError; }
static char* __cdecl Cwd(char* path,int n) {
    std::snprintf(path,n,"C:/fixture");
    return path;
}
static int __cdecl Join(char* out,const char* fmt,const char* a,const char* b) {
    std::string first=a;
    Check(!std::strcmp(fmt,"%s/%s"));
    return std::snprintf(out,260,"%s/%s",first.c_str(),b);
}

static const char* __thiscall Message(void*) { return "save failed"; }
static __attribute__((naked)) U __cdecl Resume(U,U*) {
    asm volatile("pushl %ebp; pushl %ebx; pushl %esi; pushl %edi;"
                 "movl 24(%esp),%ebp; call *20(%esp);"
                 "popl %edi; popl %esi; popl %ebx; popl %ebp; ret");
}
static void Failure(script32::State& state) {
    U table[]={0,U(Message)},error=P(table),storage[64]{},*bp=storage+20;
    bp[0x74/4]=P(state.wrapper);
    bp[-0x30/4]=P(&error);
    auto L=state.Get();
    for (const char* name:{"unused","unused","done"}) Call(0x46f8c0,{},{L,P(name)});
    Check(Resume(0xa797b9,bp)==0xa79808 && state.Top()==3);
    Call(0x426690,{},{L,3});
    Check(!state.Run("assert(hits==1 and success==false and message=='save failed') hits=0"));
    Check(Resume(0xa79ff6,bp)==0xa79ffc);
    bp[-1]=17;
    Check(Resume(0xa79365,bp)==0xa7929f && !bp[-1]);
}

static U Issue(script32::State& state,U world,U i) {
    U table[45]{},driver=P(table),end=0;
    table[44]=U(Request);
    Word(0x18f0698)=P(&driver);
    end=P(&end);
    Word(world+0x60)=end;
    gsmgame::Record game;
    if (Manager(i)) {
        gsmgame::Fill(P(&game),i);
        auto players=gsmgame::Sorted(i);
        U index=players.empty() || i%3==0 ? Index(i):gsmplayer::Bits(players.front().second,0x10);
        Word(world+0x564)=Call(0xad5420,{},{P(&game),index});
    }
    observedWriter=queued=0;
    if (mode==Mode::Lua) {
        U form=Word(0x1528298);
        Check(form==0x18f0608 && !std::strcmp(reinterpret_cast<char*>(Word(form+4)),"InternalSaveGame"));
        Check(!std::strcmp(reinterpret_cast<char*>(Word(form+12)),"InternalSaveGame(filename, friendlyname, oncompletion) -- save the current session."));
        Call(Slot(form,0),{0,form},{P(state.wrapper)});
        if (!i) Failure(state);
        Check(!state.Run(LuaSave(i).c_str()));
        Check(!state.Run("assert(hits==0)"));
    } else {
        reftest::Text name;
        saveheader::Assign(P(&name),destination);
        Check(bool(Call(0xa79c10,{},{P(&name)})&255)==Opens(i));
    }
    Check(bool(queued)==Opens(i));
    if (!queued && observedWriter) Call(0xa78810,{0,observedWriter},{1});
    Word(0x18f0698)=0;
    if (auto p=Word(world+0x564)) Call(Slot(p,2),{0,p},{1});
    Word(world+0x60)=Word(world+0x564)=0;

    return queued;
}

struct Original {
    script32::Runtime runtime;
    Original() {
        disk32::Setup();
        Call(0x1066560);
        Call(0x108cfd0);
        HookJump(0xa78940,reinterpret_cast<void*>(Begin));
        HookJump(0xacbf30,reinterpret_cast<void*>(Folder));
        SetImport(0x10c5588,reinterpret_cast<void*>(GetCurrentThreadId));
        HookJump(0xc90d70,reinterpret_cast<void*>(Completed));
        HookJump(0xefec2b,reinterpret_cast<void*>(Cwd));
        HookJump(0xefecbe,reinterpret_cast<void*>(Join));
        SetImport(0x10c5460,reinterpret_cast<void*>(Create));
        SetImport(0x10c552c,reinterpret_cast<void*>(LastError));
        U base=0;
        Call(0xa76c60,{0,P(&base)});
        Check(base==0x139ce94 && bvser32::Slot(P(&base),2)==0xa76c70);
        base=0;
        Check(Call(0xa76c70,{0,P(&base)},{0})==P(&base) && base==0x139ce94);
        static U table[]{0,0,0,P(reinterpret_cast<void*>(Resolve))};
        static U resolver=P(table);
        Call(0x470e80,{disk32::disk,0,P(&resolver)});
        saveheader::Register();
        for (U f:{0x106b3a0,0x106b3c0,0x108d660,0x108d680,0x108d8a0,
                  0x108ea30,0x108ea50,0x108ea90,0x108eab0,0x108eaf0,0xb661b0,0xac9b90}) Call(f);
        HookJump(0xf04fcd,reinterpret_cast<void*>(&Open));
        HookJump(0xf00d0b,reinterpret_cast<void*>(&std::fclose));
        HookJump(0xf051d4,reinterpret_cast<void*>(&std::ftell));
        HookJump(0xf026d3,reinterpret_cast<void*>(&std::fseek));
        SetImport(0x10c545c,reinterpret_cast<void*>(&Publish));
        SetImport(0x10c5458,reinterpret_cast<void*>(&Delete));
        Word(0x152b05c)=15;
        saveheader::Assign(0x152b044,"Supreme Commander 2");
    }
    ~Original() {
        Call(0x4034a0,{0,0x152b044});
        gsmgame::Finish();
        sessionser::Finish();
        saveheader::Finish();
        Word(disk32::disk+0x58)=0;
        disk32::Finish();
    }
    static void Body(U s,U i) {
        U owner[2]{};
        sessionser::Record data;
        Call(0xa8d530,{0,0,0,0,P(&data)});
        for (auto& entry:sessionser::Inputs(i)) sessionser::Insert(data,entry);
        sessionser::Shared ptr{P(&data),0};
        Call(0xa7ddd0,{P(&ptr),P(owner)},{s});
        Call(Slot(s,15),{0,s},{0});
        Call(0xa8d5c0,{P(&data)});
        Call(Slot(s,14),{0,s},{Manager(i)});
        if (Manager(i)) {
            gsmgame::Record game;
            gsmgame::Fill(P(&game),i);
            Call(0xa7cd10,{0,0,0,0,0,s},{P(&game),P(owner)});
            Call(Slot(s,8),{0,s},{Index(i)});
        }
        Call(Slot(s,15),{0,s},{0});
    }
    static void Tail(U s,U i) {
        reftest::Text tail;
        saveheader::Assign(P(&tail),saveheader::Name(i,35));
        Call(0xa7d2e0,{},{s,P(&tail),0});
    }

    static void Save(U i) {
        script32::State state;
        Check(!state.Run(Script(i).c_str()));
        U world[0x568/4]{},p=P(world);
        Word(0x18ca63c)=p;
        saveheader::NewLaunch launch;
        if (saveheader::HasOriginal(i)) launch.Init(i);
        Word(p+0x38)=launch.p;
        Word(p+0x58)=15;
        saveheader::Assign(p+0x40,saveheader::Name(i,21));
        Word(p+0x4c0)=saveheader::Focus(i);
        std::vector<std::array<U,15>> actors(saveheader::Count(i));
        std::vector<U> names;
        for (U j=0;j<actors.size();++j) {
            U actor=P(&actors[j]);
            Word(actor+0x38)=15;
            saveheader::Assign(actor+0x20,saveheader::Name(i,j));
            names.push_back(actor);
        }
        Word(p+0x408)=P(names.data());
        Word(p+0x40c)=P(names.data())+names.size()*4;
        U callback[5]{};
        Global(state,"scenario",p+0x460);
        Global(state,"done",P(callback));
        U r;
        if (mode==Mode::Direct) {
            r=Call(0xefe00e,{},{0x60});
            auto label=Caption(i);
            auto done=Callback(i) ? P(reinterpret_cast<void*>(&Completed)):0;
            Check(Call(0xa78730,{},{r,P(destination.c_str()),P(label.c_str()),P(callback),done})==r);
            Check(!Call(0xa78720,{0,r}));
            Check(bool(Call(0xa78940,{},{r})&255)==Opens(i));
            if (Opens(i)) Body(Call(0xa78720,{0,r}),i);
        } else r=Issue(state,p,i);
        if (Opens(i)) {
            Tail(Call(0xa78720,{0,r}),i);
            struct Result { U ok; reftest::Text message; } result;
            result.ok=Success(i);
            saveheader::Assign(P(&result.message),Error(i));
            Call(0xa78d30,{0,r},{P(&result)});
        } else if (r) Call(0xa78810,{0,r},{1});
        Check(!state.Top() && !state.Run(VerifyScript(i).c_str()));
        Call(0x422870,{0,P(callback)});
        Call(0x422870,{0,p+0x460});
        Call(0x4034a0,{0,p+0x40});
        for (auto a:names) Call(0x4034a0,{0,a+0x20});
        Word(0x18ca63c)=0;
    }
};
} // namespace savewrite

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return savewrite::Run<savewrite::Original>(argc>1 ? std::atoi(argv[1]):128,"savewrite32-");
}
