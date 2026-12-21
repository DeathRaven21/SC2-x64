#pragma once
#include "../include/gpg/MeshFormatter.h"
#include "float_fixture.h"

using namespace gpg::gal;
using U = uint32_t;

static void Check(bool ok) { if (!ok) std::abort(); }
struct Sample {
    MeshVertex vertex;
    U api, capabilities, offset;
    int influences, stream;
    U fill;
    bool fail;
};

// The first lookup supplies the API. Vary capabilities on the subsequent
// probes so a failed D3D10 candidate can fall back to a D3D9 candidate.
static U reads;
static Sample sample;
static bool ReadCapability() { return (sample.capabilities >> reads++) & 1; }
static void ProbeFormats();
static U Half(U bits);
// Probe signs, exponent transitions, subnormal shifts and tie handling against
// the real 32-bit D3DX entry point even in a short run.
static void CheckHalf() {
    for (U e=0; e<512; ++e) {
        for (U m : {0u,1u,0x0fffu,0x1000u,0x1001u,0x2fffu,0x3000u,0x3001u,
                    0x400000u,0x7fcfffu,0x7fd000u,0x7fd001u,0x7fefffu,0x7ff000u,0x7fffffu})
            floats::Print(Half((e<<23)|m));
        std::putchar('\n');
    }
}
static void Pack(U which, int stream, void* dest);
static int Run(int n) {
    CheckHalf();
    static constexpr U cases[]{
        0,0x80000000,0x3f800000,0xbf800000,0x3f7fffff,0xbf7fffff,
        0x477fe000,0x477fffff,0x00800000,0x7f7fffff,0x7f800000,
        0xff800000,0x7fc12345,0xffa00123,1,0xb3800000,0x33800000
    };
    static constexpr int count[]{-2147483647-1,-1,0,1,2,3,4,5,2147483647};
    floats::Random rng{0x1568ce31};
    for (int i=0; i<n; ++i) {
        U w[27];
        for (U j=0; j<27; ++j) {
            if (i<17) w[j]=cases[(i+j)%17];
            else if (i&1) w[j]=rng.Next();
            else w[j]=floats::Bits((int(rng.Next()%400001)-200000)/100000.f);
        }
        std::memcpy(&sample.vertex,w,sizeof w);
        sample.api=U(i%4);
        sample.capabilities=rng.Next();
        sample.offset=rng.Next()%8+1;
        sample.influences=count[i%9];
        sample.stream=(i&1) ? -(i+1) : i+1;
        sample.fill=rng.Next();
        sample.fail=!(i%7);
        ProbeFormats();
        for (U which=0; which<3; ++which) {
            for (int stream : {0,sample.stream}) {
                U packed[20];
                for (U& value : packed) value=sample.fill;
                Pack(which,stream,reinterpret_cast<unsigned char*>(packed)+sample.offset);
                floats::Print(packed);
            }
        }
        std::putchar('\n');
    }
    return 0;
}
