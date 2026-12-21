#include "blueprint_types.h"
#include "pathspline_fixture.h"
#include "../src/moho/AiPathSpline.h"
#include "../src/moho/ArchiveFields.h"

namespace pathspline {
using namespace Moho;
using namespace gpg;
using archive_fields::Field;
using Points=fastvector<CPathPoint>;

struct Path : CAiPathSpline {
    using Point=CPathPoint;
    void CheckSize(U n,U capacity) {
        auto* indexed=RTYPE_Of<Points>()->IsIndexed();
        Require(indexed->GetCount(&mPoints)==int(n) && mPoints.size()==n &&
                mPoints.capacity()==capacity && (mPoints.mStart==mPoints.mInline)==(capacity==20));
    }
    Point& At(U i) {
        auto ref=RTYPE_Of<Points>()->IsIndexed()->SubscriptIndex(&mPoints,i);
        Require(ref.mObj==&mPoints[i] && ref.mType==RTYPE_Of<Point>());
        return mPoints[i];
    }
    void Resize(U n) { RTYPE_Of<Points>()->IsIndexed()->SetCount(&mPoints,n); }
    void Erase(U first,U last) { mPoints.EraseRange(mPoints.mStart+first,mPoints.mStart+last); }
    void Insert(U at,const Point* from,U n) { mPoints.InsertRange(mPoints.mStart+at,from,from+n); }
};

struct Native {
    static void Register() {
        AIPATH_RegisterReflection();
        AIPATH_RegisterReflection();
        SER_RunHelpers();
        bptest::Describe<EPathType>();
        bptest::Describe<SContinueInfo>();
        auto* spline=bptest::Describe<CAiPathSpline>();
        bptest::Describe<Points>();
        bptest::Describe<EPathPointState>();
        bptest::Describe<CPathPoint>();
        using Place=RRef*(*)(RRef*,void*);
        using Destroy=void(*)(void*);
        alignas(CAiPathSpline) unsigned char buffer[sizeof(CAiPathSpline)];
        for (bool inPlace:{false,true}) {
            RRef ref{};
            if (inPlace) reinterpret_cast<Place>(spline->mFuncs[3])(&ref,buffer);
            else ref=spline->NewRef();
            auto* path=static_cast<CAiPathSpline*>(ref.mObj);
            Require(path && ref.mType==spline && (!inPlace || ref.mObj==buffer));
            Require(path->mContinue.mState==8 && path->mPoints.capacity()==20);
            auto alias=REF_MakeDynamic(path);
            Require(alias.mObj==ref.mObj && alias.mType==spline);
            RTYPE_Of<Points>()->IsIndexed()->SetCount(&path->mPoints,43);
            alias=REF_MakeDynamic(&path->mPoints[0]);
            Require(alias.mObj==path->mPoints.mStart && alias.mType==RTYPE_Of<CPathPoint>());
            if (inPlace) reinterpret_cast<Destroy>(spline->mFuncs[5])(path);
            else ref.Delete();
        }
    }
    static void Finish() {}
    void Write(FILE* f,U i) {
        Sample sample{i};
        Path path;
        sample.Prepare(path);
        bptest::Lexical(RTYPE_Of<Points>(),&path.mPoints);
        BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        if (i%3) Field(a,static_cast<CAiPathSpline&>(path));
        else RTYPE_Of<CAiPathSpline>()->mSerSave(&a,&path,1,nullptr);
        RRef owner{};
        for (U j=sample.Size();j>0;--j)
            a.WritePointer(REF_MakeDynamic(&path.At(j-1)),kTrackUnowned,&owner);
        CPathPoint single;
        sample.Fill(single,93);
        if (i&1) Field(a,single);
        else RTYPE_Of<CPathPoint>()->mSerSave(&a,&single,1,nullptr);
        Field(a,path.mContinue);
        Require(!a.mResets);
    }
    void Read(FILE* f,U i) {
        Sample sample{i};
        Path path;
        path.Resize(29);
        BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        if (i%3) Field(a,static_cast<CAiPathSpline&>(path));
        else RTYPE_Of<CAiPathSpline>()->mSerLoad(&a,&path,1,nullptr);
        path.CheckSize(sample.Size(),sample.Size()>29?sample.Size():29);
        sample.Verify(path);
        RRef owner{};
        for (U j=sample.Size();j>0;--j) {
            auto* ref=a.ReadPointer(&owner);
            Require(ref->mObj==&path.At(j-1) && ref->mType==RTYPE_Of<CPathPoint>());
        }
        CPathPoint single{},expected{};
        sample.Fill(expected,93);
        if (i&1) Field(a,single);
        else RTYPE_Of<CPathPoint>()->mSerLoad(&a,&single,1,nullptr);
        Require(!std::memcmp(&single,&expected,sizeof single));
        SContinueInfo tail{};
        Field(a,tail);
        Require(!std::memcmp(&tail,&path.mContinue,sizeof tail));
    }
};
} // namespace pathspline

int main(int argc,char** argv) {
    return simarmy::Cases<pathspline::Native>(argc>1?std::atoi(argv[1]):512,"pathspline64.tmp");
}
