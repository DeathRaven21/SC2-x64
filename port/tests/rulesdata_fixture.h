#pragma once
#include "flatten_tree.h"
#include "meshbp_fixture.h"

namespace rulesdata {
using bptest::Check;
using bpdata::U32;
using bpdata::Text;
using U=std::uint32_t;

// The --input path only evaluates fixed fragments in this fixture. No
// identifier, field or opcode from the supplied tables enters source.
inline const char start[]=
    "pending={} meshdata={} trees={} "
    "function finishweapons() for _,w in ipairs(pending) do PostInitWeaponBlueprint(w) end pending={} end";
struct Step { const char* kind; const char* command; };
inline const Step steps[]{
    {"SpecFootprints","SpecFootprints(input)"},
    {"AnimTreeBlueprint","RegisterAnimTreeBlueprint(input) trees[input.BlueprintId]=input"},
    {"AbilityBlueprint","RegisterAbilityBlueprint(input)"},
    {"WeaponBlueprint","RegisterWeaponBlueprint(input) pending[#pending+1]=input"},
    {"MeshBlueprint","local id=input.BlueprintId RegisterMeshBlueprint(input) meshdata[id]=input"},
    {"UnitBlueprint","RegisterUnitBlueprint(input)"},
    {"PropBlueprint","RegisterPropBlueprint(input)"},
    {"ProjectileBlueprint","RegisterProjectileBlueprint(input)"},
    {"TrailEmitterBlueprint","RegisterTrailEmitterBlueprint(input)"},
    {"EmitterBlueprint","RegisterEmitterBlueprint(input)"},
    {"BeamBlueprint","RegisterBeamBlueprint(input)"},
    {"RawAnimBlueprint","RegisterRawAnimBlueprint(input)"},
    {"PostInitWeapons","finishweapons()"},
    {"SkirmishEngineerBlueprint","RegisterAiSkirmishEngineerBlueprint(input)"},
    {"SkirmishFactoryBlueprint","RegisterAiSkirmishFactoryBlueprint(input)"},
    {"SkirmishFormBlueprint","RegisterAiSkirmishFormBlueprint(input)"},
    {"PlatoonBlueprint","RegisterPlatoonBlueprint(input)"},
    {"SkirmishResponseBlueprint","RegisterAiSkirmishResponseBlueprint(input)"},
    {"SkirmishBaseBlueprint","RegisterAiSkirmishBaseBlueprint(input)"},
    {"SkirmishArchetypeBlueprint","RegisterAiSkirmishArchetypeBlueprint(input)"}
};

inline void Emit(const std::string& group,const std::string& key,const std::string& data) {
    bptest::Print(Text(group)+Text(key)+data,meshbp::binary);
}

template<class Driver> void Supplied(Driver& d) {
    meshbp::ReadManifest();
    std::string source,kind;
    unsigned step=0;
    bool post=false;
    while (d.Next(source,kind)) {
        while (step<std::size(steps) && kind!=steps[step].kind) ++step;
        Check(step<std::size(steps));
        if (kind=="AnimTreeBlueprint") d.Exec(animtest::FlattenTree);
        if (kind=="UnitBlueprint") {
            d.Exec("if input.AnimTree then input.AnimTree=assert(trees[input.AnimTree.BlueprintId]) end");
        }
        if (kind=="UnitBlueprint" || kind=="PropBlueprint" || kind=="ProjectileBlueprint")
            d.Exec("local d=input.Display if d and d.Mesh then d.Mesh=assert(meshdata[d.Mesh.BlueprintId]) end");
        if (kind=="PostInitWeapons") { Check(!post); post=true; }
        d.Exec(steps[step].command);
    }
    Check(post);
}
template<class Driver> void Synthetic(Driver& d,unsigned n) {
    for (unsigned i=0;i<n;++i) {
        d.Exec("input={BlueprintId='wpn"+std::to_string(i)+"',MuzzleSalvoSize=3,RackBones={{},{}},"
               "TargetRestrictByLayer={Land='AIR',Default='LAND -NAVAL'}} "+steps[3].command);
    }
    d.Exec("RegisterMeshBlueprint{BlueprintId='test_mesh',Source='/units/test_unit.bp',LODs={{}}}");
    for (unsigned i=0;i<n;++i) {
        auto id=std::to_string(i);
        d.Exec("RegisterUnitBlueprint{BlueprintId='unit"+id+"',Weapons={'wpn"+id+"'},"
               "General={BuildIconPage=1,BuildIconIndex=3,BuildIconSortPriority=0},"
               "Categories={'LAND','MOBILE'},Economy={BuildableCategory={'MOBILE'}}}");
    }
    d.Exec("RegisterPropBlueprint{BlueprintId='prop',Categories={'LAND'}} "
           "RegisterProjectileBlueprint{BlueprintId='projectile',Categories={'AIR'}} "
           "RegisterEmitterBlueprint{BlueprintId='smoke',Lifetime=3.5} "
           "RegisterBeamBlueprint{BlueprintId='beam'} RegisterTrailEmitterBlueprint{BlueprintId='trail'} "
           "RegisterRawAnimBlueprint{BlueprintId='anim',PlaybackSpeed=1.25} finishweapons() "
           "RegisterAiSkirmishEngineerBlueprint{BlueprintId='builder',"
           " Conditions={{{ConditionCategoryStringOne='MOBILE'}}}}");
}

// check_ruleinit.py supplies the stock startup scripts in an isolated
// directory. This separate mode never runs for --input or normal cases.
inline bool SimFiles(int argc,char** argv) {
    return argc>=2 && std::string_view(argv[1])=="--siminit";
}
inline bool FromFiles(int argc,char** argv) {
    if (SimFiles(argc,argv)) return true;
    return argc>=2 && std::string_view(argv[1])=="--ruleinit";
}
// Supply only known locations. The two directory names are the defaults
// of /lua/system/mods.lua. Numeric keys use LuaTransfer's float wire type.
inline std::string FileMods(std::string_view set) {
    if (set=="base") return {};
    Check(set=="dlc1" || set=="campaign" || set=="all");
    std::string out(1,'\4');
    auto add=[&](float index,const char* path) {
        out+='\0';
        out.append(reinterpret_cast<const char*>(&index),sizeof(index));
        out+='\4';
        for (const char* item:{"location",path,"hookdir","/hook","shadowdir","/shadow"}) {
            out+='\1';
            out+=item;
            out+='\0';
        }
        out+='\5';
    };
    if (set!="campaign") add(1,"/mods/dlc1");
    if (set!="dlc1") add(set=="all" ? 2 : 1,"/mods/campaignbranch");
    return out+'\5';
}
template<class Driver> int FromDisk(int argc,char** argv) {
    _setmode(_fileno(stdout),_O_BINARY);
    meshbp::binary=true;
    Driver d(nullptr,FileMods(argc>4 ? argv[4] : "base"));
    d.Exec("assert(LoadBlueprints and UnitBlueprint and categories and __blueprints, 'incomplete RuleInit') "
           "local found=false "
           "for i=1,32 do local k,v=debug.getupvalue(LoadBlueprints,i) if not k then break end "
           "if k=='original_blueprints' then found=true assert(v==nil,'unfinished registration') end end "
           "assert(found,'could not inspect registration')");
    if (SimFiles(argc,argv)) d.Simulation(argc>5 ? argv[5] : "/maps/sc2_mp_001/sc2_mp_001.scmap");
    else d.Report();
    return 0;
}

template<class Driver> int Run(int argc,char** argv) {
    meshbp::binary=bptest::InputMode(argc,argv);
    Driver d(start);
    if (meshbp::binary) Supplied(d);
    else Synthetic(d,argc>1 ? unsigned(std::atoi(argv[1])) : 32);
    d.Publish();
    d.Report();
    Emit("search","mesh",U32(meshbp::hits)+U32(meshbp::misses)+meshbp::trace);
    return 0;
}
} // namespace rulesdata
