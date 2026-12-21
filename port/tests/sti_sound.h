#pragma once
#include "../src/moho/STISound.h"
#include "stisound_fixture.h"

namespace sounds {
using Moho::STISoundRequest;
inline void Fill(STISoundRequest& r,U i) {
    if (i%5==2 && r.mName.size()>4) r.mName[3]='\0';
    r.mKind=int(i%6);
    r.mPosition={FromBits(Float(i,0)),FromBits(Float(i,1)),FromBits(Float(i,2))};
    r.mUnknown2C=FromBits(Float(i,3));
    r.mArmy=Value(i,4);
    r.mHero=bool(i&1);
    r.mFlag35=bool(i&2);
    r.mEntity={Value(i,5)};
}
inline void Trace(const STISoundRequest& r) {
    Payload(r.mName.data(),U(r.mName.size()));
    Show(r.mKind);
    Show(Bits(r.mPosition.x));
    Show(Bits(r.mPosition.y));
    Show(Bits(r.mPosition.z));
    Show(Bits(r.mUnknown2C));
    Show(r.mArmy);
    Show(r.mHero+256*r.mFlag35);
    Show(r.mEntity.value);
}
} // namespace sounds
