#include "rule_entities.h"
#include "../src/moho/DiskBootstrap.h"
#include "rulesdata_fixture.h"
#include "stock_simulation_native.h"
#include "stock_save_session.h"
#include "../src/moho/ResearchPanel.h"
#include "../src/moho/UnitCreate.h"
#include "../src/moho/Projectile.h"
#include "../src/moho/CUnitCommand.h"
#include <array>

namespace playsave {
using namespace Moho;
using stockskirmish::Require;
using stockskirmish::Script;
static const char* output=nullptr;
static bool alternate=false;
static bool pending=false;
static bool verify=false,baseline=false;

static void Steps(freshproduction::LocalClient& client,int n) {
    auto& sim=client.sim;
    for (int i=0;i<n;++i) {
        auto before=sim.mTick;
        client.Advance();
        Require(sim.mTick==before+1 && !lua_gettop(sim.mLua),"advancing local beat");
    }
}

static void Select(stockworld::Session& s,UserUnit& unit) {
    UserSelection selected;
    selected.try_emplace(&unit,&unit);
    s.orders.Select(selected,false);
    Require(s.driver.mSelection.Contains(unit.mId.value),"selected unit");
}

static UserUnit* Factory(stockworld::Session& s) {
    for (auto& item:s.receiver.Entries()) {
        auto* unit=dynamic_cast<UserUnit*>(item.second.object.get());
        if (unit && (unit->mId.value>>20)==0 && unit->mBlueprint->mBlueprintId=="uub0001"
            && !unit->mBeingBuilt && !unit->mDead) return unit;
    }
    return nullptr;
}

static void BuildFactory(stockworld::Session& s,UserUnit& commander) {
    Select(s,commander);
    Script(s.L,"mode.StartCommandMode('build',{name='uub0001'})");
    auto point=s.Aim({688,s.sim.mMap->SurfaceHeight(688,330),330});
    Require(s.input.Handle(s.event,point) && s.input.BuildDrag(),"begin factory");
    s.event.type=MET_ButtonRelease;
    s.event.modifiers=0;
    Require(s.input.Handle(s.event,point) && !s.input.BuildDrag(),"end factory");
    auto* command=commander.mQueue->Last();
    Require(command && command->Type()==UNITCOMMAND_BuildMobile,"factory prediction");
    for (int i=0;i<900 && !Factory(s);++i) Steps(s.client,1);
}

static unsigned CheckAI(Sim& sim) {
    auto* army=sim.mArmies.at(1);
    auto* brain=army->GetBrain();
    Require(brain && brain->mArmy==army && brain->mSim==&sim && brain->mSkirmish,"AI ownership");
    Script(sim.mLua,R"lua(
        assert(ArmyBrains[1]:GetCurrentUnits(categories.COMMAND)==1)
        assert(ArmyBrains[2]:GetCurrentUnits(categories.COMMAND)==1)
        assert(not ArmyBrains[2]:IsDefeated())
    )lua");
    unsigned count=0;
    for (auto& entry:sim.mEntities->Units()) if (entry.first>>20==1) ++count;
    return count;
}

// The factory's first product already exists on the player side while its
// production order is active. It inherits both named sets from its builder.
static unsigned CheckGroups(stockworld::Session& s,UserUnit& factory,bool restored) {
    auto* commander=s.receiver.FindUnit({0});
    UserUnit* product=nullptr;
    for (auto& [id,record]:s.receiver.Entries()) {
        auto* unit=dynamic_cast<UserUnit*>(record.object.get());
        if (!unit || unit->mDead || !unit->mBeingBuilt || unit->mBuilder.Get()!=&factory) continue;
        Require(!product && unit->mBlueprint && unit->mBlueprint->mBlueprintId=="uul0101",
                "factory product");
        product=unit;
    }
    Require(commander && commander->HasSelectionSet("primary") &&
            factory.HasSelectionSet("primary") && factory.HasSelectionSet("factories") &&
            product && product->HasSelectionSet("primary") && product->HasSelectionSet("factories"),
            "inherited named groups");
    if (restored) {
        Require(s.orders.Selected().empty(),"named sets are not an active selection");
        Require(product->Table().PushArgument(s.L).State(),"factory product binding");
        lua_setglobal(s.L,"factoryProduct");
        Script(s.L,R"lua(
            local groups=import('/lua/ui/game/selection.lua').selectionSets
            local product=factoryProduct
            factoryProduct=nil
            assert(groups and table.getn(groups.primary)==3 and table.getn(groups.factories)==2)
            assert(groups.primary[1]==commander and groups.primary[2]==factory and groups.primary[3]==product)
            assert(groups.factories[1]==factory and groups.factories[2]==product)
        )lua");
    }
    return product->mId.value;
}

static void FactoryState(stockworld::Session& s,UserUnit& factory,ResearchPanel& tree,const char* when) {
    auto& commands=factory.mQueue->Commands();
    auto* first=factory.mQueue->First();
    auto* last=factory.mQueue->Last();
    Require(!commands.empty() && first && last && !first->mPending &&
            first->Type()==UNITCOMMAND_BuildFactory,"active factory queue");
    std::string production;
    for (const auto& link:commands) {
        auto* cmd=link.Get();
        Require(cmd && !cmd->mPending && cmd->Type()==UNITCOMMAND_BuildFactory &&
                cmd->mConstant.mBlueprint,"production order");
        if (!std::strcmp(when,"read"))
            Require((unsigned(cmd->mConstant.mId)>>24)==0x80,"loaded simulation order");
        if (!production.empty()) production+=' ';
        production+=cmd->mConstant.mBlueprint->mBlueprintId;
    }
    auto id=tree.Id("ULB_REGENERATION");
    auto* shown=s.receiver.Player().Army(0)->FindResearch(id);
    auto* tech=s.sim.mArmies[0]->FindResearch(id);
    Require(tech && shown,"research definition");
    auto product=CheckGroups(s,factory,!std::strcmp(when,"read"));
    std::printf("%s tick %d factory %u building %u sequence %u orders %zu ids %d %d research %u %u %u %u flags %u AI %u products %s\n",
        when,s.sim.mTick,factory.mId.value,product,s.sim.mCommandSequence,commands.size(),
        first->mConstant.mId,last->mConstant.mId,id,tech->mLevel,shown->completed,shown->count,
        shown->flags,CheckAI(s.sim),production.c_str());
    Require(tech->mLevel==1 && shown->completed==1 && shown->count==1 && (shown->flags&2),
            "completed regeneration");
    Require(!tree.TryResearch(id),"repeated purchase");
}

static void Observe(Sim& sim,freshproduction::LocalClient& client,stocksave::Session& slot) {
    int first=sim.mTick;
    Require(!slot.Campaign() && !slot.Manager().mPresent,"skirmish save metadata");
    stockworld::Session s(sim,client);
    s.Prepare("factory={}");
    Require(!slot.Loaded() || (sim.mTick==first && s.receiver.tick==first && !client.beat),
            "initial restored frame");
    auto* commander=s.receiver.FindUnit({0});
    Require(commander && commander->mQueue,"commander");
    if (pending) {
        slot.Restore(s);
        ResearchPanel tree(s.L,s.orders);
        tree.Load();
        if (!slot.Loaded()) {
            Require(tree.TryResearch("ULB_REGENERATION"),"start regeneration");
            Require(tree.TryResearch("ULB_RADAR"),"enqueue radar");
            Steps(client,1);
        }
        auto* army=s.receiver.Player().Army(0);
        auto* active=army->FindResearch(tree.Id("ULB_REGENERATION"));
        auto* next=army->FindResearch(tree.Id("ULB_RADAR"));
        Require(active && next,"queued research definitions");
        auto live=[&]() {
            std::size_t count=0;
            for (const auto& link:army->mResearchQueue.Commands()) if (link.Get()) ++count;
            return count;
        };
        std::printf("research tick %d active %u/%u flags %u queued %u/%u flags %u count %zu spent %u available %d\n",
            sim.mTick,active->completed,active->count,active->flags,next->completed,
            next->count,next->flags,live(),army->mResearchSpent,tree.Available());
        Require((active->flags&1) && !active->completed && active->count==1,"started upgrade");
        Require(live()==2 && next->count==1 && !next->completed &&
                !tree.TryResearch("ULB_RADAR"),"waiting purchase");
        if (slot.Loaded()) {
            Steps(client,30);
            std::printf("settled tick %d levels %u %u count %zu spent %u\n",sim.mTick,
                active->completed,next->completed,live(),army->mResearchSpent);
            Require(active->completed==1 && next->completed==1 &&
                    !live() && !army->mResearchQueue.First() && !army->mResearchQueue.Last() &&
                    sim.mArmies[0]->mResearchQueue->Commands().empty() && !army->mResearchSpent,"settled research");
        }
    } else if (alternate) {
        Require(commander->mBlueprint->mBlueprintId=="ucl0001","alternate commander");
        slot.Restore(s);
        Script(sim.mLua,"assert(string.lower(ScenarioInfo.map)=='/maps/sc2_mp_002/sc2_mp_002.scmap')");
        if (slot.Loaded()) {
            Require(commander->mSelectionSets.count("primary"),"alternate selection");
            Steps(client,20);
        } else commander->AddSelectionSet("primary");
        std::printf("alternate tick %d AI %u\n",sim.mTick,CheckAI(sim));
    } else {
        if (!slot.Loaded()) BuildFactory(s,*commander);
        auto* factory=Factory(s);
        Require(factory && factory->mQueue,"completed factory");
        s.Attach(*factory,"factory");
        slot.Restore(s);
        ResearchPanel tree(s.L,s.orders);
        tree.Load();
        if (!slot.Loaded()) {
            commander->AddSelectionSet("primary");
            factory->AddSelectionSet("primary");
            factory->AddSelectionSet("factories");
            Select(s,*factory);
            Script(s.L,"IssueBlueprintCommand('BuildFactory','uul0101',5,false)");
            Require(tree.TryResearch("ULB_REGENERATION"),"buy regeneration");
            Steps(client,12);
            FactoryState(s,*factory,tree,"write");
        }
        if (slot.Loaded() || baseline) {
            if (slot.Loaded()) FactoryState(s,*factory,tree,"read");
            auto* queue=factory->mQueue.get();
            unsigned previous=queue->Last()->mConstant.mId;
            if (!verify) {
                Select(s,*factory);
                Script(s.L,"IssueBlueprintCommand('BuildFactory','uul0002',1,false)");
                auto* order=queue->Last();
                Require(order && order->mPending && (previous>>24)==(baseline?0:0x80) &&
                        unsigned(order->mConstant.mId)>>24==s.db.mSource &&
                        unsigned(order->mConstant.mId)!=previous,"fresh production ID");
                auto id=unsigned(order->mConstant.mId);
                Require(tree.TryResearch("ULB_RADAR"),"buy radar after reload");
                Steps(client,15);
                Require(s.db.Find(id)==order && !order->mPending && s.db.Find(previous),
                        "restored and new commands confirmed");
                std::printf("resumed command %u prior %u\n",id,previous);
                FactoryState(s,*factory,tree,"append");
            }
            auto radar=tree.Id("ULB_RADAR");
            Require(sim.mArmies[0]->FindResearch(radar)->mLevel==1 &&
                    s.receiver.Player().Army(0)->FindResearch(radar)->completed==1,"radar confirmed");
            if (verify || baseline) {
                auto goal=commander->mPosition;
                std::printf("origin %.2f %.2f factory %.2f %.2f\n",goal.x,goal.z,factory->mPosition.x,factory->mPosition.z);
                goal.x+=8;
                SUnitCommand move(UNITCOMMAND_Move);
                move.mTarget={STITARGET_Position,{0xf0000000u},goal};
                Select(s,*commander);
                auto selected=s.orders.Selected();
                s.orders.Issue(selected,move,true,false);
                Require(commander->mQueue->Last() && commander->mQueue->Last()->mPending,"new move prediction");
                for (int n=0;n<6;++n) {
                    Steps(client,30);
                    std::printf("at %d commander %.2f %.2f orders %zu AI %u\n",sim.mTick,
                                commander->mPosition.x,commander->mPosition.z,commander->mQueue->Commands().size(),CheckAI(sim));
                }
                auto pos=commander->mPosition;
                unsigned tanks=0;
                for (auto& [id,r]:s.receiver.Entries()) {
                    auto* unit=dynamic_cast<UserUnit*>(r.object.get());
                    if (unit && (id>>20)==0 && !unit->mBeingBuilt &&
                        unit->mBlueprint->mBlueprintId=="uul0101") ++tanks;
                }
                std::printf("continued tick %d tanks %u AI %u\n",sim.mTick,tanks,CheckAI(sim));
                std::printf("distance %.7f\n",std::hypot(goal.x-pos.x,goal.z-pos.z));
                Require(!commander->mQueue->First() && std::hypot(goal.x-pos.x,goal.z-pos.z)<.5f,
                        "move reached destination");
                Require(tanks>0,"factory resumed");
            }
        }
    }
    if (output) {
        if (std::filesystem::exists("unrelated.sav"))
            Require(!slot.Save("unrelated.sav",s),"unrelated file replaced");
        if (!slot.Save(output,s)) throw std::runtime_error(slot.LastError());
        Require(!slot.Save(output,s),"overwrite existing save");
        for (const char* invalid:{"",".sav","bad","..\\escape.sav","X:bad.sav","NUL.sav","COM1.sav","file.sav.NEW"})
            Require(!slot.Save(invalid,s),"invalid save name accepted");
    }
    std::printf("complete tick %d stack %d\n",sim.mTick,lua_gettop(sim.mLua));
}
} // namespace playsave

