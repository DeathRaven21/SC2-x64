#include "world_idle.h"
#include "vision.h"
#include "vector_length.h"
#include "../worldadvance_fixture.h"

namespace worldselect {
struct AdvanceTest : IdleTest {
    using IdleTest::IdleTest;
    usercmd32::Queue alt[3]{usercmd32::Queue(units[0].Address()),usercmd32::Queue(units[1].Address()),
                            usercmd32::Queue(units[2].Address())};
    U allies=5;
    U DB() { return view.Address()+0x3e0; }
    void Begin(const AdvancePlan& p) {
        army[0x100/4]=P(&allies);
        army[0x104/4]=P(&allies)+4;
        visiontest::Original::Start(DB(),256,256);
        for (U j=0;j<3;++j) {
            auto& u=units[j];
            const U category=p.units[j].category;
            if (p.Owner(j)) u.data[0x180/4]=P(army);
            if (category==1 || category==2 || category==7) u.data[0x688/4]=f[j].Address();
            if (category==2) u.data[0x684/4]=alt[j].Address();
            Byte(u.Address()+0x21e)=category==1 || category==2;
            Byte(u.Address()+0x21f)=category==2 || category==7;
            if (p.Owner(j) && int(Word(u.data[0x1ac/4]+0x684))>0)
                Call(0xaa3180,{},{P(army),u.Address()});
            else Byte(u.Address()+0x21d)=category==0 || category==3;
        }
        Call(0xaa3180,{},{P(army),0});
        orders32::Unit expired;
        expired.Init(15);
        expired.data[0x1ac/4]=units[0].data[0x1ac/4];
        Call(0xaa3180,{},{P(army),expired.Address()});
        for (U j:{2,0,1,0,2,1}) Call(0xaa3180,{},{P(army),units[j].Address()});
        U& head=expired.data[2];
        while (head) {
            U link=head;
            head=Word(link+4);
            Word(link)=Word(link+4)=0;
        }
    }
    void Step(const AdvancePlan& p,U frame) {
        Byte(0x15268bb)=p.Vision(frame);
        view.data[0x4c4/4]=p.Focus(frame);
        for (U j=0;j<3;++j) {
            auto& u=units[j];
            if (frame==1) {
                q[j].Add(commands[0],12+j,~0u);
                if (u.data[0x688/4]) f[j].Add(commands[1],14,~0u);
                if (u.data[0x684/4]) alt[j].Add(commands[2],13,~0u);
            }
            if (frame==2 && j==2) q[j].Clear(15);
            Byte(u.Address()+0x15c)=p.Built(j,frame);
            Byte(u.Address()+0x15d)=p.Dead(j,frame);
            Byte(u.Address()+0x292)=p.Busy(j,frame);
            u.data[0x24c/4]=p.CanRevive(j,frame) ? 1u<<19 : 0;
            u.data[0x130/4]=p.Radius(j,frame);
            Byte(u.Address()+0x208)=p.Hidden(j,frame);
            float a[]{p.X(j,frame)-2,4,p.Z(j,frame)-3},b[]{p.X(j,frame),9,p.Z(j,frame)};
            std::memcpy(u.data+0x9c/4,a,sizeof a);
            std::memcpy(u.data+0x80/4,b,sizeof b);
            Call(0xab7120,{0,u.Address()},{10+frame});
            Show(Byte(u.Address()+0x6bc));
            for (U k:{0x680,0x688,0x684}) {
                U queue=u.data[k/4];
                if (!queue) { Show(9); continue; }
                U entries=Call(0xaa9970,{},{queue});
                Show((Word(entries+4)-Word(entries))/8);
            }
            U handle=u.data[0x18/4];
            Show(bool(handle));
            if (handle) {
                auto& n=*visiontest::Original::Get(handle);
                Show(n.allied); floats::Print(n.from); floats::Print(n.to);
            }
        }
        visiontest::Original::Output out;
        Call(0xa1bc40,{0,DB(),P(&out)},{floats::Bits(.375f)});
        Show(out.end-out.begin);
        for (auto* c=out.begin;c!=out.end;++c) floats::Print(*c);
        if (frame==2) Call(0xaa32d0,{0,0,0,0,0,P(army)});
        if (frame==3) Call(0xaa32d0,{units[2].Address(),0,0,0,0,P(army)});
    }
    void Quick() {
        U copy[4]{};
        Call(0xaa3360,{P(army),0,0,0,P(copy)});
        Show((copy[2]-copy[1])/8);
        for (U i=copy[1];i<copy[2];i+=8) Show(Word(i)?Word(Word(i)+0x1a0):0u);
        Call(0xaa3c40,{0,0,0,0,P(copy)});
    }
    void End() {
        for (U getter:{0xaa33b0,0xaa34b0,0xaa3430}) {
            U copy[3]{};
            Call(getter,{P(army)},{P(copy)});
            for (U j:{2,1,0,2}) {
                U query[]{units[j].Address(),0,0},range[2]{};
                VerifyInput(Call(0xaa5360,{P(query)},{P(copy),P(range)})==P(range));
                Show(range[0]!=range[1]);
                Show(Call(0xaa46a0,{},{P(copy),P(query)}));
            }
            VerifyInput(!copy[2]);
            Call(0x9ca100,{0,P(copy)});
        }
        Byte(0x15268bb)=0;
        Call(0xaa3c40,{0,0,0,0,P(army)+0x268});
        for (auto& u:units) if (u.data[6]) Call(0xa1b9e0,{0,u.data[6]},{1});
        Call(0xa1baa0,{0,DB()});
    }
};
} // namespace worldselect

int main(int argc,char** argv) {
    int result=RunIdle(argc,argv,worldselect::advanceUnits,[](auto rules,unsigned n) {
        worldselect::AdvanceTests<worldselect::AdvanceTest>(rules,n);
    });
    unsigned storage=Call(0xaa5be0,{0,33});
    if (!storage) return 3;
    Call(0xbbc8a0,{},{storage});
    HookJump(0xf0dc2a,reinterpret_cast<void*>(vector32::CaptureThrow));
    Call(0xaa4c70);
    return vector32::captured?result:4;
}
