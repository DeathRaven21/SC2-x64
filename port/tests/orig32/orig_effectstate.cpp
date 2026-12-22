#include "ai_brain_lua.h"
#include "sim_counted.h"
#include "unit_runtime.h"
#include "../effectstate_fixture.h"

namespace effectstate {
using namespace aibrain32;
struct Original {
    static inline Original* self=nullptr;
    script32::State vm;
    Sim sim;
    unit32::Entity a,b;
    U manager=0,item=0,emitter[0x330/4]{},beam[0x84/4]{},keys[27][3][4]{};
    U trail[0x80/4]{};
    static U __thiscall Trail(U,const stats32::Text* name) {
        if (!std::strcmp(name->c_str(),"missing")) return 0;
        Must(!std::strcmp(name->c_str(),"trail"));
        return P(self->trail);
    }
    static U __thiscall Emit(U,const stats32::Text* name) {
        Must(!std::strcmp(name->c_str(),"e"));
        return P(self->emitter);
    }
    static U __thiscall Beam(U,const stats32::Text* name) {
        Must(!std::strcmp(name->c_str(),"beam"));
        return P(self->beam);
    }
    Original() {
        self=this;
        sim.data[0x8dc/4]=P(vm.wrapper);
        sim.rules.vt[19]=P(reinterpret_cast<void*>(Emit));
        sim.rules.vt[21]=P(reinterpret_cast<void*>(Beam));
        sim.rules.vt[22]=reinterpret_cast<U>(Trail);
        manager=Call(0x74e200,{},{P(&sim)});
        sim.data[0x8c8/4]=manager;
        Call(0xecd720,{},{vm.Get(),P(&sim)});
        Apply(vm);
        Play(init);
        for (U e:{a.Obj(),b.Obj()}) {
            Call(0x4fb060,{},{e});
            unit32::SetupEntity(e);
            scripttask32::Attach(vm,e,e==a.Obj()?"a":"b");
        }
    }
    ~Original() {
        Call(0x74e390,{0,manager},{1});
        for (U e:{a.Obj(),b.Obj()}) {
            if (Word(e+0x1c8)) Call(0xbbc8a0,{},{Word(e+0x1c8)});
            Call(0x4fb400,{},{e});
        }
        Call(0xecd720,{},{vm.Get(),0});
        self=nullptr;
    }
    static void Text(U slot,const char* name) {
        auto& v=*reinterpret_cast<stats32::Text*>(slot);
        v.size=U(std::strlen(name));v.capacity=v.size<16?15:v.size;
        if (v.size<16) std::strcpy(v.small,name);
        else v.heap=const_cast<char*>(name);
    }
    void Start(const Trial& t) {
        emitter[0x24/4]=beam[0x24/4]=0x10101;
        std::memcpy(emitter+0x2b0/4,t.params,24);
        emitter[0x2c8/4]=beam[0x80/4]=U(t.blend);
        Text(P(emitter)+0x2cc,Name(t.seed));
        Text(P(emitter)+0x2e8,Name(t.seed+1));
        Text(P(emitter)+0x304,Name(t.seed+2));
        std::memcpy(emitter+0x320/4,t.flags,13);
        for (U i=0;i<27;++i) {
            U p=P(emitter)+0x28+i*24;
            Word(p+4)=Bits(5.f);
            const U count=(i==0 || i==5) ? 3:1;
            for (U k=0;k<count;++k) {
                keys[i][k][0]=0x1352668;
                keys[i][k][1]=Bits(1.25f*(k+1));
                keys[i][k][2]=Bits(float(i+t.seed)-k);
                keys[i][k][3]=Bits(.125f*k);
            }
            Word(p+12)=P(keys[i]);
            Word(p+16)=Word(p+20)=P(keys[i])+16*count;
        }
        beam[0x28/4]=Bits(t.params[0]);
        beam[0x2c/4]=Bits(t.params[3]);
        beam[0x30/4]=Bits(t.params[5]);
        beam[0x34/4]=Bits(t.params[1]);
        beam[0x38/4]=Bits(t.params[4]);
        Text(P(beam)+0x3c,Name(t.seed));
        std::memcpy(beam+0x58/4,t.colors,32);
        beam[0x78/4]=Bits(t.params[2]);
        beam[0x7c/4]=Bits(t.params[6]);
        trail[0x24/4]=0x10101;
        trail[0x28/4]=Bits(t.params[3]);
        trail[0x2c/4]=Bits(t.params[4]);
        trail[0x30/4]=Bits(t.params[5]);
        trail[0x34/4]=Bits(t.params[1]);
        trail[0x38/4]=U(t.blend);
        trail[0x3c/4]=Bits(t.params[2]);
        trail[0x40/4]=Bits(t.params[6]);
        Text(P(trail)+0x44,Name(t.seed));
        Text(P(trail)+0x60,Name(t.seed+1));
        trail[0x7c/4]=t.flags[0]|(U(t.flags[1])<<8);
        Word(a.Obj()+0x1a0)=0;
        Word(a.Obj()+0x1cc)=Bits(t.kind==5 ? .5f*(t.seed%4+1):.5f);
        std::memcpy(a.words+0x98/4,t.poses[0],28);
        std::memcpy(a.words+0x1ac/4,t.poses[1],28);
        std::memcpy(b.words+0x98/4,t.poses[2],28);
        std::memcpy(b.words+0x1ac/4,t.poses[3],28);
    }
    void Play(const std::string& s) { blueprint32::Run(vm,s); }
    void Direct(bool isBeam) {
        const char* script=isBeam ? "return fx,'ENDCOLOR_A',.375":"return fx,'USE_GRAVITY',.625";
        Must(!script32::Load(vm.Get(),script,"@direct"));
        Must(!Call(0xececf0,{},{vm.Get(),0,3,0}));
        Must(vm.Top()==3 && Call(isBeam?0x7505b0u:0x750690u,{},{P(vm.wrapper)})==1);
        Must(vm.Top()==4);
        Call(0x426690,{},{vm.Get(),4});
    }
    void CheckCurveChange() {
        auto& ready=*reinterpret_cast<unsigned char*>(item+0x718);
        ready=1;
        Play("assert(fx:ResizeEmitterCurve('EMITRATE_CURVE',6)==fx)");
        Show(ready);
    }
    void Step(int tick,bool dead) {
        sim.data[0x920/4]=tick;
        if (dead) Word(a.Obj()+0x1a0)=256;
        if (tick==2) trail[0x7c/4]&=~1u;
        Call(0x74e480,{0,manager});
    }
    void Observe(const Trial& t,bool start) {
        if (start) {
            item=Word(manager+8)-0x34;
            Must(Word(item+0x3c)==manager);
            if (t.kind==5) {
                U ref[2]{},type=Call(0x756b30,{0,item});
                Must(type && Call(0x756b50,{0,item},{P(ref)})==P(ref));
                Must(ref[0]==item && ref[1]==type);
                Texture(reinterpret_cast<const char*>(Call(0x757810,{0,type})));
            }
            Show(Word(item+0x40));
            Show(Word(item+0x14c)&255);
            Show(Word(item+0x120)==a.Obj()+4);
            Show(Word(item+0x128));
            Fields(reinterpret_cast<void*>(item+0xe0),16);
            for (U i=0;i<(t.kind>=4 ? 2u:3u);++i) {
                U s=Call(0x735fc0,{0,item},{i});
                Texture(reinterpret_cast<stats32::Text*>(s)->c_str());
            }
        }
        if (t.kind==5) {
            Fields(reinterpret_cast<void*>(Word(item+0x48)),6);
            Fields(reinterpret_cast<void*>(item+0x154),4);
            Show(Word(item+0x174)&255);
            if (Word(item+0x174)&255) Fields(reinterpret_cast<void*>(item+0x168),3);
            U list=sim.data[0x9e4/4];
            Show(list!=0);
            if (!list) return;
            Show((Word(list+0x18)-Word(list+0x14))/0x5c);
            for (U p=Word(list+0x14);p!=Word(list+0x18);p+=0x5c) {
                Fields(reinterpret_cast<void*>(p),20);
                for (U j=0;j<2;++j) Show(Word(p+0x50+j*4)==Word(Word(item+0xc0)+j*4));
                Show(Word(p+0x58));
            }
            return;
        }
        Fields(reinterpret_cast<void*>(Word(item+0x48)),t.kind==4 ? 21:26);
        if (t.kind==4) {
            Show(Word(item+0x158)==b.Obj()+4);
            Show(Word(item+0x160));
            if (!start) {
                Fields(reinterpret_cast<void*>(item+0x184),28);
                if (t.HasEndpoints()) Fields(reinterpret_cast<void*>(item+0x1f4),7);
                Fields(reinterpret_cast<void*>(item+0x210),9);
                Fields(reinterpret_cast<void*>(item+0x23c),4);
                if (t.HasEndpoints()) Show(Word(item+0x24c)&255);
                Show((Word(item+0x250)>>8)&255);
            }
        } else {
            if (start) for (U i=0;i<27;++i) {
                U curve=Call(0x73db40,{0,item},{i});
                Show(Word(Word(curve+16)+4));
            }
            for (U slot:{1,2}) {
                U c=Call(0x73db40,{0,item},{slot});
                if (start || slot==2) Fields(reinterpret_cast<void*>(c),4);
                const U count=(Word(c+20)-Word(c+16))/12;
                Show(count);
                Fields(reinterpret_cast<void*>(Word(c+16)),count*3);
            }
            Show(Word(item+0x668));
            Fields(reinterpret_cast<void*>(item+0x708),3);
        }
    }
    void Clear() {
        Call(0x74e500,{0,manager});
        U count=sim.data[0x9e8/4];
        if (count) {
            Must(Word(count)==0x1381b0c && Word(count+12)==sim.data[0x9e4/4]);
            Must(!Call(0x88d6b0,{0,count},{0}));
            Call(0x429250,{0,count});
        }
        sim.data[0x9e4/4]=sim.data[0x9e8/4]=0;
    }
};

void Setup() {
    aibrain32::Setup();
    vector32::Cleanup(0x88bd00,{0x88bd6e});
    simcount32::CheckNull(0x88d670,0x1381b0c,0x88d700,0x88d690,0x88d6b0,0x88d740);
    // Release the same empty particle buffer through the two cleanup
    // paths and through an allocated shared owner.
    for (U f:{0x88de00,0x88e920,0x88bd00}) {
        U p=Call(0xefe00e,{},{0x30});
        std::memset(reinterpret_cast<void*>(p),0,0x30);
        if (f==0x88bd00) {
            U count=0;
            Must(Call(f,{0,P(&count)},{p})==P(&count));
            Must(Word(count)==0x1381b0c && Word(count+12)==p);
            Must(Word(count+4)==1 && Word(count+8)==1);
            Call(0x429250,{0,count});
        } else Call(f,{0,0,0,0,p});
    }
    unit32::RegisterUnits(false);
    for (U f:{0x69f600,0x1068d70,0x1080980,0x10772c0,0x1077190,0x1077490,0x1077a80}) Call(f);
    static U instances[16]{},stats[16]{};
    Word(0x18f8ea8)=P(instances);
    Word(0x18f8ec8)=P(stats);
    Word(0x18f8ee8)=P(stats);
    Word(0x15277f8)=2;
    for (U f:{0x10808e0,0x1080900,0x1080920,0x1080940}) Call(f);
    U stop=Word(0x152933c);
    for (U f:{0x1077830,0x1077850,0x1077860,0x1077870,0x1077880,0x1077890,0x10778a0,0x10778b0}) Call(f);
    for (U f=Word(0x152933c);f!=stop;f=Word(f+16))
        std::printf("%s [%s] [%s]\n",reinterpret_cast<char*>(Word(f+4)),
                    reinterpret_cast<char*>(Word(f+8)),reinterpret_cast<char*>(Word(f+12)));
    for (U f:{0x10771f0,0x1077200,0x1077210,0x1077220,0x1077230,
              0x1077900,0x1077910,0x1077930,0x1077950,0x1077970,
              0x1077980,0x1077990,0x10779a0,0x10779b0}) Call(f);
}
} // namespace effectstate

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    effectstate::Setup();
    return effectstate::Cases<effectstate::Original>(argc,argv);
}
