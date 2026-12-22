#include "MoviePlayback.h"
#include "UIScriptFlag.h"

namespace Moho {
namespace {
char moviesKey;

int Play(lua_State* L) {                                                       // 0xc89900, 0xc89970
    auto* playback=static_cast<MoviePlayback*>(LuaBindingContext(L));
    const char* names=LuaArgument(L,1).ToString();
    playback->Play(names?names:"",LuaArgument(L,2).ToBoolean());
    return 0;
}

int Finished(lua_State* L) {                                                   // 0xc89ad0, 0xc89b40
    // Both return paths clear the notification. A stale end event is
    // consumed before a scenario queues its next movie in Sync.PlayMovies.
    auto finished=ui::ReadFlag<std::atomic<bool>>(L,&moviesKey);
    lua_pushboolean(L,finished && finished->exchange(false));
    return 1;
}

int Subtitles(lua_State* L) {                                                  // 0xc89b90, 0xc89c00
    auto* playback=static_cast<MoviePlayback*>(LuaBindingContext(L));
    playback->Subtitles(LuaArgument(L,1).ToBoolean());
    return 0;
}

const LuaBinding play{"PlayMovies","PlayMovies - Plays a string movies specified by the parameter string.",Play};
const LuaBinding check{"UIAreMoviesFinished","UIAreMoviesFinished - Returns whether or not the movies are done playing.",Finished};
const LuaBinding subtitles{"UIMoviePlaybackEnableSubtitles","UIMoviePlaybackEnableSubtitles - Enables/Disables subtitles.",Subtitles};
} // namespace

void SetMovieFinishedSignal(lua_State* L,MovieFinished signal) {
    ui::BindFlag(L,&moviesKey,std::move(signal));
}

MovieFinishedBinding::MovieFinishedBinding(LuaInitGroups& groups,MovieFinished signal)
    :CScrLuaBinder(groups.core,check),mSignal(std::move(signal)) {}

void MovieFinishedBinding::Apply(lua_State* L) const {
    CScrLuaBinder::Apply(L);
    if (mSignal) SetMovieFinishedSignal(L,mSignal);
}

MoviePlaybackLuaBindings::MoviePlaybackLuaBindings(LuaInitGroups& groups,MoviePlayback& playback)
    :mPlay(groups.user,play,"<global>",nullptr,&playback),
     mSubtitles(groups.user,subtitles,"<global>",nullptr,&playback),
     mCheck(groups,playback.Signal()) {}
} // namespace Moho
