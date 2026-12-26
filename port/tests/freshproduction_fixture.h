#pragma once
#include "freshgame_fixture.h"

namespace freshproduction {
using namespace freshgame;
// This program contains the entire unit script used by the two simulations.
// No game module or mod source is executed.
constexpr const char* terrain=R"lua(TerrainTypes={{TypeCode=0,Layer='Default'},{TypeCode=1,Layer='Grass'}}
)lua";

constexpr const char* setupUnits=R"lua(
local unit={}
unit.__index=unit
setmetatable(unit,{__index=unit_methods,__call=function(cls) return setmetatable({},cls) end})
local previous=import
function import(path)
    if path=='/class.lua' then return {TypeClass=unit} end
    if path=='/lua/common/armordefinition.lua' then return {armordefinition={{'Default','Normal 1.5'}}} end
    local data=previous(path)
    if data then return data end
    return {Unit=unit,Navigator={__index={}}}
end
function unit:OnTerrainTypeChange(new,old) result=result..'T'..new.Layer..old.Layer end
function unit:OnPreCreate() result=result..'P' end
function unit:OnCreate() result=result..'C' end
function unit:OnStartBeingBuilt(_,layer) result=result..'B'..layer end
function unit:OnStopBeingBuilt(_,layer) result=result..'S'..layer end
function unit:OnStartBuild(target,mode)
    result=result..'('..mode
    target:SetBlockCommandQueue(true)
    self:SetConsumptionActive(true)
end
function unit:OnStopBuild(target,mode)
    result=result..mode..')'
    self:SetConsumptionActive(false)
    target:SetBlockCommandQueue(false)
end
function unit:OnBuildPreRelease(t) result=result..'R' end
function unit:OnBeingBuiltPreRelease(t) result=result..'r' end
function unit:OnFailedToBuild() result=result..'x' end
function unit:OnFailedToBeBuilt() result=result..'y' end
)lua";

constexpr const char* blueprints=R"lua(
RegisterUnitBlueprint{
 BlueprintId='factory',Source='/units/factory/factory_unit.bp',ScriptModule='/class.lua',
 General={BuildIconPage=1,BuildIconIndex=2,BuildIconSortPriority=3,UseInitialRally=true},
 Categories={'LAND','STRUCTURE','FACTORY','SELECTABLE'},Economy={BuildRate=2,BuildableCategory={'MOBILE'},InitialRallyX=%d,InitialRallyZ=%d},
 Physics={MotionType='RULEUMT_None',BuildOnLayerCaps={LAYER_Land=true}},
 Defense={MaxHealth=100,Health=100},SizeX=2,SizeZ=2,SizeY=2,
}
RegisterUnitBlueprint{
 BlueprintId='tank',Source='/units/tank/tank_unit.bp',ScriptModule='/class.lua',
 General={BuildIconPage=1,BuildIconIndex=2,BuildIconSortPriority=3,CommandCaps={RULEUCC_Move=true},CapCost=1},
 Categories={'LAND','MOBILE'},Economy={BuildTime=%u,EnergyValue=%u,MassValue=%u},
 Physics={MotionType='RULEUMT_Land',MaxAcceleration=6,MaxSpeed=4,MaxBrake=6,TurnRate=180},
 Footprint={SizeX=1,SizeZ=1,MinWaterDepth=-1,MaxWaterDepth=1},
 Navigation={Radius=.5,FootprintSizeX=1,FootprintSizeZ=1},
 Defense={MaxHealth=100,Health=80},SizeX=1,SizeZ=1,SizeY=1,
}
)lua";

inline void Verify(bool ok,unsigned line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"production at %u\n",line);std::abort(); }
}

