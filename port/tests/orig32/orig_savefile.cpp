#include "saved_game.h"
#include "vector_unwind.h"
#include "session_save.h"
#include "gsm_game.h"
#include "../savefile_fixture.h"

namespace savefile {
using bvser32::Slot;
using bvser32::Word;

static U closes,gotManager;
static FILE* __cdecl Open(const char* path,const char* mode) { return std::fopen(path,mode); }
static FILE* __cdecl OpenWide(const wchar_t* path,const wchar_t* mode) { return _wfopen(path,mode); }
static int __cdecl Close(FILE* file) { ++closes; return std::fclose(file); }
static U __cdecl ManagerFactory(U game,U index) {
    ++gotManager;
    auto i=anires::sequence;
    if (Manager(i)) {
        Check(index==Index(i));
        gsmgame::Verify(game,i);
    } else {
        Check(!Word(game+0x20) && !Word(game+0xcc) && Word(game+0xfc)==500);
        Check(saveheader::Text(game+0xa0)=="demoralization");
    }
    return 0x400u+i;
}

struct Original {
    Original() {
        saveheader::Register();
        for (U f:{0x106b3a0,0x106b3c0,0x108d660,0x108d680,0x108d8a0,
                  0x108ea30,0x108ea50,0x108ea90,0x108eab0,0x108eaf0,0xb661b0,0xac9b90}) Call(f);
        HookJump(0xf0124c,reinterpret_cast<void*>(&Open));
        HookJump(0xf04fcd,reinterpret_cast<void*>(&OpenWide));
        HookJump(0xf00d0b,reinterpret_cast<void*>(&Close));
        HookJump(0xad5420,reinterpret_cast<void*>(&ManagerFactory));
        vector32::Cleanup(0xa7d660,{0xa7d6ce});
        U shared[2]{};
        Call(0xa7d660,{0,P(shared+1)},{0,0});
        auto owner=shared[1];
        Check(owner && Slot(owner,3)==0xa7df50);
        Check(Call(0xa7df50,{0,owner},{0x1570218})==owner+16);
        Check(!Call(0xa7df50,{0,owner},{0x15701fc}));
        Call(0xa79830,{P(shared)});
        Check(!closes);
    }
    ~Original() {
        gsmgame::Finish();
        sessionser::Finish();
        saveheader::Finish();
    }

    static void Write(FILE* f,U i) {
        saveheader::NewLaunch launch;
        if (saveheader::HasOriginal(i)) launch.Init(i);
        saveheader::Header h;
        h.Fill(i,launch.p);
        h.fields[0]=FileVersion(i);
        bvser32::Writer a(f);
        U s=P(&a),owner[2]{};
        Check(Call(0xa7cb20,{0,0,0,0,0,s},{P(&h),P(owner)})==s);
        Call(Slot(s,15),{0,s},{0});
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

    static void Read(const char* path,U i) {
        closes=gotManager=0;
        Check(bool(Call(0xa77030,{},{P(path)})&255)==HasBlock(i));
        U closed=closes;
        U reader[0x78/4]{};
        U p=P(reader);
        Check(Call(0xa775a0,{},{p,P(path)})==p);
        Check(saveheader::Text(p)==path && !Word(p+0x1c));
        for (int pass=0;pass<(Valid(i) ? 2:1);++pass) {
            Check(bool(Call(0xa777e0,{},{p})&255)==Valid(i));
            if (!HasBlock(i)) break;
            U archive=Word(p+0x1c);
            Check(archive && Word(p+0x20)==FileVersion(i));
            if (!Valid(i)) break;
            Check(saveheader::Text(p+0x24)==saveheader::Name(i,21));
            Check(Word(p+0x40)==saveheader::Focus(i));
            Check(saveheader::Text(p+0x54)==saveheader::Name(i,22));
            Check(Word(p+0x4c)-Word(p+0x48)==saveheader::Count(i)*28);
            for (U j=0;j<saveheader::Count(i);++j)
                Check(saveheader::Text(Word(p+0x48)+j*28)==saveheader::Name(i,j));
            U launch=Word(p+0x70);
            Check(bool(launch)==saveheader::HasOriginal(i));
            if (launch) Check(Word(launch+0xb0)==saveheader::Seed(i));
            sessionser::Shared session;
            Check(Call(0xa77ce0,{},{p,P(&session)})==P(&session));
            Check(session.ptr && session.control);
            auto& data=*reinterpret_cast<sessionser::Record*>(session.ptr);
            Check(data.version2);
            sessionser::Verify(data,sessionser::Expected(i));
            sessionser::Release(session);
            U manager=Call(0xa779c0,{0,0,0,0,0,p});
            Check(manager==0x400+i);
            reftest::Text tail;
            Call(0xa7d2b0,{0,0,0,0,archive},{P(&tail),0});
            Check(saveheader::Text(P(&tail))==saveheader::Name(i,35));
        }
        Call(0xa77760,{},{p});
        Check(gotManager==(Valid(i) ? 2u:0u));
        Check(closes==closed*(Valid(i) ? 3:2));
        std::printf("file %u %u\n",gotManager,Valid(i));
    }
};
} // namespace savefile

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return savefile::Run<savefile::Original>(argc>1 ? std::atoi(argv[1]):128,"savefile32-header.tmp");
}
