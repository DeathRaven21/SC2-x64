#pragma once
#include "MathReflect.h"
#include "gpg/Rect.h"
#include <vector>

namespace Moho {
struct LuaBinding;
namespace draw { struct HeightField; }

enum EResourceType : int { RESTYPE_None, RESTYPE_Mass, RESTYPE_Hydrocarbon, RESTYPE_Max };

struct ResourceDeposit {
    gpg::Rect2i area{};
    EResourceType type=RESTYPE_None;
};
static_assert(sizeof(ResourceDeposit)==20);

class IResources {
public:
    using List=std::vector<ResourceDeposit>;
    IResources()=default;
    IResources(const IResources&)=delete;
    IResources& operator=(const IResources&)=delete;
    virtual ~IResources()=default;
    virtual void Add(EResourceType,const gpg::Rect2i&)=0;
    virtual void Add(EResourceType,const gpg::Vector3&,const Vector2i& size)=0;
    virtual const List& Deposits() const=0;
    virtual List& Deposits()=0;
    virtual bool Overlaps(const gpg::Rect2i&,EResourceType) const=0;
    virtual bool Overlaps(const gpg::Vector3&,const Vector2i& size,EResourceType) const=0;
    virtual void AppendVisible(const draw::Frustum&,const draw::HeightField&,gpg::fastvector<ResourceDeposit>&,
                               EResourceType filter=RESTYPE_None) const=0;
    virtual bool Fits(EResourceType,const gpg::Rect2i&) const=0;
    virtual bool Fits(EResourceType,const gpg::Vector3&,const Vector2i& size) const=0;
    virtual bool Nearest(const Vector2i&,Vector2i&,float radius,EResourceType) const=0;
    virtual bool Overlaps(EResourceType,const gpg::Rect2f&) const=0;
};

class ISimResources : public IResources {
public:
    static const LuaBinding& Binding();                                          // 0x5e9830
};

class CSimResources final : public ISimResources {
public:
    CSimResources()=default;                                                    // 0x5e88c0
    ~CSimResources() override=default;                                          // 0x5e8900, 0x5e9210
    void Add(EResourceType,const gpg::Rect2i&) override;                         // 0x5e89d0
    void Add(EResourceType,const gpg::Vector3&,const Vector2i&) override;        // 0x5e8940
    const List& Deposits() const override { return mDeposits; }                // 0x5e8a20
    List& Deposits() override { return mDeposits; }                            // 0x5e8a10
    bool Overlaps(const gpg::Rect2i&,EResourceType) const override;             // 0x5e8ac0
    bool Overlaps(const gpg::Vector3&,const Vector2i&,EResourceType) const override; // 0x5e8a30
    void AppendVisible(const draw::Frustum&,const draw::HeightField&,gpg::fastvector<ResourceDeposit>&,
                       EResourceType filter=RESTYPE_None) const override;     // 0x5e8e30
    bool Fits(EResourceType,const gpg::Rect2i&) const override;                 // 0x5e8ff0
    bool Fits(EResourceType,const gpg::Vector3&,const Vector2i&) const override; // 0x5e8f60
    bool Nearest(const Vector2i&,Vector2i&,float radius,EResourceType) const override; // 0x5e9080
    bool Overlaps(EResourceType,const gpg::Rect2f&) const override;             // 0x5e9180
private:
    List mDeposits;
};

void SIMRESOURCES_RegisterReflection();
} // namespace Moho
