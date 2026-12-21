#pragma once
#include "CommandTask.h"
#include "EntitySet.h"
#include "gpg/Geometry.h"

namespace Moho {
class CUnitLoadUnits final : public CCommandTask {
public:
    CUnitLoadUnits()=default;                                                  // 0x6fb070
    CUnitLoadUnits(CCommandTask&,const UnitSet&);                              // 0x6fb110
    ~CUnitLoadUnits() override;                                                // 0x6fb250
    void Plan();                                                              // 0x6fb6d0
    int Execute() override;                                                    // 0x6fc010

    struct Candidate {
        ScopedWeakPtr<Unit> unit;
        float distanceSquared=0;

        Candidate()=default;
        Candidate(Unit&,float);                                               // 0x6fac60
        bool operator<(const Candidate&) const;                                // 0x6fae80
    };
    std::vector<Candidate> mSelected;                                          // +0x30
    UnitSet mRemaining;                                                       // +0x40
    gpg::Vector3 mCenter{};                                                   // +0x68
    int mLoading=0,mInitialCargo=0,mTicks=0;                                  // +0x74
    bool mTeleporter=false,mComplete=false;                                   // +0x80
};
} // namespace Moho
