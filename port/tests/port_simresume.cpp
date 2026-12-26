#include "simfields_native.h"
#include "simresume_fixture.h"
#include "../src/moho/HeightMap.h"
#include "../src/moho/LuaCallObserver.h"
#include <cstring>
#include "../src/moho/SimResume.h"
#include "../src/moho/WeaponBlueprint.h"

namespace simresume {
using namespace gpg;
using namespace Moho;

struct Errors final : LuaCallObserver {
    unsigned sync=0,post=0,other=0;
    void OnError(const char* method,const char*) noexcept override {
        if (!std::strcmp(method,"SyncPlayableRect")) ++sync;
        else if (!std::strcmp(method,"OnPostLoad")) ++post;
        else ++other;
    }
};

struct Native : simfields::Host {
    // Read one identical save against two real weapon catalogs. The
    // incompatible load must stop before either post-load callback.
    void Catalog(FILE* f) {
        Record d(0);
        auto setup=[&](const char* first,const char* second) {
            rules.mBlueprints.clear();
            for (auto* name:{first,second})
                rules.mBlueprints.push_back(std::make_unique<RWeaponBlueprint>(name,&rules));
        };
        setup("cannon","missile");
        simfields::Run(source.Get(),
            "__blueprints={[0]={BlueprintId='cannon',BlueprintOrdinal=0},"
            "[1]={BlueprintId='missile',BlueprintOrdinal=1}}");
        {
            simfields::World w(rules,d,false);
            w.Populate(d);
            simfields::Run(w.sim.mLua,"__blueprints={} categories={extra=true}");
            rules.AtOrdinal(0)->GetLuaObject(w.sim.mLua);
            simfields::Run(w.sim.mLua,"savedGun=__blueprints[0] savedGun.ammo=17");
            simfields::Run(w.sim.mLua,d.Gate().c_str());
            BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
            Check(SIM_SaveGameRecord(a,w.sim));
        }
        for (bool mismatch:{true,false}) {
            std::rewind(f);
            if (mismatch) setup("missile","cannon");
            else setup("cannon","missile");
            simfields::World w(rules,d,true);
            simfields::Run(w.sim.mLua,d.Post().c_str());
            Errors errors;
            BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
            bool rejected=false;
            try {
                SIM_LoadGameRecord(a,w.boot);
            } catch (const std::runtime_error& e) {
                Check(std::strstr(e.what(),"blueprint catalog at slot 0"));
                rejected=true;
            }
            Check(rejected==mismatch && !errors.sync && !errors.post && !errors.other);
            Check(a.mPointers.empty() && !lua_gettop(w.sim.mLua) && std::fgetc(f)==EOF);
            simfields::Run(w.sim.mLua,mismatch ? "if status~=nil then failed() end" :
                "if status~=2 or savedGun~=__blueprints[0] or savedGun.ammo~=17 or not categories.extra then failed() end");
        }
    }
    void Save(FILE* f,U n,bool reorder=false) {
        for (U i=0;i<n;++i) {
            anires::sequence=i;
            Record d(i);
            simfields::World w(rules,d,false);
            w.Populate(d);
            // PC and x64 may register the same factories in a different order.
            // A saved reference still needs to point to the archived object.
            if (reorder) simfields::Run(w.sim.mLua,
                "__factory_objects=__factory_objects or {} "
                "__factory_objects[301]={kind='effect'} "
                "__factory_objects[302]={kind='decal'} "
                "savedFactory=__factory_objects[301]");
            simfields::Run(w.sim.mLua,d.Gate().c_str());
            BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
            auto pos=std::ftell(f);
            Check(SIM_SaveGameRecord(a,w.sim)!=d.Skip());
            Check((std::ftell(f)==pos)==d.Skip());
            Check(a.mResets==!d.Skip());
            if (d.Skip()) Check(SIM_SaveGameRecord(a,w.sim));
            Check(a.mResets==1 && a.mPointers.empty());
            Check(std::ftell(f)>pos && !lua_gettop(w.sim.mLua));
            simfields::Run(w.sim.mLua,d.Verify().c_str());
        }
    }
    void Load(FILE* f,U n,bool reorder=false) {
        for (U i=0;i<n;++i) {
            anires::sequence=i;
            Record d(i);
            simfields::World w(rules,d,true);
            auto& heights=const_cast<HeightMap&>(w.map->Heights());
            std::fill_n(heights.Data(),65*33,std::uint16_t(d.Elevation()));
            simfields::Run(w.sim.mLua,d.Post().c_str());
            if (reorder) simfields::Run(w.sim.mLua,
                "__factory_objects=__factory_objects or {} "
                "__factory_objects[301]={kind='decal'} "
                "__factory_objects[302]={kind='effect'}");
            // Exercise the native protected calls corresponding to the
            // two catch handlers checked separately by the original runner.
            bool syncError=(i%4)==1,postError=(i%4)==2;
            if (syncError) simfields::Run(w.sim.mLua,
                "import=function() return {SyncPlayableRect=function() status=4 failed() end} end "
                "OnPostLoad=function() status=5 end");
            if (postError) simfields::Run(w.sim.mLua,
                "OnPostLoad=function() if status==1 then status=3 failed() end end");
            Errors errors;
            BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
            SIM_LoadGameRecord(a,w.boot);
            Check(a.mPointers.empty() && !lua_gettop(w.sim.mLua));
            Check(errors.sync==syncError && errors.post==postError && !errors.other);
            if (reorder) simfields::Run(w.sim.mLua,
                "if __factory_objects[301].kind~='decal' or "
                "__factory_objects[302].kind~='effect' or savedFactory.kind~='effect' or "
                "savedFactory==__factory_objects[302] then failed() end");
            simfields::Run(w.sim.mLua,syncError ? "if status~=4 then failed() end" :
                postError ? "if status~=3 then failed() end" : "if status~=2 then failed() end");
            auto range=heights.Range(0,0,1);
            Check(range.low==d.Elevation() && range.high==d.Elevation());
            w.Validate(d,false);
        }
    }
};
} // namespace simresume

int main(int argc,char** argv) {
    Moho::SIM_RegisterArchive();
    gpg::SER_RunHelpers();
    Moho::DISK_SetFileSystem(std::make_unique<simfields::Files>());
    auto rc=anires::Run<simresume::Native>(argc>1?std::atoi(argv[1]):128,"simresume64.tmp");
    // Keep the original comparison stream byte-for-byte unchanged.
    {
        simresume::Native driver;
        auto* f=std::fopen("simresume64.tmp","w+b");
        simresume::Check(f);
        driver.Save(f,1,true);
        std::rewind(f);
        driver.Load(f,1,true);
        simresume::Check(std::fgetc(f)==EOF);
        std::fclose(f);
        f=std::fopen("simresume64.tmp","w+b");
        simresume::Check(f);
        driver.Catalog(f);
        std::fclose(f);
        simresume::Check(!std::remove("simresume64.tmp"));
    }
    Moho::DISK_SetFileSystem({});
    return rc;
}
