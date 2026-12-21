#include "bvser.h"
#include "../worldser_fixture.h"

namespace worldser {
using namespace bvser32;
struct String {
    U proxy;
    union { char small[16]; char* heap; };
    U size,cap;
    const char* Text() const { return cap<16 ? small : heap; }
};
struct Texture { U vt,count; String name; U sheet[2]; };
struct Beam {
    U values[44];
    Texture* textures[2];
    float textureParameters[2],textureRepeat;
    int blend;
    bool separateEnd;
};
struct Particle {
    U values[28];
    Texture* textures[3];
    int first,second,blend,z;
    bool flags[2];
};
static_assert(sizeof(Texture)==0x2c && sizeof(Beam)==0xcc && sizeof(Particle)==0x90);
static U types[5];

void Setup() {
    Redirect();
    for (U f:{0xb5e800,0x51c3f0,0x51c5f0,0x10671e0,
              0x1067040,0x1067060,0x10670a0,0x10670c0,0x1067310,0x1067330,
              0x1065160,0x1065180,0x10651b0,0x1077340}) Call(f);
    for (U f:{0x4bc0f0,0x4bb9b0,0x4bc310,0x4bb9e0,0x4bbb70,0x4bbba0,0x4bc150,0x4bbbd0,
              0x4bc1b0,0x4bbcc0,0x4bc380,0x4bbcf0,0x4bc210,0x4bbde0,0x4bc3f0,0x4bbe10,
              0x4bbfa0,0x4bbfd0,0x4bc270,0x4bc000}) Call(f);
    for (U f:{0x10651f0,0x1065210,0x1065250,0x1065270,0x10652b0,0x10652d0,
              0x1065310,0x1065330,0x1065370,0x1065390}) Call(f);
    const U sizes[]{4,sizeof(Beam),4,4,sizeof(Particle)};
    const U descriptors[]{0x152f230,0x152f25c,0x152f27c,0x152f2ac,0x152f2d8};
    for (int phase=0;phase<2;++phase) {
        if (phase) Call(0xb661b0);
        for (int i=0;i<5;++i) {
            U t=types[i]=Call(0x4bc440+0x20*i);
            Check(t==Lookup(descriptors[i]));
            U name=Call(Slot(t,3),{0,t});
            std::printf("%s %d %d %d %d %d %d\n",reinterpret_cast<const char*>(name),Word(t+8)==sizes[i],
                Word(t+12),Call(Slot(t,8),{0,t})==t,Word(t+28)!=0,Word(t+20)!=0,Call(0xb5c9c0,{},{name})==t);
        }
    }
    Check(Call(0x4bd810)==Lookup(0x152f2fc));
    Check(Call(0x4bd830)==Lookup(0x152f31c));
    Check(Call(0x4bd850)==Lookup(0x152f338));
    const U destroy[]{0x4bb990,0x4bbaf0,0x4bbca0,0x4bbdc0,0x4bbf20};
    for (int i=0;i<5;++i) for (bool deleting:{false,true}) {
        U type[30]{};
        if (sizes[i]==4) Call(0x41f430,{},{P(type)});
        else Call(0xb5cb00,{0,P(type)});
        if (deleting) Check(Call(Slot(types[i],2),{0,P(type)},{0})==P(type));
        else Call(destroy[i],{0,0,0,0,P(type)});
        Check(type[0]==0x131f4a4);
    }
}

static Texture* New(const char* name) {
    U obj=Call(0xefe00e,{},{sizeof(Texture)});
    Check(Call(0x4bb340,{},{obj,P(name)})==obj);
    auto* t=reinterpret_cast<Texture*>(obj);
    t->count=1;
    return t;
}
static void Release(Texture* t) {
    if (t && !--t->count) Call(Slot(P(t),0),{0,P(t)},{1});
}

void Test(FILE* f,const Case& c,unsigned mode) {
    Beam b{},out{};
    Particle p{},outp{};
    c.Fill(b,p);
    out.textureRepeat=-13.5f;
    Texture* tex[]{nullptr,New(c.name.c_str()),New(c.name.c_str())};
    for (int i=0;i<2;++i) b.textures[i]=tex[c.textures[i]];
    for (int i=0;i<3;++i) p.textures[i]=tex[c.textures[i+2]];
    {
        Writer a(f);
        if (mode&1) {
            Call(Word(types[1]+20),{},{P(&a),P(&b),0,0});
            Call(Word(types[4]+20),{},{P(&a),P(&p),0,0});
        } else {
            a.Write(types[1],&b);
            a.Write(types[4],&p);
        }
        U fields[]{P(&b),P(b.values+36),P(b.textures),P(&b.blend),P(&p.blend),P(&p.z)};
        U insert[]{0x4bd370,0x4bd3b0,0x4bd3f0,0x4bd430,0x4bd4f0,0x4bd530};
        U write[]{0x4bd5a0,0x4bd610,0x4bd680,0x4bd6f0,0x4bd760,0x4bd7d0};
        for (int j=0;j<6;++j) {
            if (mode&2) Call(write[j],{},{P(&a),fields[j],0});
            else Check(Call(insert[j],{0,0,0,0,0,P(&a)},{fields[j],0})==P(&a));
        }
    }
    TraceFile(f);
    {
        Reader a(f);
        if (mode&1) {
            Call(Word(types[1]+28),{},{P(&a),P(&out),0,0});
            Call(Word(types[4]+28),{},{P(&a),P(&outp),0,0});
        } else {
            a.Read(types[1],&out);
            a.Read(types[4],&outp);
        }
        c.Dump(out,outp);
        U fields[]{P(&out),P(out.values+36),P(out.textures),P(&out.blend),P(&outp.blend),P(&outp.z)};
        U extract[]{0x4bd270,0x4bd2b0,0x4bd2f0,0x4bd330,0x4bd470,0x4bd4b0};
        U read[]{0x4bd570,0x4bd5e0,0x4bd650,0x4bd6c0,0x4bd730,0x4bd7a0};
        for (int j=0;j<6;++j) {
            if (mode&2) Call(read[j],{0,0,0,0,P(&a)},{fields[j],0});
            else Check(Call(extract[j],{P(&a)},{fields[j],0})==P(&a));
        }
    }
    c.Dump(out,outp);
    Texture* slots[]{out.textures[0],out.textures[1],outp.textures[0],outp.textures[1],outp.textures[2]};
    c.Aliases(slots);
    for (auto* t:slots) if (t) std::printf("%d %s ",t->count,t->name.Text());
    for (auto* t:slots) Release(t);
    for (auto* t:tex) Release(t);
}

void Finish() {
    for (U f:{0x109ac20,0x109abc0,0x109ab90,0x109ab80,0x109ab50,0x109ab40,0x109ab10,
              0x109aab0,0x109aa80,0x109aa70}) Call(f);
}
} // namespace worldser

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return worldser::Run(argc,argv,"worldser32.tmp");
}
