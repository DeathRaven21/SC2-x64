#pragma once
#include <cstdio>
#include <cstdlib>
#include <string>
namespace p4 {
inline void Output(const char* text) { std::printf("[%s]\n",text); }
template<class T> int Run(int n) {
    T vm;
    for (auto* name:{"p4_edit","p4_isopenedforedit"}) vm.Show(name);
    for (int i=0;i<n;++i) {
        std::string text=i%2 ? "p4_IsOpenedForEdit" : "p4_Edit";
        if (i&2) for (char& c:text) if (c>='a' && c<='z') c-=32;
        switch ((i/4)%6) {
            case 1:text+=" \"\"";break;
            case 2:text+=" /lua/foo.lua";break;
            case 3:text+=" 'a b' user";break;
            case 4:text+=" //files/... user more";break;
            case 5:text+="; p4_Edit x";break;
        }
        vm.Execute(text.c_str());
    }
    return 0;
}
} // namespace p4
