#include "orig32.h"
#include "../device_fixture.h"

struct Control { U vf, refs, weak; };
static Control controls[7];
static U labels[]{0,1,2,3,4,5,6};
struct Ref { U* id; Control* control; };
static Ref Share(U i) {
    if (!i) return {};
    ++controls[i].refs;
    return {&labels[i], &controls[i]};
}
static U Id(Ref r) {
    if (!r.id) { if (r.control) std::abort(); return 0; }
    if (r.control != &controls[*r.id]) std::abort();
    return *r.id;
}
struct Output {
    U vf;
    Ref cube;
    U face;
    Ref colors[2], depth;
    U x,y,z;
};
struct Device { U* vt; Output out; U api; };
static_assert(sizeof(Output) == 0x34);
static U table[18], expected;
static Device* Active() { return *reinterpret_cast<Device**>(0x18f3238); }

static Device* Construct(Device* d, U api) {
    if (Active()) std::abort();
    std::memset(d,0,sizeof(*d));
    if (Call(0xb9b3f0,{0,0,0,0,P(d)}) != P(d) || P(d->vt) != 0x13a70dc) std::abort();
    d->vt = table;
    d->api = api;
    Event(10 + api);
    return d;
}
static Device* __stdcall New9(Device* d) { return Construct(d,1); }
static Device* __stdcall New10(Device* d) { return Construct(d,2); }
static void Init(Device* d, U* c) {
    if (Active() != d || d->api != c[1]) std::abort();
    Event(20 + d->api);
}
static void __thiscall Init9(Device* d,U* c) { Init(d,c); }
static void __stdcall Init10(Device* d,U* c) { Init(d,c); }
static void __thiscall Drop(Device* d,U flags) {
    if (Active() != d || flags != 1) std::abort();
    Event(30 + d->api);
    Call(0xb9b3e0,{0,P(d)});
    std::free(d);
}
template<U I> static Ref* __thiscall Return(Device* d, Ref* out, U arg) {
    if (d != Active()) std::abort();
    CheckFactory(I, I == 14 ? arg : *reinterpret_cast<U*>(arg),expected);
    *out = Share(wanted);
    return out;
}
static bool Start(unsigned api) {
    U config[]{0,api};
    U device = Call(0xb95e10,{0,0,0,0,0,P(config)});
    if (device != Call(0xb95f60) || bool(device) != bool(Call(0xb95f50)&255)) std::abort();
    return device;
}
static void Finish() { Call(0xb95f30); }
static U Make(U k) {
    static constexpr U targets[]{0xb98160,0xb99fe0,0xb99cd0,0xb95870,0xb95a80,0xb9a0a0,0xb9a080,0xb992d0,0xb99a80};
    expected = k;
    Ref out{};
    if (Call(targets[op-9],{0,0,op == 14 ? k : P(&k),0,P(&out)}) != P(&out)) std::abort();
    U id = Id(out);
    Call(0x432e60,{0,P(&out)});
    return id;
}
static void Counts() {
    for (auto& r : controls) std::printf("%u ",r.refs);
}
static void Dump(const Output& c) {
    if (c.vf != 0x133f82c) std::abort();
    PrintOutput(Id(c.cube),c.face,Id(c.colors[0]),Id(c.colors[1]),Id(c.depth),c.x,c.y,c.z);
}
static void Apply(const Request& q) {
    Output out{}, copy{}, prev{};
    if (!q.mode) Call(0xb99510,{0,P(&out)});
    else {
        Ref a = Share(q.first), d = Share(q.depth);
        if (q.mode == 3) {
            Ref b = Share(q.second);
            Call(0xb997e0,{}, {P(&out),P(a.id),P(a.control),P(b.id),P(b.control),P(d.id),P(d.control),q.x,q.y});
        } else {
            Call(q.mode==2 ? 0xb996c0 : 0xb99580,{0,0,q.face},
                {P(&out),P(a.id),P(a.control),P(d.id),P(d.control),q.x,q.y});
        }
    }
    Dump(out);
    out.z = q.z;
    Call(0x432d80,{0,0,0,0,0,P(&out)},{P(&copy)});
    Call(0xb99510,{0,P(&prev)});
    Regs r{0,P(Active())};
    Call(0xb96100,r,{P(&prev)});
    Dump(prev);
    Call(0xb95f70,r,{P(&copy)});
    Call(0xb95f70,r,{P(&out)});
    Call(0xb96100,r,{P(&prev)});
    Dump(prev);
    Counts();
    Call(0xb999a0,{0,P(&prev)});
    Call(0xb999a0,{0,P(&copy)});
    Call(0xb999a0,{0,P(&out)});
}
#include "../device_script.inc"
int main(int argc, char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    for (unsigned j=1;j<7;++j) controls[j] = {0,1,1};
    table[0] = P(reinterpret_cast<void*>(Drop));
    table[9] = P(reinterpret_cast<void*>(Return<9>));
    table[10] = P(reinterpret_cast<void*>(Return<10>));
    table[11] = P(reinterpret_cast<void*>(Return<11>));
    table[12] = P(reinterpret_cast<void*>(Return<12>));
    table[13] = P(reinterpret_cast<void*>(Return<13>));
    table[14] = P(reinterpret_cast<void*>(Return<14>));
    table[15] = P(reinterpret_cast<void*>(Return<15>));
    table[16] = P(reinterpret_cast<void*>(Return<16>));
    table[17] = P(reinterpret_cast<void*>(Return<17>));
    HookJump(0xb9b410,reinterpret_cast<void*>(New9));
    HookJump(0xbafda0,reinterpret_cast<void*>(New10));
    HookJump(0xb9b690,reinterpret_cast<void*>(Init9));
    HookJump(0xbb0090,reinterpret_cast<void*>(Init10));
    return Run(argc > 1 ? std::atoi(argv[1]) : 12000);
}
