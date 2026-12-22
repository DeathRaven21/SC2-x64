#include "sti_sound.h"
#include "vector_unwind.h"
#include "../framecopies_fixture.h"

namespace framecopies {
using vector32::Read;
constexpr U width[]{60,28,12,8,4,12,16};
constexpr U constructor[]{0x887810,0x887a90,0x887d00,0x887f10,0x8881b0,0x888390,0x8887a0};
constexpr U cleanup[]{0x8878d2,0x887b53,0x887d94,0x887fb9,0x888259,0x888424,0x888821};
constexpr U assignment[]{0x8878f0,0x887b70,0x887db0,0x887fd0,0x888270,0x888440,0x888840};
constexpr U destroy[]{0x8730c0,0x871b90,0x871b10,0x871a90,0x871a10,0x871970,0x870e60};
static U control[]{0,1,1},pose;
static U Allocate(U size) {
    U p=Call(0xefe00e,{},{size});
    Check(p!=0);
    std::memset(reinterpret_cast<void*>(p),0,size);
    return p;
}
static U Buffer(U sequence) {
    auto s=Text(sequence);
    if (s.empty()) return 0;
    U p=Allocate(U(s.size())+1);
    std::memcpy(reinterpret_cast<void*>(p),s.c_str(),s.size()+1);
    return p;
}

template<Kind K> struct Original {
    U vec[4]{};
    U At(U i) const { return vec[1]+i*width[K]; }
    Original(U n,U seed) {
        if (!n) return;
        vec[1]=Allocate(n*width[K]);
        vec[2]=vec[3]=At(n);
        for (U j=0;j<n;++j) {
            U i=seed+j;
            auto* p=reinterpret_cast<U*>(At(j));
            if constexpr (K==Sound) reinterpret_cast<sounds::Request*>(p)->Init(i);
            else if constexpr (K==Scene) {
                p[0]=Value(i,2);
                if (i%3) p[1]=Buffer(i);
                p[2]=i%2;
                if (i%4) p[3]=Buffer(i+17);
            } else if constexpr (K==Pose) {
                p[0]=Value(i,0);
                if (i%3) { p[1]=P(&pose);p[2]=P(control);++control[1]; }
            } else Fields(p,i,K);
        }
    }
    Original(const Original& other) {
        U p;
        if constexpr (K==Scene) p=Call(constructor[K],{0,P(other.vec)},{P(vec)});
        else p=Call(constructor[K],{},{P(vec),P(other.vec)});
        Check(p==P(vec));
    }
    void Assign(const Original& other) {
        U p;
        if constexpr (K==Sound) p=Call(assignment[K],{},{P(vec),P(other.vec)});
        else if constexpr (K==Scene) p=Call(assignment[K],{0,0,0,0,P(vec)},{P(other.vec)});
        else p=Call(assignment[K],{P(vec)},{P(other.vec)});
        Check(p==P(vec));
    }
    void Erase(U first,U last) {
        U next=0,p;
        if constexpr (K==Pose) p=Call(0x888e50,{0,0,0,0,0,P(vec)},{P(&next),At(first),At(last)});
        else p=Call(K==Sound?0x888d10:0x888ef0,{},{P(vec),P(&next),At(first),At(last)});
        Check(p==P(&next) && next==At(first));
    }
    void Trace() const {
        Show((vec[2]-vec[1])/width[K]);Show((vec[3]-vec[1])/width[K]);
        if constexpr (K==Pose) Show(control[1]);
        for (U p=vec[1];p!=vec[2];p+=width[K]) {
            if constexpr (K==Sound) reinterpret_cast<sounds::Request*>(p)->Trace();
            else if constexpr (K==Scene) {
                Show(Read(p));Show(Read(p+8)&255);
                SceneText(reinterpret_cast<const char*>(Read(p+4)));
                SceneText(reinterpret_cast<const char*>(Read(p+12)));
            } else if constexpr (K==Pose) {
                Show(Read(p));Show(Read(p+4)==P(&pose));
                Check(Read(p+8)==(Read(p+4)?P(control):0));
            } else sticmd::Raw(reinterpret_cast<const void*>(p),width[K]);
        }
    }
    ~Original() {
        Call(destroy[K],{0,0,0,0,P(vec)});
        Check(!vec[1] && !vec[2] && !vec[3]);
    }
};
} // namespace framecopies

int main(int argc,char** argv) {
    using namespace framecopies;
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    Call(0x106f570);
    for (U k=Sound;k<=Scene;++k) vector32::Cleanup(constructor[k],{cleanup[k]});
    constexpr U limits[]{0x892692,0x892863,0x8928f3,0x8927c3,0x892562};
    for (U k=Sound;k<=Light;++k) Check(Read(limits[k])==0xffffffffu/width[k]);
    vector32::Cleanup(0x88e420,{0x88e4c9});
    vector32::Cleanup(0x88e810,{0x88e86e});
    int rc=Cases<Original>(argc,argv);
    Check(control[1]==1);
    return rc;
}
