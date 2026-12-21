#include "stock_frame_view.h"
#include "stock_build_input.h"
#include "../src/moho/EntityDB.h"
#include "../src/moho/Prop.h"
#include "../src/moho/UserEntityPose.h"
#include "../src/moho/EntityBlueprint.h"

namespace stockframe {
gal::DeviceD3D9* renderer=nullptr;
CD3DDeviceResources* device=nullptr;
const char* output=nullptr;

unsigned Changed(const Snapshot& a,const Snapshot& b) {
    Require(a.size()==b.size(),"Frame dimensions");
    unsigned count=0;
    for (std::size_t i=0;i<a.size();++i) count+=a[i]!=b[i];
    return count;
}

// Exercise the same receiver with an unbatched host. Every LOD lookup
// reaches the actual resource manager on this path.
struct DirectHost final : ResourceFactoryHost {
    void Register(ResourceFactoryBase& f) override { ResourceManager::Get().Register(f); }
    void Unregister(ResourceFactoryBase& f) override { ResourceManager::Get().Unregister(f); }
    std::shared_ptr<void> Get(const char* name,ResourceWatcher* watcher,gpg::RType* type) override {
        ++calls;
        return ResourceManager::Get().Get(name,watcher,type);
    }
    unsigned calls=0;
};

void Observe(Sim& sim,freshproduction::LocalClient& client) {
    stockworld::Session s(sim,client);
    unsigned entity=0,model=0,show=0;
    s.Prepare(stockbuild::setup,[&](const SimFrame& f) {
        entity+=f.mNewEntities.size();
        for (auto& u:f.mUpdates.mEntities) if ((u.mId.value>>28)==2) {
            model+=bool(u.mData.mMesh);
            show+=u.mData.mUnknown119;
        }
    });
    std::printf("Props launch %u models %u shown %u player %zu\n",entity,model,show,s.receiver.Entries().size());
    unsigned props=0,geo=0,scm=0,shown=0;
    for (auto& [id,e]:sim.mEntities->Entries()) if (e && e->AsProp()) {
        ++props;
        geo+=bool(e->mVariable.mMesh);
        scm+=bool(e->mVariable.mScmResource);
        shown+=e->mVariable.mUnknown119;
    }
    std::printf("Props simulation %u models %u resources %u shown %u\n",props,geo,scm,shown);
    View view(s,*renderer,*device);
    Require(props==2207 && props==geo && props==scm && props==shown && model==props && show==props,
            "Live simulation prop publication");
    enum {rocks,trees,markers,kinds};
    std::map<const RMeshBlueprint*,std::string> meshes;
    std::array<std::vector<UserFrameEntity*>,kinds> objects;
    std::map<unsigned,int> kind,levels;
    for (auto& [id,e]:s.receiver.Entries()) if ((id>>28)==2) {
        auto* v=dynamic_cast<UserFrameEntity*>(e.object.get());
        Require(v && v->mModelShown && v->mBlueprint && e.data.mScmResource && e.data.mMesh,
                "Received prop geometry");
        auto& name=v->mBlueprint->mBlueprintId;
        int tag=name.find("/rocks/")!=std::string::npos ? rocks :
                name.find("/trees/")!=std::string::npos ? trees : markers;
        kind.emplace(id,tag);
        objects[tag].push_back(v);
        meshes.emplace(e.data.mMesh,name);
    }
    Require(kind.size()==props && objects[rocks].size()==620 && objects[trees].size()==1515 &&
            objects[markers].size()==72,"Prop families");
    for (auto& [bp,name]:meshes) {
        std::printf("Prop %s cutoffs",name.c_str());
        for (auto& level:bp->mLODs) std::printf(" %.2f",level.mLODCutoff);
        std::puts("");
    }
    auto check=[&](float x,float z,float zoom,unsigned rockCount,unsigned treeCount,unsigned markerCount,
                   unsigned changes,bool save=false) {
        view.Focus(x,z,zoom);
        view.Prepare();
        unsigned visible[kinds]={},deltas[kinds]={},swaps=0,shadows=0;
        auto stats=view.scene.Counts();
        std::map<int,unsigned> histogram;
        for (auto [id,tag]:kind) if (auto* model=view.scene.Find(id)) {
            ++visible[tag];
            auto& mesh=s.receiver.Entries().at(id).data.mMesh;
            auto p=model->transform.position;
            auto n=s.camera.scaled;
            float depth=n.z*p.z+n.y*p.y+n.x*p.x+n.w;
            auto& lods=mesh->mLODs;
            std::size_t index=0;
            while (index<lods.size() && depth>lods[index].mLODCutoff && lods[index].mLODCutoff>0)
                ++index;
            Require(index<lods.size() && !model->Animated() && model->resource && !model->sections.empty() &&
                    model->lodIndex==int(index) && model->lod==&lods[index] && model->opacity==1,
                    "Static prop level and sections");
            shadows+=model->castShadow;
            ++histogram[model->lodIndex];
            auto [it,fresh]=levels.emplace(id,model->lodIndex);
            if (!fresh && it->second!=model->lodIndex) ++swaps;
            it->second=model->lodIndex;
        }
        Require(visible[rocks]==rockCount && visible[trees]==treeCount && visible[markers]==markerCount &&
                swaps==changes,"Camera culling and LOD transitions");
        auto frame=view.Capture(&view.scene,save ? output : nullptr);
        DirectHost direct;
        Require(view.scene.Update(s.receiver,direct,s.camera,1) && view.scene.Ready(),"Unbatched view");
        Require(!Changed(frame,view.Capture(&view.scene)),"Unbatched pixel comparison");
        for (int i=0;i<kinds;++i) if (visible[i]) {
            for (auto* prop:objects[i]) prop->mModelShown=false;
            view.Prepare();
            deltas[i]=Changed(frame,view.Capture(&view.scene));
            for (auto* prop:objects[i]) prop->mModelShown=true;
            Require(deltas[i]>0,"Missing visible prop family");
        }
        view.Prepare();
        auto drift=Changed(frame,view.Capture(&view.scene));
        std::printf("Props %.1f %.1f range %.1f models %u groups %u rocks %u/%u trees %u/%u markers %u/%u shadows %u swaps %u drift %u direct %u levels",
                    x,z,zoom,stats.models,stats.groups,visible[rocks],deltas[rocks],visible[trees],deltas[trees],
                    visible[markers],deltas[markers],shadows,swaps,drift,
                    direct.calls);
        for (auto [level,n]:histogram) std::printf(" %d=%u",level,n);
        std::puts("");
        Require(!drift && shadows>0,"Prop restoration");
        if (zoom==700) Require(histogram.size()==4 && direct.calls>=575,"All four tree levels");
    };
    check(663,342,40,0,0,4,0);
    check(663,342,70,4,0,5,0);
    check(663,342,140,17,24,8,0);
    check(663,342,240,51,63,10,24);
    check(663,342,450,120,168,25,0);
    check(663,342,700,262,575,35,160);
    check(702.5f,326.5f,40,1,0,1,0);
    check(709.5f,286.5f,40,7,30,0,30,true);
    view.library.Verify();
}
}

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
        return stockskirmish::Run(false,Observe,argv[1],argv[2],device,false);
    } catch (const std::exception& e) {
        std::fprintf(stderr,"Prop frame check failed at %s\n",e.what());
        return 1;
    }
}
