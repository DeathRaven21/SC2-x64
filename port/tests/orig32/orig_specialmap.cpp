#include "statvalues.h"
#include "bvser.h"
#include "vector_length.h"
#include "../specialmap_fixture.h"

namespace specialmap {
using bvser32::Word;
struct Original {
    U tree[3]{};
    U Address() { return P(tree); }
    Original() {
        // The save/replay menu uses the 0xa475a0 constructor while
        // GetSpecialFiles uses the equivalent body at 0xa486c0.
        static bool menu=false;
        menu=!menu;
        Call(menu?0xa475a0:0xa486c0,{0,0,0,0,Address()});
        Check(tree[1] && !tree[2] && Word(tree[1])==tree[1]);
    }
    ~Original() {
        Call(0xa43680,{Address()});
        Check(!tree[1] && !tree[2]);
    }
    U Count() const { return tree[2]; }
    void Add(const std::string& key,const std::string& name) {
        stats32::Text profile{},file{};
        stats32::Init(profile,key.c_str());
        stats32::Init(file,name.c_str());
        U names=Call(0xacd400,{0,P(&profile)},{Address()});
        Call(0x414940,{names},{P(&file)});
        U it=0;
        Check(Call(0xacd7c0,{Address(),0,0,0,P(&it),P(&profile)})==P(&it) && it+40==names);
        // Also use the entry without a hint. It must not replace the value.
        U same[2]{};
        Check(Call(0xacd870,{},{Address(),P(same),it+12})==P(same) && same[0]==it && !(same[1]&255));
        Check(stats32::Take(profile)==key && stats32::Take(file)==name);
    }
    U At(U k) const {
        U p=Word(tree[1]);
        for (U i=0;i<k;++i) Call(0xa48750,{0,0,P(&p)});
        return p;
    }
    static const char* Str(U p) { return reinterpret_cast<stats32::Text*>(p)->c_str(); }
    void Show() const {
        const U head=tree[1],root=Word(head+4);
        U p=Word(head);
        std::printf("[%u",Count());
        if (Count()) Check(Call(0xa48bc0,{root})==p && Call(0xa48d60,{root})==Word(head+8));
        for (U i=0;i<Count();++i) {
            Check(p!=head);
            std::printf("|%s",Str(p+12));
            for (U q=Word(p+44);q<Word(p+48);q+=28) std::printf(":%s",Str(q));
            U prev=0;
            Check(Call(0xa48c50,{0,0,P(&p),0,P(&prev)})==P(&prev));
            Check(prev!=head);
        }
        Check(p==head);
        for (U i=0;i<Count();++i) {
            Call(0xacdc70,{0,0,P(&p)});
            std::printf(" %s",Str(p+12));
        }
        Check(p==Word(head));
        std::putchar(']');
    }
    void Erase(U a,U b) {
        U out=0,last=At(b);
        Check(Call(0xa48600,{0,0,0,0,Address(),P(&out)},{At(a),last})==P(&out));
        Check(out==last);
    }
    void Clear() { Call(0xa48b90,{Address()}); }
    static void Limit() {
        // Three nearby tiny entries have incidental raw-address matches
        // inside MOVSS encodings. Check the routines directly instead.
        U value=Call(0xa48810);
        Check(value==0xffffffffu/4 && Call(0xa48e10,{P(&value)})==value);
        U spare=Call(0xa49c40,{0,1});
        Check(spare!=0);
        Call(0xa48710,{spare});
        U info=Word(Word(0xacdbc6)+1);
        Check(Word(info+12)==1 && Word(Word(Word(info+16)+16)+12)==0xacdc3b);
        Check(Call(0xacdbb0)==0x5d1745d && Call(0xacdce0)==0x5d1745d);
        vector32::expectedMessage="map/set<T> too long";
        HookJump(0xf0dc2a,reinterpret_cast<void*>(vector32::CaptureThrow));
        U tree[3]{0,0,0x5d1745c};
        Call(0xacd970,{0,0,0,0,0,P(tree)});
        Check(vector32::captured);
    }
};
} // namespace specialmap
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    return specialmap::Cases<specialmap::Original>(argc,argv);
}