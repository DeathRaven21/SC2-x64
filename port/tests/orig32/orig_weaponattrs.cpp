#include "weapon.h"
#include "anim.h"
#include "command_list.h"
#include "../weaponattrs_fixture.h"

namespace weaponattrs {
using namespace bvser32;
struct Original {
    static inline U type=0,bpType=0;
    weapon32::Weapon bp{};
    blueprint32::Spec spec;
    U w[0x68/4]{};
    Original() { bp.Init(spec,"test"); }
    ~Original() { Call(0x4034a0,{0,P(w)+0x4c});bp.Drop(); }
    static void Setup() {
        anim32::RegisterBase();
        for (U a:{0x51c5f0,0x10655e0,0x1065600,0x1067cf0,0x1067d10,0x1067e10,0x1067e30,0x1068a30}) Call(a);
        weapon32::RegisterWeapon();
        for (U a:{0x106a050,0x107ca10,0x107c500,0x107c520,0xb661b0}) Call(a);
        type=bptest::Describe(0x1556fe0,0x68);
        bpType=Lookup(weapon32::Descriptor);
        Check(Call(0x7e7390)==type && Word(type+20)==0x7dc700 && Word(type+28)==0x7dc6f0);
        for (U field=Word(bpType+0x3c);field<Word(bpType+0x40);field+=20)
            if (!std::strcmp(reinterpret_cast<const char*>(Word(field)),"DamageType")) Check(Word(field+8)==0x2b0);
    }
    static void Done() {
        bptest::ReleaseType(type);
        U temp[26]{};
        Call(0xb5cb00,{0,P(temp)});
        temp[0]=Word(type);
        Call(0x7dc6a0,{0,0,0,0,P(temp)});
        Check(temp[0]==0x131f4a4);
        for (U a:{0x10aeda0,0x7dc710,0x7dc740,0x7dc710,0x7dc770,0x10aed40}) Call(a);
    }
    void Trace() {
        floats::Print(U(w[0]==P(&bp)));
        floats::Print(*reinterpret_cast<U(*)[18]>(w+1));
        const U offsets[]{0x24,0x2c,0x10,0x04,0x08,0x38,0x3c};
        U i=0;
        for (U f:{0x7dc3d0,0x7dc3e0,0x7dc420,0x7dc430,0x7dc440,0x7dc450,0x7dc460})
            Check(CallSSE(f,{P(w)})==w[offsets[i++]/4]);
        reftest::Text text;
        Call(0x7dc3f0,{P(w),0,0,0,P(&text)});
        std::printf("[%s]",reftest::Data(text));
    }
    void Populate(const Data& d) {
        auto& f=d.f;
        if (d.i%3) {
            U offsets[]={0xa8,0xac,0xb0,0xb8,0xcc,0x100,0xe4,0xdc,0,0,0xd8,0x104,0x108,0x110,0x114};
            for (U i=0;i<15;++i) if (offsets[i]) Word(P(&bp)+offsets[i])=floats::Bits(f[i]);
            Call(0x405770,{0,P(&bp)+0x2b0},{P(d.damage.data()),U(d.damage.size())});
            Check(Call(0x7dc0e0,{},{P(w),P(&bp)})==P(w));
        } else Check(Call(0x7dc1f0,{0,0,0,0,P(w)})==P(w));
        Trace();
        const U indices[]={15,16,17,18,7,1,0,2,3};
        U j=0;
        for (U fn:{0x7dc2b0,0x7dc2d0,0x7dc290,0x7dc2a0,0x7dc2f0,0x7dc360,0x7dc370,0x7dc380,0x7dc390})
            Call(fn,{P(w),0,0,0,0,0,floats::Bits(f[indices[j++]])});
        Call(0x7dc3a0,{P(w)},{floats::Bits(f[4]),floats::Bits(f[5]),floats::Bits(f[6])});
        if (d.i%5==0) {w[9]=floats::Bits(f[8]);w[10]=floats::Bits(f[9]);}
        U s[7]{0,0,0,0,0,0,15};
        Call(0x405770,{0,P(s)},{P(d.damage.data()),U(d.damage.size())});
        Call(0x7dc300,{0,P(w)},{s[0],s[1],s[2],s[3],s[4],s[5],s[6]});
        Trace();
    }
    void Save(FILE* f,U i) {
        Writer a(f);
        cmdlist32::Bind(a,false,P(&bp),bpType);
        if (i%4==0) a.Write(type,w);
        if (i%4==1) Call(0x7dc700,{},{P(&a),P(w),0,0});
        if (i%4==2) Call(0x7eb240,{},{P(&a),P(w),0});
        if (i%4==3) Call(0x7ea1c0,{P(&a)},{P(w)});
        if (i%2) Call(0x70b4a0,{w[0],P(&a)},{0});
        else Call(0x70b260,{P(w),P(&a)},{0});
    }
    void Load(FILE* f,U i) {
        Reader a(f);
        cmdlist32::Bind(a,true,P(&bp),bpType);
        Call(0x4034a0,{0,P(w)+0x4c});
        Call(0x7dc1f0,{0,0,0,0,P(w)});
        if (i%4==0) a.Read(type,w);
        if (i%4==1) Call(0x7dc6f0,{},{P(&a),P(w),0,0});
        if (i%4==2) Call(0x7eb210,{0,0,0,0,P(&a)},{P(w),0});
        if (i%4==3) Call(0x7ea090,{P(&a),P(w)});
        U result=0;
        Call(0x70b1c0,{0,P(&a),0,0,0,P(&result)});
        Check(result==w[0]);
        Trace();
    }
};
} // namespace weaponattrs

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return weaponattrs::Cases<weaponattrs::Original>(argc,argv,"weaponattrs32.tmp");
}
