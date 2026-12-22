#include "../src/moho/UISceneLabelFont.h"
#include "../src/moho/UISceneEdit.h"
#include "../src/moho/LanguageSettings.h"
#include "../src/moho/Localization.h"
#include "../src/moho/ScriptState.h"
#include "gpg/Bdf.h"
using BaseIO=gpg::BdfIO;
using File=gpg::Bdf;
#include "editinit_fixture.h"
extern "C" {
#include <lua.h>
}

namespace editinit {
using namespace Moho;
using namespace Moho::ui;
struct Native {
    ScriptState vm;
    SceneFonts fonts;
    Scene scene;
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
        Check(item && item->kind==Kind::Edit && item->enabled);
        auto& s=item->style;
        auto& data=s.widget.Edit();
        Check(s.color==c.Color() && s.shadow==bool(c.Shadow()));
        Check(data.highlight==c.Background() && data.selectedColor==c.Selected() &&
              data.caretColor==c.Caret());
        Check(data.period==c.Period() && data.low==c.Low() && data.high==c.High());
        Bind(s.font.c_str());
        Measure(s.text.c_str());
        auto& caret=data.caret;
        Box(s.text.c_str(),caret.cursor,caret.first,caret.visible,caret.limit,s.opacity);
        Element copy=*item;
        auto edit=EditBox(copy);
        edit.SelectAll();
        edit.Clear();
        Check(copy.style.text.empty() && s.text==c.Input() && &edit.c!=&caret);
        Check(caret.cursor==EditBox(*item).Length() && !caret.Selected());
        copy=*item;
        EditBox(copy).SetText("replaced");
        Check(s.text==c.Input() && (&copy.style.widget.Edit()!=&data));
        Element spare;
        Check(!spare.style.widget.GetEdit());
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
} // namespace editinit
int main(int argc,char** argv) { return editinit::Run<editinit::Native>(argc,argv); }