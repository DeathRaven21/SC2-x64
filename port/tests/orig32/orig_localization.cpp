#include "script_state.h"
#include "statvalues.h"
#include <cstdio>

using namespace script32;
static State* script;
static U Word(U address) { return *reinterpret_cast<U*>(address); }
static int Evaluate(const char* text) { return script->Run(text); }
static void Setup() {
    for (U ctor:{0x4a19e0u,0x4a1ae0u}) {
        U prior=Word(0x1528288);
        U def=Call(ctor);
        if (Word(0x1528288)!=def || Word(def+16)!=prior || Word(def+24)) std::abort();
        std::printf("%s %s %s\n",reinterpret_cast<const char*>(Word(def+4)),
                    reinterpret_cast<const char*>(Word(def+8)),
                    reinterpret_cast<const char*>(Word(def+12)));
        Call(Word(Word(def)),{0,def},{P(script->wrapper)});
    }
    if (Evaluate("assert(GetXboxLanguageId()=='us' and GetXboxLocaleRatingsId()=='')")) std::abort();
    U L=script->Get();
    Call(0xecf870,{},{L,P("sentinel")});
    U ref[5]{},copy[5]{};
    Call(0x46f450,{0,P(ref)},{P(script->wrapper),U(-1)});
    Call(0x4a1bb0,{0,0,0,0,P(copy),P(ref)});
    Call(0x4a1990,{P(ref)});
    Call(0x4a1990,{P(copy)});
    if (ref[0] || copy[0]) std::abort();
}

static auto Translate(const char* text) {
    stats32::Text output{};
    Call(0x4a1800,{0,P(script->wrapper),0,0,P(&output)},{P(text)});
    auto* sentinel=reinterpret_cast<const char*>(Call(0x4a1c90,{script->Get()}));
    if (script->Top()!=1 || std::strcmp(sentinel,"sentinel")) std::abort();
    return stats32::Take(output);
}

#include "../localization_script.inc"

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    Runtime runtime;
    State state;
    script=&state;
    return Run(argc>1 ? std::atoi(argv[1]) : 512);
}
