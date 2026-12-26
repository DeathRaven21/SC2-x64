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
static U managerResult=0x12341234;
static bool useCurrent=false;
static U __cdecl ManagerFactory(U,U) { return managerResult; }
static bool __cdecl HasManager() { return useCurrent; }

static bool insertOpen=false;
static U scenarioCalls;
static const std::string* currentName;
static U activeManager=0x12341234;

// This Lua entry in the PC image constructs the reader and immediately
// consumes its session with archive +0x1c still null. Supply the exact Open
// call used by the adjacent front-end loader, before the session read.
extern "C" __attribute__((used)) void __cdecl InitializeSavedReader(U p) {
    if (insertOpen) {
        Check(!Word(p+0x1c));
        Check(Call(0xa777e0,{},{p})&255);
        insertOpen=false;
    }
}
static __attribute__((naked)) void AfterConstructor() {
    asm volatile("pushl %esi; call _InitializeSavedReader; addl $4,%esp;"
                 "movl 0x10(%esp),%ecx; popl %edi; pushl $0xa77601; ret");
}

static U __thiscall ManagerSettings(U manager,U p) {
    Check(manager==activeManager);
    *reinterpret_cast<unsigned char*>(p+0xdd)=anires::sequence&1;
    return p;
}
static void Scenario(char* kind,char* path,bool ownsManager) {
    Check(!std::strcmp(kind,"scenario") && path==*currentName);
    Check(ownsManager==(managerResult && !(anires::sequence&1)));
    ++scenarioCalls;
    Call(0xefe003,{},{P(kind)});
    Call(0xefe003,{},{P(path)});
}
static void __stdcall Standard(char* kind,char* path,U manager) {
    Check(manager==managerResult);
    Scenario(kind,path,false);
}
static void __stdcall Managed(char* kind,char* path) { Scenario(kind,path,true); }
static void __cdecl Log(const char*,...) {}
static const char* __thiscall Message(void*) { return "save load failure"; }

// Execute the handler bodies on synthetic exception records. No MSVC
// exceptions or unwinding pass through the compiler used by this test.
static __attribute__((naked)) U __cdecl Handler(U,U*) {
    asm volatile("pushl %ebp; pushl %ebx; pushl %esi; pushl %edi;"
                 "movl 24(%esp),%ebp; call *20(%esp);"
                 "popl %edi; popl %esi; popl %ebx; popl %ebp; ret");
}
static void ProbeErrors(script32::State& state) {
    U table[]={0,U(Message)};
    struct Error { U type,space[9]; reftest::Text code; } error;
    error.type=P(table);
    saveheader::Assign(P(&error.code),"LocalizedFailureName");
    U storage[40]{};
    U* bp=storage+24;
    bp[2]=P(state.wrapper);
    bp[-9]=bp[-10]=P(&error);
    for (bool named:{true,false}) {
        auto L=state.Get();
        Call(0xecf870,{},{L,P("test")});
        Check(Handler(named?0xa78617:0xa78694,bp)==(named?0xa7866fu:0xa786f4u));
        Check(state.Top()==(named?3:4));
        U flag=Word(L+0x24)+8;
        Check(Word(flag)==1 && !Word(flag+4));
        auto text=[&](U pos){ return reinterpret_cast<char*>(Call(0x41b060,{},{L,pos})); };
        Check(!std::strcmp(text(3),named?"LocalizedFailureName":"InternalError"));
        if (!named) Check(!std::strcmp(text(4),"save load failure"));
        Call(0x426690,{},{L,U(state.Top())});
    }
    reftest::Text path,code,detail;
    saveheader::Assign(P(&path),"fake");
    bp[2]=P(&path);bp[3]=P(&code);bp[4]=P(&detail);
    bp[-14]=bp[-13]=P(&error);
    Check(Handler(0xa7a1b3,bp)==0xa7a1fc && saveheader::Text(P(&code))=="LocalizedFailureName");
    Check(Handler(0xa7a25d,bp)==0xa7a1fc && saveheader::Text(P(&detail))=="save load failure");
}

