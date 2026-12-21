#include "scr_source.h"
#include <memory>

namespace scrtabs {
using namespace scrwx;
static std::unique_ptr<tabs32::Source> source;
static void Start() {
    tabs32::PrepareSource();
    source=std::make_unique<tabs32::Source>();
}
static void Finish() { source.reset(); }
static void Act(U op,const std::string& name,int line) {
    U self=source->Self();
    Regs edi{0,0,0,0,0,self};
    Regs esi{0,0,0,0,self};
    stats32::Text text{};
    scrfile32::bytes=content;
    stats32::Init(text,(op>=7 && op<=9)?"needle":name.c_str());
    switch (op) {
    case 0: case 1: case 2: case 3:
        std::printf(" o%d",int(Call(0x4f7770,edi,{P(&text)})&255));break;
    case 4: Call(0x4f7a40,esi);break;
    case 5: edi.eax=P(&text);Call(0x4f79a0,edi);break;
    case 6: Call(0x4f7aa0,edi);break;
    case 7: Call(0x4f7b40,esi,{P(&text)});break;
    case 8: Call(0x4f7b70,esi,{P(&text)});break;
    case 9: Call(0x4f7ba0,esi,{P(&text)});break;
    case 10: Call(0x4f7bd0,{self},{U(line)});break;
    case 11: Call(0x4f7e50,edi);break;
    case 12: Call(0x4f7c30,edi,{0});break;
    case 13: Call(0x4f7c30,edi,{1});break;
    case 14: Call(0x4f7c60,edi,{P(&text),U(line)});break;
    case 15: Call(0x4f7cc0,{},{self});break;
    default: std::printf(" m%d",int(Call(0x4f7d20,edi,{P(&text),U(line)})&255));break;
    }
    Call(0x4f7970,{0,0,0,0,P(&text)});
    storage.clear();
}
static void Show() {
    Check(int(source->Size())==size);
    std::printf(" %d/%d:%s",active,size,source->Name().c_str());
    for (auto p:tabs32::pages) std::printf(" %d",int(W(p+0x150)));
}
} // namespace scrtabs
#include "../scrtabs_script.inc"
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    ClassicLocale32 locale;
    return scrtabs::Run(argc>1?unsigned(std::atoi(argv[1])):1024);
}
