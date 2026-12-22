#include "econ_text_native.h"
#include "../src/moho/BatchFactory.h"
#include "../src/moho/MeshBlueprint.h"
#include "../src/moho/EconomyOverlayPass.h"
#include "econpass_fixture.h"

namespace econpass {
using namespace Moho;
struct Host final : ResourceFactoryHost {
    void Register(ResourceFactoryBase&) override {}
    void Unregister(ResourceFactoryBase&) override {}
    std::shared_ptr<void> Get(const char* name,ResourceWatcher*,gpg::RType*) override {
        const unsigned slot=name[0]-'0';
        Check(slot>=1 && slot<=3);
        unsigned char bytes[32*32]{};
        auto data=std::make_shared<SBatchTextureData>();
        Check(data->Assign(4+4*slot,32,bytes,128));
        return data;
    }
};
struct Target final : mauitest::Target {
    void Select(const char* name) { Technique(name); }
    void SetTexture(const std::shared_ptr<CD3DBatchTexture>& texture) override {
        auto* file=dynamic_cast<CD3DFileBatchTexture*>(texture.get());
        if (file) Texture(file->Name().front()-'0',file->width,file->height);
        else mauitest::Target::SetTexture(texture);
    }
    void Flush() { std::printf("f "); }
    void Trace() const { Print(mView);Print(mProjection); }
};
struct Native : maui64::State,IUIManager {
    struct Rules : ISpec {
        int next=0;
        int NextBlueprintOrdinal() override { return next++; }
        LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
    } rules;
    MauiControlLua owner{vm.Get()};
    CD3DFont::Cache fonts{mauitest::MakeFonts()};
    Host host;
    BatchTextureCache cache{&host};
    draw::EconomyOverlay overlay;
    std::unique_ptr<RMeshBlueprint> meshes[Count];
    draw::EconomyRecords records;
    gpg::managed_fastvector_n<ScopedWeakPtr<UserUnit>,40> visible;

    Native() {
        MAUI_RegisterTextMethods(vm.Get());
        MAUI_RegisterFloatTextMethods(vm.Get());
        mState=vm.Get();
        Run(script);
        std::shared_ptr<CMauiFrame> frame=std::make_shared<CMauiFrame>(Global("root"));
        mFrames.InsertRange(mFrames.end(),&frame,&frame+1);
        overlay.fonts=&fonts;
        for (U j=0;j<Count;++j) {
            meshes[j]=std::make_unique<RMeshBlueprint>("mesh",&rules);
            auto& r=records[j];
            auto* unit=new UserUnit;
            r.object.reset(unit);
            unit->mId={j};
            visible.resize(j+1);
            visible[j].WeakLink::Set(&static_cast<UserEntity*>(unit)->mWeakHead);
        }
    }
    void Render(const Sample& s) {
        using S=draw::EconomyOverlaySettings;
        S::hide=s.hide;S::floating=s.floating;S::duration=s.duration;
        for (U j=0;j<Count;++j) {
            auto& r=records.at(j);
            auto& u=s.units[j];
            auto& unit=static_cast<UserUnit&>(*r.object);
            unit.mPosition=u.position;
            unit.mDead=u.dead;
            meshes[j]->mIconFadeInZoom=u.limit;
            r.data.mMesh=u.mesh?meshes[j].get():nullptr;
            r.data.mTransform28={{1,0,0,0},u.position};
            r.data.mTransform44={{1,0,0,0},u.prev};
            r.data.mUnknown60=1;
            auto& econ=unit.mUnitVariable.mEconomy;
            econ[0]={u.production[0],u.production[1],0};
            econ[2]={u.request[0],u.request[1],0};
        }
        draw::Camera camera;
        camera.size={s.w,s.h};
        camera.scaled=s.scaled;
        camera.matrices.viewProjection={{{1,0,0,0},{0,1,0,0},{0,0,1,0},{0,0,0,1}}};
        Target target;
        if (!s.floating) visible.resize(Count+1);
        draw::DrawEconomyOverlay(target,overlay,*this,cache,camera,records,visible,s.fraction);
        if (!s.floating) visible.resize(Count);
        Check(!lua_gettop(mState));
        Run(overlay.loaded?"assert(imports==1)":"assert(imports==0)");
        target.Trace();
        for (auto& link:visible) {
            auto* unit=link.Get();
            auto it=overlay.labels.Find(unit);
            if (it==overlay.labels.entries.end()) std::printf("-");
            else {
                Check(it->second.unit==unit);
                Print(it->second.duration);Print(it->second.elapsed);
            }
        }
        for (auto* c:Frame(0)->mChildren) {
            auto& label=dynamic_cast<CMauiFloatText&>(*c);
            CaptureLabel(label.mTextColor,label.mText.c_str(),label.mPosition);
        }
    }
    void End() {
        Frame(0)->Destroy();
        mFrames.clear();
        owner.Collect();
        overlay.labels.Clear();
    }
};
} // namespace econpass
int main(int argc,char** argv) {
    Moho::BATCHTEXTURE_RegisterReflection();
    return mauitest::WithCamera([&] { return econpass::Cases<econpass::Native>(argc,argv); });
}
