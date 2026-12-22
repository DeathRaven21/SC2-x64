#include "bdf.h"
#include "spatial_entities.h"
#include "vector_unwind.h"
#include "../sceneradial_fixture.h"

namespace sceneradial {
using vector32::Read;
inline U Id(U p) { return p?Read(Read(p+0x48)+28):0; }
static bool __thiscall Take(U item,U* e) {
    auto* raw=reinterpret_cast<std::int16_t*>(e+12);
    return Receive(Id(item),e[0],e[14],e[6],e[8],e[2],e[3],raw[0],raw[1]);
}
struct Original {
    File file;
    U scene[17]{},layers[root]{},widgets[root][44]{},methods[6]{};
    U wheel=P(widgets[root-1]);
    U At(U offset) const { return Read(wheel+offset); }
    U Method(U i) const { return Read(At(0)+i*4); }
    explicit Original(Memory& io,Data d):file(io) {
        std::int64_t ticks=0;
        U bytes=0;
        Check(!file.Load("fixture",ticks,bytes));
        U p=scene[0]=P(file.Data(0));
        for (U i=0;i<hand;++i) {
            auto target=layers[i]=P(widgets[i]);
            Check(Call(0xb177d0,{P(scene),0,0,0,target,Read(p+20)+108*i})==target);
        }
        layers[root-1]=wheel;
        Check(Call(0xb1e750,{P(scene),0,0,0,wheel,Read(p+28)})==wheel);
        Check(At(0)==0x13a537c && At(0x54)==4 && At(0x80)==~0u && At(0x98)==8);
        Check(!At(0x84) && !At(0x88) && !At(0x8c) && !At(0x90));
        Check(int(Call(0xb1e730,{wheel}))==d.Mode() && (Call(0xb1e740,{wheel})&255)==1);
        scene[2]=P(layers);scene[3]=scene[4]=P(layers+root);
        for (U i=0;i<hand;++i) Call(0xb17820,{0,layers[i]});
        Call(Method(1),{0,wheel});
        Check(At(0x2c)-At(0x28)==d.Count()*4 && (At(0x78)&255));
        Check(Method(2)==0xb1e7e0 && Method(18)==0xb1e7f0);
        auto snapshot=std::array<U,39>{};
        std::memcpy(snapshot.data(),widgets[root-1],sizeof(snapshot));
        Call(Method(2),{0,wheel},{Bits(.25f)});
        Call(Method(18),{0,wheel});
        Check(!std::memcmp(snapshot.data(),widgets[root-1],sizeof(snapshot)));
        methods[5]=P(reinterpret_cast<void*>(Take));
        for (U i=0;i<maxItems;++i) {
            Check(int(Call(0xb1e720,{layers[i]}))==d.Child(i+1));
            widgets[i][0]=P(methods);
            widgets[i][0x54/4]=d.Button(i+1)?7:3;
            reinterpret_cast<unsigned char*>(widgets[i])[0x9d]=d.Enabled(i+1);
        }
        widgets[root-1][0x80/4]=U(d.Initial());
        widgets[root-1][0x98/4]=U(d.Sectors());
        reinterpret_cast<unsigned char*>(widgets[root-1])[0x94]=d.AllowX();
        Check(bool(Call(0xb1e740,{wheel})&255)==d.AllowX());
    }
    ~Original() {
        for (U i=0;i<maxItems;++i) widgets[i][0]=0x13a509c;
        if (At(0x98)==8) Call(0xb1e7c0,{0,wheel});
        else Check(Call(Method(0),{0,wheel},{0})==wheel);
        Check(!At(0x38));
        for (U i=0;i<hand;++i) Call(0xb17810,{0,layers[i]});
    }
    bool Input(int type,int button,int axis,Stick s) {
        U e[15]{U(type),0,Bits(42.5f),Bits(-13.25f)};
        e[6]=19;e[8]=3;e[10]=U(axis);
        e[11]=(U(s.x)&65535)|(U(s.y)<<16);
        e[12]=(U(s.sx)&65535)|(U(s.sy)<<16);
        e[14]=U(button);
        return (Call(Method(5),{0,wheel},{P(e)})&255)!=0;
    }
    bool Set(Stick s) {
        return (Call(0xb1e900,{U(s.sy),wheel},{U(s.x),U(s.y),U(s.sx)})&255)!=0;
    }
    bool Reapply() { return (Call(0xb1eb50,{0,wheel})&255)!=0; }
    void Highlight() { Call(0xb1eb80,{0,0,0,0,wheel}); }
    void ReportState() {
        U item=Call(0xb1ec40,{0,wheel});
        Check(Call(0xb1ec70,{0,wheel,At(0x80)})==item);
        auto visible=[&](U id) { return (Read(layers[id-1]+0x78)&255)!=0; };
        Report(int(At(0x80)),Id(item),int(At(0x84)),int(At(0x88)),int(At(0x8c)),int(At(0x90)),
               visible(arrow),visible(highlight),visible(hand),
               Read(layers[arrow-1]+0x20),Read(layers[highlight-1]+0x20));
    }
};
} // namespace sceneradial

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    SetImport(0x10c5464,reinterpret_cast<void*>(Counter));
    SetImport(0x10c5468,reinterpret_cast<void*>(Frequency));
    spatial32::Prepare();
    return sceneradial::Run<sceneradial::Original>(argc,argv);
}
