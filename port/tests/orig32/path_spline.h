#pragma once
#include "blueprint_types.h"
#include "../pathspline_fixture.h"

namespace pathspline32 {
using namespace bvser32;
using simarmy::Require;
inline U spline,point,info,points,pathType,stateType,indexed;

inline void Register() {
    for (U fn:{0x106e7e0,0x106e800,0x106e840,0x106e860,0x106e8a0,0x106e8c0,
               0x106e900,0x1074bd0,0x1074bf0,0x1074c30,0x1074c50}) Call(fn);
}
inline void Resolve() {
    pathType=Lookup(0x1543600);
    info=Lookup(0x1543620);
    spline=Lookup(0x1543644);
    points=Lookup(0x1543688);
    stateType=Lookup(0x15436bc);
    point=Lookup(0x1543668);
    indexed=Call(Slot(points,6),{0,points});
}
inline void Finish() {
    for (U fn:{0x10aa020,0x10a9fc0,0x10a9f90,0x10a9f80,0x10a65a0,0x10a6570,0x10a6540,
               0x10a64e0,0x10a64b0,0x10a6450,0x10a6420,0x10a6410}) Call(fn);
}

struct Vec3 { float x,y,z; };
struct Position { Vec3 mPosition,mVelocity; int mState; };
struct ContinueInfo { Vec3 mPosition,mVelocity,mAcceleration; int mState; };
struct Path {
    using Point=Position;
    U start,end,limit,storage;
    Point small[20];
    U mUnknown240,mUnknown244;
    int mType;
    ContinueInfo mContinue;
    U tail;
    Path() {
        Require(Call(0x66e390,{0,0,0,0,P(this)})==P(this));
        Require(!mUnknown240 && !mUnknown244 && !mType && mContinue.mState==8);
    }
    Path(const Path&)=delete;
    ~Path() { Call(0x66e480,{0,0,0,0,P(this)}); }
    void Reset() { Call(0x66e4c0,{0,0,0,0,P(this)}); }
    void CheckSize(U n,U cap) {
        Require(Call(Slot(indexed,1),{0,indexed},{P(this)})==n && end-start==n*28 &&
                limit-start==cap*28 && storage==P(small) && (start==storage)==(cap==20));
    }
    void Resize(U n) { Call(Slot(indexed,2),{0,indexed},{P(this),n}); }
    Point& At(U i) {
        U ref[2]{};
        Call(Slot(indexed,0),{0,indexed},{P(ref),P(this),i});
        Require(ref[1]==point && ref[0]==start+i*28);
        return *reinterpret_cast<Point*>(ref[0]);
    }
    void Erase(U first,U last) {
        U from=start+first*28;
        Require(Call(0x670ee0,{0,start+last*28,0,0,from},{P(this)})==from);
    }
    void Insert(U at,const Point* from,U count) {
        Call(0x6708f0,{},{P(this),start+at*28,P(from),P(from+count)});
    }
};
static_assert(sizeof(Path)==0x278 && sizeof(Position)==28 && sizeof(ContinueInfo)==40);
} // namespace pathspline32
