#include "camerafocus_native.h"
#include "camerafollow_fixture.h"

namespace camfocus {
struct Follow : Driver {
    float now;
    Follow(const Trial& t,const HeightMap& map) : Driver(t,map),now(t.Time()) {
        c.lockFocus=true;
        c.tracking.clock=[this] { return now; };
        c.tracking.easing=(t.n/7)%3;
        c.tracking.pose=[&t](const UserEntity& entity,float fraction,int bone) {
            U i=entity.mId.value-100;
            auto p=Logical(t,i);
            if (bone==-1) p.position=p.position+previousOffset-previousOffset*fraction;
            else if (t.n%11) p=Skeleton(t,i,bone!=0);
            return draw::Pose{{p.w,p.x,p.y,p.z},p.position};
        };
    }
    void Subjects(U mask,const Trial& t,int bone,float duration,float turn) {
        UserSelection selected;
        for (U i=0;i<4;++i) if (mask&(1u<<i)) selected.try_emplace(units+i,units+i);
        c.FollowSelection(selected,t.tilt,t.distance,duration,turn,bone);
    }
    void Frame(float time,float fraction,float elapsed) {
        now=time;
        c.Advance(terrain,fraction,elapsed);
        Report();
        Print(U(c.tracking.bone));Print(c.tracking.pitchOffset);
    }
};
} // namespace camfocus

int main(int argc,char** argv) {
    return camfocus::Run<Moho::HeightMap>(argc,argv,[](const auto& t,const auto& map) {
        camfocus::Follow d(t,map);
        camfocus::Track(d,t);
    });
}
