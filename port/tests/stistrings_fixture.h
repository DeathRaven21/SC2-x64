#pragma once
#include "aniresource_fixture.h"
#include <algorithm>
#include <map>
#include <utility>

namespace stistr {
using anires::U;
using anires::Check;
using Pair=std::pair<std::string,std::string>;
using Map=std::map<std::string,std::string>;
inline std::vector<Pair> Inputs(U i) {
    std::vector<Pair> data;
    for (U k=0;k<(i*19+11)%24;++k) {
        U id=(k*13+i)%17;
        std::string key;
        if (id==1 || id==2) key=std::string("a\0",2)+char('a'+id);
        else if (id==3) key="a";
        else if (id==4) key="A";
        else if (id) key=std::string((i+id*3)%32,char(0x78+id))+std::to_string(id);
        std::string text((i*7+3*k)%48,char('A'+k%26));
        if (k%2) text+=std::string("\0X",2)+std::to_string(i);
        data.emplace_back(key,text);
        if (!(k%3)) data.emplace_back(key,"duplicate");
    }
    return data;
}
inline Map Expected(U i) {
    Map out;
    for (auto& entry:Inputs(i)) out.insert(entry);
    return out;
}
inline void Raw(FILE* f,U i) {
    auto data=Inputs(i);
    U count=U(data.size());
    Check(std::fwrite(&count,4,1,f)==1);
    for (auto& entry:data) for (auto* s:{&entry.first,&entry.second}) {
        U n=U(s->size());
        Check(std::fwrite(&n,4,1,f)==1);
        Check(std::fwrite(s->data(),1,n,f)==n);
    }
}
inline void Print(const std::string& text,U size) {
    auto tail=text.substr(text.rfind(", size="));
    Check(tail==", size="+std::to_string(size));
    std::printf("%s\n",tail.c_str());
}
} // namespace stistr
