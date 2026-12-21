#include "blueprint_types.h"
#include "rootplan_native.h"

namespace rootplan {
struct Native {
    Context context;
    CPlatoon platoon;
    Sim sim;

    static void Register() {
        PLATOON_RegisterTasks();
        SER_RunHelpers();
        auto* r=bptest::Describe<EPlatoonResult>();
        bptest::Describe<PlatoonTask>();
        auto* t=bptest::Describe<RootPlatoonTask>();
        Require(!PlatoonTask::InstanceCount());
        SerConstructResult out;
        t->mSerLoadConstruct(nullptr,0,nullptr,&out);
        Require(out.mObj && out.mType==t && out.mState==kTrackUnowned);
        auto* root=static_cast<RootPlatoonTask*>(out.mObj);
        Require(root->mType==NoPlatoonTask && PlatoonTask::InstanceCount()==1);
        auto ref=REF_MakeDynamic(root),result=REF_MakeDynamic(&root->mResult);
        Require(ref.mObj==root && ref.mType==t && REF_UpcastStatic(ref,t).mObj==root);
        Require(result.mObj==&root->mResult && result.mType==r &&
                REF_UpcastStatic(result,r).mObj==&root->mResult);
        ref.Delete();
        Require(!PlatoonTask::InstanceCount());
    }
    static void Finish() { Require(!PlatoonTask::InstanceCount()); }

    template<class Archive> void BindAll(Archive& a,CTaskStage& stage) {
        context.BindContext(a,stage);
        Context::Bind(a,&sim);
        Context::Bind(a,&platoon);
    }
    template<class Archive> void Transfer(Archive& a,std::unique_ptr<RootPlatoonTask>& root,const Sample& d) {
        if (!d.Mode()) archive_fields::Field(a,*root);
        else if (d.Mode()==2 || d.Mode()==3) archive_fields::TransferOwned(a,root);
        else {
            auto* type=d.Mode()==1 ? RTYPE_Of<RootPlatoonTask>():RTYPE_Of<PlatoonTask>();
            if constexpr (std::is_same_v<Archive,BinaryReadArchive>) type->mSerLoad(&a,root.get(),0,nullptr);
            else type->mSerSave(&a,root.get(),0,nullptr);
            if (d.Mode()!=1) archive_fields::Field(a,root->mType);
        }
    }
    void Write(FILE* file,U i) {
        Sample d{i};
        auto root=std::make_unique<RootPlatoonTask>();
        CTaskStage stage;
        context.Fill(*root,stage,&platoon,&sim,d);
        BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        BindAll(a,stage);
        if (d.Mode()!=2 && d.Mode()!=3) Context::Bind(a,root.get());
        if (d.Mode()!=3) Transfer(a,root,d);
        archive_fields::Field(a,stage);
        if (d.Mode()==3) Transfer(a,root,d);
        archive_fields::Field(a,root->mResult);
        archive_fields::TransferUnowned(a,root->mParentResult);
        stage.DestroyThreads();
    }
    void Read(FILE* file,U i) {
        Sample d{i};
        auto& root=platoon.mController;
        CTaskStage stage;
        BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        BindAll(a,stage);
        if (d.Mode()!=2 && d.Mode()!=3) {
            root=std::make_unique<RootPlatoonTask>();
            Context::Bind(a,root.get());
        }
        if (d.Mode()!=3) Transfer(a,root,d);
        archive_fields::Field(a,stage);
        if (d.Mode()==3) Transfer(a,root,d);
        EPlatoonResult copy{},*parent=nullptr;
        archive_fields::Field(a,copy);
        archive_fields::TransferUnowned(a,parent);
        Require(root && U(copy)==d.Result() && parent==root->mParentResult);
        context.Verify(*root,stage,&platoon,&sim,d);
        stage.DestroyThreads();
    }
};
} // namespace rootplan

int main(int argc,char** argv) {
    try { return simarmy::Cases<rootplan::Native>(argc>1 ? std::atoi(argv[1]):512,"rootplan64.tmp"); }
    catch (const std::exception& e) { std::fprintf(stderr,"rootplan %s\n",e.what()); return 2; }
}