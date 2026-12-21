#include "script_state.h"
#include "statvalues.h"
#include <memory>

namespace scriptcolor {
using U=uint32_t;
static U W(U p) { return *reinterpret_cast<U*>(p); }
static std::unique_ptr<script32::State> state;
static std::string Start() {
    Call(0x1065f10);
    state=std::make_unique<script32::State>();
    U L=state->Get();
    U prior=W(0x1528288);
    U def=Call(0x1065f50);
    if (W(0x1528288)!=def || W(def+16)!=prior || W(def+24)) std::abort();
    std::printf("%s\n%s\n",reinterpret_cast<const char*>(W(def+4)),reinterpret_cast<const char*>(W(def+12)));
    Call(W(W(def)),{0,def},{P(state->wrapper)});
    if (state->Run("result=table.concat(EnumColorNames(),',')")) std::abort();
    Call(0x46f8c0,{},{L,P("result")});
    std::string names=reinterpret_cast<const char*>(Call(0x41b060,{},{L,U(-1)}));
    Call(0x426690,{},{L,1});
    if (state->Run("number=123456")) std::abort();
    Call(0x46f8c0,{},{L,P("number")});
    U number[5]{};
    Call(0x46f450,{0,P(number)},{P(state->wrapper),U(-1)});
    if (Call(0x4e72f0,{0,0,0,0,P(number)})) std::abort();
    Call(0x41f710,{0,P(number)});
    Call(0x426690,{},{L,1});
    return names;
}
static void Probe(const std::string& text,U seed) {
    U color=seed;
    int ok=Call(0x4e7160,{},{P(text.c_str()),P(&color)})&255;
    stats32::Text raw{};
    stats32::Init(raw,text.c_str());
    U fromText=Call(0x4e7330,{P(&raw)});
    Call(0x4034a0,{0,P(&raw)});
    U object[5]{},formatted[5]{};
    Call(0xecbc40,{0,P(object)},{P(state->wrapper),P(text.c_str())});
    U fromObject=Call(0x4e72f0,{0,0,0,0,P(object)});
    Call(0x4e7370,{},{P(formatted),P(state->wrapper),seed});
    if (Call(0x4e72f0,{0,0,0,0,P(formatted)})!=seed) std::abort();
    auto* output=reinterpret_cast<const char*>(Call(0xecd2d0,{0,P(formatted)}));
    std::printf("%d %08x %08x %08x %s\n",ok,color,fromText,fromObject,output);
    Call(0x41f710,{0,P(formatted)});
    Call(0x41f710,{0,P(object)});
    if (state->Top()) std::abort();
}
static void Finish() {
    state.reset();
    if (W(0x18cdc70)!=141) std::abort();
    // Cover the nonempty partial-erase path separately from startup's
    // full-tree destruction. No synthetic map entries escape this test.
    U head=W(0x18cdc6c),last=W(head+8),it=0;
    Call(0x4e7b10,{0,0,0,0,P(&it)},{W(head+4),last});
    if (it!=last || W(0x18cdc70)>=141 || !W(0x18cdc70)) std::abort();
    Call(0x109b920);
    if (W(0x18cdc70) || W(0x18cdc6c)) std::abort();
}
} // namespace scriptcolor
#include "../scrcolor_script.inc"
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    stats32::PrepareValues(true);
    return scriptcolor::Run(argc>1?unsigned(std::atoi(argv[1])):2048);
}
