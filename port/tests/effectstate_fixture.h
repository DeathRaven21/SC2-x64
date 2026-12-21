#pragma once
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <string>

namespace effectstate {
using U=unsigned;
inline void Must(bool ok) { if (!ok) std::abort(); }
inline U Bits(float value) { U u;std::memcpy(&u,&value,4);return u; }
inline void Show(U u) { std::printf(" %x",u); }
inline void Fields(const void* p,int n) {
    for (int i=0;i<n;++i) {
        U u;
        std::memcpy(&u,static_cast<const char*>(p)+i*4,4);
        Show(u);
    }
}
inline void Texture(const char* name) { std::printf(" [%s]",name); }
inline const char* texture[]{"ramp","/long/particle_texture.dds","",nullptr};
inline const char* Name(U i) { auto* p=texture[i%4];return p?p:""; }

struct Trial {
    unsigned seed,kind,beamMode=0,custom=0;
    float params[7],colors[8],poses[4][7]{};
    bool flags[13];
    int blend;
    explicit Trial(unsigned i) : seed(i),kind(i%5) {
        U state=i*1234567u+131;
        auto next=[&]() { state=state*1664525u+1013904223u;return float(int(state>>24)-128)/16; };
        for (auto& p:params) p=next();
        for (auto& c:colors) c=next();
        for (auto& p:poses) {
            p[(i+(&p-poses))%4]=1;
            p[4]=next();p[5]=next();p[6]=next();
        }
        for (auto& flag:flags) flag=next()<0;
        params[3]=float(int(i%7)-1);
        blend=int(i%9)-2;
    }
    bool HasEndpoints() const {
        // Detached lifetime-one beams expire before the first update
        // writes interpolation rate, offsets and the second-end flag.
        return (beamMode!=1 && beamMode!=3) || params[3]!=1;
    }
    const char* Script() const {
        static const char* forms[]{
            "fx=CreateAttachedEmitter(a,bone,3,'e')",
            "fx=CreateEmitterAtBone(a,bone,3,'e')",
            "fx=CreateEmitterAtEntity(a,3,'e')",
            "fx=CreateEmittersOnEntity(a,3,{'e'},true)[1]",
            "fx=AttachBeamEntityToEntity(a,bone,b,other,3,'beam')",
            "assert(select('#',CreateTrail(a,bone,3,'missing'))==0) fx=CreateTrail(a,bone,3,'trail')"
        };
        static const char* beams[]{
            "fx=CreateBeamEmitter('beam',3)",
            "fx=CreateBeamEmitterOnEntity(a,bone,3,'beam')",
            "fx=CreateBeamEntityToEntity(a,bone,b,other,3,'beam')",
            "fx=CreateBeamEmitter('beam',3);assert(select('#',AttachBeamToEntity(fx,a,bone,9))==0)"
        };
        static const char* direct[]{
            "fx=CreateAttachedBeam(a,bone,3,-1.75,2.25,'/effects/custom.dds')",
            "fx=CreateBeamToEntityBone(a,bone,b,other,3,.375,'beam')",
            ("local d=({{3,1,-2},{0,0,0},{0,1,0},{-.5,other,3},{2,-2,.25}})[bone%5+1];"
             "fx=CreateEmitterPositionVector({.25,-1,4},d,3,'e')"),
            "fx=CreateEmittersAtEntity(a,3,{'e'},true,.75,{1,-2,3})[1]"
        };
        if (custom) return direct[custom-1];
        return beamMode ? beams[beamMode-1]:forms[kind];
    }
};
inline constexpr char init[]=R"lua(
a={} b={}
function move(i,kind)
    assert(select('#',fx:SetBeamParam('invalid',-3))==0)
    assert(select('#',fx:SetEmitterParam('EFFECT_SCALE',0))==0)
    if kind==4 then
        local slots={'length','STARTCOLOR','REPEATRATE','ENDPOSITION_Z','THICKNESS','endcolor_g'}
        assert(fx:SetBeamParam(slots[i%6+1],i%11-2.5)==fx)
    else
        local slots={'POSITION','tickcount','LODCUTOFF','framecount','SORTORDER','PARTICLERESISTANCE'}
        assert(fx:SetEmitterParam(slots[i%6+1],i%7-3.25)==fx)
        assert(select('#',fx:ResizeEmitterCurve('INVALID_CURVE',3))==0)
        assert(select('#',fx:SetEmitterCurveParam('INVALID_CURVE',2,3))==0)
        assert(fx:ResizeEmitterCurve('SIZE_CURVE',i%19-4)==fx)
        assert(fx:SetEmitterCurveParam('lifetime_curve',i%5-2.5,-.5)==fx)
    end
    assert(getmetatable(fx)==moho.IEffect)
    assert(fx.OffsetEmitter==moho.IEffect.OffsetEmitter)
    assert(fx:ScaleEmitter((i%17-5)*0.125)==fx)
    assert(fx:OffsetEmitter(i%3,2.5,-1):OffsetEmitter(0,1,0.25)==fx)
end
)lua";

template<class Driver> int Cases(int argc,char** argv) {
    Driver d;
    int count=argc>1 ? std::atoi(argv[1]):512;
    for (int i=0;i<4*count;++i) {
        Trial t(i%count);
        if (i>=3*count) {
            t.custom=t.seed%4+1;
            t.kind=t.custom<=2 ? 4:0;
        } else if (i>=2*count) {
            t.kind=4;
            t.beamMode=t.seed%4+1;
        } else if (i>=count) {
            t.kind=5;
            t.params[4]=t.seed%32+.5f;
        }
        std::printf("%d",i);
        d.Start(t);
        d.Play("bone="+std::to_string(i%13-4)+";other="+std::to_string(i%7-3)+";"+t.Script());
        d.Observe(t,true);
        if (t.kind<5) d.Direct(t.kind==4);
        if (t.kind==5) d.Play("assert(getmetatable(fx)==moho.IEffect and fx:OffsetEmitter(.5,-1,2)==fx)");
        else d.Play("move("+std::to_string(i)+","+std::to_string(t.kind)+")");
        if (t.kind<4) d.CheckCurveChange();
        for (int j=0;j<4;++j) {
            d.Step(j,(i%4==0 && j==2));
            d.Observe(t,false);
        }
        d.Play("fx:Destroy();fx:Destroy()");
        d.Clear();
        d.Play("assert(fx:SetEmitterParam('SCALE',1.25)==1.25);"
               "assert(fx:SetBeamParam('LENGTH',2.25)==2.25);"
               "assert(fx:ResizeEmitterCurve('SIZE_CURVE',12)==12);"
               "assert(fx:SetEmitterCurveParam('SIZE_CURVE',1,2)==2);"
               "fx:Destroy();fx=nil");
        std::puts("");
    }
    return 0;
}
} // namespace effectstate
