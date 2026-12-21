#include "sim_economy.h"
#include "../econser_fixture.h"

namespace econser {
using namespace bvser32;

struct Original {
    U sim=0x1381b24;
    U economy=0,request=0,storage=0,simType=0;
    Original() {
        Redirect();
        for (U f:{0x8a4b30,0x8a4b60,0x8a58c0,0x8a4b90,0x8a4c40,0x8a4c70,0x8a5920,0x8a4ca0,
                  0x8a5060,0x8a5090,0x8a5980,0x8a50c0,0x8a5180,0x8a51b0,0x8a59e0,0x8a51e0,
                  0x8a5570,0x8a55a0,0x8a5a40,0x8a55d0,0x8a5690,0x8a56c0,0x8a5aa0,0x8a56f0}) Call(f);
        Call(0x107fdd0);
        simecon32::RegisterEconomy();
        Call(0xb661b0);
        simType=Lookup(0x153feb4);
        economy=Lookup(0x1558e68);
        storage=Lookup(0x1551f70);
        request=Lookup(0x15490a8);
        Check(Word(economy+8)==0x84 && Word(request+8)==0x20 && Word(storage+8)==0x10);
        for (U t:{economy,storage,request}) std::puts(reinterpret_cast<const char*>(Call(Slot(t,3),{0,t})));
        for (U f:{0x8a4b20,0x8a4ec0,0x8a5050,0x8a5560,0x8a5dc0}) Call(f);
        U temporary[26]{};
        for (U f:{0x8a4a80,0x8a4fb0,0x8a54c0}) {
            Call(0xb5cb00,{0,P(temporary)});
            Call(f,{0,P(temporary)},{0});
            Check(temporary[0]==0x131f4a4);
        }
        for (U f:{0x8a4ae0,0x8a5010,0x8a5520}) {
            Call(0xb5cb00,{0,P(temporary)});
            Call(f,{0,0,0,0,P(temporary)});
            Check(temporary[0]==0x131f4a4);
        }
        for (U f:{0x8a5eb0,0x8a5f40}) {
            U result[6]{};
            Call(f,{0,0,0,0,P(result)});
            Check(result[0] && result[1]==(f==0x8a5eb0?storage:request) && result[4]==1);
            Call(f==0x8a5eb0?0x8a5e80:0x8a5f10,{},{result[0]});
        }
    }
    ~Original() { simecon32::FinishEconomy(); }

