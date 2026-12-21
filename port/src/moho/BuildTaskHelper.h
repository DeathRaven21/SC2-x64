#pragma once
#include "ScopedWeakPtr.h"
#include "gpg/Rect.h"
#include <string>

namespace Moho {
class Unit;
class Sim;
class RUnitBlueprint;

float BuildAssistPower(float,int);                                            // 0x66dc30

class CBuildTaskHelper {
public:
    CBuildTaskHelper()=default;                                               // 0x6bef70
    CBuildTaskHelper(Unit&,const char* mode);                                 // 0x6befb0
    ~CBuildTaskHelper();                                                      // 0x6bf050
    bool HasLiveTarget() const;                                               // 0x6beef0
    bool Fits(const RUnitBlueprint&,const gpg::Rect2i&) const;                // 0x6bef20
    void Stop(bool success);                                                  // 0x6bf2c0
    void Start(Unit* target);                                                 // 0x6bf560
    bool Step();                                                              // 0x6bfa30

    Unit* mUnit=nullptr;
    Sim* mSim=nullptr;
    ScopedWeakPtr<Unit> mTarget;
    float mBonus=0,mIncrement=0,mPrevious=0,mRelease=1;
    std::string mMode;
    bool mActive=false;
};

class CRepairTaskHelper {
public:
    CRepairTaskHelper()=default;                                              // 0x6bfbd0
    explicit CRepairTaskHelper(Unit&);                                        // 0x6bfbf0
    ~CRepairTaskHelper();                                                     // 0x6bfc20
    void Stop(bool success);                                                  // 0x6bfe70
    void Start(Unit* target,Unit* scriptTarget);                              // 0x6c0100
    bool Step();                                                              // 0x6c0800

    Unit* mUnit=nullptr;
    Sim* mSim=nullptr;
    ScopedWeakPtr<Unit> mTarget;
    float mIncrement=1;
    bool mActive=false;
};
} // namespace Moho
