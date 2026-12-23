#include "mauicontrol_native.h"
#include "../src/moho/UIWorldMesh.h"
#include "../src/moho/GameRules.h"
#include "../src/moho/ProjectileBlueprint.h"
#include "../src/moho/UnitBlueprint.h"
#include "../src/moho/ScmFactory.h"
#include "uiworldmesh_fixture.h"

namespace uiworld {
using namespace Moho;

struct Rules final : RRuleGameRules {
    int NextBlueprintOrdinal() override { return 1; }
    LuaObject GetBlueprint(lua_State*,int) override { return {}; }
    RUnitBlueprint unit{"unit",this};
    RPropBlueprint prop{"prop",this};
    RMeshBlueprint mesh{"testmesh",this};
    Rules() {
        unit.mDisplay.mUniformScale=1.5f;
        prop.mDisplay.mUniformScale=.75f;
        unit.mDisplay.mMeshBlueprint.mName=prop.mDisplay.mMeshBlueprint.mName="testmesh";
        auto& level=mesh.mLODs.emplace_back();
        level.mMeshName="/a.scm";
        level.mLODCutoff=250;
    }
    RUnitBlueprint* FindUnit(const RResId& id) override {
        Check(id.mName=="testbp");
        return &unit;
    }
    RPropBlueprint* FindProp(const RResId& id) override {
        Check(id.mName=="testbp");
        return &prop;
    }
    RMeshBlueprint* FindMesh(const RResId& id) override {
        Check(id.mName=="testmesh");
        return &mesh;
    }
};
struct Native final : maui64::State,ResourceFactoryHost {
    Rules rules;
    draw::MeshRenderer renderer;
    std::shared_ptr<RScmResource> model;
    LuaInitGroups groups;
    UIWorldMeshBindings owner{groups};
    CUIWorldMesh* item=nullptr;
    Native() {
        SCM_RegisterReflection();
        renderer.Tree().Resize(128,128);
        owner.context={&rules,this,&renderer};
        CScriptObject::Register(vm.Get());
        for (auto* form=groups.user.First();form;form=form->Next())
            Form(form->Name(),form->Category(),form->Help());
        groups.user.Apply(vm.Get());
    }
    void Register(ResourceFactoryBase&) override { std::abort(); }
    void Unregister(ResourceFactoryBase&) override { std::abort(); }
    std::shared_ptr<void> Get(const char* name,ResourceWatcher*,gpg::RType* type) override {
        Check(!std::strcmp(name,"/a.scm") && type==gpg::RTYPE_Of<RScmResource>());
        return model;
    }
    void Script(const std::string& code) { Run(code.c_str()); }
    void Begin() {
        owner.context.tick=trial+123;
        model=RScmResource::Create("/a.scm",gpg::CopyMemBuffer(file.data(),U(file.size())));
        Check(bool(model));
    }
    void NoMesh() {
        lua_getglobal(vm.Get(),"item");
        item=dynamic_cast<CUIWorldMesh*>(CScriptObject::Find(vm.Get(),-1));
        lua_pop(vm.Get(),1);
        Check(item && item->GetDerivedObjectRef().mObj==item && !item->Instance());
        Check(item->GetClass()->mSize==sizeof(*item) && owner.Size()==1);
        // The original accessors skip writing their result when no actor exists.
        auto sphere=item->GetInterpolatedSphere();
        auto oriented=item->GetInterpolatedOrientedBox();
        auto aligned=item->GetInterpolatedAlignedBox();
        Check(!sphere.radius && !sphere.center.y && !oriented.center.z && !oriented.extent.y);
        Check(!aligned.low.x && !aligned.high.z);
    }
    void Created() {
        auto* actor=item->Instance();
        Check(actor && actor->model.tick==trial+123);
        auto& body=*actor->model.body;
        std::printf("%08x %08x %u ",body.primaryColor,Bits(actor->Resource()->Levels().front()->cutoff),
                    U(item->IsHidden()));
        Words(&body.axes,12);
        Parameters();
    }
    void Sample() {
        auto& m=item->Instance()->model;
        auto& body=*m.body;
        Values(body.primaryColor,body.secondaryColor,&body.axes,item->IsHidden(),
               Bits(item->FractionCompleteParameter()),Bits(m.health),Bits(m.effect),Bits(item->AuxiliaryParameter()));
        owner.Sample(trial+124,.375f);
        Words(&m.transform,28);
    }
    void Parameters() {
        auto& m=item->Instance()->model;
        auto& body=*m.body;
        Values(body.primaryColor,body.secondaryColor,&body.axes,item->IsHidden(),
               Bits(item->FractionCompleteParameter()),Bits(m.health),Bits(m.effect),Bits(item->AuxiliaryParameter()));
    }
    void Methods() {
        auto xyz=item->GetInterpolatedPosition();
        auto sphere=item->GetInterpolatedSphere();
        auto aabb=item->GetInterpolatedAlignedBox();
        auto box=item->GetInterpolatedOrientedBox();
        auto scroll=item->GetInterpolatedScroll(trial&1);
        Words(&xyz,12);
        Words(&sphere,16);
        Words(&aabb,24);
        Words(&box,60);
        for (int i=0;i<4;++i)
            Check(reinterpret_cast<char*>(&scroll[i])==reinterpret_cast<char*>(&scroll)+i*4);
        Words(&scroll,16);
        item->SetHidden(trial&1);
        item->SetAuxiliaryParameter(3.25f);
        item->SetFractionCompleteParameter(-8);
        item->SetFractionHealthParameter(.5f);
        item->SetLifetimeParameter(7);
        item->SetColor(0x23456789);
        item->SetScale({3,4,5});
        item->SetStance({{1,0,0,0},{15,6,7}});
        Parameters();
        owner.Sample(trial+125,.5f);
        Words(&item->Instance()->model.transform,28);
    }
    void RenderStance(U frame,float expected) {
        owner.Sample(trial+frame,.5f);
        Words(&item->Instance()->model.transform,28);
        Check(item->GetInterpolatedPosition().x==expected);
    }
    void End() {
        Check(!owner.Size() && renderer.Empty());
        model.reset();
        if (!trial) {
            Run("local a=InternalCreateWorldMesh({}) extra=InternalCreateWorldMesh({}) "
                "assert(not pcall(moho.world_mesh_methods.SetHidden,{}))");
            Check(owner.Size()==2);
            owner.Reset();
            Run("assert(IsDestroyed(extra))");
            Check(!owner.Size() && renderer.Empty());
        }
    }
};
} // namespace uiworld
int main(int argc,char** argv) {
    return uiworld::Run<uiworld::Native>(argc,argv);
}
