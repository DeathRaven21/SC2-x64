#include "specialdirs_native.h"

namespace specialdirs {
struct Native : Environment {
    bool Parse(const char* text,int& value) {
        ESpecialFileType type=ESpecialFileType(value);
        bool ok=SPECIAL_ParseFileType(text,type);
        value=int(type);
        return ok;
    }
    bool Enabled() { return paths.DLCEnabled(); }
    std::string Part(U k) {
        auto* L=state.Get();
        auto result=k==0?paths.SaveGames(L):k==1?paths.Replays(L):
                    k==2?paths.ReplayExtension():paths.SaveExtension(k==4);
        Check(!lua_gettop(L));
        return result;
    }
};
} // namespace specialdirs
int main(int argc,char** argv) { return specialdirs::Cases<specialdirs::Native>(argc,argv); }