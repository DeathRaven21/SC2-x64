#pragma once
#include <cstdio>
#include <cstdlib>
#include <string>

namespace specialmap {
using U=unsigned;
inline void Check(bool ok) { if (!ok) std::abort(); }

struct Trial {
    U i;
    U Size() const { return i%53; }
    U Index(U k) const {
        if (i%4==0) return k;
        if (i%4==1) return Size()-k;
        if (i%4==2) return k%3;
        return ((k+i)*0x4f751101u^(k*i*0x3e8aa81du))%61;
    }
    std::string Key(U k) const {
        const char* names[]={"profile","a longer profile name","X","x","0",".","..","\xc3\xa9"};
        return std::string(names[Index(k)%8])+std::to_string(Index(k));
    }
    std::string File(U k) const {
        return (k%5==2?"one.two.SC2SkirmishSaveGameDLC":"x.")+std::to_string(i+k);
    }
};
template<class Index> int Cases(int argc,char** argv) {
    U rounds=argc>1?U(std::atoi(argv[1])):512;
    for (U i=0;i<rounds;++i) {
        Trial t{i};
        Index data;
        for (U k=0;k<t.Size();++k) data.Add(t.Key(k),t.File(k));
        std::printf("%u ",i);
        data.Show();
        U n=data.Count(),start=(i/3)%(n+1),end=start+(i/7)%(n+1-start);
        data.Erase(start,end);
        data.Show();
        if (data.Count()) data.Erase(i%data.Count(),i%data.Count()+1);
        data.Show();
        data.Add(t.Key(2),t.File(2));
        if (i%2) data.Clear();
        data.Show();
        std::putchar('\n');
    }
    Index::Limit();
    return 0;
}
} // namespace specialmap