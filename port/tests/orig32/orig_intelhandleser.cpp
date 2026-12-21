#include "taskcounts.h"
#include "bvser.h"
#include "blueprint_types.h"
#include "../intelhandleser_fixture.h"

namespace intelarchive {
using namespace bvser32;
static unsigned char& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }
static float& Scalar(U p) { return *reinterpret_cast<float*>(p); }

struct Original {
    U sim[0xb70/4]{0x1381b24},db[0x100/4]{0x136722c};
    U heights[3]{0,25,17},map[1]{P(heights)};
    U intel,position,counter,recon;
    Original() {
        Redirect(); taskcounts32::Prepare();
        for (U f:{0x89e850,0x89e880,0x89e960,0x89e8b0,
                  0x89f350,0x89f380,0x89fa80,0x89f3b0,0x89f480,0x89f4b0,0x89fae0,0x89f4e0,
                  0x89f8b0,0x89f8e0,0x89fb40,0x89f910,0x89f9f0,0x89fa20,0x89fba0,0x89fa50}) Call(f);
        for (U f:{0xb5e800,0x51c3f0,0x51c5f0,0x1067900,0x1067920,0x1067960,
                  0x1067980,0x10679b0,0x10679f0,0x1067a30,0x106c080,0x107fdd0,
                  0x106f340,0x106f360,0x1080720,0x1080740,0x1080780,0x1080790,0x10807b0,
                  0x10807f0,0x1080830,0x1080850,0x1080890,0x10808d0,0xb661b0}) Call(f);
        bptest::Describe(0x1544d38,4);
        recon=bptest::Describe(0x1544d58,0x100);
        intel=bptest::Describe(0x154e1e0,0x30);
        position=bptest::Describe(0x155e348,0x28);
        counter=bptest::Describe(0x155e320,0x34);
        Check(intel==Call(0x76b130) && position==Call(0x89f000) && counter==Call(0x89fc00));
        U slots[25]{};
        for (U f:{0x89e940,0x89e9d0,0x89e9e0}) Call(f,{P(slots)});
        Check(!std::memcmp(slots+18,reinterpret_cast<void*>(intel+0x48),24));
        U ref[2]{};
        Call(0x81c370,{},{P(ref),P(db)});
        Check(ref[0]==P(db) && ref[1]==recon && Call(0x81c330,{},{P(ref)})==P(db));
        U types[]{intel,position,counter,Lookup(0x1544d38),recon};
        U release[]{0x89e7e0,0x89f190,0x89f600,0x67f7f0,0x67f950};
        for (U j=0;j<5;++j) {
            auto t=types[j];
            bptest::ReleaseType(t);
            U tmp[26]{};
            Call(0xb5cb00,{0,P(tmp)});
            tmp[0]=Word(t);
            if (t==counter || t==recon) Call(t==counter?0x89f640:0x67f990,{P(tmp),0,0,0,P(tmp)});
            Call(Slot(t,9),{0,P(tmp)});
            Call(release[j],{0,0,0,0,P(tmp)});
        }
        for (U t:{intel,recon}) {
            U ref[2]{},storage[64]{};
            Call(Word(t+0x48),{},{P(ref)});
            Check(ref[0] && ref[1]==t);
            if (t==intel) Check(Call(0x76a9a0,{},{P(ref)})==ref[0]);
            Call(Word(t+0x50),{},{ref[0]});
            Call(Word(t+0x54),{},{P(ref),P(storage)});
            Check(ref[0]==P(storage) && ref[1]==t);
            Call(Word(t+0x5c),{},{P(storage)});
        }
        for (U t:{position,counter}) {
            U result[6]{0,0,0,0,0,1};
            Call(Word(t+24),{},{0,0,0,P(result)});
            Check(result[0] && result[1]==t && result[4]==1 && result[5]);
            Call(Word(t+0x50),{},{result[0]});
            U alt[6]{0,0,0,0,0,1},ref[2]{};
            Call(t==position?0x89fc40:0x89fd20,{0,0,0,0,P(alt)});
            Call(t==position?0x89fc50:0x89fd30,{alt[0],0,0,0,P(ref)});
            Check(ref[1]==t && ref[0]==alt[0] && Call(0x89ee10,{},{P(ref)})==alt[0]);
            U a=0,b=0;
            Call(0x89e8e0,{P(&a),ref[0]});
            Check(Call(0x89e930,{P(&a)})==0);
            Call(0x89e9c0,{P(&a),P(&b)});
            Check(!a && Call(0x89e930,{P(&a)})==~0u && b==ref[0]);
            for (U op:{0x89e920,0x89ed60,0x89f020}) Check(Call(op,{P(&b)})==b);
            Call(0x89e900,{P(&b),0,0});
            Check(!b);
        }
    }
    ~Original() {
        for (U f:{0x10b2740,0x10b2710,0x10b26e0,0x10b2680,0x10b2650,0x10b2620,
                  0x10b25c0,0x10b25a0,0x10b2570,0x10b2510,0x10a6a30,0x10a69d0}) Call(f);
    }
    void Bind(U a,bool read) {
        U refs[][2]{{P(sim),Lookup(0x153feb4)},{P(map),Lookup(0x1533ab4)},{P(db),recon}};
        for (auto& ref:refs) {
            if (read) Call(0xb668c0,{0,0,0,0,0,a},{P(ref)});
            else Call(0xb67050,{P(ref),0,0,0,0,a});
        }
    }
    void Save(FILE* f,U n) {
        for (U i=0;i<n;++i) {
            Sample s(i);
            U grid[9]{},value[12]{},handles[9][13]{};
            Call(0x53b890,{},{P(grid),P(map),U(s.Step())});
            for (U j=0;j<9;++j) if (s.Sensor(j)) {
                U h=value[j]=P(handles[j]);
                Call(s.Counter(j)?0x89f070:0x89f030,{h});
                if (s.Counter(j)) { Word(h+40)=P(sim);Word(h+44)=P(db);Word(h+48)=j; }
                else Word(h+32)=s.HasGrid(j)?P(grid):0;
                s.Center(j,reinterpret_cast<float*>(h+4));
                Word(h+16)=s.Radius(j);
                Word(h+20)=U(s.Tick(j));
                Byte(h+24)=s.Active(j);
                Scalar(h+28)=s.Delay(j);
            }
            for (U j=0;j<10;++j) Byte(P(value)+36+j)=s.Flag(j);
            Call(0x89e600,{0,0,0,0,0,P(value)});
            Writer a(f);
            Bind(P(&a),false);
            U owner[2]{};
            Check(Call(0x76a5a0,{P(owner),s.Owned()?P(value):0},{P(&a)})==P(&a));
            if (i<12) {
                U blank[12]{},p[10]{},h[13]{};
                Call(0x89f030,{P(p)});Call(0x89f070,{P(h)});
                float v[]{-1,2,-3};
                p[4]=i+3;
                Call(0x89f060,{P(p),P(v)});
                h[4]=i+10;h[10]=P(sim);h[11]=P(db);h[12]=8;
                Call(i%2?0x89eb30:0x89eb90,{P(blank)},{P(&a)});
                Call(i%2?0x89fc90:0x89fd90,{P(p)},{P(&a)});
                Call(i%2?0x89fd70:0x89ff60,{P(h)},{P(&a)});
                U sensor=i%2?P(h):P(p),reconRef=i%4?P(db):0;
                if (i%3==0) Call(0x89ece0,{P(&sensor),P(owner)},{P(&a)});
                else if (i%3==1) Call(0x89ed40,{P(&sensor),P(owner),0,0,0,P(&a)});
                else Call(0x89ede0,{P(owner),sensor},{P(&a)});
                if (i%3==0) Call(0x8a0260,{P(&reconRef),P(owner)},{P(&a)});
                else if (i%3==1) Call(0x8a02e0,{P(&reconRef),P(owner),0,0,0,P(&a)});
                else Call(0x8a03d0,{P(owner),reconRef},{P(&a)});
                if (i%2) Call(0x8a0290,{0,0,0,0,0,P(&a)},{P(p),P(owner)});
                else Call(0x8a0330,{},{P(&a),P(p),P(owner)});
            }
            Call(0x53cdf0,{0,0,0,0,P(grid)});
        }
    }
    void Load(FILE* f,U n) {
        for (U i=0;i<n;++i) {
            Sample s(i);
            Reader a(f);
            Bind(P(&a),true);
            U owner[2]{},value=0;
            Check(Call(0x76a530,{P(owner),0,0,0,0,P(&a)},{P(&value)})==P(&a));
            Check(bool(value)==s.Owned());
            if (i<12) {
                U blank[12]{},p[10]{},h[13]{};
                Call(0x89f030,{P(p)});Call(0x89f070,{P(h)});
                Call(i%2?0x89eb20:0x89eb80,{P(blank)},{P(&a)});
                Call(i%2?0x89fc80:0x89fd80,{P(&a),P(p)});
                Call(i%2?0x89fd60:0x89ff50,{P(h)},{P(&a)});
                Check(!p[8] && p[4]==i+3 && Scalar(P(p)+4)==-1.f);
                Check(h[4]==i+10 && h[10]==P(sim) && h[11]==P(db) && h[12]==8);
                U old[6]{0,0,0,0,0,1};
                Call(0x89fc40,{0,0,0,0,P(old)});
                if (i%2) Call(0x89ecb0,{P(&a),0,0,0,P(old)},{P(owner)});
                else Call(0x89ed10,{0,0,0,0,P(old),P(&a)},{P(owner)});
                Check(old[0] && Word(old[0]+16)==i+(i%2?10u:3u));
                Call(0x89eb40,{0,old[0]});
                U reconRef=P(db);
                if (i%2) Call(0x8a0210,{P(owner),P(&a),0,0,0,P(&reconRef)});
                else Call(0x8a02d0,{P(owner),0,0,0,P(&a),P(&reconRef)});
                Check(reconRef==(i%4?P(db):0));
                p[4]=0;
                if (i%2) Call(0x8a0220,{P(&a)},{P(p),P(owner)});
                else Call(0x8a0300,{0,0,0,0,P(&a)},{P(p),P(owner)});
                Check(p[4]==i+3);
            }
            if (!value) continue;
            U shared=0;
            for (U j=0;j<9;++j) {
                U h=Word(value+4*j);
                Check(bool(h)==s.Sensor(j));
                if (!h) continue;
                s.Expect(j,reinterpret_cast<void*>(h+4),Word(h+16),int(Word(h+20)),Byte(h+24),Scalar(h+28));
                Check(Word(h)==(s.Counter(j)?0x1382fe8u:0x1382fd8u));
                if (s.Counter(j)) Check(Word(h+40)==P(sim) && Word(h+44)==P(db) && Word(h+48)==j);
                Check(bool(Word(h+32))==s.HasGrid(j));
                if (Word(h+32)) {
                    if (!shared) shared=Word(h+32);
                    Check(Word(h+32)==shared && Word(shared)==P(map) && Word(shared+32)==U(s.Step()));
                }
            }
            for (U j=0;j<10;++j) Check(bool(Byte(value+36+j))==s.Flag(j));
            Call(0x89e600,{0,0,0,0,0,value});
            if (shared) std::printf("%d:%d\n",s.Step(),int(*reinterpret_cast<signed char*>(Word(shared+4)+Word(shared+8)+1)));
            Call(Word(intel+0x50),{},{value});
        }
    }
};
} // namespace intelarchive
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return anires::Run<intelarchive::Original>(argc>1 ? std::atoi(argv[1]) : 512,"intelhandleser32.tmp");
}
