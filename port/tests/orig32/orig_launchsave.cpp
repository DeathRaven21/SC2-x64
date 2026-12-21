#include "saved_game.h"
#include "session_save.h"
#include "script_state.h"
#include "gsm_game.h"
#include "client32.h"
#include "../launchsave_fixture.h"

namespace launchsave {
using bvser32::Slot;
using bvser32::Word;
static U closed;
static FILE* __cdecl Open(const wchar_t* path,const wchar_t* mode) { return _wfopen(path,mode); }
static int __cdecl Close(FILE* file) { ++closed; return std::fclose(file); }
static U __cdecl ManagerFactory(U,U) { return 0x12341234; }

struct Original {
    script32::Runtime runtime;
    Original() {
        clients::Init();
        saveheader::Register();
        for (U f:{0x106b3a0,0x106b3c0,0x108d660,0x108d680,0x108d8a0,
                  0x108ea30,0x108ea50,0x108ea90,0x108eab0,0x108eaf0,0xb661b0,0xac9b90}) Call(f);
        HookJump(0xf04fcd,reinterpret_cast<void*>(&Open));
        HookJump(0xf00d0b,reinterpret_cast<void*>(&Close));
        HookJump(0xad5420,reinterpret_cast<void*>(&ManagerFactory));
    }
    ~Original() {
        gsmgame::Finish();
        sessionser::Finish();
        saveheader::Finish();
    }
    static void Write(const std::string& path,U i) {
        auto* file=std::fopen(path.c_str(),"wb");
        Check(file);
        Prefix(file,10);
        {
            saveheader::NewLaunch launch;
            if (saveheader::HasOriginal(i)) {
                launch.Init(i);
                saveheader::Assign(launch.p+0xc,Mods(i));
            }
            saveheader::Header h;
            h.Fill(i,launch.p);
            h.fields[0]=22;
            h.fields[8]=U(Focus(i));
            bvser32::Writer a(file);
            U s=P(&a),owner[2]{};
            Call(0xa7cb20,{0,0,0,0,0,s},{P(&h),P(owner)});
            Call(Slot(s,15),{0,s},{0});
            sessionser::Record data;
            Call(0xa8d530,{0,0,0,0,P(&data)});
            for (auto& entry:sessionser::Inputs(i)) sessionser::Insert(data,entry);
            sessionser::Shared ptr{P(&data),0};
            Call(0xa7ddd0,{P(&ptr),P(owner)},{s});
            Call(Slot(s,15),{0,s},{0});
            Call(0xa8d5c0,{P(&data)});
            Call(Slot(s,14),{0,s},{0});
            Call(Slot(s,15),{0,s},{0});
            reftest::Text tail;
            saveheader::Assign(P(&tail),saveheader::Name(i,35));
            Call(0xa7d2e0,{},{s,P(&tail),0});
        }
        Check(!std::fclose(file));
    }
    static void Load(const std::string& path,U i) {
        script32::State state;
        Word(0x18ca654)=P(state.wrapper);
        Check(!state.Run("__active_mods='old'"));
        closed=0;
        U reader[0x78/4]{},p=P(reader);
        Call(0xa775a0,{},{p,P(path.c_str())});
        Check(Call(0xa777e0,{},{p})&255);
        sessionser::Shared session;
        Call(0xa77ce0,{},{p,P(&session)});
        auto manager=Call(0xa779c0,{0,0,0,0,0,p});
        U archive=Word(p+0x1c),original=Word(p+0x70),root=0;
        Check(archive && session.ptr && session.control && manager==0x12341234);
        ++Word(session.control+4);
        Check(Call(0xa77d80,{},{p,P(&root),manager,session.ptr,session.control})==P(&root));
        Check(root && !Word(p+0x1c));
        sessionser::Release(session);
        Call(0xa77760,{},{p});
        U info=Word(root+0x1c);
        Check(!closed && info && Word(info+0x9c)==archive && Word(info+0xa8)==original);
        Check(!Word(root+0x30) && Word(root+0x2c)==manager && !(Word(root+0x24)&0xffffff));
        Check(!(Word(info+0x88)&255) && Word(info+0x68)==U(Focus(i)));
        Check(saveheader::Text(info+0xc)==Mods(i));
        Check(!state.Top() && !state.Run(VerifyMods(i)));
        Check(Word(info+0xa0) && Word(info+0xa4) && Word(Word(info+0xa4)+4)==1);
        auto& data=*reinterpret_cast<sessionser::Record*>(Word(info+0xa0));
        sessionser::Verify(data,sessionser::Expected(i));
        U source=Word(info+0x58);
        Check(Word(info+0x5c)==source+36 && !Word(source) && Word(source+32)==~0u);
        Check(saveheader::Text(source+4)==Player(i));
        U armies=Word(info+0x48);
        Check(Word(info+0x4c)-armies==saveheader::Count(i)*32);
        for (U j=0;j<saveheader::Count(i);++j) {
            Check(Call(0x4045a0,{0,0,armies+j*32})&255);
            Check(!(Call(0x4045a0,{0,1,armies+j*32})&255));
        }
        U clients=Word(root+0x28);
        Check(Call(0x5db790,{0,clients})==1);
        U client=Call(0x5db7a0,{0,clients},{0});
        Check(client && !Word(client+0x20) && !Word(client+0x24));
        reftest::Text tail;
        Call(0xa7d2b0,{0,0,0,0,archive},{P(&tail),0});
        Output(i,saveheader::Text(root),saveheader::Text(client+4),
               saveheader::Text(info+0x28),saveheader::Text(P(&tail)));
        Call(0xa750b0,{},{root});
        Call(0xbbc8a0,{},{root});
        Check(closed==1);
        Word(0x18ca654)=0;
    }
};
} // namespace launchsave

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return launchsave::Run<launchsave::Original>(argc>1 ? std::atoi(argv[1]):128,"loadgame32-");
}
