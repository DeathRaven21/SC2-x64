#pragma once
#include <cstdio>
#include <cstdlib>
#include <string>

namespace debugreg {
inline void Check(bool ok) { if (!ok) std::abort(); }
template<class Driver>
int Run(int argc,char** argv) {
    Driver::Init();
    unsigned count=argc>1 ? std::atoi(argv[1]) : 512;
    const unsigned sizes[]={0,1,7,14,15,16,17,31,48,91};
    for (unsigned n=0;n<count;++n) {
        Driver d(n);
        for (unsigned i=0;i<6;++i) {
            std::string label(sizes[(n+3*i)%10],char('a'+i));
            std::string help(sizes[(n/10+7*i)%10],char('A'+i));
            if ((n+i)%7==0 && !label.empty()) label[label.size()/2]=0;
            if ((n+i)%9==0 && !help.empty()) help[help.size()/2]=0;
            d.Set(i<3 ? i : (n>>((i-3)*2))%3,label.c_str(),help.c_str());
        }
        d.Show();
    }
    Driver::Finish();
    return 0;
}
} // namespace debugreg
