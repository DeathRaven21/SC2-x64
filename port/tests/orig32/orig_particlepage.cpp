#include <array>
#include "particle_stream_probe.h"
#include "../particlepage_fixture.h"

namespace pagetest {
using namespace stream32;
static U cleanup;
static int __cdecl CaptureCleanup(U value) { cleanup=value; return 0; }
struct Lifetime { float start,lifetime; };
struct Page {
    U* buffer;
    Vector<Lifetime> times;
    U first,written,capacity;
};
static_assert(sizeof(Page)==0x20);

static void CheckAdapters(bool trail) {
    Vector<Lifetime> v{};
    Call(trail ? 0x4c6f80 : 0x4c6b30,{0,0,0,0,8,P(&v)});
    Require(Call(trail ? 0x4c6ee0 : 0x4c6a80,{P(&v)})==8);
    Lifetime values[]={{3,4},{5,6},{7,8}};
    Lifetime* it{};
    for (auto& x:values) {
        Call(trail ? 0x4c6f00 : 0x4c6ab0,{0,0,P(&x),0,0,P(&v)},{P(&it),P(v.end)});
        Require(it==v.end-1 && it->start==x.start);
    }
    Call(trail ? 0x4c6f40 : 0x4c6af0,{P(&it),0,0,0,0,P(&v)},{P(v.begin),P(v.begin+1)});
    Require(it==v.begin && v.end==it+2 && it->start==5);
    Call(trail ? 0x4c6fd0 : 0x4c6b90,{0,0,0,0,P(&v)});
    auto a=P(values),end=P(values+3);
    Lifetime copy[3]{};
    auto dest=P(copy);
    for (U fn:{0x4cb370,0x4cce20,0x4cd290}) {
        copy[0]={};
        Call(fn,{},{a,end,dest});
        Require(!std::memcmp(copy,values,sizeof(copy)));
    }
    for (U fn:trail ? std::array<U,2>{0x4cd0f0,0x4cd360} : std::array<U,2>{0x4cd0a0,0x4cd340}) {
        copy[0]={};
        Call(fn,{0,0,a},{end,dest});
        Require(!std::memcmp(copy,values,sizeof(copy)));
    }
    copy[0]={};
    Call(trail ? 0x4cb580 : 0x4cb4c0,{0,a,end},{dest});
    Require(!std::memcmp(copy,values,sizeof(copy)));
    Call(trail ? 0x4cb5b0 : 0x4cb500,{0,0,dest},{3,a});
    Require(copy[2].lifetime==4);
    Call(trail ? 0x4cc390 : 0x4cc300,{dest,0,end},{a});
    Require(!std::memcmp(copy,values,sizeof(copy)));
    Call(trail ? 0x4c7000 : 0x4c6bc0,{0,0,a,0,3,dest});
    Require(copy[2].lifetime==4);
    Call(trail ? 0x4cd230 : 0x4cd210,{dest,P(values+1)});
    Require(copy[0].start==5);
    auto p=Call(trail ? 0x4c9740 : 0x4c6c90,{0,4});
    Require(p!=0);
    Call(trail ? 0x4c9730 : 0x4c6c80,{p});
}

static void ExerciseVector(bool trail) {
    Vector<Lifetime> v{};
    Call(trail ? 0x4c4c50 : 0x4c4810,{P(&v)});
    U insert=trail ? 0x4c9480 : 0x4c9050;
    for (int i=0;i<10;++i) {
        Lifetime a{float(i),float(i+2)};
        Call(insert,{0,P(&v)},{P(v.begin),P(&a)});
    }
    Call(0x4c4850,{0,P(&v)},{16});
    Lifetime a{1,2},b{3,4};
    Call(insert,{0,P(&v)},{P(v.begin+2),P(&a)});
    Call(insert,{0,P(&v)},{P(v.end),P(&b)});
    Lifetime *first=nullptr,*last=nullptr;
    Call(trail ? 0x4c4c90 : 0x4c4940,{P(&first),P(&v)});
    Call(trail ? 0x4c4ca0 : 0x4c4950,{P(&last),P(&v)});
    Require(first==v.begin && last==v.end && Call(trail ? 0x4c4cb0 : 0x4c4960,{0,P(&v)})==12);
    Lifetime* pos{};
    Call(trail ? 0x4c4e60 : 0x4c4b80,{P(&pos),P(&first)},{10});
    Require(Call(trail ? 0x4c4e40 : 0x4c4b60,{P(&pos)})==P(last-2));
    Call(trail ? 0x4c4e50 : 0x4c4b70,{P(&pos)});
    Require(Call(trail ? 0x4c4e70 : 0x4c4b90,{P(&pos),0,P(&last)})&255);
    Call(trail ? 0x4c9450 : 0x4c6cd0,{P(&pos)},{P(first)});
    Require(pos==first);
    Call(0x4c6e00,{P(&pos),11});
    Call(0x4c6e10,{P(&pos)});
    Require(Call(0x4c6e20,{P(&pos),0,P(&last)})&255);
    Call(0x4c93f0,{P(&pos),U(-2)});
    Require(Call(0x4c9400,{P(&pos),P(&first)})==10);
    Print(Hash(first,12*sizeof(Lifetime)));
    Call(trail ? 0x4c4d20 : 0x4c49d0,{0,0,0,0,P(&v)});
    Require(v.begin==v.end);
    Call(trail ? 0x4c4c60 : 0x4c4820,{0,0,0,0,P(&v)});
}
void ParticleTest(const Case& c) {
    ExerciseVector(false);
    U buf[11]{};
    Call(0x4babd0,{P(buf),c.capacity});
    Page page{};
    auto p=P(&page);
    Call(0x4bfe60,{},{p,P(buf)});
    auto upload=[&](const auto& data,float time,bool fail) {
        failParticle=fail;
        std::vector<Particle> pending(data.size());
        for (U i=0;i<data.size();++i) std::memcpy(pending[i].values,data[i].values,112);
        auto* a=pending.data();
        Vector<Particle> v{0,a,a+pending.size(),a+pending.size()};
        U next=c.seed%3;
        Call(0x4bff10,{},{p,Bits(time),P(&v),P(&next)});
        State(page.first,page.written,page.times.begin,next);
        Call(0x4c0190,{p});
    };
    auto prune=[&](int t) {
        bool expired=Call(0x4bfec0,{0,p},{U(t)})&255;
        Advance(expired,page.first);
        Call(0x4c0190,{p});
    };
    upload(c.first,c.time,c.seed%13==3);
    prune(int(c.time));
    upload(c.second,c.time+1,c.seed%13==4);
    prune(int(c.time)+5);
    prune(2000000);
    Call(0x4c4820,{0,0,0,0,P(&page.times)});
    Call(0x4bac20,{0,P(buf)});
}

void TrailTest(const Case& c) {
    ExerciseVector(true);
    U buf[6]{};
    Call(0x4c4570,{P(buf)});
    auto layout=Call(resourceSlots[5],{0,P(&resources)},{10});
    Call(0x4c45a0,{0,0,0,0,P(buf)},{layout});
    Require(Call(0x4c4590,{P(buf)})==100);
    if (!(c.seed%8)) {
        failTrail=false;
        auto* v=reinterpret_cast<void*>(Call(0x4c4630,{0,0,0,0,P(buf)},{1}));
        Require(v);
        std::memset(v,0,4*52);
        Call(0x4c4690,{0,0,0,0,P(buf)});
        Call(0x4c4690,{0,0,0,0,P(buf)});
    }
    Page page{};
    auto p=P(&page);
    Call(0x4c16a0,{p,0,buf[4]},{P(buf)});
    auto upload=[&](const auto& data,float time,bool fail) {
        failTrail=fail;
        std::vector<Trail> pending(data.size());
        for (U i=0;i<data.size();++i) {
            Trail t{};
            std::memcpy(static_cast<void*>(&t),data[i].values,80);
            for (int k=0;k<2;++k) t.textures[k]=tex[data[i].texture[k]];
            if (c.seed&1) Call(0x4c9cc0,{P(&pending[i]),P(&t)});
            else {
                pending[i]=t;
                for (auto* ptr:t.textures) if (ptr) ++ptr->count;
            }
        }
        auto* a=pending.data();
        Vector<Trail> v{0,a,a+pending.size(),a+pending.size()};
        Call(0x4c16f0,{},{p,Bits(time),P(&v)});
        U rest=U(v.end-v.begin);
        State(page.first,page.written,page.times.begin,rest);
        Remaining(rest,v.begin);
        Call(0x4c1a60,{p});
        Call(0x4c3670,{P(&v)});
        Require(v.end==v.begin);
    };
    auto prune=[&](float time) {
        bool expired=Call(0x4c16c0,{0,p,0,0,0,0,Bits(time)})&255;
        Advance(expired,page.first);
        Call(0x4c1a60,{p});
    };
    upload(c.first,c.time,c.seed%11==5);
    prune(c.time);
    upload(c.second,c.time+1,c.seed%11==6);
    prune(c.time+5.25f);
    prune(2000000);
    Call(0x4c4c60,{0,0,0,0,P(&page.times)});
    if (c.seed&1) {
        auto tmp=Call(0xefe00e,{},{sizeof(buf)});
        std::memcpy(reinterpret_cast<void*>(tmp),buf,sizeof(buf));
        Call(0x4bfdf0,{0,0,0,0,tmp});
    } else Call(0x4bfe10,{P(buf)});
    if (c.seed%31==0) ResetIndices();
    Verify();
}
} // namespace pagetest

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    stream32::Start();
    HookJump(0xefdfec,reinterpret_cast<void*>(pagetest::CaptureCleanup));
    Call(0x1065450);
    if (pagetest::cleanup!=0x109acb0) return 3;
    pagetest::CheckAdapters(false);
    pagetest::CheckAdapters(true);
    auto result=pagetest::Run(argc,argv);
    stream32::Stop();
    return result;
}
