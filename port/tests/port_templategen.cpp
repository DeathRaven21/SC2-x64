#include "../src/moho/BuildTemplate.h"
#include "../src/moho/ClientManager.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/ThreadDispatch.h"
#include "../src/moho/UnitBlueprint.h"
#include "../src/moho/UserOrderConsole.h"
#include "../src/moho/UserWorldInput.h"
#include "templategen_fixture.h"

namespace templategen {
using namespace Moho;
struct Native : CClientManagerImpl,ISpec,IConOutputHandler {
    ScriptState ui;
    CMarshaller send{*this};
    CSimDriver driver{send};
    UserCommandDB db{0};
    UserUnit units[limit];
    std::unique_ptr<RUnitBlueprint> bp[limit];
    SimConsoleContext view;
    UserOrderContext orders{driver,db,view};
    UserWorldView world{orders};
    WorldOrderServices services;
    struct Control final : CScriptObject {
        gpg::RType* GetClass() const override { return gpg::RTYPE_Of<CScriptObject>(); }
        gpg::RRef GetDerivedObjectRef() override { return {this,GetClass()}; }
    } widget;
    UserWorldInput input{world,services,widget};
    BuildTemplate placement;
    Console registry;
    UserOrderConsole console{registry,view};
    void Broadcast(const CMessage&) override { std::abort(); }
    int NextBlueprintOrdinal() override { return 0; }
    LuaObject GetBlueprint(lua_State*,int) override { return {}; }
    void Output(const char* text) override { Print(text); }
    Native() : CClientManagerImpl(0,0,false) {
        Check(!ui.Run(setup,"@ui"));
        view.lua=ui.Get();
        services.buildTemplate=&placement;
        for (auto* name:{generate,clear}) {
            auto* cmd=registry.Find(name);
            Check(cmd && Console::Get().Find(name));
            std::printf("%s %s\n",cmd->Name(),cmd->Help());
        }
        AddConsoleOutputHandler(*this);
    }
    void Begin(bool active) {
        view.session=active?&driver:nullptr;
        placement.ClearTemplate();
        placement.Add({{1.5f,2,3},18,"existing"});
        placement.mWidth=2;
        placement.mHeight=3;
    }
    void Add(U k,const Item& item) {
        auto& b=bp[k];
        if (!b) b=std::make_unique<RUnitBlueprint>("entry",this);
        b->mBlueprintId=item.name;
        b->mFootprint.mSizeX=item.x;
        b->mFootprint.mSizeZ=item.z;
        auto& physics=b->mPhysics;
        physics.mSkirtOffsetX=item.skirt[0]; physics.mSkirtOffsetZ=item.skirt[1];
        physics.mSkirtSizeX=item.skirt[2]; physics.mSkirtSizeZ=item.skirt[3];
        auto& u=units[k];
        u.mBlueprint=b.get();
        u.mUnitVariable.mMovement=ERuleBPUnitMovementType(item.movement);
        u.mUnitVariable.mUnknown04[0]=int(item.index);
        u.mPosition={item.point.x,item.point.y,item.point.z};
        u.mDead=item.dead;
        view.selected.try_emplace(k,&u);
    }
    void Execute(const char* text) {
        registry.Execute(text);
        const auto& v=placement.mTemplate;
        Summary(U(v.size()),U(v.capacity()),v.IsInline(),placement.mWidth,placement.mHeight);
        for (auto& e:v) Row({e.offset.x,e.offset.y,e.offset.z},e.index,e.name.c_str());
    }
    void Release(U) { view.selected.clear(); }
};
} // namespace templategen
int main(int argc,char** argv) {
    Moho::MainThreadDispatcher().RegisterCurrentThread();
    return templategen::Run<templategen::Native>(argc>1?std::atoi(argv[1]):512);
}
