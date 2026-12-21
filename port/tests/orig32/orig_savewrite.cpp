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

struct Original {
    script32::Runtime runtime;
    Original() {
        disk32::Setup();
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
        U r=Call(0xefe00e,{},{0x60});
        auto label=Caption(i);
        auto done=Callback(i) ? P(reinterpret_cast<void*>(&Completed)):0;
        Check(Call(0xa78730,{},{r,P(destination.c_str()),P(label.c_str()),P(callback),done})==r);
        Check(!Call(0xa78720,{0,r}));
        Check(bool(Call(0xa78940,{},{r})&255)==Opens(i));
        if (Opens(i)) {
            Body(Call(0xa78720,{0,r}),i);
            struct Result { U ok; reftest::Text message; } result;
            result.ok=Success(i);
            saveheader::Assign(P(&result.message),Error(i));
            Call(0xa78d30,{0,r},{P(&result)});
        } else Call(0xa78810,{0,r},{1});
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
