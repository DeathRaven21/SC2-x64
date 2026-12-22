#include "indicatorwires_fixture.h"
#include "../src/moho/IndicatorWires.h"
#include "../src/moho/UserBounds.h"

namespace debugwire {
using namespace Moho;
using namespace Moho::draw;
struct Native {
    Camera camera;
    SpatialTree models,session;
    SpatialTreeEntry slots[32],records[32];
    UserBounds pose;
    SSTIEntityVariableData data;
    struct Link {
        const picking::Sample* ptr;
        auto* Get() const { return ptr; }
    } visible[4]{};
    gpg::Matrix4 view{},projection{};
    explicit Native(const Test& t) {
        models.Resize(128,128);
        session.Resize(128,128);
        for (U i=0;i<t.modelCount;++i) {
            auto* object=const_cast<Actor*>(t.actors+i);
            slots[i].Attach(models,object,0x800,t.bounds[i]);
            if (i&1) records[i].Attach(session,object,0x100,t.bounds[i]);
        }
        camera.world.Reset();
        auto& planes=camera.world.planes;
        planes.InsertRange(planes.mStart,t.planes,t.planes+t.planeCount);
        camera.world.Rebuild();
        camera.pixel=t.pixel;
        camera.matrices.view=t.view;
        camera.matrices.projection=t.projection;
        auto convert=[](picking::Pose p) { return VTransform{{p.w,p.x,p.y,p.z},p.p}; };
        data.mTransform28=convert(t.unit.current);
        data.mTransform44=convert(t.unit.previous);
        data.mUnknown0C=t.unit.scale;
        data.mUnknown60=t.unit.rate;
        pose.SetScale(data,nullptr);
        visible[1].ptr=&t.unit;
        if (t.occupied) visible[3].ptr=&t.unit;
    }

    void Select(const char* name) { output.Select(name); }
    void Solid(U color) { output.Solid(color); }
    void SetView(const gpg::Matrix4& m) { view=m; }
    void SetProjection(const gpg::Matrix4& m) { projection=m; }
    template<class T> void Box(const T& b,U color) { static_assert(sizeof b==60);output.Box(&b,color); }
    void Sphere(gpg::Vector3 center,float radius) { output.Sphere(center,radius); }
    void Flush() { output.Flush(&view,&projection); }
    bool Selection(const picking::Sample& unit,float f,Box3f& box,gpg::Vector3& p) {
        box=pose.Selection(data,f,unit.mode>2?&unit.mesh:nullptr,nullptr);
        p=pose.Interpolate(data,f).position;
        return true;
    }
    const auto& RenderTree() const { return models; }
    Actor Bounds(void* instance) const { return *static_cast<Actor*>(instance); }
    void SelectionMeshes(const Camera& c,float f) { IndicatorWires::Selection(*this,c,visible,f); }
    void CullVolume(const Camera& c) { IndicatorWires::Models(*this,c,false); }
    void InterpolatedSphere(const Camera& c) { IndicatorWires::Models(*this,c,true); }
    void RenderSpatialDB(const Camera& c) { IndicatorWires::Spatial(*this,c,nullptr); }
    void SessionSpatialDB(SpatialTree& tree,const Camera& c) { IndicatorWires::Spatial(*this,c,&tree); }

    void Storage() {
        gpg::fastvector_n<void*,20> pointers;
        gpg::fastvector_n<gpg::AxisAlignedBox,20> boxes;
        models.Query(0xf00,pointers);
        session.DebugBounds(boxes);
        auto inspect=[](auto& data) {
            output.hash.Add(U(data.end()-data.begin()));
            output.hash.Add(data.begin()==data.mOriginal);
            data.ResetStorage();
            Check(data.empty() && data.begin()==data.mOriginal && data.capacity()==20);
        };
        inspect(pointers);
        inspect(boxes);
        gpg::AxisAlignedBox array[20]{};
        struct External : gpg::fastvector<gpg::AxisAlignedBox> {} external;
        external.InitBuffer(array,20);
        models.DebugBounds(external);
        inspect(external);
    }
    void Draw(const Test& t) {
        Storage();
        IndicatorSettings flags;
        flags.selectionMeshes=t.flags&1;
        flags.cullVolume=t.flags&2;
        flags.interpolatedSphere=t.flags&4;
        flags.renderSpatialDB=t.flags&8;
        flags.sessionSpatialDB=t.flags&16;
        IndicatorWires::CameraLayers(*this,&camera,t.unit.fraction,flags);
        IndicatorWires::SpatialLayers(*this,&camera,&session,flags);
    }
};
} // namespace debugwire
int main(int argc,char** argv) { return debugwire::Run<debugwire::Native>(argc,argv); }
