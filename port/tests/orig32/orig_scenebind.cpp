#include "custom_ai_options.h"
#include "vector_length.h"
#include "../scenebind_fixture.h"
#include <array>

namespace scenebind {
using bvser32::Word;
using Text=stats32::Text;
constexpr U table=0x18f2450;
template<U Code> bool __cdecl Invoke(U* widget,U* event,Text arg) {
    auto text=std::string(arg.c_str(),arg.size);
    Call(0xb27220,{0,0,0,0,P(&arg)});
    Check(!arg.size && arg.capacity==15);
    if (text=="remove") Call(0xb27250,{0,0,P("action")});
    return Trace(Code,widget[1],*event,text);
}

struct Original {
    U widget[32]{};
    customaioptions::Tree map{table,0,0xb2c710,0xb2efe0,0xb2e030,0xb2acc0,0xb2aca0};
    explicit Original(U i) {
        Call(0xb2c7d0,{0,0,0,0,table});
        Call(0xb129f0,{0,0,0,0,P(widget)+0x34});
        widget[1]=i;
        Check(!Size() && Call(0xb2ac40,{table})==map.End());
        Check(Call(0xb2ace0,{table})==map.End()+8);
        Check(Call(0xb2acf0,{table})==map.End()+4);
    }
    U Size() const { return map.Size(); }
    void Bind(const std::string& name,U code) {
        static const auto calls=std::array{scenebind::Invoke<0>,scenebind::Invoke<1>,scenebind::Invoke<2>,scenebind::Invoke<3>};
        Call(0xb27110,{0,0,0,0,0,P(name.c_str())},{P(reinterpret_cast<void*>(calls[code]))});
    }
    void Unbind(const std::string& name) { Call(0xb27250,{0,0,P(name.c_str())}); }
    void Append(const std::string& name,const std::string& arg,U event) {
        Text item[2]{};
        U list[4]{};
        Call(0xb11ae0,{P(item)});
        Call(0x405770,{0,P(item)},{P(name.data()),U(name.size())});
        Call(0x405770,{0,P(item+1)},{P(arg.data()),U(arg.size())});
        Call(0xb12690,{P(list)},{P(item)});
        Call(0xb11d70,{0,P(widget)},{event,list[0],list[1],list[2],list[3]});
        Call(0xb11b00,{0,0,0,0,P(item)});
    }
    bool Invoke(const std::string& name,const std::string& arg,U type) {
        U event[15]{type};
        return Call(0xb27300,{0,0,P(name.c_str()),0,0,P(arg.c_str())},{P(widget),P(event)})&255;
    }
    bool Submit(U type) {
        U event[15]{type};
        return Call(0xb11cf0,{0,P(widget)},{P(event)})&255;
    }
    ~Original() {
        std::string prior;
        map.Each([&](U node) {
            auto* name=reinterpret_cast<Text*>(node+12);
            std::string key(name->c_str(),name->size);
            Check(prior<=key);
            prior=key;
        });
        if (Size()>=3) map.Erase(1,Size()-1);
        Call(0xb12c10,{P(widget)+0x34});
        Call(0xb25d70,{table});
        Check(!map.Size() && !map.End());
    }
};
} // namespace scenebind
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    vector32::Cleanup(0xb2c850,{0xb2c8bd});
    scenebind::Check((vector32::Read(0xb2c8c1)&255)==0xe8 && 0xb2c8c6+vector32::Read(0xb2c8c2)==0xbbc8a0);
    int result=scenebind::Run<scenebind::Original>(argc,argv);
    HookJump(0xf0dc2a,reinterpret_cast<void*>(vector32::CaptureThrow));
    vector32::expectedMessage="map/set<T> too long";
    unsigned full[]{0,0,0x7fffffe};
    Call(0xb2aa90,{0,0,0,0,0,P(full)},{0,1,0});
    scenebind::Check(vector32::captured);
    std::puts(vector32::expectedMessage);
    return result;
}