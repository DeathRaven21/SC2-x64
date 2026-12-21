#pragma once
#include "fresh_play.h"
#include "../userproduction_ui.h"
#include "user_selection.h"

namespace freshproduction {
static U Submit(U send,U sim,U builder,U factory,U product,const Plan& d) {
    script32::State ui;
    local32::Driver driver(send,1);
    driver.Set(1,0,1);
    usercmd32::Database db(0);
    db.data[0]=d.order;
    orders32::Unit unit;
    unit.Init(Word(builder+0x198));
    orders32::SelectionView view(db,driver);
    usercmd32::Queue q(unit.Address()),factoryQueue(unit.Address()),alt(unit.Address());
    unit.data[0xc/4]=view.Address();
    unit.data[0x1ac/4]=factory;
    unit.data[0x680/4]=q.Address();
    unit.data[0x688/4]=factoryQueue.Address();
    view.data[0x30/4]=Word(sim+0x8cc);
    U category[7]{};
    Call(0x4058a0,{0,P(category)},{P("PARALLELBUILDER")});
    bool parallel=(Call(0xaacdb0,{P(category),unit.Address()})&255)!=0;
    Call(0x4034a0,{0,P(category)});
    if (parallel) unit.data[0x684/4]=alt.Address();
    U controller[16]{};
    controller[0x30/4]=P(ui.wrapper);
    Word(0x18ca5d0)=P(controller);
    Verify(!ui.Run(factoryView));
    orders32::Attach(ui,unit,"factory");
    Call(0x500e80,{0x1528294,0,0,0,0,P(ui.wrapper)});
    Call(0xecf870,{},{ui.Get(),P("product")});
    U name=product+8;
    Call(0xecf870,{},{ui.Get(),Word(name+24)>=16?Word(name+4):name+4});
    Call(0x4709a0,{},{ui.Get(),U(-10002)});
    Verify(!ui.Run("build()"));
    Verify(view.Selected(Word(builder+0x198)));
    orders32::Detach(unit);
    Word(0x18ca5d0)=0;
    U cmd=db.Find(d.order);
    Verify(view.flag && cmd && (Call(0xaa6b70,{},{cmd,unit.Address()})&255));
    Verify((parallel?alt:q).Last()==cmd && Call(0xaa6880,{0,0,0,0,0,cmd})==9);
    return Word(builder+(parallel?0x760:0x75c));
}
} // namespace freshproduction
