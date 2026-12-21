#pragma once
#include "skirmishtypes_fixture.h"
#include "blueprint_catalog.h"

namespace skirmishbp {
using bptest::Environment;
using bptest::Check;
using U=uint32_t;

inline std::string trace;
inline int locks;
inline U Parse(const char* text) {
    trace+=bpdata::Text(text);
    return U(trace.size()%113);
}
inline void Category(bool helper,U count) {
    trace+=bpdata::U32(helper)+bpdata::U32(count);
}
inline std::string Input(U i,U k) {
    if (!i) return "{}";
    using skirmishtypes::Input;
    auto num=std::to_string(int(i%91)-45);
    auto id="'sample-id-for-test-"+std::to_string(i)+"'";
    std::string flag=i%3 ? "true":"false";
    std::string list=i%4 ? "{'short',"+id+",'last'}":"{}";
    std::string data="{Source='/a/b.bp',BlueprintId="+id+",Description='AI',";
    if (k<4) {
        std::string conditions=i%6 ? "{{"+Input(i,0)+",{ConditionCategoryStringTwo='AIR'}},{},"
            "{{ConditionCategoryStringOne='LAND'},{}}, {"+Input(i+1,0)+"}}":"{}";
        data+="BasePriority="+num+",AnnounceItem=true,InstanceCount=8,MaxInstanceCount=17,"
            "MinDifficultyLevel=-7,AnnounceFail="+flag+",SkirmishResourceType='Expansion',"
            "DebugItem=true,ItemGroups="+list+",SharedInstanceCount="+id+",Conditions="+conditions+",";
    }
    switch (k) {
    case 1:
        data+="BuilderIds="+list+",UnitToBuild="+id+",PlatoonBehavior='EngineerPatrol',"
            "BuildLocation='MassPoint',ThreatType='Naval',NumThreatRings=3,ThreatMinimum=-4,"
            "ThreatMaximum=7,CategoryCheck='AIR',CategoryCheckRadius=2.5,CategoryCheckMinimum=-3,"
            "CategoryCheckMaximum=14,Alliance='Ally',UnitBuildDistanceMaximum=100.25,"
            "BuildRelative='CenterPoint',ThreatCheckType='Route',NumJumps=12,JumpSize=6,"
            "BufferSize=3,UnitIds="+list+",UnitIdsMaximumCount=11,UnitIdsMinimumCount=1,StartupItem="+flag;
        break;
    case 2:
        data+="FactoryType="+id+",Platoons={{"+Input(i,1)+",{}},{},{"+Input(i+3,1)+"}}";
        break;
    case 3:
        data+="PlatoonTemplate="+id+",PlatoonBehavior='Hunt',AlternatePlatoonBehavior='NavalHunt'";
        break;
    case 4: {
        std::string value[]={"false","true","0",id,"{inner="+list+",t=true,x=-2.5}"};
        data+="Events={"+Input(i,2)+",{}},ResponseType='SetFlag',AnnounceResponse="+flag+
            ",ResponseScope='Base',ResponseCountMaximum="+num+",ResponseGroups="+list+
            ",ResponseData="+value[i%5];
        break;
    }
    case 5:
        data+="BaseItemGroups="+list+",ListItems="+flag+",MaxEngineers="+num+",MinMassPercentFull=.375";
        break;
    case 6:
        data+="ArchetypeResponseGroups="+list+",StartingBases={'one'},ExpansionBases="+list+
            ",ResearchPlans={"+Input(i,3)+",{}},ExpansionRange=42.25,EconomyPlan={"+Input(i,4)+
            "},UseStartEngineerItems="+flag+",PlatoonPlan={"+Input(i,5)+",{},"+Input(i+1,5)+"}";
        break;
    }
    return data+"}";
}
inline void DumpArchive(FILE* f) {
    std::rewind(f);
    for (int c;(c=std::fgetc(f))!=EOF;) std::printf("%02x",c);
    std::puts("");
    std::rewind(f);
}
void Setup(bool);
std::string Apply(Environment&,Environment&,U kind);
void Archive(int);
void Finish();
inline int Run(int argc,char** argv) {
    bool binary=bptest::InputMode(argc,argv);
    int n=argc>1 ? std::atoi(argv[1]):128;
    Setup(binary);
    {
        Environment source,dest;
        if (binary) {
            std::string path,kind;
            const char* names[]={"Item","Engineer","Factory","Form","Response","Base","Archetype"};
            while (source.Next(path,kind)) {
                U k=0;
                while (k<7 && "Skirmish"+std::string(names[k])+"Blueprint"!=kind) ++k;
                if (k==7) return 3;
                bptest::Print(Apply(source,dest,k),true);
            }
        } else for (int i=0;i<n;++i) for (U k=0;k<7;++k) {
            source.Synthetic(Input(i,k));
            bptest::Print(Apply(source,dest,k),false);
        }
    }
    if (!binary) Archive(n);
    Finish();
    return 0;
}
} // namespace skirmishbp
