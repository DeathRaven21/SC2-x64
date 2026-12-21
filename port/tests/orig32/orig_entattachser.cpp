#include "unit_runtime.h"
#include "vector_unwind.h"
#include "taskcounts.h"
#include "blueprint_types.h"
#include "../entattachser_fixture.h"

namespace records {
using namespace bvser32;

struct Attachment {
    U parent,next;
    int parentBone,bone;
    float offset[7];
    void Set(U entity) { Call(0x664000,{P(this),entity}); }
};
struct History {
    float poses[25][7];
    U index;
    void Assign(const Sample& s) { std::memcpy(poses,s.poses,sizeof poses); index=s.index; }
    static History& Ref(U p) { return *reinterpret_cast<History*>(p); }
};
static_assert(sizeof(History)==0x2c0 && sizeof(Attachment)==0x2c);

struct Original {
    unit32::Unit actor;
    unit32::Entity plain;
    U unit,entity,attachment,history,vector,pointer,index;
    Original() {
        Redirect(); taskcounts32::Prepare();
        unit32::RegisterUnits();
        Call(0x764310);
        for (U f:{0x1067060,0x10670c0,0x1067330,0x75c910,0x75c940,0x763180,0x75c970,
                  0x75cbb0,0x75cbe0,0x763220,0x75cc10,0x10780a0,0x10780c0,0x1078100,0x1078120,
                  0x1078250,0xb661b0}) Call(f);
        unit=Lookup(0x1541984);
        entity=Lookup(0x1543018);
        pointer=Lookup(0x154e170);
        attachment=bptest::Describe(0x154c634,0x2c);
        history=bptest::Describe(0x154e14c,0x2c0);
        vector=bptest::Describe(0x154e190,16);
        index=Call(Slot(vector,6),{0,vector});
        Release(attachment,0x75c890);
        Release(history,0x75cab0);
        Check(Slot(vector,2)==0x767690);
        bptest::ReleaseType(vector);
        auto temp=Call(0xefe00e,{},{104});
        Call(0xb5cb00,{0,temp});
        Word(temp)=Word(vector);
        Call(Slot(vector,9),{0,temp});
        for (U offset:{0x2c,0x3c}) {
            auto block=Call(0xefe00e,{},{20});
            Word(temp+offset)=Word(temp+offset+4)=block;
            Word(temp+offset+8)=block+20;
        }
        Check(Call(Slot(vector,2),{0,temp},{1})==temp);
        vector32::Cleanup(0x7676f0,{0x767799});
        U init[25]{};
        for (U f:{0x75caf0,0x7631e0,0x763200,0x764050,0x764060,0x764070}) Call(f,{P(init)});
        Check(!std::memcmp(init+18,reinterpret_cast<void*>(history+0x48),24));
        U ref[2]{},copy[2]{},placed[2]{};
        Call(Word(history+0x48),{},{P(ref)});
        auto& p=History::Ref(ref[0]);
        Check(ref[1]==history);
        Default(p.poses,p.index);
        Sample sample(47);
        p.Assign(sample);
        Call(Word(history+0x4c),{},{P(copy),P(ref)});
        auto& q=History::Ref(copy[0]);
        sample.Expect(q.poses,q.index);
        History local;
        Call(Word(history+0x54),{},{P(placed),P(&local)});
        Check(placed[0]==P(&local) && placed[1]==history);
        Default(local.poses,local.index);
        Call(Word(history+0x5c),{},{P(&local)});
        Call(Word(history+0x58),{},{P(placed),P(&local),P(copy)});
        Check(placed[0]==P(&local) && placed[1]==history);
        sample.Expect(local.poses,local.index);
        Call(Word(history+0x5c),{},{P(&local)});
        Call(0x75cb20,{0,0,0,0,P(&local)});
        Default(local.poses,local.index);
        Call(0x767280,{P(&local),0,0,0,P(placed)});
        Check(placed[0]==P(&local) && placed[1]==history);
        for (U addr:{copy[0],ref[0]}) Call(Word(history+0x50),{},{addr});
    }
    static void Release(U t,U destroy) {
        bptest::ReleaseType(t);
        U data[26]{};
        Call(0xb5cb00,{0,P(data)});
        data[0]=Word(t);
        Call(Slot(t,9),{0,P(data)});
        Call(destroy,{0,0,0,0,P(data)});
        Check(data[0]==0x131f4a4 && !data[15] && !data[11]);
    }
    ~Original() {
        Call(0xb661b0);
        Check(Word(history+0x1c)==0x75cb70 && Word(attachment+0x1c)==0x75c8e0);
        for (U f:{0x10acb10,0x10acc00,0x10ac9f0,0x10ac990,0x10ac960,0x10ac900,0x10acb70}) Call(f);
    }
    void Bind(U a,bool reading) {
        for (U i:{0u,1u}) {
            U ref[2]{i?plain.Obj():actor.Obj(),i?entity:unit};
            if (reading) Call(0xb668c0,{0,0,0,0,0,a},{P(ref)});
            else Call(0xb67050,{P(ref),0,0,0,0,a});
        }
    }
    U Object(U which) { return which==1 ? actor.Entity():which==2 ? plain.Obj():0; }
    U& At(U* v,U i) {
        U ref[2]{};
        Call(Slot(index,0),{0,index},{P(ref),P(v),i});
        Check(ref[0]==v[1]+4*i && ref[1]==pointer);
        return Word(ref[0]);
    }
    void Snapshots(U* src,U count) {
        U dst[4]{};
        Check(Call(0x7676f0,{},{P(dst),P(src)})==P(dst));
        Check(dst[2]-dst[1]==count*4 && dst[2]==dst[3]);
        for (U i=0;i<count;++i) Check(At(dst,i)==At(src,i));
        Check(Call(0x7677b0,{},{P(dst),P(dst)})==P(dst));
        U empty[4]{};
        Call(0x7677b0,{},{P(dst),P(empty)});
        Check(dst[1]==dst[2] && dst[3]-dst[1]==count*4);
        for (int pass=0;pass<3;++pass) {
            if (pass==1 && count) dst[2]-=4;
            if (pass==2) {
                Call(0x69a240,{0,0,0,0,P(dst)});
                Check(!dst[1] && !dst[2] && !dst[3]);
            }
            Check(Call(0x7677b0,{},{P(dst),P(src)})==P(dst));
            Check(dst[2]-dst[1]==count*4 && dst[2]==dst[3]);
            for (U i=0;i<count;++i) Check(At(dst,i)==At(src,i));
        }
        if (count>1) {
            U shortList[]{0,src[1],src[2]-4,src[3]};
            Call(0x7677b0,{},{P(dst),P(shortList)});
            Check(dst[2]+4==dst[3]);
            for (U i=0;i<count-1;++i) Check(At(dst,i)==At(src,i));
        }
        Call(0x69a240,{0,0,0,0,P(dst)});
    }
    void Save(FILE* f,U count) {
        Writer a(f);
        Bind(P(&a),false);
        U v[4]{};
        Attachment link{};
        for (U i=0;i<count;++i) {
            anires::sequence=i;
            Sample s(i);
            link.Set(Object(Target(i,0)));
            link.parentBone=s.parentBone; link.bone=s.bone;
            std::memcpy(link.offset,s.offset,sizeof link.offset);
            a.Write(attachment,&link);
            History h;
            h.Assign(s);
            a.Write(history,&h);
            Call(Slot(index,2),{0,index},{P(v),Count(i)});
            for (U j=0;j<Count(i);++j) At(v,j)=Object(Target(i,j));
            a.Write(vector,v);
            Snapshots(v,Count(i));
            U owner[2]{},value=Object(Target(i,1));
            if (i&1) Check(Call(0x766ef0,{P(&value),P(owner)},{P(&a)})==P(&a));
            else Call(0x767600,{P(&value),P(owner),0,0,0,P(&a)});
        }
        link.Set(0);
        if (v[1]) Call(0xbbc8a0,{},{v[1]});
    }
    void Load(FILE* f,U count) {
        Reader a(f);
        Bind(P(&a),true);
        U v[4]{};
        Attachment link{};
        for (U i=0;i<count;++i) {
            anires::sequence=i;
            Sample s(i);
            a.Read(attachment,&link);
            Check((link.parent?link.parent-4:0)==Object(Target(i,0)));
            s.Expect(link.offset,link.parentBone,link.bone);
            History h{};
            a.Read(history,&h);
            s.Expect(h.poses,h.index);
            a.Read(vector,v);
            U owner[2]{},value=~0u;
            if (i&1) Check(Call(0x766ee0,{P(owner),P(&a),0,0,0,P(&value)})==P(&a));
            else Check(Call(0x7675f0,{P(owner),0,0,0,P(&a),P(&value)})==P(&a));
            Check(value==Object(Target(i,1)));
            Check(Call(Slot(index,1),{0,index},{P(v)})==Count(i));
            bptest::Lexical(vector,P(v));
            for (U j=0;j<Count(i);++j) Check(At(v,j)==Object(Target(i,j)));
        }
        link.Set(0);
        if (v[1]) Call(0xbbc8a0,{},{v[1]});
    }
};
} // namespace records

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return anires::Run<records::Original>(argc>1 ? std::atoi(argv[1]) : 512,"entattachser32.tmp");
}