struct Plan : Request {
    float x,z,goalX,goalZ;
    float energy,mass,spawnHeight=0;
    U layer=1,air=0,mobile=0;
    unsigned order;
    bool supplied;
    int inputUnits=0,inputProps=0;
    std::string records;
    struct Site {
        U x,z;
        mapcosts::Case data;
    };
    Plan(unsigned i,bool input,const Site* site)
        : Request(i,site?&site->data:nullptr),supplied(input) {
        x=float(site?site->x:64+i%7*4);
        z=float(site?site->z:64+i%5*6);
        order=123+i;
        if (supplied) {
            float fields[4]{};
            Verify(std::fread(fields,sizeof(float),4,stdin)==4);
            goalX=x+fields[0];goalZ=z+fields[1];
            energy=fields[2];mass=fields[3];
            Verify(std::fread(&spawnHeight,4,1,stdin)==1 && spawnHeight>=0 && spawnHeight<=256);
            Verify(std::fread(&layer,4,1,stdin)==1 && (layer==1 || layer==8 || layer==16));
            Verify(std::fread(&air,4,1,stdin)==1 && air<=1);
            Verify(std::fread(&mobile,4,1,stdin)==1 && mobile<=1);
            if (site) {
                Verify(layer==(map.hasWater?8u:1u));
                spawnHeight=map.hasWater?map.elevation:GroundHeight();
            } else if (layer==8) {
                map.hasWater=1;
                map.elevation=9.f;
                map.BuildPayload(31,0,true); // five regions, including the surface and seabed
            }
        } else {
            unsigned e=8+(i*13)%40,m=3+(i*17)%25;
            energy=float(e);mass=float(m);
            int dx=int(i%9)-4,dz=8+int(i/9%4);
            goalX=x+dx;goalZ=z+dz;
            char text[2048];
            int n=std::snprintf(text,sizeof text,blueprints,dx,dz,1+i%4,e,m);
            Verify(n>0 && size_t(n)<sizeof text);
            records.assign(text,size_t(n));
        }
        count=1;focusArmy=0;mask=1;
        teamOptions=R"(
setup0.Civilian=nil setup0.AIPersonality=nil setup0.Human=true
options.UnitCap=100 options.InitialEnergy=500 options.InitialMass=300
options.PrebuiltUnits='Off' options.NoRushOption='Off'
)";
        if (supplied) teamOptions+="options.InitialEnergy=16384 options.InitialMass=16384\n";
        callbacks=setupUnits;
    }
    float GroundHeight() const { return map.heights[U(z)*(map.w+1)+U(x)]/128.f; }
    void CheckArrival(bool queued,float ux,float uz,float e,float m) const {
        // 0x6c59b0 does not forward a mobile factory's rally orders.
        Verify(queued==!mobile);
        float dx=(mobile?x:goalX)-ux,dz=(mobile?z:goalZ)-uz;
        Verify(dx*dx+dz*dz<=(air?1.f:0.25001f));
        Verify(e==(supplied ? 16384.f:500.f)-energy && m==(supplied ? 16384.f:300.f)-mass);
    }
};

template<class Session>
void ReadCatalog(Session& catalog,int units=2,int props=0) {
#if defined(_WIN64) || defined(SC2_PORT_RUNTIME)
    auto* L=catalog.rules->State();
#else
    auto L=runtime32::State(catalog.rules);
    auto stack=bpdata::Stack{L};
    Verify(stack.Top()==0 || stack.Top()==1);
    if (stack.Top()) stack.Pop(1);
#endif
    // Each record is inert data. The only executed Lua here is the fixed
    // registration call, independent of the record strings and paths.
    for (int i=0;i<units+props;++i) {
        std::string name,kind;
        Verify(bpdata::Read(stdin,L,name,kind) && kind==(i<units ? "UnitBlueprint":"PropBlueprint"));
#if defined(_WIN64) || defined(SC2_PORT_RUNTIME)
        lua_setglobal(L,"input");
#else
        U obj[5]{};
        Call(0x46f450,{0,P(obj)},{runtime32::Wrapper(catalog.rules),U(-1)});
        Call(0x426690,{},{L,1});
        blueprint32::Set(L,obj,"input");
        blueprint32::Release(obj);
#endif
        catalog.Exec(i<units ? "RegisterUnitBlueprint(input)":"RegisterPropBlueprint(input)");
    }
}

template<class F>
void Cases(int argc,char** argv,F run) {
    bool mapped=argc>1 && std::string_view(argv[1])=="--map";
    if (mapped) {
        _setmode(_fileno(stdin),_O_BINARY);
        _setmode(_fileno(stdout),_O_BINARY);
    }
    bool supplied=mapped || bptest::InputMode(argc,argv);
    unsigned n=argc>1 ? unsigned(std::atoi(argv[1])):16;
    if (supplied) {
        Verify(std::fread(&n,4,1,stdin)==1 && n>=1 && n<=4096);
    }
    Plan::Site site{};
    if (mapped) {
        Verify(std::fread(&site.x,4,1,stdin)==1 && std::fread(&site.z,4,1,stdin)==1 && site.data.Read());
        auto side=site.data.w;
        Verify((side==512 || side==1024) && site.data.h==side);
        Verify(site.x>=32 && site.z>=32 && site.x<side-32 && site.z<side-32);
    }
    for (unsigned i=0;i<n;++i) run(Plan(i,supplied,mapped?&site:nullptr));
    if (supplied) Verify(std::fgetc(stdin)==EOF);
}
} // namespace freshproduction
