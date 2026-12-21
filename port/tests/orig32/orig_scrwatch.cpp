#include "script_state.h"
#include "scr_break.h"
#include "../scr_watch_fixture.h"
#include <memory>
namespace scr { inline void Print(const std::string& s) { std::puts(s.c_str()); } }

namespace scrwatch {
static U& W(U p) { return *reinterpret_cast<U*>(p); }
static U disk[23]{},fs[1]{},slots[5]{},head[3]{},node[3]{},thread[5]{};
static U stack[4]{},watch[4]{};
static std::unique_ptr<script32::State> script;
static void __cdecl Once() {}
static U __thiscall ToVirtual(U self,scr::Text* out,const char* path) {
    Check(self==P(fs));
    stats32::Init(*out,Resolve(path).c_str());
    return P(out);
}
static std::string Format(U value) {
    switch (W(value+4)) {
        case 0: return "nil";
        case 1: return W(value+8)?"true":"false";
        case 3: case 4: return reinterpret_cast<const char*>(Call(0xecd2d0,{0,value}));
        case 5: return "table";
        case 9: case 10: return "function";
        default: return "?";
    }
}
static void ValuesAt(int level,bool globals=false) {
    auto top=script->Top();
    if (globals) Call(0x4e9a10,{},{P(watch)});
    else Call(0x4e95d0,{},{U(level),P(watch)});
    Values values;
    for (U p=watch[1];p!=watch[2];p+=52) {
        Check(W(p)==0x1347224);
        const auto& name=scr::Read(*reinterpret_cast<scr::Text*>(p+4));
        if (Keep(name,globals)) values.push_back(name+'='+Format(p+32));
    }
    Show(values,globals,script->Top()-top);
    Call(0x41aed0,{},{script->Get(),U(top)});
}
static int __cdecl Trace(U L) {
    Check(L==script->Get());
    ++calls;
    Call(0x4e91e0,{},{P(stack)});
    for (U p=stack[1];p!=stack[2];p+=64) {
        const auto& f=*reinterpret_cast<const scr::Frame*>(p);
        ShowFrame(scr::Read(f.source),scr::Read(f.name),f.line);
    }
    ValuesAt(0);
    ValuesAt(1);
    ValuesAt(2);
    ValuesAt(99);
    ValuesAt(-1);
    ValuesAt(0,true);
    return 0;
}
static void Start() {
    script=std::make_unique<script32::State>();
    HookJump(0x47b920,reinterpret_cast<void*>(Once));
    W(0x18ca488)=P(disk);
    disk[22]=P(fs);fs[0]=P(slots);
    slots[4]=P(reinterpret_cast<void*>(ToVirtual));
    W(0x18cdcdc)=P(head);W(0x18cdce0)=1;
    head[0]=head[1]=P(node);
    node[0]=node[1]=P(head);node[2]=P(thread);
    thread[0]=0x134727c;thread[3]=P(script->wrapper);
    U def=Call(0x1065f60);
    W(def+20)=P(reinterpret_cast<void*>(Trace));
    Call(W(W(def)),{0,def},{P(script->wrapper)});
}
static void Execute(const char* text,const char* name) {
    Check(!script->Run(text,name));
    Check(!script->Top());
}
static void Finish() {
    W(0x18cdce0)=0;
    Call(0x4e91e0,{},{P(stack)});
    Call(0x4e95d0,{},{0,P(watch)});
    Call(0x4e9a10,{},{P(watch)});
    Check(stack[1]==stack[2] && watch[1]==watch[2]);
    for (auto* v:{stack,watch}) if (v[1]) Call(0xbbc8a0,{},{v[1]});
    script.reset();
}
} // namespace scrwatch
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    stats32::PrepareValues(true);
    return scrwatch::Run(argc>1?unsigned(std::atoi(argv[1])):256);
}
