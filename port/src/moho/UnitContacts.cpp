#include "UnitContacts.h"
#include "BuildOccupancy.h"
#include "EntitySpatial.h"
#include "Prop.h"
#include "Sim.h"
#include "Unit.h"
#include "../gpg/FloatMath.h"
#include <stdexcept>
extern "C" {
#include <lua.h>
}

namespace Moho {
namespace {
// 0x807650. The original 32-byte entry holds an owner, mask and links.
// Use the same bucket implementation as moving agents, in a separate index.
struct PropContact final : NavigationAgent {
    explicit PropContact(Prop& p) : prop(p) {
        mRadius=1.f;
        mPosition=p.mVariable.mTransform28.position;
    }
    void JoinGroup(const std::weak_ptr<NavigationGroup>&) override {
        throw std::logic_error("stationary prop cannot join a navigation group");
    }
    Prop& prop;
};

bool Overlaps(const NavigationAgent& a,const gpg::AxisAlignedBox& b) {
    const auto p=a.mPosition;
    const float r=a.mRadius;
    return p.x+r>=b.low.x && b.high.x>=p.x-r &&
           p.z+r>=b.low.z && b.high.z>=p.z-r;
}
} // namespace

void Prop::HandleDestructiveCollision(Unit* unit) {
    // 0x6ac1a0, 0x6adce0. The second argument uses the Unit's Entity
    // script table, distinct from the leading IUnit weak reference chain.
    ScopedWeakPtr<Entity> alive(this);
    auto callback=Get("HandleDestructiveCollision");
    auto* L=callback.State();
    if (!L || !alive.Get()) return;
    int top=lua_gettop(L);
    if (callback.Push() && lua_toboolean(L,-1) && Table().Push()) {
        if (!unit || !unit->Table().PushArgument(L).State()) lua_pushnil(L);
        lua_pcall(L,2,0,0);
    }
    lua_settop(L,top);
}

bool UnitContactIndex::Attach(Prop& prop) {
    auto entry=std::make_unique<PropContact>(prop);
    mIndex.Attach(*entry);
    prop.mContact=std::move(entry);
    return true;
}

bool UnitContactIndex::Detach(Prop& prop) {
    if (!prop.mContact || prop.mContact->mIndex!=&mIndex) return false;
    prop.ClearContact();
    return true;
}

void UnitContactIndex::Notify(Unit& unit) {
    const auto* a=unit.mNavigationAgent;
    if (!a) return;
    // Script calls can unlink the current prop or any later member of its
    // bucket. Keep only weak owners in query order while invoking the VM.
    using Hits=std::vector<ScopedWeakPtr<Entity>>;
    Hits hits;
    mIndex.Query(nullptr,{gpg::LoadX87(a->mPosition.x),gpg::LoadX87(a->mPosition.z)},
        gpg::LoadX87(a->mRadius),a->mIndexMask,
        [](void* ctx,NavigationAgent& entry) {
            static_cast<Hits*>(ctx)->emplace_back(&static_cast<PropContact&>(entry).prop);
        },&hits);
    ScopedWeakPtr<Unit> source(&unit);
    for (auto& hit:hits) {
        if (!source.Get() || !unit.mNavigationAgent) break;
        auto* prop=static_cast<Prop*>(hit.Get());
        if (prop && prop->mContact && prop->mContact->mIndex==&mIndex &&
            prop->mSpatial && Overlaps(*unit.mNavigationAgent,prop->mSpatial->bounds))
            prop->HandleDestructiveCollision(&unit);                           // 0x83c4d0
    }
}

void NotifyUnitContacts(Unit& unit) {
    const auto* space=unit.mSim ? unit.mSim->mOccupancy : nullptr;
    if (space && space->contacts) space->contacts->Notify(unit);
}
} // namespace Moho
