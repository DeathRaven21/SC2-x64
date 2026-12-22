#include "IndicatorWires.h"
#include "BatchCache.h"
#include "CameraImpl.h"
#include "CameraUpdate.h"
#include "MeshInstance.h"
#include "PrimBatcher.h"
#include "UserFrame.h"
#include "WirePrimitives.h"

namespace Moho::draw {
namespace {
struct Lines {
    PrimBatcher& batch;
    const UserFrameReceiver& frame;
    void Select(const char* name) { batch.Select(name); }
    void Solid(unsigned color) { batch.SetTexture(BatchTextureCache::Get().Solid(color)); }
    void SetView(const gpg::Matrix4& m) { batch.SetView(m); }
    void SetProjection(const gpg::Matrix4& m) { batch.SetProjection(m); }
    void Box(const Box3f& b,unsigned color) {
        DrawWireBox(batch,{b.center,{b.axis[0],b.axis[1],b.axis[2]},b.extent},color);
    }
    void Sphere(gpg::Vector3 center,float radius) { DrawWireSphere(batch,center,radius); }
    void Flush() { batch.Flush(); }

    bool Selection(const UserUnit& unit,float fraction,Box3f& box,gpg::Vector3& p) {
        const auto& entries=frame.Entries();
        auto found=entries.find(unit.mId.value);
        if (found==entries.end() || found->second.object.get()!=&unit) return false;
        auto& record=found->second;
        auto* mesh=record.data.mScmResource ? &record.data.mScmResource->Bounds():nullptr;
        box=record.pose.Selection(record.data,fraction,mesh,unit.mBlueprint);
        p=record.pose.Interpolate(record.data,fraction).position;
        return true;
    }
    const SpatialTree& RenderTree() const { return MeshRenderer::Get().Tree(); }
    UserModelBounds Bounds(void* instance) const {
        return static_cast<MeshInstance*>(instance)->Bounds();
    }
};
} // namespace

void WireIndicatorLayers::SelectionMeshes(const CameraImpl& camera,float fraction) {
    Lines lines{batch,frame};
    IndicatorWires::Selection(lines,camera.View(),visibility.Units(),fraction);
}
void WireIndicatorLayers::CullVolume(const CameraImpl& camera) {
    Lines lines{batch,frame};
    IndicatorWires::Models(lines,camera.View(),false);
}
void WireIndicatorLayers::InterpolatedSphere(const CameraImpl& camera) {
    Lines lines{batch,frame};
    IndicatorWires::Models(lines,camera.View(),true);
}
void WireIndicatorLayers::RenderSpatialDB(const CameraImpl& camera) {
    Lines lines{batch,frame};
    IndicatorWires::Spatial(lines,camera.View(),nullptr);
}
void WireIndicatorLayers::SessionSpatialDB(UserFrameReceiver& user,const CameraImpl& camera) {
    Lines lines{batch,user};
    IndicatorWires::Spatial(lines,camera.View(),&user.Scene());
}
} // namespace Moho::draw
