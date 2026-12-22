#pragma once
#include "uidialog_fixture.h"

namespace uidialog {
inline void Display(int scene,bool open,bool initialized,U step,U remaining) {
    std::printf(" %d/%d%d/%u/%x",scene,open,initialized,step,remaining);
}
template<class Probe> int StateCases(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):4096;
    for (U i=0;i<count;++i) {
        std::printf("%u",i);
        Probe p(Case{i});
        p.Inspect();
        p.Initialize();
        p.Inspect();
        p.Show();
        p.Inspect();
        if (i%3==0) {
            p.ShowText();
            p.Inspect();
        }
        p.Visible(false);
        p.Close();
        p.Inspect();
        if (i%11==0) p.Close();
        std::putchar('\n');
    }
    return 0;
}
} // namespace uidialog
