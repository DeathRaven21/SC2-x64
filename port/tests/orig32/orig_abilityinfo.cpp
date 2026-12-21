#include "abilitybp.h"
#include "../abilityinfo_fixture.h"

namespace abilityinfo {
using bvser32::Word;
using bvser32::Slot;
static U type,blueprint;
struct Info {
    U vt,bp;
    int activation,cooldown,state;
    bool enabled,active;
    stats32::Text name;
    void Trace() const {
        Show(bp!=0,activation,cooldown,state,enabled,active,{name.c_str(),name.size});
    }
};
static_assert(sizeof(Info)==0x34);
struct Original {
    rules32::Rules rules{0x9c};
    ability32::Ability bp{};
    Info source{};
    U self=P(&source),root[2]{P(&bp),blueprint},ref[2]{self,type};
    static void Setup() {
        blueprint=ability32::RegisterAbility();
        for (U f:{0x1067d50,0x1067d70,0x540310,0x540340,0x540750,0x540370,0x1067db0,0x1067dd0,
                  0x5403a0,0xb661b0}) Call(f);
        type=Call(0x540cf0);
        Check(type==bvser32::Lookup(0x1533ad0) && Word(type+8)==52);
        Check(Word(type+20)==0x540300 && Word(type+28)==0x5402f0);
        Check(blueprint==Call(0x5415b0) && blueprint==Call(0x541790));
        Check(CallSSE(0x541830)==floats::Bits(.1f));
        std::printf("%s %d\n",ability32::Name(type),Word(type+12));
        for (U pattern:{0u,1u,2u}) {
            U f[26]{};
            Call(0xb5cb00,{0,P(f)});
            if (!pattern) Call(0x5402c0,{P(f)});
            else if (pattern==1) for (U fn:{0x540710,0x540730}) Call(fn,{P(f)});
            else for (U fn:{0x540ba0,0x540bb0,0x540bc0}) Call(fn,{P(f)});
            for (int j=18;j<24;++j) Check(f[j]==Word(type+4*j));
            Call(pattern ? 0x540220:0x540280,{0,P(f),0,0,P(f)},{0});
            Check(f[0]==0x131f4a4);
        }
        Info temp{};
        Call(0x5400b0,{P(&temp)});
        temp.Trace();
        Call(0x540f30,{0,0,0,0,P(&temp)},{0});
        Call(0x540e00,{},{0});
    }
    static void Finish() {
        Check(!Word(Call(0x5488b0)+0x24));
        for (U fn:{0x109d2a0,0x109d240,0x109d210,0x109d200,0x109dcb0,0x109dc80,0x109dc20,0x10a1950})
            Call(fn);
        ability32::EndTypes();
    }
    Original(const std::string& name,int command,float retrigger,float cooldown,bool enabled) {
        bp.Init(rules,"test");
        bp.rules=P(&rules);
        Call(0x405770,{0,P(&bp.resourceId)},{P("ability/test"),12});
        Word(P(&bp)+0x2a4)=command;
        Word(P(&bp)+0x2ac)=floats::Bits(retrigger);
        Word(P(&bp)+0x2b0)=floats::Bits(cooldown);
        *reinterpret_cast<uint8_t*>(P(&bp)+0x2c2)=enabled;
        reftest::Text label;
        label.assign(name.data(),name.size());
        Check(Call(0x540060,{P(&bp),0,0,0,self},{P(&label)})==self);
        Check(source.vt==0x134d73c && source.bp==P(&bp));
        U out[2]{};
        Call(0x5415a0,{P(&bp),0,0,0,P(out)});
        Check(out[0]==P(&bp) && out[1]==blueprint && Call(0x541560,{},{P(out)})==P(&bp));
        Check(Call(0x540fc0,{P(ref)})==self);
        Check(Call(0x541350,{P(root)})==P(&bp) && Call(0x5415d0,{P(root)})==P(&bp));
    }
    ~Original() {
        Call(0x5417b0,{0,0,0,0,self});
        Call(0x547410,{0,P(&bp)},{0});
    }
    void Trace() { source.Trace(); }
    void Apply(U slot,U arg) { Call(Slot(self,slot),{0,self},{arg}); }
    bool CanActivate(int tick) { return Call(0x5400e0,{0,self},{U(tick)})&255; }
    void Copies() {
        for (int mode=0;mode<4;++mode) {
            Info place{};
            U output[2]{};
            switch (mode) {
            case 0: Call(Word(type+72),{},{P(output)}); break;
            case 1: Call(Word(type+76),{},{P(output),P(ref)}); break;
            case 2: Call(Word(type+84),{},{P(output),P(&place)}); break;
            case 3: Call(Word(type+88),{},{P(output),P(&place),P(ref)}); break;
            }
            Check(output[0] && output[1]==type && (mode<2 || output[0]==P(&place)));
            auto* o=reinterpret_cast<Info*>(output[0]);
            if (mode&1) {
                Check(o->bp==P(&bp));
                o->Trace();
            } else Check(o->activation==-1 && o->cooldown==-1 && !o->state && !o->enabled && !o->active && !o->name.size);
            Call(Word(type+(mode<2?80:92)),{},{P(o)});
        }
        for (U f:{0x540e40,0x540ea0}) {
            U out[2]{};
            Call(f,{},{P(out),0,P(ref)});
            Check(!out[0] && out[1]==type);
        }
    }
    void Save(FILE* file,U i) {
        bvser32::Writer a(file);
        U w=P(&a);
        if (i&1) Call(0xb67050,{P(root),0,0,0,0,w});
        else rules.Bind(a);
        U target=i%5 ? P(&bp):0;
        Check(Call(0x5413b0,{P(&target),w},{0})==w);
        Call(0x541430,{P(&target),0,0,0,0,w},{0});
        Check(Call(0x541530,{target,w},{0})==w);
        Call(0x5413e0,{0,0,0,0,0,w},{P(&source.state),0});
        Call(0x541490,{},{w,P(&source.state),0});
        a.Write(type,&source);
        for (U f:{0x540f80,0x540fe0}) Call(f,{self},{w});
    }
    void Load(FILE* file,U i) {
        bvser32::Reader a(file);
        U r=P(&a);
        if (i&1) Call(0xb668c0,{0,0,0,0,0,r},{P(root)});
        else rules.Bind(a);
        rules.reply=i%11 ? P(&bp):0;
        for (U f:{0x541360,0x541420,0x5414d0}) {
            U loaded=0;
            Call(f,{0,r,0,0,r,P(&loaded)});
            Check(loaded==(i%5 ? (i&1?P(&bp):rules.reply):0));
        }
        for (U f:{0x541370,0x541460}) {
            int state=-1;
            Call(f,{r,0,0,0,r},{P(&state),0});
            Check(state==source.state);
        }
        Info object{};
        Call(0x5400b0,{P(&object)});
        a.Read(type,&object);
        object.Trace();
        for (U f:{0x540f70,0x540fd0}) Call(f,{P(&object)},{r});
        object.Trace();
        std::printf("%d ",rules.finds);
        Call(0x540f00,{},{P(&object)});
    }
};
} // namespace abilityinfo

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return abilityinfo::Run<abilityinfo::Original>(argc,argv,"abilityinfo32.tmp");
}
