#pragma once
#include "entitybp.h"
#include "blueprint_catalog.h"

namespace physicalbp {
void Setup(bool binary);
std::string Apply(bptest::Environment&,bool projectile,int pass);
void Archive(int count);
void Finish();

inline std::string Input(int i,bool projectile) {
    if (i==0) return "{}";
    const char* meshes[]={"","/ROOT/UNITS/Example.MESH","../other.mesh",
                          "Mixed\\Path\\Item.MESH","./invalid/../local","mesh"};
    const char* icons[]={"","/unchanged","ready","missing_asset","partial"};
    std::string s=R"({Source="/Fx/Two/Test.bp",BlueprintId="Item\Name",SizeX=6.75,SizeZ=4.25,)"
                  R"(Description="demo",Defense={MaxHealth=511,Health=17},)";
    s+="StrategicIconName=[["+std::string(icons[i%5])+"]],";
    s+="Display={MeshBlueprint=[["+std::string(meshes[i%6])+"]],UniformScale=3.25,";
    if (projectile)
        s+=R"(MeshScaleRange=7.5,MeshScaleVelocity=-6.75,MeshScaleVelocityRange=3.5,
            CameraFollowsProjectile=true,CameraFollowTimeout=15.5,StrategicIconSize=2.5,
            StrategicIconIgnoreIntel=true},DevStatus="Extended status text",
            Physics={Acceleration=7.125,AccelerationRange=1.75,CollideEntity=false,
            CollideProjectile=true,CollideSurface=false,DestroyOnWater=false,VelocityAlign=false,
            UseGravity=false,LeadTarget=false,MinBounceCount=-2,MaxBounceCount=12,TurnRate=200,
            DirectionX=5,DirectionY=6,DirectionZ=7,DirectionXRange=11,DirectionYRange=22,
            DirectionZRange=33,Lifetime=49,PositionX=40,PositionY=50,PositionZ=60,TrackTarget=true,
            StayUpright=true,RotationalVelocity=3.5,RotationalVelocityRange=8.25,MaxZigZag=1.5}})";
    else
        s+=R"(},Physics={BlockPath=true,Destructable=true},Economy={EnergyValue=3,MassValue=1,
            AssociatedUnitBP="NotNormalized\UNIT",ReclaimTime=17.25}})";
    return s;
}
inline int Run(int argc,char** argv) {
    const bool binary=bptest::InputMode(argc,argv);
    Setup(binary);
    int n=argc>1 ? std::atoi(argv[1]) : 256;
    {
        bptest::Environment env;
        if (binary) {
            std::string path,kind;
            while (env.Next(path,kind)) {
                if (kind!="PropBlueprint" && kind!="ProjectileBlueprint") return 3;
                bptest::Print(Apply(env,kind=="ProjectileBlueprint",-1),true);
            }
        } else for (int i=0;i<n;++i) {
            env.Synthetic(Input(i,i%2==0));
            bptest::Print(Apply(env,i%2==0,i),false);
        }
    }
    if (!binary) Archive(n);
    Finish();
    return 0;
}
} // namespace physicalbp
