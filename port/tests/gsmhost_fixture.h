#pragma once
#include "disk_fixture.h"
#include <direct.h>
#include <process.h>

namespace gsmhost {
using U=unsigned;
using Byte=unsigned char;

inline void Check(bool value,int line=__builtin_LINE()) {
    if (!value) { std::fprintf(stderr,"gsmhost check %d\n",line);std::abort(); }
}
inline U Bits(float value) {
    U out;
    std::memcpy(&out,&value,sizeof(out));
    return out;
}
struct Input {
    U i;
    U Mode() const { return i%3; }
    bool First() const { return i%7==0; }
    bool Alt() const { return bool(i%2); }
    bool Ranked() const { return (i/7)%3==1; }
    bool Reject() const { return i%5==2; }
    bool Busy() const { return i%11==1; }
    bool Flag() const { return i%13==3; }
    bool Enabled() const { return i%10>1; }
    bool Profile() const { return i%17!=4; }
    bool Ready() const { return i%19>2; }
    U Id() const { return 125+i*11; }
    Byte Slot() const { return Byte(i%8); }
    Byte JoinMode() const { return Byte((i*19)&255); }
    float Value(U index) const {
        const float values[]={-900.f,0.f,-2005.25f,199.99f,200.f,200.01f,1500.f,1756.75f};
        return values[(i/2+index*3)%8];
    }
};
inline void Display(const char* label,U id,Byte slot,bool host,float value) {
    std::printf(" %s%u.%u.%u.%08x",label,id,slot,host,Bits(value));
}
template<class Test> int Run(int argc,char** argv) {
    std::setvbuf(stdout,nullptr,_IONBF,0);
    U n=argc>1?U(std::atoi(argv[1])):256;
    auto dir="tmp_gsmhost_"+std::to_string(_getpid());
    Check(!_mkdir(dir.c_str()));
    std::vector<std::string> paths;
    auto save=[&](const char* name,std::string code) {
        paths.push_back(dir+"/"+name);
        disk_fixture::Save(paths.back().c_str(),disk_fixture::Bytes(code.begin(),code.end()));
    };
    save("dataInit.lua","a='ARMY_1'");
    save("lobby.lua","ScenarioInfo={Configurations={standard={teams={{name='FFA',armies={a,'x','y'}}}}}}");
    {
        Test test(dir.c_str());
        for (U i=0;i<n;++i) {
            std::printf("%u",i);
            test.Step(Input{i});
            std::putchar('\n');
        }
    }
    for (auto& f:paths) Check(!std::remove(f.c_str()));
    Check(!_rmdir(dir.c_str()));
    return 0;
}
} // namespace gsmhost
