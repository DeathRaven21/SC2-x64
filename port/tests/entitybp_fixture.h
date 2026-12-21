#pragma once
#include "entitybp.h"

namespace entitybp {
void Setup(bool);
void Finish();
std::string Test(bptest::Environment&,bool);

inline std::string Input(int i) {
    if (!i) return "{}";
    const char* icons[]{"","/absolute","PARTIAL","missing_asset","tiny",
                        "unit_special","icon\\folder/UNIT","x:/drive/file"};
    std::string text="{SizeX="+std::to_string((i-40)*1.375f)+",SizeY="+std::to_string(i*.25f)+
        ",SizeZ="+std::to_string(i*1.75f)+",StrategicIconName=[["+icons[i%8]+"]],";
    if (i%3) text+=R"(Footprint={SizeZ=23,OccupancyCaps=7,Flags=1,MaxSlope=1.25},
                       AltFootprint={SizeX=5,MinWaterDepth=-0.75},)";
    if (i%4) text+="InertiaTensorY=5,InertiaTensorZ=2,InertiaTensorX="+std::to_string(i%3)+",";
    if (i%5) text+=R"(CollisionShape="Sphere",CollisionTestType="Unit",LifeBarRender=true,
                    ScriptModule="/lua/test/mockfile.lua",ScriptClass="x_class",LifeBarSize=9.5,
                    StrategicIconSortPriority=240,Categories={"A","B","C","a category with spaces"},
                    Description="demo",SelectionYOffset=-0.75,SelectionMeshScaleY=4,UseOOBTestZoom=17,)";
    return text+"}";
}

inline int Run(int argc,char** argv) {
    bool binary=bptest::InputMode(argc,argv);
    Setup(binary);
    bptest::Environment env;
    if (binary) {
        std::string path,kind;
        while (env.Next(path,kind)) {
            if (kind!="UnitBlueprint" && kind!="PropBlueprint" && kind!="ProjectileBlueprint") return 3;
            bptest::Print(Test(env,false),true);
        }
    } else {
        int n=argc>1 ? std::atoi(argv[1]) : 256;
        for (int i=0;i<n;++i) {
            env.Synthetic(Input(i));
            bptest::Print(Test(env,true),false);
        }
    }
    Finish();
    return 0;
}
} // namespace entitybp
