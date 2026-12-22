#include "script_state.h"
#include "vector_unwind.h"
#include "game_finder.h"
#include "gsm_game.h"
#include "../steampublish_fixture.h"

namespace steampublish {
using gamefinder32::Word;
using gamefinder32::B;
inline bool __thiscall Put(void*,Id id,const char* key,const char* value) {
    return Data::Put(id,key,value);
}
struct Original {
    static void Publish(Data& data) {
        alignas(8) U raw[0x660/4]{};
        U owner=P(raw);
        gamefinder32::trial=&data;
        B(0x18f2340)=data.enabled();
        Word(owner)=data.state();
        Word(owner+0x20)=data.rating();
        Word(owner+0x38)=floats::Bits(data.range());
        Word(owner+0x1f8)=U(data.ladder());
        Word(owner+0x35c)=U(data.key());
        Word(owner+0x360)=U(data.key()>>32);
        gsmgame::Record record;
        U game=P(&record);
        gsmgame::Transfer(game,data.i,false);
        B(game+0xd1)=data.i%7!=3;
        auto tags=data.tags();
        Call(0x405770,{0,game+0x160},{P(tags.data()),U(tags.size())});
        Word(game+0x1a0)=data.type();
        B(game+0x1b7)=(data.i/3)%2;
        Call(0xb019b0,{0,game},{owner});
    }
};
} // namespace steampublish
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    ClassicLocale32 locale;
    script32::Runtime runtime;
    bvser32::Redirect();
    vector32::Cleanup(0xac00e0,{0xac0161});
    vector32::Cleanup(0xac03c0,{0xac042d});
    script32::State state;
    bvser32::Word(0x18ca654)=P(state.wrapper);
    matchmeta::Verify(!state.Run(matchmeta::setup) && !state.Run("prepare(13)"));
    SetImport(0x10c5b28,reinterpret_cast<void*>(gamefinder32::Match));
    SetImport(0x10c5b30,reinterpret_cast<void*>(gamefinder32::User));
    gamefinder32::user=P(gamefinder32::userSlots);
    gamefinder32::userSlots[2]=gamefinder32::Func(gamefinder32::UserId);
    gamefinder32::match=P(gamefinder32::matchSlots);
    gamefinder32::matchSlots[19]=gamefinder32::Func(steampublish::Put);
    auto result=steampublish::Run<steampublish::Original>(argc,argv);
    if (auto p=bvser32::Word(0x18ca650)) Call(0xabea70,{0,p},{1});
    bvser32::Word(0x18ca650)=bvser32::Word(0x18ca654)=0;
    return result;
}
