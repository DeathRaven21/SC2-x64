#include "animarchive.h"
#include "statvalues.h"

namespace animarchive {
static void Type(U t,U size,U slots,bool serialized=true) {
    Check(Word(t+8)==size && !!Word(t+20)==serialized && !!Word(t+28)==serialized);
    std::printf("%s %u\n",reinterpret_cast<const char*>(Call(Slot(t,3),{0,t})),Word(t+12));
    U other[30]{};
    if (t==0x18f2740) Call(0x41f430,{},{P(other)});
    else Call(0xb5cb00,{0,P(other)});
    other[0]=Word(t);
    Call(Slot(t,9),{0,P(other)});
    for (U i=0;i<6;++i) {
        Check(!!Word(t+0x48+4*i)==!!(slots&(1u<<i)));
        Check(other[18+i]==Word(t+0x48+4*i));
    }
    Call(Slot(t,2),{0,P(other)},{0});
    Check(other[0]==0x131f4a4);
    if (!slots) return;
    U place[32]{},obj[2]{},out[2]{};
    Check(Call(Word(t+0x48),{},{P(obj)})==P(obj) && obj[0] && obj[1]==t);
    Check(Call(Word(t+0x54),{},{P(out),P(place)})==P(out) && out[0]==P(place) && out[1]==t);
    if (size==20) {
        U ref[2]{};
        Check(Call(0xb33860,{P(place),0,0,0,P(ref)})==P(ref) && ref[0]==P(place) && ref[1]==t);
    }
    Call(Word(t+0x5c),{},{P(place)});
    Call(Word(t+0x50),{},{obj[0]});
}

struct Original : Registry {
    Original() {
        Type(sample,20,45);
        Type(fade,28,0);
        Type(mode,4,0);
        Check(Call(Slot(mode,8),{0,mode})==mode && Word(mode+0x6c)==Word(mode+0x70));
        Type(control,128,63);
        Type(shared,8,0,false);
        U index=Call(Slot(shared,6),{0,shared});
        Check(index==shared+0x64 && index==Call(Slot(shared,7),{0,shared}));
        Control c{};
        c.Init();
        for (U i=0;i<2;++i) {
            Ref value{i ? &c : nullptr,nullptr};
            Check(Call(Slot(index,1),{0,index},{P(&value)})==i);
            for (U n:{~0u,0u,1u}) {
                U ref[2]{};
                Check(Call(Slot(index,0),{0,index},{P(ref),P(&value),n})==P(ref));
                Check(ref[0]==P(value.ptr) && ref[1]==control);
            }
            U ref[]{P(&value),shared};
            stats32::Text text{};
            Call(Slot(shared,4),{0,shared},{P(&text),P(ref)});
            Lexical(stats32::Take(text),value.ptr);
        }
        c.Drop();
    }
    void Copies(Control& c) {
        U src[]{P(&c),control},first[2]{},second[2]{};
        Control place{};
        Check(Call(Word(control+0x4c),{},{P(first),P(src)})==P(first) && first[0] && first[1]==control);
        Check(Call(Word(control+0x58),{},{P(second),P(&place),P(src)})==P(second));
        Check(second[0]==P(&place) && second[1]==control);
        for (U p:{first[0],second[0]}) {
            const auto& result=*reinterpret_cast<const Control*>(p);
            Check(result.mAnimation.ptr==c.mAnimation.ptr && result.mMesh.ptr==c.mMesh.ptr);
            Check(!result.mUnknown40.begin && result.mId==c.mId);
            Check(result.mBoneMap.end-result.mBoneMap.begin==int(Count()+1));
            Check(!std::memcmp(result.mBoneMap.begin,c.mBoneMap.begin,(Count()+1)*4));
            Check(!result.mSample.mValid && result.mSample.mFraction==-1.f);
        }
        Call(Word(control+0x50),{},{first[0]});
        Call(Word(control+0x5c),{},{second[0]});
    }
    static void Append(stats32::Vector<int>& v,int x) { Call(0x5f1ee0,{0,0,P(&v),0,0,P(&x)}); }
    void Save(FILE* f,U n) {
        std::vector<Control> keep(n);
        bvser32::Writer out(f);
        for (sequence=0;sequence<n;++sequence) {
            animtest::Generate(sequence);
            auto& c=keep[sequence];
            c.Init();
            Fill(c);
            if (Clip()) LoadClip(c.mAnimation);
            if (Mesh()) LoadMesh(c.mMesh);
            if (Clip() && Cached()) Check(Call(0xb319a0,{0,0,0,0,P(&c),0,floats::Bits(Time())})&255);
            for (U i=0;i<Count();++i) Append(c.mUnknown40,Value(i));
            for (U i=0;i<=Count();++i) Append(c.mBoneMap,Map(i));
            Copies(c);
            out.Write(control,&c);
            out.Write(control,&c);
        }
        for (auto& c:keep) c.Drop();
    }
    void Load(FILE* f,U n) {
        bvser32::Reader in(f);
        Control first{},other{};
        first.Init();
        other.Init();
        for (sequence=0;sequence<n;++sequence) {
            animtest::Generate(sequence);
            for (auto* c:{&first,&other}) {
                in.Read(control,c);
                Verify(*c);
                Check(c->mUnknown40.end==c->mUnknown40.begin+Count());
                Check(c->mBoneMap.end==c->mBoneMap.begin+Count()+1);
                for (U i=0;i<Count();++i) Check(c->mUnknown40.begin[i]==Value(i));
                for (U i=0;i<=Count();++i) Check(c->mBoneMap.begin[i]==Map(i));
                Check(bool(c->mAnimation.ptr)==Clip() && bool(c->mMesh.ptr)==Mesh());
                if (c->mAnimation.ptr) {
                    auto* path=static_cast<stats32::Text*>(c->mAnimation.ptr);
                    Check(path->c_str()==Resolve(Name(".sca").c_str()));
                    // Frame pointers do not form part of the saved record.
                    if (Cached()) Call(0xb31950,{P(c)});
                    U result[7]{};
                    Check(Call(0xb31ce0,{P(result),P(c)},{0})&255);
                    animtest::Emit(result,7);
                    animtest::Step();
                }
                if (c->mMesh.ptr) {
                    auto* path=reinterpret_cast<stats32::Text*>(P(c->mMesh.ptr)+8);
                    Check(path->c_str()==Resolve(Name(".scm").c_str()));
                }
            }
            Check(first.mMesh.ptr==other.mMesh.ptr && first.mAnimation.ptr==other.mAnimation.ptr);
        }
        first.Drop();
        other.Drop();
    }
};
} // namespace animarchive
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return anires::Run<animarchive::Original>(argc>1 ? std::atoi(argv[1]) : 128,"animarchive32.tmp");
}
