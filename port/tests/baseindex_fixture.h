#pragma once
#include "simarmy_fixture.h"
#include <map>
#include <string>

namespace baseindex {
using simarmy::U;
using simarmy::Require;
inline std::string DuplicateKey(U j) {
    return "Repeated strategic base name "+std::to_string(j/2);
}
template<class T> auto Entries(U i,T first,T second,bool repeated) {
    std::map<std::string,T> values;
    if (repeated) {
        values[DuplicateKey(0)]=first;
        values[DuplicateKey(2)]={};
        values[DuplicateKey(4)]=second;
    } else {
        for (U j=0;j<i%17;++j) {
            auto key=simarmy::Name(i+j*7)+std::string("\0slot",5)+std::to_string(j);
            values[key]=j%4==0 ? T{}:j%4==1 ? first:second;
        }
    }
    return values;
}
inline void Lexical(const std::string& text,bool present) {
    if (present) Require(text.size()>2 && text.front()=='[' && text.back()==']');
    else Require(text=="NULL");
}
} // namespace baseindex
