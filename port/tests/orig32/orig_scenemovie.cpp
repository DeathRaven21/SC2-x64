#include "scene_movie.h"
#include "shape_batch.h"
#include "classic_locale.h"

namespace scenemovie {
static void __stdcall LabelText(U owner,stats32::Text* value,U a,U b) {
    Check(!a && !b);
    auto* text=reinterpret_cast<stats32::Text*>(owner+0x7c);
    Check(std::strcmp(text->c_str(),value->c_str()));
    Call(0x405770,{0,P(text)},{P(value->c_str()),value->size});
}
struct Original : MovieHost {
    U scene[12]{},definition[30]{},rect[7]{},control[0xb0/4]{},label[0xa0/4]{};
    U p=P(control);
    stats32::Text& Caption() { return *reinterpret_cast<stats32::Text*>(label+31); }
    unsigned char& Byte(unsigned i) { return reinterpret_cast<unsigned char*>(control)[i]; }
    explicit Original(U n):MovieHost(n) {
        rect[0]=data.Left();rect[1]=data.Right();rect[2]=data.Top();rect[3]=data.Bottom();
        rect[6]=Bits(data.Rotation());
        definition[4]=P(rect);definition[5]=P("op_movie");definition[6]=P("");
        definition[7]=definition[8]=1;
        definition[27]=P(data.Path());definition[28]=Bits(data.Opacity());definition[29]=(n/2)%3;
        stats32::Init(Caption(),"");
        Check(Call(0xb1def0,{0,P(definition)},{p,P(scene)})==p && control[0]==0x13a532c);
        Call(0xb1e060,{0,p});
        if (data.Label()) control[0xac/4]=P(label);
        *reinterpret_cast<int*>(0x18f2500)=data.Subtitle();
        *reinterpret_cast<int*>(0x18f2504)=data.Audio();
    }
    ~Original() {
        if (data.n&1) Check(Call(0xb1dfb0,{0,p},{0})==p);
        else Call(0xb1dfd0,{},{p});
        stats32::Take(Caption());
    }
    bool Open(const char* path,bool fit,bool stream) {
        return (Call(0xb1e3e0,{0,P(path)},{p,U(fit),U(stream)})&255)!=0;
    }
    void Play() { Call(0xb1e630,{p}); }
    void Stop() { Call(0xb1e660,{p}); }
    void Pause(bool value) { Call(value?0xb1e680:0xb1e6a0,{p}); }
    void Suspend(bool value) { Call(0xb1e6c0,{0,p},{U(value)}); }
    void Disabled(bool value) { disabled=value; }
    void Update() { Call(0xb1e070,{0,p},{0}); }
    void Draw() {
        shapes::Session batch;
        Call(0xb1e160,{0,p},{P(&batch)});
        batch.Flush();
    }
    void Inspect() {
        const auto* path=reinterpret_cast<const stats32::Text*>(p+0x88);
        float rotation,opacity;
        std::memcpy(&rotation,control+8,4);
        std::memcpy(&opacity,control+0xa8/4,4);
        scenemovie::Inspect(control[0x84/4],Byte(0xa4),Byte(0x80),Byte(0xa5),path->c_str(),
                            int(control[2]),int(control[3]),int(control[4]),int(control[5]),
                            opacity,rotation,Caption().c_str());
    }
};
} // namespace scenemovie

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    ClassicLocale32 locale;
    shapes::InitShapes();
    scenemovie::MovieHost::Setup();
    HookJump(0xb1b3d0,reinterpret_cast<void*>(scenemovie::LabelText));
    return scenemovie::Run<scenemovie::Original>(argc,argv);
}