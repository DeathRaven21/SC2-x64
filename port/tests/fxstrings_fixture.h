#pragma once
#include "aniresource_fixture.h"

namespace fxstrings {
using anires::Check;
using anires::U;
using Texts=std::vector<std::string>;

inline std::string Text(U n) {
    static const U sizes[]={0,1,7,15,16,17,22,23,32,51};
    std::string v(sizes[n%10],'a');
    for (U i=0;i<v.size();++i) v[i]=char('a'+(i+n)%26);
    if (n%7==3 && v.size()>3) v[2]=0;
    return v;
}
struct Data {
    U i;
    U Count() const { return (i*7)%13; }
    U Prior() const { return i%3==0 ? 0 : i%16+1; }
    bool Fill() const { return i%5==0; }
    bool Insert() const { return i%3 && Count()>=3; }
    bool Erase() const { return i%4 && Count()>=4; }
    Texts Expected() const {
        Texts result;
        for (U j=0;j<Count();++j) result.push_back(Text(i+j));
        if (Fill()) result.resize(result.size()+2,Text(i+5));
        if (Insert()) {
            auto first=result[0],second=result[1];
            result.insert(result.begin()+1,{first,second});
        }
        if (Erase()) result.erase(result.begin()+1,result.begin()+3);
        return result;
    }
};
inline void Storage(U count,U capacity,bool local) {
    std::printf("%u.%u.%u ",count,capacity,local);
}
} // namespace fxstrings
