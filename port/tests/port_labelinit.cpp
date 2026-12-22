#include "../src/moho/UISceneLabelFont.h"
#include "../src/moho/UISceneLabel.h"
#include "../src/moho/LanguageSettings.h"
#include "../src/moho/Localization.h"
#include "../src/moho/ScriptState.h"
#include "gpg/Bdf.h"
using BaseIO=gpg::BdfIO;
using File=gpg::Bdf;
#include "labelinit_fixture.h"
extern "C" {
#include <lua.h>
}

namespace labelinit {
using namespace Moho;
using namespace Moho::ui;
struct Native {
    ScriptState vm;
    SceneFonts fonts;
    Scene scene;
    SceneLabel label;
    std::shared_ptr<U> owners[3]{nullptr,std::make_shared<U>(1),std::make_shared<U>(2)};
    SceneLabelFont<std::shared_ptr<U>> face;
    Native() {
        SceneScriptHost host;
        host.state=vm.Get();
        Check(!vm.Run(setup,"@fixture"));
        host.script=[](lua_State* L,const char*,const LuaReference* env) {
            lua_getglobal(L,"fill");
            Check(env->Push());
            return !lua_pcall(L,1,0,0);
        };
        Check(fonts.Load(host));
    }
    void Bind(const char* name) {
        face.Resolve(name,fonts,[this](int size,const char* key) { return owners[Acquire(size,key)]; });
    }
    void Open(Case c) {
        uiscene::Memory io;
        io.data=c.Make();
        File file(io);
        std::int64_t ticks=0;
        unsigned bytes=0;
        Check(!file.Load("ui",ticks,bytes) && scene.Load(file));
        auto* item=scene.Find(7u);
        Check(item && item->kind==Kind::Label && !item->enabled);
        auto& s=item->style;
        Check(s.color==c.Color() && s.wrap==bool(c.Wrap()) && s.localize==(c.Localize()==1));
        Bind(s.font.c_str());
        if (s.localize) s.text=LOC(vm.Get(),s.text.c_str());
        label.SetText(s.text,nullptr,false,item->rect.x1-item->rect.x0,s.wrap,Measure);
        std::printf(" {%s}",label.text.c_str());
        for (auto& line:label.lines) std::printf(" [%s]",line.c_str());
    }
    void Report() const {
        State(face.key.c_str(),face.family.c_str(),face.size,*face.font,
              U(owners[1].use_count()),U(owners[2].use_count()));
    }
    void Close() {
        face={};
        Check(owners[1].use_count()==1 && owners[2].use_count()==1);
        Check(!lua_gettop(vm.Get()));
    }
};
} // namespace labelinit
int main(int argc,char** argv) { return labelinit::Run<labelinit::Native>(argc,argv); }