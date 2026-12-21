#include "ai_brain_lua.h"
#include "../ainets_fixture.h"

namespace neural {
using bvser32::Word;
struct Name {
    U v[7]{};
    explicit Name(const char* key) {
        U n=std::strlen(key);
        if (n<16) {
            std::memcpy(v+1,key,n+1);
            v[6]=15;
        } else {
            v[1]=Call(0xefe00e,{},{n+1});
            std::memcpy(reinterpret_cast<void*>(v[1]),key,n+1);
            v[6]=n;
        }
        v[5]=n;
    }
    U Method(U fn,U brain) {
        return Call(fn,{0,0,0,0,0,brain},{v[0],v[1],v[2],v[3],v[4],v[5],v[6]});
    }
    U Add(U brain,U inputs,U hidden,U outputs) {
        return Call(0x62f940,{},{brain,v[0],v[1],v[2],v[3],v[4],v[5],v[6],inputs,hidden,outputs});
    }
};
struct Owned {
    U rng[625]{},sim[0xb70/4]{};
    aibrain32::Brain brain;
    Owned() {
        Call(0x411580,{91286,0,P(rng)});
        sim[0x924/4]=P(rng);
        brain.At(0xcc)=P(sim);
    }
    U Find(const char* key) { return Name(key).Method(0x62fa50,P(&brain)); }
    void Change(const char* key,U nIn,U nHidden,U nOut,bool remove) {
        auto old=Find(key);
        Print(unsigned(old!=0));
        if (remove) {
            Name(key).Method(0x62fae0,P(&brain));
            Check(!Find(key));
            // Erasing the old raw pointer leaves ownership to the caller.
            if (old) {
                Call(0x667a30,{},{old});
                Call(0xbbc8a0,{},{old});
            }
        } else {
            auto p=Name(key).Add(P(&brain),nIn,nHidden,nOut);
            Check((!old || old==p) && Word(p+4)==P(sim));
            Check(!std::strcmp(reinterpret_cast<stats32::Text*>(p+8)->c_str(),key));
            Check(Find(key)==p);
        }
    }
    void State() {
        U head=brain.At(0x7c);
        Print(brain.At(0x80));
        Print(rng[624]);
        for (U p=Word(head);p!=head;Call(0x636180,{0,0,P(&p)})) {
            std::printf("[%s]",reinterpret_cast<stats32::Text*>(p+12)->c_str());
            U net=Word(p+0x28);
            for (U offset:{0x2c,0xd0,0x174}) Print(Word(net+offset));
            Print(Word(Word(net+0x140)));
        }
    }
};
} // namespace neural

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    aibrain32::Setup();
    return neural::TestBrain<neural::Owned>(argc,argv);
}
