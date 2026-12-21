#include "ai_brain_lua.h"
#include "aiattack_fixture.h"
#include "../src/moho/AiReconDB.h"
#include "../src/moho/ReconBlip.h"
#include "../src/moho/STIMap.h"

namespace aiattack {
using namespace aibrain64;
struct Data : Catalog {
    mutable std::string queries;
    EntityCategory structure,mobile;
    RUnitBlueprint bp[4]{{"a",this},{"b",this},{"c",this},{"d",this}};
    Data() {
        for (U j=0;j<4;++j) bp[j].mBlueprintOrdinal=int(32+j);
        mobile.mHelper.mRules=structure.mHelper.mRules=this;
        mobile.mSet.Add(35);
        for (U n:{32,33,35}) structure.mSet.Add(n);
    }
    RBlueprint* AtOrdinal(int n) const override {
        return n>=32 && n<36 ? const_cast<RUnitBlueprint*>(bp+(n-32)):nullptr;
    }
    const EntityCategory& LookupCategory(const char* name) const override {
        queries+=name[0];
        if (!std::strcmp(name,"MOBILE")) return mobile;
        Check(!std::strcmp(name,"STRUCTURE"));
        return structure;
    }
};

struct Native : Host {
    Data data;
    Vm game{*this};
    CAiBrain third;
    Army extra{third,&sim};
    SimArmy* army[3]{&game.army,&game.enemy,&extra};
    CAiReconDBImpl recon;
    Unit units[count];
    ReconBlip blips[count];
    std::unique_ptr<STIMap> maps[8];
    static void Containers() {
        std::vector<PointVector> points;
        points.reserve(16);
        for (U j=0;j<5;++j) {
            PointVector value{{float(j),1,2},{3,4,5}};
            U n=j==1?3:2;
            U at=j==0?0:j==1?1:j==2?0:2;
            points.insert(points.begin()+at,n,value);
        }
        Check(points.erase(points.begin()+1,points.begin()+3)==points.begin()+1);
        for (auto& p:points) std::printf("%x,",floats::Bits(p.position.x));
        std::puts("");

        std::vector<std::vector<bool>> grid;
        grid.reserve(12);
        for (U j=0;j<7;++j) {
            std::vector<bool> row(11);
            for (U k=0;k<11;++k) row[k]=((513+j)>>k)&1;
            grid.insert(grid.begin()+(j%2 ? 0:j),row);
        }
        for (auto& row:grid) {
            Check(row.size()==11);
            U bits=0;
            for (U k=0;k<11;++k) bits|=U(row[k])<<k;
            std::printf("%x,",bits);
        }
        std::puts("");
    }
    Native() {
        game.Describe("GetAttackVectors","FindClosestArmyWithBase",true);
        game.Initialize(init);
        Check(third.Attach(Global(game.L,"third")));
        sim.mRules=&data;
        for (U k=0;k<8;++k) maps[k]=std::make_unique<STIMap>(widths[k],heights[k]);
        for (U k=0;k<3;++k) {
            auto* a=army[k];
            a->mConstant.mIndex=indices[k];
            a->mFirstUnitOrdinal=32;
            a->mLastUnitOrdinal=35;
            a->mUnitSets.resize(4);
            a->mRecon=&recon;
        }
        game.army.mVariable.mSets[2].Add(5);
        game.army.mVariable.mSets[2].Add(8);
        for (U j=0;j<count;++j) {
            auto* a=army[ArmyOf(j)];
            auto& u=units[j];
            u.mConstant.mEntity.value=Id(j);
            u.mConstant.mBlueprint=data.bp+j%4;
            u.mArmy=a;
            Check(a->mUnitSets[j%4].Insert(&u).second);
            recon.mOrdered.push_back(blips+(count-j-1));
        }
        game.self.mAttackCategory=data.structure;
        Check(game.self.mAttackCategory.mHelper.mRules==&data);
        PutCategory(game.L,data,"all",{32,33,34,35});
        PutCategory(game.L,data,"even",{32,34});
        PutCategory(game.L,data,"empty",{});
    }
    void Step(U i) {
        sim.mMap=maps[i%8].get();
        game.self.mCurrentEnemy=Enemy(i) ? army[Enemy(i)] : nullptr;
        auto& sets=game.army.mVariable.mSets;
        sets[0].ResetStorage();
        sets[1].ResetStorage();
        if (i%7==3) sets[0].Add(8);
        if (i%7==1) sets[1].Add(5);
        data.queries.clear();
        for (U j=0;j<count;++j) {
            U f=Flags(i,j);
            auto& u=units[j];
            u.mVariable.mUnknown115=f&1;
            u.mUnknown1A1=f&2;
            auto p=Position(i,j);
            u.mVariable.mTransform28.position={p.x,p.y,p.z};
            blips[j].mSource.Set((f&4) ? nullptr:&u);
        }
        floats::Print(game.self.BasePosition());
        aibrain64::Run(game.vm,"sample("+std::to_string(i)+")");
        auto copy=game.self.GetAttackVectors();
        std::printf("%u %u %s %s\n",i,U(copy.size()),data.queries.c_str(),Result(game.vm).c_str());
        if (i&2) copy.clear();
    }
};
} // namespace aiattack

int main(int argc,char** argv) {
    return aiattack::Run<aiattack::Native>(argc,argv);
}
