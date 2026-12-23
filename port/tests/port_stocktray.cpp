#include "stock_frame_view.h"
#include "../src/moho/ConstructionBar.h"
#include "../src/moho/SelectionBar.h"
#include "../src/moho/UISceneDraw.h"
#include "../src/moho/UnitOverlay.h"

namespace stocktray {
using namespace terrainframe;
using stockframe::View;
gal::DeviceD3D9* renderer=nullptr;
CD3DDeviceResources* device=nullptr;
const char* output=nullptr;

void Observe(Sim& sim,freshproduction::LocalClient& client) {
    stockworld::Session s(sim,client);
    s.Prepare("factory={} eng1={} eng2={} shuttle={}");
    auto* commander=s.receiver.FindUnit({0});
    const auto position=commander->mPosition;
    View v(s,*renderer,*device);
    v.Focus(position.x,position.z,80);
    v.Prepare();
    draw::UnitOverlay overlay(v.library);
    ui::ScenePainter painter(*device);
    ui::Scene scene;
    ui::ConstructionBar bar;
    using Kind=ui::ConstructionBar::Kind;
    if (!painter.Initialize(s.L) || !painter.Load(scene,s.L,"construction",width,height))
        throw std::runtime_error(painter.Error());
    auto update=[&]() {
        if (!bar.Update(scene,painter,s.orders,&s.receiver,&s.services)) throw std::runtime_error(painter.Error());
        std::printf("Tick %d visible %d tab %u builder %u",sim.mTick,scene.visible,
                    bar.SelectedTab(),bar.BuilderId());
        for (const auto& a:bar.Slots()) if (a.blueprint)
            std::printf(" %s",a.blueprint->mBlueprintId.c_str());
        std::puts("");
    };
    auto paint=[&](ui::Scene& active,const char* file) {
        v.Draw(&v.scene);
        auto base=Readback(*renderer,v.target.Color(),nullptr);
        gal::OutputContext context;
        gal::Viewport saved;
        renderer->GetOutput(context);
        renderer->GetViewport(saved);
        renderer->BeginScene();
        renderer->SetOutput({v.target.Color(),nullptr,~0u,~0u});
        renderer->SetViewport({0,0,width,height,0,1});
        bool ok=painter.Draw(overlay.Primitives(),active,{int(width),int(height),nullptr,nullptr,{}});
        renderer->EndScene();
        renderer->SetOutput(context);
        renderer->SetViewport(saved);
        if (!ok) throw std::runtime_error(painter.Error());
        auto image=Readback(*renderer,v.target.Color(),file);
        unsigned changed=0;
        for (unsigned i=0;i<image.size();++i) changed+=image[i]!=base[i];
        std::printf("Panel pixels %u\n",changed);
        Require(changed>15000,"missing PC tray pixels");
        return image;
    };
    auto render=[&](const char* file=nullptr) { return paint(scene,file); };
    auto pick=[&](const ui::ConstructionBar::Action& action) {
        auto& r=action.control->rect;
        auto hit=bar.Hit((r.x0+r.x1)/2,(r.y0+r.y1)/2);
        Require(hit.kind==action.kind && action.index==hit.index &&
                hit.blueprint==action.blueprint && hit.commandId==action.commandId,
                "action at slot center");
        return hit;
    };
    auto find=[&](const char* bp) {
        for (const auto& slot:bar.Slots())
            if (slot.blueprint && slot.blueprint->mBlueprintId==bp) return pick(slot);
        throw std::runtime_error(std::string("missing ")+bp);
    };
    update();
    Require(!scene.visible,"initial selection");
    s.Select(*commander);
    update();
    Require(bar.Hit(925,588).kind==Kind::PauseConstruction &&
            bar.Hit(879,583).kind==Kind::None,"engineer controls");
    auto factory=find("uub0001");
    auto before=render(output);
    Require(bar.Hit(590,638).kind==Kind::ConstructionTabSelect && bar.PickTab(2),"advanced tab");
    update();
    Require(before!=render(),"advanced tray");
    Require(bar.PickTab(3),"experimental tab");
    update();
    Require(bar.PickTab(1) && !bar.PickTab(4),"restore basic tab");
    update();
    Require(before==render(),"stable basic tray");
    std::string start="mode.StartCommandMode('build',{name='"+factory.blueprint->mBlueprintId+"'})";
    stockskirmish::Script(s.L,start.c_str());
    auto point=s.Aim({688,sim.mMap->SurfaceHeight(688,330),330});
    Require(s.input.Handle(s.event,point) && s.input.BuildDrag(),"begin land factory");
    s.event.type=MET_ButtonRelease;s.event.modifiers=0;
    Require(s.input.Handle(s.event,point) && !s.input.BuildDrag(),"finish land factory");
    auto* order=commander->mQueue->Last();
    Require(order && order->mConstant.mBlueprint==factory.blueprint &&
            order->Type()==UNITCOMMAND_BuildMobile,"factory prediction");
    update();
    Require(bar.Queue()[0].blueprint==factory.blueprint,"mobile queue");
    pick(bar.Queue()[0]);

    UserUnit* owner=nullptr;
    for (int i=0;i<980 && !owner;++i) {
        client.Advance();
        for (auto& [id,e]:sim.mEntities->Units()) {
            auto* u=e->AsUnit();
            if (u && (id>>20)==0 && u->GetUnitBlueprint()==factory.blueprint && !u->IsBeingBuilt())
                owner=s.receiver.FindUnit({id});
        }
    }
    Require(owner && owner->mQueue,"completed factory");
    s.Attach(*owner,"factory");
    v.Focus(owner->mPosition.x,owner->mPosition.z,60);
    v.Prepare();
    s.Select(*owner);
    update();
    auto tank=find("uul0101");
    Require(!bar.PickTab(3) && bar.PickTab(2),"factory tabs");
    update();
    Require(bar.PickTab(1),"production tab");
    update();
    auto bare=render();
    std::string build="IssueBlueprintCommand('BuildFactory','"+tank.blueprint->mBlueprintId+"',3,false)";
    stockskirmish::Script(s.L,build.c_str());
    auto* last=owner->mQueue->Last();
    Require(last && last->mConstant.mBlueprint==tank.blueprint && last->mPending,"local queue");
    update();
    auto a=bar.Queue()[0];
    Require(a.blueprint==tank.blueprint && bar.Queue()[1].kind==Kind::None &&
            a.commandId==last->mConstant.mId,"grouped production id");
    pick(a);
    auto* count=scene.Find("buildqueue_count1");
    std::printf("Factory queue %d count %s\n",a.commandId,count->style.text.c_str());
    Require(count->style.text=="3","predicted queue count");
    auto queued=render(output);
    Require(queued!=bare && queued==render(),"production tray pixels");
    Require(bar.Hit(879,583).kind==Kind::RepeatQueue &&
            bar.Hit(925,588).kind==Kind::PauseConstruction,"queue controls");
    for (int i=0;i<10;++i) client.Advance();
    update();
    Require(bar.Queue()[0].commandId==a.commandId && count->style.text=="3" &&
            s.db.Find(a.commandId) && !s.db.Find(a.commandId)->mPending,"confirmed queue");
    std::printf("Confirmed %s at %d\n",a.blueprint->mBlueprintId.c_str(),sim.mTick);

    // A mixed selection replaces the construction panel in the same region.
    ui::Scene selection;
    ui::SelectionBar groups;
    if (!painter.Load(selection,s.L,"hud_selection",width,height))
        throw std::runtime_error(painter.Error());
    auto refresh=[&]() {
        if (!groups.Update(selection,painter,s.orders)) throw std::runtime_error(painter.Error());
        update();
        Require(selection.visible!=scene.visible,"overlapping PC action bars");
    };
    refresh();
    Require(!selection.visible,"single factory should use the construction panel");
    auto* one=s.receiver.FindUnit({1});
    auto* two=s.receiver.FindUnit({2});
    Require(one && two && one->mBlueprint==two->mBlueprint,"two engineers");
    s.Attach(*one,"eng1");
    s.Attach(*two,"eng2");
    UserSelection mixed;
    for (auto* unit:{owner,one,two}) mixed.try_emplace(unit,unit);
    auto engineers=[&]() {
        s.orders.Select(mixed);
        refresh();
        Require(selection.visible && !groups.Slots()[2].unit,"two PC selection groups");
        for (auto& slot:groups.Slots()) if (slot.count==2) {
            auto& r=slot.control->rect;
            auto hit=groups.Hit((r.x0+r.x1)/2,(r.y0+r.y1)/2);
            Require(hit.count==2 && hit.blueprint==one->mBlueprint,"engineer hit");
            groups.Hover(hit);
            Require(groups.Tooltip()==hit.unit,"engineer tooltip");
            return hit;
        }
        throw std::runtime_error("missing engineers");
    };
    auto choice=engineers();
    auto screenshot=std::string(output)+".selection.png";
    auto groupImage=paint(selection,screenshot.c_str());
    Require(groupImage==paint(selection,nullptr),"selection image stability");
    groups.Hover({});
    Require(!groups.Tooltip(),"cleared group tooltip");
    Require(groups.Activate(s.orders,choice),"select group");
    refresh();
    Require(selection.visible && groups.Slots()[0].count==2 && !groups.Slots()[1].unit &&
            s.driver.mSelection.Contains(1) && s.driver.mSelection.Contains(2) &&
            !s.driver.mSelection.Contains(owner->mId.value),"driver engineer selection");
    choice=engineers();
    Require(groups.Activate(s.orders,choice,true),"exclude group");
    refresh();
    Require(!selection.visible && !groups.Tooltip() && s.driver.mSelection.Contains(owner->mId.value) &&
            !s.driver.mSelection.Contains(1) && !s.driver.mSelection.Contains(2) &&
            bar.BuilderId()==owner->mId.value,"driver factory selection");
    std::printf("Selection 3 units 2 groups include 2 exclude 1\n");
    // Present a user frame with a UEF transport carrying two existing
    // engineers and a tank. This isolates the user-side cargo controls
    // without changing the running simulation or waiting for a flight.
    SimFrame f;
    f.mBeat=s.receiver.beat;
    f.mTick=s.receiver.tick;
    f.mFocusArmy=s.receiver.FocusArmy();
    f.mFogOfWar=s.receiver.fogOfWar;
    auto* air=sim.mRules->FindUnit(RResId("uua0901"));
    Require(air && tank.blueprint,"cargo blueprints");
    constexpr EntId carrierId{8100},tankId{8101};
    for (auto entry:{std::make_pair(carrierId,air),std::make_pair(tankId,tank.blueprint)}) {
        auto& e=f.mNewUnits.emplace_back();
        e.mEntity.mEntity=entry.first;
        e.mEntity.mBlueprint=entry.second;
    }
    auto& data=f.mUpdates.mEntities.emplace_back();
    data.mId=carrierId;
    SSTIEntityAttachInfo list[]={{one->mId},{two->mId},{tankId}};
    data.mData.mAttachments.InsertRange(data.mData.mAttachments.end(),list,list+3);
    s.receiver.Apply(f);
    auto* carrier=s.receiver.FindUnit(carrierId);
    Require(carrier && carrier->mAttachmentCount==3,"replicated attachments");
    s.Attach(*carrier,"shuttle");
    UserSelection transport;
    transport.try_emplace(carrier,carrier);
    s.orders.Select(transport);
    refresh();
    auto team=find("uul0002");
    auto vehicle=find("uul0101");
    Require(team.kind==Kind::SelectCargo && vehicle.kind==Kind::SelectCargo &&
            scene.Find("selectbar_countslot1")->style.text=="2" &&
            scene.Find("selectbar_countslot2")->style.text=="1","grouped passengers");
    auto clear=render();
    auto toggle=[&](auto& action) {
        Require(bar.ActivateCargo(s.orders,action,s.receiver,s.services),"toggle cargo");
        update();
    };
    toggle(team);
    Require(s.services.cargo.size()==2 && s.services.cargo.count(one) && s.services.cargo.count(two)
            && GetUserCommandMode(s.L).name=="order","engineer cargo");
    auto cargoFile=std::string(output)+".cargo.png";
    auto marked=render(cargoFile.c_str());
    Require(marked!=clear && marked==render() && scene.Find("addon_checkbox_1")->visible &&
            !scene.Find("addon_checkbox_2")->visible,"selected passengers");
    toggle(vehicle);
    Require(s.services.cargo.size()==3,"mixed cargo");
    toggle(team);
    Require(s.services.cargo.size()==1 && GetUserCommandMode(s.L).name=="order","tank only");
    toggle(vehicle);
    Require(s.services.cargo.empty() && GetUserCommandMode(s.L).name.empty() && render()==clear,
            "last passenger cancels mode");
    // Dispatch the actual transport mode through local order prediction.
    // No further simulation beat consumes the injected IDs.
    toggle(team);
    WorldCursor cursor;
    cursor.valid=true;
    cursor.position=position;
    auto unload=s.world.PrimaryEvent(cursor,0);
    Require(unload.action==RULEUCC_Transport,"unload cursor mode");
    s.world.Dispatch(unload,s.services);
    auto* pending=carrier->mQueue->Last();
    Require(pending && pending->Type()==UNITCOMMAND_TransportUnloadSpecificUnits &&
            one->mQueue->Last()==pending && two->mQueue->Last()==pending &&
            s.receiver.FindUnit(tankId)->mQueue->Last()!=pending,"specific cargo unload");
    f.mNewUnits.clear();
    data.mData.mAttachments.resize(0,{});
    s.receiver.Apply(f);
    Require(!bar.ActivateCargo(s.orders,team,s.receiver,s.services),"stale cargo button");
    std::printf("Cargo 3 passengers 2 groups 5 toggles 2 passengers in predicted unload\n");
    v.library.Verify();
}
} // namespace stocktray

int main(int argc,char** argv) {
    using namespace stocktray;
    if (argc!=4) return 2;
    std::setvbuf(stdout,nullptr,_IONBF,0);
    try {
        Display display;
        renderer=&display.Open();
        UserUnit::RegisterReflection();
        CDiskWatchHost watch;
        D3DResourceCalls calls;
        calls.watch=&watch;
        calls.resources=&ResourceManager::Get();
        calls.read=DISK_CopyFile;
        CD3DDeviceResources resources(calls);
        device=&resources;
        output=argv[3];
        return stockskirmish::Run(false,Observe,argv[1],argv[2],device);
    } catch (const std::exception& e) {
        std::fprintf(stderr,"Construction tray check failed at %s\n",e.what());
        return 1;
    }
}
