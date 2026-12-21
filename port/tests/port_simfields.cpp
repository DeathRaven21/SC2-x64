#include "simfields_native.h"

namespace simfields {
struct Native : Host {
    void Save(FILE* f,U n) {
        for (U i=0;i<n;++i) {
            anires::sequence=i;
            Record d{i};
            World w(rules,d,false);
            w.Populate(d);
            BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
            if (i%6==3 || i%6==5) archive_fields::Field(a,w.sim);
            else WriteSimFields(a,w.sim,d.Version());
            RRef owner{};
            for (auto root:{REF_MakeDynamic(&w.sim),Kore::LuaStateRef(w.sim.mLua),
                            REF_MakeDynamic(w.sim.mRules),REF_MakeDynamic(&rules.mFootprints),
                            REF_MakeDynamic(w.map),REF_MakeDynamic(&w.sim.mStage958),
                            REF_MakeDynamic(&w.sim.mStage96C),REF_MakeDynamic(&w.sim.mTaskStage),
                            REF_MakeDynamic(&w.sim.mStage994)})
                a.WritePointer(root,kTrackUnowned,&owner);
            a.WritePointer({},kTrackOwned,&owner);
            Check(!a.mResets && !lua_gettop(w.sim.mLua));
            Run(w.sim.mLua,d.Verify().c_str());
        }
    }
    void Load(FILE* f,U n) {
        for (U i=0;i<n;++i) {
            anires::sequence=i;
            Record d{i};
            World w(rules,d,true);
            {
                BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
                if (i%6==3 || i%6==5) archive_fields::Field(a,w.sim);
                else w.boot.ReadFields(a,d.Version());
                RRef owner{};
                void* roots[]{&w.sim,w.sim.mLua,w.sim.mRules,&rules.mFootprints,w.map,&w.sim.mStage958,
                              &w.sim.mStage96C,&w.sim.mTaskStage,&w.sim.mStage994,nullptr};
                for (auto* root:roots) Check(a.ReadPointer(&owner)->mObj==root);
                for (auto& slot:a.mPointers) Check(slot.mState!=kTrackUnowned);
            }
            w.Validate(d);
        }
    }
};
} // namespace simfields

int main(int argc,char** argv) {
    Moho::SIM_RegisterArchive();
    Moho::SIM_RegisterArchive();
    gpg::SER_RunHelpers();
    Moho::DISK_SetFileSystem(std::make_unique<simfields::Files>());
    auto rc=anires::Run<simfields::Native>(argc>1?std::atoi(argv[1]):128,"simfields64.tmp");
    Moho::DISK_SetFileSystem({});
    return rc;
}
