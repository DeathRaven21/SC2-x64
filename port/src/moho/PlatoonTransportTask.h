#pragma once
#include "EntitySet.h"
#include "PlatoonTask.h"
#include "gpg/Geometry.h"

namespace Moho {
class STIMap;

float TransportSurface(const STIMap&,int x,int z);                           // 0x83aa10
UnitSet PlatoonScoutUnits(const CPlatoon&);                                   // 0x8427e0

class PlatoonTransportTask final : public PlatoonTask {
public:
    PlatoonTransportTask()=default;                                           // 0x902f20
    PlatoonTransportTask(PlatoonTask&,gpg::Vector3 goal,gpg::Vector3 base);   // 0x902f70
    ~PlatoonTransportTask() override;                                         // 0x903040
    int Execute() override;                                                   // 0x9036f0

    gpg::Vector3 mGoal{},mPickup{},mBase{};                                   // +0x40,4c,58
    bool mApproaching=false,mFlag65=false,mLoading=false,mFlying=false;        // +0x64..67
    bool mSaved12F=false;                                                     // +0x68
    float mTimeout=-1.f,mElapsed=0;                                           // +0x6c,70
    UnitSet mPassengers;                                                      // +0x78
private:
    void Append(const CUnitCommandList&);
    int Acquire();
    int Rendezvous();
    int Load();
    bool SendBackUnloadedUnits();
    int Depart();
    int Arrive();
};
} // namespace Moho
