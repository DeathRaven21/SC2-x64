#include "particle_stream_probe.h"
#include "../worldparticles_fixture.h"

namespace worldtest {
using namespace stream32;
constexpr U m=0x18cd430;

static Particle MakeParticle(const Record& r) {
    Particle p{};
    std::memcpy(p.values,r.values,112);
    for (U j=0;j<3;++j) p.textures[j]=tex[r.textures[j]];
    p.features=r.features;
    p.blend=r.blend;
    p.depth=r.depth;
    p.drag=r.drag;
    p.distortion=r.distortion;
    return p;
}
static Trail MakeTrail(const Record& r) {
    Trail t{};
    std::memcpy(static_cast<void*>(&t),r.values,80);
    for (U j=0;j<2;++j) t.textures[j]=tex[r.textures[j]];
    t.blend=r.blend;
    return t;
}


static render32::Beam MakeBeam(const BeamData& b) {
    render32::Beam beam{};
    std::memcpy(beam.values,b.values,sizeof(b.values));
    for (U j=0;j<2;++j) {
        beam.textures[j]=tex[b.texture[j]];
        beam.parameters[j]=b.parameters[j];
    }
    beam.repeat=b.repeat;
    beam.blend=b.blend;
    beam.separate=b.separate;
    return beam;
}

static U cleanup;
static int __cdecl CaptureCleanup(U address) { cleanup=address; return 0; }
static void __stdcall CaptureMatrix(const void* matrix) { Matrix(matrix); }
static void __stdcall CaptureTime(float time) { Time(time); }
static void __thiscall ReleaseIndices(void*,U flag) { Require(flag==1); std::printf("Q "); }
static void __thiscall ShutdownDevice(void*) { DeviceShutdown(); }

static void CheckMap(bool trail) {
    U map[3]{},p=P(map);
    U ctors[]={trail ? 0x4c4340u : 0x4c4140u,trail ? 0x4c6610u : 0x4c62e0u,trail ? 0x4c8dc0u : 0x4c8b10u};
    U dtors[]={trail ? 0x4c4370u : 0x4c4170u,trail ? 0x4c6870u : 0x4c6560u,trail ? 0x4bfba0u : 0x4bfb70u};
    for (U i=0;i<3;++i) {
        Call(ctors[i],{0,0,0,0,p});
        Require(map[1] && !map[2]);
        Call(dtors[i],{p});
        Require(!map[1]);
    }
    Call(ctors[0],{0,0,0,0,p});
    U offset=trail ? 0x18 : 0x2c;
    for (U i=0;i<39;++i) {
        U pair[12]{},result[2]{};
        pair[0]=Bits(float(17*i%31));
        pair[offset/4]=i;
        if (trail) Call(0x4c43c0,{0,0,0,0,P(pair)},{p,P(result)});
        else Call(0x4c41d0,{},{p,P(result),P(pair)});
        Require(result[1]==U(i<31) && Word(result[0]+12+offset)==i%31);
        U found{},lower{};
        Call(trail ? 0x4c4510 : 0x4c42e0,{P(pair),p},{P(&found)});
        if (trail) Call(0x4c6640,{p,0,0,0,P(pair),P(&lower)});
        else Call(0x4c6320,{P(pair),0,0,0,P(&lower)},{p});
        Require(found==result[0] && lower==found);
    }
    U first{},last{};
    Call(trail ? 0x4c43a0 : 0x4c41a0,{P(&first),p});
    Call(trail ? 0x4c43b0 : 0x4c41b0,{P(&last),p});
    Require(first==Word(map[1]) && last==map[1] && map[2]==31);
    U it=first;
    U cut{},tail{};
    Require(Call(trail ? 0x4cab60 : 0x4ca7f0,{Word(last+4)})==first);
    Require(Call(trail ? 0x4cb060 : 0x4cb020,{Word(last+4)})==Word(last+8));
    for (U i=0;i<31;++i) {
        if (i==13) cut=it;
        if (i==19) tail=it;
        Require(Call(trail ? 0x4c4f80 : 0x4c4f40,{P(&it),0,P(&last)}));
        U value=Call(trail ? 0x4c4f50 : 0x4c4f00,{P(&it)});
        Require(Call(trail ? 0x4c4f60 : 0x4c4f10,{P(&it)})==value && value==it+12);
        Print(Word(value+offset));
        Call(trail ? 0x4c4f70 : 0x4c4f20,{0,0,0,0,P(&it)});
    }
    Require(Call(trail ? 0x4c72f0 : 0x4c4f30,{P(&it),0,P(&last)}));
    for (U i=0;i<31;++i) {
        Call(trail ? 0x4c72c0 : 0x4c7260,{0,0,0,0,P(&it)});
        U value=Call(trail ? 0x4c72d0 : 0x4c7270,{P(&it)});
        Require(Call(trail ? 0x4c7300 : 0x4c7290,{P(&it)})==it && value==it+12);
        Print(Word(value+offset));
    }
    Require(it==first);
    auto erase=[&](U a,U b) {
        U out{};
        Call(trail ? 0x4c8d00 : 0x4c8a50,{0,0,0,0,p,P(&out)},{a,b});
        Require(out==b);
    };
    erase(first,cut);
    erase(tail,last);
    Require(map[2]==6);
    for (it=cut;it!=last;) {
        Print(Word(it+12+offset));
        Call(trail ? 0x4c72e0 : 0x4c7280,{0,0,0,0,P(&it)});
    }
    Call(trail ? 0x4c44e0 : 0x4c42b0,{p});
    if (!trail) Require(Call(0x4c41c0,{0,p}) && !Call(0x4c6310,{p}));
    Require(!map[2]);
    Call(dtors[2],{p});
}

struct Original {
    U camera[56]{},particle[2]{},trail[2]{};
    U Invoke(U slot,std::initializer_list<U> args={}) const {
        return Call(Word(Word(m)+4*slot),{0,m},args);
    }
    Original() {
        CheckMap(false);
        CheckMap(true);
        HookJump(0xefdfec,reinterpret_cast<void*>(CaptureCleanup));
        HookJump(0x45fa00,reinterpret_cast<void*>(CaptureMatrix));
        HookJump(0x45f4c0,reinterpret_cast<void*>(CaptureTime));
        Require(Call(0x4bfb30)==m && Word(m)==0x1345950);
        Call(0x1065460);
        Require(cleanup==0x109acd0 && Call(0x4c32d0)==m && Word(m)==0x134597c);
    }
    ~Original() { Call(cleanup); }
    void Setup(const float* matrix,float water,bool beams) {
        Word(0x152777c)=Bits(water);
        *reinterpret_cast<bool*>(0x1527771)=beams;
        U data=Call(0x4cd600,{P(camera)});
        Require(data==P(camera)+0x9c);
        std::memcpy(reinterpret_cast<void*>(data),matrix,64);
    }
    void Beam(const BeamData& b) {
        auto beam=MakeBeam(b);
        Invoke(1,{P(&beam)});
    }
    void Add(const Record& r,U slot) {
        auto p=MakeParticle(r);
        auto t=MakeTrail(r);
        Invoke(2,{P(&p),slot ? P(particle+slot-1) : 0});
        Invoke(3,{P(&t),slot ? P(trail+slot-1) : 0});
        for (U i=0;i<2;++i) Destinations(bool(particle[i]),bool(trail[i]));
    }
    void All(const std::vector<Record>& records,const std::vector<BeamData>& beams) {
        std::vector<Particle> pp;
        std::vector<Trail> tt;
        std::vector<render32::Beam> bb;
        for (auto& r:records) {
            pp.push_back(MakeParticle(r));
            tt.push_back(MakeTrail(r));
        }
        for (auto& b:beams) bb.push_back(MakeBeam(b));
        struct {
            Vector<Particle> p;
            Vector<Trail> t;
            Vector<render32::Beam> b;
        } values{};
        if (!pp.empty()) values.p={0,pp.data(),pp.data()+pp.size(),pp.data()+pp.size()};
        if (!tt.empty()) values.t={0,tt.data(),tt.data()+tt.size(),tt.data()+tt.size()};
        if (!bb.empty()) values.b={0,bb.data(),bb.data()+bb.size(),bb.data()+bb.size()};
        Invoke(4,{P(&values)});
    }
    void State() const {
        GroupCounts(Word(m+0x3c),Word(m+0x48),Word(m+0x54),Word(m+0xbc),Word(m+0xa4),Invoke(6)&255);
        Available(Word(m+24),Word(m+36),Word(m+48));
    }
    void Refract(int f,float t,bool target) {
        Shared color{target ? surfaces+1 : nullptr,nullptr};
        Invoke(8,{P(camera),U(f),Bits(t),P(&color)});
    }
    void Draw(bool underwater,int f,float t) { Invoke(5,{P(camera),U(underwater),U(f),Bits(t)}); }
    void Skip() { Invoke(9); }
    void ClearRefraction() { Invoke(7); }
    void Clear() {
        Invoke(0);
        for (U i=0;i<2;++i) particle[i]=trail[i]=0;
    }
    void Verify() const { render32::Verify(); }
    void Reset(bool throughDevice) { Call(throughDevice ? 0x4bf7c0 : 0x4c32e0); }
    void Shutdown() { Call(0x4c32f0); }
    void Finish() {
        U slots[49]{};
        std::copy_n(deviceSlots,24,slots);
        slots[48]=Address(ShutdownDevice);
        Word(0x18f9760)=P(slots);
        U vtable[]{Address(ReleaseIndices)},indices=P(vtable);
        Word(0x18ccb04)=P(&indices);
        Call(0x433a30);
        Require(!Word(0x18cd428) && !Word(0x18ccb04));
        Word(0x18f9760)=P(deviceSlots);
    }
};
} // namespace worldtest

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    stream32::Start();
    auto result=worldtest::RunWorld<worldtest::Original>(argc,argv);
    stream32::Stop();
    return result;
}
