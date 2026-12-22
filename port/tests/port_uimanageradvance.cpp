#include "mauiframe_native.h"
#include "scm_fixture.h"
#include "../src/moho/UIManager.h"
#include "../src/moho/MauiCursorLua.h"
#include "../src/moho/D3DResources.h"
#include "../src/moho/UIState.h"
#include "../src/moho/UIConsole.h"
#include "../src/moho/SimConsoleCommands.h"
#include "../src/moho/StatValues.h"
#include "../src/moho/ScmFactory.h"
#include "../src/moho/CommandFeedback.h"
#include "uimanageradvance_fixture.h"

namespace mauitest {
struct Native final : FrameRoot,ResourceFactoryHost {
    struct Resources final : ID3DDeviceResources {
        CursorSheet LoadTexture(const char*,ResourceWatcher*,bool) override { std::abort(); }
        CursorSheet LoadCachedTexture(const char*,ResourceWatcher*,bool) override { std::abort(); }
    } resources;
    MauiCursorHost service{resources};
    MauiCursorLua cursors{vm.Get(),service};
    Console registry;
    SimConsoleContext view;
    UIConsole console{registry,view};
    UIState state{console,registry,vm.Get()};
    UIWindow windows[2];
    EngineStats stats;
    CommandFeedback feedback{*this};
    CUIManager& m=CUIManager::Get();
    void Register(ResourceFactoryBase&) override {}
    void Unregister(ResourceFactoryBase&) override {}
    std::shared_ptr<void> Get(const char* path,ResourceWatcher*,gpg::RType*) override {
        Check(!std::strcmp(path,"private.scm"));
        return RScmResource::Create(path,gpg::CopyMemBuffer(scmtest::file.data(),U(scmtest::file.size())));
    }

    void Begin(U i) {
        CommandBlip b;
        b.mesh="private.scm";
        feedback.Add(b,-1);
        stats.mFrame=int((i&4)?0x7fffffffu:i);
        if (i%4) {
            for (U j=1;j<i%4;++j) m.AddWindow(&windows[j-1],nullptr);
            Check(m.Reset(vm.Get(),state));
        }
        if (i&1) {
            service.display=[](bool show) { std::printf("cursor%u ",U(show)); };
            Run("cursor={} assert(_c_CreateCursor(cursor,nil,false)==cursor) SetCursor(cursor)");
            Check(m.Cursor());
        }
    }
    void Step(U i,float seconds) {
        auto& a=*stats.GetItem("counter");
        auto& b=*GetFloatStat(stats,"size");
        auto& c=*GetStringStat(stats,"stage");
        SetStatValue(a,int(i%17)-7);
        SetStatValue(b,float(i%75)/8);
        SetStatValue(c,std::string(i%2?"loading":"ready"));
        SetStatMode(a,EPulseMode(pulseModes[i%3]));
        SetStatMode(b,EPulseMode(pulseModes[(i+1)%3]));
        SetStatMode(c,EPulseMode(pulseModes[(i+2)%3]));
        stats.mLogging=i%3!=1;
        if (auto* cursor=m.Cursor()) {
            if (i&2) cursor->Hide();
            else cursor->Show();
        }
        int top=lua_gettop(vm.Get());
        m.Advance(seconds,{},feedback,stats);
        Check(lua_gettop(vm.Get())==top);
        U n=unsigned(a.mHistory.size());
        Trace(i,Bits(m.Elapsed()),Bits(feedback.Markers().front().age),stats.mFrame,a.mValue,a.mPrevValue,
              n,n?U(a.mHistory.back().frame):0,n?Bits(a.mHistory.back().value):0);
    }
    void Finish() { CUIManager::Destroy(); }
};
} // namespace mauitest
int main(int argc,char** argv) {
    Moho::SCM_RegisterReflection();
    scmtest::Generate(12);
    return mauitest::AdvanceCases<mauitest::Native>(argc,argv);
}