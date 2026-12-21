#include "gsm_game.h"

namespace gsmgame {
struct Original {
    U type,options;
    Original() {
        bvser32::Redirect();
        for (U f:{0xadd380,0xadc4f0,0xadc4c0,0xadc520}) Call(f);
        Register();
        Call(0xb661b0);
        type=Lookup(0x15701fc);
        options=Lookup(0x1573158);
        Check(type==Call(0xa7d600) && options==Call(0xae4000));
        Check(Word(type+8)==0x1b8 && Word(options+8)==12 && Word(options+12)==1);
        Check(Word(type+28)==0xadc480 && Word(type+20)==0xadc4a0);
        Check(Word(options+28)==0xade290 && Word(options+20)==0xade370);
        for (U t:{type,options}) {
            for (int j=0;j<6;++j) Check(bool(Word(t+0x48+j*4))==(t==type && j%3!=1));
            U name=Call(Slot(t,3),{0,t});
            Check(Call(0xb5c9c0,{},{name})==t);
            std::printf("%s %u\n",reinterpret_cast<const char*>(name),Word(t+12));
        }
        U ref[2]{},storage[0x1b8/4]{};
        Call(0xadfed0,{},{P(ref)});
        Check(ref[0] && ref[1]==type);
        U p=ref[0];
        Check(Text(p+0xa0)=="demoralization" && Text(p+0xe0)=="fixed" && Word(p+0xfc)==500);
        Check(Text(p+0x100)=="On" && Text(p+0x11c)=="Off" && Text(p+0x138)=="Off");
        Check((Word(p+0x154)&255)==1 && Word(p+0x158)==2 && Word(p+0xc0)==1 && Word(p+0xd8)==1);
        Call(0xadff50,{},{p});
        Call(0xadff50,{},{0});
        Call(0xadff70,{},{P(ref),P(storage)});
        Check(ref[0]==P(storage) && ref[1]==type);
        Fill(ref[0],1);
        U tmp[3]{};
        Call(0xa7ae60,{0,0,0,0,P(tmp)});
        Call(0xa7add0,{P(tmp)},{ref[0]+0x18});
        Check(tmp[2]==Entries(1).size() && tmp[1]!=Word(ref[0]+0x1c));
        U item[0xa8/4]{};
        U first=Word(tmp[1])+12;
        Check(Call(0xa7c580,{first,0,0,0,P(item)})==P(item));
        Check((item[0]&255)==Sorted(1).front().first);
        gsmplayer::Transfer(P(item)+4,Sorted(1).front().second,true);
        Call(0xa7c5a0,{P(item)});
        Call(0xa7c210,{P(tmp)});
        Check(!tmp[2] && tmp[1]==Word(tmp[1]));
        Call(0xa7ae90,{P(tmp)});
        Check(!tmp[1] && !tmp[2]);
        Verify(ref[0],1);
        Call(0xadffd0,{},{ref[0]});
        Call(0xadff70,{},{P(ref),0});
        Check(!ref[0] && ref[1]==type);
    }
    ~Original() {
        for (U f:{0xadc3c0,0xadc420,0xae1980}) {
            U t[25]{};
            Call(0xb5cb00,{0,P(t)});
            t[0]=Word(f==0xae1980 ? options:type);
            if (f!=0xae1980) Call(0xadc460,{P(t)});
            Call(f,{0,P(t),0,0,P(t)},{0});
            Check(t[0]==0x131f4a4);
        }
        Finish();
    }
    void Save(FILE* f,U n) {
        bvser32::Writer a(f);
        for (U i=0;i<n;++i) {
            anires::sequence=i;
            Record v;
            Fill(P(&v),i);
            Runtime(P(&v),false);
            Record copy(v);
            U p=P(&copy);
            Runtime(p,true);
            Verify(p,i);
            if (i%3==0) Check(Call(0xa7cd10,{0,0,0,0,0,P(&a)},{p,0})==P(&a));
            else if (i%3==1) Call(0xa7d250,{},{P(&a),p,0});
            else Call(0xadc4a0,{},{P(&a),p,i%5,0});
            if (i%2) Check(Call(0xae3e50,{0,0,0,0,0,P(&a)},{p+0xc4,0})==P(&a));
            else Call(0xae3fc0,{},{P(&a),p+0xc4,0});
        }
    }
    void Load(FILE* f,U n) {
        bvser32::Reader a(f);
        for (U i=0;i<n;++i) {
            anires::sequence=i;
            Record v;
            U p=P(&v);
            Player(p,255,60000+i);
            Option(p,"old");
            Runtime(p,false);
            if (i%3==0) Check(Call(0xa7c9f0,{P(&a)},{p,0})==P(&a));
            else if (i%3==1) Call(0xa7d220,{0,0,0,0,P(&a)},{p,0});
            else Call(0xadc480,{},{P(&a),p,i%5,0});
            Verify(p,i,true);
            Runtime(p,true);
            U ref[]{p+0xc4,options};
            reftest::Text result;
            Call(Slot(options,4),{0,options},{P(&result),P(ref)});
            const auto s=Text(P(&result)),suffix=", size="+std::to_string(Options(i).size());
            Check(s.size()>=suffix.size() && s.substr(s.size()-suffix.size())==suffix);
            Option(p,"obsolete");
            if (i%2) Check(Call(0xae3dd0,{P(&a)},{p+0xc4,0})==P(&a));
            else Call(0xae3f90,{0,0,0,0,P(&a)},{p+0xc4,0});
            Verify(p,i,true);
            auto entries=Sorted(i,true);
            while (entries.size()>1) {
                U offset=(5*entries.size()+i)%entries.size();
                U lo=Word(Word(p+0x1c)),out=0;
                for (U k=0;k<offset;++k) Call(0xa7c7d0,{0,0,P(&lo)});
                U hi=lo;
                Call(0xa7c7d0,{0,0,P(&hi)});
                Call(0xa7ba50,{0,0,0,0,p+0x18},{P(&out),lo,hi});
                Check(out==hi);
                entries.erase(entries.begin()+offset);
                VerifyPlayers(p,entries);
            }
        }
    }
};
} // namespace gsmgame

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return anires::Run<gsmgame::Original>(argc>1 ? std::atoi(argv[1]):128,"gsmgame32.tmp");
}
