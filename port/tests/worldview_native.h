#pragma once
#include "rule_entities.h"
#include "../src/moho/ClientManager.h"
#include "../src/moho/ArmyVariableData.h"
#include "../src/moho/CommandPath.h"
#include "../src/moho/UserWorldView.h"
#include "worldselect_fixture.h"

namespace worldselect {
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
    UserWorldView world{orders};
    UserCommand* commands[4]{};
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
    void Apply(const Plan& p) {
        view.cursor={p.cursor[0],p.cursor[1],p.cursor[2]};
        for (U i=0;i<4;++i) {
            SSTICommandConstantData c;
            c.mId=i+42;
            c.mBlueprint=static_cast<REntityBlueprint*>(orders.rules->AtOrdinal(i));
            commands[i]=&db.Create(c,true,1);
            UserCommandTarget t;
            t.type=STITARGET_Position;
            t.position={p.target[i][0],p.target[i][1],p.target[i][2]};
            commands[i]->SetType(2,EUnitCommandType(p.types[i]));
            commands[i]->SetTarget(2,t);
        }
        for (U i=0;i<3;++i) {
            auto& src=p.units[i];
            auto& unit=units[i];
            unit.mBlueprint=static_cast<RUnitBlueprint*>(orders.rules->AtOrdinal(src.category));
            auto& v=unit.mUnitVariable;
            v.mMovement=ERuleBPUnitMovementType(src.move);
            v.mPathMove=EPathMoveType(src.path);
            v.mAttributes.mFireState=decltype(v.mAttributes.mFireState)(src.fire);
            unit.mPosition={src.position[0],src.position[1],src.position[2]};
            unit.mDead=src.dead;
            if (src.queued) {
                unit.mQueue=std::make_unique<UserCommandQueue>(unit,db);
                for (U j=0;j<src.count;++j) unit.mQueue->Add(*commands[src.orders[j]],3);
            }
            if (src.factory) {
                unit.mFactoryQueue=std::make_unique<UserCommandQueue>(unit,db);
                unit.mFactoryQueue->Add(*commands[3],3);
            }
            if (src.selected) view.selected.try_emplace(i,&unit);
        }
    }
    U Mask(const UserSelection& selection) {
        U mask=0;
        for (auto& e:selection) mask|=1u<<(e.second.Get()->mId.value-12);
        return mask;
    }
};
} // namespace worldselect
