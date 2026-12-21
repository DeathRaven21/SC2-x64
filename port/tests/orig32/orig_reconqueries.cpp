#include "recon_key.h"
#include "../reconqueries_fixture.h"

namespace queries {
using namespace bvser32;

struct Results {
    U first=P(inlineSpace),last=first,limit=first+8,original=first,inlineSpace[2]{};
    ~Results() { if (first!=original) Call(0xefe003,{},{first}); }
};

static void __thiscall Dispose(U* control) { ++control[3]; }
static void __thiscall Destroy(U* control) { ++control[4]; }

struct Original {
    struct Box { Vec center,axis[3],extent; };
    unit32::Unit units[contacts];
    U blips[contacts][0x2d8/4]{},shapes[contacts][19]{};
    U db[8]{0x136722c};
    void Place(U j,Vec p,const Box& b,const gpg::Sphere& s,U mode) {
        std::memcpy(blips[j]+0x1bc/4,&p,sizeof p);
        U unit=units[j].Obj();
        blips[j][0x2cc/4]=mode==0 ? 0 : mode==1 ? 4 : unit+4;
        U obj=P(shapes[j]);
        Vec offset{};
        if (mode>=4) {
            if (mode&1) Check(Call(0x531320,{P(&b),0,0,0,obj,P(&offset)})==obj);
            else Check(Call(0x531110,{0,P(&s),P(&offset)},{obj})==obj);
        }
        Word(unit+0x1dc)=mode>=4 ? obj : 0;
    }
    void Find(const U* order,U n,const Vec& center,float radius,const Box& box,U prefix) {
        U entries[maxOrdered];
        for (U j=0;j<n;++j) entries[j]=P(blips[order[j]]);
        db[5]=P(entries);
        db[6]=P(entries+n);
        Results out;
        out.last+=prefix*4;
        auto dump=[&] {
            Show((out.last-out.first)/4);
            Show((out.limit-out.first)/4);
            for (U p=out.first;p!=out.last;p+=4) {
                U index=Word(p) ? (Word(p)-P(blips))/sizeof blips[0]+1 : 0;
                Check(index<=contacts && (!index || Word(p)==P(blips[index-1])));
                Show(index);
            }
        };
        Call(Slot(P(db),6),{0,P(db)},{P(&center),floats::Bits(radius),P(&out)});
        dump();
        Call(Slot(P(db),5),{0,P(db)},{P(&box),P(&out)});
        dump();
    }
    static void Release(U i) {
        U table[]={0,P(reinterpret_cast<void*>(&Dispose)),P(reinterpret_cast<void*>(&Destroy))};
        U owners=i%4==0 ? 0 : i%4==1 ? 1 : 2;
        U control[]{P(table),owners,1+U(bool(i&4)),0,0};
        U shared[]{0,owners ? P(control) : 0};
        Call(0x67ab70,{P(shared)});
        Released(control[1],control[3],control[4]);

        reconkey32::References refs;
        U sentinel=Call(0x685b00);
        Word(sentinel)=Word(sentinel+4)=Word(sentinel+8)=sentinel;
        *reinterpret_cast<unsigned char*>(sentinel+0x1d)=1;
        U obj[]{0x136722c,0,sentinel,0};
        for (U j=0;j<i%8;++j) refs.Add(P(obj),j%3,1,2);
        U head=refs.Source(1),links[3][2]{};
        for (auto& link:links) {
            link[0]=head;
            link[1]=Word(head);
            Word(head)=P(link);
        }
        auto erase=i%3;
        Call(0x67f3b0,{0,P(links[erase])});
        for (U p=Word(head);p;p=Word(p+4))
            for (U j=0;j<3;++j) if (p==P(links[j])) Show(j);
        for (U j=0;j<3;++j) if (j!=erase) Call(0x67f390,{0,P(links[j])});
        Show(obj[3]);
        Call(0x67f360,{P(obj+1)});
        Check(!Word(head) && !obj[2] && !obj[3]);
        Call(0x67a970,{0,P(obj)});
        Check(obj[0]==0x13670fc);
        U base=i&1 ? Call(0xefe00e,{},{4}) : P(obj);
        Word(base)=0;
        Check(Call(0x67a980,{0,base},{i&1})==base);
        if (!(i&1)) Check(obj[0]==0x13670fc);

        if (control[1]) Call(0x67ab70,{P(shared)});
        if (owners && (i&4) && !--control[2]) Destroy(control);
        Released(control[1],control[3],control[4]);

        // 0x67cb20 has no genuine callers. Verify the isolated stores and padding.
        U fields[3]{0,0xa5a5a5a5,0};
        Call(0x67cb20,{P(fields),i},{i*i,~i});
        Check(fields[0]==i && fields[1]==(0xa5a5a500u|((i*i)&255)) && fields[2]==~i);
    }
};
} // namespace queries

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    Call(0x10677f0);
    return queries::Run<queries::Original>(argc>1 ? std::atoi(argv[1]) : 1024);
}
