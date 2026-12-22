#include "saved_game.h"
#include "vector_unwind.h"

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
    void CopyArmies(U v,U i) {
        U copy[4]{},out[4]{},c=P(copy),w=P(out);
        auto n=Count(i);
        Check(Call(0xa7d380,{},{c,v})==c);
        Check(copy[2]-copy[1]==28*n && copy[3]==copy[2]);
        Check(!n || copy[1]!=Word(v+4));
        auto verify=[&](U p) {
            Check(Word(p+8)-Word(p+4)==28*n);
            for (U j=0;j<n;++j) Check(Text(Word(p+4)+28*j)==Name(i,j));
        };
        verify(c);
        U item[7]{},ref[2]{};
        Call(0xa7e3b0,{0,P(item)},{n ? copy[1]:P(&empty)});
        Check(Text(P(item))==(n?Name(i,0):std::string{}));
        Check(Call(0xa7cd50,{P(item),0,0,0,P(ref)})==P(ref));
        Check(ref[0]==P(item) && ref[1]==army);
        Call(0xa7de80,{0,0,0,0,P(item)});
        Check(!item[5] && item[6]==15);
        auto capacity=i%3==0 ? n+7:i%3==1 ? n+2:n/2;
        auto size=i%3==0 ? n+5:n/2;
        Check(Call(0xa7acc0,{0,0,0,0,capacity,w})&255);
        Check(out[2]==out[1] && out[3]-out[1]==capacity*28);
        Call(0xa7a4b0,{0,0,0,0,0,w},{size});
        Check(out[2]-out[1]==size*28);
        for (U j=0;j<size;++j) {
            Check(Text(out[1]+28*j).empty());
            Assign(out[1]+28*j,Name(i,17+j));
        }
        Check(Call(0xa7d460,{},{w,c})==w);
        Check(Call(0xa7d460,{},{w,w})==w);
        verify(w);
        Check(out[3]-out[1]==(n>capacity?n:capacity)*28);
        auto first=out[1],second=copy[1];
        Call(0xa7cdd0,{w,0,w});
        Call(0xa7cdd0,{w,0,c});
        Check(out[1]==second && copy[1]==first);
        Call(0xa7d0f0,{c,0,w});
        Check(out[1]==first && copy[1]==second);
        if (n) {
            Assign(out[1],"change");
            verify(c);
        }
        Call(0xa7ad00,{0,0,0,0,w});
        Call(0xa7a470,{0,0,0,0,c});
        for (int k=1;k<4;++k) Check(!out[k] && !copy[k]);
    }
    reftest::Text empty;
    ~Original() {
        vector32::LengthError(0xa7b910);
        Check(Word(0xa7b2f8)==0x9249249 && Word(0xa7acc2)==0x9249249);
        vector32::Cleanup(0xa7b2d0,{0xa7b3df});
        vector32::Cleanup(0xa7d380,{0xa7d444});
        vector32::Cleanup(0xa7dba0,{0xa7dc09});
        vector32::Cleanup(0xa7e740,{0xa7e7ad});
        vector32::Cleanup(0xa7e7e0,{0xa7e849});
        vector32::Cleanup(0xa7ead0,{0xa7eb3d});
        U descriptor[28]{};
        Call(0xb5cb00,{0,P(descriptor)});
        descriptor[0]=Word(armies);
        Check(Slot(P(descriptor),2)==0xa7d320);
        Check(Call(0xa7d320,{0,P(descriptor)},{0})==P(descriptor));
        Check(descriptor[0]==0x131f4a4);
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
            CopyArmies(P(&h)+0x24,i);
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
