#include "../src/moho/HoverInfo.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/UnitBlueprint.h"
#include "../src/moho/UserUnit.h"
#include "hoverunit_fixture.h"
#include "UserEntityInsert.h"
extern "C" {
#include <lua.h>
}

namespace hoverunit {
using namespace Moho;
struct Player {
    ScriptState vm;
    struct Spec : ISpec {
        int ordinal=0;
        int NextBlueprintOrdinal() override { return ordinal++; }
        LuaObject GetBlueprint(lua_State*,int) override { return {}; }
    } spec;
    RUnitBlueprint bp{"unit",&spec},carry[4]{{"a",&spec},{"b",&spec},{"c",&spec},{"d",&spec}};
    UserUnit unit,children[4];
    UserEntity other;
    UserEntityMap index;
    STIAttachments slots;
    LuaObject module;
    Player() {
        if (vm.Run(script,"@hover")) std::abort();
        lua_getglobal(vm.Get(),"module");
        module=LuaObject(vm.Get(),-1);
        lua_pop(vm.Get(),1);
        bp.mBlueprintId="unit";
        unit.mBlueprint=&bp;
        for (int i=0;i<4;++i) {
            carry[i].mTransport.mStorageSize=i?i+2:-1;
            children[i].mBlueprint=&carry[i];
            index.emplace(attached[i],&children[i]);
        }
        index.emplace(attached[4],&other);
        index.emplace(attached[5],nullptr);
        slots.resize(7,{});
        for (U i=0;i<slots.size();++i) slots[i].mEntity={attached[i]};
        if (FindUserAttachment(index,slots,4)!=&other || FindUserAttachment(index,slots,5) ||
            FindUserAttachment(index,slots,6) || FindUserAttachment(index,slots,7)) std::abort();
        children[1].mDead=true;
        children[3].mBeingBuilt=true;
    }
    Output Show(const Input& p) {
        auto& data=unit.mUnitVariable;
        unit.mFlags698=p.flags;
        unit.mHealth=p.health;
        unit.mMaxHealth=p.maximum;
        bp.mDisplay.mHideHoverBox=p.hide;
        bp.mDescription=p.desc;
        bp.mDisplay.mDisplayName=p.title;
        bp.mGeneral.mExperienceTable=p.xp;
        bp.mCategories.clear();
        if (p.category) bp.mCategories.push_back(categories[p.category]);
        data.mUnknown78[0]=p.custom;
        data.mUnknown18=p.level;
        data.mUnknown2C[1]=p.shield;
        data.mUnknown2C[2]=p.capacity;
        auto& a=data.mAttributes;
        a.mValues[11]=p.energy;
        a.mValues[12]=p.mass;
        a.mValues[13]=p.research;
        a.mUnknownA4=p.slots;
        std::vector<const UserUnit*> cargo;
        for (U i=0;i<slots.size();++i) {
            auto* child=FindUserAttachment(index,slots,i);
            cargo.push_back(child ? child->ToUserUnit() : nullptr);
        }
        auto info=ui::HoverInfo::Describe(p.point?&unit:nullptr,p.thumbnail,p.owned,module,cargo);
        Output out;
        out.group=info.group;
        out.health=info.health;
        out.hp=info.healthFill;
        out.shield=info.shieldFill;
        out.vet=info.rankFill;
        out.rankMask=(1u<<std::min(5u,info.rank))-1;
        out.title=info.title;
        out.description=info.description;
        out.icon=info.icon;
        out.life=info.healthText;
        out.protection=info.shieldText;
        out.rank=info.rankText;
        out.mass=info.mass;
        out.energy=info.energy;
        out.research=info.research;
        out.count=info.count;
        return out;
    }
};
} // namespace hoverunit

int main(int argc,char** argv) {
    return hoverunit::Run<hoverunit::Player>(argc,argv);
}
