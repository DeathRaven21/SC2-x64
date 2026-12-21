#pragma once
#include "entitybp.h"
#include "flatten_tree.h"
#include "blueprint_catalog.h"

namespace unitbp {
using bptest::Check;
using bptest::Environment;
using bpdata::U32;
using U=std::uint32_t;
void Setup(bool binary);
std::string Apply(Environment&,int);
void Archive(int count);
void Finish();

struct Footprint {
    unsigned char sizeX,sizeZ,caps,flags;
    float slope,minWater,maxWater;
};
static_assert(sizeof(Footprint)==16);
template<class T> std::string Bytes(const T& value) {
    return {reinterpret_cast<const char*>(&value),sizeof value};
}

struct Trace {
    std::string log;
    unsigned checks=0,lookups=0;
    int trial;
    Footprint selected[2]{};
    explicit Trace(int i) : trial(i) {}
    int Match(Footprint f,const char* name) {
        log+="floor("+Bytes(f)+name+")";
        int index=checks++%2;
        if (trial<0 || (trial+3*index)%5<2) return -1;
        selected[index]={static_cast<unsigned char>(index+3),static_cast<unsigned char>(index+7),
            f.caps,static_cast<unsigned char>(28+index),8.25f,1.5f,60.f};
        return index;
    }
    bool Resolve(std::string& path) {
        log+="resolve("+path+")";
        if (trial<0 || trial%3!=2 || path.empty()) return false;
        const auto prefix=path.find("shadow/");
        if (prefix==std::string::npos) return false;
        path.erase(0,prefix+7);
        return true;
    }
    int Lookup(const std::string& path) {
        log+="weapon("+path+")";
        ++lookups;
        if (path.find("missing")!=std::string::npos) return -1;
        return int(lookups%4);
    }
};

inline std::string Input(unsigned i) {
    if (!i) return "{}";
    static const char* const modes[]={"None","Land","Air","Water","Biped","SurfacingSub",
        "Amphibious","Hover","Jump","AmphibiousFloating","Special"};
    static const char* const icons[]={"","/absolute","ready","missing_asset","partial"};
    static const char* const meshes[]={"","../Default.MESH","/shadow/units/Mixed.MESH",
        "./Local/../Unit.MESH","Mesh","/FX/Shadow/file.mesh"};
    std::string s=R"({BlueprintId="Unit\Name",Description="demo",Source="/shadow/units/aae/Unit.bp",
        SizeX=7.25,SizeZ=2.5,Footprint={SizeX=2,SizeZ=3},AltFootprint={SizeX=3,SizeZ=5},
        Defense={MaxHealth=200,Shield={ShieldSize=2.5,RegenAssistMult=3}},
        Economy={BuildTime=2,BuildableCategory={"NAVAL","LAND"},RebuildBonusIds={"uua","uub"}},
        Intel={RadarRadius=804,JamRadius={Min=2,Max=6},SpoofRadius={Min=71,Max=88}},
        AI={TargetBones={"tip","neck"},Attacker={InitialFireState="HoldGround"}},
        Build={BuildModifiersExclusionCategory={"AIR"},BuildArmManipulators={
          {PitchBone="Pitch",YawSlew=4.25},{AimBone="Long bone name for heap data"}}},
        Navigation={FootprintSizeX=3,CostStamp={0,1,2,127,128,255}},
        Transport={TransportBoneSets={{TransportType="skiff",Bones={"axle","rear"}},{}}},
        General={BuildIconPage=1,BuildIconIndex=4,BuildIconSortPriority=18,
          CommandCaps="RULEUCC_Move|RULEUCC_Stop",ToggleCaps="RULEUTC_ShieldToggle"},
        AnimTree={StartStateID=8,AnimTreeStates={{StateName="Idle",NodeType="BasicAnim"}}},
        Costume={DefaultSets={"Plain","Winter"}},Vendor={VendorName="vendor",KillWhenUsed=true},
        Upgrades={{ERUpgrade="RULEUUT_Weapon",UpgradeUnits={"UnitOne","UnitTwo"}},{}},
        Abilities={{Blueprint="Ability1",Slot="top"},{Blueprint="Long Ability Name"}},
        Weapons={"ABC","missing","ABC","./Path\To\Weapon","Final"},
        StrategicIconName=")";
    s+=icons[i%5];
    s+=R"(",Display={MeshBlueprintVarieties={"","../Another.MESH","/Special","x.MESH"},
        SimulationBones={"tip","tail"},MeshBlueprint=")";
    s+=meshes[i%6];
    s+=R"("},Physics={OccupyRects={1,2.5,-4,6},RaisedPlatforms={1,2,3},
        BuildOnLayerCaps="LAYER_Seabed|LAYER_Land",MaxAcceleration=3,MaxBrake=10,
        Elevation=4,SkirtOffsetX=-0.5,SkirtOffsetZ=1.5,SkirtSizeX=6,MotionType="RULEUMT_)";
    s+=modes[i%11];
    s+=R"(",AltMotionType="RULEUMT_)";
    s+=modes[(i/11)%11];
    s+=R"(",MaxSpeed=)"+std::to_string(i%7);
    if (i%13==0) s+=",MaxSpeedReverse=3,AttackElevation=2,BackUpDistance=0,CatchUpAcc=3";
    s+="}";
    if (i%9==0) s+=",Air={CanFly=true,MaxAirspeed=11,MinAirspeed=7,StartTurnDistance=15}";
    s+="}";
    return s;
}

// Only the local fixture below runs. The supplied records arrive as plain tables.
inline void PrepareTree(Environment& env) {
    const std::string script=std::string("if unit.AnimTree then local input=unit.AnimTree ")+
        animtest::FlattenTree+" end";
#ifdef _WIN64
    lua_setglobal(env.L,"unit");
    Check(env.vm.Run(script,"@unit_tree")==0);
    lua_getglobal(env.L,"unit");
#else
    U tmp[5]{};
    Call(0x46f450,{0,P(tmp)},{P(env.vm.wrapper),U(-1)});
    Call(0x426690,{},{env.L,1});
    blueprint32::Set(env.L,tmp,"unit");
    blueprint32::Release(tmp);
    blueprint32::Run(env.vm,script);
    Call(0x46f8c0,{},{env.L,P("unit")});
#endif
}

inline int Run(int argc,char** argv) {
    const bool binary=bptest::InputMode(argc,argv);
    Setup(binary);
    int n=argc>1 ? std::atoi(argv[1]) : 256;
    {
        Environment env;
        if (binary) {
            std::string path,kind;
            while (env.Next(path,kind)) {
                if (kind!="UnitBlueprint") return 3;
                PrepareTree(env);
                bptest::Print(Apply(env,-1),true);
            }
        } else for (int i=0;i<n;++i) {
            env.Synthetic(Input(i));
            bptest::Print(Apply(env,i),false);
        }
    }
    if (!binary) Archive(n);
    Finish();
    return 0;
}
} // namespace unitbp
