#pragma once
#include "animarchive_fixture.h"
#include <array>
#include <cstring>

namespace animarchive {
using Transform=std::array<float,7>;

inline U Bones() { return Mesh() ? scmtest::Get(scmtest::file.data()+44) : 0; }
inline U VisibleCount() { return (sequence%6==3 && Bones()) ? Bones()-1 : Bones(); }
inline U Controls() { return sequence%5; }
inline U ExtraBones() { return (sequence*7)%11; }
inline float Scale() { return 1.f+float(sequence%5)*.25f; }
inline U Flags(U index) { return (index*13+sequence*37)&0xfe; }
inline Transform TransformFor(U i) {
    floats::Random rng{0x5fb020+sequence*100+i};
    Transform value;
    for (auto& x:value) x=rng.Value()/1024;
    return value;
}
inline void Set(void* target,U index) {
    auto t=TransformFor(index);
    std::memcpy(target,t.data(),sizeof t);
}
inline void Expect(const void* value,U index) {
    auto t=TransformFor(index);
    Check(!std::memcmp(value,t.data(),sizeof t));
}
inline void CheckLexical(const std::string& name,const std::string& value,const void* p,U count) {
    std::string prefix=name+" at 0x";
    Check(value.compare(0,prefix.size(),prefix)==0);
    char* end=nullptr;
    Check(std::strtoull(value.c_str()+prefix.size(),&end,16)==reinterpret_cast<std::uintptr_t>(p));
    Check(", size="+std::to_string(count)==end);
    std::printf("%s %u\n",name.c_str(),count);
}
template<class T,class S> void SetMembers(T& interp,S& user,U i) {
    interp.mTime[0]=Time()+i;
    interp.mTime[1]=Time()-i;
    interp.mWeight[0]=.25f*i;
    interp.mWeight[1]=1.f-.25f*i;
    interp.mId=Value(10+i);
    user.mTime=-Time();
    user.mRate=float(i)+.5f;
    user.mStartTick=float(sequence);
    user.mId=Value(13+i);
}
template<class T,class S> void CheckMembers(const T& interp,const S& user,U i) {
    Check(interp.mTime[0]==Time()+i && interp.mTime[1]==Time()-i);
    Check(interp.mWeight[0]==.25f*i && interp.mWeight[1]==1.f-.25f*i);
    Check(interp.mId==Value(10+i));
    Check(user.mTime==-Time() && user.mRate==float(i)+.5f && user.mStartTick==float(sequence));
    Check(user.mId==Value(13+i));
}
} // namespace animarchive
