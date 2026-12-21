#pragma once
#include "animarchive.h"
#include "anipose.h"

namespace animarchive {
inline void RegisterPoseTypes() {
    pose32::RegisterTypes();
    for (U f:{0x106ac90,0x106acf0,0x106ae00,0x106ae60,0x106aec0,0x106aee0,
              0x106af00,0x106af20,0x106af40,0xb661b0}) Call(f);
}
inline void UnregisterPoseTypes() {
    for (U j=5;j--;) {
        if (Word(0x19368ac-32*j)&1) Call(0x10a2970-48*j);
        Call(0x10a2b50-96*j);
    }
    for (U f:{0x10a2880,0x10a27f0,0x10a25e0,0x10a2550}) Call(f);
    pose32::UnregisterTypes();
}

struct PoseRegistry : Registry {
    U pose=0,vector[5]{},index[5]{},element[5]{};
    PoseRegistry() {
        for (U f:{0xb5e800,0x51c3f0,0x51c5f0,0x1067040,0x1067060,0x10670a0,0x10670c0,
                  0x1067310,0x1067330}) Call(f);
        RegisterPoseTypes();
        pose=Lookup(0x153c60c);
        constexpr U desc[]{0x153c6a0,0x153c728,0x153c780,0x153c7e0,0x153c838};
        constexpr U elem[]{0x153c668,0x153c5a4,0x153c5c4,0x153c628,0x153c628};
        for (U i=0;i<5;++i) {
            U t=vector[i]=Lookup(desc[i]);
            Check(t==0x1938968-104*i && Word(t+8)==16 && Word(t+12)==1);
            index[i]=Call(Slot(t,6),{0,t});
            Check(index[i]==t+100 && !Call(Slot(t,7),{0,t}));
            element[i]=Lookup(elem[i]);
        }
        for (U t:{pose,element[1],element[2],element[3]}) Check(Word(t+20) && Word(t+28));
    }
    ~PoseRegistry() {
        UnregisterPoseTypes();
        for (U f:{0x109c910,0x109c8b0,0x109c6d0,0x109c670,0x109c640,0x109c5e0}) Call(f);
    }
    U Size(U kind,U v) const { return Call(Slot(index[kind],1),{0,index[kind]},{v}); }
    void Resize(U kind,U v,U n) const {
        Call(Slot(index[kind],2),{0,index[kind]},{v,n});
        Check(Size(kind,v)==n);
    }
    U At(U kind,U v,U i) const {
        U ref[2]{};
        Check(Call(Slot(index[kind],0),{0,index[kind]},{P(ref),v,i})==P(ref));
        Check(ref[1]==element[kind]);
        return ref[0];
    }
};
} // namespace animarchive
