#include "camerafocus_native.h"
#include "../src/moho/CameraList.h"
#include "../src/moho/SpatialTree.h"
#include "../src/moho/UserResearch.h"
#include "camerascene_fixture.h"

namespace camfocus {
struct Scene : Driver {
    UserArmy armies[2];
    UserArmyContext player{0};
    CameraList cameras;
    CameraUpdate& updates=cameras.Add(c);
    float now;
    bool active=true;
    SpatialTree tree;
    std::unique_ptr<UserEntity> items[count];
    SpatialTreeEntry links[count];
    Scene(const Trial& t,const HeightMap& h) : Driver(t,h),now(t.Time()) {
        c.controller=false;
        c.lockFocus=c.lockFov=true;
        c.tracking.clock=[this] { return now; };
        player.armies={armies,armies+1};
        tree.Resize(side,side);
        updates.useClock=t.n%4==1;
        c.gameClock=t.n%4==3;
        updates.clock=[this] { return now; };
        updates.lastTime=now;
        if (c.gameClock==1) {
            updates.clock={};
            c.tracking.clock={};
            c.InstallClocks([this] {
                return active ? GameTimeSource::Frame{int(now),now-int(now)} : GameTimeSource::Frame{};
            });
            updates.lastTime=float(c.MotionTime());
        }
    }
    void Attach(U j,U owner,bool unit,bool dead,U mask,const Box& b) {
        if (unit) items[j]=std::make_unique<UserUnit>();
        else items[j]=std::make_unique<UserEntity>();
        auto& entity=*items[j];
        entity.mDead=dead;
        entity.mId={owner<<20|j};
        links[j].Attach(tree,&entity,mask|owner,b);
    }
    void Expire(U j) { links[j].Detach();items[j].reset(); }
    void Kill(U j) { items[j]->mDead=true; }
    void Range(float range) { c.SetTargetDistance(range); }
    template<class List> void Show(const List& list) {
        Print(U(list.size()));
        for (const auto& item:list) Print(item.Get()?item.Get()->mId.value:~0u);
    }
    void Frame(float elapsed,U focus,bool present) {
        now+=elapsed;
        active=present;
        CameraScene scene{tree,player,focus};
        cameras.Advance(terrain,.375f,(updates.useClock || c.gameClock==1) ? .0625f : elapsed,present?&scene:nullptr);
        Print(updates.lastTime);Print(updates.visibilityTime);Print(updates.lastRange);
        Print(c.shake.Sign());Print(c.EyeRange());Print(c.View().pose);
        Show(updates.Entities());Show(updates.Units());Show(updates.FocusUnits());
        Print(U(updates.Visible().size()));
    }
};
} // namespace camfocus

int main(int argc,char** argv) {
    return camfocus::Run<Moho::HeightMap>(argc,argv,[](const auto& t,const auto& map) {
        camfocus::Scene d(t,map);
        camfocus::Updates(d,t);
    });
}
