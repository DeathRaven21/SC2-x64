#include "fxvectors_native.h"
#include "../src/gpg/FloatMath.h"
#include <algorithm>

namespace fxvectors {
struct Native {
    RType *floats,*textures;
    Native() {
        EFFECT_RegisterVectors();
        EFFECT_RegisterVectors();
        SER_RunHelpers();
        floats=bptest::Describe<Floats>();
        textures=bptest::Describe<Textures>();
    }
    template<class A> void Transfer(A& a,Data d) {
        constexpr bool read=std::is_same_v<A,BinaryReadArchive>;
        EffectParameters f;
        EffectTextures t;
        Check(f.capacity()==26 && t.capacity()==3);
        if (read && d.i%3) Assign(f,t,{d.i+19});
        if (!read) {
            Assign(f,t,d);
            if (d.i%3) t.reserve(15);
        }
        RRef owner{};
        for (U pass=0;pass<2;++pass) {
            void* p=pass?static_cast<void*>(&t):static_cast<void*>(&f);
            auto* type=pass?textures:floats;
            if constexpr (read) {
                if (d.i%4==1) type->mSerLoad(&a,p,0,&owner);
                else a.Read(type,p,&owner);
            } else {
                if (d.i%4==1) type->mSerSave(&a,p,0,&owner);
                else a.Write(type,p,&owner);
            }
            if (d.i<2) bptest::Lexical(type,p);
        }
        if (read) Verify(f,t,d);
        if (read && d.Floats()>3) {
            f.reserve(48);
            Check(f.capacity()==48);
            float copy[3]{};
            std::transform(f.begin(),f.begin()+3,copy,gpg::LoadX87);
            auto bits=[](float value) { U u; std::memcpy(&u,&value,4); return u; };
            for (U j=0;j<3;++j) Check(bits(copy[j])==d.Saved(j));
            f.EraseRange(f.begin()+1,f.begin()+3);
            Check(bits(f[1])==d.Saved(3) && f.size()==d.Floats()-2);
            std::copy_n(f.begin(),2,copy);
            Check(bits(copy[0])==d.Saved(0) && bits(copy[1])==bits(f[1]));
        }
        if (d.Textures()>3) {
            auto* last=t[2].get();
            t.EraseRange(t.begin(),t.begin()+2);
            Check(t[0].get()==last && t.size()==d.Textures()-2);
        }
        if (!t.empty()) t[0].reset();
        t.ResetStorage();
        f.ResetStorage();
        Check(!f.size() && !t.size() && t.IsInline() && f.capacity()==26 && t.capacity()==3);
    }
    void Save(FILE* f,U n) {
        for (U i=0;i<n;++i) {
            anires::sequence=i;
            BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
            Transfer(a,{i});
        }
    }
    void Load(FILE* f,U n) {
        for (U i=0;i<n;++i) {
            anires::sequence=i;
            BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
            Transfer(a,{i});
        }
    }
};
} // namespace fxvectors
int main(int argc,char** argv) {
    return anires::Run<fxvectors::Native>(argc>1?std::atoi(argv[1]):512,"fxvectors64.tmp");
}
