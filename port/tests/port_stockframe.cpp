#include "stock_frame_view.h"
#include "stock_build_input.h"

namespace stockframe {
gal::DeviceD3D9* renderer=nullptr;
CD3DDeviceResources* device=nullptr;
const char* output=nullptr;

// Packed color conversion in 0x9e2520 uses the literal at 0x13b6650.
gpg::Vector4 Color(unsigned value,float scale=.003921f) {
    return {((value>>16)&255)*scale,((value>>8)&255)*scale,(value&255)*scale,(value>>24)*scale};
}

// Independent reference pass. Submit one model at a time with no grouping.
struct IndividualUnits final : draw::SceneGeometry {
    Library& library;
    std::vector<draw::UnitDraw> units;
    draw::UnitColors team,neutral{Color(~0u),Color(~0u)};
    size_t animated=0;
    unsigned depths=0,opaque=0,blended=0;
    bool ok=true;
    explicit IndividualUnits(Library& library):library(library) {}
    bool ProjectDecals(const draw::Camera&,unsigned,draw::TerrainTargets&) override { return false; }
    void Draw(const draw::UnitInputs& inputs,bool blend,unsigned& draws) {
        for (size_t i=0;i<units.size();++i) {
            (i<animated?team:neutral).Apply(library);
            if (!units[i].Draw(*renderer,library,inputs,blend,draws)) ok=false;
        }
    }
    void Depth(const draw::Camera&,gal::RenderTarget* fog,bool,unsigned) override {
        Draw({nullptr,nullptr,fog,true},false,depths);
    }
    void Opaque(const draw::Camera&,const draw::TerrainTargets& t) override {
        Draw({t.shadow,t.shadowDepth,t.fogIntel,false},false,opaque);
    }
    void Blended(const draw::Camera&,const draw::TerrainTargets& t) override {
        Draw({t.shadow,t.shadowDepth,t.fogIntel,false},true,blended);
    }
};

unsigned Changed(const Snapshot& a,const Snapshot& b) {
    Require(a.size()==b.size(),"Frame dimensions");
    unsigned count=0;
    for (size_t i=0;i<a.size();++i) count+=a[i]!=b[i];
    return count;
}

// Exercise the actual D3D clip plane on a copied player record. Keep
// overrides local so the running game and its source blueprints are untouched.
void CheckWaterClip(View& v,EntId id) {
    auto& session=v.session;
    auto& map=*v.world.map;
    auto& original=session.receiver.Entries().at(id.value);
    struct Spec final : ISpec {
        int NextBlueprintOrdinal() override { return 0; }
        LuaObject GetBlueprint(lua_State*,int) override { return {}; }
    } spec;
    RMeshBlueprint blueprint("water-passes",&spec);
    blueprint.mLODs=original.data.mMesh->mLODs;
    for (auto& level:blueprint.mLODs) {
        Require(!level.mMaterialSets.empty(),"Prop material sets");
        auto duplicate=level.mMaterialSets.front();
        level.mMaterialSets.push_back(std::move(duplicate));
    }
    SimConsoleContext console;
    UserCommandDB db(0);
    UserOrderContext orders{session.driver,db,console};
    orders.rules=session.orders.rules;
    UserFrameReceiver receiver(orders,map.Width(),map.Height());
    SimFrame frame;
    frame.mNewEntities.push_back(original.constant);
    frame.mUpdates.mEntities.push_back({id,original.data});
    auto& model=frame.mUpdates.mEntities.front().mData;
    model.mMesh=&blueprint;
    model.mUnknown110=99;
    frame.mTick=session.receiver.tick;
    frame.mBeat=session.receiver.beat;
    receiver.Apply(frame);
    draw::UnitScene scene(*renderer,v.library,*device,map);
    Require(scene.LoadLighting(v.directory),"Prop lighting");
    auto render=[&](bool after,bool clip) {
        blueprint.mDrawAfterWater=after;
        blueprint.mClippedByWater=clip;
        Require(scene.Update(receiver,ResourceManager::Get(),session.camera,1),"Prepare prop");
        for (int i=0;i<3000 && !scene.Ready();++i) Sleep(2);
        auto* mesh=scene.Find(id.value);
        Require(scene.Ready() && mesh && mesh->lod && !mesh->sections.empty() &&
                mesh->sections.front().material==&mesh->lod->mMaterialSets.back().mMaterials.front(),
                "Prop selected the last material set");
        auto image=v.Capture(&scene);
        auto counts=scene.Counts();
        Require(scene.Good() && counts.models==1 && bool(counts.opaque)==!after &&
                bool(counts.blended)==after,"Prop draw phase");
        return image;
    };
    auto elevation=map.WaterElevation();
    v.world.environment->SetWaterElevation(original.object->mPosition.y+100);
    auto absent=v.Capture(nullptr);
    auto solid=render(false,false);
    auto early=render(false,true);
    auto late=render(true,true);
    auto post=render(true,false);
    auto restored=render(false,false);
    v.world.environment->SetWaterElevation(elevation);
    unsigned present=Changed(absent,solid),clipped=Changed(absent,early)+Changed(absent,late);
    unsigned visible=Changed(absent,post),drift=Changed(solid,restored);
    std::printf("Water clip pre %u post %u hidden %u repeat %u\n",present,visible,clipped,drift);
    Require(present && visible && !clipped && !drift,"Prop water clipping and restoration");
}

void Move(View& v,const Snapshot& initial) {
    auto& s=v.session;
    auto& commander=*s.receiver.FindUnit({0});
    auto from=commander.mPosition;
    auto dest=from+gpg::Vector3{5,0,-4};
    dest.y=s.sim.mMap->SurfaceHeight(dest.x,dest.z);
    s.Select(commander);
    auto cursor=s.Aim(dest);
    Require(!cursor.target.Get(),"Commander destination");
    unsigned notified=0;
    s.orders.onIssued=[&](const UserOrderContext::Units& list,const SUnitCommand& cmd,bool clear) {
        Require(clear && list.size()==1 && list[0]==&commander && cmd.mType==UNITCOMMAND_FormMove,
                "Move notification");
        ++notified;
    };
    auto& e=s.event;
    e.keyCode=3;e.modifiers=32;
    s.input.Handle(e,cursor);
    e.type=MET_ButtonRelease;e.modifiers=0;
    s.input.Handle(e,cursor);
    s.orders.onIssued={};
    Require(notified==1 && commander.mQueue->First(),"Predicted move");
    bool confirmed=false;
    unsigned moving=0;
    for (int i=0;i<120;++i) {
        s.client.Advance();
        if (auto* cmd=commander.mQueue->First();cmd && !cmd->mPending) confirmed=true;
        if (i%5) continue;
        v.Prepare();
        v.Draw(&v.scene);
        auto* m=v.scene.Find(0);
        auto norm=[](gpg::Vector3 d) {return d.Dot(d);};
        Require(m && norm(m->transform.position-commander.mPosition)<.0001f,"Commander pose");
        if (norm(commander.mPosition-from)>.25f) ++moving;
    }
    v.Prepare();
    auto moved=v.Capture(&v.scene);
    auto changed=Changed(initial,moved);
    auto p=commander.mPosition;
    std::printf("Move %.3f %.3f to %.3f %.3f tick %d frames %u changed %u\n",
                from.x,from.z,p.x,p.z,s.receiver.tick,moving,changed);
    Require(confirmed && !commander.mQueue->First() && moving && changed>2000 &&
            std::hypot(p.x-dest.x,p.z-dest.z)<2,"Commander move");
}

void Render(stockworld::Session& session) {
    View v(session,*renderer,*device);
    v.Focus(663,342,40);
    v.Prepare();
    auto& scene=v.scene;
    auto base=v.Capture(nullptr);
    auto frame=v.Capture(&scene,output);
    auto stats=scene.Counts();
    std::printf("Tick %d models %u batches %u depth %u opaque %u blended %u\n",
                session.receiver.tick,stats.models,stats.groups,stats.depth,stats.opaque,stats.blended);
    v.Prepare();
    auto repeat=v.Capture(&scene);
    auto& player=session.receiver.Player().Army(session.orders.view.army)->mVariable;
    IndividualUnits singles(v.library);
    singles.team={Color(player.mPlayerColor),Color(player.mPlayerColor2)};
    draw::UnitLighting light;
    Require(light.Load(*device,"/maps/SC2_MP_001"),"Reference lighting");
    for (auto id:{0u,1u,2u,3u,5u,6u}) {
        auto* model=scene.Find(id);
        Require(model!=nullptr,"Expected model "+std::to_string(id));
        auto p=session.camera.Project(model->transform.position);
        std::printf("Unit %u lod %d screen %.1f %.1f bones %zu sections %zu\n",id,
                    model->lodIndex,p.x,p.y,model->palette.size(),model->sections.size());
        int x=int(std::lround(p.x)),y=int(std::lround(p.y));
        Require(x>=24 && y>=24 && x+24<int(width) && y+24<int(height),"Projected unit bounds");
        unsigned covered=0;
        for (int row=y-24;row<=y+24;++row)
            for (int col=x-24;col<=x+24;++col) {
                auto at=width*row+col;
                covered+=frame[at]!=base[at];
            }
        Require(covered>30,"Missing pixels at projected unit "+std::to_string(id));
        auto& draw=singles.units.emplace_back();
        Require(draw.Prepare(*renderer,v.library,*device,light,{model}),"Prepare individual draws");
    }
    singles.animated=singles.units.size();
    EntId lastProp{};
    // These map props do not have Unit interfaces or player colors. They
    // take the static matrix path in the same scene as the six animated units.
    for (auto& [id,record]:session.receiver.Entries()) {
        if (session.receiver.FindUnit({id})) continue;
        auto* model=scene.Find(id);
        if (!model) continue;
        lastProp.value=id;
        Require(!model->Animated() && model->palette.empty(),"Static model pose");
        std::printf("Prop %u %.2f %.2f sections %zu\n",id,model->transform.position.x,
                    model->transform.position.z,model->sections.size());
        auto& draw=singles.units.emplace_back();
        Require(draw.Prepare(*renderer,v.library,*device,light,{model}),"Prepare individual prop");
    }
    Require(singles.units.size()-singles.animated==4,"Visible resource props");
    for (auto& unit:singles.units) {
        for (int i=0;i<3000 && !unit.Ready();++i) Sleep(2);
        Require(unit.Ready(),"Individual texture load");
    }
    auto individual=v.Capture(&singles);
    Require(singles.ok,"Individual draw");
    auto delta=Changed(frame,base),drift=Changed(frame,repeat),grouped=Changed(frame,individual);
    std::printf("Changed %u repeat %u individual %u opaque %u\n",delta,drift,grouped,singles.opaque);
    Require(!drift && !grouped && delta>1000 && stats.models==10 && stats.groups==5 &&
            stats.opaque==7 && singles.opaque==14,"Frame comparison");
    // Reproduce the former normalization independently. This camera and
    // player color exercise enough lit surfaces to make the change visible.
    singles.team={Color(player.mPlayerColor,1.f/255),Color(player.mPlayerColor2,1.f/255)};
    auto normalized=v.Capture(&singles);
    unsigned tint=Changed(individual,normalized);
    std::printf("Stock normalized team color changed %u\n",tint);
    Require(singles.ok && tint,"Distinct team color scaling");
    CheckWaterClip(v,lastProp);
    Move(v,frame);
    v.library.Verify();
}

void Observe(Sim& sim,freshproduction::LocalClient& client) {
    stockbuild::WithSession(sim,client,Render);
}
} // namespace stockframe

int main(int argc,char** argv) {
    using namespace stockframe;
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
        std::fprintf(stderr,"Stock frame check failed at %s\n",e.what());
        return 1;
    }
}