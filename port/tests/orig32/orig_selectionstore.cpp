#include "bvser.h"
#include "../selectionstore_fixture.h"

namespace store {
using bvser32::Word;
constexpr U set=0x18ed4a0,ring=0x152a4a0;
static U cleanup;
static int __cdecl Catch(U callback) { cleanup=callback;return 0; }
struct Host {
    U raw[n][0x1b0/4]{},head=0;
    U Ptr(U i) const { return i==n ? 0 : P(raw[i]); }
    U Index(U p) const {
        for (U i=0;i<=n;++i) if (p==Ptr(i)) return i;
        std::abort();
    }
    Host() {
        for (U i=0;i<n;++i) raw[i][0x1a8/4]=(n-i)%3;
        cleanup=0;
        Call(0x1089f80);
        Check(cleanup==0x10bbcb0);
        head=Word(set+4);
        Empty();
    }
    void Empty() const {
        Check(head && Word(set+4)==head && Word(set+8)==0);
        Check(Word(head)==head && Word(head+4)==head && Word(head+8)==head);
        for (auto& item:raw) Check(!item[2]);
    }
    ~Host() {
        Call(0x10bbcb0);
        Check(!Word(set+4) && !Word(set+8));
        for (auto& item:raw) Check(!item[2]);
    }
    void Add(U i) { Call(0xa093a0,{Ptr(i)}); }
    void Clear(bool global) {
        if (global) Call(0xa093c0);
        else Call(0xa095d0,{set});
        Empty();
    }
    void Expire(U i) {
        // Target destruction invalidates links before the address may be reused.
        auto& head=raw[i][2];
        while (head) {
            auto old=head;
            head=Word(old+4);
            Word(old)=Word(old+4)=0;
        }
    }
    void Dump(U expired=~0u) const {
        Put(Word(set+8));
        for (U i=0;i<=n;++i) {
            U p=Ptr(i),match=0,lower=0,tmp[2]{};
            Call(0xa09910,{P(&match),set},{P(&p)});
            Call(0xa09a30,{P(&lower),set},{P(&p)});
            Check(Call(0xa09a90,{set,0,P(&p)})==lower);
            Call(0xa09600,{p,0,0,0,0,P(tmp)},{set});
            Check(tmp[0]==set && tmp[1]==match);
            U previous=p?Word(p+8):0;
            Check(Call(0xa2a180,{set},{p})==U(match!=head));
            if (p) Check(Word(p+8)==previous);
            U a[3]{},b[3]{};
            Call(0xa2cc70,{P(a),p});
            Call(0xa2cc70,{P(b),p});
            Check(a[0]==p && b[0]==p && a[1]==(p?p+8:0) && a[1]==b[1]);
            Check(a[2]==previous && b[2]==(p?P(a+1):0));
            Call(0xa2a1f0,{0,P(a+1)});
            Check(b[2]==previous && (!p || Word(p+8)==P(b+1)));
            Call(0xa2a1f0,{0,P(b+1)});
            if (p) Check(Word(p+8)==previous);
            Put(match!=head);
            Put(lower==head ? ~0u : Index(Word(lower+12)));
            if (match!=head) {
                Check(Word(match+12)==p);
                Put(Word(match+16)!=0);
                if (i==expired) Check(!Word(p+8));
                else Check(Word(match+16)==(p?p+8:0));
                if (p && i!=expired) Check(Word(p+8)==match+16 && !Word(match+20));
            } else if (p) Check(!Word(p+8));
        }
    }
    void Flashes(U count,U moves) {
        U links[7][2]{};
        cleanup=0;
        Call(0x1089f70);
        Check(cleanup==0x10bbc80);
        Call(0xa09700);
        auto dump=[&] {
            U begin=0,end=0,it=0;
            Call(0xa09710,{P(&begin)});
            Call(0xa09720,{P(&end)});
            Call(0xa097c0,{P(&it),begin});
            Check(end==ring && it==begin);
            Put(Call(0xa09730));
            Check(Call(0xa099a0)==(begin==end));
            U seen=0;
            while (Call(0xa09800,{P(&it),0,P(&end)})) {
                U next=Call(0xa096f0,{it});
                Check(Call(0xa097e0,{P(&it)})==it && Call(0xa097f0,{P(&it)})==it);
                Put((it-P(links))/sizeof links[0]);
                Call(0xa097d0,{P(&it)});
                Check(it==next && ++seen<=count);
            }
            Put(~0u);
        };
        dump();
        for (U j=0;j<count;++j) {
            Call(0xa09690,{P(links[j])});
            Call(0xa09740,{P(links[j])});
        }
        for (U j=0;j<count;++j) if (moves&(1u<<j)) Call(0xa09970,{P(links[j])});
        dump();
        for (U j=0;j<count;++j) if (moves&(0x100u<<j)) Call(0xa096d0,{P(links[j])});
        dump();
        Call(0xa096a0);
        dump();
    }
};
} // namespace store

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    HookJump(0xefdfec,reinterpret_cast<void*>(store::Catch));
    return store::Run<store::Host>(argc,argv);
}