    static U Bits(float x) { U v;std::memcpy(&v,&x,4);return v; }
    static float& F(U p) { return *reinterpret_cast<float*>(p); }
    static unsigned char& B(U p) { return *reinterpret_cast<unsigned char*>(p); }
    static void Ref(U fn,U obj,U type,U* ref) {
        Call(fn,{obj,0,0,0,P(ref)});
        Check(ref[0]==obj && ref[1]==type);
    }
    void Bind(U a,bool reading) {
        U ref[]{P(&sim),simType};
        if (reading) Call(0xb668c0,{0,0,0,0,0,a},{P(ref)});
        else Call(0xb67050,{P(ref),0,0,0,0,a});
    }
    static void Links(U a,bool reading,U eco,U req) {
        U owner[2]{};
        for (U i=0;i<3;++i) {
            if (!reading) {
                if (!i) {
                    Call(0x8a6180,{req,a},{P(owner)});
                    Call(0x8a66e0,{P(owner),eco},{a});
                } else if (i==1) {
                    Call(0x8a5e50,{P(&req),a},{P(owner)});
                    Call(0x8a6620,{P(&eco),P(owner)},{a});
                } else {
                    Call(0x8a6010,{P(&req),0,0,0,0,a},{P(owner)});
                    Call(0x8a6660,{P(&eco),P(owner),0,0,0,a});
                }
            } else {
                U r=0,e=0;
                Call(!i?0x8a6120:i==1?0x8a5e40:0x8a6000,{P(owner),a,0,0,a,P(&r)});
                Call(!i?0x8a6680:i==1?0x8a6610:0x8a6650,{P(owner),a,0,0,a,P(&e)});
                Check(req==r && eco==e);
            }
        }
    }
    void Save(FILE* file,U i) {
        Data d{i};
        U raw[0x84/4]{},s[4]{},requests[6][8]{},e=P(raw),ref[2]{},owner[2]{};
        Call(0x8a2f60,{e}); Word(e)=d.HasSim()?P(&sim):0;Word(e+4)=d.Army();
        B(e+0x78)=d.Sharing();
        if (d.HasStorage()) {
            Call(0x8a4e30,{P(s)});
            Word(e+0x74)=P(s);s[0]=e;
            for (U k=0;k<3;++k) F(P(s)+4+4*k)=d.Storage(k);
        }
        for (U k=0;k<6;++k) F(e+8+4*k)=Scalar(i+k);
        for (U k=0;k<3;++k) {
            auto v=d.Total(k);
            std::memcpy(raw+8+2*k,&v,8);
        }
        for (U k=0;k<15;++k) F(e+0x38+4*k)=Scalar(i+6+k);
        for (U j=0;j<d.Count();++j) {
            float need[3]{};
            U r=P(requests[j]);
            Call(0x8a5210,{r});
            Call(0x8a5240,{r,P(need)},{e});
            for (U k=0;k<3;++k) { need[k]=d.Demand(j,k);F(r+20+4*k)=d.Available(j,k); }
            Call(0x8a52a0,{P(need),r});
        }
        Writer w(file);
        U a=P(&w);
        Bind(a,false);
        Ref(0x8a5df0,e,economy,ref);
        if (d.Direct()) {
            Call(0xb67050,{P(ref),0,0,0,0,a});
            Call(i&1?0x8a5e30:0x8a6050,{e},{a});
        } else Call(0xb66e90,{0,0,0,0,0,a},{P(ref),2,P(owner)});
        if (d.HasStorage()) {
            Ref(0x8a5ec0,P(s),storage,ref);
            Call(i&2?0x8a5f00:0x8a6070,{a,P(s)});
        }
        for (U j=d.Count();j>0;--j) {
            U r=P(requests[j-1]);
            Ref(i&1?0x8a5f50:0x8a6600,r,request,ref);
            Check(Call(0x6f4240,{},{P(ref)})==r);
            Call(0x6f4210,{P(owner),r},{a});
            Call(i&1?0x8a5f90:0x8a6090,{a,r});
        }
        Links(a,false,e,d.Count()?P(requests[0]):0);
    }
    void Load(FILE* file,U i) {
        Data d{i};
        Reader reader(file);
        U a=P(&reader),e=0,owner[2]{},requests[6]{};
        Bind(a,true);
        if (d.Direct()) {
            U result[6]{};
            Call(0x8a5de0,{0,0,0,0,P(result)});
            e=result[0];Check(e && result[1]==economy && result[4]==1);
            Call(0xb668c0,{0,0,0,0,0,a},{P(result)});
            Call(i&1?0x8a5e20:0x8a6040,{e},{a});
        } else {
            U info=Call(0xb66610,{},{a,P(owner)});
            e=Word(info);Check(e && Word(info+4)==economy);
            Word(info+16)=2;
        }
        Check(Word(e)==(d.HasSim()?P(&sim):0) && Word(e+4)==d.Army() && B(e+0x78)==d.Sharing());
        for (U k=0;k<6;++k) Check(F(e+8+4*k)==Scalar(i+k));
        for (U k=0;k<3;++k) {
            auto v=d.Total(k);
            Check(!std::memcmp(reinterpret_cast<void*>(e+0x20+8*k),&v,8));
        }
        for (U k=0;k<15;++k) Check(F(e+0x38+4*k)==Scalar(i+6+k));
        U s=Word(e+0x74);
        Check(bool(s)==d.HasStorage());
        if (s) {
            Check(Word(s)==e);
            for (U k=0;k<3;++k) Check(F(s+4+4*k)==d.Storage(k));
            Call(i&2?0x8a5ef0:0x8a6060,{a,s});
        }
        for (U j=d.Count();j>0;--j) {
            U& r=requests[j-1];
            Call(0x6f41a0,{P(owner),0,0,0,0,a},{P(&r)});
            Check(r && Call(0x8a5390,{r})==r+8 && Call(0x8a5380,{r})==r+20);
            for (U k=0;k<3;++k) {
                Check(F(r+8+4*k)==d.Demand(j-1,k) && F(r+20+4*k)==d.Available(j-1,k));
                Check(CallSSE(0x8a52c0,{r,k})==Bits(d.Available(j-1,k)));
            }
            Call(i&1?0x8a5f80:0x8a6080,{r},{a});
        }
        Links(a,true,e,requests[0]);
        for (U n=0;n<2;++n) {
            U first=0,last=0,tmp=0,slot[2]{};
            Call(n?0x8a57c0:0x8a5720,{P(slot)});
            Call(n?0x8a5b00:0x8a5770,{P(slot),e+0x7c});
            Check(Word(e+0x7c)==P(slot));
            Call(0x8a57a0,{0,P(slot)});
            Call(n?0x8a5750:0x8a5730,{P(&first),e+0x7c});
            Call(n?0x8a5760:0x8a5740,{P(&last),e+0x7c});
            Call(n?0x8a5b40:0x8a5b30,{P(&tmp),first});
            Check(tmp==first && last==e+0x7c);
            for (U j=0;j<d.Count();++j) {
                Check(Call(0x8a5810,{P(&first),0,P(&last)})==1);
                Check(Call(n?0x8a5800:0x8a57e0,{P(&first)})==requests[j]);
                Call(n?0x8a57f0:0x8a57d0,{P(&first)});
            }
            Check(!Call(0x8a5810,{P(&first),0,P(&last)}));
        }
        U node=e+0x7c;
        for (U j=0;j<d.Count();++j) {
            U r=requests[j];
            Check(Word(node+4)==r && Word(r)==node);
            node=r;
            Check(CallSSE(0x8a53e0,{r})==Bits(d.Fraction(j)));
            float need[3]{},used[3]{};
            for (U k=0;k<3;++k) need[k]=d.Need(j,k);
            Call(0x8a52d0,{P(used),0,P(need)},{r});
            for (U k=0;k<3;++k) d.VerifyUse(j,k,used[k],F(r+20+4*k));
        }
        Check(Word(node+4)==e+0x7c && Word(e+0x7c)==node);
        if (s && (i&8)) {
            Call(0x8a5e80,{},{s});
            Word(e+0x74)=0;
            for (U k=0;k<3;++k) {
                auto v=d.Total(k)-int(d.Storage(k));
                Check(!std::memcmp(reinterpret_cast<void*>(e+0x20+8*k),&v,8));
            }
        }
        if (i&1) Call(0x8a5dd0,{},{e});
        for (U j=0;j<d.Count();++j) Call(0x8a5f10,{},{requests[j]});
        if (!(i&1)) {
            Check(Word(e+0x7c)==e+0x7c && Word(e+0x80)==e+0x7c);
            Call(0x8a5dd0,{},{e});
        }
    }
};
} // namespace econser
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return entityser::Run<econser::Original>(argc>1?std::atoi(argv[1]):512);
}
