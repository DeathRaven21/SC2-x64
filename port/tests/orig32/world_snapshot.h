#pragma once
#include "world_idle.h"
#include "selection_sets.h"
#include "../worldsnapshot_fixture.h"

namespace worldselect {
inline void RegisterUnitForms() {
    for (auto start:{0xabe680,0x108e370,0x108e380,0x108e390,0x108e3a0}) Call(start);
}
struct Snapshot : Input {
    using Input::Input;
    usercmd32::Queue alt[3]{usercmd32::Queue(units[0].Address()),usercmd32::Queue(units[1].Address()),
                            usercmd32::Queue(units[2].Address())};
    U poses[2]{},refs[2][3]{{0,16,0},{0,16,0}};
    void Script(const char* source) { VerifyInput(!ui.Run(source)); }
    void Begin(const SnapshotPlan& p) {
        Call(0x500e80,{0x1528294,0,0,0,0,P(ui.wrapper)});
        U proto[5]{},missing[5]{};
        Call(0xabe310,{0,0,0,0,P(ui.wrapper),P(proto)});
        for (U j=0;j<3;++j) {
            auto& u=units[j];
            const U address=u.Address(),kind=p.units[j].category;
            if (kind) u.data[0x688/4]=f[j].Address();
            if (kind==1) u.data[0x684/4]=alt[j].Address();
            orders32::InitSnapshot(u);
            Call(0x4fb100,{},{address+0x1c8,P(proto),P(missing),P(missing),P(missing)});
            u.data[0x1c8/4]=0x13a0a44;
            blueprint32::Set(ui.Get(),u.data+0x1e8/4,j==0?"a":j==1?"b":"c");
        }
        orders32::Unit expired;
        expired.Init(15);
        Call(0x4fb100,{},{expired.Address()+0x1c8,P(proto),P(missing),P(missing),P(missing)});
        expired.data[0x1c8/4]=0x13a0a44;
        blueprint32::Set(ui.Get(),expired.data+0x1e8/4,"gone");
        orders32::Detach(expired);
        blueprint32::Release(proto);
        VerifyInput(ui.Top()==1);
        Call(0x426690,{},{ui.Get(),1});
    }
    void Step(const SnapshotPlan& p,U frame,U j) {
        const U u=units[j].Address();
        alignas(8) U s[0x450/4]{};
        Call(0x68ce80,{},{P(s)});
        s[0]=p.Builder(j,frame);
        for (U i=0;i<11;++i) Byte(P(s)+0x68+i)=p.Flag(j,frame,i);
        for (U k=0;k<2;++k) if (p.Pose(j,frame,k)) {
            s[0xe0/4+2*k]=P(poses+k);
            s[0xe4/4+2*k]=P(refs[k]);
            ++refs[k][1];
        }
        for (U k=0;k<3;++k) for (U i=0;i<p.Count(j,frame,k);++i) {
            U id=p.Id(j,frame,k,i);
            Call(0x7a1f40,{0,P(s)+0xf0+0x30*k,P(&id)});
        }
        Call(0xab6d80,{0,u},{P(s),p.Flags(j,frame)});
        Show(Word(u+0x698));
        U link=Word(u+0x678);
        Show(link?Word(link+0x1a0):0u);
        Show(Byte(u+0x220));Show(Byte(u+0x221));
        for (U i:{2,4,9,10}) Show(Byte(u+0x290+i));
        for (U k=0;k<2;++k) {
            Show(Word(u+0x1c+k*8)==P(poses+k));
            Show(refs[k][1]-16);
        }
        Show(Mask(Selection()));
        U k=0;
        for (auto* queue:{q+j,alt+j,f+j}) {
            if (!Word(u+0x680+4*k++)) { Show(~0u);continue; }
            U entries=queue->Commands();
            Show((Word(entries+4)-Word(entries))/8);
            for (U i=Word(entries);i<Word(entries+4);i+=8)
                Show(Word(i)?Word(Word(i)+0xb0):0u);
        }
        Call(0x620d30,{},{P(s)});
    }
    void End() {
        for (const auto& ref:refs) VerifyInput(ref[1]==16);
        for (auto& u:units) {
            orders32::ReleaseSnapshot(u);
            orders32::Detach(u);
        }
    }
};
} // namespace worldselect
