#pragma once
#include <cstdio>
#include <cstdlib>
#include <initializer_list>

namespace mauivars {
template<class Host> int Run(int argc,char** argv) {
    int count=argc>1?std::atoi(argv[1]):256;
    Host host;
    for (auto name:{"con_disableMouseEvents","ui_AutoAppendMode"}) host.Describe(name);
    host.Report();
    for (int i=0;i<count;++i) {
        host.Execute(i&1?"con_disableMouseEvents off":"con_disableMouseEvents true");
        host.Execute(i%3?"ui_AutoAppendMode 0":"ui_AutoAppendMode = 1");
        host.Report();
    }
    return 0;
}
inline void Values(bool mouse,bool append) { std::printf("%d %d\n",int(mouse),int(append)); }
} // namespace mauivars