static void LoadCallbacks(const std::string& path,U i) {
    script32::State state;
    Word(0x18ca654)=P(state.wrapper);
    auto form=Word(0x1528298);
    Check(Word(form+0x14)==0xa78440 && Word(form+0x18)==0);
    Check(form==0x18f05e4 && !std::strcmp(reinterpret_cast<char*>(Word(form+4)),"LoadSavedGame"));
    Check(!std::strcmp(reinterpret_cast<char*>(Word(form+12)),"bool LoadSavedGame(filename)"));
    Call(Slot(form,0),{0,form},{P(state.wrapper)});
    ProbeErrors(state);
    closed=0;
    scenarioCalls=0;
    currentName=&path;
    auto verify=[&](U expected) {
        U root=Word(0x18f069c);
        Check(root && Word(0x18ca630)==1 && !closed);
        Check(Word(root+0x2c)==expected && !Word(root+0x30) && !(Word(root+0x24)&0xffffff));
        U info=Word(root+0x1c);
        Check(info && saveheader::Text(root)==saveheader::Name(i,21) && Word(info+0x68)==U(Focus(i)));
        reftest::Text tail;
        Call(0xa7d2b0,{0,0,0,0,Word(info+0x9c)},{P(&tail),0});
        Check(saveheader::Text(P(&tail))==saveheader::Name(i,35));
        Word(0x18f069c)=0;
        Call(0xa75020,{P(&root)});
        Check(closed==1);
        closed=0;
    };
    insertOpen=true;
    Word(0x18ca630)=9;
    Check(!state.Run(("assert(LoadSavedGame('"+path+"'))").c_str()));
    Check(!insertOpen && !scenarioCalls && !state.Top());
    verify(activeManager);
    reftest::Text name,code,detail;
    Word(0x18ca630)=9;
    saveheader::Assign(P(&name),path);
    Check(Call(0xa7a020,{},{P(&name),P(&code),P(&detail)})&255);
    Check(scenarioCalls==1 && !code.size && !detail.size);
    verify(activeManager);
    Word(0x18f60b4)=0x45674567;
    managerResult=0;
    for (bool enabled:{true,false}) {
        useCurrent=enabled;
        Word(0x18ca630)=9;
        Check(Call(0xa7a020,{},{P(&name),P(&code),P(&detail)})&255);
        verify(enabled?0x45674567:0);
    }
    managerResult=activeManager;
    Word(0x18f60b4)=0;
    saveheader::Assign(P(&name),path+".absent");
    Word(0x18ca630)=9;
    Check(!(Call(0xa7a020,{},{P(&name),P(&code),P(&detail)})&255));
    Check(saveheader::Text(P(&code))=="InvalidFormat" && !detail.size);
    Check(!Word(0x18f069c) && Word(0x18ca630)==9 && scenarioCalls==3);
    Word(0x18ca654)=0;
    currentName=nullptr;
    std::printf("load %u %u\n",i,scenarioCalls);
}

struct Original {
    script32::Runtime runtime;
    Original() {
        clients::Init();
        Call(0x1066560);
        Call(0x108cfc0);
        HookJump(0xa775fc,reinterpret_cast<void*>(AfterConstructor));
        HookJump(0xaea870,reinterpret_cast<void*>(HasManager));
        HookJump(0xad82d0,reinterpret_cast<void*>(ManagerSettings));
        HookJump(0xc4b710,reinterpret_cast<void*>(Standard));
        HookJump(0xc4b5d0,reinterpret_cast<void*>(Managed));
        HookJump(0xb7d2b0,reinterpret_cast<void*>(Log));
        saveheader::Register();
        for (U f:{0x106b3a0,0x106b3c0,0x108d660,0x108d680,0x108d8a0,
                  0x108ea30,0x108ea50,0x108ea90,0x108eab0,0x108eaf0,0xb661b0,0xac9b90}) Call(f);
        HookJump(0xf04fcd,reinterpret_cast<void*>(&Open));
        HookJump(0xf00d0b,reinterpret_cast<void*>(&Close));
        HookJump(0xad5420,reinterpret_cast<void*>(&ManagerFactory));
        U incomplete=0;
        Call(0xa7aaa0,{P(&incomplete)});
        incomplete=Call(0xefe00e,{},{0xb0});
        Call(0x5e4ef0,{},{incomplete});
        Word(incomplete)=0x135f758;
        for (U offset=0x9c;offset<0xb0;offset+=4) Word(incomplete+offset)=0;
        Check(Slot(incomplete,0)==0x5e56a0);
        Call(0xa7aaa0,{P(&incomplete)});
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
        sessionser::Shared copy,alias;
        auto uses=Word(session.control+4);
        Check(Call(0xa77d60,{P(&copy),P(&session)})==P(&copy));
        Check(copy.ptr==session.ptr && copy.control==session.control && Word(session.control+4)==uses+1);
        Check(Call(0xa7e1a0,{P(&alias),P(&copy)})==P(&alias));
        Check(alias.ptr==copy.ptr && alias.control==copy.control && Word(session.control+4)==uses+2);
        Call(0xa79830,{P(&alias)});
        alias={};
        for (int repeat=0;repeat<2;++repeat) {
            Check(Call(0xa79870,{P(&copy),0,0,0,P(&alias)})==P(&alias));
            Check(alias.ptr==copy.ptr && alias.control==copy.control && Word(session.control+4)==uses+2);
        }
        Call(0xa79830,{P(&alias)});
        Check(Word(session.control+4)==uses+1);
        Check(Call(0xa77d80,{},{p,P(&root),manager,copy.ptr,copy.control})==P(&root));
        Check(root && !Word(p+0x1c));
        U holder=Word(root+0x20);
        Check(holder && Slot(holder,3)==0xa7e670 && !Call(Slot(holder,3),{0,holder},{0x153bbbc}));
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
            U army[8]{},inserted[3]{},id=96+j;
            Check(Call(0xa76bb0,{armies+j*32,0,0,0,P(army)})==P(army));
            Call(0x404650,{0,0,0,0,id,P(inserted)},{P(army)});
            Check((Call(0x4045a0,{0,0,P(army)})&255) && (Call(0x4045a0,{0,id,P(army)})&255));
            Check(!(Call(0x4045a0,{0,id,armies+j*32})&255));
            Call(0x402df0,{0,P(army)});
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
        if (i<42 || i%16==0) LoadCallbacks(path,i);
    }
};

