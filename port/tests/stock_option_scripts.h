#pragma once
#include "../src/moho/GameLightFx.h"
#include "../src/moho/GameLightFxLua.h"
#include "../src/moho/HudController.h"
#include "../src/moho/HudControllerLua.h"
#include "../src/moho/Joystick.h"
#include "../src/moho/LuaCallObserver.h"
#include "../src/moho/MoviePlayback.h"
#include "../src/moho/RangeOverlayLua.h"
#include "../src/moho/StrategicView.h"
#include "../src/moho/UserOptions.h"
#include <cstdio>
#include <string_view>

namespace stockplay {
// OptionsLogic.Apply(true) runs the shipped setters in one Lua call.
// A missing service can interrupt that loop before the camera or audio
// settings are reached. Keep its UI owners alive for the whole menu.
struct OptionScripts {
    Moho::ui::HudControllerHost owner;
    Moho::ui::HudController hud{owner};
    Moho::ui::HudControllerLuaHost tips;
    Moho::StrategicView strategic;
    Moho::RangeOverlaySession overlays;
    Moho::GameLightFx lights;
    Moho::Joystick pad;

    explicit OptionScripts(Moho::ui::SceneRuntime& runtime):owner(runtime) {
        tips.hud=&hud;
    }

    void Bind(lua_State* L,Moho::MoviePlayback& playback) {
        using namespace Moho;
        auto present=[L](const char* key) {
            lua_getglobal(L,key);
            bool bound=lua_isfunction(L,-1);
            lua_pop(L,1);
            return bound;
        };
        LuaInitGroups groups;
        ui::HudControllerBindings controls(groups,&tips);
        StrategicViewLuaBindings view(groups,strategic);
        RangeOverlayLuaBindings ranges(groups,&overlays);
        GameLightFxBindings effects(groups,lights);
        MoviePlaybackLuaBindings movies(groups,playback);
        // Do not replace the mission's movie, command or input handlers.
        for (auto* group:{&groups.core,&groups.user}) {
            for (auto* form=group->First();form;form=form->Next()) {
                std::string_view key=form->Name();
                if (key=="UIShowToolTips" || key=="UIEnableStrategicView" ||
                    key=="SetOverlayFilters" || key=="LightFxEnable" ||
                    key=="UIMoviePlaybackEnableSubtitles") {
                    if (!present(form->Name())) form->Apply(L);
                }
            }
        }
        if (!present("EnableVibrations") && !present("DisableVibrations")) pad.Bind(L);
    }

    bool Apply(lua_State* L) {
        struct Watch final : Moho::LuaCallObserver {
            bool failed=false;
            void OnError(const char* method,const char* message) noexcept override {
                failed=true;
                std::fprintf(stderr,"Applying options in %s failed (%s)\n",method,message);
            }
        } watch;
        Moho::ApplyUserOptions(L);
        return !watch.failed;
    }
};
} // namespace stockplay
