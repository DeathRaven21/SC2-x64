#pragma once
#include <cstdio>
#include <cstdlib>

namespace gsmlink {
using U=unsigned;
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"gsmlink check %d\n",line);std::abort(); }
}
template<class Client> int Run(int argc,char** argv) {
    std::setvbuf(stdout,nullptr,_IONBF,0);
    U count=argc>1?U(std::atoi(argv[1])):128;
    for (U i=0;i<count;++i) {
        std::printf("%u",i);
        {
            Client c(i);
            c.Show();
            for (U j=0;j<10;++j) {
                U action=(i*27+j*j+17*j+i/(1+j))%11;
                U slot=(i/(1+j)+j)%2;
                std::printf(" %u.%u",action,slot);
                bool result=c.Act(action,slot);
                std::printf("/%d",result);
                c.Show();
            }
        }
        std::putchar('\n');
    }
    return 0;
}
} // namespace gsmlink
