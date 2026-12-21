#include "vfs.h"
#include "script_state.h"
#include <cstdio>

namespace disk_lua {
using namespace disk32;
static script32::State* active;
static vfs32::Vfs* fs;
static std::string Eval(const char* script) {
    U L=active->Get();
    if (active->Run(script)!=0) {
        auto* message=reinterpret_cast<const char*>(Call(0x41b060,{},{L,U(-1)}));
        std::fprintf(stderr,"%s\n",message?message:"Lua failure");
        std::abort();
    }
    Call(0x46f8c0,{},{L,P("result")});
    auto* text=reinterpret_cast<const char*>(Call(0x41b060,{},{L,U(-1)}));
    if (!text) std::abort();
    std::string result(text);
    Call(0x426690,{},{L,1});
    if (active->Top()) std::abort();
    return result;
}
static void Begin() {
    auto* state=active=new script32::State;
    U L=state->Get();
    Call(0xecf870,{},{L,P("entry")});
    Call(0xecfeb0,{},{L,0,0});
    U result[2]{};
    if (Call(0x470970,{P("disk"),0,0,0,P(result),P(state->wrapper)})!=P(result) ||
        result[0]!=P(state->wrapper) || result[1]!=3) std::abort();
    Call(0x470a60,{},{L,2,3});
    if (state->Top()!=2 || Word(Word(L+0x20)-8)!=5) std::abort();
    Call(0x4709a0,{},{L,U(-10002)});
    if (state->Top() || Eval("result=entry[3]")!="disk") std::abort();
    for (U entry:{0x46fe40u,0x470060u,0x470500u,0x470620u,0x470740u,0x470840u}) {
        U prior=Word(0x1528288);
        U def=Call(entry);
        if (Word(0x1528288)!=def || Word(def+16)!=prior || Word(def+24)) std::abort();
        std::printf("%s\n%s\n",reinterpret_cast<const char*>(Word(def+4)),reinterpret_cast<const char*>(Word(def+12)));
        Call(Slot(def,0),{0,def},{P(state->wrapper)});
    }
    SetImport(0x10c556c,reinterpret_cast<void*>(FileTimeToLocalFileTime));
    SetImport(0x10c5568,reinterpret_cast<void*>(FileTimeToSystemTime));
    fs=new vfs32::Vfs({},".");
    fs->Add("tmp_disklua","/",true);
    fs->Add("tmp_disklua/zip.scd","/zip",false);
}
static void End() { delete active; delete fs; }
} // namespace disk_lua
#include "../disklua_script.inc"
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    vfs32::Prepare(nullptr);
    int status=disk_lua::Run(argc>1 ? std::atoi(argv[1]) : 128);
    disk32::Finish();
    return status;
}
