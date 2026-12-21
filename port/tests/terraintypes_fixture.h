#pragma once
#include "disk_fixture.h"
#include <direct.h>
#include <process.h>

namespace terrainlua {
using disk_fixture::U;
using disk_fixture::Save;
using disk_fixture::Bytes;

inline std::string Script(unsigned i) {
    std::string s="TerrainTypes = { {Token=800}, {TypeCode=260.5,Token=42,Blocking=true},"
        "{TypeCode=-1,Token=512,Blocking=0}, {TypeCode='11',Token=1},"
        "{TypeCode=21,Token=5,Blocking=false}, {TypeCode=false,Token=87},";
    for (U j=0;j<i%65;++j) {
        auto code=unsigned(j*3+4);
        s+="{TypeCode="+std::to_string(code)+",Token="+std::to_string(1000*i+j)+",Blocking=";
        s+=(j%3==0 ? "true" : j%3==1 ? "false" : "'yes'");
        s+="},";
    }
    if (i%4==1) s+="{TypeCode=220,Token=15,Blocking=true},";
    if (i%4==2) s+="{TypeCode=220,Token=16,Blocking=false},";
    if (i%4==3) s+="{TypeCode=220,Token=17},";
    return s+"}";
}

template<class VM> int Run(int n) {
    const std::string root="tmp_terraintypes_"+std::to_string(_getpid());
    const auto path=root+"/TerrainTypes.lua";
    Expect(!_mkdir(root.c_str()));
    {
        VM vm(root.c_str());
        for (int i=0;i<n;++i) {
            auto s=Script(i);
            Save(path.c_str(),Bytes(s.begin(),s.end()));
            vm.Read();
            Expect(vm.Size()==256);
            for (unsigned j=0;j<256;++j) {
                auto token=vm.Token(j);
                if (token || vm.Blocked(j))
                    std::printf("%u:%u:%u ",j,token,vm.Blocked(j));
            }
            std::putchar('\n');
            vm.CheckStack();
        }
    }
    Expect(!std::remove(path.c_str()));
    Expect(!_rmdir(root.c_str()));
    return 0;
}
} // namespace terrainlua
