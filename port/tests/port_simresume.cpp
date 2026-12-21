#include "simfields_native.h"
#include "simresume_fixture.h"
#include "../src/moho/HeightMap.h"
#include "../src/moho/LuaCallObserver.h"
#include <cstring>
#include "../src/moho/SimResume.h"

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
    void Save(FILE* f,U n) {
        for (U i=0;i<n;++i) {
            anires::sequence=i;
            Record d(i);
            simfields::World w(rules,d,false);
            w.Populate(d);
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
    void Load(FILE* f,U n) {
        for (U i=0;i<n;++i) {
            anires::sequence=i;
            Record d(i);
            simfields::World w(rules,d,true);
            auto& heights=const_cast<HeightMap&>(w.map->Heights());
            std::fill_n(heights.Data(),65*33,std::uint16_t(d.Elevation()));
            simfields::Run(w.sim.mLua,d.Post().c_str());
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
    Moho::DISK_SetFileSystem({});
    return rc;
}