// Optional private comparison using a supplied PC skirmish. The byte stream
// includes seat data. Keep the output local and compare it as binary.
// Only the map, seat tables and local command-source layout leave the reader.
static void Describe(const char* stage,U root,U fresh) {
    U p=Word(root+0x1c), seats=Word(fresh+0xa4);
    const auto n=(Word(fresh+0xa8)-seats)/28;
    auto armies=Word(p+0x48);
    Check(n>=2 && n<=8 && (Word(p+0x4c)-armies)==n*32);
    Check(Word(root+0x30)==0);
    auto c=Word(root+0x28);
    Check(c && Call(0x5db790,{0,c})==1);
    auto map=saveheader::Text(root);
    std::printf("%s map %s seats %u local %u\n",stage,map.c_str(),n,Word(root+0x30));
    for(U i=0;i<n;++i) {
        auto block=saveheader::Text(seats+28*i);
        U set=armies+i*32;
        Check((Call(0x4045a0,{0,0,set})&255) && Call(0x4012e0,{},{set})==1);
        std::printf("seat %u source 0 bytes %u\n",i,unsigned(block.size()));
        std::fwrite(block.data(),1,block.size(),stdout);
        std::putchar('\n');
    }
}
int ReadSlot(const std::string& path) {
    Original original;
    script32::State state;
    Word(0x18ca654)=P(state.wrapper);
    Check(!state.Run("__active_mods='old'"));
    closed=0;
    scenarioCalls=0;
    currentName=&path;
    reftest::Text name,error,detail;
    saveheader::Assign(P(&name),path);
    Word(0x18ca630)=9;
    auto ok=Call(0xa7a020,{},{P(&name),P(&error),P(&detail)})&255;
    if(!ok) {
        std::fprintf(stderr,"PC menu rejected save\n");
        return 3;
    }
    U root=Word(0x18f069c),p=Word(root+0x1c);
    Check(root && p && scenarioCalls==1 && !closed);
    U fresh=Word(p+0xa8);
    Check(fresh && !Word(root+0x30) && !(Word(root+0x24)&0xffffff));
    Describe("load",root,fresh);
    U session[0x568/4]{},s=P(session),copy[2]{};
    Word(0x18ca63c)=s;
    Word(0x18f069c)=0;
    Word(s+0x58)=15;
    saveheader::Assign(s+0x40,saveheader::Text(root));
    Word(s+0x4ac)=Word(p+0x58);
    Word(s+0x4b8)=Word(root+0x30);
    clients::Byte(s+0x4bd)=clients::Byte(root+0x24);
    Word(s+0x564)=Word(root+0x2c);
    Call(Slot(p,3),{0,p},{P(copy)});
    Check(copy[0] && copy[1]);
    Call(0xa80d00,{P(copy),0,0,0,s});
    Call(0x5e5560,{P(copy)});
    Call(0xa81390);
    Check(Word(0x18ca630)==12);
    Call(0xa82160);
    U next=Word(0x18f069c);
    Check(next && Word(next+0x1c)==Word(s+0x38));
    Describe("restart",next,Word(next+0x1c));
    Word(0x18f069c)=Word(0x18ca63c)=0;
    Call(0xa75020,{P(&next)});
    Call(0x5e5560,{s+0x38});
    Call(0x4034a0,{0,s+0x40});
    Call(0xa75020,{P(&root)});
    Check(closed==1);
    Word(0x18ca654)=0;
    currentName=nullptr;
    return 0;
}
} // namespace launchsave

int main(int argc,char** argv) {
    if (argc==4 && !std::strcmp(argv[1],"--slot")) {
        if (!LoadOriginal(argv[3])) return 2;
        return launchsave::ReadSlot(argv[2]);
    }
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return launchsave::Run<launchsave::Original>(argc>1 ? std::atoi(argv[1]):128,"loadgame32-");
}
