#include "../src/moho/StorageManipulator.h"
#include "../src/moho/SimArmy.h"
#include "../src/moho/SimEconomy.h"
#include "manip_native.h"
#include "storagelua_fixture.h"

namespace maniptest {
using Storage=CStorageManipulator;
struct Native final : NativeRig<Storage,StorageLuaBindings> {
    using NativeRig::NativeRig;
    struct Army : SimArmy {
        CEconomy* economy=nullptr;
        U calls=0;
        Sim* GetSim() const override { return nullptr; }
        CAiBrain* GetBrain() const override { return nullptr; }
        CArmyStats* GetStats() override { return nullptr; }
        CEconomy* GetEconomy() override { ++calls;return economy; }
    } army;
    CEconomy economy;
    ~Native() { unit.mArmy=nullptr; }
    void Save(FILE* f) {
        Storage x;
        x.mUnit=k&8?&unit:nullptr;
        x.mMinimum={Value(k),Value(k+1),Value(k+2)};
        x.mMaximum={Value(k+3),Value(k+4),Value(k+5)};
        x.mCurrent={Value(k+6),Value(k+7),Value(k+8)};
        x.mResource=EEconResource(k%3);
        SaveRig(f,x);
    }
    void Load(FILE* f) {
        Storage x;
        LoadRig(f,x);
        Check(x.mUnit==(k&8?&unit:nullptr) && x.mResource==EEconResource(k%3));
        U i=0;
        for (auto& v:{x.mMinimum,x.mMaximum,x.mCurrent})
            for (float a:{v.x,v.y,v.z}) Check(a==Value(k+i++));
    }
    void Show() {
        Check(m->mUnit==&unit && m->mResource==EEconResource(k%3));
        Emit(m->mSet);Emit(army.calls);
        for (auto& v:{m->mMinimum,m->mMaximum,m->mCurrent})
            for (float a:{v.x,v.y,v.z}) Emit(Bits(a));
        auto& b=*unit.mActor->mPose->Bone(m->mBones[0].index);
        Emit(b.mFlags);
        for (auto& v:{b.mLocal.position,b.mOffset.position})
            for (float a:{v.x,v.y,v.z}) Emit(Bits(a));
    }
    void Create() {
        unit.mArmy=&army;
        CreateRig(setup);
        Show();
    }
    void Tick(U j) {
        auto& first=m->mBones[0];
        if (j==7) first.flags&=0x7fff;
        if (j==9) first.flags|=0x8000;
        Sample s(k,j);
        unit.mVariable.mUnknown114=s.building;
        army.economy=s.missing?nullptr:&economy;
        for (U i=0;i<3;++i) {
            economy.mTotals.mTotals[i]=s.capacity[i];
            economy.mTotals.mValues[0][i]=s.stored[i];
        }
        m->Update();
        Show();
    }
};
} // namespace maniptest
int main(int argc,char** argv) {
    return maniptest::Cases<maniptest::Native>(argc,argv,"storagelua64.tmp");
}
