#pragma once
#include "AniLua.h"
#include "BuilderArm.h"

namespace Moho {
class STIMap;
gpg::Vector3 TerrainNormal(const STIMap&,float x,float z);                    // 0x710330, 0x710400

class CFootPlantManipulator final : public IAniManipulator {                  // 0x136b31c
public:
    CFootPlantManipulator()=default;                                         // 0x7106b0
    CFootPlantManipulator(Unit&,int foot,int knee,int hip,int alternate=-1,
                          bool straight=true,float maxFall=0,bool orient=false,
                          float maxAngle=20,float blendHeight=0);            // 0x710770
    gpg::RType* GetClass() const override;                                    // 0x710450
    gpg::RRef GetDerivedObjectRef() override;                                 // 0x710470
    static void RegisterReflection();
    void Update() override;                                                   // 0x710a10

    ScopedWeakPtr<Unit> mUnit;                                                // +0x80
    int mFoot=0,mKnee=0,mHip=0,mAlternate=-1;                                 // +0x88..+0x94
    bool mStraightLegs=false;                                                 // +0x98
    float mMaxFootFall=0,mHalfHeight=0;                                       // +0x9c,+0xa0
    bool mOrientFoot=false;                                                   // +0xa4
    float mOrientFootAngleMax=0,mOrientFootBlendHeight=0;                    // +0xa8,+0xac
};

class FootPlantLuaBindings {
public:
    explicit FootPlantLuaBindings(LuaInitGroups&);
    static const LuaBinding create;
private:
    CScrLuaClassBinder mClass;
    CScrLuaBaseClassSpec mBase;
    CScrLuaBinder mCreate;
};
} // namespace Moho
