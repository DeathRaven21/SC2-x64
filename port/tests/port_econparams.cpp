#include "../src/moho/EconomyOverlayParams.h"
#include "../src/moho/BatchFactory.h"
#include "../src/moho/BatchCache.h"
#include "../src/moho/ScriptState.h"
#include "econparams_fixture.h"
extern "C" {
#include <lua.h>
}

namespace econparams {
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
static U Label(const std::shared_ptr<CD3DBatchTexture>& texture) {
    if (!texture) return 0;
    auto& file=dynamic_cast<CD3DFileBatchTexture&>(*texture);
    Check(file.border==1 && texture.use_count()==1);
    return Label(file.Name().c_str());
}
} // namespace econparams
int main(int argc,char** argv) {
    using namespace econparams;
    Moho::BATCHTEXTURE_RegisterReflection();
    Host host;
    Moho::BatchTextureCache textures(&host);
    Moho::ScriptState vm;
    std::weak_ptr<Moho::CD3DBatchTexture> retained[3];
    int result;
    {
        Moho::draw::EconomyOverlayParams p;
        result=Run(argc,argv,[&](const std::string& script) {
            Check(!vm.Run(script,"@economy"));
            p.Load(vm.Get(),textures);
            Check(!lua_gettop(vm.Get()) && !vm.Run("assert(imports==1)","@verify"));
            Print(p.positiveColor);Print(p.negativeColor);
            Print(Label(p.left));Print(Label(p.mid));Print(Label(p.right));
            std::printf(" %s ",p.fontName.c_str());
            Print(U(p.fontSize));Print(p.energyTopOffset);Print(p.massTopOffset);
        });
        retained[0]=p.left;retained[1]=p.mid;retained[2]=p.right;
    }
    for (auto& h:retained) Check(h.expired());
    return result;
}
