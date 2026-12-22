#include "skirmishmapui_fixture.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/SkirmishMenu.h"

namespace skirmishmapui {
using namespace Moho;
static SkirmishSetup catalog;
static void Prepare() {
    ScriptState vm;
    std::string script="maps={}\n";
    std::vector<std::string> paths;
    for (int m=0;m<5;++m) {
        auto path=Stem(m)+"_scenario.lua";
        paths.push_back(path);
        script+="maps['"+path+"']={'"+titles[m]+"',"+std::to_string(packs[m])+","+
                std::to_string(counts[m])+"}\n";
    }
    script+=R"lua(
function doscript(path,env)
    local data=maps[path]
    if not data then return end
    local positions,armies={},{}
    local x,z={8,480,243,288},{16,224,122,180}
    for j=1,data[3] do
        armies[j]='ARMY_'..j
        positions[armies[j]]={x[j],0,z[j]}
    end
    env.ScenarioInfo={name=data[1],type='skirmish',size={512,256},mappack=data[2],
        StartPositions=positions,Configurations={standard={teams={{name='FFA',armies=armies}}}}}
end
)lua";
    Check(!vm.Run(script,"@mapui"));
    catalog.Load(vm.Get(),paths,SkirmishSetup::MatchPools{});
    Check(catalog.Maps().size()==4 && catalog.OtherMaps().size()==1);
}
struct Native {
    SkirmishMenuHost host;
    ui::Scene scene;
    ui::Element items[Count];
    std::shared_ptr<GameSessionManager> session;
    SkirmishMenu menu{host};
    Native() {
        GSMGameData game;
        game.mUnknown48=trial.SessionMap();
        game.mSpawn=trial.Spawn();
        GSMPlayerData me;
        for (unsigned j=0;j<3;++j) {
            GSMPlayerData player;
            player.mUnknown10=37+j;
            player.mUnknown28=static_cast<unsigned char>(j);
            player.mUnknown2D=trial.Ready(j);
            if (!j) me=player;
            game.mPlayers.emplace(player.mUnknown28,player);
        }
        if (trial.Host()) session=GameSessionManager::Create(game,37);
        else {
            session=GameSessionManager::Create();
            session->NotifyJoin(true,0,game,me);
        }
        host.session=session.get();
        host.currentSession=[](const GameSessionManager*) { return trial.Valid(); };
        host.controller=trial.Controller();
        host.localize=Loc;
        host.catalog=&catalog;
        host.hasMapPack=[](int id) { return trial.Pack(id); };
        host.submitGame=[](const GSMGameData& game,U player) {
            U ready=0;
            for (auto& entry:game.mPlayers) if (entry.second.mUnknown2D) ready|=1u<<entry.first;
            Submitted(game.mUnknown48.c_str(),game.mUnknown64.c_str(),player,ready);
        };
        menu.multiplayer=trial.Multiplayer();
        menu.menu=&scene;
        menu.map=&catalog.Maps()[trial.Initial()];
        for (int j=0;j<Count;++j) {
            auto& item=items[j];
            item.name=controls[j];
            item.style.text="before";
            auto r=trial.Rect(j);
            item.rect={r[0],r[1],r[2],r[3]};
            item.visible=trial.Visible(j);
            if (trial.Has(j)) scene.AddLayer(item);
        }
    }
    void ListMaps() {
        menu.FillMapList();
        menu.FillMapList();
        for (auto& item:menu.mapList.items) Item(item.c_str());
    }
    void Display() { menu.DisplayMap(); }
    void Resize() { menu.Resize(); }
    void Cycle(bool next) { menu.CycleMap(next); }
    void Apply() { menu.ApplyMap(); }
    void Select(int index) { menu.SelectMap(index); }
    void Sync() { menu.SyncMap(); }
    void Locked() { menu.LockedMap(); }
    void Dump() {
        U mask=0;
        for (int j=0;j<Count;++j) if (items[j].visible) mask|=1u<<j;
        std::string values[]{items[Label].style.text,items[ControllerLabel].style.text,
                             items[Shot].style.textures[0],items[Positions].style.textures[0]};
        State(menu.map?menu.map->id.c_str():nullptr,menu.name.c_str(),mask,values);
        for (int j=First;j<First+4;++j) {
            auto r=items[j].rect;
            Rect(r.x0,r.y0,r.x1,r.y1);
        }
    }
};
} // namespace skirmishmapui
int main(int argc,char** argv) {
    skirmishmapui::Prepare();
    return skirmishmapui::Run<skirmishmapui::Native>(argc,argv);
}
