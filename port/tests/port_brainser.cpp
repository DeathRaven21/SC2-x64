#include "blueprint_types.h"
#include "brainser_native.h"

namespace brainser {
struct Native {
    References refs;
    static void Register() {
        BRAIN_RegisterArchive();
        CArmyImpl::RegisterArchive();
        SER_RunHelpers();
        auto* t=bptest::Describe<CAiBrain>();
        SerConstructResult out;
        t->mSerLoadConstruct(nullptr,0,nullptr,&out);
        Require(out.mObj && out.mType==t && out.mState==kTrackUnowned);
        auto r=REF_MakeDynamic(static_cast<CAiBrain*>(out.mObj));
        Require(r.mObj==out.mObj && r.mType==t);
        r.Delete();
    }
    static void Finish() {
        Require(!CAiBrain::InstanceCount() && !CAiPersonality::InstanceCount());
        Require(!PlatoonTask::InstanceCount() && !TaskThreadInstanceCount() && !TaskInstanceCount());
    }
    template<class A> static void Transfer(A& a,CArmyImpl& army,const Sample& d) {
        auto* type=RTYPE_Of<CAiBrain>();
        switch (d.Mode()) {
        case 0: archive_fields::Field(a,army); break;
        case 1: archive_fields::TransferOwned(a,army.mBrain); break;
        case 2: archive_fields::Field(a,*army.mBrain); break;
        default:
            if constexpr (std::is_same_v<A,BinaryReadArchive>) type->mSerLoad(&a,army.GetBrain(),d.Version(),nullptr);
            else type->mSerSave(&a,army.GetBrain(),d.Version(),nullptr);
            break;
        }
    }
    void Write(FILE* f,U i) {
        Sample d{i};
        CArmyImpl army;
        army.mSim=&refs.Simulation();
        army.mBrain=std::make_unique<CAiBrain>();
        refs.Fill(*army.mBrain,army,d);
        BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        refs.Bind(a,army);
        Transfer(a,army,d);
        Require(!a.mResets);
    }
    void Read(FILE* f,U i) {
        Sample d{i};
        CArmyImpl army;
        if (d.Mode()>1) {
            army.mBrain=std::make_unique<CAiBrain>();
            References::Preload(*army.mBrain,d);
        }
        {
            BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
            refs.Bind(a,army);
            Transfer(a,army,d);
        }
        Require(army.GetBrain());
        refs.Verify(*army.GetBrain(),army,d);
    }
};
} // namespace brainser
int main(int argc,char** argv) {
    try { return simarmy::Cases<brainser::Native>(argc>1 ? std::atoi(argv[1]):512,"brainser64.tmp"); }
    catch (const std::exception& e) { std::fprintf(stderr,"brainser %s\n",e.what()); return 2; }
}