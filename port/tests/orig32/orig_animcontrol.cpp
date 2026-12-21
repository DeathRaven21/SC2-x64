#include "animcontrol.h"

namespace animtest {
using anim32::Word;
struct Original {
    static void Setup() { scm32::Prepare(); }
    static void Finish() { anim32::Finish(); }
    anim32::Mesh mesh;
    anim32::Clip clip;
    anim32::Control anim;
    U p=anim.p;
    U saved[3]{};
    std::vector<int> indices;
    Original(const std::string& path,const std::string& source,U mode)
        :mesh(source),clip(path),anim(clip,mesh,mode) {
        Check(Call(0xb31990,{p})==clip.p && mesh.handle.control->strong==2);
        anim32::Control hit(clip,mesh,mode);
        Check(Word(hit.p+0x64)==Word(p+0x64)+1);
        U bytes=Word(p+0x58)-Word(p+0x54);
        Check(bytes==Word(hit.p+0x58)-Word(hit.p+0x54));
        Check(!std::memcmp(reinterpret_cast<void*>(Word(hit.p+0x54)),reinterpret_cast<void*>(Word(p+0x54)),bytes));
    }
    ~Original() {
        if (!indices.empty()) std::memcpy(anim.data+21,saved,12);
        Check(mesh.handle.control->strong==2);
    }
    void Invalid() {} // Do not query original key pointers for invalid spans.
    void Header(U n) {
        Check(Word(p+0x58)-Word(p+0x54)==n*4);
        Emit(Word(p+0x64));
        Emit(Word(p+0x60));
        Emit(CallSSE(0xb31980,{p}));
        Emit(reinterpret_cast<void*>(Word(p+0x54)),n);
        Step();
        if (binary) return;
        U fade[7]{},copy[7]{};
        Call(0xb344f0,{P(fade)});
        Call(0xb34600,{P(fade),0,0,0,0,0,floats::Bits(1.f)});
        Call(0xb34560,{0,0,0,0,P(fade)},{0,floats::Bits(.6f)});
        Call(0xb34630,{0,P(fade)},{floats::Bits(.075f)});
        Call(0xb34560,{0,0,0,0,P(fade)},{floats::Bits(.5f),floats::Bits(.25f)});
        Emit(fade,7);
        Call(0xb34600,{P(fade),0,0,0,0,0,floats::Bits(trial%3 ? .25f : 1.f)});
        Call(0xb34520,{P(copy),P(fade)});
        Check(!std::memcmp(fade,copy,28));
        Emit(fade,7);
        for (float duration:{.001f,.5f,-.4f,.75f,.0001f,0.f}) {
            Call(0xb34560,{0,0,0,0,P(fade)},{floats::Bits(duration>.5f ? .75f : 0.f),floats::Bits(duration)});
            Emit(fade,7);
            for (float dt:{.1f,.05f,.2f,.35f,.35f,.0f}) {
                Call(0xb34630,{0,P(fade)},{floats::Bits(dt)});
                Emit(fade,7);
            }
            Step();
        }
    }
    void IdentityMap(U n) {
        std::memcpy(saved,anim.data+21,12);
        for (U i=0;i<n;++i) indices.push_back(int(i));
        Word(p+0x54)=P(indices.data());
        Word(p+0x58)=Word(p+0x5c)=P(indices.data()+indices.size());
    }
    void Time(float t) {
        Check(Call(0xb319a0,{0,0,0,0,p,0,floats::Bits(t)})&255);
        Emit(anim.data+11,3);
        Check(Word(p+0x7c)&255);
        Emit(anim.data+27,2);
        U first=clip.data[12]+28,stride=8+Word(clip.data[11]+16)*28;
        Emit((Word(p+0x74)-first)/stride);
        Emit((Word(p+0x78)-first)/stride);
    }
    void Sample(U i) {
        U a[7]{},b[7]{};
        bool ok=Call(0xb31ce0,{P(a),p},{i})&255;
        Check(Call(0xb31960,{p})&255);
        Check(!(Word(p+0x7c)&255) && Word(p+0x6c)==0xbf800000);
        Check((Call(0xb31ce0,{P(b),p},{i})&255)==ok && !(Word(p+0x7c)&255));
        Check(!std::memcmp(a,b,sizeof a));
        Check(Call(0xb31950,{p})&255);
        Emit(ok);
        if (ok) Emit(a,7);
    }
};
} // namespace animtest
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return animtest::Run<animtest::Original>(argc,argv);
}
