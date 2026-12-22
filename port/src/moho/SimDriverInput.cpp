#include "SimDriverInput.h"
#include "SimDriver.h"
#include "MatrixOps.h"
#include "Sim.h"
#include "SimulationControl.h"
#include "CameraVector.h"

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

} // namespace

void CSimDriver::SetCameras(const std::vector<draw::Camera>& cameras) {
    std::lock_guard<gpg::TimedMutex> guard(mCommandLock);
    if (EqualViews(mCameras,cameras)) return;
    CopyCameraViews(mCameras,cameras);
    WakePending();
}

void CSimDriver::SetInputFlag(bool value) {
    std::lock_guard<gpg::TimedMutex> guard(mCommandLock);
    mInputFlag=value;
}

void InputSnapshot::Capture(const CSimDriver& driver) {
    mFocusArmy=driver.mFocusArmy;
    CopyCameraViews(mCameras,driver.mCameras);
    mFlag14=driver.mInputFlag;
    mSelection=driver.mSelection;
}

void InputSnapshot::Apply(Sim& sim) const {
    auto& input=SIM_Control(sim);
    sim.mFocusArmy=unsigned(mFocusArmy);
    CopyCameraViews(input.mCameras,mCameras);
    input.mInputFlag=mFlag14;
    input.mSelection=mSelection;
}
} // namespace Moho
