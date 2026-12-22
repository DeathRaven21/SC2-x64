#pragma once
#include <cstdio>
#include <cstdlib>

namespace fronthost {
using U=unsigned;
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"fronthost %d\n",line);std::abort(); }
}
inline void ShowClose(bool mode,bool attached,bool stored) {
    std::printf(" c%d%d%d",mode,attached,stored);
}
template<class Probe> int Run(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):256;
    for (U i=0;i<n;++i) {
        std::printf("%u",i);
        {
            Probe host;
            Check(!host.Reset());
            host.Close();
            host.Create();
            host.Show();
            if (i%3==0) {
                host.Other();
                Check(!host.Reset());
                host.Show();
                host.Close();
                host.Show();
                host.RemoveOther();
                host.Create();
            } else if (i%3==1) {
                Check(!host.Reset());
                host.Close();
                host.Create();
            }
            host.Attach();
            host.Show();
            host.Host(i&2);
            host.Show();
            host.Cancel();
            host.Show();
            host.Listen();
            if (i&4) host.Listen();
            for (bool v:{bool(i&1),false,true}) {
                host.Notify(v,i*6959);
                host.Show();
                if (i&8) host.Cancel();
            }
            if (i&16) host.Close();
            else Check(host.Reset());
            host.Show();
            Check(!host.Reset());
        }
        std::putchar('\n');
    }
    return 0;
}
} // namespace fronthost
