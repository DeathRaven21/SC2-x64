#include "intelreflect_fixture.h"
#include "../src/moho/IntelReflect.h"
#include "../src/moho/HeightMap.h"
#include "gpg/Archive.h"

namespace intelreflect {
using namespace Moho;
using namespace gpg;
using Vector=std::vector<SDelayedSubVizInfo>;
static RType *mapType,*gridType,*infoType,*vectorType;
static const RIndexed* indices;
static void Describe(RType* t,int n) {
    std::printf("%s %d %d %d%d%d%d%d\n",t->GetName(),t->mSize==n,t->mVersion,
        !!t->mSerSaveConstructArgs,!!t->mSerSave,!!t->mSerLoadConstruct,!!t->mSerLoad,!!t->mFuncs[2]);
}
struct Session {
    HeightMap heights;
    STIMap map;
    CIntelGrid grid;
    Vector records;
    Session(int w,int h,int step) : heights(w,h),map(heights),grid(map,step) {
        grid.Add({1,2,3},6);
        grid.DelayRemoval({1,2,3},6,.3f);
        Check(!grid.Delayed().empty());
        Check(REF_MakeDynamic(&grid).mType==gridType);
        auto ref=REF_MakeDynamic(&map);
        Check(ref.mType==mapType && REF_UpcastStatic(ref,mapType).mObj==&map);
    }
    static void Setup() {
        INTELGRID_RegisterReflection();
        INTELGRID_RegisterReflection();
        mapType=RTYPE_Of<STIMap>();
        infoType=RTYPE_Of<SDelayedSubVizInfo>();
        gridType=RTYPE_Of<CIntelGrid>();
        vectorType=RTYPE_Of<Vector>();
        indices=vectorType->IsIndexed();
        Check(indices && !vectorType->IsPointer());
        for (int phase=0;phase<2;++phase) {
            if (phase) SER_RunHelpers();
            Describe(infoType,sizeof(SDelayedSubVizInfo));
            Describe(gridType,sizeof(CIntelGrid));
            Describe(vectorType,sizeof(Vector));
            Describe(mapType,sizeof(STIMap));
        }
    }
    static void Finish() {}
    void Resize(U n) { indices->SetCount(&records,n); }
    void Set(U i,Record r) {
        auto ref=indices->SubscriptIndex(&records,i);
        Check(ref.mObj==&records[i] && ref.mType==infoType);
        records[i]={r.position,r.radius,r.ticks};
    }
    void Reserve(U n) { records.reserve(n); }
    void Insert(U i,U n,Record r) {
        records.insert(records.begin()+i,n,{r.position,r.radius,r.ticks});
    }
    void CheckVector() {
        U n=unsigned(indices->GetCount(&records));
        Check(n==records.size());
        Lexical(vectorType->GetLexical(REF_Make(&records)),n);
        Print(n);
        for (auto& record:records) Print(record);
    }
    void Mutate() {
        auto copy=records;
        Vector tmp;
        tmp=copy;
        if (!copy.empty()) {
            copy.erase(copy.begin());
            if (!copy.empty()) copy.erase(copy.begin(),copy.begin()+1);
            copy=tmp;
            tmp.erase(tmp.begin());
            copy=tmp;
        }
        records.swap(copy);
    }
    void Save(FILE* f,Record r,U mode) {
        if (mode==0) {
            auto borrow=std::shared_ptr<FILE>(f,[](FILE*){});
            {
                BinaryWriteArchive invalid(borrow);
                invalid.WritePointer(REF_Make<STIMap>(nullptr),kTrackUnowned,nullptr);
                invalid.WriteInt(1);
            }
            std::rewind(f);
            {
                BinaryReadArchive reader(borrow);
                SerConstructResult result;
                try {
                    gridType->mSerLoadConstruct(&reader,0,nullptr,&result);
                    Check(false);
                } catch (const std::runtime_error&) {
                    Check(!result.mObj);
                }
            }
            std::rewind(f);
        }
        BinaryWriteArchive a(std::shared_ptr<FILE>(f,[](FILE*){}));
        a.PreRegisterOwned(REF_MakeDynamic(&map));
        for (int j=0;j<3;++j) a.WritePointer(REF_MakeDynamic(mode&1?&map:nullptr),kTrackUnowned,nullptr);
        if (mode==0) {
            for (int j=0;j<2;++j) a.WritePointer(REF_MakeDynamic(&grid),kTrackUnowned,nullptr);
        } else {
            SerSaveConstructResult result;
            gridType->mSerSaveConstructArgs(&a,&grid,0,nullptr,&result);
            Check(result.mState==kTrackUnowned && result.mSaveFields);
            gridType->mSerSave(&a,&grid,0,nullptr);
        }
        SDelayedSubVizInfo fill(r.position,r.radius,r.ticks);
        a.Write(infoType,&fill,nullptr);
        a.Write(infoType,&fill,nullptr);
        a.Write(vectorType,&records,nullptr);
    }
    void Load(FILE* f,U mode) {
        BinaryReadArchive a(std::shared_ptr<FILE>(f,[](FILE*){}));
        a.PreRegister(REF_MakeDynamic(&map));
        for (int j=0;j<3;++j) Check(a.ReadPointer(nullptr)->mObj==(mode&1?&map:nullptr));
        CIntelGrid* object=nullptr;
        if (mode==0) {
            auto* ptr=a.ReadPointer(nullptr);
            object=static_cast<CIntelGrid*>(ptr->mObj);
            Check(ptr->mType==gridType && ptr->mState==kTrackUnowned);
            Check(a.ReadPointer(nullptr)->mObj==object);
        } else {
            SerConstructResult result;
            gridType->mSerLoadConstruct(&a,0,nullptr,&result);
            Check(result.mType==gridType && result.mState==kTrackUnowned && result.mLoadFields);
            object=static_cast<CIntelGrid*>(result.mObj);
            gridType->mSerLoad(&a,object,0,nullptr);
        }
        Check(object && &object->Map()==&map && object->Step()==grid.Step());
        Check(object->Width()==grid.Width() && object->Height()==grid.Height());
        Check(object->Delayed().empty());
        for (int v:object->Cells()) Check(v==0);
        if (mode) RRef{object,gridType}.Delete();
        for (int j=0;j<2;++j) {
            SDelayedSubVizInfo info{};
            a.Read(infoType,&info,nullptr);
            Print(info);
        }
        Resize(3);
        a.Read(vectorType,&records,nullptr);
        CheckVector();
    }
};
} // namespace intelreflect

int main(int argc,char** argv) {
    return intelreflect::Run<intelreflect::Session>(argc,argv,"intelreflect64.tmp");
}
