#include "../src/moho/BloomPass.h"
#include "bloompass_fixture.h"

namespace bloomtest {
namespace post=Moho::draw::post;
struct Library final : Moho::ShaderBindings {
    int next=0;
    int GetProgram(const std::string& path,const std::string& technique,
                   const Moho::ShaderDefines& defs,const std::string& state,
                   U flags,bool option,bool globals) override {
        std::printf("Program %s %s %s %u %u %u",path.c_str(),technique.c_str(),
                    state.c_str(),flags,U(option),U(globals));
        for (auto& d:defs) std::printf(" %s=%s",d.first.c_str(),d.second.c_str());
        std::puts("");
        return next++;
    }
    Moho::ShaderBinding GetBinding(int id,const std::string& name,const std::string& sampler) override {
        std::printf("Bind %u %s %s\n",U(id),name.c_str(),sampler.c_str());
        return {};
    }
    bool Lookup(U,const std::string& path) {
        std::printf("Lookup %s\n",path.c_str());
        return path!="miss";
    }
    bool Create(post::Surface,unsigned w,unsigned h,unsigned format) {
        std::printf("Target %u %u %u\n",w,h,format);
        return true;
    }
    void Initialize() {
        post::Programs programs;
        if (!post::Allocate(*this,1281,721)) std::abort();
        if (!programs.Initialize(*this)) std::abort();
        for (auto& color:post::StarPalette()) Print(color);
        std::puts("");
        Configure([&](const char* a,const char* b,const char* c) {
            if (!programs.Configure(*this,{a,b,c},*this)) std::abort();
        });
    }
};
struct Test {
    bool streak=false;
    void DepthOfField(float x,float y) { Pair(2,x,y); }
    void Sharpen(Vector4 v) { Print(v); }
    void BloomValues(float x,float y) { Pair(1,x,y); }
    void Offset(float x,float y) { Pair(0,x,y); }
    void ClearTextures() { Reset(); }
    void Clear() { bloomtest::Clear(); }
    void Viewport(U w,U h) { bloomtest::Viewport(w,h); }
    void Taps(const Vector4* p,U n) { Samples(p,n,streak); }
    void Target(post::Surface t) { bloomtest::Target(U(t)); }
    void Select(post::Program id) {
        streak=id==post::Program::Scale || id==post::Program::Streak;
        Program(U(id));
    }
    void Texture(post::Surface t,U slot,bool sampler=true) {
        bloomtest::Texture(U(t),slot);
        if (sampler) Sampler(slot);
    }
    void Quad() { bloomtest::Quad(); }
    void Step(const Case& c) {
        auto flag=[&](U n){return bool(c.flags&(1u<<n));};
        post::Settings s{flag(2),c.gain,c.sigma,c.level,int(c.count),c.spacing,c.multiplier,
            {flag(3),c.threshold,c.rays,c.angle,c.length,c.tint,c.decay,c.starLevel,c.passes},
            {c.nearOffset,c.farOffset,c.sharpNear,c.sharpFar,c.strength,c.fade,c.base,flag(1)}};
        s.focus.Apply(*this,c.distance,c.range);
        post::Pass pass{c.w,c.h,flag(0),flag(4),flag(5),flag(6),flag(7)};
        pass.Draw(*this,s,post::StarPalette());
    }
};
}
int main(int argc,char** argv) {
    bloomtest::Library{}.Initialize();
    return bloomtest::Run<bloomtest::Test>(argc>1?std::atoi(argv[1]):1024);
}
