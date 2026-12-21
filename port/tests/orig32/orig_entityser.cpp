#include "entity_archive.h"
#include "../entityser_fixture.h"

namespace entityser {
using namespace bvser32;
static void VerifyHelpers() {
    U type=Lookup(0x1543018);
    auto verify=[&] {
        Check(Word(type+0x10)==0x762190 && Word(type+0x18)==0x762370);
        Check(Word(type+0x50)==0x766c00);
        Check(Word(type+0x1c)==0x762440 && Word(type+0x14)==0x762450);
    };
    verify();
    for (U f:{0x10acae0,0x10acab0,0x10aca80}) Call(f);
    U helpers[]{Call(0x7635b0),Call(0x763610),Call(0x763670)};
    U init[]{0x7635e0,0x763640,0x7636a0};
    for (U pass=0;pass<2;++pass) {
        for (U off:{0x10,0x14,0x18,0x1c,0x50}) Word(type+off)=0;
        for (U i=0;i<3;++i) {
            if (!pass) Word(0x18f8b28)=0;
            Check(Slot(helpers[i],0)==init[i]);
            Call(init[i],{0,helpers[i]});
            Check(Word(0x18f8b28)==type);
        }
        verify();
    }
    Call(0xb661b0);
    verify();
}
struct Original : entityarchive32::World {
    static U New(U n) {
        auto addr=Call(0xefe00e,{},{n});
        Check(addr!=0);
        std::memset(reinterpret_cast<void*>(addr),0,n);
        return addr;
    }
    static float& Float(U p) { return *reinterpret_cast<float*>(p); }
    static unsigned char& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }
    U pose[33]{},control[3]{0,2,1};
    void Populate(U p,U i) {
        Word(p+0x1a8)=i%3?P(army):0;
        Word(p+0x1d8)=i%6;
        Word(p+0x23c)=1u<<(i%3);
        Byte(p+0x1a0)=i&1;Byte(p+0x1a1)=i%3==0;Byte(p+0x1a2)=i%4==1;
        Byte(p+0x2b5)=i%5==0;Byte(p+0x2b4)=bool(i&32);
        spawn32::SetText(p+0x218,Name(i+5).c_str());
        if (i&1) {
            U h=Word(p+0x1c8)=New(0x2c0);
            for (U j=0;j<175;++j) Float(h+4*j)=Scalar(i+j);
            Word(h+0x2bc)=i%25;
        }
        if (i&2) {
            U sphere=Word(p+0x1d4)=New(32);
            float center[]{11,2,13,3},offset[]{Scalar(i+7),0,0};
            Check(Call(0x531110,{0,P(center),P(offset)},{sphere})==sphere);
        }
        if (i&4) {
            U intel=Word(p+0x234)=New(48);
            Byte(intel+36)=1;Byte(intel+37)=i&1;
        }
        if (i&8) {
            U scroll=Word(p+0x248)=New(20);
            Word(scroll)=p;
        }
        if (i&16) {
            U body=Word(p+0x2a4)=New(0x60);
            Float(body+4)=Scalar(i+4);
            for (U j=0;j<3;++j) Float(body+0x14+4*j)=1;
            Float(body+0x38)=1;Float(body+0x48)=Scalar(i+6);
        }
        if (i&32) {
            U motor=Word(p+0x2a8)=New(0x48);
            Call(i&16?0x783370:0x784ba0,{},{motor});
            Float(motor+0x38)=Scalar(i+9);
            if (i&16) {
                Float(motor+0x3c)=Scalar(i+3);
                Float(motor+0x40)=Scalar(i+5);
                Byte(motor+0x44)=i&1;
            }
        }
        if (i&64) {
            std::memset(pose,0,sizeof pose);
            Call(0x5fd3b0,{},{P(pose)});
            control[1]=2;
            Word(p+0x2ac)=P(pose);Word(p+0x2b0)=P(control);
            Float(P(pose)+0x28)=Scalar(i+3);
        }
        if (i&128) {
            Call(0x664000,{p+0x1ec,p});
            Word(p+0x1f4)=i%11;
            Word(p+0x1f8)=i%7;
            U v=p+0x1dc,index=Call(Slot(Lookup(0x154e190),6),{0,Lookup(0x154e190)});
            Call(Slot(index,2),{0,index},{v,3});
            Word(Word(v+4))=Word(Word(v+4)+8)=p;
        }
    }
    void Verify(U p,U i) {
        Check(Word(p+0x1a8)==(i%3?P(army):0));
        Check(Word(p+0x1d8)==i%6 && Word(p+0x23c)==(1u<<(i%3)));
        Check(spawn32::Text(p+0x218)==Name(i+5));
        if (i&1) Check(Word(Word(p+0x1c8)+0x2bc)==i%25 && Float(Word(p+0x1c8)+56)==Scalar(i+14));
        if (i&2) {
            U ref[]{Word(p+0x1d4),Lookup(0x1533734)};
            Check(Word(ref[0])==0x134c560 && Word(p+0x50));
            Check(Call(0x76a7b0,{},{P(ref)})==ref[0]);
        }
        if (i&4) Check(Byte(Word(p+0x234)+36) && Byte(Word(p+0x234)+37)==(i&1));
        if (i&8) {
            U ref[]{Word(p+0x248),Lookup(0x154e1fc)};
            Check(Word(ref[0])==p && Call(0x76b150)==ref[1]);
            Check(Call(0x76ab80,{},{P(ref)})==ref[0]);
        }
        if (i&16) Check(Float(Word(p+0x2a4)+0x48)==Scalar(i+6));
        if (i&32) Check(Float(Word(p+0x2a8)+0x38)==Scalar(i+9));
        if (i&64) {
            U first=Word(sim+0xa3c);
            Check(first && Word(sim+0xa40)==first+12 && Word(first)==i+1);
            Check(Word(first+4)==Word(p+0x2ac) && Word(first+8)==Word(p+0x2b0));
            Check(Float(Word(p+0x2ac)+0x28)==Scalar(i+3));
            Call(0x76bd20,{first});
            Word(sim+0xa40)=first;
        }
        if (i&128) {
            Check(Word(p+0x1ec)==p+4 && Word(p+0x1f4)==i%11 && Word(p+0x1f8)==i%7);
            U v=Word(p+0x1e0);
            Check(Word(v)==p && !Word(v+4) && Word(v+8)==p);
            U copy[3]{};
            if (i%3==0) Call(0x769d10,{0,0,v},{v+12,P(copy)});
            else if (i%3==1) Call(0x769d50,{},{v,v+12,P(copy)});
            else Call(0x769d90,{P(copy)},{v,v+12});
            Check(!std::memcmp(copy,reinterpret_cast<void*>(v),sizeof copy));
        }
    }
    ~Original() { if (Word(sim+0xa3c)) Call(0xbbc8a0,{},{Word(sim+0xa3c)}); }
    // Adjacent free-function and member wrappers for the same archive
    // fields. Check their argument conventions outside of the full callback.
    static void Raw(U a,U p,U i,bool read) {
        U owner[2]{},nil=0;
        U off[]{0x190,0x70,0x1dc,0x24c,0x1d8};
        U load[][5]{{0x7697b0,0x7697f0,0x7698b0,0x7699c0,0x769a00},
                    {0x769dd0,0x769e40,0x769f60,0x76a140,0x76a1b0}};
        U save[][5]{{0x769a40,0x769a80,0x769b20,0x769c20,0x769c60},
                    {0x769e00,0x769e70,0x769f90,0x76a170,0x76a1e0}};
        for (U j=0;j<5;++j) {
            if (i&1) {
                if (read) Call(load[1][j],{0,0,0,0,a},{p+off[j],P(owner)});
                else Call(save[1][j],{},{a,p+off[j],P(owner)});
            } else {
                if (read) Check(Call(load[0][j],{a},{p+off[j],P(owner)})==a);
                else Check(Call(save[0][j],{0,0,0,0,0,a},{p+off[j],P(owner)})==a);
            }
        }
        if (!read) {
            U store[][4]{{0x769ac0,0x769af0,0x769b60,0x769b90},
                         {0x769ef0,0x769f40,0x76a010,0x76a080},
                         {0x76a460,0x76a500,0x76a5a0,0x76a640}};
            for (U fn:store[i%3]) {
                if (i%3==0) Check(Call(fn,{P(&nil),P(owner)},{a})==a);
                else if (i%3==1) Call(fn,{P(&nil),P(owner),0,0,0,a});
                else Check(Call(fn,{P(owner),0},{a})==a);
            }
        } else {
            if (i%3==0) Call(0x769830,{P(owner),0,0,0,0,a},{P(&nil)});
            else if (i%3==1) Call(0x769eb0,{P(owner),a,0,0,0,P(&nil)});
            else Call(0x76a420,{P(owner),0,0,0,0,a},{P(&nil)});
            if (i&1) {
                Call(0x769880,{a,0,0,0,P(&nil)},{P(owner)});
                Call(0x7698f0,{a},{P(&nil),P(owner)});
                Call(0x769940,{P(owner),P(&nil),0,0,a});
            } else {
                Call(0x769f10,{0,0,0,0,P(&nil),a},{P(owner)});
                Call(0x769fd0,{0,0,0,0,0,a},{P(&nil),P(owner)});
                Call(0x76a030,{0,a},{P(&nil),P(owner)});
            }
            Check(!nil);
        }
    }
    void Save(FILE* f,U i) {
        unit32::Entity actor;
        U p=actor.Obj();
        Call(0x75d460,{},{p,sim,0x800});
        Populate(p,i);
        Word(p+0x190)=i+1;
        Word(p+0x198)=i*3+41;
        Word(p+0x1d0)=i*7;
        *reinterpret_cast<float*>(p+0x1cc)=Scalar(i);
        *reinterpret_cast<float*>(p+0x1bc)=Scalar(i+1);
        spawn32::SetText(p+0x288,Name(i).c_str());
        {
            Writer a(f);
            Bind(P(&a),false);
            U ref[]{p,type},owner[2]{};
            U alias[2]{};
            Check(Call(0x766c30,{p,0,0,0,P(alias)})==P(alias));
            Check(alias[0]==p && alias[1]==type);
            if (i<256) Call(0xb66e90,{0,0,0,0,0,P(&a)},{P(ref),2,P(owner)});
            else {
                U result[2]{},helpers[]{0x762240,0x762290,0x766bb0};
                Call(helpers[i%3],{0,0,0,0,0,P(&a)},{p,P(result)});
                Check(result[0]==1);
                Call(0xb67050,{P(ref),0,0,0,0,P(&a)});
                Call(i&1?0x766c70:0x767d70,{p,P(&a)});
            }
            Call(0x768770,{P(owner),p},{P(&a)});
            if (i>=256) Raw(P(&a),p,i,false);
        }
        Drop(p,false);
        if (i&64) { Check(control[1]==1);Call(0x5ee220,{},{P(pose)}); }
    }
    void Load(FILE* f,U i) {
        U p=0;
        {
            Reader a(f);
            Bind(P(&a),true);
            U owner[2]{};
            if (i<256) {
                U info=Call(0xb66610,{},{P(&a),P(owner)});
                p=Word(info);
                Check(p && Word(info+4)==type);
                Word(info+16)=2;
            } else {
                U result[6]{};
                Call(0x766c20,{P(result),0,0,0,P(&a)});
                Check(result[0] && result[1]==type && result[4]==1);
                p=result[0];
                Call(0xb668c0,{0,0,0,0,0,P(&a)},{P(result)});
                Call(i&1?0x766c60:0x767d60,{p,P(&a)});
            }
            Check(Word(Call(0xb66610,{},{P(&a),P(owner)}))==p);
            if (i>=256) Raw(P(&a),p,i,true);
        }
        Check(Word(p+0x1a4)==sim && Word(p+0x190)==i+1 && Word(p+0x198)==i*3+41);
        Check(Word(p+0x1d0)==i*7 && *reinterpret_cast<float*>(p+0x1cc)==Scalar(i));
        Check(*reinterpret_cast<float*>(p+0x1bc)==Scalar(i+1) && spawn32::Text(p+0x288)==Name(i));
        Verify(p,i);
        Drop(p,true);
    }
};
} // namespace entityser
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    entityarchive32::RegisterEntity();
    entityser::VerifyHelpers();
    int rc=entityser::Run<entityser::Original>(argc>1?std::atoi(argv[1]):512);
    for (entityser::U f:{0x10acae0,0x10acab0,0x10aca80}) Call(f);
    scripttask32::Finish();
    return rc;
}
