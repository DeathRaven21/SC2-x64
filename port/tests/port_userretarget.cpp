#include "rule_entities.h"
#include "../src/moho/ClientManager.h"
#include "../src/moho/ArmyVariableData.h"
#include "../src/moho/CommandPath.h"
#include "../src/moho/UserOrder.h"
#include "userretarget_fixture.h"

namespace userretarget {
using namespace Moho;
struct Native {
    struct Manager : CClientManagerImpl {
        Manager() : CClientManagerImpl(0,0,false) {}
        void Broadcast(const CMessage& m) override { Wire(m.Data(),m.Size()); }
    } manager;
    CMarshaller send{manager};
    CSimDriver driver{send};
    UserCommandDB db{0};
    SimConsoleContext view;
    UserOrderContext orders{driver,db,view};
    UserUnit units[3];
    SSTIArmyVariableData army;
    gpg::Rect2i area{0,0,side,side};
    PathGrids paths;
    PathGrid region,cost;
    Native(Data& data,RRuleGameRules* rules) {
        region={side,side,{},data.regions.data()};
        cost={side,side,{},data.costs.data()};
        paths.regions.resize(2,&region);
        paths.costs.resize(2,&cost);
        orders.paths=&paths;
        orders.playable=&area;
        orders.rules=rules;
        orders.armies.push_back(&army);
        for (U i=0;i<3;++i) {
            units[i].mId={12+i};
            orders.entities[12+i]=units+i;
        }
        driver.mBeat=42;
        driver.mPendingSince=1;
    }
    void Query(const Plan& p) {
        view.army=p.observer?~0u:0;
        army.mUnknown10C=p.ignore;
        army.mUnknown16C=p.limits;
        army.mUnknown170=16;
        auto* bp=static_cast<RUnitBlueprint*>(orders.rules->AtOrdinal(p.category));
        auto& dest=units[2];
        dest.mBlueprint=bp;
        dest.mPosition={p.position[0],p.position[1],p.position[2]};
        SSTICommandConstantData c;
        c.mBlueprint=bp;c.mId=42;
        auto& cmd=db.Create(c,true,1);
        cmd.SetType(2,EUnitCommandType(p.type));
        for (U j=0;j<p.members;++j) {
            auto& u=units[j];
            u.mPosition={12,0,14};
            u.mUnitVariable.mMovement=ERuleBPUnitMovementType(p.move);
            u.mUnitVariable.mPathMove=j?PMT_Air:EPathMoveType(p.path);
            cmd.AddUnit(2,u);
        }
        SSTITarget wire{ESTITargetType(p.kind),{p.known?14u:76u},dest.mPosition};
        UserCommandTarget target(wire,orders.entities);
        auto pos=target.Position();
        U bits[3]{};
        std::memcpy(bits,&pos,sizeof(bits));
        for (auto v:bits) Show(v);
        auto* entity=target.Entity();
        Show(entity?entity->mId.value:~0u);
        orders.SetTarget(cmd,target);
        auto result=cmd.Target(orders.entities);
        auto out=result.ToSimulation();
        Show(out.mType);Show(out.mEntity.value);
        if (out.mType==STITARGET_Position) Show(unsigned(out.mPosition.x));
    }
};
} // namespace userretarget
int main(int argc,char** argv) {
    bindtest::Entities host;
    bindtest::EntitiesSession catalog(userretarget::records);
    catalog.Publish();
    userretarget::Run<userretarget::Native>(catalog.rules.get(),argc>1?std::atoi(argv[1]):512);
}
