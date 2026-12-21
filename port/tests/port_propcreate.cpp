#include "freshspawn_native.h"
#include "propcreate_fixture.h"
#include "mapprops_fixture.h"
#include "../src/moho/BuildOccupancy.h"
#include "../src/moho/Prop.h"
#include "../src/moho/PropCreate.h"

namespace propcreate {
using namespace Moho;
struct MapFiles final : freshproduction::Files {
    Bytes records;
    std::string Resolve(const char* path,DiskFileInfo* info) override {
        if (!std::strcmp(path,"/maps/Graph_3/Graph_3.mapobjs.bdf")) {
            mapbdf::payload=records;
            return "entry.win.bdf";
        }
        return freshproduction::Files::Resolve(path,info);
    }
};

static void Play(Sim& s,const Scene& d) {
    using armycreate::Show;
    Show(ActivePropInstances());
    Verify(s.mSpawn->ActiveCount()==d.Expected() && U(ActivePropInstances())==d.Expected());
    for (U i=0;i<d.Expected();++i) {
        auto* e=s.mEntities->Find(EntId{0x2ff00000+i});
        Verify(e && e->AsProp() && !e->mArmy);
        auto* p=e->AsProp();
        auto& v=p->mVariable;
        Verify(p->GetDerivedObjectRef().mType==gpg::RTYPE_Of<Prop>());
        Show(p->mConstant.mEntity.value);
        Show(p->mConstant.mUnknown0C);
        Show(p->mFootprintMarked);Show(p->mObstacleInstalled);Show(p->HasContact());
        Show(v.mLayer); Show(v.mVisibility); Show(v.mUnknown118);
        Show(mapcosts::Bits(v.mUnknown0C.x));Show(mapcosts::Bits(v.mUnknown0C.y));Show(mapcosts::Bits(v.mUnknown0C.z));
        Show(mapcosts::Bits(v.mUnknown1C[0]));
        Show(mapcosts::Bits(p->mReclaimMass)); Show(mapcosts::Bits(p->mReclaimEnergy));
        Show(mapcosts::Bits(p->mReclaimTime));
        U pose[14];
        std::memcpy(pose,&v.mTransform28,28);
        std::memcpy(pose+7,&v.mTransform44,28);
        for (auto word:pose) Show(word);
        auto& grid=s.mOccupancy->ground;
        Mask(grid.mBits,grid.mStride,d.props[i?i+1:0]);
    }
    RPropBlueprint* blueprint=nullptr;
    for (U j=0;j<Scene::slots;++j) {
        const auto& item=d.props[j];
        SOCellPos cell{std::int16_t(item.pose[4]),std::int16_t(20+8*j)};
        auto* p=j==3?CreatePropAtCell(s,blueprint,cell):CreatePropAtCell(s,item.name,cell);
        Verify(bool(p)==(j!=1));
        if (!p) continue;
        blueprint=p->GetPropBlueprint();
        Verify(blueprint && !p->mArmy);
        p->mReclaimTime=item.scale;
        Show(p->mConstant.mEntity.value);
        Show(p->mVariable.mLayer);
        Show(mapcosts::Bits(p->mVariable.mUnknown0C.x));
        Show(mapcosts::Bits(p->mReclaimTime));
        Show(p->mConstant.mUnknown0C);
        U pose[7];
        std::memcpy(pose,&p->mVariable.mTransform28,sizeof pose);
        for (auto word:pose) Show(word);
    }
}
static void Test(const Scene& d,MapFiles& files) {
    bindtest::EntitiesSession catalog(d.records.c_str());
    catalog.Publish();
    ScriptState source;
    HeightMap heights(d.map.w,d.map.h);
    LaunchInfoNew launch;
    freshgame::Prepare(launch,source,d,&heights);
    launch.mCommandSources.push_back({0,"host",0});
    LuaInitGroups groups;
    UnitEconomyBindings methods(groups);
    mapbdf::Reader input;
    CDiskWatchHost watch;
    std::vector<SimInitialProp> props;
    std::vector<mapprops::Record> records;
    for (auto& p:d.props) {
        auto& prop=props.emplace_back();
        prop.name=p.name;
        std::memcpy(&prop.transform,p.pose,28);
        prop.scale=p.scale;
        prop.flag=p.flag;
        auto& record=records.emplace_back();
        record.name=p.name;
        std::memcpy(record.pose,p.pose,28);
        record.scale=p.scale;
        record.flags=!p.flag;
    }
    if (d.source==Scene::Explicit) records.front().name="missing";
    files.records=mapprops::Build(records);
    {
        SimBoot boot;
        SimInit init{mapcosts::source,&groups,&input,nullptr,false,Script,{}};
        SimSessionOptions options;
        if (d.source==Scene::Empty) props.clear();
        if (d.source!=Scene::MapFile && d.source!=Scene::SkipMap) options.props=&props;
        options.noProps=d.source>=Scene::SkipMap;
        options.watch=&watch;
        boot.Launch(launch,*catalog.rules,init,options);
        auto& s=boot.State();
        Run(s.mLua,Check());
        Play(s,d);
        boot.DestroySession();
        s.mEntities->Update();
        const auto& grid=s.mOccupancy->ground;
        for (auto& p:d.props) Mask(grid.mBits,grid.mStride,p);
        armycreate::Show(ActivePropInstances());
        Trace(s.mLua);
        std::putchar('\n');
    }
    Verify(watch.Empty() && !ScrDiskWatcherTask::InstanceCount() && !ActivePropInstances());
}
} // namespace propcreate

int main(int argc,char** argv) {
    using namespace propcreate;
    bindtest::Entities host;
    auto files=std::make_unique<MapFiles>();
    auto* active=files.get();
    DISK_SetFileSystem(std::move(files));
    Register();
    RULES_RegisterReflection();
    UNIT_RegisterBlueprintReflection();
    gpg::SER_RunHelpers();
    int n=argc>1 ? std::atoi(argv[1]):16;
    for (int i=0;i<n;++i) Test(Scene(i),*active);
}
