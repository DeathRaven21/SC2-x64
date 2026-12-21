#include "animarchive_native.h"

namespace animarchive {
using Shared=std::shared_ptr<AnimControl>;
template<class T> RType* Type(unsigned slots,bool serialized=true) {
    auto* t=RTYPE_Of<T>();
    Check(t && t->mSize==sizeof(T) && !!t->mSerLoad==serialized && !!t->mSerSave==serialized);
    std::printf("%s %d\n",t->GetName(),t->mVersion);
    for (U i=0;i<6;++i) Check(bool(t->mFuncs[i])==bool(slots&(1u<<i)));
    if (!slots) return t;
    RRef obj=t->NewRef(),out;
    Check(obj.mObj && obj.mType==t);
    alignas(T) char place[sizeof(T)]{};
    auto construct=reinterpret_cast<RRef* (*)(RRef*,void*)>(t->mFuncs[3]);
    auto destroy=reinterpret_cast<void (*)(void*)>(t->mFuncs[5]);
    Check(construct(&out,place)==&out && out.mObj==place && out.mType==t);
    destroy(place);
    obj.Delete();
    return t;
}

struct Native : NativeRegistry {
    RType* type;
    Native() {
        Type<AnimSampleContext>(45);
        Type<AnimFade>(0);
        auto* mode=Type<EAnimSampleMode>(0);
        Check(mode->IsEnumType() && static_cast<REnumType*>(mode)->mEnums.empty());
        type=Type<AnimControl>(63);
        auto* t=Type<Shared>(0,false);
        auto* index=t->IsIndexed();
        Check(index && index==t->IsPointer());
        Shared shared;
        for (U i=0;i<2;++i) {
            if (i) shared=std::make_shared<AnimControl>();
            Check(index->GetCount(&shared)==int(i));
            for (int n:{-1,0,1}) {
                auto ref=index->SubscriptIndex(&shared,n);
                Check(ref.mObj==shared.get() && ref.mType==type);
            }
            Lexical(t->GetLexical({&shared,t}),shared.get());
        }
    }
    void Copies(AnimControl& c) {
        auto src=REF_MakeDynamic(&c);
        auto copy=reinterpret_cast<RRef* (*)(RRef*,RRef*)>(type->mFuncs[1]);
        auto construct=reinterpret_cast<RRef* (*)(RRef*,void*,RRef*)>(type->mFuncs[4]);
        auto destroy=reinterpret_cast<void (*)(void*)>(type->mFuncs[5]);
        alignas(AnimControl) char place[sizeof c]{};
        RRef first,second;
        Check(copy(&first,&src)==&first && first.mType==type && first.mObj);
        Check(construct(&second,place,&src)==&second && second.mType==type && second.mObj==place);
        for (auto p:{first.mObj,second.mObj}) {
            auto& result=*static_cast<AnimControl*>(p);
            Check(result.mAnimation==c.mAnimation && result.mMesh==c.mMesh);
            Check(result.mUnknown40.empty() && result.mBoneMap==c.mBoneMap && result.mId==c.mId);
            Check(!result.mSample.mValid && result.mSample.mFraction==-1.f);
        }
        first.Delete();
        destroy(place);
    }
    void Save(FILE* f,U n) {
        std::vector<Shared> keep;
        BinaryWriteArchive out(File(f));
        ResourceArchiveContext context(out,files);
        for (sequence=0;sequence<n;++sequence) {
            animtest::Generate(sequence);
            auto& c=*keep.emplace_back(std::make_shared<AnimControl>());
            Fill(c);
            if (Clip()) c.mAnimation=LoadClip();
            if (Mesh()) c.mMesh=LoadMesh();
            if (Clip() && Cached()) Check(c.SetTime(Time()));
            for (U i=0;i<Count();++i) c.mUnknown40.push_back(Value(i));
            for (U i=0;i<=Count();++i) c.mBoneMap.push_back(Map(i));
            Copies(c);
            out.Write(type,&c,nullptr);
            out.Write(type,&c,nullptr);
        }
    }
    void Load(FILE* f,U n) {
        BinaryReadArchive in(File(f));
        ResourceArchiveContext context(in,manager);
        AnimControl first,other;
        for (sequence=0;sequence<n;++sequence) {
            animtest::Generate(sequence);
            for (auto* c:{&first,&other}) {
                in.Read(type,c,nullptr);
                Verify(*c);
                Check(c->mUnknown40.size()==Count() && c->mBoneMap.size()==Count()+1);
                for (U i=0;i<Count();++i) Check(c->mUnknown40[i]==Value(i));
                for (U i=0;i<=Count();++i) Check(c->mBoneMap[i]==Map(i));
                Check(bool(c->mAnimation)==Clip() && bool(c->mMesh)==Mesh());
                if (c->mAnimation) {
                    Check(c->mAnimation->mName==Resolve(Name(".sca").c_str()));
                    VTransform sample;
                    Check(c->Sample(0,sample));
                    animtest::Emit(&sample,7);
                    animtest::Step();
                }
                if (c->mMesh) Check(c->mMesh->mName==Resolve(Name(".scm").c_str()));
            }
            Check(first.mMesh==other.mMesh && first.mAnimation==other.mAnimation);
        }
    }
};
} // namespace animarchive
int main(int argc,char** argv) {
    return anires::Run<animarchive::Native>(argc>1 ? std::atoi(argv[1]) : 128,"animarchive64.tmp");
}
