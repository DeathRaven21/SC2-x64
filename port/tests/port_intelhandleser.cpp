#include "blueprint_types.h"
#include "intelhandleser_fixture.h"
#include "../src/moho/IntelHandleArchive.h"
#include "../src/moho/AiReconDB.h"
#include "../src/moho/Sim.h"

namespace intelarchive {
using namespace Moho;
using namespace gpg;

struct Native {
    Sim sim;
    STIMap map{24,16};
    CAiReconDBImpl db;
    RType *intel,*position,*counter;
    Native() {
        INTEL_RegisterHandles();
        INTEL_RegisterHandles();
        SER_RunHelpers();
        bptest::Describe<IAiReconDB>();
        bptest::Describe<CAiReconDBImpl>();
        intel=bptest::Describe<CIntel>();
        position=bptest::Describe<CIntelPosHandle>();
        counter=bptest::Describe<CIntelCounterHandle>();
        for (auto* t:{intel,RTYPE_Of<CAiReconDBImpl>()}) {
            auto ref=t->NewRef();
            Check(ref.mType==t && ref.mObj);
            ref.Delete();
            alignas(CAiReconDBImpl) unsigned char storage[sizeof(CAiReconDBImpl)]{};
            static_assert(sizeof(CAiReconDBImpl)>=sizeof(CIntel));
            auto ctor=reinterpret_cast<RRef*(*)(RRef*,void*)>(t->mFuncs[3]);
            auto dtor=reinterpret_cast<void(*)(void*)>(t->mFuncs[5]);
            ctor(&ref,storage);
            Check(ref.mObj==storage && ref.mType==t);
            dtor(storage);
        }
        for (auto* t:{position,counter}) {
            SerConstructResult result;
            t->mSerLoadConstruct(nullptr,0,nullptr,&result);
            Check(result.mObj && result.mType==t && result.mState==kTrackUnowned && result.mLoadFields);
            auto* handle=static_cast<CIntelPosHandle*>(result.mObj);
            Check(!handle->mRadius && !handle->mActive && !handle->mGrid);
            Check(REF_MakeDynamic(handle).mType==t);
            RRef{result.mObj,t}.Delete();
        }
    }
    void Save(FILE* f,U n) {
        for (U i=0;i<n;++i) {
            Sample s(i);
            auto grid=std::make_shared<CIntelGrid>(map,s.Step());
            CIntel value;
            for (U j=0;j<9;++j) if (s.Sensor(j)) {
                auto& h=value.mSensors[j];
                if (s.Counter(j)) h=std::make_unique<CIntelCounterHandle>(sim,db,EIntel(j),s.Radius(j));
                else h=std::make_unique<CIntelPosHandle>(s.HasGrid(j)?grid:nullptr,s.Radius(j));
                float pos[3];
                s.Center(j,pos);
                std::memcpy(&h->mCenter,pos,sizeof pos);
                h->mTick=s.Tick(j);
                h->mActive=s.Active(j);
                h->mDelay=s.Delay(j);
            }
            for (U j=0;j<5;++j) value.mFlags[j]={s.Flag(2*j),s.Flag(2*j+1)};
            value.Add();
            BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
            a.PreRegisterOwned(REF_MakeDynamic(&sim));
            a.PreRegisterOwned(REF_MakeDynamic(&map));
            a.PreRegisterOwned(REF_MakeDynamic(&db));
            RRef owner{};
            WriteIntel(a,s.Owned()?&value:nullptr,&owner);
            if (i<12) {
                CIntel blank;
                CIntelCounterHandle h(sim,db,INTEL_CloakField,i+10);
                CIntelPosHandle p({},i+3);
                p.Set({-1,2,-3},p.mRadius);
                intel->mSerSave(&a,&blank,0,nullptr);
                position->mSerSave(&a,&p,0,nullptr);
                counter->mSerSave(&a,&h,0,nullptr);
                WriteSensor(a,(i%2 ? &h : &p),&owner);
                WriteReconDB(a,i%4?&db:nullptr,&owner);
                a.Write(position,&p,&owner);
            }
        }
    }
    void Load(FILE* f,U n) {
        std::unique_ptr<CIntel> value;
        for (U i=0;i<n;++i) {
            Sample s(i);
            BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
            a.PreRegister(REF_MakeDynamic(&sim));
            a.PreRegister(REF_MakeDynamic(&map));
            a.PreRegister(REF_MakeDynamic(&db));
            RRef owner{};
            ReadIntel(a,value,&owner);
            Check(bool(value)==s.Owned());
            if (i<12) {
                CIntel blank;
                CIntelCounterHandle h;
                CIntelPosHandle p;
                intel->mSerLoad(&a,&blank,0,nullptr);
                position->mSerLoad(&a,&p,0,nullptr);
                counter->mSerLoad(&a,&h,0,nullptr);
                Check(!p.mGrid && p.mRadius==i+3 && p.mCenter.x==-1);
                Check(h.mRadius==i+10 && h.Owner()==&db && h.Simulation()==&sim && h.Type()==INTEL_CloakField);
                auto old=std::make_unique<CIntelPosHandle>();
                ReadSensor(a,old,&owner);
                Check(old && old->mRadius==i+(i%2 ? 10u:3u));
                IAiReconDB* ownerDB=&db;
                ReadReconDB(a,ownerDB,&owner);
                Check(ownerDB==(i%4?&db:nullptr));
                p.mRadius=0;
                a.Read(position,&p,&owner);
                Check(p.mRadius==i+3);
            }
            if (!value) continue;
            CIntelGrid* shared=nullptr;
            for (U j=0;j<9;++j) {
                auto& h=value->mSensors[j];
                Check(bool(h)==s.Sensor(j));
                if (!h) continue;
                s.Expect(j,&h->mCenter,h->mRadius,h->mTick,h->mActive,h->mDelay);
                auto* count=dynamic_cast<CIntelCounterHandle*>(h.get());
                Check(bool(count)==s.Counter(j));
                if (count) Check(count->Simulation()==&sim && count->Owner()==&db && count->Type()==EIntel(j));
                Check(bool(h->mGrid)==s.HasGrid(j));
                if (h->mGrid) {
                    if (!shared) shared=h->mGrid.get();
                    Check(h->mGrid.get()==shared && &shared->Map()==&map && shared->Step()==s.Step());
                }
            }
            for (U j=0;j<5;++j) {
                Check(value->mFlags[j].available==s.Flag(2*j));
                Check(value->mFlags[j].enabled==s.Flag(2*j+1));
            }
            value->Add();
            if (shared) std::printf("%d:%d\n",s.Step(),int(shared->Cell(1,1)));
        }
    }
};
} // namespace intelarchive
int main(int argc,char** argv) {
    return anires::Run<intelarchive::Native>(argc>1 ? std::atoi(argv[1]) : 512,"intelhandleser64.tmp");
}
