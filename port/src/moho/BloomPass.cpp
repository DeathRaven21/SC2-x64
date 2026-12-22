#include "BloomPass.h"
#include "../gpg/FloatExp.h"
#include <cstring>
#include <cmath>

namespace Moho::draw::post {

bool Programs::Initialize(ShaderBindings& shaders) {
    auto select=[&](Program kind,const ShaderDefines& defs) {
        const bool blend=kind>=Program::Scale;
        auto& id=filters[unsigned(kind)].token;
        id=shaders.GetProgram("/effects/frame.hlsl",kind>=Program::Add?"Bloom":"Gaussian",
                              defs,blend?"BloomState":"ScreenState",3,true,true);
        return id!=-1;
    };
    if (!select(Program::Downsample,{{"SAMPLES","4"}}) ||
        !select(Program::Extract,{{"SAMPLES","4"},{"PREMULTIPLIED_ALPHA","1"}}) ||
        !select(Program::Threshold,{{"SAMPLES","4"},{"THRESHOLD","1"}}) ||
        !select(Program::Blur,{{"SAMPLES","15"}}) ||
        !select(Program::Streak,{{"SAMPLES","8"},{"OFFSET_WEIGHTS","1"}}) ||
        !select(Program::Scale,{{"SAMPLES","8"},{"OFFSET_WEIGHTS","1"},{"SCALE","1"}}) ||
        !select(Program::Add,{}) ||
        !select(Program::AddStar,{{"ADD_RESULT","1"}})) return false;
    for (unsigned i=0;i<unsigned(Program::Correct);++i) {
        auto& filter=filters[i];
        auto* sampler=i<3?"DownsampleSampler":i<6?"BloomBorderSampler":"BloomSampler";
        filter.inputs[0]=shaders.GetBinding(filter.token,"SourceMap",sampler);
        if (i==unsigned(Program::Scale) || i==unsigned(Program::AddStar))
            filter.inputs[1]=shaders.GetBinding(filter.token,"ResultMap",sampler);
    }
    return true;
}

bool Programs::Matches(const Looks& paths) const {
    if (filters[unsigned(Program::Correct)].token<0) return false;
    for (unsigned i=0;i<paths.size();++i)
        if (_stricmp(names[i].c_str(),paths[i].c_str())) return false;
    return true;
}

bool Programs::Correct(ShaderBindings& shaders,unsigned flags) {
    ShaderDefines common;
    if (flags&1) common.emplace_back("COLOR_CORRECT1_MAP","1");
    if (flags&2) common.emplace_back("COLOR_CORRECT2_MAP","1");
    if (flags&4) common.emplace_back("FOG_CORRECT_MAP","1");
    for (unsigned i=0;i<4;++i) {                                               // 0x9fb1e0
        auto defs=common;
        if (i&2) defs.emplace_back("DEPTH_OF_FIELD","1");
        if (i&1) defs.emplace_back("FOG","1");
        auto& filter=filters[unsigned(Program::Correct)+i];
        int id=shaders.GetProgram("/effects/frame.hlsl","ColorCorrect",defs,
                                  "ScreenState",3,true,true);
        if (id<0) return false;
        filter.token=id;
        filter.inputs[0]=shaders.GetBinding(id,"SourceMap","ScreenSampler");
        filter.inputs[1]=shaders.GetBinding(id,"FogOfWarSourceMap","ScreenSampler");
        filter.inputs[2]=shaders.GetBinding(id,"ColorCorrect1","PcloudSampler");
        filter.inputs[3]=shaders.GetBinding(id,"ColorCorrect2","PcloudSampler");
        filter.inputs[4]=shaders.GetBinding(id,"FogCorrect","PcloudSampler");
        filter.inputs[5]=shaders.GetBinding(id,"DepthOfField","BloomSampler");
    }
    return true;
}

namespace {
template<int N>
Samples Square(unsigned width,unsigned height) {
    Samples samples{};
    float dx=float(1.L/width),dy=float(1.L/height);
    constexpr float half=.5f*(N-1);
    for (int y=0;y<N;++y) {
        float v=(y-half)*dy;
        for (int x=0;x<N;++x)
            samples[N*y+x]={1.f/(N*N),(x-half)*dx,v,1};
    }
    return samples;
}
} // namespace

double GaussianWeight(float x,float y,float sigma) {
    double variance=double(sigma)*sigma;
    // FCHS follows the division, including when zero divided by zero
    // produces an indefinite value. Keep the x87 exponent range until
    // the final normalization, even for a subnormal double result.
    volatile double ratio=(double(x)*x+double(y)*y)/(variance+variance);
    const auto numerator=gpg::ExpX87(-ratio);
    const double denominator=std::sqrt(variance*6.28318548f);
    // Round the quotient once at 53 bits before storing the result.
    unsigned short saved;
    __asm__ volatile("fnstcw %0" : "=m"(saved));
    unsigned short precise=(saved&~0x0300u)|0x0200u;
    double result;
    __asm__ volatile("fldcw %3; fldt %1; fdivl %2; fstpl %0; fldcw %4"
                     : "=&m"(result) : "m"(numerator),"m"(denominator),"m"(precise),"m"(saved) : "st");
    return result;
}

Samples Gaussian13(unsigned width,unsigned height,float gain) {
    Samples samples{};
    float dx=float(1.L/width),dy=float(1.L/height);
    double total=0;
    unsigned index=0;
    for (int x=-2;x<=2;++x) {
        for (int y=-2;y<=2;++y) {
            if (std::abs(x)+std::abs(y)>2) continue;
            auto weight=GaussianWeight(float(x),float(y),1);
            total+=weight;
            samples[index++]={float(weight),x*dx,y*dy,1};
        }
    }
    float normalize=1.f/float(total);
    for (unsigned i=0;i<index;++i) samples[i].x=samples[i].x*normalize*gain;
    return samples;
}

Samples Downsample3x3(unsigned width,unsigned height) { return Square<3>(width,height); }
Samples Downsample4x4(unsigned width,unsigned height) { return Square<4>(width,height); }
Samples Downsample8(unsigned width,unsigned height) {
    static constexpr float offsets[][2]={
        {-1.5f,-1.5f},{-.5f,-.5f},{-1.5f,.5f},{-.5f,1.5f},
        {1.5f,1.5f},{.5f,.5f},{1.5f,-.5f},{.5f,-1.5f}
    };
    Samples samples{};
    float dx=float(1.L/width),dy=float(1.L/height);
    for (unsigned i=0;i<8;++i)
        samples[i]={.125f,offsets[i][0]*dx,offsets[i][1]*dy,1};
    return samples;
}

Samples Downsample(unsigned width,unsigned height) {
    Samples samples{};
    if (width && height) {
        float dx=1.f/width,dy=1.f/height;
        for (unsigned j=0;j<2;++j) {
            float v=(float(j)-.5f)*dy;
            samples[2*j]={.25f,-.5f*dx,v,1};
            samples[2*j+1]={.25f,.5f*dx,v,1};
        }
    }
    return samples;
}

// The three passes go from neutral gray to alternating colors near the
// outside of each ray. The table is initialized at 0x9f928e.
Palette StarPalette() {
    static constexpr gpg::Vector3 colors[]={
        {.5f,.5f,.5f}, {.8f,.3f,.3f}, {1,.2f,.2f}, {.5f,.2f,.6f},
        {.2f,.2f,1}, {.2f,.3f,.7f}, {.2f,.6f,.2f}, {.3f,.5f,.3f}
    };
    Palette palette{};
    for (unsigned j=0;j<3;++j) {
        float t=(j+1)*(1.f/3);
        auto channel=[t](float v){ return v+(.63f-v)*t; };
        for (unsigned i=0;i<8;++i) {
            auto c=colors[i];
            palette[8*j+i]={channel(c.x),channel(c.y),channel(c.z),1};
        }
    }
    return palette;
}

Samples Star::Weights(const Palette& colors,unsigned pass,float x,float y,float decay) const {
    Samples taps{};
    if (pass>=passes || passes>3) return taps;
    for (unsigned i=0;i<8;++i) {
        float value=float(std::pow(static_cast<long double>(attenuation),
                                   static_cast<long double>(decay)*i));
        auto color=colors[8*(passes-pass-1)+i];
        auto channel=[&](float c){ return ((c-.63f)*tint+.63f)*value*(pass+1)*.5f; };
        taps[i]={channel(color.x),channel(color.y),channel(color.z),1};
        float u=x*i,v=y*i;
        if (std::fabs(u)>=.9f || std::fabs(v)>=.9f)
            taps[i]={taps[i].x*0.f,taps[i].y*0.f,taps[i].z*0.f,0};
        else taps[8+i]={u,v,0,0};
    }
    return taps;
}
} // namespace Moho::draw::post
