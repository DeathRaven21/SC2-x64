#include "gsm_player.h"

namespace gsmplayer {
struct Original {
    U type=0;
    Original() {
        bvser32::Redirect();
        for (U f:{0xadd400,0xadc700,0xadc6d0,0xadc730}) Call(f);
        Register();
        Call(0xb661b0);
        type=Lookup(0x157313c);
        Check(type==Call(0xade3e0) && Word(type+8)==0xa4);
        Check(Word(type+28)==0xadc6b0 && Word(type+20)==0xadc6c0);
        for (int j=0;j<6;++j) Check(bool(Word(type+0x48+4*j))==(j%3!=1));
        U name=Call(Slot(type,3),{0,type});
        std::printf("%s %u\n",reinterpret_cast<const char*>(name),Word(type+12));
        U ref[2]{},storage[41]{};
        Call(0xadffe0,{},{P(ref)});
        Check(ref[0] && ref[1]==type);
        U p=ref[0];
        Check(Word(p+16)==~0u && Word(p+20)==~0u && Word(p+36)==1);
        Check(sti32::strings::Text(p+64)=="Uninitialized" && sti32::strings::Text(p+92)=="Uninitialized");
        Check(sti32::strings::Text(p+120)=="easy");
        Call(0xae0060,{},{p});
        Call(0xae0060,{},{0});
        Call(0xae0080,{},{P(ref),P(storage)});
        Check(ref[0]==P(storage) && ref[1]==type);
        Transfer(ref[0],1,false);
        Call(0xae00e0,{},{ref[0]});
        Call(0xae0080,{},{P(ref),0});
        Check(!ref[0] && ref[1]==type);
    }
    ~Original() {
        for (U f:{0xadc5f0,0xadc650}) {
            U t[25]{};
            Call(0xb5cb00,{0,P(t)});
            t[0]=Word(type);
            Call(0xadc690,{P(t)});
            Check(t[18]==0xadffe0);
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
            Transfer(P(&v),i,false);
            Runtime(P(&v),false);
            Record copy(v);
            Runtime(P(&copy),true);
            Transfer(P(&copy),i,true);
            if (i%3==0) Check(Call(0xae3e10,{0,0,0,0,0,P(&a)},{P(&copy),0})==P(&a));
            else if (i%3==1) Call(0xae3f50,{},{P(&a),P(&copy),0});
            else Call(0xadc6c0,{},{P(&a),P(&copy),i%5,0});
        }
    }
    void Load(FILE* f,U n) {
        bvser32::Reader a(f);
        Record out;
        Runtime(P(&out),false);
        for (U i=0;i<n;++i) {
            anires::sequence=i;
            if (i%3==0) Check(Call(0xae3d90,{P(&a)},{P(&out),0})==P(&a));
            else if (i%3==1) Call(0xae3f20,{0,0,0,0,P(&a)},{P(&out),0});
            else Call(0xadc6b0,{},{P(&a),P(&out),i%5,0});
            Transfer(P(&out),i,true);
            Runtime(P(&out),true);
        }
    }
};
} // namespace gsmplayer

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return anires::Run<gsmplayer::Original>(argc>1 ? std::atoi(argv[1]):128,"gsmplayer32.tmp");
}
