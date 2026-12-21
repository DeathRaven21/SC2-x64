#pragma once
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

namespace abilityenum {
struct Item { int value;std::string text; };
static std::vector<Item> tokens[4];
static void Check(bool ok) { if (!ok) std::abort(); }
static void Init();
static void Finish();
static std::string Lexical(unsigned type,int value);
static bool Parse(unsigned type,const std::string& s,int& value);
static int Run(unsigned n) {
    Init();
    for (unsigned i=0;i<n;++i) {
        const unsigned k=i%4;
        const auto& list=tokens[k];
        std::string text=list[i/4%list.size()].text;
        switch ((i/4)%9) {
        case 0:break;
        case 1:text+="|"+list[(i/3)%list.size()].text;break;
        case 2:text+="|0x10";break;
        case 3:text="EAUICTT_Neutral";break;
        case 4:text=std::to_string(i%82);break;
        case 5:
            for (auto& c:text) if (c>='A' && c<='Z') c=char(c+32);
            break;
        case 6:text+="|invalid";break;
        case 7:text=text.substr(text.find('_')+1);break;
        case 8:text="EAUICTT_Nuetral|EAUICTT_Prop";break;
        }
        int value=-321;
        const bool ok=Parse(k,text,value);
        std::printf("%u %s %d %d %s %s\n",k,text.c_str(),ok,value,
                    Lexical(k,value).c_str(),Lexical(k,int(i/4%36)-2).c_str());
    }
    Finish();
    return 0;
}
} // namespace abilityenum
