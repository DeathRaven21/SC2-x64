#pragma once
#include "gsmplayer_fixture.h"
#include "../src/moho/GSMPlayerData.h"
#include "gpg/Archive.h"

namespace gsmplayer {
inline void Transfer(GSMPlayerData& v,U i,bool checking) {
    Fields(i,[&](U,auto value,auto member) {
        if (checking) Check(member(v)==value);
        else member(v)=value;
    });
}
inline void Runtime(GSMPlayerData& v,bool checking) {
    if (checking) {
        Check(v.mUnknown08 && v.mUnknown3C);
        Check(v.mUnknown94==Moho::STIStringMap{{"local","transient"}});
    } else {
        v.mUnknown08=v.mUnknown3C=true;
        v.mUnknown94.emplace("local","transient");
    }
}
} // namespace gsmplayer
