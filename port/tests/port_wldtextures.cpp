#include "WldMap.h"
#include "D3DResources.h"
#include "wldtextures_fixture.h"

namespace wldtextures {
using namespace Moho;
struct Item : DeferredResource {
    U when=0;
    bool IsReady() const override { return clockTick>=when; }
    const char* GetName() const override { return ""; }
};
struct Native : ID3DDeviceResources {
    std::vector<Item*> pending;
    CWldMap map;
    std::shared_ptr<ID3DTextureSheet> LoadTexture(const char*,ResourceWatcher*,bool) override {
        std::abort();
    }
    std::shared_ptr<DeferredResource> RequestTexture(const char* name) override {
        auto item=std::make_shared<Item>();
        item->when=Request(name);
        if (!item->when) item.reset();
        pending.push_back(item.get());
        return item;
    }
    void Load(std::vector<std::string> names,bool viaCallback) {
        auto count=names.size();
        auto wait=[&](unsigned ms) {
            Require(names.empty());
            Advance(ms);
        };
        if (viaCallback) {
            std::function<bool()> worker=[&] { return map.PreloadTextures(names,this,wait); };
            auto copy=worker;
            auto moved=std::move(copy);
            Require(moved());
            moved={};
        } else Require(map.PreloadTextures(names,this,wait));
        Require(names.empty() && map.mHandles.size()==requests && map.mHandles.capacity()>=count);
        for (U i=0;i<requests;++i) {
            auto& handle=map.mHandles[i];
            Require(handle.mData.get()==pending[i] && handle.IsReady());
            Require(!pending[i] || handle.mData.use_count()==1);
        }
    }
};
} // namespace wldtextures

int main(int argc,char** argv) { return wldtextures::Run<wldtextures::Native>(argc,argv); }
