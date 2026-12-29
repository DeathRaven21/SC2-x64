#pragma once
#include "stock_play_campaign.h"
#include "stock_tutorial_tech.h"

namespace stockplay {
// Send messages only to the hidden player. Read the original scenario
// and published units to verify the effects of each input.
template<class Player>
struct TutorialWindow {
    Player& p;
    stockworld::Session& s=p.s;
    Window& host=p.host;
    CameraImpl& cam=p.v.controller;
    decltype(ui::ObjectiveHud::items)& items=s.objectives.items;
    CampaignPlayer& game=*p.mission;
    UserUnit* commander=nullptr;
    int pictures=0,cx=int(width/2),cy=int(height/2);

    void step() {
        for (int i=0;i<4;++i) p.Update(.025);
        Require((!s.sim.mStopped || game.dialog.IsOpen()) && !host.quit && !lua_gettop(s.L) && !lua_gettop(s.sim.mLua),
                "Tutorial halted or unbalanced player stack");
        if (!game.loading && ++pictures%35==0) p.Render();
    }
    void move(int x,int y,WPARAM state=0) {
        host.Post(WM_MOUSEMOVE,state,MAKELPARAM(x,y));
        p.controls.Poll();
    }
    void clickTip() {
        auto& dialog=game.dialog;
        auto* scene=dialog.Current();
        auto* ok=scene?scene->Find("b_1_1"):nullptr;
        Require(dialog.IsOpen() && ok && ok->visible && ok->enabled,"Tutorial OK action");
        int x=(ok->rect.x0+ok->rect.x1)/2,y=(ok->rect.y0+ok->rect.y1)/2;
        Require(scene->Pick(x,y,false)==ok,"Tutorial button hit");
        auto pos=MAKELPARAM(x,y);
        host.Post(WM_MOUSEMOVE,0,pos);
        host.Post(WM_LBUTTONDOWN,MK_LBUTTON,pos);
        host.Post(WM_LBUTTONUP,0,pos);
        host.Post(WM_CAPTURECHANGED);
        p.controls.Poll();
        Require(!dialog.IsOpen(),"Tutorial prompt dismissal");
        move(cx,cy);
    }
    void lesson(size_t number,const char* tag,const char* file) {
        for (int i=0;i<950 && !game.dialog.IsOpen();++i) step();
        if (!items.empty()) {
            auto& last=*items.back();
            std::printf("Tutorial lesson %zu tick %d %s %s active %d markers %zu prompt %d\n",
                        items.size(),s.sim.mTick,last.title.c_str(),last.progress.c_str(),
                        int(!game.inactive),size_t(game.actors.meshes.Size()),int(game.dialog.IsOpen()));
        }
        Require(items.size()==number && items.back()->title.find(tag)==0 && game.dialog.IsOpen() &&
                items.back()->complete=="incomplete" && (!game.loading && game.readyTick) &&
                (number<2 || items[number-2]->complete=="complete"),"Tutorial objective order");
        p.CapturePanel(file);
        if (number==8) {
            // The attack has left active effects on screen. Keep the prompt up
            // through a real device reset before sending the usual OK click.
            auto tick=s.sim.mTick;
            auto* prompt=game.dialog.Current();
            host.Poll();
            host.ExerciseReset();
            p.CapturePanel(".capture_after.png");
            Require(game.dialog.IsOpen() && game.dialog.Current()==prompt &&
                    s.sim.mTick==tick,"Tutorial capture prompt after display reset");
        }
        clickTip();
        for (int i=0;i<10;++i) step();
        std::printf("Tutorial camera pitch %.3f distance %.1f limit %.1f pivot reset %d\n",
                    cam.Pitch(),cam.Distance(),cam.settings.farZoom,int(s.input.mouse.resetOnExit));
        Require(!p.InputLocked() && !p.controls.paused && !cam.IsNISMode(),"Tutorial control release");
    }
    void status(const char* what) {
        const auto& point=cam.Focus();
        std::printf("Tutorial %s tick %d progress %s %s focus %.1f %.1f yaw %.3f pitch %.3f zoom %.1f\n",
            what,s.sim.mTick,items.back()->progress.c_str(),items.back()->complete.c_str(),
            point.x,point.z,cam.Yaw(),cam.Pitch(),cam.Distance());
    }
    // Look up targets in the original scenario. Movement and attacks still
    // go through the player window, terrain hit test and context command.
    gpg::Vector3 position(const std::string& expr) {
        auto* L=s.sim.mLua;
        auto code="return "+expr;
        Require(!gpg::LoadLuaChunk(L,code.c_str(),"@tutorial") && !lua_pcall(L,0,1,0) &&
                lua_istable(L,-1),"Tutorial order position");
        auto point=SCR_ReadVector3(LuaObject(L,-1));
        lua_pop(L,1);
        return point;
    }
    void aim(gpg::Vector3 point,bool centerTarget=false) {
        auto center=MAKELPARAM(cx,cy);
        for (int i=0;i<24;++i) {
            auto pixel=s.camera.Project(point);
            if (centerTarget) {
                if (std::fabs(pixel.x-cx)<145 && std::fabs(pixel.y-cy)<105) return;
            } else if (pixel.x>210 && pixel.x<width-210 && pixel.y>150 && pixel.y<height-165) return;
            int x=cx+std::clamp(int(cx-pixel.x),-260,260);
            int y=cy+std::clamp(int(cy-pixel.y),-180,180);
            move(cx,cy);
            host.Post(WM_MBUTTONDOWN,MK_MBUTTON,center);
            auto finish=MAKELPARAM(x,y);
            host.Post(WM_MOUSEMOVE,MK_MBUTTON,finish);
            host.Post(WM_MBUTTONUP,0,finish);
            host.Post(WM_CAPTURECHANGED);
            p.controls.Poll();
            move(cx,cy);
            for (int j=0;j<5;++j) step();
        }
        status("aim failed");
        throw std::runtime_error("Tutorial target outside the view");
    }
    template<class Predicate>
    void waitFor(Predicate done,int limit,const char* failure) {
        for (int i=0;i<limit && !done() && !game.dialog.IsOpen();++i) step();
        if (!done()) {
            if (!items.empty()) status(failure);
            throw std::runtime_error(failure);
        }
    }
    void wait(int ticks) {
        for (int i=0;i<ticks;++i) step();
    }
    void wheel(int steps) {
        move(cx,cy);
        POINT screen{LONG(cx),LONG(cy)};
        ClientToScreen(host.window,&screen);
        host.Post(WM_MOUSEWHEEL,MAKEWPARAM(0,steps*WHEEL_DELTA),MAKELPARAM(screen.x,screen.y));
        p.controls.Poll();
        wait(12);
    }
    void Camera() {
        lesson(1,"<LOC SCENARIO_0499>",".pan.png");
        Require(items.front()->progress=="(0/12)" && game.actors.meshes.Size()==12,"Tutorial first markers");
        Require(!s.input.mouse.resetOnExit && s.input.mouse.rotateAllowed &&
                s.input.mouse.maxDistance==400.f,"PC world view rotation settings");
        auto center=MAKELPARAM(cx,cy);
        auto origin=cam.Focus().x;
        for (int i=0;i<12 && items.front()->complete=="incomplete";++i) {
            move(cx,cy);
            host.Post(WM_MBUTTONDOWN,MK_MBUTTON,center);
            auto end=MAKELPARAM(cx+(i<4?240:-240),cy);
            host.Post(WM_MOUSEMOVE,MK_MBUTTON,end);
            host.Post(WM_MBUTTONUP,0,end);
            host.Post(WM_CAPTURECHANGED);
            p.controls.Poll();
            for (int j=0;j<10 && !game.dialog.IsOpen();++j) step();
            status("pan");
            if (i==3) {
                Require(cam.Focus().x<origin-10 && game.actors.meshes.Size()<12,"Tutorial drag and markers");
                p.CapturePanel(".drag.png");
            }
        }
        // The PC scenario explicitly completes this objective after two of twelve markers.
        Require(items.front()->progress=="(2/12)" && items.front()->complete=="complete","Tutorial pan result");
        lesson(2,"<LOC SCENARIO_0503>",".rotate.png");
        auto orbit=[&](int dx,int dy,int firstY) {
            const auto index=items.size()-1;
            int x=dx?96:cx,y=dy?100:cy;
            move(x,y);
            host.Post(WM_KEYDOWN,VK_SPACE);
            move(x,y);
            move(x,y);
            for (int i=0;i<40 && items[index]->complete=="incomplete" && !game.dialog.IsOpen();++i) {
                x+=dx;
                y+=i?dy:firstY;
                if (x>int(width)-40 || y>int(height)-60) break;
                auto oldPitch=cam.Pitch();
                move(x,y);
                if (dy) {
                    const auto angle=float(i?dy:firstY)*cam.settings.spinSpeed*0.01745329238474369f/width;
                    Require(std::abs(cam.Pitch()-(oldPitch+angle))<.0001f,"Camera pitch per mouse delta");
                }
                step();
                if (i%5==0) status(dx?"rotate":"tilt");
            }
            host.Post(WM_KEYUP,VK_SPACE);
            p.controls.Poll();
            move(cx,cy);
            status("orbit ended");
            Require(items[index]->complete=="complete" && !s.input.mouse.space,"Tutorial camera gesture");
        };
        auto heading=cam.Yaw();
        orbit(40,0,-34);
        Require(items[1]->progress=="(3/3)" && std::abs(cam.Yaw()-heading)>1.f,"Tutorial rotation");
        lesson(3,"<LOC SCENARIO_0507>",".tilt.png");
        auto pitch=cam.Pitch();
        orbit(0,12,12);
        Require(items[2]->progress=="(1/1)" && cam.Pitch()>pitch,"Tutorial tilt");
        lesson(4,"<LOC SCENARIO_0511>",".zoom.png");
        Require(std::abs(cam.Pitch()-.628f)<.002f && items[3]->complete=="incomplete" &&
                items[3]->progress=="(0/12)","Original camera at zoom prompt");
        float nearDistance=cam.Distance();
        POINT screen{LONG(cx),LONG(cy)};
        ClientToScreen(host.window,&screen);
        for (int i=0;i<60 && items[3]->complete=="incomplete";++i) {
            if (i%3==0) {
                host.Post(WM_MOUSEWHEEL,MAKEWPARAM(0,-WHEEL_DELTA),MAKELPARAM(screen.x,screen.y));
                p.controls.Poll();
            }
            step();
        }
        status("zoom");
        Require(cam.Distance()>nearDistance && items[3]->complete=="complete","Tutorial wheel zoom");
        lesson(5,"<LOC SCENARIO_0515>",".select.png");
        // Three more lessons have passed since Pan and Scan. Sparse
        // rendering must not keep either of its notifications on screen.
        const auto& pending=s.objectives.notifications;
        auto* notice=p.panels.objectives->Find("label_objcomplete");
        Require(notice && std::find(pending.begin(),pending.end(),items.front().get())==pending.end() &&
                (!notice->visible || notice->style.text.find("Pan and Scan")==std::string::npos),
                "Tutorial objective notification expired");
        std::printf("Tutorial first notice retired by tick %d pending %zu\n",s.sim.mTick,pending.size());
        stockskirmish::Script(s.sim.mLua,R"lua(
            assert(ScenarioInfo.Obj_SelectSingle.Active and not ScenarioInfo.TUT_OnSelectFunctionCalled)
            assert(not ScenarioInfo.P2_Selection_Transport01)
        )lua");
        commander=game.Commander();
        Require(commander && commander->mBlueprint->mBlueprintId=="uul0001","Tutorial ACU");
        p.Render(true);
        p.Click(commander->mPosition);
        Require(s.driver.mSelection.Contains(commander->mId.value),"Tutorial commander input");
        for (int i=0;i<8;++i) step();
        stockskirmish::Script(s.sim.mLua,R"lua(
            assert(ScenarioInfo.TUT_OnSelectFunctionCalled and not ScenarioInfo.Obj_SelectSingle.Active)
            assert(ScenarioInfo.P2_Selection_Transport01 and not ScenarioInfo.P2_Selection_Transport01:IsDead())
        )lua");
        p.CapturePanel(".selected.png");
        std::printf("Tutorial commander %u selected tick %d transport active\n",commander->mId.value,s.sim.mTick);
        lesson(6,"<LOC SCENARIO_0519>",".move.png");
        stockskirmish::Script(s.sim.mLua,"assert(ScenarioInfo.Obj_CommandsMove.Active)");
    }
    void Orders() {
        wheel(-4);
        auto gate=position("Scenario.MasterChain._MASTERCHAIN_.Markers.Move_Markers_03.position");
        aim(gate);
        p.Click(gate,true);
        step();
        auto* order=commander->mQueue->First();
        Require(order && (order->Type()==UNITCOMMAND_Move || order->Type()==UNITCOMMAND_FormMove),
                "Tutorial projected move command");
        waitFor([&] { return game.dialog.IsOpen(); },900,"Tutorial selection hint");
        Require(items.size()==6,"Selection hint precedes generator objective");
        p.CapturePanel(".group.png");
        clickTip();
        waitFor([&] { return items[5]->complete=="complete"; },900,"Tutorial gate crossing");
        std::printf("Tutorial gate tick %d commander %.1f %.1f\n",s.sim.mTick,commander->mPosition.x,
                    commander->mPosition.z);
        lesson(7,"<LOC SCENARIO_0523>",".attack.png");
        for (int n=1;n<=3;++n) {
            auto target="ScenarioInfo.Attack_Structures["+std::to_string(n)+"]";
            auto point=position(target+":GetPosition()");
            aim(point);
            p.Click(point,true);
            step();
            order=commander->mQueue->First();
            Require(order && order->Type()==UNITCOMMAND_Attack,"Tutorial contextual attack");
            auto count="("+std::to_string(n)+"/3)";
            waitFor([&] { return items[6]->progress==count; },750,"Tutorial attack progress");
            stockskirmish::Script(s.sim.mLua,("assert("+target+":IsDead())").c_str());
            std::printf("Tutorial generator %d destroyed tick %d\n",n,s.sim.mTick);
        }
        lesson(8,"<LOC SCENARIO_0527>",".capture.png");
        auto warehouse=position("ScenarioInfo.CAPTURE_UNIT:GetPosition()");
        aim(warehouse);
        p.Key('C');
        Require(GetUserCommandMode(s.L).name=="order","Tutorial capture binding");
        p.Click(warehouse);
        step();
        order=commander->mQueue->First();
        Require(order && order->Type()==UNITCOMMAND_Capture,"Tutorial capture order");
        waitFor([&] { return items[7]->complete=="complete"; },900,"Tutorial capture");
        std::printf("Tutorial warehouse captured tick %d\n",s.sim.mTick);
        lesson(9,"<LOC SCENARIO_0531>",".tanks.png");
        stockskirmish::Script(s.sim.mLua,"assert(ScenarioInfo.Obj_Combat.Active)");
    }
    void Quit() {
        p.PanelClick("menu");
        p.PanelClick("b_quit");
        Require(p.panels.hud.ConfirmingExit(),"Tutorial end confirmation");
        p.PanelClick("b_1_2");
        Require(p.panels.files.change.kind==SessionChange::Kind::Lobby,"Return from tutorial");
    }
    std::vector<UserUnit*> own(const char* id) {
        std::vector<UserUnit*> units;
        for (auto& entry:s.orders.entities) {
            auto* u=dynamic_cast<UserUnit*>(entry.second);
            if (u && !u->mDead && u->mBlueprint && ((u->mId.value>>20)&255u)==s.view.army &&
                    u->mBlueprint->mBlueprintId==id) units.push_back(u);
        }
        std::sort(units.begin(),units.end(),[](auto* a,auto* b) { return a->mId.value<b->mId.value; });
        return units;
    }
    void select(UserUnit& unit,bool similar=false,bool shift=false) {
        aim(unit.mPosition);
        p.Render(true);
        auto pixel=s.camera.Project(unit.mPosition);
        auto pos=MAKELPARAM(std::lround(pixel.x),std::lround(pixel.y));
        WPARAM mods=shift?MK_SHIFT:0;
        if (shift) host.Post(WM_KEYDOWN,VK_SHIFT);
        host.Post(WM_MOUSEMOVE,mods,pos);
        host.Post(WM_LBUTTONDOWN,mods|MK_LBUTTON,pos);
        host.Post(WM_LBUTTONUP,mods,pos);
        if (similar) {
            host.Post(WM_LBUTTONDBLCLK,mods|MK_LBUTTON,pos);
            host.Post(WM_LBUTTONUP,mods,pos);
        }
        host.Post(WM_CAPTURECHANGED);
        if (shift) host.Post(WM_KEYUP,VK_SHIFT);
        p.controls.Poll();
        Require(s.driver.mSelection.Contains(unit.mId.value),"Tutorial unit selection");
        p.Render(true);
    }
    void Combat() {
        auto tanks=own("uul0101");
        Require(!tanks.empty(),"Tutorial tank deployment");
        select(*tanks.front(),true);
        const auto count=s.orders.Selected().size();
        Require(count>1 && count<=tanks.size(),"Tutorial double click");
        for (auto& pair:s.orders.Selected()) {
            auto* u=dynamic_cast<UserUnit*>(pair.second.Get());
            Require(u && std::find(tanks.begin(),tanks.end(),u)!=tanks.end(),"Tutorial tank type");
        }
        select(*commander,false,true);
        Require(s.orders.Selected().size()==count+1,"Tutorial Shift selection");
        p.CapturePanel(".platoon.png");
        auto target=position("ScenarioInfo.Combat_EnemyObjectiveUnits[1]:GetPosition()");
        aim(target);
        p.Click(target,true);
        waitFor([&] { return items[8]->complete=="complete"; },1400,"Tutorial tank battle");
        Require(items[8]->progress=="(13/13)","Tutorial enemy tanks");
        std::printf("Tutorial battle tick %d selected %zu and commander, 13 destroyed\n",s.sim.mTick,count);
        lesson(10,"<LOC SCENARIO_0533>",".land.png");
    }
    void place(UserUnit& unit,const char* id,float x,float z,size_t current,const char* next) {
        select(unit);
        auto* bp=s.sim.mRules->FindUnit(RResId(id));
        BuildSite site{};
        Require(bp && s.world.CanBuild(s.services,*bp,{x,z},site),"Tutorial site");
        auto target=site.position;
        target.y=s.sim.mMap->TerrainSample(target.x,target.z);
        aim(target);
        p.Render(true);
        p.construction.Select(id);
        Require(GetUserCommandMode(s.L).name=="build","Tutorial build cursor");
        p.Click(target);
        auto* queued=unit.mQueue->Last();
        Require(queued && queued->Type()==UNITCOMMAND_BuildMobile &&
                queued->mConstant.mBlueprint==bp && queued->mPending,"Tutorial placement queue");
        waitFor([&] { return items.size()>current && items[current-1]->complete=="complete"; },
                1500,"Tutorial building completion");
        auto built=own(id);
        Require(built.size()==1 && !built[0]->mBeingBuilt && items[current]->title.find(next)==0,
                "Tutorial building and next objective");
        auto location=built[0]->mPosition;
        std::printf("Tutorial built %s at %.1f %.1f tick %d\n",id,location.x,location.z,s.sim.mTick);
    }
    void queue(UserUnit& factory,const char* id) {
        p.construction.Select(id);
        auto* order=factory.mQueue->Last();
        Require(order && order->Type()==UNITCOMMAND_BuildFactory && order->mConstant.mBlueprint &&
                order->mConstant.mBlueprint->mBlueprintId==id,"Tutorial factory queue");
        p.Render(true);
    }
    void RallyPixels(UserMesh& marker) {
        terrainframe::Snapshot visible,hidden,again;
        p.CapturePanel(".rally.png",&visible);
        marker.body->shown=false;
        p.Render(true,nullptr,&hidden);
        marker.body->shown=true;
        p.Render(true,nullptr,&again);
        Require(visible.size()==width*height && visible.size()==hidden.size() && visible.size()==again.size(),
                "Tutorial rally frame size");
        auto pixel=s.camera.Project(marker.transform.position);
        unsigned changed=0;
        for (size_t i=0;i<visible.size();++i)
            if (visible[i]==again[i] && visible[i]!=hidden[i] &&
                std::fabs(pixel.x-int(i%width))<55 && std::fabs(pixel.y-int(i/width))<55) ++changed;
        Require(changed>0,"Tutorial rally did not reach the screen");
        std::printf("Tutorial UEF factory rally shown with %u pixels at tick %d\n",changed,s.sim.mTick);
    }
    void Rally(UserUnit& factory,size_t before) {
        gpg::Vector3 spot{160.f,s.sim.mMap->SurfaceHeight(160.f,537.f),537.f};
        aim(spot,true);
        move(cx+200,cy-120);
        p.Render(true);
        std::vector<unsigned> finished;
        for (auto* u:own("uul0101")) if (!u->mBeingBuilt) finished.push_back(u->mId.value);
        Require(finished.size()==before+1 && s.driver.mSelection.Contains(factory.mId.value),
                "Tutorial rally between two tank deliveries");
        auto last=[&] {
            auto* queue=factory.FactoryQueue();
            auto* order=queue?queue->Last():nullptr;
            Require(order && order->Type()==UNITCOMMAND_Move,"Tutorial factory destination");
            return order;
        };
        p.Click(spot,true);
        auto* predicted=last();
        Require(predicted->mPending,"Tutorial predicted rally");
        auto id=predicted->mConstant.mId;
        auto target=predicted->Target(s.orders.entities).Position();
        Require(std::hypot(target.x-spot.x,target.z-spot.z)<.25f,"Tutorial right click on terrain");
        auto matches=[&](gpg::Vector3 point) {
            return point.x==target.x && point.y==target.y && point.z==target.z;
        };
        move(cx+200,cy-120);
        // Draw each change. The PC skips an unsampled stance if a second
        // identical one arrives between renders (see uiworldmesh).
        for (int i=0;i<5;++i) {
            step();
            p.Render(true);
        }
        wait(15);
        p.Render(true);
        auto* confirmed=last();
        Require(!confirmed->mPending && confirmed->mConstant.mId==id &&
                matches(confirmed->Target(s.orders.entities).Position()),"Tutorial confirmed rally");
        auto* marker=PlayerWorldMeshes::VisibleUEF(p.markers);
        Require(marker && matches(marker->transform.position),"Tutorial rally followed the order");
        RallyPixels(*marker);
        waitFor([&] { return items[12]->complete=="complete"; },1200,"Tutorial reinforcements");
        auto tanks=own("uul0101");
        Require(tanks.size()==before+2,"Tutorial tank production");
        auto next=std::find_if(tanks.begin(),tanks.end(),[&](UserUnit* u) {
            return std::find(finished.begin(),finished.end(),u->mId.value)==finished.end();
        });
        auto* order=next!=tanks.end() && (*next)->mQueue?(*next)->mQueue->Last():nullptr;
        Require(order && order->Type()==UNITCOMMAND_Move && matches(order->Target(s.orders.entities).Position()),
                "Tutorial new tank inherited factory destination");
        std::printf("Tutorial tank %u inherited rally %.3f %.3f %.3f at tick %d\n",
                    (*next)->mId.value,target.x,target.y,target.z,s.sim.mTick);
    }
    void Production() {
        place(*commander,"uub0001",149,524,10,"<LOC SCENARIO_0537>");
        auto engineers=own("uul0002");
        Require(engineers.size()==2,"Tutorial engineers");
        auto mass=position("Scenario.MasterChain._MASTERCHAIN_.Markers.Mass_03.position");
        place(*engineers[0],"uub0701",mass.x,mass.z,11,"<LOC SCENARIO_0539>");
        place(*engineers[1],"uub0702",184,530,12,"<LOC SCENARIO_0541>");
        auto before=own("uul0101").size();
        lesson(13,"<LOC SCENARIO_0541>",".train.png");
        auto* factory=own("uub0001").at(0);
        // tutorial.lua retains hidden camera targets through this lesson.
        // Factory selection adds one actor without consuming those targets.
        auto targets=game.actors.meshes.Size();
        select(*factory);
        Require(game.actors.meshes.Size()==targets+1 && p.markers.Visible().size()==1 &&
                PlayerWorldMeshes::VisibleUEF(p.markers),"Tutorial land factory rally");
        const auto rally=p.markers.Visible().front().mesh->transform.position;
        // The default exit uses the factory's height, even on this slope.
        Require(rally.x==149.f && rally.y==factory->mPosition.y && rally.z==534.f,
                "Tutorial rally point at the exit");
        aim(rally,true);
        move(cx,cy);
        p.Render(true);
        Require(PlayerWorldMeshes::VisibleUEF(p.markers),"Tutorial rally after camera drag");
        std::printf("Tutorial UEF factory exit with %zu existing markers at tick %d\n",targets,s.sim.mTick);
        queue(*factory,"uul0101");
        queue(*factory,"uul0101");
        waitFor([&] { return game.dialog.IsOpen(); },1100,"Tutorial rally prompt");
        Require(items.size()==13,"Tutorial rally before upgrades");
        clickTip();
        wait(10);
        Rally(*factory,before);
        lesson(14,"<LOC SCENARIO_0545>",".modules.png");
        p.Render(true);
        p.PanelClick("rb_tab_2");
        p.Render(true);
        queue(*factory,"uum0111");
        queue(*factory,"uum0211");
        waitFor([&] { return items[13]->complete=="complete" && items.size()==15; },
                1500,"Tutorial module upgrades");
        for (const char* id:{"uum0111","uum0211"}) {
            auto modules=own(id);
            Require(modules.size()==1 && !modules.front()->mBeingBuilt,"Tutorial completed module");
        }
        Require(items.back()->title.find("<LOC SCENARIO_0549>")==0,"Base of Operations");
        p.CapturePanel(".upgraded.png");
        std::printf("Tutorial production complete tick %d tanks %zu\n",s.sim.mTick,before+2);
    }
    void Science() {
        lesson(1,"<LOC SCENARIO_0571>",".science.png");
        commander=game.Commander();
        Require(commander && items.front()->progress=="(0/2)","Tutorial research start");
        for (const auto& purchase:stocktutorial::researchLesson) {
            auto* id=purchase.id;
            p.Render(true);
            p.PanelClick("b_research");
            auto& tech=*p.panels.research;
            Require(tech.Open() && tech.Group()=="LAND" && tech.Nodes()==24 &&
                    tech.Available()==purchase.before,
                    "Tutorial research tree");
            p.PanelClick(id);
            Require(tech.LastPurchase() && tech.Available()==purchase.after,"Tutorial technology and cost");
            std::printf("tutorial budget %s %d to %d\n",id,purchase.before,tech.Available());
            p.PanelClick("button_close");
            wait(15);
            auto script=std::string("assert(ArmyBrains[1]:HasResearched('")+id+"'))";
            stockskirmish::Script(s.sim.mLua,script.c_str());
            Require(items.front()->progress==purchase.progress,"Research progress");
            std::printf("Tutorial researched %s tick %d\n",id,s.sim.mTick);
        }
        waitFor([&] { return items.size()==2; },1100,"Tutorial Face Off");
        Require(items[1]->title.find("<LOC SCENARIO_0575>")==0,"Face Off assignment");
        waitFor([&] { return items.size()==3; },1100,"Tutorial research station");
        Require(items[1]->complete=="complete" && items[1]->progress=="(5/5)" &&
                items[2]->title.find("<LOC SCENARIO_0577>")==0,"Station to Station assignment");
        wait(15);
        place(*commander,"uub0801",720,519,3,"<LOC SCENARIO_0579>");
        wait(14);
        float initialDistance=cam.Distance();
        Require(items[3]->progress=="(0/1)" && game.actors.meshes.Size()==1,"Strategic zoom marker");
        for (int i=0;i<18 && items[3]->complete=="incomplete";++i) wheel(-2);
        Require(items[3]->complete=="complete" && items[3]->progress=="(1/1)" &&
                !game.actors.meshes.Size() && cam.Distance()>initialDistance,"Strategic zoom in the tutorial");
        status("strategic zoom");
        p.CapturePanel(".overview.png");
        waitFor([&] { return items.size()==5; },1200,"Tutorial final research assignment");
        Require(items.back()->title.find("<LOC SCENARIO_0583>")==0,"The War on Science");
    }
    void DestroyPair(const char* group) {
        wait(20);
        wheel(-4);
        select(*commander);
        for (int i=1;i<=2;++i) {
            auto target=std::string("ScenarioInfo.")+group+"["+std::to_string(i)+"]";
            auto point=position(target+":GetPosition()");
            aim(point);
            p.Click(point,true);
            auto expected="("+std::to_string(i)+"/2)";
            waitFor([&] { return items.back()->progress==expected; },3200,"Tutorial final targets");
            stockskirmish::Script(s.sim.mLua,("assert("+target+":IsDead())").c_str());
            std::printf("Tutorial destroyed %s tick %d\n",target.c_str(),s.sim.mTick);
        }
    }
    void Finish(const char* next,const char* file) {
        waitFor([&] { return game.dialog.IsOpen(); },1200,"Tutorial operation victory");
        stockskirmish::Script(s.sim.mLua,"assert(ScenarioInfo.OpEnded and ScenarioInfo.OpVictorious)");
        stockskirmish::Script(s.L,"assert(playerSync.operation and playerSync.operation.success)");
        for (auto& item:items) Require(item->complete=="complete","Tutorial completed objective");
        auto* text=game.dialog.Current()->Find("t_dialog");
        Require(text && text->style.text=="Operation completed","Tutorial completion text");
        std::printf("Tutorial victory %s tick %d objectives %zu\n",game.menu.campaign.c_str(),s.sim.mTick,items.size());
        clickTip();
        auto& summary=game.results.summary;
        Require(summary.active && summary.scene && summary.operation==game.menu.campaign,
                "Tutorial summary");
        for (int i=0;i<12;++i) p.Update(1./30);
        if (auto* clip=game.results.clip.get();clip && clip->player && clip->playing)
            game.video.Advance(*clip,24);
        p.CapturePanel(file);
        for (auto* name:{"op_completed","obj_1_check","obj_2_check","obj_3_check","obj_4_check"}) {
            auto* item=summary.scene->Find(name);
            Require(item && item->visible,"Tutorial completion indicator");
        }
        auto* advance=summary.scene->Find("btn_nextop");
        std::string operation;
        Require(advance && advance->enabled && summary.NextOperation(operation) && operation==next,
                "Tutorial next operation unlocked");
        int x=(advance->rect.x0+advance->rect.x1)/2,y=(advance->rect.y0+advance->rect.y1)/2;
        Require(summary.scene->Pick(x,y,false)==advance,"Tutorial summary hit");
        auto pos=MAKELPARAM(x,y);
        host.Post(WM_MOUSEMOVE,0,pos);
        host.Post(WM_LBUTTONDOWN,MK_LBUTTON,pos);
        host.Post(WM_LBUTTONUP,0,pos);
        host.Post(WM_CAPTURECHANGED);
        p.controls.Poll();
        auto& change=p.panels.files.change;
        Require(game.results.Change(change) && change.kind==SessionChange::Kind::Campaign &&
                change.file==next && !change.skipNIS,"Tutorial campaign handoff");
        std::printf("Tutorial next %s\n",next);
    }
    void Run(bool complete) {
        Require(game.test && !IsWindowVisible(host.window),"Hidden campaign tutorial");
        if (game.menu.campaign=="SC2_CA_TUT_01") {
            Camera();
            Orders();
            if (complete) {
                Combat();
                Production();
                DestroyPair("EndCombatObjectives");
                Finish("SC2_CA_TUT_02",".tut1summary.png");
            } else Quit();
        } else {
            Require(complete && game.menu.campaign=="SC2_CA_TUT_02","Second tutorial operation");
            Science();
            DestroyPair("ENEM_OBJ");
            Finish("SC2_CA_U01",".tut2summary.png");
        }
        p.v.library.Verify();
    }
};

template<class Player>
void CheckTutorial(Player& p,bool complete) {
    TutorialWindow<Player>{p}.Run(complete);
}
} // namespace stockplay
