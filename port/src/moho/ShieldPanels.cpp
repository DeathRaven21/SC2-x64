#include "Shield.h"
#include "EntityOrnament.h"
#include "GameRules.h"
#include "RandomStream.h"
#include "SimulationTime.h"
#include <limits>
#include <stdexcept>

namespace Moho {
namespace {
// 0x133e380..0x133e600. The original table is x,y,z,w. Reorder it to
// w,x,y,z here and retain the binary32 constants, including signed zeros.
constexpr Quaternionf rotations[]={
    {0x1.e4f096p-1f, -0x1.60cdp-4f, 0x1.3b2208p-2f, 0x1.ca85cap-6f},
    {0x1.2bb59ep-1f, -0x1.b415b2p-5f, 0x1.9c83aap-1f, 0x1.2c1c1ep-4f},
    {-0x0p+0f, 0x0p+0f, 0x1.fde54cp-1f, 0x1.72f556p-4f},
    {-0x1.2bb59ep-1f, 0x1.b415b2p-5f, 0x1.9c83aap-1f, 0x1.2c1c1ep-4f},
    {-0x1.e4f096p-1f, 0x1.60cdp-4f, 0x1.3b2208p-2f, 0x1.ca85cap-6f},
    {0x1.1a6266p-3f, -0x1.1b2fecp-2f, -0x1.b28b2ap-2f, -0x1.b3c7b4p-1f},
    {0x1.71a5p-2f, -0x1.72b25cp-1f, -0x1.0c903ep-2f, -0x1.0d53cep-1f},
    {0x1.c8e82p-2f, -0x1.ca34cap-1f, -0x0p+0f, -0x0p+0f},
    {0x1.71a544p-2f, -0x1.72b25cp-1f, 0x1.0c903ep-2f, 0x1.0d53acp-1f},
    {0x1.1a6266p-3f, -0x1.1b2fecp-2f, 0x1.b28b2ap-2f, 0x1.b3c7b4p-1f},
    {0x1.fdd5f6p-1f, -0x1.7836a8p-4f, 0x0p+0f, 0x0p+0f},
    {0x1.9c7736p-1f, -0x1.305d96p-4f, 0x1.2bac92p-1f, 0x1.ba450ap-5f},
    {0x1.3b1898p-2f, -0x1.d106eep-6f, 0x1.e4e1e8p-1f, 0x1.65cd4ep-4f},
    {-0x1.3b1898p-2f, 0x1.d106eep-6f, 0x1.e4e1e8p-1f, 0x1.65cd4ep-4f},
    {-0x1.9c7736p-1f, 0x1.305d96p-4f, 0x1.2bac92p-1f, 0x1.ba450ap-5f},
    {0x1.9c8366p-1f, -0x1.2fd32cp-4f, 0x1.b53bd2p-3f, 0x1.1854fp-1f},
    {0x1.0d7afep-1f, 0x1.0c197ep-2f, 0x1.4ae6eap-1f, 0x1.f23b7ap-2f},
    {0x1.783ep-5f, 0x1.fdc012p-2f, 0x1.aa1a0cp-1f, 0x1.eafccep-3f},
    {-0x1.cedd48p-2f, 0x1.1658e6p-1f, 0x1.668bap-1f, -0x1.940fecp-4f},
    {-0x1.8dfb0ep-1f, 0x1.870004p-2f, 0x1.3412dp-2f, -0x1.98f0c8p-2f},
    {0x1.9c8366p-1f, -0x1.2fd32cp-4f, -0x1.b53bd2p-3f, -0x1.1854fp-1f},
    {0x1.8dfb0ep-1f, -0x1.870004p-2f, 0x1.3412dp-2f, -0x1.98f0c8p-2f},
    {0x1.cedd48p-2f, -0x1.1658e6p-1f, 0x1.668bap-1f, -0x1.940fecp-4f},
    {-0x1.783ep-5f, -0x1.fdc012p-2f, 0x1.aa1a0cp-1f, 0x1.eafccep-3f},
    {-0x1.0d7afep-1f, -0x1.0c197ep-2f, 0x1.4ae6eap-1f, 0x1.f23b7ap-2f},
    {0x1.3b63d4p-2f, -0x1.cf6be4p-6f, 0x1.61937p-2f, 0x1.c5aa72p-1f},
    {0x1.7aa25ep-5f, 0x1.fde26ap-2f, 0x1.d76e1ep-2f, 0x1.77891ep-1f},
    {-0x1.dd9e4p-3f, 0x1.aafc8cp-1f, 0x1.993708p-2f, 0x1.33ed52p-2f},
    {-0x1.b1bb4ap-2f, 0x1.b3efdp-1f, 0x1.7d6302p-3f, -0x1.f9ab6ep-3f},
    {-0x1.cefbbp-2f, 0x1.165fb8p-1f, -0x1.92ab68p-4f, -0x1.6682d8p-1f},
    {0x1.3b63d4p-2f, -0x1.cf6be4p-6f, -0x1.61937p-2f, -0x1.c5aa72p-1f},
    {0x1.cefbbp-2f, -0x1.165fb8p-1f, -0x1.92ab68p-4f, -0x1.6682d8p-1f},
    {0x1.b1bb4ap-2f, -0x1.b3efdp-1f, 0x1.7d6302p-3f, -0x1.f9ab6ep-3f},
    {0x1.dd9e4p-3f, -0x1.aafc8cp-1f, 0x1.993708p-2f, 0x1.33ed52p-2f},
    {-0x1.7aa25ep-5f, -0x1.fde26ap-2f, 0x1.d76e1ep-2f, 0x1.77891ep-1f},
    {0x1.84f3bap-1f, -0x1.24f69cp-1f, 0x1.f98394p-3f, 0x1.7cc20ep-3f},
    {0x1.e0c564p-2f, -0x1.6a1f8ep-2f, 0x1.4adcd2p-1f, 0x1.f26b72p-2f},
    {-0x0p+0f, 0x0p+0f, 0x1.98f7fcp-1f, 0x1.340a4ap-1f},
    {-0x1.e0c564p-2f, 0x1.6a1f8ep-2f, 0x1.4adcd2p-1f, 0x1.f26b72p-2f},
    {-0x1.84f3bap-1f, 0x1.24f69cp-1f, 0x1.f98394p-3f, 0x1.7cc20ep-3f},
};
static_assert(sizeof rotations/sizeof *rotations==40);

float OrnamentScale(float scale) {
    // CVTTSS2SI followed by CVTSI2SS.
    int n=scale>=-0x1p31f && scale<0x1p31f ? int(scale) : std::numeric_limits<int>::min();
    return float(n);
}

float Seconds(unsigned tick) {
    return float(static_cast<long double>(tick)*SecondsPerTick);
}

// 0x8a8ea0 compares the extended square root with the previous winner
// rounded to float. The farthest projected direction wins.
double Separation(const Quaternionf& q,gpg::Vector3 point) {
    float dz=1.f-(q.y*q.y+q.x*q.x)*2.f-point.z;
    float dy=(q.z*q.y-q.w*q.x)*2.f-point.y;
    float dx=(q.w*q.y+q.z*q.x)*2.f-point.x;
    return draw::Sqrt((dz*dz+dy*dy)+dx*dx);
}
} // namespace

void Shield::CreatePanels(const RResId& first,const RResId& second) {
    auto* rules=mSim->mRules;
    auto* random=mSim->mRandom;
    if (!rules || !random) throw std::logic_error("shield panels require rules and simulation random stream");
    auto* a=rules->FindMesh(first);
    auto* b=rules->FindMesh(second);
    // The two ten- and thirty-entry runs use the second and first mesh
    // respectively. Repeated calls append, then refresh every record.
    for (unsigned i=0;i<40;++i) {
        PanelDef panel{rotations[i],i<10?b:a};
        mPanels.InsertRange(mPanels.end(),&panel,&panel+1);
    }
    float scale=OrnamentScale(mVariable.mUnknown0C.z);
    for (auto& panel:mPanels) {
        panel.mOrnament=AddOrnament(*this,panel.mMesh,-2,scale,Seconds(unsigned(mSim->mTick)),true);
        panel.mActive=true;
        panel.mTick=unsigned(mSim->mTick)+random->mTwister.Integer(0,40);
        RotateOrnament(*this,panel.mOrnament,panel.mRotation);
    }
    mHasPanels=true;
}

void Shield::OnPanelImpact(gpg::Vector3 point) {
    if (mPanels.empty()) return;
    float best=0;
    unsigned index=0;
    for (unsigned i=0;i<mPanels.size();++i) {
        double d=Separation(mPanels[i].mRotation,point);
        if (d>best) {
            best=float(d);
            index=i;
        }
    }
    auto& panel=mPanels[index];
    const unsigned now=unsigned(mSim->mTick);
    if (!panel.mActive) {
        float scale=OrnamentScale(mVariable.mUnknown0C.z);
        panel.mOrnament=AddOrnament(*this,panel.mMesh,-2,scale,Seconds(now),true);
        panel.mActive=true;
        RotateOrnament(*this,panel.mOrnament,panel.mRotation);
    } else SetOrnamentValue(*this,panel.mOrnament,Seconds(now));
    panel.mTick=now;
}
} // namespace Moho
