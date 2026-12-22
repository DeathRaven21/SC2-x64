#include "UISceneListDraw.h"
#include "../src/moho/ScriptState.h"
#include "gpg/Bdf.h"
using BaseIO=gpg::BdfIO;
using File=gpg::Bdf;
#include "listdraw_fixture.h"
extern "C" {
#include <lua.h>
}

namespace listdraw {
using namespace Moho;
using namespace Moho::ui;
struct Native {
    ScriptState vm;
    SceneFonts fonts;
    Scene scene;
    struct Font {
        U id;
        float height=0,ascent=0,externalLeading=0;
        const Font& Metrics() const { return *this; }
        float Width(const char* value) const { return labelinit::Measure(value); }
    };
    ListBox list;
    std::shared_ptr<Font> owners[3]{nullptr,std::make_shared<Font>(Font{1}),std::make_shared<Font>(Font{2})};
    SceneListFont<std::shared_ptr<Font>> face;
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
        Check(item && item->kind==Kind::List && item->enabled);
        for (U id=1;id<=2;++id) {
            owners[id]->height=c.HeightOf(id);
            owners[id]->ascent=c.AscentOf(id);
            owners[id]->externalLeading=c.LeadingOf(id);
        }
        auto& s=item->style;
        Check(s.list.selection==bool(c.SelectedFlag()) && s.list.hover==bool(c.HoverFlag()));
        Check(s.color==c.Color(0) && s.list.background==c.Color(1));
        Check(s.list.selectedColor==c.Color(2) && s.list.selectedBackground==c.Color(3));
        Check(s.list.hoverColor==c.Color(4) && s.list.hoverBackground==c.Color(5));
        Bind(s.font.c_str());
        list.element=item;
        list.trackHover=s.list.hover;
        Check(list.selected==-1 && list.hover==-1 && !list.first && item->style.opacity==1);
        for (int j=0;j<c.Count();++j) Check(list.Append(c.Line(j).c_str())==U(j));
        list.selected=c.Selected();list.hover=c.Hover();list.first=U(c.Start());
    }
    void Draw() {
        using V=TextureVertex;
        auto metrics=face.Metrics();
        list.font=face.font?&metrics:nullptr;
        DrawList(*list.element,list,face.Ascent(),Emit,
            [](U texture,const V& a,const V& b,const V& c,const V& d) {
                Quad(texture,&a,&b,&c,&d);
            });
        list.font=nullptr;
    }
    void Report() const {
        State(face.key.c_str(),face.family.c_str(),face.size,face.font?face.font->id:0,
              U(owners[1].use_count()),U(owners[2].use_count()));
        Metrics(list.selected,list.hover,list.first,Bits(face.Height()),Bits(face.Ascent()));
    }
    void Close() {
        list={};
        face={};
        Check(owners[1].use_count()==1 && owners[2].use_count()==1);
        Check(!lua_gettop(vm.Get()));
    }
};
} // namespace listdraw
int main(int argc,char** argv) { return listdraw::Run<listdraw::Native>(argc,argv); }