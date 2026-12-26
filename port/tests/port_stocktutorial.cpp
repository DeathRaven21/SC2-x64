#include "stock_campaign_viewport.h"
#include "stock_tutorial_research.h"
#include "../src/moho/MainMenu.h"
#include "../src/moho/CameraStartup.h"
#include <cstdlib>

namespace {
using namespace Moho;
using namespace stockcampaign;
using stockskirmish::Script;

// RequestTutorialGame goes directly to the tutorial, even when the
// campaign catalog has never been opened from this title screen.
void StartTutorial(LaunchHost& host) {
    MainMenuHost actions;
    MainMenu title(actions);
    actions.lua=host.L;
    actions.load=host.campaign.load;
    actions.remove=host.campaign.remove;
    actions.unbind=host.campaign.unbind;
    actions.bind=[&](const char* name,MainMenuAction command) {
        host.ui.actions.Bind(name,[&,command](ui::Element& e,const MauiEvent& event,const std::string& arg) {
            return title.Dispatch(command,event,&e,arg);
        });
    };
    actions.tutorial=[&] { Require(host.catalog.StartTutorial(),"tutorial title request"); };
    title.Initialize();
    title.Activate(true);
    Require(title.active && title.menu && title.menu->visible && !host.catalog.initialized,"tutorial title");
    ClickButton(host,*title.menu,"rb_campaign");
    ClickButton(host,*title.menu,"rb_tutorial");
    Require(host.catalog.operation=="SC2_CA_TUT_01" && !host.catalog.skipNIS && host.launches.Pending(),
            "tutorial title launch");
    title.Shutdown();
}

void DismissTip(LaunchHost& host,stockworld::Session& view,const char* operation,const char* field) {
    Require(host.dialog.IsOpen() && host.dialog.Current(),"missing tutorial prompt");
    auto* text=host.dialog.Current()->Find("t_dialog");
    Require(text && !text->style.text.empty() && text->style.text==stocktutorial::Instruction(view,operation,field),
            "wrong tutorial instruction");
    ClickButton(host,*host.dialog.Current(),"b_1_1");
    Require(!host.dialog.IsOpen(),"tutorial OK response");
}

// Feed only the original pre-release pose to a second camera. This leaves
// the lesson's active camera and its frame-dependent dialogue timing alone.
const char* const* pcPose=nullptr;

void ReleasePose(const STIMap& map,float fov) {
    if (!pcPose) return;
    float p[6];
    for (unsigned i=0;i<6;++i) {
        char* tail=nullptr;
        p[i]=std::strtof(pcPose[i],&tail);
        Require(tail!=pcPose[i] && !*tail && std::isfinite(p[i]),"invalid PC camera sample");
    }
    CameraImpl reference(1280,768);
    ConfigureCampaignCamera(reference,map,{0,0},{1280,768});
    reference.SetAbsoluteCoords(true);
    reference.MoveTo({p[0],p[1],p[2]},p[4],p[5],p[3],fov,0);
    reference.RefreshView(true);
    auto sample=[&](const char* step) {
        const auto pos=reference.Focus();
        std::printf("tutorial camera %s %.9g %.9g %.9g %.9g %.9g %.9g\n",step,
                    pos.x,pos.y,pos.z,reference.Distance(),reference.Yaw(),reference.Pitch());
    };
    sample("before");
    reference.SetAbsoluteCoords(false);
    sample("after");
}

void PlayTutorial(CampaignViewport& play) {
    auto& host=play.host;
    auto& mission=play.mission;
    auto& view=play.view;
    auto& sim=view.sim;
    auto* L=view.L;
    auto& viewport=play.viewport;
    auto& camera=viewport.CurrentCamera();
    auto& pointer=play.pointer;
    auto& session=play.session;
    auto& meshes=play.meshes;
    auto& space=play.space;
    const auto& list=view.objectives.items;
    const bool second=std::string(mission.id)=="SC2_CA_TUT_02";
    auto step=[&] { play.Step(); };
    auto lesson=[&](unsigned count,const char* title,const char* progress,const char* tip) {
        const int until=play.frames+650;
        while (play.frames<until && (list.size()<count || !host.dialog.IsOpen())) step();
        Require(list.size()==count && list.back()->title.find(title)==0 &&
                list.back()->complete=="incomplete" && list.back()->progress==progress &&
                list[count-2]->complete=="complete","tutorial lesson order");
        std::printf("lesson %zu tick %d %s %s\n",list.size(),play.frames,
                    list.back()->title.c_str(),list.back()->progress.c_str());
        DismissTip(host,view,mission.id,tip);
        for (int i=0;i<10;++i) step();
        Require(!camera.IsNISMode() && !host.dialog.IsOpen() &&
                list.back()->complete=="incomplete","tutorial input timing");
    };
    auto orders=[&](UserUnit& commander) {
        return stocktutorial::Orders{view,viewport,commander,step,
            [&](int x,int y) { Drag(viewport,session,pointer,x,y); },lesson,
            [&](const char* field) {
                if (!host.dialog.IsOpen()) return false;
                DismissTip(host,view,mission.id,field);
                return true;
            }};
    };
    auto click=[&](ui::Scene& scene,const char* button) { ClickButton(host,scene,button); };
    if (second) {
        while (play.frames<1250 && (list.empty() || !host.dialog.IsOpen())) step();
        std::printf("research opening ready %d dialogue %d objective %d active %d tick %d\n",
                    play.ready,play.firstDialogue,play.firstObjective,play.active,play.frames);
        Require(play.ready==1 && play.firstDialogue==33 && play.firstObjective==295 && play.active==296 &&
                list.size()==1 && host.dialog.IsOpen(),"tutorial research opening");
        auto actions=orders(*play.Commander());
        stocktutorial::Research(host,actions,meshes,click);
    } else {
        int firstMarker=0,completed=0,next=0,drags=0;
        float origin=0;
        auto eye=[&]() {
            const auto& p=camera.View().inverseView.row[3];
            return gpg::Vector3{p[0],p[1],p[2]};
        };
        gpg::Vector3 scriptedEye{};
        while (play.frames<850 && !next) {
            play.Advance();
            if (play.frames==375) {
                // The cinematic targets the commander. The following frame
                // unlocks the camera and intersects the same ray with terrain.
                Require(camera.IsNISMode() && std::abs(camera.Focus().x-433)<.1f &&
                        std::abs(camera.Distance()-50)<.001f,"scripted opening zoom");
                scriptedEye=eye();
                ReleasePose(*sim.mMap,camera.Fov());
            }
            if (play.frames==386) {
                Require(play.ready==1 && play.firstDialogue==4 && play.firstObjective==376 && play.active==377,"opening event order");
                Require(list.size()==1 && list[0]->title.find(mission.objective)==0 &&
                        list[0]->progress=="(0/12)" && list[0]->complete=="incomplete","Pan and Scan");
                Require(host.dialog.IsOpen() && meshes.Size()==12,"tutorial prompt and markers");
                // Check the first rotate marker against the native viewport.
                Script(L,R"lua(
                    local marker={432.475,51.326,740.511}
                    local a,b=layer:Project(marker),world:Project(marker)
                    assert(math.abs(a[1]-b[1])<.001 and math.abs(a[2]-b[2])<.001)
                )lua");
                origin=camera.Focus().x;
                const auto at=camera.Focus();
                const auto correction=draw::Length(eye()-scriptedEye);
                const auto onMap=sim.mMap->TraceSurfaceAt(at);
                std::printf("tutorial returned camera %.6f %.6f %.6f zoom %.6f eye movement %.9g ground %.6f\n",
                            at.x,at.y,at.z,camera.Distance(),double(correction),onMap);
                Require(!camera.IsNISMode() && std::abs(origin-433)<.1f && correction<.001f &&
                        std::abs(at.y-onMap)<.001f && camera.Distance()<50,"opening camera handoff");
                DismissTip(host,view,mission.id,"TUT01_Obj_CameraPan_UI");
                Script(sim.mLua,"assert(ScenarioInfo.Obj_CameraPan.Active and not ScenarioInfo.Obj_CameraRotate)");
            }
            if (play.frames>=415 && play.frames<=525 && play.frames%10==5) {
                Require(!completed && !host.dialog.IsOpen() && !camera.IsNISMode(),"pan input timing");
                Drag(viewport,session,pointer,play.frames<455?240:-240);
                ++drags;
            }
            // The stock tutorial projects the hidden meshes against the real
            // world camera. Its Lua code decides when to send a marker callback.
            play.DrawFrame();
            if (list.empty()) continue;
            auto& pan=*list.front();
            if (!firstMarker && pan.progress=="(1/12)") {
                Require(drags>=2 && camera.Focus().x<origin-10 && meshes.Size()==11,"first visible marker");
                Require(pan.complete=="incomplete","premature objective completion");
                firstMarker=play.frames;
            }
            if (!completed && pan.complete=="complete") {
                Require(firstMarker && firstMarker<play.frames && camera.Focus().x>origin+20 &&
                        pan.progress=="(2/12)" && meshes.Size()==10,"second visible marker");
                Script(sim.mLua,"assert(not ScenarioInfo.Obj_CameraPan.Active)");
                completed=play.frames;
            }
            if (list.size()==2 && host.dialog.IsOpen()) {
                Require(completed && completed<play.frames && meshes.Size()==13,"next lesson marker set");
                Require(list[1]->title.find("<LOC SCENARIO_0503>")==0 && list[1]->progress=="(0/3)" &&
                        list[1]->complete=="incomplete","Spin Me Round");
                Script(sim.mLua,"assert(ScenarioInfo.Obj_CameraRotate.Active and not ScenarioInfo.Obj_CameraPan.Active)");
                next=play.frames;
            }
        }
        Require(next && play.updates>=3,"tutorial progress");
        std::printf("middle drags %d, marker %d, complete %d, next lesson %d\n",drags,firstMarker,completed,next);

        MauiEvent mouse;
        mouse.x=640;
        mouse.y=360;
        mouse.type=MET_MouseEnter;
        viewport.HandleEvent(mouse);
        auto orbit=[&](int dx,int dy,int firstY) {
            auto& item=*list.back();
            mouse.type=MET_MouseMotion;
            space=true;
            viewport.HandleEvent(mouse); // start turning
            viewport.HandleEvent(mouse); // recenter and capture
            Require(session.pointer.active,"space pointer capture");
            for (int i=0;i<38 && item.complete=="incomplete";++i) {
                pointer.x+=dx;
                pointer.y+=i?dy:firstY;
                session.pointer.Update();
                viewport.HandleEvent(mouse);
                step();
            }
            space=false;
            viewport.HandleEvent(mouse);
            Require(!session.pointer.active && item.complete=="complete","camera orbit");
        };
        lesson(2,"<LOC SCENARIO_0503>","(0/3)","TUT01_Obj_CameraRotate_UI");
        // At 16:9, lower the angle a little during the first horizontal
        // motion to put all three ground markers inside the central half.
        const auto heading=camera.Yaw();
        orbit(40,0,-34);
        Require(list[1]->progress=="(3/3)" && std::abs(camera.Yaw()-heading)>1.f,"tutorial rotation");
        lesson(3,"<LOC SCENARIO_0507>","(0/1)","TUT01_Obj_CameraTilt_UI");
        Script(sim.mLua,"assert(ScenarioInfo.Obj_CameraTilt.Active and not ScenarioInfo.Obj_CameraRotate.Active)");
        const auto pitch=camera.Pitch();
        orbit(0,12,12);
        Require(list[2]->progress=="(1/1)" && camera.Pitch()>pitch+.25f,"tutorial tilt");
        lesson(4,"<LOC SCENARIO_0511>","(0/12)","TUT01_Obj_CameraZoom_UI");
        Script(sim.mLua,"assert(ScenarioInfo.Obj_CameraZoom.Active and not ScenarioInfo.Obj_CameraTilt.Active)");
        const auto distance=camera.Distance();
        const auto markers=meshes.Size();
        mouse.type=MET_WheelRotation;
        mouse.wheelDelta=120;
        mouse.wheelRotation=-120;
        for (int i=0;i<45 && list[3]->complete=="incomplete";++i) {
            if (i%3==0) viewport.HandleEvent(mouse);
            step();
        }
        // Zoom ends on the first marker. More than one can enter the
        // central region during a single display frame.
        Require(list[3]->complete=="complete" && list[3]->progress!="(0/12)" &&
                meshes.Size()<markers && camera.Distance()>distance,"tutorial zoom");
        lesson(5,"<LOC SCENARIO_0515>","","TUT01_Obj_SelectSingle_UI");
        Script(sim.mLua,R"lua(
            assert(not ScenarioInfo.Obj_CameraZoom.Active and ScenarioInfo.Obj_SelectSingle.Active)
            assert(not ScenarioInfo.TUT_OnSelectFunctionCalled and not ScenarioInfo.P2_Selection_Transport01)
        )lua");
        auto* commander=play.Commander();
        const auto id=commander->mId;
        const auto pixel=camera.Project(commander->mPosition);
        mouse.type=MET_ButtonPress;
        mouse.keyCode=1;
        mouse.modifiers=8;
        mouse.x=std::lround(pixel.x);
        mouse.y=std::lround(pixel.y);
        mouse.wheelDelta=mouse.wheelRotation=0;
        viewport.cursor.viewDistance=camera.Distance();
        Require(viewport.HandleEvent(mouse) && viewport.input.SelectionDrag(),"tutorial selection drag");
        Require(viewport.cursor.current.target.Get()==commander,"tutorial commander hover");
        mouse.type=MET_ButtonRelease;
        mouse.modifiers=0;
        Require(viewport.HandleEvent(mouse) && !viewport.input.SelectionDrag() &&
                view.driver.mSelection.Contains(id.value),"tutorial commander selection");
        for (int i=0;i<8;++i) step();
        Script(sim.mLua,R"lua(
            assert(ScenarioInfo.TUT_OnSelectFunctionCalled and not ScenarioInfo.Obj_SelectSingle.Active)
            assert(ScenarioInfo.P2_Selection_Transport01 and not ScenarioInfo.P2_Selection_Transport01:IsDead())
        )lua");
        Require(list[4]->complete=="complete","selection objective");
        std::printf("tutorial commander %u selected at %.0f %.0f tick %d\n",id.value,mouse.x,mouse.y,play.frames);
        lesson(6,"<LOC SCENARIO_0519>","(0/1)","TUT01_Obj_CommandsMove_UI");
        Script(sim.mLua,"assert(ScenarioInfo.Obj_CommandsMove.Active)");
        auto actions=orders(*commander);
        actions.Move();
        actions.Attack();
        actions.Capture();
        actions.Combat();
        stocktutorial::Production production(actions);
        production.Factory();
        production.Economy();
        production.Tanks();
        // A selected factory owns a rally point in addition to the
        // tutorial's hidden camera markers. Deselect it through the
        // normal Lua handler before checking marker cleanup.
        const auto before=meshes.Size();
        Script(L,"SelectUnits({})");
        Require(view.orders.Selected().empty() && before==meshes.Size()+1,"tutorial rally point cleanup");
        stocktutorial::Finish(host,production,click);
    }
}
} // namespace

int main(int argc,char** argv) {
    const bool second=argc==3 && std::string(argv[2])=="--second";
    if (argc==9 && std::string(argv[2])=="--camera") pcPose=argv+3;
    if (argc!=2 && !second && !pcPose) return 2;
    std::setvbuf(stdout,nullptr,_IONBF,0);
    try {
        const Mission& mission=second?stocktutorial::researchMission:Lookup("SC2_CA_TUT_01");
        int result=RunCampaignMap(argv[1],mission,0,second?stocktutorial::StartResearch:StartTutorial,PlayTutorial);
        if (!result) std::printf("stocktutorial passed %s\n",mission.id);
        return result;
    } catch (const std::exception& e) {
        std::fprintf(stderr,"stocktutorial: %s\n",e.what());
        return 1;
    }
}
