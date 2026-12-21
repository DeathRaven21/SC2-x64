#include "../src/moho/LanguageSettings.h"
#include "../src/moho/ScriptState.h"
#include "uilanguage_fixture.h"
extern "C" {
#include <lua.h>
}

namespace languagetest {
using namespace Moho;
struct Native {
    ScriptState vm;
    LanguageSettings& settings=LanguageSettings::Get();
    static void Help(const LuaBinding& b) {
        std::printf("%s %s\n",b.name,b.Help());
    }
    Native() {
        for (auto& b:UILanguageBindings) Help(b);
        for (auto& b:SimLanguageBindings) Help(b);
        RegisterUILanguage(vm.Get());
        RegisterSimLanguage(vm.Get());
    }
    void Show() {
        Print(settings.subtitleChannel,settings.audioTrack,settings.whitespaceWrap,settings.GetLanguageId());
    }
    void Set(int sub,int track,bool wrap) {
        settings.SetSubtitleChannel(sub);
        settings.SetAudioTrack(track);
        settings.SetWhitespaceWrap(wrap);
    }
    void Run(const char* text) {
        if (vm.Run(text,"@lang") || lua_gettop(vm.Get())) {
            std::fprintf(stderr,"UI script: %s\n",lua_tostring(vm.Get(),-1));
            std::abort();
        }
    }
    void Direct() {
        auto* L=vm.Get();
        lua_pushstring(L,"-41.75");
        for (auto& b:UILanguageBindings) Require(!b.callback(L));
        for (auto& b:SimLanguageBindings) Require(b.callback(L)==int(&b==SimLanguageBindings));
        Require(lua_gettop(L)==2 && !lua_toboolean(L,-1));
        lua_settop(L,0);
        Show();
    }
    void User() {
        ScriptState user;
        Help(SimLanguageBindings[0]);
        RegisterUserPlatform(user.Get());
        RegisterUILanguage(user.Get());
        Require(!user.Run("assert(IsXbox()==false and HasLocalizedVO==nil) UISetLanguageId('fr')","@user"));
        Require(user.Run("UISetLanguageId(false)","@bad")!=0);
        Show();
    }
};
}
int main(int argc,char** argv) { return languagetest::Run<languagetest::Native>(argc,argv); }
