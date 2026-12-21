#include "anipose.h"
#include "../anipose_fixture.h"

namespace posetest {
using namespace pose32;
static void Type(U t,U size,U mask,U drop) {
    Check(Word(t+8)==size);
    if (!binary) std::printf("%s %u\n",reinterpret_cast<char*>(Call(Slot(t,3),{0,t})),Word(t+12));
    for (U pass=0;pass<2;++pass) {
        U other[25]{};
        Call(0xb5cb00,{0,P(other)});
        other[0]=Word(t);
        Call(Slot(t,9),{0,P(other)});
        for (U i=0;i<6;++i) Check(other[18+i]==Word(t+0x48+4*i));
        if (pass) Call(drop,{0,0,0,0,P(other)});
        else Call(Slot(t,2),{0,P(other)},{0});
        Check(other[0]==0x131f4a4);
    }
    for (U i=0;i<6;++i) Check(bool(Word(t+0x48+4*i))==bool(mask&(1<<i)));
    if (!mask) return;
    U place[33]{},obj[2]{},out[2]{};
    Check(Call(Word(t+0x48),{},{P(obj)})==P(obj));
    Check(obj[0] && obj[1]==t);
    Check(Call(Word(t+0x54),{},{P(out),P(place)})==P(out));
    Check(out[0]==P(place) && out[1]==t);
    Call(Word(t+0x5c),{},{P(place)});
    Call(Word(t+0x50),{},{obj[0]});
}

struct Original {
    static void Setup() {
        scm32::Prepare();
        Call(0x1098220);
        RegisterTypes();
        Type(Call(0x5f49b0),28,45,0x5ec7b0);
        Type(Call(0x5f49d0),24,45,0x5ec9c0);
        Type(Call(0x5f4a50),132,63,0x5edde0);
        Type(Call(0x5f4a30),100,0,0x5f0f40);
        Pose empty;
        Check(!Count(empty.p) && !Word(empty.p+8) && !Word(empty.p+0x2c));
        Check(Word(empty.p+0x28)==0x3f800000 && !Call(0x5ee370,{0,empty.p}));
        U b[25]{},out[7]{};
        Call(0x5fd470,{P(b)});
        Check(Flags(P(b))==11 && !Call(0x5fd5b0,{0,0,P(b)}));
        Check(Call(0x5fd510,{0,0,0,0,P(out),P(b)})==P(out) && out[0]==0x3f800000);
        U other[25]{};
        Call(0x5ede20,{P(other)});
        for (int i=18;i<24;++i) Check(other[i]==Word(0x18d3bd0+4*i));
    }
    static void Finish() { UnregisterTypes(); }
    struct Resource : scm32::Resource {
        explicit Resource(const std::string& name) { Check(Load(name)); }
        ~Resource() { Drop(); }
    };
    Resource mesh;
    Pose pose;
    U p=pose.p;
    Original(const std::string& path,float scale):mesh(path),pose(mesh,scale) {
        Check(Call(0x5ee370,{0,p})==mesh.skeleton);
    }
    void Controls() {
        const int ids[]={12,-1,12,7,22,9};
        U next=Call(0xefe00e,{},{24*6});
        Word(p+0x74)=Word(p+0x78)=next;
        Word(p+0x7c)=next+24*6;
        int i=0;
        for (int id:ids) {
            U c=Call(0xefe00e,{},{128});
            Check(Call(0xb317c0,{},{c})==c);
            Word(c+0x64)=U(id);
            Word(c+0x30)=floats::Bits(float(++i));
            Word(c+0x68)=1;
            Word(c+0x7c)=1;
            U fields[3]{2,~0u,U(i)};
            for (U j=0;j<3;++j) Call(0x5f1ee0,{0,0,c+(j ? 0x50u : 0x40u),0,0,P(fields+j)});
            U* row=reinterpret_cast<U*>(next);
            row[0]=floats::Bits(float(id));
            row[1]=floats::Bits(.5f);
            row[2]=floats::Bits(2.f);
            row[3]=c;
            Call(0x5f8d10,{0,P(row+4)},{c});
            row[5]=U(id);
            Check(!Call(0x5fa880,{0,row[4]},{0}));
            Check(Call(0x5f0380,{p,0,0,0,0,P(row+3)})&255);
            next+=24;
            Word(p+0x78)=next;
        }
        U found[2]{};
        Check(Call(0x5f0410,{0,p,12,0,0,P(found)})&255);
        Check(Word(found[0]+0x30)==0x3f800000);
        Check(!(Call(0x5f0410,{0,p,123,0,0,P(found)})&255));
        Check(Word(found[0]+0x30)==0x3f800000);
        Call(0x5effb0,{0,p});
        Check((Call(0x5f03d0,{p,0,12})&255) && !(Flags(Bone(p,0))&1));
        Check(!(Call(0x5f03d0,{p,0,~1u})&255) && (Flags(Bone(p,0))&1));
        Check(Call(0x5f0410,{0,p,12,0,0,P(found)})&255);
        Check(Word(found[0]+0x30)==0x40400000);
        Call(0x429250,{0,found[1]});
        Check(Word(p+0x48)-Word(p+0x44)==40);
        for (U j=Word(p+0x44);j<Word(p+0x48);j+=8) Emit(Word(Word(j)+0x64));
        EmitStep();
        Pose other(pose);
        for (bool reset:{false,true}) {
            Call(reset ? 0x5ee8a0 : 0x5ee3f0,{0,other.p},{p});
            U q=other.p;
            Check(Word(q+0x48)-Word(q+0x44)==40 && Word(q+0x78)-Word(q+0x74)==144);
            for (U j=0;j<5;++j) {
                U a=Word(Word(q+0x44)+j*8),b=Word(Word(p+0x44)+j*8);
                Check(a!=b && Word(a+0x30)==Word(b+0x30) && Word(a+0x64)==Word(b+0x64));
                Check((Word(a+0x68)&255)==!reset && !(Word(a+0x7c)&255));
                Check(!Word(a+0x44) && Word(a+0x58)-Word(a+0x54)==8);
                Check(!std::memcmp(reinterpret_cast<void*>(Word(a+0x54)),reinterpret_cast<void*>(Word(b+0x54)),8));
            }
            for (U j=0;j<6;++j) Check(Word(Word(q+0x74)+j*24+12)==Word(Word(p+0x74)+j*24+12));
        }
        U alias[2]{};
        Check(Call(0x5ee7c0,{p,0,0,0,P(alias)})==P(alias));
        Check(alias[0]==mesh.mesh && alias[1]==P(mesh.handle.control));
        Call(0x429250,{0,alias[1]});
    }
    static void Dump(U p,U n) {
        Check(Count(p)==n && Call(0x5ee3c0,{0,p})==n);
        for (U i:{~0u,n}) {
            Check(!Call(0x5eff70,{i,p}) && !Call(0x5eff90,{i,p}) && !(Call(0x5eff50,{0,i,p})&255));
            Check(!Call(0x5f0340,{p,i}) && !Call(0x5ee380,{i,p}));
            Check(Call(0x5effb0,{i,p})==p+12);
        }
        Emit(reinterpret_cast<void*>(p+12),9);
        for (int i=int(n)-1;i>=0;--i) {
            U b=Bone(p,i),index=U(i);
            auto source=Call(0x5fd5b0,{0,0,b});
            Check(Word(b+0x54)==p && Word(b+0x5c)==index && source==Call(0x5ee380,{index,p}));
            U parent=Word(source+4);
            Check(Word(b+0x58)==(parent<n ? Bone(p,parent) : 0));
            Check(Word(source)==Call(0x5f0340,{p,index}));
            Check(b==Call(0x5eff70,{index,p}) && b==Call(0x5eff90,{index,p}));
            Emit(Flags(b));
            Emit(Call(0x5eff50,{0,index,p})&255);
            Emit(reinterpret_cast<void*>(b+0x1c),14);
            U bind[7]{};
            Check(Call(0x5fd510,{0,0,0,0,P(bind),b})==P(bind));
            Emit(bind,7);
        }
        for (int i=int(n)-1;i>=0;--i) {
            U b=Bone(p,i);
            Check(Call(0x5effb0,{U(i),p})==b && Call(0x5f1450,{0,b})==b);
            Emit(reinterpret_cast<void*>(b),7);
            Emit(Flags(b));
        }
        EmitStep();
    }
    void Snapshot(U n) { Dump(p,n); }
    void Set(const Transform& t) { Call(0x5ee810,{P(&t)},{p}); }
    void Rotate(U i,const Transform& t) { Call(0x5f1020,{P(&t),0,0,0,0,Bone(p,i)}); }
    void Translate(U i,const Transform& t) { Call(0x5f1280,{P(&t.data[4]),0,0,0,0,Bone(p,i)}); }
    void TransformBy(U i,const Transform& t) { Call(0x5f1320,{Bone(p,i),0,0,0,0,P(&t)}); }
    void SetLocal(U i,const Transform& t) { Call(0x5f13d0,{P(&t),Bone(p,i)}); }
    void Absolute(U i) { Call(0x5f1430,{0,Bone(p,i)}); }
    void Visible(U i,bool val,bool recursive) { Call(0x5ee7f0,{recursive,val},{p,i}); }
    void Mark(U i) { Call(0x5ef6f0,{0,i,0,0,p}); }
    void Reset() { Call(0x5eec80,{0,0,0,0,p}); }
    void Copy(U mode) {
        Pose other;
        if (!mode) {
            Pose copy(pose);
            Dump(copy.p,Count(p));
            Check(Call(0x5ee210,{copy.p,0,0,0,other.p})==other.p);
        } else if (mode==1) {
            U type=Call(0x5f4a50),ref[2]{},out[2]{},data[33]{};
            Check(Call(0x5f9e70,{},{P(ref),p})==P(ref));
            Check(ref[0]==p && ref[1]==type && Call(0x5fa010,{},{P(ref)})==p);
            Check(Call(0x5f6550,{},{P(out),P(ref)})==P(out) && out[1]==type);
            Dump(out[0],Count(p));
            Call(0x5f65e0,{},{out[0]});
            Check(Call(0x5f6660,{},{P(out),P(data),P(ref)})==P(out) && out[1]==type);
            Check(out[0]==P(data));
            Dump(out[0],Count(p));
            Call(0x5f66c0,{},{out[0]});
            Call(0x5ee8a0,{0,other.p},{p});
        } else if (mode==2) {
            Call(0x5ee8a0,{0,other.p},{p});
            Call(0x5eede0,{0,0,0,0,0,other.p},{p});
        } else Call(0x5ee3f0,{0,other.p},{p});
        Dump(other.p,Count(p));
    }
};
} // namespace posetest

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return posetest::Run<posetest::Original>(argc,argv);
}
