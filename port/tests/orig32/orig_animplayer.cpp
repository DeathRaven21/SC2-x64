#include "animcontrol.h"
#include "anipose.h"
#include "script_task.h"
#include "unit_runtime.h"
#include "blueprint.h"
#include "entity_catch.h"
#include "../animplayer_fixture.h"

namespace animplayer {
using bvser32::Word;
static unsigned char& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }
struct Event {
    U fields[24]{};
    void Init(U type,const char* a,const char* b,int value,float time=0) {
        fields[1]=Bits(time);fields[2]=type;fields[3]=2;
        fields[10]=fields[17]=15;
        Call(0x405770,{0,P(fields+4)},{P(a),U(std::strlen(a))});
        Call(0x405770,{0,P(fields+11)},{P(b),U(std::strlen(b))});
        fields[18]=value;
    }
};

struct Original {
    static void Setup() {
        scripttask32::Setup();
        scm32::Prepare();
        entitycatch32::CheckHandler(0x1451020,0x71b034,0x71affc);
        entitycatch32::CheckHandler(0x1450868,0x7a6be4,0x7a6baf);
        HookJump(0x5dabf0,reinterpret_cast<void*>(Clip));
        for (U f:{0x1075b10,0x1075b70,0x1075bc0,0x1075c10,0x1075c40}) Call(f);
        for (U f:{0x1098040,0x1098090,0x1098220,0x10756e0,0x638f90,0x71b1d0,0xb661b0}) Call(f);
        U data[56]{};
        Check(Call(0x716e80,{},{P(data)})==P(data));
        Check(data[45]==~0u && !data[46] && !data[47] && !data[48] && data[53]==~0u && data[54]==~0u);
        Call(0x716f80,{0,P(data)},{0});
    }
    static void Done() {
        anim32::Finish();
        scripttask32::Finish();
    }
    script32::State vm;
    anim32::Mesh mesh{"unit.scm"};
    anim32::Clip clip{"clip.sca"};
    pose32::Pose pose{mesh,1};
    unit32::Unit unit;
    U sim[0xb70/4]{},controller[6]{pose.p,0,0,0,P(controller)+16,P(controller)+16};
    U bp[0x800/4]{},data[56]{},p=P(data);
    Event event[6]{};
    U ptr[6]{},events[16]{};
    void Alternate(U k) {
        U address=k&1?unit.Obj():0,state=k&2?P(vm.wrapper):0;
        U buf[56]{},q=P(buf);
        Check(Call(0x7171a0,{0,address,P(controller)},{q,state})==q);
        Check(buf[28]==P(controller) && !buf[29] && Byte(q+0x78));
        Check(buf[32]==(address?address+4:0) && !buf[33]);
        Check(controller[4]==q+0x44 && controller[5]==q+0x44);
        Check(buf[45]==~0u && buf[46]==Bits(1) && buf[48]==Bits(-1));
        Emit(buf[34]);Emit(bool(buf[7]));Emit(bool(buf[12]));
        for (U i=0;i<buf[34];++i) {
            Check(Word(buf[36]+4*(i/32))&(1u<<(i%32)));
            Call(0x716a20,{q},{i,(i+k)%2});
            Emit((Word(buf[36]+4*(i/32))>>(i%32))&1);
        }
        // Delete through the CScriptObject base and check both links.
        Call(0x71be30,{0,q+16},{0});
        Check(controller[4]==P(controller)+16 && controller[5]==controller[4] && !Word(unit.Obj()+4));

        U words[5]{},meta[5]{};
        buf[36]=P(words);
        for (U i=0;i<161;++i) {
            U j=(i*37+k)%143;
            Call(0x716a20,{q},{j,((i+k)/3)%2});
        }
        for (auto word:words) Emit(word);
        Check(Call(0x71a8f0,{},{P(meta),P(vm.wrapper)})==P(meta));
        Check(meta[0]==P(vm.wrapper));
        blueprint32::Release(meta);
        U pair[]{k,k*31,k*59,k*97},copy[4]{};
        std::memcpy(copy,pair,sizeof(copy));
        Check(!Call(0x71ad10,{0,P(pair),P(copy)}));
        copy[k%4]^=1u<<(k/4%32);
        Check(Call(0x71ad10,{0,P(pair),P(copy)})==1);
    }
    explicit Original(U k) {
        U obj=unit.Obj(),entity=unit.Entity();
        Call(0x795830,{obj});
        Word(obj)=0x13759e4;
        Call(0x4fb060,{},{entity});
        unit32::SetupEntity(entity,true);
        Word(P(sim)+0x8dc)=P(vm.wrapper);
        Word(P(sim)+0xb18)=~0u;
        Word(obj+0x1ac)=P(sim);Word(obj+0x82c)=P(controller);
        Word(obj+0x19c)=P(bp);Word(P(bp)+0x760)=Bits(float(3+k%5));
        Word(obj+0xa0)=Bits(1);Word(obj+0xbc)=Bits(k%3?1.f:0.f);
        Word(obj+0xb0)=Bits(k%3?.25f:0.f);Word(obj+0xb8)=Bits(k&1?-.75f:1.f);
        Word(obj+0xd8)=Bits(2.f);
        U binding=Word(0x1528288);
        Call(bvser32::Slot(binding,0),{0,binding},{P(vm.wrapper)});
        blueprint32::Run(vm,script);
        scripttask32::Attach(vm,entity,"unit");
        Alternate(k);
        Check(Call(0x716fa0,{0,obj,P(controller)},{p,P(sim)})==p);
        Check(Word(p+0x80)==obj+4 && (Call(0x716ab0,{0,p})&255));
        Emit(data[34]);
        if (data[34]) Emit(Word(data[36])&1);
        event[0].Init(3,"OnClip","start",-1);
        event[1].Init(3,"OnClip","timed",-1,.25f);
        event[2].Init(0,"spark","bone",17,.5f);
        event[3].Init(3,"OnClip","loop",-1,-2);
        event[4].Init(3,"OnClip","end",-1);
        event[5].Init(1,"sound","",-1);
        for (U i=0;i<6;++i) ptr[i]=P(event+i);
        events[5]=P(ptr);events[6]=events[7]=P(ptr+1);
        events[9]=P(ptr+1);events[10]=events[11]=P(ptr+4);
        events[13]=P(ptr+4);events[14]=events[15]=P(ptr+5);
    }
    void Play(bool loop,bool speed,float blend,const char* name) {
        Call(0x717b00,{},{p,U(loop),U(speed),P(events),P(name),Bits(blend),clip.p,0});
    }
    void Loop(bool on) { Byte(p+0xc8)=on;Call(0x717e60,{0,p}); }
    void Rate(float rate) { Call(0x717f50,{0,0,0,0,0,0,Bits(rate)},{p}); }
    void Configure(bool byDir,bool paused,bool flag) {
        Byte(p+0xcd)=byDir;Byte(p+0xca)=paused;Byte(p+0xcc)=flag;
    }
    void Time(float v) { Call(0x717700,{0,p},{Bits(v)}); }
    void Step() { Call(0x718020,{0,p}); }
    void Fraction(float value) { Call(0x717650,{0,p},{Bits(value)}); }
    void DropFirst() { Call(0x5f03d0,{pose.p,0,Word(Word(Word(pose.p+0x44))+0x64)}); }
    void Show() {
        Trace(data[1]&255,data[45],(data[43]-data[42])/4,data[50],data[46],data[47],data[48],data[49],data[53],data[54]);
        Emit(data[51]);
        for (U it=Word(pose.p+0x44);it!=Word(pose.p+0x48);it+=8) {
            U c=Word(it);
            Control(Word(c+0x64),Word(c+0x60),Byte(c+0x69),Word(c+16),Word(c+8),Word(c+48),Word(c+52),Word(c+60),Byte(c+0x68));
        }
        std::printf(" ");
    }
    void Fire() {
        Call(0x718860,{},{p,P(event+2),42});
        Call(0x718860,{},{p,P(event+1),42});
        Word(unit.Obj()+0x19c)=0;
        Call(0x718860,{},{p,P(event+5),42});
        U q=P(sim)+0xa68,first=Word(q+4);
        Check(Word(q+8)==first+0x3c);
        Emit(Word(first+28));Emit(Word(first+32));Emit(Word(first+40));Emit(Word(first+48));
        Call(0x621910,{first,0,0,0,0,first+0x3c},{0});
        Call(0x6219a0,{first});
    }
    static inline U current=0;
    static U __cdecl Clip(U out,const char* name) {
        Check(!std::strcmp(name,"clip.sca"));
        Word(out)=current;
        Word(out+4)=0;
        return out;
    }
    static void Text(U* field,const char* text) {
        field[6]=15;
        Call(0x405770,{0,P(field)},{P(text),U(std::strlen(text))});
    }
    void Tree(U k) {
        U random[628]{};
        Call(0x411580,{k+124,0,P(random)});
        Word(P(sim)+0x924)=P(random);
        U map[4]{},tree[16]{},desc[29]{},state[16]{},edge[8]{},raw[50]{};
        const char* key="Idle";
        const char* name="Loop";
        Text(raw+2,"clip");Text(raw+24,"clip.sca");
        std::memcpy(raw+31,events,64);
        raw[48]=Bits(k&16?-.75f:1.2f);raw[49]=Bits(.125f);
        Text(edge,name);edge[7]=0;
        Text(state,key);state[8]=~0u;
        state[10]=P(edge);state[11]=state[12]=P(edge+8);
        for (U bit=0;bit<4;++bit) state[14]|=((k>>bit)&1)<<(8*bit);
        state[15]=k%4==0?~0u:3+k%47;
        desc[25]=P(state);desc[26]=desc[27]=P(state+16);
        Call(0x71c610,{0,0,0,0,P(map)},{0});
        Call(0x71c670,{},{P(map),P(&key)});
        U slot=Call(0x71c8f0,{0,0,0,0,P(map),P(&key)});
        Word(slot)=2;Word(slot+8)=P(raw);
        current=clip.p;
        Call(0x71dca0,{},{P(tree)});
        Word(unit.Obj()+0x830)=P(tree);
        Word(unit.Obj()+0x19c)=P(bp);
        Call(0x71de60,{},{P(tree),P(desc),p,P(map)});
        Show();
        Check(Call(0x71e470,{},{P(tree),P("SetStartFrame"),~0u,P(key),k%17})&255);
        Check(Call(0x71e470,{},{P(tree),P(name),~0u,0,~0u})&255);
        Step();
        Show();
        Emit(random[624]);
        U node=Word(tree[4]),list=Word(tree[6]),transition=Word(Word(list+4));
        Check(Call(0x71dd30,{0,P(tree)},{0})==P(tree));
        Word(unit.Obj()+0x830)=0;
        for (U record:{node,list,transition}) Call(0xefe003,{},{record});
        Call(0x71c640,{P(map)});
        current=0;
        Word(P(sim)+0x924)=0;
        Word(p+0xd0)=0;
    }
    void Finish() {
        blueprint32::Run(vm,"log=unit.log");
        Call(0x46f8c0,{},{vm.Get(),P("log")});
        std::printf("%s",reinterpret_cast<char*>(Call(0x41b060,{},{vm.Get(),U(-1)})));
        Call(0x426690,{},{vm.Get(),1});
        Call(0x717480,{},{p});
        Check(controller[4]==P(controller)+16 && controller[5]==controller[4]);
        Call(0x795840,{0,unit.Obj()});
        Call(0x4fb400,{},{unit.Entity()});
    }
};
} // namespace animplayer
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return animplayer::Cases<animplayer::Original>(argc,argv);
}
