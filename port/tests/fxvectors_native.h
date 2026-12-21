#pragma once
#include "blueprint_types.h"
#include "fxvectors_fixture.h"
#include "../src/moho/EffectVectors.h"
#include "gpg/Archive.h"

namespace fxvectors {
using namespace Moho;
using namespace gpg;
using Floats=fastvector<float>;
using Textures=managed_fastvector<ParticleTexturePtr>;

template<class T,class V> inline void Size(V& v,U n) {
    auto* index=RTYPE_Of<V>()->IsIndexed();
    Check(index);
    index->SetCount(&v,n);
    Check(index->GetCount(&v)==int(n));
    for (U i=0;i<n;++i) {
        auto ref=index->SubscriptIndex(&v,i);
        Check(ref.mObj==&v[i] && ref.mType==RTYPE_Of<T>());
    }
}
inline void Assign(Floats& f,Textures& t,Data d) {
    Size<float>(f,d.Floats());
    Size<ParticleTexturePtr>(t,d.Textures());
    CParticleTexture* pointers[4]{};
    for (U j=0;j<d.Floats();++j) {
        Check(!f[j]);
        U bits=d.Bits(j);
        std::memcpy(&f[j],&bits,sizeof(bits));
    }
    for (U j=0;j<d.Textures();++j) {
        Check(!t[j]);
        U group=d.Id(j);
        if (!group) continue;
        auto& tex=pointers[group];
        if (!tex) tex=new CParticleTexture(d.Name(group).c_str());
        t[j].reset(tex);
    }
}
inline void Verify(const Floats& f,const Textures& t,Data d) {
    Check(f.size()==d.Floats() && t.size()==d.Textures());
    for (U j=0;j<d.Floats();++j) {
        U bits;
        std::memcpy(&bits,&f[j],sizeof(bits));
        Check(bits==d.Saved(j));
    }
    CParticleTexture* pointers[4]{};
    for (U j=0;j<d.Textures();++j) {
        auto* tex=t[j].get();
        auto group=d.Id(j);
        if (!group) { Check(!tex); continue; }
        if (!pointers[group]) pointers[group]=tex;
        Check(tex && tex==pointers[group] && tex->GetName()==d.Name(group));
        Check(tex->mRefCount==int(d.Uses(group)));
    }
    if (pointers[1] && pointers[2]) Check(pointers[1]!=pointers[2]);
}
} // namespace fxvectors
