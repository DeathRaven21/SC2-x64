#include "entity_category.h"
#include "range_renderer.h"
#include "../overlaylua_fixture.h"

namespace overlaytest {
using bvser32::Word;
struct Original {
    range32::Renderer renderer;
    U session[0x544/4]{};
    script32::State vm;
    Original() {
        Call(0x1066540);Call(0x1066560);
        Call(0x5d5240);Call(0x106a3b0);
        Call(0x106b300);
        for (U i=0x106b320;i<0x106b370;i+=16) Call(i);
        Call(0x500e80,{0x1528284,0,0,0,0,P(vm.wrapper)});
        Check(vm.Top()==1);
        Call(0x426690,{},{vm.Get(),1});
        Word(0x18ca588)=renderer.address-0x1a0;
        Call(0x108b470);Call(0x108b480);
        for (U p=Word(0x1528298);p;p=Word(p+16))
            std::printf("%s %s %s\n",reinterpret_cast<char*>(Word(p+4)),reinterpret_cast<char*>(Word(p+8)),
                        reinterpret_cast<char*>(Word(p+12)));
    }
    void Apply(bool active) {
        Word(0x18ca63c)=active?P(session):0;
        for (U p=Word(0x1528298);p;p=Word(p+16))
            Call(bvser32::Slot(p,0),{0,p},{P(vm.wrapper)});
        Check(!vm.Top());
    }
    void Category(const std::vector<U>& ordinals) {
        category32::Category category{};
        category.Init();
        for (auto ordinal:ordinals) category.Add(ordinal);
        U result[5]{};
        Call(0x5cfae0,{0,P(vm.wrapper)},{P(result),P(&category)});
        category.Reset();
        blueprint32::Set(vm.Get(),result,"units");
        blueprint32::Release(result);
    }
    void Script(const char* text) {
        Check(!vm.Run(text));
        Check(!vm.Top());
    }
    void Show() {
        auto& list=*reinterpret_cast<stats32::Vector<stats32::Text>*>(session+0x534/4);
        for (auto* p=list.begin;p!=list.end;++p) std::printf("[%s]",p->c_str());
        Call(0x9f17e0,{},{renderer.address,P(&list)});
        Print(renderer.Size());
        for (U j=0;j<renderer.Size();++j) {
            U filter=renderer.At(j);
            std::printf("[%s]",renderer.Name(filter).c_str());
            Print(Word(filter+40));
            for (U p=Word(filter+48);p!=Word(filter+52);p+=4) Print(Word(p));
            for (U k=0;k<16;++k) Print(Word(filter+72+4*k));
            Print(Word(filter+136)&255);
        }
    }
    ~Original() {
        Word(0x18ca63c)=0;
        Word(0x18ca588)=0;
        if (session[0x538/4]) Call(0xbbc8a0,{},{session[0x538/4]});
    }
};
} // namespace overlaytest

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    stats32::PrepareValues(true);
    blueprint32::Register();
    rules32::RegisterRules();
    category32::RegisterCategory();
    range32::Prepare();
    Call(0x1065f10);
    auto result=overlaytest::Run<overlaytest::Original>(argc,argv);
    Call(0x109b920);
    return result;
}
