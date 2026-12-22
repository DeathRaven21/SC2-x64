#include "../src/moho/WldUIProvider.h"
#include "../src/moho/BatchFactory.h"
#include "../src/moho/LuaCallObserver.h"
#include "mauicontrol_native.h"
#include "wldui_fixture.h"
#include <algorithm>

namespace wldui {
using namespace Moho;

struct Ticket final : DeferredResource {
    bool& ready;
    std::string name;
    Ticket(bool& complete,const char* path) : ready(complete),name(path) {}
    bool IsReady() const override { return ready; }
    const char* GetName() const override { return name.c_str(); }
};
struct Native : maui64::State,ResourceFactoryHost {
    U count=0;
    bool ready[24]{};
    LuaInitGroups groups;
    WldUIBindings owner{groups,this};
    Native() {
        CScriptObject::Register(vm.Get());
        for (auto* form=groups.user.First();form;form=form->Next())
            Form(form->Name(),form->Category(),form->Help());
        groups.user.Apply(vm.Get());
        CheckUI(!owner.Current());
        TestLifetime();
    }
    void Register(ResourceFactoryBase&) override { std::abort(); }
    void Unregister(ResourceFactoryBase&) override { std::abort(); }
    std::shared_ptr<void> Get(const char*,ResourceWatcher*,gpg::RType*) override { std::abort(); }
    std::shared_ptr<DeferredResource> Request(const char* name,gpg::RType* type) override {
        CheckUI(!std::strcmp(type->GetName(),"SBatchTextureData"));
        CheckUI(count<24);
        U i=count++;
        if (!Requested(name)) return {};
        return std::make_shared<Ticket>(ready[i],name);
    }
    void Script(const char* source) { Run(source); }
    void TestLifetime() {
        int top=lua_gettop(vm.Get());
        struct Errors final : LuaCallObserver {
            unsigned count=0;
            void OnError(const char* method,const char* text) noexcept override {
                CheckUI(!std::strcmp(method,"StopLoadingDialog"));
                CheckUI(std::strstr(text,"offline"));
                ++count;
            }
        } errors;
        Run("local new=InternalCreateWldUIProvider "
            "assert(not pcall(new)) assert(not pcall(new,nil)) assert(not pcall(new,42)) "
            "active=new({StopLoadingDialog=function() error('offline') end}) "
            "assert(not pcall(moho.WldUIProvider_methods.Destroy,{}))");
        CheckUI(owner.Current() && owner.Current()->StopLoadingDialog());
        CheckUI(errors.count==1);
        Run("active.GetPrefetchTextures=function(self) "
            "moho.WldUIProvider_methods.Destroy(self) return {'ignored.dds'} end");
        owner.Current()->PrefetchTextures();
        CheckUI(!owner.Current() && !count);
        Run("assert(IsDestroyed(active)) "
            "active=InternalCreateWldUIProvider(setmetatable({}, {__index=function(self,key) "
            "moho.WldUIProvider_methods.Destroy(self) return function() error('ignored') end end}))");
        owner.Current()->OnStart();
        CheckUI(!owner.Current() && errors.count==1);
        Run("active=InternalCreateWldUIProvider({}) foreign={}");
        struct ForeignObject final : CScriptObject {
            gpg::RType* GetClass() const override { return gpg::RTYPE_Of<CScriptObject>(); }
            gpg::RRef GetDerivedObjectRef() override { return {this,GetClass()}; }
        } other;
        CheckUI(other.Attach(Global("foreign")));
        Run("assert(not pcall(moho.WldUIProvider_methods.Destroy,foreign)) "
            "assert(not IsDestroyed(active)) assert(not IsDestroyed(foreign))");
        owner.Reset();
        owner.Reset();
        Run("assert(IsDestroyed(active))");
        CheckUI(!owner.Current() && lua_gettop(vm.Get())==top);
    }
    void Destroy() {
        for (int i=0;i<2;++i) {
            Run("moho.WldUIProvider_methods.Destroy(active)");
            CheckUI(!owner.Current());
        }
    }
    void Exercise(U j) {
        auto* p=dynamic_cast<CLuaWldUIProvider*>(owner.Current());
        CheckUI(p && p->GetClass()->mSize==sizeof(*p));
        CheckUI(p->GetDerivedObjectRef().mObj==p);
        int top=lua_gettop(vm.Get());
        p->StartLoadingDialog(j%3?"campaign":"a very long skirmish map");
        p->UpdateLoadingDialog(.25f);
        Status(p->StopLoadingDialog());
        p->StartWaitingDialog();
        p->UpdateWaitingDialog(-.125f);
        p->StopWaitingDialog();
        count=0;
        std::fill_n(ready,24,false);
        Status(p->TexturesReady());
        p->PrefetchTextures();
        Status(p->TexturesReady());
        if (j%3==0) p->PrefetchTextures();
        CheckUI(p->Requests().size()==count);
        for (U k=0;k<count;++k) {
            ready[k]=true;
            Status(p->TexturesReady());
        }
        p->CreateGameInterface(j&1);
        p->CreateNewUI();
        p->PostNewUIInit();
        p->OnStart();
        p->DestroyGameInterface();
        CheckUI(lua_gettop(vm.Get())==top);
    }
};
} // namespace wldui

int main(int argc,char** argv) {
    return wldui::Run<wldui::Native>(argc,argv);
}
