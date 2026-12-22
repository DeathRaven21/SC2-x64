#include "scm_factory.h"
#include "anipose.h"
#include "spatialtree.h"
#include "frustum.h"
#include "../modelgather_fixture.h"

namespace modelgather {
using pose32::Word;
struct View {
    char prefix[0x13c]{};
    gpg::Vector3 z{0,0,-1};
    char pad[0x360-0x148]{};
    planes32::Frustum world;
    float lod=0;
    gpg::Vector4 width{},scaled{};
};
static_assert(offsetof(View,scaled)==0x534);

// The in-memory SCM host needs no file-change notifications. Forward
// lookups to the existing synthetic resource factory without a watcher.
static __attribute__((naked)) void Asset() {
    asm volatile("pushl 12(%esp)\n\tpushl $0\n\tpushl 12(%esp)\n\tpushl %esi\n\t"
                 "call _AniGet\n\taddl $16,%esp\n\tret");
}
static U __thiscall Device(void*) { static U caps[16]{};return P(caps); }
struct Original {
    static inline U table[32]{},device=P(table);
    static inline U* manager=reinterpret_cast<U*>(0x19349e8);
    static inline scm32::Registry* registry=nullptr;
    static void InitTree(U* db) {
        Call(0x532bf0,{0,128,0,0,P(db)},{128});
        for (U i=db[1];i!=db[2];i+=4) if (Word(i)) tree::Original::InitMasks(tree::Ptr(Word(i)));
    }
    static void Setup() {
        registry=new scm32::Registry;
        // Unit endpoints use the engine's initialized identity quaternion.
        Call(0x1097ec0);
        Call(0x1098220);
        Call(0x106af80);
        Call(0x106af60);
        HookJump(0x4d86c0,reinterpret_cast<void*>(Asset));
        table[0x38/4]=table[2]=P(reinterpret_cast<void*>(Device));
        Word(0x1937314)=1;
        Word(0x18f9760)=P(table);
        Word(0x18f3238)=P(&device);
        Word(0x193560c)=1;
        Call(0x9e13f0);
        InitTree(manager+0xfc/4);
    }
    static void Finish() {
        Call(0x10baa30);
        delete registry;
    }
    static U __thiscall Blueprint(U* unit) { return unit[1]; }
    static void Unit(const Sample& s,U* context,U* bp) {
        U actor[0x700/4]{},entityTable[32]{},unitTable[16]{},owner[128]{},unit[0x450/4]{};
        entityTable[4]=0xab5440;
        unitTable[8]=P(reinterpret_cast<void*>(Blueprint));
        unitTable[0x34/4]=0xab6b40;
        actor[0]=P(entityTable);
        actor[0x1c0/4]=P(unitTable);
        actor[0x1c4/4]=P(unit);
        actor[0xc/4]=P(context);
        actor[0x50/4]=P(bp);
        actor[0x180/4]=(trial&8)?P(owner):0;
        actor[0x1b4/4]=trial&1;
        owner[0x160/4]=0x87394521+trial;
        owner[0x164/4]=0xfe669977-trial;
        unit[0x440/4]=Bits(s.scale);
        std::memcpy(actor+0x8c/4,s.start,28);
        std::memcpy(actor+0x70/4,s.end,28);
        Call(0xab6840,{0,P(actor)},{trial&1});
        U p=actor[0x2c/4];
        Check(p && Word(p+0xc8)>>24);
        UnitSummary(Word(p+0x28),Word(p+0x2c),Call(0x9e0a60,{p})&255,reinterpret_cast<float*>(p+0x38));
        for (U i=0;i<2;++i) {
            U pose=actor[0x1c/4+i*2];
            Check(pose!=0);
            float scale;
            std::memcpy(&scale,reinterpret_cast<void*>(pose+0x28),4);
            End(reinterpret_cast<void*>(pose+0xc),scale);
        }
        U current=actor[0x24/4];
        U a=actor[0x20/4],b=actor[0x28/4];
        Check(a && b);
        ++Word(a+4);
        ++Word(b+4);
        Call(0x9e0b90,{0,p},{P(s.start),P(s.end),1,actor[0x1c/4],a,current,b});
        Check(Word(p+0xd4)==a && Word(p+0xdc)==b);
        Word(0x18ca55c)=Bits(s.fraction);
        ++Word(0x18ca560);
        Call(0x9e0e30,{0,0,0,0,0,p});
        Check(Word(p+0xc8)&0xff0000);
        U pose=Word(p+0xe0);
        Check(Call(0x9d3ce0,{0,0,0,0,p})==p+0xe0);
        Check(!(Word(p+0xc8)&0xff0000));
        Words(reinterpret_cast<void*>(pose+0xc),28);
        Words(reinterpret_cast<void*>(pose32::Bone(pose,0)+0x38),28);
        Word(pose+0x1c)=Bits(31.25f);
        Check(Call(0x9d3ce0,{0,0,0,0,p})==p+0xe0);
        floats::Print(Word(pose+0x1c));
        for (U phase=0;phase<12;++phase) {
            Contact f(phase);
            actor[0x288/4]=f.movement;
            actor[0x698/4]=f.flags;
            actor[0x120/4]=f.mode;
            actor[0x160/4]=U(f.enable)<<8;
            Word(current+0x1c)=Bits(f.x);
            Word(pose32::Bone(current,0)+0x48)=Bits(-f.x);
            Call(0xab7070,{0,P(actor)});
            U render=Word(p+0xe0);
            U result[2]{};
            Check(Call(0x9e0920,{},{p,P(result)})==P(result));
            Check(result[0]==((Word(p+0xcc)&255)?0:render));
            Call(0x9d9af0,{P(result)});
            ShowFrame(!(Word(p+0x9c)&255),Word(p+0xcc)&255,
                      reinterpret_cast<void*>(render+0xc),
                      reinterpret_cast<void*>(pose32::Bone(render,0)+0x38));
        }
        Call(0xab6b00,{0,P(actor)});
        Check(!actor[0x1c/4] && !actor[0x24/4] && !actor[0x2c/4]);
    }
    static void Draw(U actor,float fraction) {
        View camera;
        Rebuild(camera.world);
        Word(0x18c98b0)=Bits(fraction);
        Call(0x9e0820);
        Word(0x18c98b4)=Word(0x18ca560);
        Word(0x152695c)=~0u;
        Call(0x9e1c40,{0,0,0,0,P(manager)},{P(&camera),P(&camera.scaled),1,0});
        auto count=manager[0x94/4];
        std::printf(" g%u ",count);
        Check(count<=1);
        if (count) {
            auto* p=tree::Ptr(manager[0xb0/4]);
            Check(actor && actor==p[9]);
            std::printf("%u/%d/%d ",p[1]&255,int(p[5]),int(p[8]));
        }
        Call(0x9e21a0,{},{P(manager),1});
    }
    static inline U category[6]{};
    static U __thiscall Lookup(U*,const char* name) {
        Check(!std::strcmp(name,"SELECTABLE"));
        return P(category);
    }
    static void Test(const Sample& s) {
        U context[320]{},entity[128]{},bp[64]{},lod[14]{},data[0x120/4]{};
        auto* db=context+0x68/4;
        Call(0x532a30,{},{P(db)});
        InitTree(db);
        context[0x474/4]=s.tick;
        context[0x47c/4]=Bits(s.fraction);
        context[0x4c0/4]=~0u;
        U constant[4]{0x2ff00010,0,0,unsigned((trial&2)!=0)};
        Check(Call(0xaab1e0,{0,P(constant)},{P(entity),P(context)})==P(entity));
        Check(CallF(0xaaafb0,{0,P(entity)})==1.0);
        Check(!(Call(0xaab020,{0,P(entity)})&255));
        Check(!(Call(0xaab060,{0,P(entity)})&255));
        U rules[51]{},table=P(rules),def[24]{},bits=2;
        rules[50]=P(reinterpret_cast<void*>(&Lookup));
        category[4]=P(&bits);category[5]=P(&bits)+4;
        context[0x30/4]=P(&table);entity[0x1ac/4]=P(def);
        for (U i=0;i<3;++i) {
            def[0x5c/4]=i==2?64:i;
            Check((Call(0xaab060,{0,P(entity)})&255)==(i==1));
        }
        context[0x30/4]=entity[0x1ac/4]=0;
        Call(0x6099c0,{},{P(data)});
        State::GenerateCurrent();
        scm32::Resource file;
        Check(file.Load("/shape.scm"));
        bp[0x64/4]=P(lod);
        bp[0x68/4]=P(lod+14);
        bp[0x7c/4]=(trial&4)?0x100:0;
        std::memcpy(lod+1,"/shape.scm",11);
        lod[0x14/4]=10;
        lod[0x18/4]=15;
        lod[0x1c/4]=Bits(1000.f);
        for (U phase=0;phase<8;++phase) {
            State v(s,phase);
            data[0]=v.present?file.mesh:0;
            data[2]=v.present?P(bp):0;
            data[0x110/4]=v.material;
            data[0x118/4]=(U(v.drawable)<<8)|(U(v.animated)<<16);
            data[0xd8/4]=v.visible?2:1;
            std::memcpy(data+3,v.axes,12);
            std::memcpy(data+0x44/4,s.start,28);
            std::memcpy(data+0x28/4,s.end,28);
            data[0x1c/4]=Bits(v.hp);
            data[0x20/4]=Bits(v.maximum);
            data[0x114/4]=((trial+phase)&1u)<<16;
            Call(0xaabb80,{0,P(entity)},{P(data)});
            U saved[128];
            std::memcpy(saved,entity,sizeof(saved));
            Call(0xaaba10,{0,P(entity)},{s.tick});
            Call(0xaab0f0,{0,P(entity)});
            Call(0xaab100,{0,P(entity)});
            Check(!std::memcmp(saved,entity,sizeof(saved)));
            Check((Call(0xaab050,{0,P(entity)})&255)==((trial+phase)&1u));
            Words(reinterpret_cast<void*>(entity[5]+8),24);
            U p=entity[0x2c/4];
            Check(bool(p)==v.present);
            Draw(p,s.fraction);
            if (!p) {
                Check(!entity[0x1c/4] && !entity[0x24/4]);
                std::putchar('-');
                continue;
            }
            bool animated=(Word(p+0xc8)>>24)!=0;
            Check(Word(p+0x28)==~0u && Word(p+0x2c)==~0u);
            float ends[2]{};
            for (U i=0;i<2;++i) {
                U endpoint=entity[0x1c/4+2*i];
                Check(bool(endpoint)==animated);
                if (endpoint) std::memcpy(&ends[i],reinterpret_cast<void*>(endpoint+0x28),4);
            }
            float hp;
            std::memcpy(&hp,reinterpret_cast<void*>(p+0x58),4);
            Summary(animated,Word(p+0x9c)&255,Call(0x9e0a60,{p})&255,int(Word(p+0xbc)),
                    reinterpret_cast<float*>(p+0x38),hp,Call(0x9e08b0,{p}),ends);
        }
        if (trial&1) Check(Call(0xaab3b0,{0,P(entity)},{0})==P(entity));
        else Call(0xaab3f0,{0,P(entity)});
        Call(0x621170,{},{P(data)});
        Unit(s,context,bp);
        Call(0x532ae0,{},{P(db)});
        file.Drop();
        Check(manager[0x80/4]==P(manager+0x80/4) && manager[0x84/4]==P(manager+0x80/4));
    }
};
} // namespace modelgather

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return usermesh::Run<modelgather::Original>(argc,argv);
}
