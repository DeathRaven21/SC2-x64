#pragma once
#include "blueprint_vm.h"
#include "float_fixture.h"

namespace skirmishtypes {
using U=uint32_t;
inline void Check(bool ok) { if (!ok) std::abort(); }

inline std::string Input(U trial,U kind) {
    if (!trial) return "{}";
    auto n=std::to_string(int(trial%53)-26);
    std::string large="'oversized_string_"+std::to_string(trial)+"'";
    std::string name=trial%2 ? large:"'small'";
    std::string flag=trial%3 ? "true":"false";
    std::string values=trial%4 ? "{'alpha',"+name+",'omega'}":"{}";
    switch (kind) {
    case 0: return "{ConditionType='CategoryLessThan',ConditionStringOne="+name+
        ",ConditionStringTwo='two',ConditionIntegerOne="+n+",ConditionIntegerTwo=-42,ConditionFloat="+n+
        ".25,ConditionBool="+flag+",ConditionCategoryStringOne='LAND',ConditionCategoryStringTwo="+large+"}";
    case 1: return "{UnitId="+name+",NumToBuild="+n+"}";
    case 2: return "{EventType='ResearchUnlocked',RepeatType='TrueOnceRepeatTest',CategoryString="+name+
        ",Minimum="+n+",Maximum=42,NumRings=7,ThreatValue=-12,ThreatType='AntiAir',Alliance='Enemy',"
        "EventStrings="+values+",ResType="+large+"}";
    case 3: return "{ResearchItems="+values+",ACUResearchPriority="+n+
        ",LandResearchPriority=2,AirResearchPriority=3,NavalResearchPriority=4,StructureResearchPriority=7}";
    case 4: return "{MassCap="+n+".5,MassPercent=.5,ResourceType='LandUnits',EnergyCap=200,EnergyPercent=.75}";
    default: return "{PlatoonTaskType='EngineerReclaim',Aggressiveness="+n+".25}";
    }
}
template<class Session>
int Run(int argc,char** argv,const char* path) {
    Session::Setup();
    U n=argc>1 ? U(std::atoi(argv[1])):256;
    auto* file=std::fopen(path,"w+b");
    if (!file) return 2;
    {
        bptest::Environment vm;
        for (U i=0;i<n;++i) {
            Session s;
            for (U k=0;k<6;++k) {
                vm.Synthetic(Input(i,k));
                s.Test(vm,k);
            }
            s.Seed(i);
            int version=int(i%4)-1;
            std::rewind(file);
            s.Save(file,version);
            long count=std::ftell(file);
            Check(count>0);
            std::rewind(file);
            for (long j=0;j<count;++j) std::printf("%02x",std::fgetc(file));
            std::putchar('\n');
            std::rewind(file);
            s.Load(file,version,vm);
            Check(std::ftell(file)==count);
        }
    }
    std::fclose(file);
    std::remove(path);
    Session::Finish();
    return 0;
}
} // namespace skirmishtypes
