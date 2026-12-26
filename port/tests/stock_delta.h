#pragma once
#include "stock_campaign_orders.h"
#include <cstdio>
namespace stockdelta {
using namespace Moho;
using stockskirmish::Require;
using stockskirmish::Script;
using stockcampaign::Read;

struct Operation : stockcampaign::CampaignOrders {
    explicit Operation(stocktutorial::Orders& controls):CampaignOrders{controls,"delta"} {}
    bool Goal(const char* title,const char* status,const char* progress=nullptr) const {
        for (const auto& item:view.objectives.items)
            if (item && item->title.find(title)==0)
                return item->complete==status && (!progress || item->progress==progress);
        return false;
    }
    int ships=0;
    int launched=0;
    int blockHealth=0;
    int assigned=0;
    int destroyed=0;
    int openingTick=0;
    // Observe the script's six disjoint groups as they reach the
    // playable side of the northern boundary. Only live ships count.
    void Observe() {
        if (view.sim.mTick%10!=0 && ships!=35) return;
        if (ships<36) {
            auto status=Read(S,R"lua(
                local i=ScenarioInfo
                local total=0 local k=1 local mask=0 local weight=1
                for _,n in ipairs({3,5,4,5,9,10}) do
                    local entered=false
                    for a=1,n do
                        local u=i.EnemyArmada[k]
                        if u:IsDead() then total=total+1
                        elseif u:GetPosition()[3]>=164 then entered=true end
                        k=k+1
                    end
                    if entered then mask=mask+weight end
                    weight=weight*2
                end
                local hp=i.Block03:IsDead() and 0 or i.Block03:GetHealth()
                return string.format('%d %d %d',total,mask,hp)
            )lua");
            int total=0,mask=0;
            Require(std::sscanf(status.c_str(),"%d %d %d",&total,&mask,&blockHealth)==3 &&
                    total>=ships && total<=36,"delta armada status");
            constexpr int delay[]={60,240,390,540,690,870};
            for (int i=0;i<6;++i) {
                if ((launched&(1<<i)) || !(mask&(1<<i))) continue;
                Require(view.sim.mTick>=openingTick+delay[i]*10,"delta early attack wave");
                launched|=1<<i;
                std::printf("delta wave %d entered tick %d\n",i+1,view.sim.mTick);
            }
            constexpr int cumulative[]={3,8,12,17,26,36};
            for (int count:cumulative) if (ships<count && total>=count)
                std::printf("delta fleet cleared %d/36 blockade %d tick %d\n",count,blockHealth,view.sim.mTick);
            ships=total;
        }
        if (!assigned && Goal("<LOC SCENARIO_0229>","incomplete","(0/1)")) {
            assigned=view.sim.mTick;
            Require(assigned>=openingTick+5850,"delta Soul Ripper timer");
            Script(S,"assert(ScenarioInfo.S1_obj10.Active and not ScenarioInfo.SoulRipper:IsDead())");
            std::printf("delta Soul Ripper assigned tick %d\n",assigned);
        }
        if (!destroyed && Goal("<LOC SCENARIO_0229>","complete","(1/1)")) {
            destroyed=view.sim.mTick;
            Require(assigned>0 && destroyed>assigned,"delta Soul Ripper assignment order");
            Script(S,"assert(ScenarioInfo.S1_obj10.Complete and ScenarioInfo.SoulRipper:IsDead())");
            std::printf("delta Ripped to Shreds tick %d\n",destroyed);
        }
    }
    bool Extractor(const char* marker) {
        auto p=Deposit(marker);
        for (auto* u:actions.Own("uib0701"))
            if (!u->mBeingBuilt && std::hypot(p.x-u->mPosition.x,p.z-u->mPosition.z)<.1f) return true;
        return false;
    }
    void Opening() {
        MauiEvent mouse;
        mouse.type=MET_MouseEnter;
        mouse.x=640;
        mouse.y=360;
        actions.viewport.HandleEvent(mouse);
        actions.Wait(12);
        auto area=actions.Camera().playable;
        auto p=actions.commander.mPosition;
        Require(area.x0==272 && area.y0==164 && area.x1==732 && area.y1==684 &&
                std::abs(p.x-433)<1.f && std::abs(p.z-601)<1.f,"delta commander arrival");
        Require(Goal("<LOC SCENARIO_0227>","incomplete","") &&
                Ready("uil0001")==1 && Ready("uil0002")==4 && Ready("uil0101")==8 &&
                Ready("uil0104")==12 && Ready("uil0105")==4 && Ready("uia0901")==1 &&
                !Ready("uib0002") && !Ready("uib0801"),"delta opening forces");
        Script(S,R"lua(
            local i=ScenarioInfo
            assert(i.Options.Difficulty==2 and i.PartNumber==1 and i.M1_obj10.Active and not i.S3_obj10 and not i.S1_obj10)
            assert(i.Block03:GetBlueprint().Defense.MaxHealth==10000 and i.Block03:GetHealthPercent()==15)
            assert(i.Block03:GetMaxHealth()==150000 and i.Block03:GetHealth()==150000)
            assert(not i.Block01:IsDead() and not i.Block02:IsDead() and not i.Block04:IsDead())
            assert(i.SoulRipper:GetUnitId()=='ucx0112' and i.SoulRipper:GetMaxHealth()==8200 and i.SoulRipper:GetHealth()==8200)
            assert(table.getn(i.EnemyArmada)==36 and table.getn(i.CapturableUnits)==34)
            local pos=1
            for _,wave in ipairs({{2,1,0},{4,1,0},{2,2,0},{3,1,1},{5,3,1},{6,3,1}}) do
                for j,id in ipairs({'ucs0103','ucs0105','ucs0901'}) do
                    for k=1,wave[j] do
                        local u=i.EnemyArmada[pos]
                        assert(not u:IsDead() and u:GetUnitId()==id)
                        pos=pos+1
                    end
                end
            end
            assert(pos==37)
        )lua");
        std::puts("delta Sink or Swim, six waves with 22 destroyers, 11 battleships and three carriers");
    }
    void StartBuild(UserUnit& owner,const char* id,gpg::Vector3 target) {
        actions.Select(owner);
        production.Place(owner,id,target);
        actions.Wait(2);
    }
    void Capture(UserUnit& owner,const char* marker) {
        auto point=Deposit(marker);
        auto& viewport=actions.viewport;
        Focus(owner.mPosition);
        actions.Select(owner);
        actions.Wheel(-2);
        auto pixel=actions.Aim(point);
        // The shipped key map binds C to StartCommandMode order RULEUCC_Capture.
        auto& keys=UIKeyMap::Get();
        keys.Clear();
        view.keyboard.Bind(view.L);
        Require(keys.Initialize(view.L) && keys.Parse("C")=='C',"delta key map");
        MauiKeyEvent key{MET_Char,KeycodeMSWToMaui('C'),'C',false,false,false};
        keys.HandleKey(key,0);
        keys.Clear();
        Require(GetUserCommandMode(view.L).name=="order","delta capture hotkey");
        viewport.cursor.viewDistance=actions.Camera().Distance();
        MauiEvent mouse;
        mouse.x=std::lround(pixel.x);
        mouse.y=std::lround(pixel.y);
        mouse.type=MET_MouseMotion;
        viewport.HandleEvent(mouse);
        mouse.type=MET_ButtonPress;
        mouse.keyCode=1;
        mouse.modifiers=8;
        Require(viewport.HandleEvent(mouse) && viewport.cursor.current.target.Get() &&
                viewport.input.primary.event.action==RULEUCC_Capture,"delta capture target");
        mouse.type=MET_ButtonRelease;
        mouse.modifiers=0;
        viewport.HandleEvent(mouse);
        actions.step();
        auto* order=owner.mQueue->First();
        Require(order && order->Type()==UNITCOMMAND_Capture,"delta capture queue");
        std::printf("delta engineer %u capture %s tick %d\n",owner.mId.value,marker,view.sim.mTick);
    }
    void Advance(const char* id,float x,float z) {
        UserUnit* candidate=nullptr;
        for (auto* u:actions.Own(id)) if (!u->mBeingBuilt && !u->mDead && u->mPosition.z>533) {
            candidate=u;
            break;
        }
        if (!candidate) return;
        Focus(candidate->mPosition);
        for (auto* u:actions.Own(id)) {
            if (u->mBeingBuilt || u->mDead || u->mPosition.z<=533) continue;
            auto pixel=actions.Camera().Project(u->mPosition);
            if (pixel.x<=205 || pixel.x>=1075 || pixel.y<=150 || pixel.y>=570 || Hover(pixel).target.Get()!=u) continue;
            actions.Select(*u,true);
            std::printf("delta reinforcements %s %zu tick %d\n",id,view.orders.Selected().size(),view.sim.mTick);
            actions.Wheel(-3);
            MoveSelected(id,x,z);
            return;
        }
    }
    void Support() {
        // Intercept the Soul Ripper on the approach. The default rally
        // can leave mobile AA south of the blockade when the lane fills.
        if (launched>=3 && !destroyed) Advance("uil0105",474,475);
        else Advance("uil0105",480,490);
        Advance("uil0101",486,492);
        Advance("uil0104",476,495);
    }
    void Train(UserUnit& factory,bool defense) {
        Focus(factory.mPosition);
        actions.Select(factory);
        actions.Wheel(-3);
        MoveSelected("rally",defense?479:486,defense?494:489);
        actions.Wait(3);
        for (int i=0;i<12;++i) {
            production.Queue(factory,defense?"uil0105":"uil0101");
            production.Queue(factory,defense?"uil0104":"uil0101");
            production.Queue(factory,defense?"uil0105":"uil0104");
            production.Queue(factory,defense?"uil0104":"uil0101");
        }
        std::printf("delta production %s factory %u tick %d\n",defense?"defense":"offense",factory.mId.value,view.sim.mTick);
    }
    void Defend(bool full,stocktutorial::Completion& completion,const stocktutorial::Click& click) {
        Focus(actions.commander.mPosition);
        auto builders=actions.Own("uil0002");
        Require(builders.size()==4,"delta engineers");
        StartBuild(actions.commander,"uib0801",{430,0,586});
        StartBuild(*builders[0],"uib0701",Deposit("Mass 05"));
        StartBuild(*builders[3],"uib0701",Deposit("Mass 01"));
        StartBuild(*builders[2],"uib0702",{450,0,606});
        Deploy("uil0104",478,496);
        Deploy("uil0101",488,492);
        Deploy("uil0105",480,501);
        Capture(*builders[1],"Mass 07");
        for (int n=0;n<200 && !Ready("uib0801");++n) actions.Wait(5);
        Focus(actions.commander.mPosition);
        StartBuild(actions.commander,"uib0001",{432,0,574});
        for (int n=0;n<200 && !Ready("uib0001");++n) actions.Wait(5);
        Require(Ready("uib0001")==1 && Ready("uib0801")==1 && Ready("uib0702")==1 &&
                Extractor("Mass 01") && Extractor("Mass 05"),"delta economy");
        Require(Goal("<LOC SCENARIO_0231>","incomplete","(0/1)"),"delta research objective");
        auto objective=Read(S,"return table.concat(ScenarioInfo.ResearchData.ObjectiveUnlock,',')");
        Require(objective=="ILU_WILFINDJA","delta research technology");
        Buy("ILB_RANGE",2);
        Buy("ILB_BUILDCOST",1);
        auto* ground=actions.Own("uib0001").front();
        Train(*ground,false);
        Buy("ILB_DAMAGE",4);
        Require(Ready("uil0104")>0,"delta Fistoosh attack group");
        Focus(actions.Own("uil0104").front()->mPosition);
        SelectGroup("uil0104");
        actions.Wheel(-4);
        Require(AttackContact("ucs0105",1,330,510,5),"delta opening battleship contact");
        Require(Extractor("Mass 07"),"delta first civilian capture");
        Capture(*builders[1],"Mass 04");
        for (int n=0;n<1000 && (ships<3 || !Extractor("Mass 04"));++n) actions.step();
        Require(launched==1 && ships==3 && blockHealth>0 && Goal("<LOC SCENARIO_0227>","incomplete") &&
                Ready("uib0701")==4 && Extractor("Mass 04"),"delta first wave and civilian captures");
        Script(S,R"lua(
            local i=ScenarioInfo
            assert(i.M1_obj10.Active and i.S3_obj10.Active and not i.S1_obj10)
            for k,u in ipairs(i.EnemyArmada) do assert(u:IsDead()==(k<=3)) end
        )lua");
        std::printf("delta two civilian extractors captured tick %d\n",view.sim.mTick);
        if (!full) return;
        // Give the first factory time to replenish the forward group before
        // placing the second one between the first two waves.
        if (view.sim.mTick<2480) actions.Wait(2480-view.sim.mTick);
        Focus(actions.commander.mPosition);
        StartBuild(actions.commander,"uib0001",{408,0,578});
        for (int n=0;n<200 && Ready("uib0001")<2;++n) actions.Wait(5);
        Require(Ready("uib0001")==2,"delta second factory");
        for (auto* f:actions.Own("uib0001")) if (!f->mBeingBuilt && f!=ground) Train(*f,true);
        Support();
        Buy("ILU_WILFINDJA",7);
        Support();
        Require(Goal("<LOC SCENARIO_0231>","complete","(1/1)"),"delta Wilfindja research goal");
        Buy("ILB_TRAINING1",3);
        for (int j=0;j<30 && !completion.host.dialog.IsOpen();++j) {
            if (j%3==0 && Goal("<LOC SCENARIO_0227>","incomplete")) Support();
            actions.Wait(180);
        }
        Confirm(completion,click);
    }
    void Confirm(stocktutorial::Completion& completion,const stocktutorial::Click& click) {
        auto& host=completion.host;
        for (int n=0;n<2400 && !host.dialog.IsOpen();++n) actions.step();
        Script(S,R"lua(
            local i=ScenarioInfo
            assert(i.OpEnded and i.OpVictorious and not i.PLAYER_CDR:IsDead())
            assert(i.M1_obj10.Complete and i.S1_obj10.Complete and i.S3_obj10.Complete and i.SoulRipper:IsDead())
            for _,u in i.EnemyArmada do assert(u:IsDead()) end
        )lua");
        Require(ships==36 && launched==63 && assigned && destroyed,"delta six waves and Soul Ripper");
        // I01 changes the barge's max health to 150000. Unit.lua's
        // GetHealthPercent still divides by the blueprint's original 10000.
        // CheckBlockHealth uses this value for the Blockhead callback.
        auto barge=Read(S,R"lua(
            local b=ScenarioInfo.Block03
            assert(not b:IsDead())
            local value=b:GetHealthPercent()
            local bonus=import('/maps/SC2_CA_I01/SC2_CA_I01_script.lua').CheckBlockHealth()
            assert(math.abs(value-b:GetHealth()/b:GetBlueprint().Defense.MaxHealth)<0.0001)
            assert(bonus==(value>0.75) and bonus and ScenarioInfo.H1_obj10.Complete)
            return string.format('%d/%d stock ratio %.4f',b:GetHealth(),b:GetMaxHealth(),value)
        )lua");
        std::printf("delta Blockhead %s\n",barge.c_str());
        auto count=view.objectives.items.size();
        Require(count==4 && Goal("<LOC SCENARIO_0227>","complete") &&
                Goal("<LOC SCENARIO_0229>","complete") && Goal("<LOC SCENARIO_0231>","complete","(1/1)") &&
                Goal("<LOC SCENARIO_0233>","complete"),"delta operation goals");
        auto total=Read(view.L,R"lua(
            local x=playerSync.operation
            local progress=import('/lua/user/prefs.lua').GetFromCurrentProfile('campaign')
            local y=progress.Illuminate.SC2_CA_I01
            assert(x.success and x.campaignID=='Illuminate' and x.opKey=='SC2_CA_I01' and x.difficulty==2)
            assert(x.allPrimary and x.allSecondary and y.success and y.allPrimary and y.allSecondary)
            assert(y[2].allPrimary and y[2].allSecondary and y[2].ScoreSummary)
            assert(progress.UEF.SC2_CA_U06.allPrimary)
            assert(not progress.Illuminate.SC2_CA_I02 or not progress.Illuminate.SC2_CA_I02.allPrimary)
            assert(table.getsize(x.completedObjectives)==table.getsize(y.completedObjectives))
            for _,title in x.completedObjectives do assert(table.find(y.completedObjectives,title)) end
            return tostring(table.getsize(y.completedObjectives))
        )lua");
        Require(total==std::to_string(count),"delta profile objectives");
        Require(host.dialog.IsOpen() && host.dialog.Current(),"delta victory dialog");
        auto* text=host.dialog.Current()->Find("t_dialog");
        Require(text && text->style.text=="Operation completed","delta victory message");
        click(*host.dialog.Current(),"b_1_1");
        auto& summary=completion.results.summary;
        Require(summary.active && summary.scene && summary.operation=="SC2_CA_I01","delta victory summary");
        auto* win=summary.scene->Find("op_completed");
        auto* loss=summary.scene->Find("op_failed");
        Require(win && win->visible && loss && !loss->visible,"delta victory indicators");
        for (int i=1;i<=6;++i) {
            auto id=std::to_string(i);
            auto* row=summary.scene->Find(("g_obj_"+id).c_str());
            auto* indicator=summary.scene->Find(("obj_"+id+"_check").c_str());
            bool reached=unsigned(i)<=count;
            Require(row && row->visible==reached && (!reached || (indicator && indicator->visible)),"delta summary rows");
        }
        std::string next;
        Require(summary.NextOperation(next) && next=="SC2_CA_I02","delta next operation");
        click(*summary.scene,"btn_nextop");
        stockplay::SessionChange change;
        Require(completion.results.Change(change) && change.kind==stockplay::SessionChange::Kind::Campaign &&
                change.file==next && !change.skipNIS && !host.prefs.HasFile(),"delta next operation request");
        std::printf("delta summary %zu completed goals requested %s\n",count,next.c_str());
        completion.results.Shutdown();
        auto& catalog=host.catalog;
        catalog.Activate(true);
        Require(catalog.menu && catalog.menu->visible,"delta return catalog");
        auto* cybran=catalog.menu->Find("campaign_cybran");
        Require(cybran && !cybran->enabled && !catalog.completed.count("SC2_CA_C01") &&
                !catalog.completed.count("SC2_CA_I03") && catalog.completed.count("SC2_CA_I02"),"delta catalog progression");
        host.Click(*catalog.menu,"SelectFaction","Illuminate");
        if (catalog.operation=="SC2_CA_I01") host.Click(*catalog.menu,"ButtonSelectNextOp");
        auto* available=catalog.menu->Find("progress_sc2_ca_i02");
        Require(catalog.operation=="SC2_CA_I02" && available && available->enabled,"delta I02 availability");
        catalog.Shutdown();
        std::printf("delta victory SC2_CA_I01 goals %zu unlocked SC2_CA_I02 tick %d\n",count,view.sim.mTick);
    }
    void Defeat(stocktutorial::Completion& completion,const stocktutorial::Click& click) {
        auto& host=completion.host;
        bool broken=false;
        bool damaged=false;
        bool crossed=false;
        bool secondary=false;
        for (int n=0;n<8000 && !host.dialog.IsOpen();++n) {
            actions.step();
            if (!secondary && Goal("<LOC SCENARIO_0231>","incomplete","(0/1)")) secondary=true;
            if (!broken && n%5==0) {
                auto condition=Read(S,R"lua(
                    local i=ScenarioInfo
                    if i.Block03:IsDead() then
                        if i.Block01:IsDead() and i.Block02:IsDead() and i.Block04:IsDead() then return 'broken' end
                    elseif i.Block03:GetHealth()<=i.Block03:GetMaxHealth()*0.5 then return 'damaged' end
                    return 'pending'
                )lua");
                if (!damaged && condition=="damaged") {
                    damaged=true;
                    std::printf("delta blockade below half tick %d\n",view.sim.mTick);
                }
                if (condition=="broken") {
                    broken=true;
                    std::printf("delta four barges destroyed tick %d\n",view.sim.mTick);
                }
            }
            if (!broken || crossed) continue;
            auto gate=Read(S,R"lua(
                local area=import('/lua/sim/ScenarioUtilities.lua').AreaToRect('AREA_DEFEAT_TRIGGER')
                for _,u in (GetUnitsInRect(area) or {}) do
                    if EntityCategoryContains(categories.CYBRAN * categories.NAVAL,u) and u:GetArmy()==ArmyBrains[2]:GetArmyIndex() then
                        local p=u:GetPosition()
                        return string.format('%s at %.2f %.2f',u:GetUnitId(),p[1],p[3])
                    end
                end
                return ''
            )lua");
            if (!gate.empty()) {
                crossed=true;
                std::printf("delta gate %s tick %d\n",gate.c_str(),view.sim.mTick);
            }
        }
        Require(secondary && damaged && broken && crossed && Ready("uil0001")==1 &&
                host.dialog.IsOpen() && host.dialog.Current(),"delta naval defeat");
        Script(S,R"lua(
            local i=ScenarioInfo
            assert(i.OpEnded and not i.OpVictorious and not i.PLAYER_CDR:IsDead())
        )lua");
        Script(view.L,R"lua(
            local x=playerSync.operation
            local progress=import('/lua/user/prefs.lua').GetFromCurrentProfile('campaign')
            local y=progress.Illuminate.SC2_CA_I01
            assert(x and not x.success and x.opKey=='SC2_CA_I01' and x.difficulty==2)
            assert(not x.allPrimary and not y.success and not y.allPrimary)
            assert(not y[2].allPrimary and y[2].ScoreSummary)
            assert(not progress.Illuminate or not progress.Illuminate.SC2_CA_I02 or not progress.Illuminate.SC2_CA_I02.allPrimary)
        )lua");
        auto* text=host.dialog.Current()->Find("t_dialog");
        Require(text && text->style.text=="Operation failed","delta loss dialog");
        click(*host.dialog.Current(),"b_1_1");
        auto& summary=completion.results.summary;
        Require(summary.active && summary.scene && summary.operation=="SC2_CA_I01","delta loss summary");
        auto* fail=summary.scene->Find("op_failed");
        auto* win=summary.scene->Find("op_completed");
        auto* next=summary.scene->Find("btn_nextop");
        std::string mission;
        Require(fail && fail->visible && win && !win->visible && next && !next->visible &&
                !summary.NextOperation(mission),"delta loss indicators");
        std::string restart;
        for (auto* item:summary.scene->Layers()) {
            if (!item || !item->visible || !item->enabled) continue;
            for (const auto& event:item->events)
                for (const auto& action:event.second)
                    if (action.name=="RestartOp") restart=item->name;
        }
        Require(!restart.empty(),"delta restart control");
        click(*summary.scene,restart.c_str());
        stockplay::SessionChange change;
        Require(completion.results.Change(change) && change.kind==stockplay::SessionChange::Kind::Restart,
                "delta restart request");
        std::printf("delta loss I02 unavailable restart %s tick %d\n",restart.c_str(),view.sim.mTick);
        completion.results.Shutdown();
        auto& catalog=host.catalog;
        catalog.Activate(true);
        Require(catalog.menu && catalog.menu->visible && !catalog.completed.count("SC2_CA_I02"),"delta locked next operation");
        auto* illuminate=catalog.menu->Find("campaign_illuminate");
        Require(illuminate && illuminate->enabled && catalog.completed.count("SC2_CA_I01"),"delta Illuminate remains available");
        catalog.Shutdown();
    }
};
} // namespace stockdelta
