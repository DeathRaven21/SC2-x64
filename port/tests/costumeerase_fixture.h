#pragma once
#include <cstdio>
#include <cstdlib>
#include <string>

namespace costumeerase {
using U=unsigned;
inline void Check(bool ok) { if (!ok) std::abort(); }
inline std::string Category(U id) {
    if (!id) return {};
    std::string key(1,char('A'+id));
    if (id%3==1) key+=" long category name";
    if (id%3==2) key.append("\0suffix",7);
    return key;
}
inline void Show(const std::string& s) {
    U id=s.empty()?0:U(s[0]-'A');
    Check(s==Category(id));
    std::putchar(int('A'+id));
}
template<class Driver> int Run(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):2048;
    U random=0x7a8290;
    auto next=[&]() {
        random^=random<<13;random^=random>>17;random^=random<<5;
        return random;
    };
    for (U i=0;i<count;++i) {
        Driver d(i);
        U keys=i%25;
        for (U j=0;j<keys;++j) {
            U id=i%3==0?j:i%3==1?keys-j-1:next()%25;
            d.Add(Category(id));
        }
        d.Dump();
        U operations=next()%16;
        for (U j=0;j<operations && d.Size();++j) {
            U n=d.Size(),first=next()%n,last=first+1;
            switch (next()%6) {
            case 0:first=0;last=1;break;
            case 1:first=n-1;last=n;break;
            case 2:last=first+next()%(n-first+1);break;
            case 3:first=last=n;break;
            case 4:if (j==5) { first=0;last=n; }break;
            }
            d.Erase(first,last);
            d.Dump();
        }
        std::putchar('\n');
    }
    return 0;
}
} // namespace costumeerase
