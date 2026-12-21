#include "blueprint_types.h"
#include "damagetype_fixture.h"
#include "../src/moho/Damage.h"
#include "../src/moho/Entity.h"
#include "../src/moho/ScriptState.h"
#include "gpg/Archive.h"
extern "C" {
#include <lua.h>
}

namespace damage {
using namespace Moho;
struct Native {
    ScriptState vm;
    lua_State* L=vm.Get();
    Sim sim;
    LuaInitGroups groups;
    DamageLuaBindings bindings{groups};
    gpg::RType* type;
    Native() {
        sim.mLua=L;
        CScriptObject::Register(L);
        gpg::SER_RunHelpers();
        type=bptest::Describe<CDamage>();
        auto* method=static_cast<gpg::REnumType*>(bptest::Describe<CDamage::EMethod>());
        std::puts(method->mPrefix);
        for (auto& token:method->mEnums) std::printf("%u %s\n",unsigned(token.mValue),token.mName);
        for (auto* f=groups.sim.First();f;f=f->Next())
            std::printf("%s [%s] [%s]\n",f->Name(),f->Category(),f->Help());
        groups.sim.Apply(L);
        lua_settop(L,0);
    }
    void Step(U i,const Sample& s) {
        {
            auto entity=std::make_unique<Entity>();
            lua_newtable(L);
            Check(entity->CScriptObject::Attach(LuaObject(L,-1)));
            lua_setglobal(L,"entity");
            CDamage d(sim);
            bptest::CheckObject(&d,type);
            Check(CDamage::InstanceCount()==1 && !d.mInstigator.Get() && !d.mTarget.Get());
            Check(!d.mMinMaxRadius.mMin && !d.mMinMaxRadius.mMax && floats::Bits(d.mAmount)==0x7fc00000);
            Check(!d.mDamageFriendly && d.mDamageNeutral && !d.mDamageSelf && d.mType.empty());
            Check(!d.mVector.x && !d.mVector.y && !d.mVector.z && d.Table().Push());
            lua_setglobal(L,"hit");
            Check(!vm.Run(assign,"@assign"));
            if (i<2) Check(!vm.Run("assert(not pcall(hit.SetTarget,hit,{}));"
                                   "assert(not pcall(hit.GetTarget,entity))","@invalid"));
            Check(entity->mWeakHead==&d.mInstigator && d.mInstigator.mNext==&d.mTarget);
            d.mMethod=CDamage::EMethod(i%3);
            d.mDamageFriendly=i&1;d.mDamageNeutral=i&2;d.mDamageSelf=i&4;
            std::memcpy(&d.mMinMaxRadius,s.range,8);std::memcpy(&d.mOrigin,s.origin,12);
            d.mAmount=floats::FromBits(s.amount);d.mType=s.type;std::memcpy(&d.mVector,s.vector,12);
            CDamage copy(d);
            Check(CDamage::InstanceCount()==2 && !copy.Table().State());
            Check(entity->mWeakHead==&copy.mTarget && copy.mTarget.mNext==&copy.mInstigator &&
                  copy.mInstigator.mNext==&d.mInstigator);
            std::printf("%u %s %x ",unsigned(copy.mMethod),copy.mType.c_str(),
                U(copy.mDamageFriendly)|(U(copy.mDamageNeutral)<<8)|(U(copy.mDamageSelf)<<16));
            for (float v:{copy.mMinMaxRadius.mMin,copy.mMinMaxRadius.mMax,copy.mOrigin.x,copy.mOrigin.y,
                         copy.mOrigin.z,copy.mAmount,copy.mVector.x,copy.mVector.y,copy.mVector.z})
                floats::Print(v);
            std::puts("");
            if (i&1) {
                entity.reset();
                Check(!copy.mInstigator.Get() && !d.mTarget.Get());
            } else entity->mVariable.mUnknown115=true;
            Check(!vm.Run(empty,"@empty"));
        }
        if (i<2) Check(!vm.Run(expired,"@expired"));
        Check(!CDamage::InstanceCount());
    }
};
} // namespace damage
int main(int argc,char** argv) { return damage::Run<damage::Native>(argc,argv); }
