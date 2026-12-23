#include "posearchive.h"
#include "statvalues.h"
#include "../posearchive_fixture.h"

namespace animarchive {
struct Interp { float mTime[2],mWeight[2]; Ref mControl; int mId; };
struct User { float mTime,mRate,mStartTick; Ref mControl; int mId; };
static_assert(sizeof(Interp)==28 && sizeof(User)==24);
struct Fast {
    U start=0,end=0,cap=0,original=0,data[50]{};
    Fast() { start=end=original=P(data); cap=P(data+50); }
    ~Fast() { if (start!=original) Call(0xefe003,{},{start}); }
};

static Ref& Handle(U p) { return *reinterpret_cast<Ref*>(p); }
static void Alias(Ref& dest,Ref source) {
    Check(!dest.ptr && !dest.control);
    if (source.control) ++source.control->strong;
    dest=source;
}

struct Original : PoseRegistry {
    Original() {
        for (U t:vector) {
            U other[26]{};
            Call(0xb5cb00,{0,P(other)});
            other[0]=Word(t);
            other[25]=Word(t+100);
            Call(Slot(t,9),{0,P(other)});
            Check(other[7]==Word(t+28) && other[5]==Word(t+20));
            Call(Slot(t,2),{0,P(other)},{0});
            Check(other[0]==0x131f4a4);
        }
    }
    void Vector(U kind,U v,U count) {
        constexpr U stride[]{8,28,24,100,100};
        for (U size:{1u,3u,2u,7u,0u,count}) {
            if (!kind && size==3) Call(0x5f3300,{0,size,v});
            else Resize(kind,v,size);
            Check(Size(kind,v)==size);
            for (U j=0;j<size;++j) {
                auto p=At(kind,v,j);
                Check(p==Word(v+(kind==4 ? 0 : 4))+j*stride[kind]);
                U r[2]{};
                U wrap=0x5f7010+48*(kind==4 ? 3 : kind);
                Check(Call(wrap,{p,0,0,0,P(r)})==P(r) && r[0]==p && r[1]==element[kind]);
            }
        }
        U t=vector[kind],ref[]{v,t};
        stats32::Text text{};
        Call(Slot(t,4),{0,t},{P(&text),P(ref)});
        CheckLexical(reinterpret_cast<char*>(Call(Slot(t,3),{0,t})),stats32::Take(text),
                     reinterpret_cast<void*>(v),count);
    }
    void Save(FILE* f,U n) {
        std::vector<pose32::Pose> keep(n);
        Fast extra;
        bvser32::Writer out(f);
        for (sequence=0;sequence<n;++sequence) {
            animtest::Generate(sequence);
            U p=keep[sequence].p;
            if (Mesh()) LoadMesh(Handle(p));
            Word(p+0x2c)=floats::Bits(Time());
            Word(p+0x28)=floats::Bits(Scale());
            Set(reinterpret_cast<void*>(p+12),0);
            Vector(3,p+0x30,Bones());
            Word(p+0x80)=VisibleCount();
            for (U i=0;i<Bones();++i) {
                U b=At(3,p+0x30,i);
                Set(reinterpret_cast<void*>(b+0x1c),2*i+1);
                Set(reinterpret_cast<void*>(b+0x38),2*i+2);
                Word(b+0x60)=Flags(i);
            }
            Vector(0,p+0x40,Controls());
            Vector(0,p+0x50,Controls()+1);
            Vector(1,p+0x60,Controls());
            Vector(2,p+0x70,Controls());
            Ref clip{};
            if (Controls() && Clip()) LoadClip(clip);
            if (sequence==8) {
                Control first{};
                Construct(first,clip,Handle(p));
                Check(first.mId==0);
                first.Drop();
            }
            for (U i=0;i<Controls();++i) {
                auto& slot=Handle(At(0,p+0x40,i));
                Check(!slot.ptr && !slot.control);
                slot.ptr=reinterpret_cast<void*>(Call(0xefe00e,{},{128}));
                Call(0x5f8d10,{0,P(&slot.control)},{P(slot.ptr)});
                auto* c=static_cast<Control*>(slot.ptr);
                c->Init();
                Alias(c->mAnimation,clip);
                Alias(c->mMesh,Handle(p));
                c->mId=PoseId(i);
                c->mTime=Time()+i;
                for (int v:{-1,0}) Call(0x5f1ee0,{0,0,P(&c->mBoneMap),0,0,P(&v)});
                auto& interp=*reinterpret_cast<Interp*>(At(1,p+0x60,i));
                auto& user=*reinterpret_cast<User*>(At(2,p+0x70,i));
                Alias(Handle(At(0,p+0x50,Controls()-i)),slot);
                Alias(interp.mControl,slot);
                if (i%2==0) Alias(user.mControl,slot);
                SetMembers(interp,user,i);
            }
            if (clip.control) Call(0x429250,{0,P(clip.control)});
            out.Write(pose,reinterpret_cast<void*>(p));
            Vector(4,P(&extra),ExtraBones());
            for (U i=0;i<ExtraBones();++i) {
                U b=At(4,P(&extra),i);
                Set(reinterpret_cast<void*>(b+0x1c),2*i);
                Set(reinterpret_cast<void*>(b+0x38),2*i+1);
                Word(b+0x60)=Flags(i);
            }
            out.Write(vector[4],&extra);
        }
    }
    static void Construct(Control& value,Ref clip,Ref mesh) {
        Check(clip.control && mesh.control);
        ++clip.control->strong;
        ++mesh.control->strong;
        auto c=P(&value);
        Check(Call(0xb31420,{},{c,0,P(clip.ptr),P(clip.control),P(mesh.ptr),P(mesh.control)})==c);
    }
    void CheckOrder(U p) {
        Check(Size(0,p+0x40)==Controls() && Controls()<=3 && Word(p+0x80)>0);
        Ref clip=static_cast<Control*>(Handle(At(0,p+0x40,0)).ptr)->mAnimation;
        auto sample=[](Control& value,float time,bool live) {
            Check(value.mBoneMap.begin!=value.mBoneMap.end);
            value.mBoneMap.begin[0]=0;
            Call(0xb34600,{P(&value),0,0,0,0,0,floats::Bits(Weight(live))});
            Check(Call(0xb319a0,{0,0,0,0,P(&value),0,floats::Bits(time)})&255);
        };
        for (U i=0;i<Controls();++i)
            sample(*static_cast<Control*>(Handle(At(0,p+0x40,i)).ptr),float(i)*.5f,false);
        U early[7]{};
        for (U id=EarlyId();id<=LateId();++id) {
            Ref live{};
            live.ptr=reinterpret_cast<void*>(Call(0xefe00e,{},{sizeof(Control)}));
            auto& value=*static_cast<Control*>(live.ptr);
            Construct(value,clip,Handle(p));
            Call(0x5f8d10,{0,P(&live.control)},{P(live.ptr)});
            Check(value.mId==int(id));
            if (id==EarlyId() || id==LateId()) {
                sample(value,1.5f,true);
                Check(Call(0x5f0380,{p,0,0,0,0,P(&live)})&255);
                U result[7]{};
                Check(Call(0x5f06a0,{},{p,0,p+0x40,P(result)})&255);
                std::array<U,4> order{};
                for (U j=0;j<=Controls();++j)
                    order[j]=U(static_cast<Control*>(Handle(At(0,p+0x40,j)).ptr)->mId);
                TraceBlend(id,order,result);
                if (id==EarlyId()) std::memcpy(early,result,sizeof early);
                else Check(std::memcmp(early,result,sizeof early)!=0);
                Check(Call(0x5f03d0,{p,0,id})&255);
            }
            Call(0x429250,{0,P(live.control)});
        }
    }
    void Load(FILE* f,U n) {
        bvser32::Reader in(f);
        Fast extra;
        for (sequence=0;sequence<n;++sequence) {
            animtest::Generate(sequence);
            pose32::Pose obj;
            U p=obj.p;
            in.Read(pose,obj.data);
            Check(Word(p+0x2c)==floats::Bits(Time()) && Word(p+0x28)==floats::Bits(Scale()));
            Check(Word(p+0x80)==VisibleCount() && Size(3,p+0x30)==Bones());
            Check(bool(Word(p))==Mesh() && Word(p+8)==Call(0x5ee370,{0,p}));
            Expect(reinterpret_cast<void*>(p+12),0);
            for (U i=0;i<Bones();++i) {
                U b=At(3,p+0x30,i);
                Expect(reinterpret_cast<void*>(b+0x1c),2*i+1);
                Expect(reinterpret_cast<void*>(b+0x38),2*i+2);
                Check(pose32::Flags(b)==(Flags(i)|1) && Word(b+0x54)==p && Word(b+0x5c)==i);
                U source=Call(0x5fd5b0,{0,0,b});
                Check(source && Word(b+0x58)==Call(0x5eff70,{Word(source+4),p}));
            }
            for (int j=int(VisibleCount())-1;j>=0;--j)
                animtest::Emit(reinterpret_cast<void*>(Call(0x5effb0,{U(j),p})),7);
            animtest::Step();
            Check(Size(0,p+0x40)==Controls() && Size(0,p+0x50)==Controls()+1);
            Check(Size(1,p+0x60)==Controls() && Size(2,p+0x70)==Controls() && !Word(At(0,p+0x50,0)));
            for (U i=0;i<Controls();++i) {
                Ref slot=Handle(At(0,p+0x40,i));
                auto* c=static_cast<Control*>(slot.ptr);
                Check(c && c->mId==PoseId(i) && c->mTime==Time()+i);
                Check(c->mMesh.ptr==Handle(p).ptr && bool(c->mAnimation.ptr)==Clip());
                Check(c->mAnimation.ptr==static_cast<Control*>(Handle(At(0,p+0x40,0)).ptr)->mAnimation.ptr);
                Check(c->mBoneMap.end-c->mBoneMap.begin==2 && c->mBoneMap.begin[0]==-1 && c->mBoneMap.begin[1]==0);
                auto& interp=*reinterpret_cast<Interp*>(At(1,p+0x60,i));
                auto& user=*reinterpret_cast<User*>(At(2,p+0x70,i));
                Check(Handle(At(0,p+0x50,Controls()-i)).control==slot.control && interp.mControl.control==slot.control);
                Check(user.mControl.ptr==(i%2 ? nullptr : c));
                CheckMembers(interp,user,i);
            }
            if (OrderProbe()) CheckOrder(p);
            in.Read(vector[4],&extra);
            Check(Size(4,P(&extra))==ExtraBones());
            for (U i=0;i<ExtraBones();++i) {
                U b=At(4,P(&extra),i);
                Expect(reinterpret_cast<void*>(b+0x1c),2*i);
                Expect(reinterpret_cast<void*>(b+0x38),2*i+1);
                Check(pose32::Flags(b)==(Flags(i)|1));
            }
        }
    }
};
} // namespace animarchive

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return anires::Run<animarchive::Original>(argc>1 ? std::atoi(argv[1]) : 128,"posearchive32.tmp");
}
