#include "saved_game.h"

namespace saveheader {
struct Original {
    U army,header,armies;
    Original() {
        bvser32::Redirect();
        for (U f:{0xa7a7a0,0xa77350,0xa77320,0xa77380,0xa7aa00,0xa77540,0xa77510,0xa77570}) Call(f);
        Register();
        Call(0xb661b0);
        army=Lookup(0x1570124);
        header=Lookup(0x157014c);
        armies=Lookup(0x1570198);
        Check(army==Call(0xa7b290) && header==Call(0xa7b2b0) && armies==Call(0xa7e070));
        Check(Word(army+8)==28 && Word(header+8)==88 && Word(armies+8)==16);
        Check(Word(army+28)==0xa772e0 && Word(army+20)==0xa77300);
        Check(Word(header+28)==0xa774f0 && Word(header+20)==0xa77500);
        Check(Word(armies+28)==0xa7afc0 && Word(armies+20)==0xa7b170);
        for (U type:{army,header,armies}) {
            for (U j=0;j<6;++j) Check(!Word(type+0x48+j*4));
            U name=Call(Slot(type,3),{0,type});
            Check(Call(0xb5c9c0,{},{name})==type);
            std::printf("%s %d\n",reinterpret_cast<const char*>(name),int(Word(type+12)));
        }
    }
    ~Original() {
        for (auto f:{0xa77230,0xa77290,0xa77440,0xa774a0}) {
            U type[25]{};
            Call(0xb5cb00,{0,P(type)});
            type[0]=Word(f<0xa77440 ? army:header);
            Call(f<0xa77440 ? 0xa772d0:0xa774e0,{P(type)});
            if (f>=0xa77440) Check(type[3]==3);
            Call(f,{0,P(type),0,0,P(type)},{0});
            Check(type[0]==0x131f4a4);
        }
        Call(0x10bdd80);
        Finish();
    }

    void Save(FILE* f,U n) {
        std::vector<NewLaunch> launches(n);
        bvser32::Writer a(f);
        for (U i=0;i<n;++i) {
            anires::sequence=i;
            if (HasOriginal(i)) launches[i].Init(i);
            Header h;
            h.Fill(i,launches[i].p);
            h.Verify(i);
            U p=P(&h),owner[2]{};
            if (i%3==0) Call(0xa7d1e0,{},{P(&a),p,P(owner)});
            else if (i%3==1) Call(0xa7c900,{P(&a)},{p});
            else Call(0xa77500,{},{P(&a),p,i%6,0});
            a.Write(header,&h);
            if (i%2) Check(Call(0xa7d740,{0,0,0,0,0,P(&a)},{p+0x24,0})==P(&a));
            else Call(0xa7dfb0,{},{P(&a),p+0x24,0});
            if (Count(i)) Call(0xa7d2e0,{},{P(&a),Word(p+0x28),0});
            Check(Call(0xa7d780,{p+0x50,0},{P(&a)})==P(&a));
        }
    }
    void Load(FILE* f,U n) {
        bvser32::Reader a(f);
        Header first,second;
        U p=P(&first),q=P(&second);
        for (U i=0;i<n;++i) {
            anires::sequence=i;
            U owner[2]{};
            if (i%3==0) Call(0xa7d1b0,{0,0,0,0,P(&a)},{p,P(owner)});
            else if (i%3==1) Call(0xa7c870,{p,P(&a)});
            else Call(0xa774f0,{},{P(&a),p,i%6,0});
            first.Verify(i);
            Check(Call(0xa7c9b0,{P(&a)},{q,0})==P(&a));
            second.Verify(i);
            Check(Word(q+0x50)==Word(p+0x50) && Word(q+0x54)==Word(p+0x54));
            Check(bool(Word(p+0x54))==HasOriginal(i));
            U ref[]{q+0x24,armies};
            reftest::Text text;
            Call(Slot(armies,4),{0,armies},{P(&text),P(ref)});
            CheckLexical(Text(P(&text)),Count(i));
            if (i%2) Check(Call(0xa7d6f0,{P(&a)},{q+0x24,0})==P(&a));
            else Call(0xa7df80,{0,0,0,0,P(&a)},{q+0x24,0});
            second.Verify(i);
            if (Count(i)) {
                reftest::Text item;
                Call(0xa7d2b0,{0,0,0,0,P(&a)},{P(&item),0});
                Check(Text(P(&item))==Name(i,0));
            }
            Header alias;
            U slot=P(&alias)+0x50;
            Check(Call(0xa7d730,{0,slot,0,0,P(&a)})==P(&a));
            Check(Word(slot)==Word(p+0x50) && Word(slot+4)==Word(p+0x54));
            reftest::Text extra;
            Assign(P(&extra),Name(i,26));
            U count=1+i%5,pos=i%(Count(i)+1),out=0;
            U v=q+0x24;
            Call(0xa7b440,{v},{P(&extra)});
            Call(0xa7b2d0,{0,v},{Count(i)+count+1});
            U base=Word(v+4),at=base+pos*28;
            Call(0xa7b560,{},{v,at,count,P(&extra)});
            Check(Word(v+8)==base+28*(Count(i)+count+1) && Text(Word(v+8)-28)==Name(i,26));
            for (U j=0;j<Count(i)+count;++j) {
                auto expected=j<pos ? Name(i,j) : j<pos+count ? Name(i,26) : Name(i,j-count);
                Check(Text(base+28*j)==expected);
            }
            Call(0xa7b4e0,{},{v,P(&out),at,at+28*count});
            Check(out==at);
            Call(0xa7b4e0,{},{v,P(&out),Word(v+8)-28,Word(v+8)});
            second.Verify(i);
        }
    }
};
} // namespace saveheader

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return anires::Run<saveheader::Original>(argc>1 ? std::atoi(argv[1]):128,"saveheader32.tmp");
}
