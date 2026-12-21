#include "bvser.h"
#include "taskcounts.h"
#include "vector_unwind.h"
#include "vector_length.h"
#include "../blipstore_fixture.h"

namespace blipstore {
using bvser32::Word;
struct Vector { U proxy=0,first=0,last=0,limit=0; };
struct Original {
    Vector v[3];
    U refs[3][3]{{0,1,1},{0,1,1},{0,1,1}};
    void Counter(U n) {
        U p=Call(0x682610);
        Word(p+0x24)=n;
        Call(0x680e70);
        Out(Word(p+0x24));
        Word(p+0x24)=0;
    }
    void Resize(U k,U n) { Call(0x680eb0,{0,0,0,0,P(&v[k])},{n}); }
    void Start(U k,U n,U room) {
        auto a=P(&v[k]);
        Call(0x680e90,{a});
        if (room) Check(Call(0x682770,{room,0,0,0,0,a})&255);
        Resize(k,n);
    }
    void Set(U j,Row r) {
        U p=v[0].first+j*52;
        Word(p)=r.visible;Word(p+4)=r.flags;Word(p+8)=r.mesh;
        U active[]{r.scm,r.first,r.last};
        for (U i=0;i<3;++i) if (active[i]) {
            Word(p+12+8*i)=1;
            Word(p+16+8*i)=P(refs[i]);
            ++refs[i][1];
        }
        Word(p+36)=r.hp;Word(p+40)=r.max;Word(p+44)=r.progress;Word(p+48)=r.dead;
    }
    void Copy() {
        U a=P(&v[2]);
        Check(Call(0x687c90,{0,P(&v[0])},{a})==a);
    }
    void Assign(U to,U from) {
        U a=P(&v[to]);
        Check(Call(0x687d40,{0,0,0,0,a},{P(&v[from])})==a);
    }
    void Insert(U pos,U n,U src) {
        U a=v[0].first;
        Call(0x684370,{},{P(&v[0]),a+52*pos,n,a+52*src});
    }
    void Show(U k) {
        const auto& a=v[k];
        Out((a.last-a.first)/52);
        for (auto& ref:refs) Out(ref[1]);
        for (U p=a.first;p!=a.last;p+=52) {
            for (U j=0;j<3;++j) Check(Word(p+16+j*8)==(Word(p+12+j*8)?P(refs[j]):0));
            Row r{Word(p)&255,Word(p+4),Word(p+8),Word(p+12),Word(p+20),Word(p+28),
                  Word(p+36),Word(p+40),Word(p+44),Word(p+48)&255};
            r.Show();
        }
    }
    void End() {
        for (auto& a:v) Call(0x680ea0,{P(&a)});
        for (auto& ref:refs) Out(ref[1]);
    }
    void Contacts(U i) {
        Vector source,copy,target;
        auto a=P(&source),b=P(&copy),c=P(&target);
        U count=i%15,token=0;
        if (i&1) Check(Call(0x683250,{0,0,0,0,18,c})&255);
        Call(0x681be0,{(i/3)%8,0,c});
        for (U j=0;j<count;++j) {
            U id=(j*3+i)%11;
            Check(Call(0x681000,{P(&token)},{id})==P(&token));
            Call(0x681c50,{0,0,a,0,0,P(&token)});
        }
        if (count && i%3) {
            U at=i%(count+1),copies=1+i%3;
            if (i&4) Call(0x684a90,{0,a},{count+8});
            Call(0x684b90,{copies},{a,source.first+4*at,source.first+4*(count-1)});
        }
        Check(Call(0x687eb0,{},{b,a})==b);
        for (U p:{a,b,c}) {
            Check(Call(0x687f70,{},{p,p})==p);
            if (p==c) Check(Call(0x687f70,{},{p,a})==p);
            Out((Word(p+8)-Word(p+4))/4);
            for (U t=Word(p+4);t!=Word(p+8);t+=4) Out(Word(t));
        }
        U data=copy.first,cap=copy.limit;
        Call(0x681ce0,{},{b});
        Check(copy.first==data && copy.last==data && copy.limit==cap);
        Check(Call(0x687f70,{},{a,b})==a && source.last==source.first);
        Call(0x681b90,{0,0,0,0,a});
        Call(0x6832a0,{0,0,0,0,b});
        Call(0x681b90,{0,0,0,0,c});
        for (auto& item:{source,copy,target}) Check(!item.first && !item.last && !item.limit);
    }
};
} // namespace blipstore

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    taskcounts32::Prepare();
    vector32::Cleanup(0x684110,{0x684218});
    vector32::Cleanup(0x684370,{0x684538,0x684614});
    vector32::Cleanup(0x687c90,{0x687d1f});
    vector32::Cleanup(0x687eb0,{0x687f59});
    vector32::LengthError(0x6846b0);
    int rc=blipstore::Run<blipstore::Original>(argc,argv);
    HookJump(0xf0dc2a,reinterpret_cast<void*>(vector32::CaptureAlignedThrow));
    Call(0x6846b0);
    blipstore::Check(vector32::captured);
    return rc;
}
