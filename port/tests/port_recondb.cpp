#include "recondb_fixture.h"
#include "blueprint_types.h"
#include "../src/moho/AiReconDB.h"
#include "../src/moho/ArchiveFields.h"
#include "../src/moho/ArmyImpl.h"
#include "../src/moho/InfluenceMap.h"
#include "../src/moho/IntelGrid.h"
#include "../src/moho/ReconArchive.h"
#include "../src/moho/ReconBlip.h"
#include "../src/moho/Sim.h"
#include "gpg/RSharedPointerType.h"

namespace recondb {
using namespace Moho;
using namespace gpg;
using namespace archive_fields;

struct Native {
    Sim sim;
    STIMap map{24,16};
    Entity sources[2];
    ReconBlip contacts[3];

    static void Register() {
        CArmyImpl::RegisterArchive();
        RECON_RegisterDBArchive();
        SER_RunHelpers();
        bptest::Describe<CAiReconDBImpl>();
    }
    static void Finish() {}
    Entity* Source(U n) { return n ? &sources[n-1]:nullptr; }
    ReconBlip* Contact(U n) { return n ? &contacts[n-1]:nullptr; }
    CAiReconDBImpl* Create(CArmyImpl& army,const Sample& d) {
        army.mSim=&sim;
        if (d.HasInfluence()) {
            army.mInfluenceOwner=std::make_unique<CInfluenceMap>();
            auto* influence=army.mInfluenceMap=army.mInfluenceOwner.get();
            influence->mArmy=&army;
            influence->mCellSize=8;
        }
        auto db=std::make_unique<CAiReconDBImpl>();
        auto* p=db.get();
        army.mRecon=p;
        army.mReconOwner=std::move(db);
        return p;
    }
    void Fill(CArmyImpl& army,CAiReconDBImpl& db,const Sample& d) {
        for (U j=0;j<d.Count();++j) {
            SReconKey key(d.Id(j));
            key.mSource.Set(Source(d.Owner(j)));
            db.mBlips.emplace(key,Contact(d.Contact(j)));
        }
        for (U j=0;j<d.Size();++j) db.mOrdered.push_back(Contact(d.Contact(j)));
        for (U j=0;j<d.Size()+1;++j) db.mPending.push_back(Contact(d.Contact(j+1)));
        db.mArmy=&army;
        db.mMap=d.HasMap()?&map:nullptr;
        db.mSim=&sim;
        db.mInfluence=army.mInfluenceMap;
        db.mFogOfWar=d.Fog();
        std::shared_ptr<CIntelGrid> grids[4];
        for (U k=0;k<8;++k) {
            U id=d.Grid(k);
            if (id && !grids[id]) grids[id]=std::make_shared<CIntelGrid>(map,int(d.Step(id)));
            db.mGrids[k]=grids[id];
            if (d.ArmyFrame() && k<4) army.mConstant.mGrids[k]=grids[id];
        }
        db.mNotVisible.mSet.Add(d.Bit(0));
        db.mCannotBeCloaked.mSet.Add(d.Bit(1));
        db.mCannotBeStealthed.mSet.Add(d.Bit(2));
    }
    template<class Archive> void Bind(Archive& archive,CArmyImpl& army,const Sample& d) {
        auto bind=[&](auto* p) {
            if constexpr (std::is_same_v<Archive,BinaryReadArchive>) archive.PreRegister(REF_Make(p));
            else archive.PreRegisterOwned(REF_Make(p));
        };
        for (auto& s:sources) bind(&s);
        for (auto& b:contacts) bind(&b);
        bind(&sim);
        bind(&map);
        bind(&army);
        if (d.HasInfluence() && !d.ArmyFrame()) bind(army.mInfluenceMap);
    }
    template<class Archive> void Extra(Archive& a,CAiReconDBImpl& db,const Sample& d) {
        if (d.ExtraFields()) {
            Field(a,db.mBlips);
            Field(a,db.mOrdered);
            TransferUnowned(a,db.mInfluence);
            if constexpr (std::is_same_v<Archive,BinaryReadArchive>) SER_ReadShared(a,db.mGrids[0]);
            else SER_WriteShared(a,db.mGrids[0]);
        } else {
            auto* ptr=db.mInfluence;
            TransferUnowned(a,ptr);
            Require(ptr==db.mInfluence);
        }
    }
    void Write(FILE* file,U i) {
        Sample d(i);
        CArmyImpl army;
        auto* db=Create(army,d);
        Fill(army,*db,d);
        BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        Bind(a,army,d);
        if (d.ArmyFrame()) Field(a,army);
        else if (d.Direct()) RTYPE_Of<CAiReconDBImpl>()->mSerSave(&a,db,d.Version(),nullptr);
        else Field(a,*db);
        Extra(a,*db,d);
    }
    void Read(FILE* file,U i) {
        Sample d(i);
        CArmyImpl army;
        auto* db=d.ArmyFrame()?nullptr:Create(army,d);
        {
            BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
            Bind(a,army,d);
            if (d.ArmyFrame()) {
                Field(a,army);
                db=dynamic_cast<CAiReconDBImpl*>(army.mRecon);
            } else if (d.Direct()) RTYPE_Of<CAiReconDBImpl>()->mSerLoad(&a,db,d.Version(),nullptr);
            else Field(a,*db);
            Require(db && db==army.mReconOwner.get());
            Extra(a,*db,d);
        }
        Require(db->mArmy==&army && db->mSim==&sim && db->mMap==(d.HasMap()?&map:nullptr));
        Require(db->mInfluence==army.mInfluenceMap && !!db->mInfluence==d.HasInfluence());
        Require(db->mInfluence==army.mInfluenceOwner.get());
        Require(db->mFogOfWar==d.Fog() && db->mNotVisible.mSet.Contains(d.Bit(0)));
        Require(db->mCannotBeCloaked.mSet.Contains(d.Bit(1))==(d.Version()>0));
        Require(db->mCannotBeStealthed.mSet.Contains(d.Bit(2))==(d.Version()>0));
        for (U k=0;k<8;++k) {
            auto& g=db->mGrids[k];
            Require(!!g==!!d.Grid(k));
            if (g) Require(&g->Map()==&map && U(g->Step())==d.Step(d.Grid(k)));
            auto& other=db->mGrids[k^4];
            Require(g==other && !g.owner_before(other) && !other.owner_before(g));
            if (d.ArmyFrame() && k<4) {
                auto& constant=army.mConstant.mGrids[k];
                Require(constant==g && !constant.owner_before(g) && !g.owner_before(constant));
            }
        }
        auto it=db->mBlips.begin();
        for (U j:d.Order()) {
            Require(it!=db->mBlips.end() && it->first.mSource.Get()==Source(d.Owner(j)));
            Require(it->first.mId.value==d.Id(j) && it->second==Contact(d.Contact(j)));
            ++it;
        }
        Require(it==db->mBlips.end() && db->mOrdered.size()==d.Size() && db->mPending.size()==d.Size()+1);
        for (U j=0;j<d.Size();++j) Require(db->mOrdered[j]==Contact(d.Contact(j)));
        for (U j=0;j<d.Size()+1;++j) Require(db->mPending[j]==Contact(d.Contact(j+1)));
    }
};
} // namespace recondb

int main(int argc,char** argv) {
    try { return simarmy::Cases<recondb::Native>(argc>1 ? std::atoi(argv[1]):512,"recondb64.tmp"); }
    catch (const std::exception& e) { std::fprintf(stderr,"recondb %s\n",e.what()); return 2; }
}
