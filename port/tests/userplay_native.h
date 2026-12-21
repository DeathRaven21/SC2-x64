#pragma once
#include "freshplay_native.h"
#include "userproduction_ui.h"
#include "../src/moho/UserOrder.h"
#include "../src/moho/UserOrderLua.h"

namespace freshproduction {
static CUnitCommandQueue* Submit(CMarshaller& send,Sim& s,Unit* builder,RUnitBlueprint* factory,
                   RUnitBlueprint* product,const Plan& d) {
    ScriptState ui;
    CSimDriver driver(send);
    driver.mBeat=1;
    driver.mPendingSince=1;
    UserCommandDB db(0);
    db.mIds.mNextId=d.order;
    UserUnit unit;
    unit.mId=builder->GetId();
    unit.mBlueprint=factory;
    unit.InitializeQueues(db,*s.mRules);
    Verify(unit.mFactoryQueue!=nullptr);
    SimConsoleContext view;
    view.army=0;
    view.lua=ui.Get();
    view.session=&driver;
    Verify(!ui.Run(factoryView,"@ui"));
    lua_getglobal(ui.Get(),"factory");
    Verify(unit.Attach(LuaObject(ui.Get(),-1)));
    lua_settop(ui.Get(),0);
    UserOrderContext orders(driver,db,view);
    orders.rules=s.mRules;
    orders.entities[unit.mId.value]=&unit;
    auto refresh=std::make_shared<bool>();
    orders.refresh=refresh;
    LuaInitGroups groups;
    UserOrderLuaBindings bindings(groups,orders);
    groups.user.Apply(ui.Get());
    lua_pushstring(ui.Get(),product->mBlueprintId.c_str());
    lua_setglobal(ui.Get(),"product");
    Verify(!ui.Run("build()","@ui"));
    Verify(driver.mSelection.Contains(unit.mId.value));
    auto* cmd=db.Find(d.order);
    Verify(*refresh && cmd && cmd->Contains(unit));
    auto* queue=unit.mAlternateQueue?unit.mAlternateQueue.get():unit.mQueue.get();
    Verify(queue->Last()==cmd && cmd->Type()==UNITCOMMAND_BuildFactory);
    return unit.mAlternateQueue?builder->mAlternateQueue:builder->mCommandQueue;
}
} // namespace freshproduction
