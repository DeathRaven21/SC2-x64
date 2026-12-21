#pragma once
#include "gpg/fastvector.h"
#include "gpg/Geometry.h"

namespace Moho {

enum EPathType : int {};
enum EPathPointState : int {};

class CPathPoint {
public:
    gpg::Vector3 mPosition{},mVelocity{};
    EPathPointState mState{7};                                                // 0x670810
};

struct SContinueInfo {
    gpg::Vector3 mPosition{},mVelocity{},mAcceleration{};
    EPathPointState mState{8};
};

} // namespace Moho

namespace gpg {
// The path-point instantiation copies six floats through the x87 stack.
template<> void fastvector<Moho::CPathPoint>::GrowInsert(std::size_t,Moho::CPathPoint*,const Moho::CPathPoint*,const Moho::CPathPoint*);
template<> void fastvector<Moho::CPathPoint>::InsertRange(Moho::CPathPoint*,const Moho::CPathPoint*,const Moho::CPathPoint*);
template<> void fastvector<Moho::CPathPoint>::EraseRange(Moho::CPathPoint*,Moho::CPathPoint*);
template<> void fastvector<Moho::CPathPoint>::resize(std::size_t,const Moho::CPathPoint&);
} // namespace gpg

namespace Moho {
class CAiPathSpline {
public:
    gpg::fastvector_n<CPathPoint,20> mPoints;                                 // 0x66e390
    unsigned mUnknown240=0,mUnknown244=0;
    EPathType mType{};
    SContinueInfo mContinue{};

    void Reset() {                                                            // 0x66e4c0
        mPoints.ResetStorage();
        mUnknown240=mUnknown244=0;
        mType=EPathType{};
    }
};

static_assert(sizeof(CPathPoint)==0x1c && sizeof(SContinueInfo)==0x28);
void AIPATH_RegisterReflection();
} // namespace Moho
