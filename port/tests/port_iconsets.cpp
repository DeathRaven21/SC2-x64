#include "../src/moho/BatchFactory.h"
#include "../src/moho/BatchCache.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/StrategicIconLoader.h"
#include "../src/moho/StrategicIcons.h"
#include "iconsets_fixture.h"
extern "C" {
#include <lua.h>
}

namespace iconsets {
using namespace Moho;
struct Host final : ResourceFactoryHost {
    void Register(ResourceFactoryBase&) override {}
    void Unregister(ResourceFactoryBase&) override {}
    std::shared_ptr<void> Get(const char*,ResourceWatcher*,gpg::RType*) override {
        unsigned char bytes[256]{};
        auto data=std::make_shared<SBatchTextureData>();
        if (!data->Assign(16,16,bytes,64)) std::abort();
        return data;
    }
};
static U Label(const draw::IconTexture& texture) {
    if (!texture) return 0;
    auto& file=dynamic_cast<CD3DFileBatchTexture&>(*texture);
    if (file.border) std::abort();
    return Label(file.Name().c_str());
}
} // namespace iconsets

int main(int argc,char** argv) {
    using namespace iconsets;
    Moho::BATCHTEXTURE_RegisterReflection();
    Moho::ICON_RegisterReflection();
    auto* type=dynamic_cast<gpg::REnumType*>(gpg::RTYPE_Of<Moho::EGenericIconType>());
    if (!type || type->mSize!=4 || type->IsEnumType()!=type) std::abort();
    std::printf("%s %s",type->GetName(),type->mPrefix);
    for (const auto& item:type->mEnums) std::printf(" %d %s",item.mValue,item.mName);
    std::puts("");
    auto item=Moho::GIT_NavalHL;
    for (auto* ptr:{&item,static_cast<Moho::EGenericIconType*>(nullptr)}) {
        auto ref=gpg::REF_Make(ptr);
        if (ref.mObj!=ptr || ref.mType!=type) std::abort();
    }
    Host host;
    Moho::BatchTextureCache textures{&host};
    Moho::ScriptState vm;
    Moho::draw::StrategicIconSet set;
    return Run(argc,argv,[&](const std::string& code) {
        if (vm.Run(code,"@strategic")) std::abort();
        Moho::draw::LoadGenericIcons(set,textures,vm.Get());
        Moho::draw::LoadStatusIcons(set,textures,vm.Get());
        if (lua_gettop(vm.Get()) || vm.Run("assert(imports==3)","@verify")) std::abort();
        for (const auto& file:set.generic) Print(Label(file));
        Print(Label(set.pause));
        Print(Label(set.stunned));
    });
}
