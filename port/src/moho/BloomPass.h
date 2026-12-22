#pragma once
#include "WaterPass.h"
#include "ShaderBindings.h"

namespace Moho::draw::post {

using Samples=std::array<gpg::Vector4,16>;
using Palette=std::array<gpg::Vector4,24>;
Samples Downsample(unsigned width,unsigned height);                             // 0x9fcba0
double GaussianWeight(float x,float y,float sigma);                            // 0x9fc7c0
Samples Gaussian13(unsigned width,unsigned height,float gain);                // 0x9fc9a0
Samples Downsample3x3(unsigned width,unsigned height);                          // 0x9fcc70
Samples Downsample4x4(unsigned width,unsigned height);                          // 0x9fcd50
Samples Downsample8(unsigned width,unsigned height);                            // 0x9fce60
Palette StarPalette();

struct Focus {
    float nearOffset=0,farOffset=0,sharpenNear=0,sharpenFar=0;
    float strength=0,fade=0,base=0;
    bool enabled=false;

    template<class Host>
    void Apply(Host& host,float distance,float range) const {                     // 0xa01ab0
        const float scale=1.f/range;
        host.DepthOfField((distance+nearOffset)*scale,1.f/((farOffset-nearOffset)*scale));
        host.Sharpen({(distance+sharpenNear)*scale,1.f/((sharpenFar-sharpenNear)*scale),
                      strength+fade,base-fade});
    }
};

enum class Surface { Color,Depth,Grade1,Grade2,Fog,Half,Temporary,Star,Ray1,Ray2,Result,Output };
enum class Program { Downsample,Extract,Threshold,Blur,Streak,Scale,Add,AddStar,
                     Correct,CorrectFog,CorrectDepth,CorrectBoth,Count };

template<class Host>
bool Allocate(Host& host,unsigned width,unsigned height) {
    for (auto surface:{Surface::Half,Surface::Temporary,Surface::Star,
                       Surface::Ray1,Surface::Result,Surface::Ray2}) {
        const unsigned divisor=surface<=Surface::Temporary?2:4;
        if (!host.Create(surface,width/divisor,height/divisor,2)) return false;
    }
    return true;
}

struct Filter {
    int token=-1;
    std::array<ShaderBinding,6> inputs{};
};

using Looks=std::array<std::string,3>;
struct Programs {
    std::array<Filter,unsigned(Program::Count)> filters;
    Looks names;
    bool Initialize(ShaderBindings&);                                          // 0x9f7b70
    bool Matches(const Looks&) const;
    bool Correct(ShaderBindings&,unsigned flags);

    // The shader variant depends on successful sheet lookups, as well as
    // the per-view fog and depth switches. A reload invalidates this set.
    template<class Host>
    bool Configure(ShaderBindings& shaders,const Looks& paths,Host& host) {      // 0x9f9960
        if (Matches(paths)) return true;
        unsigned flags=0;
        for (unsigned i=0;i<paths.size();++i) {
            if (!paths[i].empty() && host.Lookup(i,paths[i])) flags|=1u<<i;
        }
        if (!Correct(shaders,flags)) return false;
        names=paths;
        return true;
    }
};

struct Star {
    bool enabled=false;
    float threshold=0;
    unsigned rays=4;
    float angle=2.43f,spacing=.8f,tint=.7f,attenuation=.93f,strength=2;
    unsigned passes=3;

    Samples Weights(const Palette&,unsigned pass,float x,float y,float decay) const; // 0x9fc190

    template<class Host>
    void Draw(Host& host,unsigned w,unsigned h,const Palette& colors) const {     // 0x9fbbe0
        using Wide=long double;
        host.Viewport(w,h);
        host.Offset(.5f/w,.5f/h);
        const float inverse=1.f/rays;
        host.BloomValues(0,inverse);
        const float rotation=6.28318548f*inverse;
        const float step=1.f/spacing;
        const float power=float((std::atan(Wide(.39269909262657166))+.1f)*280.f);
        for (unsigned i=0;i<rays;++i) {
            float radians=float(Wide(i)*rotation+angle);
            float dx=float(float(Sine(radians))/(Wide(step)*w));
            float dy=float(float(Cosine(radians))/(Wide(step)*h));
            float decay=float(Wide(power)/(w+h)*1.2f);
            Surface input=Surface::Star;
            for (unsigned pass=0;pass<passes;++pass) {
                const bool last=pass+1==passes;
                host.Select(last?Program::Scale:Program::Streak);
                host.Texture(input,0);
                Surface target=last?Surface::Result:(pass&1?Surface::Ray2:Surface::Ray1);
                host.Target(target);
                if (last && !i) host.Clear();
                auto samples=Weights(colors,pass,dx,dy,decay);
                host.Taps(samples.data(),16);
                host.Quad();
                dx*=8; dy*=8; decay*=8;
                input=target;
            }
        }
    }
};

struct Settings {
    bool enabled=false;
    float gain=1.4f,sigma=1.8f,strength=1;
    int iterations=1;
    float spacing=1,spacingScale=1;
    Star star;
    Focus focus;
};

struct Pass {
    unsigned width,height;
    bool fog=false,depth=true,correct=true,bloom=true,star=true;

