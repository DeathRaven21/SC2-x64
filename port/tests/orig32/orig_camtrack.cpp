#include "camera_region.h"
#include "sim_unit_map.h"
#include "anipose.h"
#include "../camtrack_fixture.h"
#include <memory>

namespace camtrack {
struct Player : Original {
    U units[3][0x1c0/4]{};
    unitmap32::DB<4> db;
    scm32::Resource mesh;
    std::unique_ptr<pose32::Pose> pose;
    Player() : Original(true) {
        Check(mesh.Load("camera.scm"));
        pose=std::make_unique<pose32::Pose>(mesh,1.f);
        units[0][0x24/4]=pose->p;
        for (U j=0;j<4;++j) {
            db.nodes[j].key=101+j;
            if (j<3) {
                db.nodes[j].value=P(units[j]);
                units[j][0x1a8/4]=101+j;
            }
        }
        session[0x60/4]=P(db.head);
        session[0x64/4]=db.size;
    }
    ~Player() {
        pose.reset();
        mesh.Drop();
    }
    void Start(int i) {
        Original::Start(i);
        db.nodes[0].value=P(units[0]);
        for (int j=0;j<3;++j) {
            auto p=Position(i,j);
            for (int offset:{0x70,0x8c,0x184}) {
                units[j][offset/4]=Bits(1.f);
                std::memcpy(units[j]+offset/4+4,&p,sizeof p);
            }
            units[j][0xa8/4]=units[j][0x1a0/4]=Bits(1.f);
        }
    }
    void Expire() {
        U& first=units[0][2];
        while (first) {
            U link=first;
            first=Word(link+4);
            Word(link)=Word(link+4)=0;
        }
        db.nodes[0].value=0;
        Check(!Call(0x9bb250,{0,c}));
    }
    void Session(bool active) { Word(0x18ca63c)=active?P(session):0; }
    void Record() {
        Original::Record();
        U entity=Call(0x9bb250,{0,c});
        Print(Word(c+0xc28));
        Print(entity?Word(entity+0x1a8):0u);
        Print(Word(c+0xc30));
        Print(Word(c+0xc50));
    }
    void Finish() {
        Original::Finish();
        for (auto& u:units) Check(!u[2]);
    }
};
} // namespace camtrack

int main(int argc,char** argv) {
    return camregion::WithCamera(argc,argv,[](int n,char** args) {
        scm32::Prepare();
        Call(0x106af80);
        Call(0x106af60);
        HookJump(0xeff37c,reinterpret_cast<void*>(std::atoi));
        return camtrack::Test<camtrack::Player>(n,args);
    });
}