int main(int argc,char** argv) {
    using namespace Moho;
    if (argc!=5) return 2;
    std::setvbuf(stdout,nullptr,_IONBF,0);
    try {
        const char* input=std::strcmp(argv[3],"-")?argv[3]:nullptr;
        playsave::output=std::strcmp(argv[4],"-")?argv[4]:nullptr;
        playsave::pending=!std::strcmp(argv[2],"pending");
        const bool cycle=!std::strcmp(argv[2],"cycle");
        playsave::alternate=cycle || !std::strcmp(argv[2],"alternate");
        playsave::baseline=!std::strcmp(argv[2],"baseline");
        playsave::verify=!std::strcmp(argv[2],"verify");
        stockskirmish::Match choice;
        choice.id="SC2_MP_002";
        choice.sides[0].faction=2;
        choice.sides[1].faction=1;
        UserUnit::RegisterReflection();
        const auto instances=[] {
            return std::array<long long,8>{Entity::InstanceCount(),ActiveUnitInstances(),
                ActivePropInstances(),Projectile::InstanceCount(),CDecalHandle::InstanceCount(),
                CUnitCommand::InstanceCount(),CAiBrain::InstanceCount(),CScriptObject::InstanceCount()};
        };
        auto before=instances();
        auto released=[&] {
            auto after=instances();
            for (unsigned i=0;i<after.size();++i) if (before[i]!=after[i])
                std::printf("outstanding instance %u before %lld after %lld\n",i,before[i],after[i]);
            playsave::Require(before==after,"session lifetime");
        };
        if (cycle) {
            if (input || !playsave::output) return 2;
            int result=stocksave::Run(true,playsave::Observe,argv[1],nullptr,nullptr,nullptr,&choice);
            if (result!=0) return result;
            released();
            input=playsave::output;
            playsave::output=nullptr;
        }
        int result=stocksave::Run(true,playsave::Observe,argv[1],nullptr,nullptr,input,
                                  !input && playsave::alternate?&choice:nullptr);
        released();
        return result;
    } catch (const std::exception& e) {
        std::fprintf(stderr,"playsave failed at %s\n",e.what());
        return 1;
    }
}
