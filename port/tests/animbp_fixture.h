#pragma once
#include "abilitytypes_fixture.h"
#include "blueprint_data.h"
#include <cstdint>

namespace animtest {
using U=std::uint32_t;
inline void Check(bool condition) { if (!condition) std::abort(); }

inline std::string RawInput(int i) {
    std::string s="input={ScaName='/unit/path/animation.sca',Events={Events={";
    const char* triggers[]={"OnStart","OnLoop","OnFrame","OnEnd","AETT_OnLoop","bad"};
    const char* directions[]={"Forward","Reverse","Both","AED_Reverse"};
    const char* types[]={"PlayEffect","PlaySound","AnimStateEvent","LuaCallback","Offset"};
    for (int j=0;j<i%15;++j) {
        int k=i+j;
        if (k%11==0) { s+="{},"; continue; }
        s+="{Trigger='"+std::string(triggers[k%6])+"',Type='"+types[k%5]+"',Direction='"+directions[(i+2*j)%4]+
           "',Time="+std::to_string(k)+".25,Args={StringArg1='an argument that is longer than inline capacity',"
           "StringArg2='short',IntArg1="+std::to_string(i)+",IntArg2=-12,VectorArg1={x=-3.5,y=1.5,z=2}}},";
    }
    s+="}}";
    if (i%3) s+=",PlaybackSpeed=0.75,BlendInTime=2.25";
    return s+"}";
}
inline std::string PackInput(int i) {
    std::string s="input={RawAnimEntries={";
    int n=i%9;
    for (int j=0;j<n;++j) {
        s+="{RawAnimName='Units\\\\ANIM"+std::to_string(j)+"'";
        if (i%7!=0) {
            int weight=i%11==0 ? -j-1 : i%5==0 ? 0 : (i+3*j)%13;
            s+=",Likelihood="+std::to_string(weight);
        }
        s+="},";
    }
    return s+"}}";
}

template<class Driver> int Exercise(int argc,char** argv) {
    Driver test;
    test.Metadata();
    test.Run(abilitytypes::Format);
    if (argc>1 && std::string(argv[1])=="--input") {
        std::string path,kind;
        while (test.Read(path,kind)) {
            Check(kind=="RawAnimBlueprint");
            test.MakeRaw(path);
            test.LoadRaw();
            test.TraceRaw();
            test.DropRaw(false);
        }
        return 0;
    }
    int n=argc>1 ? std::atoi(argv[1]) : 256;
    for (int i=0;i<n;++i) {
        if (i%2==0) {
            test.MakeRaw("raw/"+std::to_string(i));
            test.Run(RawInput(i));
            test.LoadRaw();
            test.TraceRaw();
            test.Run(RawInput(i+7));
            test.LoadRaw();
            test.TraceRaw();
            test.DropRaw(i%4!=0);
        } else {
            test.MakePack("pack/"+std::to_string(i));
            test.Run(PackInput(i));
            test.LoadPack();
            test.TracePack(U(i)*0x72a36221u);
            test.Run(PackInput(i+4));
            test.LoadPack();
            test.TracePack(U(i)*0x71acu);
            test.DropPack(i%4!=1);
        }
    }
    return 0;
}
} // namespace animtest
