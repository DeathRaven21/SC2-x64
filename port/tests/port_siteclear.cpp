#include "creation_world.h"
#include "siteclear_fixture.h"
#include "../src/moho/AiNavigator.h"
#include "../src/moho/NavigationGoal.h"
#include "../src/moho/SimArmy.h"

namespace sitetest {
struct Army : SimArmy {
    Sim* GetSim() const override { return nullptr; }
    CAiBrain* GetBrain() const override { return nullptr; }
    CArmyStats* GetStats() override { return nullptr; }
    CEconomy* GetEconomy() override { return nullptr; }
};
struct Nav : IAiNavigator {
    Unit* unit;
    U index;
    void SetSpeedThroughGoal(bool) override { std::abort(); }
    EAiNavigatorStatus GetStatus() const override { std::abort(); }
    void AbortMove(bool) override { std::abort(); }
    bool GetSpeedThroughGoal() const override { std::abort(); }
    bool SetGoal(const NavigationGoal& goal,bool flag) override {
        Rect2i zero{};
        Check(!flag && goal.layer==LAYER_None && !std::memcmp(&goal.excluded,&zero,sizeof zero));
        return Destination(index,goal.area,unit->mReservedArea);
    }
};
struct Evac : Native {
    Army army;
    Nav nav[nUnits];
    gpg::BitArray2D reservations{dim,dim};
    Evac() { world.view.reserved=&reservations; }
    void Size(std::uint8_t x,std::uint8_t z) {
        for (auto& item:bp) item.mFootprint={x,z,15,0,0,-50,50};
    }
    void Configure(U j,const Mover& attributes) {
        auto& u=units[j];
        u.mVariable.mUnknown115=!attributes.live;
        u.mArmy=attributes.ally ? &army:nullptr;
        u.mUnitMotion=attributes.hasMotion ? &motion:nullptr;
        u.mVariable.mLayer=ELayer(attributes.layer);
        u.mVariable.mTransform44.position=u.GetPosition();
        if (attributes.different) u.mVariable.mTransform44.position.z+=1.f;
        u.mUnknown9AF=attributes.force;
        u.mUnknown9B3=true;
        u.mReservedArea=attributes.prior;
        nav[j].unit=&u;
        nav[j].index=j;
        u.mNavigator=attributes.hasNavigator ? nav+j:nullptr;
    }
    void List(U i) {
        gpg::fastvector_n<Unit*,2> v;
        for (U k=0;k<5;++k) {
            Unit* ids[8];
            for (U j=0;j<8;++j) ids[j]=units+(k+j)%nUnits;
            U count=((i+k*3)>>k)%9,at=(i+k*67)%(v.size()+1);
            v.InsertRange(v.begin()+at,ids,ids+count);
        }
        std::printf("[%u]",unsigned(v.capacity()));
        for (auto* u:v) std::printf("%c",char('a'+(u-units)));
    }
    void Fill(Rect2i r,bool occupied) { BuildOccupancy::Fill(reservations,r,occupied); }
    bool Occupied(int x,int z) {
        return BuildOccupancy::Occupied(reservations,{std::int16_t(x),std::int16_t(z)});
    }
    void Evacuate(Rect2i area) {
        EvacuateCreationSite(sim,&army,area);
        for (auto& u:units) Record(u.mReservedArea,u.mUnknown9B3);
    }
};
} // namespace sitetest
int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    return sitetest::Evacuations<sitetest::Evac>(argc>1 ? std::atoi(argv[1]):512);
}
