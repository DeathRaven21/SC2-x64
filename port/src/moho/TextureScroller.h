#pragma once
#include "Entity.h"

namespace Moho {
enum EScrollType : int {
    SCROLLTYPE_None,SCROLLTYPE_PingPong,SCROLLTYPE_Manual,SCROLLTYPE_MotionDerived
};
enum EUVRType : int { UVR_None,UVR_U,UVR_V,UVR_R };

struct SScroller {                                                            // 0x8ae640
    unsigned mIndex=~0u;
    EUVRType mAxis=UVR_None;
    EScrollType mType=SCROLLTYPE_None;
    float mValue=0,mInterval=0,mOtherValue=0,mOtherInterval=0;
    float mOffset=1,mScale=1;
    int mTicks=0;
    bool mActive=false;
};

class CTextureScroller final : public EntityPreTick {
public:
    explicit CTextureScroller(Entity* entity=nullptr) : mEntity(entity) {}
    void Reserve(std::size_t);                                                // 0x763c00, 0x8aeb50
    void Add(SScroller);                                                       // 0x8adbb0
    void Remove(unsigned index);                                               // 0x8adbf0
    void Tick() override;                                                      // 0x8adc20

    Entity* mEntity;
    std::vector<SScroller> mScrollers;
};

void SetUV(Entity&,unsigned index,EUVRType,float);                             // 0x761000
void AddUV(Entity&,unsigned index,EUVRType,float);                             // 0x7610e0
void SetPreviousUV(Entity&,unsigned index,EUVRType,float);                     // 0x7611d0
void RestoreUV(Entity&,unsigned index,EUVRType);                               // 0x7612a0
void SetTextureScroller(Entity&,const SScroller&);                            // 0x760f50
void RemoveTextureScroller(Entity&,unsigned index);                            // 0x761360
void TEXTURE_RegisterScroller();
} // namespace Moho
