#include "SimDriverInput.h"
#include "SimDriver.h"
#include "MatrixOps.h"
#include "Sim.h"
#include "SimulationControl.h"
#include "../gpg/FloatMath.h"
#include <stdexcept>

namespace Moho {
namespace {
bool EqualMatrix(const gpg::Matrix4& a,const gpg::Matrix4& b) {              // 0x8735a0
    for (unsigned i=0;i<4;++i)
        for (unsigned j=0;j<4;++j)
            if (a.row[i][j]!=b.row[i][j]) return false;
    return true;
}
bool EqualViews(const std::vector<draw::Camera>& a,const std::vector<draw::Camera>& b) {
    if (a.size()!=b.size()) return false;
    for (std::size_t i=0;i<a.size();++i) {
        if (!draw::Equal(a[i].pose,b[i].pose) ||
            !EqualMatrix(a[i].matrices.view,b[i].matrices.view) ||
            !EqualMatrix(a[i].matrices.projection,b[i].matrices.projection)) return false;
    }
    return true;
}

void CopyCameras(std::vector<draw::Camera>& out,const std::vector<draw::Camera>& in) { // 0x86e2e0
    if (&out==&in) return;
    if (in.size()>0x2f5a44u) throw std::length_error("vector<T> too long");   // 0x873220
    out=in;
    // Both the constructor at 0x870b20 and assignment at 0x8704a0 copy
    // matrix bits intact, but load and store the pose and tail through x87.
    for (auto& camera:out) {
        camera.pose=draw::Pose::Load(camera.pose);
        camera.lod=gpg::LoadX87(camera.lod);
        camera.width=draw::LoadVector(camera.width);
        camera.scaled=draw::LoadVector(camera.scaled);
        camera.pixel=draw::LoadVector(camera.pixel);
        camera.origin={gpg::LoadX87(camera.origin.x),gpg::LoadX87(camera.origin.y)};
        camera.size={gpg::LoadX87(camera.size.x),gpg::LoadX87(camera.size.y)};
    }
}
} // namespace

void CSimDriver::SetCameras(const std::vector<draw::Camera>& cameras) {
    std::lock_guard<gpg::TimedMutex> guard(mCommandLock);
    if (EqualViews(mCameras,cameras)) return;
    CopyCameras(mCameras,cameras);
    WakePending();
}

void CSimDriver::SetInputFlag(bool value) {
    std::lock_guard<gpg::TimedMutex> guard(mCommandLock);
    mInputFlag=value;
}

void InputSnapshot::Capture(const CSimDriver& driver) {
    mFocusArmy=driver.mFocusArmy;
    CopyCameras(mCameras,driver.mCameras);
    mFlag14=driver.mInputFlag;
    mSelection=driver.mSelection;
}

void InputSnapshot::Apply(Sim& sim) const {
    auto& input=SIM_Control(sim);
    sim.mFocusArmy=unsigned(mFocusArmy);
    CopyCameras(input.mCameras,mCameras);
    input.mInputFlag=mFlag14;
    input.mSelection=mSelection;
}
} // namespace Moho
