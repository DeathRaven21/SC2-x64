#include "blueprint_types.h"
#include "platoonser_native.h"

namespace platoonser {
struct Native {
    References refs;
    static void Register() {
        CArmyImpl::RegisterArchive();
        SER_RunHelpers();
        auto* t=bptest::Describe<CPlatoon>();
        SerConstructResult out;
        t->mSerLoadConstruct(nullptr,0,nullptr,&out);
        Require(out.mObj && out.mType==t && out.mState==kTrackUnowned);
        auto p=REF_MakeDynamic(static_cast<CPlatoon*>(out.mObj));
        Require(p.mObj==out.mObj && p.mType==t);
        p.Delete();
    }
    static void Finish() { Require(!CPlatoon::InstanceCount() && !PlatoonTask::InstanceCount()); }
    template<class Archive> static void Transfer(Archive& a,CArmyImpl& army,const Sample& d) {
        if (d.Army()) archive_fields::Field(a,army);
        else {
            auto* p=army.mPlatoons.front();
            if (d.i%5==2) archive_fields::Field(a,*p);
            else if constexpr (std::is_same_v<Archive,BinaryReadArchive>)
                RTYPE_Of<CPlatoon>()->mSerLoad(&a,p,0,nullptr);
            else RTYPE_Of<CPlatoon>()->mSerSave(&a,p,0,nullptr);
        }
    }
    void Write(FILE* file,U i) {
        Sample d{i};
        References::Groups owners;
        CArmyImpl army;
        CTaskStage stage;
        army.mSim=&refs.refs.sim;
        for (U k=0;k<d.Count();++k) refs.Fill(References::Add(army,owners),army,stage,d.Group(k));
        BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        refs.BindAll(a,army,stage);
        if (!d.Army() && !d.Owned()) rootplan::Context::Bind(a,army.mPlatoons.front());
        if (d.StageFirst()) archive_fields::Field(a,stage);
        if (d.Owned()) {
            const std::unique_ptr<CPlatoon> empty;
            archive_fields::TransferOwned(a,owners.front());
            archive_fields::TransferOwned(a,empty);
        } else Transfer(a,army,d);
        if (!d.StageFirst()) archive_fields::Field(a,stage);
        if (d.Count() && squadser::Sample{d.Group(0).i}.Count()) {
            auto* s=army.mPlatoons[0]->mSquads[0];
            fastvector_n<CSquad*,8> slots;
            Require(slots.capacity()==8 && slots.empty());
            for (U j=0;j<i%30;++j) slots.InsertRange(slots.end(),&s,&s+1);
            const auto& check=slots;
            Require(slots.size()==i%30 && check.end()-check.begin()==int(i%30));
            for (auto* it:check) Require(it==s);
            slots.ResetStorage();
            Require(slots.empty() && slots.capacity()==8);
            CSquad extra;
            refs.refs.Fill(extra,{d.Group(0).i},0);
            RTYPE_Of<CSquad>()->mSerSave(&a,&extra,0,nullptr);
            archive_fields::TransferUnowned(a,s);
        }
        Require(!a.mResets);
        stage.DestroyThreads();
    }
    void Read(FILE* file,U i) {
        Sample d{i};
        References::Groups owners;
        CArmyImpl army;
        CTaskStage stage;
        BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        refs.BindAll(a,army,stage);
        if (!d.Army() && !d.Owned()) rootplan::Context::Bind(a,&References::Add(army,owners));
        if (d.StageFirst()) archive_fields::Field(a,stage);
        if (d.Owned()) {
            auto& p=owners.emplace_back();
            archive_fields::TransferOwned(a,p);
            Require(bool(p));
            army.mPlatoons.push_back(p.get());
            std::unique_ptr<CPlatoon> empty;
            archive_fields::TransferOwned(a,empty);
            Require(!empty);
        } else Transfer(a,army,d);
        if (!d.StageFirst()) archive_fields::Field(a,stage);
        Require(army.mPlatoons.size()==d.Count() && U(CPlatoon::InstanceCount())==d.Count());
        if (d.Count() && squadser::Sample{d.Group(0).i}.Count()) {
            CSquad copy,*alias=nullptr;
            RTYPE_Of<CSquad>()->mSerLoad(&a,&copy,0,nullptr);
            refs.refs.Check(copy,{d.Group(0).i},0);
            archive_fields::TransferUnowned(a,alias);
            Require(alias==army.mPlatoons[0]->mSquads[0]);
        }
        for (U k=0;k<d.Count();++k) {
            Require(army.mPlatoons[k]);
            refs.Verify(*army.mPlatoons[k],army,stage,d.Group(k));
        }
        stage.DestroyThreads();
    }
};
} // namespace platoonser

int main(int argc,char** argv) {
    try { return simarmy::Cases<platoonser::Native>(argc>1 ? std::atoi(argv[1]):512,"platoonser64.tmp"); }
    catch (const std::exception& e) { std::fprintf(stderr,"platoonser %s\n",e.what()); return 2; }
}