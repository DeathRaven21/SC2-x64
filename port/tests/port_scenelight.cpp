#include "scenelight_fixture.h"
#include "../src/moho/SceneLights.h"
#include "../src/moho/SharedRandom.h"

namespace light_scene {
using namespace Moho;
using namespace Moho::draw;
struct Native {
    SharedRandom random{seconds,millis};
    DynamicLightPool pool;
    SceneLights scene{pool,&random};
    U Allocate() { return pool.Allocate(); }
    void Clear() { scene.Clear(); }
    U Create(Vector3 p,Vector3 d,float radius,int index,int tick,bool) {
        return scene.Create(p,d,radius,index,tick);
    }
    void Edit(U id,Vector3 p,Vector3 d,float radius,int index,U entity,int bone) {
        scene.SetPosition(id,p);
        scene.SetDirection(id,d);
        scene.SetRadius(id,radius);
        scene.SetIndex(id,index);
        scene.SetAttachment(id,{entity},bone);
    }
    void Set(const Light& v,int tick) {
        SimFrame f;
        f.mTick=tick;
        f.mNewLights.push_back({v.id,v.id,v.position,v.direction,v.radius,v.index,
                                v.fadeIn,v.duration,v.fadeOut,{v.entity},v.bone});
        scene.Apply(f);
    }
    void Remove(U id) {
        SimFrame f;
        f.mRemovedLights.push_back(id);
        scene.Apply(f);
    }
    void Update(int tick,float fraction,float range,bool visible,bool attached,Pose root,Pose child) {
        Frustum f;
        Volume(f,range);
        scene.Prepare(tick,fraction,f,[&](EntId id,int bone,VTransform& t) {
            if (!attached || id.value!=owner) return false;
            auto& p=bone==-1?root:child;
            std::memcpy(&t.rotation,p.rotation,sizeof p.rotation);
            t.position=p.position;
            return true;
        },[&](gpg::Rect2f) { return visible; });
        Print(scene.DirectionCount());
        for (U j=0;j<scene.DirectionCount();++j) Print(scene.Directions()[j]);
    }
    void Visit(U id) {
        Print(U(pool.Active(id)));
        if (auto* v=scene.Find(id))
            Sample(v->position,v->direction,v->radius,v->ramp,v->index,v->affectsTerrain);
    }
};
} // namespace light_scene

int main(int argc,char** argv) {
    return light_scene::Run<light_scene::Native>(argc>1?std::atoi(argv[1]):512);
}
