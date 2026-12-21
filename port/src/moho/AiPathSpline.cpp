#include "AiPathSpline.h"
#include "ArchiveFields.h"
#include "BlueprintType.h"
#include "BoundsReflect.h"
#include "SerializedEnum.h"
#include "gpg/RFastVectorType.h"
#include <algorithm>
#include <cstring>

namespace gpg {
namespace {
using Moho::CPathPoint;

// FLD/FSTP quiets signaling NaNs. Leave every untouched point alone.
void CopyPoint(CPathPoint& to,const CPathPoint& from) {
    for (int i=0;i<3;++i) to.mPosition[i]=LoadX87(from.mPosition[i]);
    for (int i=0;i<3;++i) to.mVelocity[i]=LoadX87(from.mVelocity[i]);
    to.mState=from.mState;
}
CPathPoint* Forward(const CPathPoint* first,const CPathPoint* last,CPathPoint* out) {
    while (first!=last) CopyPoint(*out++,*first++);                          // 0x670fa0, 0x671a10
    return out;
}
void Backward(const CPathPoint* first,const CPathPoint* last,CPathPoint* out) {
    while (first!=last) CopyPoint(*--out,*--last);                           // 0x671950, 0x6719c0
}
} // namespace

template<> void fastvector<Moho::CPathPoint>::GrowInsert(                    // 0x670f20
        std::size_t cap,CPathPoint* pos,const CPathPoint* first,const CPathPoint* last) {
    auto* buffer=new CPathPoint[cap];
    auto* out=Forward(mStart,pos,buffer);
    out=Forward(first,last,out);
    mEnd=Forward(pos,mEnd,out);
    if (mStart==mOriginal) std::memcpy(static_cast<void*>(mOriginal),&mCapacity,sizeof mCapacity);
    else delete[] mStart;
    mStart=buffer;
    mCapacity=buffer+cap;
}

template<> void fastvector<Moho::CPathPoint>::InsertRange(                   // 0x6708f0
        CPathPoint* pos,const CPathPoint* first,const CPathPoint* last) {
    auto n=last-first;
    auto needed=size()+n;
    if (needed>capacity()) {
        GrowInsert(std::max(2*capacity(),needed),pos,first,last);
        return;
    }
    auto tail=mEnd-pos;
    if (n>tail) {
        auto* out=Forward(first+tail,last,mEnd);
        mEnd=Forward(pos,mEnd,out);
        Backward(first,first+tail,pos+tail);
    } else {
        auto* oldEnd=mEnd;
        mEnd=Forward(oldEnd-n,oldEnd,oldEnd);
        Backward(pos,oldEnd-n,oldEnd);
        Backward(first,last,pos+n);
    }
}

template<> void fastvector<Moho::CPathPoint>::EraseRange(CPathPoint* first,CPathPoint* last) {
    if (first!=last) mEnd=Forward(last,mEnd,first);                           // 0x670ee0
}

template<> void fastvector<Moho::CPathPoint>::resize(std::size_t n,const CPathPoint& fill) {
    if (n<=size()) mEnd=mStart+n;                                             // 0x670a70
    else {
        reserve(n);
        while (mEnd!=mStart+n) CopyPoint(*mEnd++,fill);
    }
}
} // namespace gpg

namespace Moho {
namespace {
using namespace gpg;
using archive_fields::Field;

template<class Archive> void Point(Archive* a,void* object,int,RRef*) {        // 0x706890, 0x706940
    auto& p=*static_cast<CPathPoint*>(object);
    Field(*a,p.mPosition);
    Field(*a,p.mVelocity);
    Field(*a,p.mState);
}

template<class Archive> void ContinueInfo(Archive* a,void* object,int,RRef*) { // 0x671210, 0x6712f0
    auto& c=*static_cast<SContinueInfo*>(object);
    Field(*a,c.mPosition);
    Field(*a,c.mVelocity);
    Field(*a,c.mAcceleration);
    Field(*a,c.mState);
}

// The archive registers each point after transferring the entire vector.
// The final storage remains stable for references to individual path points.
void Load(ReadArchive* a,void* object,int,RRef*) {                            // 0x671cc0
    auto& s=*static_cast<CAiPathSpline*>(object);
    Field(*a,static_cast<fastvector<CPathPoint>&>(s.mPoints));
    for (auto& p:s.mPoints) a->PreRegister(REF_MakeDynamic(&p));
    a->ReadUInt(&s.mUnknown240);
    a->ReadUInt(&s.mUnknown244);
    Field(*a,s.mType);
    Field(*a,s.mContinue);
}

void Save(WriteArchive* a,void* object,int,RRef*) {                           // 0x671e70
    auto& s=*static_cast<CAiPathSpline*>(object);
    Field(*a,static_cast<fastvector<CPathPoint>&>(s.mPoints));
    for (auto& p:s.mPoints) a->PreRegisterOwned(REF_MakeDynamic(&p));
    a->WriteUInt(s.mUnknown240);
    a->WriteUInt(s.mUnknown244);
    Field(*a,s.mType);
    Field(*a,s.mContinue);
}
} // namespace

void AIPATH_RegisterReflection() {
    BOUNDS_RegisterReflection();
    detail::RegisterSerializedEnum<EPathType>("EPathType",".?AW4EPathType@Moho@@");
    static BlueprintType<SContinueInfo> continuation("SContinueInfo",".?AUSContinueInfo@Moho@@",nullptr);
    static SerSaveLoadHelper<SContinueInfo> infoFields(ContinueInfo<ReadArchive>,ContinueInfo<WriteArchive>);
    static BlueprintType<CAiPathSpline> spline("CAiPathSpline",".?AVCAiPathSpline@Moho@@",
        [](auto& type){ type.Defaults(); });                                  // 0x66e1f0
    static SerSaveLoadHelper<CAiPathSpline> splineFields(Load,Save);
    RTYPE_RegisterFastVector<CPathPoint>(".?AV?$fastvector@VCPathPoint@Moho@@@gpg@@");
    detail::RegisterSerializedEnum<EPathPointState>("EPathPointState",".?AW4EPathPointState@Moho@@");
    static BlueprintType<CPathPoint> point("CPathPoint",".?AVCPathPoint@Moho@@",nullptr);
    static SerSaveLoadHelper<CPathPoint> pointFields(Point<ReadArchive>,Point<WriteArchive>);
}
} // namespace Moho
