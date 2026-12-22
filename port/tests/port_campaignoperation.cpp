#include "campaignmenu_native.h"
#include "scenemovie_native.h"
#include "campaignoperation_fixture.h"
#include "../src/moho/LuaTable.h"

namespace campaignoperation {
using namespace Moho;
struct Native : campaignmenu::Native {
    Native() {
        campaignmenu::Panel(screens[0],{std::begin(names),std::end(names)});
        state.menu=screens;
        state.completed.insert("SC2_CA_U03");
        host.prepare=[](ui::Element& e) {
            for (int j=0;j<4;++j) Prepared(e.style.textures[j].c_str());
        };
        host.preference=[&](const char* key) {
            std::printf(" pref(%s)",key);
            return LuaNil(vm.Get());
        };
        Check(!vm.Run(setup,"@setup"));
    }
    void Test(Case t) {
        auto* L=vm.Get();
        Check(!vm.Run(t.Script(),"@case"));
        lua_getglobal(L,"info");
        state.info=LuaObject(L,-1);
        lua_pop(L,1);
        state.faction=t.Faction();
        state.operation="PREV";state.index=2;
        host.controller=t.Controller();
        auto& node=*state.menu->Find("op_movie");
        node.visible=true;
        node.style.movieLoop=t.Loop();
        auto& title=state.menu->Find("t_op_title")->style.text;
        auto& body=state.menu->Find("t_op_text")->style.text;
        title.clear();body.clear();
        scenemovie::Sample data(t.i);
        MauiMovieHost movies{nullptr,[&]{return std::make_unique<scenemovie::Player>(data);}};
        ui::SceneMovie preview(node,&movies);
        host.preview=&preview;
        auto select=[&](int requested) {
            state.SelectOperation(requested);
            State(state.index,state.operation.c_str(),node.visible,preview.playing,preview.path.c_str(),
                  title.c_str(),body.c_str());
        };
        select(t.First());select(t.Second());
        if (t.Replace()) { Check(!vm.Run("changeMovie()","@new"));select(1); }
        Check(!vm.Run("clearMovies()","@clear"));
        select(0);
        host.preview=nullptr;
        lua_getglobal(L,"trace");
        std::printf(" %s",lua_tostring(L,-1));
        lua_pop(L,1);
        Check(!lua_gettop(L));
    }
};
} // namespace campaignoperation

int main(int argc,char** argv) { return campaignoperation::Run<campaignoperation::Native>(argc,argv); }