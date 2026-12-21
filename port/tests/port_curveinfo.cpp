#include "curveinfo_fixture.h"
#include "blueprint_types.h"
#include "../src/moho/EmitterCurve.h"
#include "gpg/Archive.h"

namespace curveinfo {
using namespace Moho;
using namespace bptest;
using Keys=std::vector<REmitterCurveKey>;
using Points=gpg::fastvector<gpg::Vector3>;
static gpg::RType *points,*keys,*runtime;

void Setup() {
    EFX_RegisterCurveReflection();
    EFX_RegisterCurveReflection();
    Describe<SEfxCurve>();
    Describe<REmitterBlueprintCurve>();
    auto* key=Describe<REmitterCurveKey>();
    points=Describe<Points>();
    keys=Describe<Keys>();
    gpg::SER_RunHelpers();
    runtime=Describe<SEfxCurve>();
    Constructors<REmitterBlueprintCurve>();
    Constructors<REmitterCurveKey>();
    // Key records have no archive helpers of their own. Install a fixture
    // serializer after recording native metadata to isolate vector dispatch.
    Check(!key->mSerLoad && !key->mSerSave);
    key->mSerLoad=[](gpg::ReadArchive* a,void* p,int,gpg::RRef*) {
        auto& k=*static_cast<REmitterCurveKey*>(p);
        a->ReadFloat(&k.mX); a->ReadFloat(&k.mY); a->ReadFloat(&k.mZ);
    };
    key->mSerSave=[](gpg::WriteArchive* a,void* p,int,gpg::RRef*) {
        auto& k=*static_cast<REmitterCurveKey*>(p);
        a->WriteFloat(k.mX); a->WriteFloat(k.mY); a->WriteFloat(k.mZ);
    };
}

struct Container {
    REmitterBlueprintCurve author;
    SEfxCurve active;
    gpg::RType *type,*vector,*element;
    void *obj,*data;
    const gpg::RIndexed* index;
    bool raw;
    explicit Container(unsigned mode) : raw(mode<2) {
        vector=raw ? points : keys;
        type=raw ? runtime : keys;
        element=raw ? gpg::RTYPE_Of<gpg::Vector3>() : gpg::RTYPE_Of<REmitterCurveKey>();
        data=raw ? static_cast<void*>(static_cast<Points*>(&active.mKeys)) : static_cast<void*>(&author.mKeys);
        obj=raw ? static_cast<void*>(&active) : data;
        index=vector->IsIndexed();
        Resize(5); Resize(3);
    }
    void Resize(unsigned count) {
        index->SetCount(data,count);
        Check(unsigned(index->GetCount(data))==count);
    }
    void* At(unsigned i) {
        auto ref=index->SubscriptIndex(data,int(i));
        Check(ref.mType==element);
        return ref.mObj;
    }
    void Fill(const Batch& b) {
        active.mMinimum={b.bounds[0],b.bounds[1]};
        active.mMaximum={b.bounds[2],b.bounds[3]};
        Resize(unsigned(b.keys.size()));
        for (unsigned i=0;i<b.keys.size();++i) {
            auto v=b.keys[i];
            if (raw) *static_cast<gpg::Vector3*>(At(i))={v.x,v.y,v.z};
            else {
                auto& key=*static_cast<REmitterCurveKey*>(At(i));
                key.mX=v.x; key.mY=v.y; key.mZ=v.z;
            }
        }
    }
    void Print() {
        if (raw) {
            floats::Print(active.mMinimum);
            floats::Print(active.mMaximum);
            for (auto v:active.mKeys) floats::Print(v);
        } else {
            const auto copy=author.mKeys;
            Keys assigned;
            assigned=copy;
            assigned.reserve(40);
            REmitterCurveKey fill;
            fill.mX=2;
            fill.mZ=-1;
            assigned.insert(assigned.begin(),2,fill);
            assigned.insert(assigned.end()-1,3,fill);
            for (const auto& v:assigned) floats::Print(Vector{v.mX,v.mY,v.mZ});
            assigned=copy;
            Check(assigned.size()==copy.size());
        }
    }
};
void Save(FILE* f,const Batch& b,unsigned mode) {
    Container c(mode);
    c.Fill(b);
    Lexical(c.vector,c.data);
    gpg::BinaryWriteArchive out(std::shared_ptr<FILE>(f,[](FILE*){}));
    if (mode&1) c.type->mSerSave(&out,c.obj,0,nullptr);
    else out.Write(c.type,c.obj,nullptr);
}
void Read(FILE* f,unsigned mode) {
    Container c(mode);
    gpg::BinaryReadArchive in(std::shared_ptr<FILE>(f,[](FILE*){}));
    if (mode&1) c.type->mSerLoad(&in,c.obj,0,nullptr);
    else in.Read(c.type,c.obj,nullptr);
    c.Print();
}
void Finish() {}
}
int main(int argc,char** argv) { return curveinfo::Run(argc,argv,"curveinfo64.tmp"); }