    template<class Host>
    void Blur(Host& host,const Settings& s) const {                             // 0x9fb7a0
        unsigned w=width/2,h=height/2;
        host.Viewport(w,h);
        host.Offset(.5f/w,.5f/h);
        float scale=s.spacing;
        host.Select(Program::Blur);
        for (int i=0;i<s.iterations;++i) {
            auto horizontal=water::Gaussian(w,h,s.sigma,0,s.gain,scale);
            auto vertical=water::Gaussian(w,h,s.sigma,1.57079637f,s.gain,scale);
            scale*=s.spacingScale;
            host.Taps(horizontal.data(),15);
            host.Target(Surface::Temporary);
            host.Texture(Surface::Half,0);
            host.Quad();
            host.Taps(vertical.data(),15);
            host.Target(Surface::Half);
            host.Texture(Surface::Temporary,0,false);
            host.Quad();
        }
    }

    // Both reductions take their input from the scene color saved before
    // correction. The corrected scene remains the destination of the add.
    template<class Host>
    void Draw(Host& host,const Settings& s,const Palette& colors) const {       // 0x9fa0e0
        unsigned w=width/2,h=height/2;
        const bool defocus=depth && s.focus.enabled;
        const bool streaks=star && s.star.enabled;
        auto reduce=[&](Program program) {
            host.Viewport(w,h);
            host.Offset(.5f/w,.5f/h);
            // Only the first four vectors are initialized and sampled.
            auto kernel=Downsample(width,height);
            host.Taps(kernel.data(),16);
            host.Target(Surface::Half);
            host.Select(program);
            host.Texture(Surface::Color,0);
            host.Quad();
        };
        host.ClearTextures();
        if (defocus) {
            reduce(Program::Downsample);
            host.Target(Surface::Output);
            host.Viewport(width,height);
        }
        host.Offset(.5f/width,.5f/height);
        if (correct) {
            host.Select(Program(unsigned(Program::Correct)+unsigned(fog)+2*unsigned(defocus)));
            host.Texture(Surface::Color,0);
            host.Texture(Surface::Depth,1);
            host.Texture(Surface::Grade1,2);
            host.Texture(Surface::Grade2,3);
            host.Texture(Surface::Fog,4);
            host.Texture(Surface::Half,5);
            host.Quad();
            host.ClearTextures();
        }
        if (!bloom || !s.enabled) return;
        reduce(Program::Extract);
        if (streaks) {
            host.Viewport(w/2,h/2);
            host.Offset(.5f/(w/2),.5f/(h/2));
            auto kernel=Downsample(w,h);
            host.Taps(kernel.data(),4);
            const float scale=1.f-s.star.threshold;
            host.BloomValues(s.star.threshold,std::fabs(scale)<1.e-6f?1.f:1.f/scale);
            host.Target(Surface::Star);
            host.Select(Program::Threshold);
            host.Texture(Surface::Half,0);
            host.Quad();
        }
        Blur(host,s);
        if (streaks) s.star.Draw(host,w/2,h/2,colors);
        host.Offset(.5f/width,.5f/height);
        host.Target(Surface::Output);
        host.Viewport(width,height);
        host.BloomValues(s.strength,s.star.strength);
        host.Select(streaks?Program::AddStar:Program::Add);
        host.Texture(Surface::Half,0);
        if (streaks) host.Texture(Surface::Result,1);
        host.Quad();
        host.Offset(.5f/width,.5f/height);
    }
};
} // namespace Moho::draw::post
