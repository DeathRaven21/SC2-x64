#pragma once
#include "mapcosts_fixture.h"
#include "ruledigest_fixture.h"
#include <array>
#include <cstdio>

namespace siminit {
using mapcosts::U;
using mapcosts::Require;
inline U trial=0;
inline unsigned Players() { return trial%6; }
inline unsigned Id(U j) { return (j*7+trial)%11; }
inline unsigned Pauses(U j) { return (j+trial)%10-1; }
inline std::string Name(U j) {
    return std::string(j&1u ? "Longer player label " : "P")+std::to_string(j+trial);
}
inline int Focus() { return int(trial%6)-1; }
inline const char* Language() { return trial&2 ? "FR" : "a-longer-language-name"; }
inline bool Trace() { return trial&1; }
inline bool NavigationTrace() { return trial&4; }
inline std::string order;
inline const char* Script(const char* path) {
    if (!std::strcmp(path,"/lua/simInit.lua")) {
        order+="i";
        return "assert(__language~=nil and stages=='CS') stages=stages..'I'";
    }
    Require(!std::strcmp(path,"/lua/system/saveload.lua"));
    order+="l";
    return "assert(stages=='CSI') stages=stages..'L'";
}
inline std::string Terrain() {
    order+="t";
    return "assert(stages=='CSIL' and __language=='"+std::string(Language())+"')";
}
inline ruledigest::Record Mesh() {
    return {"tester"+std::to_string(trial),float(trial%4),1.f+float(trial%8)/4,int(trial),bool(trial&4)};
}
inline void Show(U n) { std::printf("%u ",n); }
inline void Finish(const std::string& text) {
    Require(order=="CSilt" && text.empty()!=Trace());
    std::printf("%s %u\n",order.c_str(),U(text.size()));
    std::fwrite(text.data(),1,text.size(),stdout);
}
inline mapcosts::Case Case() {
    order.clear();
    mapcosts::Case sample;
    sample.Generate(1+trial%10);
    return sample;
}
} // namespace siminit
