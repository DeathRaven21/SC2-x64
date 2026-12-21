#pragma once
#include "Entity.h"

namespace Moho {
using Motor=EntityMotion;

class MotorFallDown final : public Motor,public CScriptObject {              // 0x13740b4, 0x13740c4
public:
    MotorFallDown();                                                           // 0x783370
    ~MotorFallDown() override;                                                 // 0x783420
    static int InstanceCount();
    gpg::RType* GetClass() const override { return gpg::RTYPE_Of<MotorFallDown>(); }
    gpg::RRef GetDerivedObjectRef() override { return {this,GetClass()}; }
    void Attach(Entity&) override {}                                           // 0x7831b0
    void Push(gpg::Vector3 direction,float strength,bool uproot);               // 0x7837a0
    void Tick(Entity&) override;                                               // 0x7837e0
    float mHeading=0,mAngle=0,mSpeed=0;
    bool mUprooted=false;
};

class MotorSinkAway final : public Motor,public CScriptObject {              // 0x1374188, 0x1374198
public:
    MotorSinkAway();                                                           // 0x784ba0
    ~MotorSinkAway() override;                                                 // 0x784c40
    static int InstanceCount();
    gpg::RType* GetClass() const override { return gpg::RTYPE_Of<MotorSinkAway>(); }
    gpg::RRef GetDerivedObjectRef() override { return {this,GetClass()}; }
    void Attach(Entity&) override {}
    void Tick(Entity&) override;                                               // 0x784fc0
    float mSpeed=0;
};
} // namespace Moho
