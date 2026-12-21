#pragma once
#include "aniresource_fixture.h"
#include "animcontrol_fixture.h"

namespace animarchive {
using namespace anires;

inline bool Mesh() { return sequence%5!=2; }
inline bool Clip() { return sequence%7!=4; }
inline bool Cached() { return sequence%4!=0; }
inline U Count() { return (sequence*7)%15; }
inline int Value(U index) { return index ? int((sequence+99)*0x7acf031u+index) : -1; }
inline int Map(U index) { return index%3==2 ? -1 : 0; }
inline float Time() { return float(int(sequence%37)-16)*.375f; }
inline void Lexical(const std::string& value,const void* object) {
    if (!object) {
        Check(value=="NULL");
        return;
    }
    const std::string prefix="[AnimControl at 0x";
    Check(value.compare(0,prefix.size(),prefix)==0);
    char* end=nullptr;
    Check(std::strtoull(value.c_str()+prefix.size(),&end,16)==reinterpret_cast<std::uintptr_t>(object));
    Check(std::string(end)=="]");
}

template<class Control>
void Fill(Control& c) {
    c.mFade={Time(),-1.f,float(sequence),.5f,.25f,.75f,Value(sequence)};
    c.mTime=-.5f;
    c.mPreviousTime=1.75f;
    c.mUnknown38=-Time();
    c.mRate=.5f+Time();
    c.mMode=decltype(c.mMode)(sequence%4);
    c.mId=Value(3);
    c.mUsePreviousTime=(sequence&1)!=0;
    c.mUnknown69=(sequence&2)!=0;
    c.mSample.mFraction=.4f;
    c.mSample.mComplement=.6f;
    c.mSample.mValid=Cached();
}
template<class Control>
void Verify(const Control& c) {
    Check(c.mFade.mValue==Time() && c.mFade.mElapsed==-1.f && c.mFade.mDuration==float(sequence));
    Check(c.mFade.mStart==.5f && c.mFade.mTarget==.25f && c.mFade.mPrevious==.75f);
    Check(c.mFade.mZeroTicks==Value(sequence));
    Check(c.mUnknown38==-Time() && c.mRate==.5f+Time() && c.mId==Value(3));
    Check(c.mUsePreviousTime==bool(sequence&1) && c.mUnknown69==bool(sequence&2));
    Check(c.mSample.mValid==Cached());
    std::printf("%d %08x %08x %08x %08x %08x\n",int(c.mMode),floats::Bits(c.mSampleTime),
                floats::Bits(c.mTime),floats::Bits(c.mPreviousTime),
                floats::Bits(c.mSample.mFraction),floats::Bits(c.mSample.mComplement));
}
} // namespace animarchive
