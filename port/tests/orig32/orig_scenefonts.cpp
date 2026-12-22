#include "script_state.h"
#include "custom_ai_options.h"
#include "vector_length.h"
#include "../scenefonts_fixture.h"

namespace scenefonts {
using bvser32::Word;
using Text=stats32::Text;
constexpr U table=0x18f24cc;
script32::State* state;
bool __cdecl Script(const char* path,U env) {
    if (!Load(path)) return false;
    U L=state->Get();
    Call(0x46f8c0,{},{L,P("fill")});
    Call(0x4267e0,{0,env});
    Check(!Call(0xececf0,{},{L,1,0,0}));
    return true;
}
struct FontData { Text family{};int size=0; };
struct Pair { Text key{};FontData value; };
void Values() {
    FontData font,copy;
    Call(0xb289e0,{P(&font)});
    Check(font.family.capacity==15 && !font.family.size);
    stats32::Init(font.family,"Long family name for standalone copy");
    font.size=-40;
    Check(Call(0xb28a20,{0,0,0,0,P(&copy),P(&font)})==P(&copy));
    Check(!std::strcmp(font.family.c_str(),copy.family.c_str()) && copy.size==-40);
    Call(0xb289f0,{0,0,0,0,P(&font)});
    Check(!font.family.size && font.family.capacity==15);
    struct { U name;FontData value; } raw{P("title"),copy};
    Call(0xb28a50,{0,0,0,0,P(&raw)});
    Check(!raw.value.family.size && raw.value.family.capacity==15);
    for (U i=0;i<2;++i) {
        struct { U links[3]{};Pair pair; } node;
        stats32::Init(node.pair.key,"a sufficiently long font name");
        stats32::Init(node.pair.value.family,"large typeface for menu");
        if (i) Call(0xb2f570,{P(&node)});
        else Call(0xb28a80,{0,0,0,0,P(&node.pair)});
        Check(!node.pair.key.size && !node.pair.value.family.size);
    }
    U rawNode=Call(0xb2e820);
    Check(rawNode);
    Call(0xb2d990,{rawNode});
}
struct Original {
    script32::State vm;
    U manager[13]{},cycle=0;
    customaioptions::Tree map{table,0,0xb2d6d0,0xb2f050,0xb2f6c0,0xb2f540,0xb2f520};
    Original() {
        state=&vm;
        manager[12]=P(vm.wrapper);
        Word(0x18ca5d0)=P(manager);
    }
    ~Original() { Word(0x18ca5d0)=0;state=nullptr; }
    void Eval(const std::string& code) { Check(!vm.Run(code.c_str()) && !vm.Top()); }
    U Size() { return map.Size(); }
    void Begin() {
        constexpr U ctors[]={0xb29c30,0xb2b730,0xb2d790};
        Call(ctors[cycle%3],{0,0,0,0,table});
        U first=0,last=0;
        Call(0xb2b760,{P(&first),table});
        Call(0xb29c90,{P(&last),table});
        Check(!Size() && first==last && last==map.End());
        Check(Call(0xb2b930,{table})==map.End()+4);
        Check(Call(0xb2d810,{table})==map.End());
    }
    void End() {
        std::string prior;
        map.Each([&](U p) {
            const auto& key=*reinterpret_cast<Text*>(p+12);
            Check(prior<=key.c_str());
            prior=key.c_str();
            U cursor=p,copy=0;
            Check(Call(0xb2b770,{table,0,0,0,P(&copy),P(&key)})==P(&copy) && copy==p);
            Call(0xb2f640,{0,0,0,0,P(&cursor)});
            Check(cursor==map.Step(p,map.next));
            U next=p,before=0;
            Check(Call(0xb2f040,{0,0,P(&next),0,P(&before)})==P(&before));
            Check(next==cursor && before==p);
        });
        if (Size()>=3) map.Erase(1,Size()-1);
        if (cycle&1) Call(0xb2e790,{table});
        constexpr U dtors[]={0xb25e00,0xb29c60,0xb2b940};
        Call(dtors[cycle++%3],{table});
        Check(!Size() && !map.End());
    }
    void Load(const char* code) {
        auto& language=*reinterpret_cast<Text*>(0x18f250c);
        stats32::Init(language,code);
        Call(0xb284f0);
        stats32::Take(language);
        Check(!vm.Top());
    }
    void Show(const char* key) {
        U value=Call(0xb279c0,{0,0,P(key)});
        if (value) Font(reinterpret_cast<Text*>(value)->c_str(),int(Word(value+28)));
        else std::printf(" -");
    }
};
} // namespace scenefonts
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    stats32::PrepareValues(true);
    HookJump(0x503090,reinterpret_cast<void*>(scenefonts::Script));
    vector32::Cleanup(0xb2d8d0,{0xb2d94b});
    scenefonts::Check(Call(0xb2e810)==0x4444444);
    scenefonts::Values();
    int result=scenefonts::Run<scenefonts::Original>(argc,argv);
    HookJump(0xf0dc2a,reinterpret_cast<void*>(vector32::CaptureThrow));
    vector32::expectedMessage="map/set<T> too long";
    scenefonts::U full[]={0,0,0x4444443};
    Call(0xb2b780,{0,0,0,0,0,P(full)},{0,1,0});
    scenefonts::Check(vector32::captured);
    std::puts(vector32::expectedMessage);
    return result;
}