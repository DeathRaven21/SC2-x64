#include "userplay_native.h"
#include "worldplay_fixture.h"
#include "../src/moho/Camera.h"
#include "../src/moho/DrawBounds.h"
#include "../src/moho/SpatialTree.h"
#include "../src/moho/UserWorldInput.h"
#include "../src/moho/CommandLine.h"
#include "../src/moho/SelectionConsole.h"

namespace freshproduction {
struct Input : Click {
    using Click::Click;
    void PickProduct(UserWorldInput& input,UserUnit& unit,CScriptObject& widget,const Plan& plan) const {
        SpatialTree tree;
        tree.Resize(plan.map.w,plan.map.h);
        SpatialTreeEntry entry;
        auto p=unit.mPosition;
        entry.Attach(tree,static_cast<UserEntity*>(&unit),0x100,
                     {{p.x-1,p.y-1,p.z-1},{p.x+1,p.y+1,p.z+1}});
        draw::Camera cam;
        Aim(cam,p);
        auto& selection=input.selection;
        selection.scene=&tree;
        selection.camera=&cam;
        selection.bounds=[&](const UserUnit& hit,draw::Box3f& out) {
            Verify(&hit==&unit);
            out={p,{{1,0,0},{0,1,0},{0,0,1}},{1,1,1}};
            return true;
        };
        WorldCursor start;
        start.valid=true;
        start.position=p;
        start.feedback={51,66,0};
        if (!box) start.target.Set(&unit);
        MauiEvent e;
        e.type=MET_ButtonPress;e.x=51;e.y=66;e.keyCode=1;e.modifiers=8;e.control.Set(&widget);
        Verify(input.Handle(e,start));
        Verify(input.SelectionDrag() && input.SelectionKey()==1);
        if (box) {
            e.x=710;e.y=540;e.type=MET_MouseMotion;
            Verify(input.Handle(e,start));
            Verify(input.SelectionDrag()->Highlights().count(&unit));
        }
        e.type=MET_ButtonRelease;e.modifiers=0;
        Verify(input.Handle(e,start));
        Verify(!input.SelectionDrag());
        selection={};
    }
    void operator()(CMarshaller& send,Sim& s,Unit& produced,RUnitBlueprint& product,
                    const Plan& plan,U beat) const {
        Verify(produced.mCommandQueue && !produced.mCommandQueue->Front());
        ScriptState ui;
        CSimDriver driver(send);
        driver.mBeat=beat;
        driver.mPendingSince=1;
        UserCommandDB db(0);
        db.mIds.mNextId=command;
        UserUnit unit;
        unit.mId=produced.GetId();
        unit.mBlueprint=&product;
        unit.mPosition=produced.GetTransform().position;
        unit.InitializeQueues(db,*s.mRules);
        SimConsoleContext view;
        view.army=0;view.lua=ui.Get();view.session=&driver;
        view.cursor={cursor[0],cursor[1],cursor[2]};
        Verify(!ui.Run(productView,"@ui"));
        lua_getglobal(ui.Get(),"tank");
        Verify(unit.Attach(LuaObject(ui.Get(),-1)));
        lua_settop(ui.Get(),0);
        UserOrderContext orders(driver,db,view);
        orders.rules=s.mRules;
        orders.armies.push_back(&s.mArmies.front()->mVariable);
        orders.paths=s.mPathGrids;
        orders.playable=&s.mMap->PlayableArea();
        orders.entities[unit.mId.value]=&unit;
        LuaInitGroups groups;
        UserOrderLuaBindings bindings(groups,orders);
        groups.user.Apply(ui.Get());
        unit.Apply(orders,produced.mUnitVariable,0);
        unit.Advance(beat,nullptr);
        Verify(unit.mIdle);
        if (grouped) {
            auto saved=std::make_shared<SavedSelectionSets>();
            saved->emplace(unit.mId.value,"release");
            RestoreSelectionSets(orders,saved);
            Verify(!saved && unit.HasSelectionSet("release"));
            Console console;
            SelectionConsole select(console,view);
            console.Execute("UI_ApplySelectionSet release");
        }
        const char* args[]{"local","/reverserightclickmode"};
        CommandLine options(reverse?2:1,args);
        WorldOrderServices services;
        services.map=s.mMap;services.options=&options;services.controller=gamepad;
        Feedback feedback{gamepad};
        services.sound=[&](const char* name) { feedback.Play(name); };
        WorldCursor point;
        point.valid=true;
        point.position=view.cursor;
        UserWorldView world(orders);
        world.mCheckPath=true;
        struct Widget final : CScriptObject {
            gpg::RType* GetClass() const override { return gpg::RTYPE_Of<CScriptObject>(); }
            gpg::RRef GetDerivedObjectRef() override { return {this,GetClass()}; }
        } widget;
        lua_getglobal(ui.Get(),"world");
        Verify(widget.Attach(LuaObject(ui.Get(),-1)));
        lua_settop(ui.Get(),0);
        UserWorldInput input(world,services,widget);
        int timers=0;
        input.startTimer=[&](auto timer,int ms) {
            Verify(context && timer==UserWorldInput::Timer::Context && ms==250 && timers==0);
            ++timers;
        };
        input.stopTimer=[&](auto timer) {
            Verify(timer==(timers==1?UserWorldInput::Timer::Accept:UserWorldInput::Timer::Context));
            ++timers;
        };
        if (pointer) {
            Verify(!ui.Run("startSelection()","@ui"));
            services.controller=false;
            timers=1;
            PickProduct(input,unit,widget,plan);
            Verify(timers==3 && driver.mSelection.Contains(unit.mId.value));
            timers=0;
            services.controller=gamepad;
        }
        Verify(!ui.Run(Setup(),"@ui"));
        Verify(driver.mSelection.Contains(unit.mId.value));
        MauiEvent event;
        event.type=gamepad?MET_JoystickButtonPress:MET_ButtonPress;
        if (gamepad) event.button=EMJB_X;
        event.keyCode=gamepad?0:context?3:1;
        event.modifiers=gamepad?1:context?33:9;
        event.x=51;event.y=66;
        event.control.Set(&widget);
        Verify(input.Handle(event,point) && !db.Find(command));
        event.modifiers=gamepad?0:context?32:8;
        Verify(input.Handle(event,point)==(gamepad || !context));
        const auto& order=gamepad?input.action.event:context?input.context.event:input.primary.event;
        Verify(order.kind==WorldOrderEvent::Command && order.action==RULEUCC_Move);
        if (context) {
            Verify(!db.Find(command) && timers==1);
            event.type=gamepad?MET_JoystickButtonRelease:MET_ButtonRelease;
            event.modifiers=0;
            Verify(input.Handle(event,point)==gamepad && timers==3);
        } else Verify(!timers);
        feedback.Check();
        auto* predicted=db.Find(command);
        Verify(predicted && unit.mQueue->Last()==predicted && predicted->Contains(unit));
        Verify(predicted->Type()==(reverse?UNITCOMMAND_Move:UNITCOMMAND_FormMove));
        Show(command);Show(predicted->Type());
        Verify(!ui.Run("check()","@ui"));
        Verify(!produced.mCommandQueue->Front());
    }
};
static void PlayClick(const Plan& d) { FollowProduct(d,Input(d)); }
} // namespace freshproduction

int main(int argc,char** argv) {
    using namespace freshproduction;
    bindtest::Entities host;
    DISK_SetFileSystem(std::make_unique<freshproduction::Files>());
    Register();
    RULES_RegisterReflection();
    UNIT_RegisterBlueprintReflection();
    UNITCOMMAND_RegisterEnums();
    STI_RegisterStates();
    UserUnit::RegisterReflection();
    gpg::SER_RunHelpers();
    Cases(argc,argv,[](const Plan& d) { PlayClick(d); });
}
