#include "fx_base.h"
#include "../fxring_fixture.h"

namespace fxring {
using namespace bvser32;

struct Original : fxbase::Scene {
    U sim[0xb70/4]{0x1381b24};
    U types[3]{Lookup(0x154c5d8),Lookup(0x154d6c0),Lookup(0x154ca6c)};
    static void Append(U head,U link) {
        Word(link)=Word(head);
        Word(link+4)=head;
        Word(Word(head)+4)=link;
        Word(head)=link;
    }
    void Insert(U m,Record r,U j,U& texture) {
        U type=types[r.Type(j)],ref[2]{};
        Call(Word(type+0x48),{},{P(ref)});
        Check(ref[0] && ref[1]==type);
        auto data=r.Row(j);
        U p=ref[0];
        Append(m+(r.Expired(j)?16:8),p+0x34);
        Word(p+0x3c)=m;
        Word(p+0x40)=U(data.Army());
        SetLink(p+0x120,data);
        Word(p+0x14c)=data.Attached();
        data.Fill(reinterpret_cast<void*>(p+0xe0),16);
        if (!texture) texture=fxvectors::New(r.Name().c_str());
        fxvectors::Size(Lookup(0x154c830),p+0xc0,1);
        Word(Word(p+0xc0))=texture;
        ++Word(texture+4);
        switch (r.Type(j)) {
        case Beam:
            SetLink(p+0x158,{data.i+3});
            data.Fill(reinterpret_cast<void*>(p+0x184),44);
            Word(p+0x234)=texture;
            ++Word(texture+4);
            Word(p+0x23c)=Word(p+0x240)=Word(p+0x248)=Word(p+0x24c)=0;
            break;
        case Trail:
            Word(p+0x154)=data.i;
            data.Fill(reinterpret_cast<void*>(p+0x168),3);
            Word(p+0x174)=1;
            break;
        case Emitter:
            for (U k=0;k<27;++k) data.Fill(reinterpret_cast<void*>(p+0x150+48*k),4);
            Word(p+0x668)=data.i;
            data.Fill(reinterpret_cast<void*>(p+0x66c),28);
            Word(p+0x6e4)=texture;
            Word(p+0x6e8)=0; // The draw record constructor leaves the first integer untouched.
            ++Word(texture+4);
            data.Fill(reinterpret_cast<void*>(p+0x708),3);
            break;
        }
    }
    void Verify(U m,Record r) {
        U textures[2]{},link=Word(m+12);
        Check(Word(m+4)==P(sim) && Word(m+20)==m+16);
        for (U j=0;j<r.Count();++j) if (!r.Expired(j)) {
            auto data=r.Row(j);
            Check(link!=m+8 && Word(Word(link)+4)==link);
            U p=link-0x34,tex=Word(Word(p+0xc0));
            Check(Word(p+0x3c)==m && Word(p+0x40)==U(data.Army()));
            CheckLink(p+0x120,data);
            U group=r.Group(j);
            if (!textures[group]) textures[group]=tex;
            Check(tex && tex==textures[group] && fxvectors::Name(tex)==r.Name());
            Check(Word(tex+4)==r.Uses(group));
            switch (r.Type(j)) {
            case Beam:
                Check(Word(p)==0x136dd24 && Word(p+0x234)==tex);
                CheckLink(p+0x158,{data.i+3});
                break;
            case Trail:
                Check(Word(p+0x154)==data.i && (Word(p+0x174)&255)==1);
                data.Verify(reinterpret_cast<void*>(p+0x168),3);
                break;
            case Emitter:
                Check(Word(p+0x668)==data.i && Word(p+0x6e4)==tex);
                data.Verify(reinterpret_cast<void*>(p+0x708),3);
                break;
            }
            link=Word(link+4);
        }
        Check(link==m+8 && (!textures[0] || textures[0]!=textures[1]));
    }
    template<class A> void Transfer(A& a,Record r,bool read) {
        Begin(a,read);
        U host[]{P(sim),Lookup(0x153feb4)},owner[2]{},m=0;
        if (read) {
            Call(0xb668c0,{0,0,0,0,0,P(&a)},{P(host)});
            Check(Call(0x88fba0,{P(owner),0,0,0,0,P(&a)},{P(&m)})==P(&a) && m);
            Verify(m,r);
        } else {
            Call(0xb67050,{P(host),0,0,0,0,P(&a)});
            m=Call(0x74e200,{},{P(sim)});
            U textures[2]{};
            for (U j=0;j<r.Count();++j) Insert(m,r,j,textures[r.Group(j)]);
            Check(Call(0x88fc10,{P(owner),m},{P(&a)})==P(&a));
        }
        Call(0x74f250,{},{m});
        Check(!Word(unit.Entity()+4) && !Word(plain.Obj()+4));
        Check(!taskcounts32::Count(0x7394a0));
    }
    void Save(FILE* f,U n) {
        for (U i=0;i<n;++i) { anires::sequence=i; Writer a(f); Transfer(a,{i},false); }
    }
    void Load(FILE* f,U n) {
        for (U i=0;i<n;++i) { anires::sequence=i; Reader a(f); Transfer(a,{i},true); }
    }
};
} // namespace fxring

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    fxbase::Setup();
    for (auto f:{0x10655e0,0x1065600,0x1066f80,0x1066fa0,0x1068c90,0x1068cb0,
                 0x1068cf0,0x1068d10,0x1068d30,0x1068d50,0x1068840,0x1068860,0x1068880,
                 0x10671e0,0x10651f0,0x1065210,0x1065250,0x1065270,0x10652b0,0x10652d0,
                 0x1065310,0x1065330,0x1065370,0x1065390,0x1077190,0x10771b0,
                 0x1077430,0x1077450,0x1077490,0x10774b0,0x1077a80,0x1077aa0}) Call(f);
    Call(0xb661b0);
    int code=anires::Run<fxring::Original>(argc>1?std::atoi(argv[1]):512,"fxring32.tmp");
    for (auto f:{0x10ac4b0,0x10ac450,0x10abfb0,0x10abf50,0x10abf20,0x10abf10,
                 0x10abb00,0x10abaa0,0x109ac20,0x109abc0,0x109ab90,0x109ab80,0x109ab50,
                 0x109ab40,0x109ab10,0x109aab0,0x109aa80,0x109aa70,0x109e7e0,0x109e780,
                 0x109e720,0x109f1c0,0x109f160,0x109f130,0x109f100,0x109f0a0,0x109f040,
                 0x109f010,0x109efb0,0x109c520,0x109c4c0,0x109af50,0x109aef0}) Call(f);
    fxbase::Finish();
    return code;
}
