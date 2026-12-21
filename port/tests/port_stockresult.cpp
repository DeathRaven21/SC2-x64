// Drive a local skirmish to its normal stop with the shipped AI. No
// artificial elimination or manual assignment of the game-over flags.
#include "stock_skirmish_native.h"
#include "terrain_frame_native.h"
#include "../src/moho/PostGameView.h"
#include "../src/moho/UnitOverlay.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/DoScript.h"
#include "gpg/PipelineState.h"

namespace stockresult {
using namespace terrainframe;
struct ResultTest {
    Display display;
    gal::DeviceD3D9& renderer=display.Open();
    CDiskWatchHost watch;
    D3DResourceCalls Options() {
        D3DResourceCalls calls;
        calls.watch=&watch;
        calls.resources=&ResourceManager::Get();
        calls.read=DISK_CopyFile;
        return calls;
    }
    CD3DDeviceResources resources{Options()};
    ui::PostGameReport local,opponent;

    void Advance(Sim& sim,freshproduction::LocalClient& client) {
        draw::Camera camera;
        auto start=stockskirmish::Actor(sim,0).GetPosition();
        camera.SetViewport({0,0},{1366,768});
        camera.SetOrthographic(160,90,1,512);
        camera.SetLookAt({start.x,start.y+88,start.z},start,{0,0,-1});
        SIM_Control(sim).mCameras={camera};
        CSimDriver driver(client.send);
        UserCommandDB db(0);
        SimConsoleContext view;
        view.session=&driver;
        UserOrderContext orders(driver,db,view);
        orders.rules=sim.mRules;
        VisionDB vision(float(sim.mMap->Width()),float(sim.mMap->Height()));
        UserFrameReceiver receiver(orders,sim.mMap->Width(),sim.mMap->Height());
        receiver.vision=&vision;
        receiver.Player().clients=&client.clients;
        client.onFrame=[&](const SimFrame& frame) {
            receiver.Apply(frame);
            driver.mBeat=frame.mBeat+1;
        };
        for (int tick=1;tick<=16000;++tick) {
            client.Advance();
            if (tick%500==0 || sim.mOthersEjected) {
                auto* commander=sim.mEntities->Find(EntId{0});
                float hp=commander?commander->mVariable.mUnknown1C[0]:-1;
                int n=0,units=0;
                float minimum=10000;
                for (auto& [id,e]:sim.mEntities->ArmyRange(1)) {
                    if (auto* unit=e->AsUnit()) {
                        ++n;
                        auto& name=unit->GetUnitBlueprint()->mBlueprintId;
                        if (name=="ucl0103") {
                            ++units;
                            auto delta=unit->GetPosition()-start;
                            minimum=std::min(minimum,std::sqrt(delta.Dot(delta)));
                        }
                    }
                }
                std::printf("Tick %d hp %.1f enemy %d tanks %d nearest %.1f ended %d stopped %d\n",
                            sim.mTick,hp,n,units,minimum,sim.mOthersEjected,sim.mStopped);
            }
            if (sim.mOthersEjected || sim.mStopped) break;
            Require(!lua_gettop(sim.mLua) && sim.mTick==tick,"Normal match advancement");
        }
        client.onFrame={};
    }

    void Capture(Sim& sim,freshproduction::LocalClient& client,const char* base) {
        Advance(sim,client);
        Require(sim.mOthersEjected && sim.mStopped,"No final gameplay event");
        stockskirmish::Script(sim.mLua,R"lua(
            assert(ArmyBrains[1]:IsDefeated() and not ArmyBrains[2]:IsDefeated())
            assert(Sync.Score[1].score and Sync.Score[2].score)
        )lua");
        ScriptState vm;
        auto* L=vm.Get();
        RegisterDoScript(L);
        SkirmishSetup setup;
        setup.Load(L);
        auto* map=setup.FindMap("SC2_MP_001");
        Require(map!=nullptr,"Skirmish catalog");
        local=ui::CaptureSkirmishReport(sim,*map,{1,2},0);
        opponent=ui::CaptureSkirmishReport(sim,*map,{1,2},1);
        Require(local.players.size()==2 && opponent.players.size()==2 && local.ticks==sim.mTick &&
                !local.victory && opponent.victory && !local.players[0].won && local.players[1].won,
                "Winner and loser partition");
        Require(!lua_gettop(sim.mLua),"Scoring left items on the simulation stack");
        for (unsigned i=0;i<local.players.size();++i) {
            auto& p=local.players[i];
            LuaScore(sim.mLua,i,p);
            Require(p.score==opponent.players[i].score &&
                    p.values==opponent.players[i].values && p.won==opponent.players[i].won,
                    "Changing focus changed the match totals");
        }
        Library library;
        draw::UnitOverlay overlay(library);
        ui::ScenePainter painter(resources);
        ui::PostGameView view(L,painter);
        if (!painter.Initialize(L) || !view.Load(width,height)) throw std::runtime_error(view.Error());
        auto show=[&](const ui::PostGameReport& report,const char* ending) {
            if (!view.Open(report)) throw std::runtime_error(view.Error());
            Require(view.Find("p1_name")->style.text==report.players[1].name &&
                    view.Find("p8_name")->style.text==report.players[0].name &&
                    view.Find("p1_score_val")->style.text==std::to_string(report.players[1].score),
                    "PC player labels");
            std::printf("Postgame %s tick %d text %s\n",ending,report.ticks,
                        view.Find("label_title_chat")->style.text.c_str());
            renderer.SetViewport({0,0,width,height,0,1});
            renderer.Clear(true,false,false,0xff142038,1,0);
            renderer.BeginScene();
            if (!view.Draw(overlay.Primitives(),-1,-1,false)) throw std::runtime_error(view.Error());
            renderer.EndScene();
            renderer.GetPipelineState()->ClearTextures();
            Require(!IsWindowVisible(display.window),"Expected a hidden window");
            auto path=std::string(base)+"."+ending+".png";
            return Readback(renderer,renderer.GetHeadOutput(0).colors[0],path.c_str());
        };
        auto defeat=show(local,"defeat");
        auto victory=show(opponent,"victory");
        Require(defeat!=victory,"Both outcomes painted identically");
        library.Verify();
    }

    static void LuaScore(lua_State* L,unsigned i,const ui::PostGameReport::Player& p) {
        lua_getglobal(L,"Sync");
        lua_getfield(L,-1,"Score");
        lua_rawgeti(L,-1,int(i+1));
        lua_getfield(L,-1,"score");
        double score=lua_tonumber(L,-1);
        lua_pop(L,4);
        std::printf("Score %u %s %d synced %.6f won %d",i,p.name.c_str(),p.score,score,p.won);
        for (auto& label:p.values) std::printf(" %s",label.c_str());
        std::putchar('\n');
    }
};
} // namespace stockresult

int main(int argc,char** argv) {
    if (argc!=4) return 2;
    std::setvbuf(stdout,nullptr,_IONBF,0);
    try {
        stockresult::ResultTest test;
        auto finished=[&](auto& sim,auto& client){ test.Capture(sim,client,argv[3]); };
        auto status=stockskirmish::Run(true,finished,argv[1],argv[2],&test.resources,false);
        stockskirmish::Require(test.local.players.size()==2 && !test.local.players[0].name.empty() &&
                                test.opponent.victory,"Missing rows after teardown");
        return status;
    } catch (const std::exception& e) {
        std::fprintf(stderr,"Stock result check failed at %s\n",e.what());
        return 1;
    }
}
