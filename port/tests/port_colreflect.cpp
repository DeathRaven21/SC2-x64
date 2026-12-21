#include "colreflect_fixture.h"
#include "../src/moho/CollisionPrimitive.h"
#include "gpg/Archive.h"

namespace colreflect {
using namespace Moho;
using namespace gpg;
using Box=draw::Box3f;
static void Describe(RType* t,int size) {
    std::printf("%s %d %d %d%d%d%d%d",t->GetName(),t->mSize==size,t->mVersion,
        !!t->mSerSaveConstructArgs,!!t->mSerSave,!!t->mSerLoadConstruct,!!t->mSerLoad,!!t->mFuncs[2]);
    for (auto& base:t->mBases)
        std::printf(" %s.%s.%d",base.mType->GetName(),base.mName,base.mOffset);
    std::putchar('\n');
}
static void Init() {
    COLLISION_RegisterReflection();
    COLLISION_RegisterReflection();
    auto* shape=static_cast<REnumType*>(RTYPE_Of<ECollisionShape>());
    auto* base=RTYPE_Of<CColPrimitiveBase>();
    auto* sphere=RTYPE_Of<DColPrimSphere>();
    auto* box=RTYPE_Of<DColPrimBox>();
    Check(shape->IsEnumType()==shape);
    std::printf("%s",shape->mPrefix);
    for (auto& item:shape->mEnums) std::printf(" %d=%s",item.mValue,item.mName);
    std::putchar('\n');
    for (auto text:{"COLSHAPE_None","Box","sPhErE","COLSHAPE_Box|2","unknown"}) {
        int n=50;
        Print(unsigned(shape->SetLexical({&n,shape},text)));
        Print(n);
    }
    for (int phase=0;phase<2;++phase) {
        if (phase) SER_RunHelpers();
        Describe(shape,sizeof(ECollisionShape));
        Describe(base,sizeof(CColPrimitiveBase));
        Describe(sphere,sizeof(DColPrimSphere));
        Describe(box,sizeof(DColPrimBox));
    }
}

template<class Shape>
static void TestShape(Shape& data,Vector3 offset,U index) {
    using Primitive=CColPrimitive<Shape>;
    Primitive source(data,offset);
    RRef ref=REF_MakeDynamic(&source),null=REF_MakeDynamic<Primitive>(nullptr);
    auto* t=RTYPE_Of<Primitive>();
    Check(t && ref.mType==t && ref.mObj==&source && null.mType==t && !null.mObj);
    Check(REF_UpcastStatic(ref,RTYPE_Of<CColPrimitiveBase>()).mObj==&source);
    auto value=static_cast<ECollisionShape>(EnumValue(index)),loaded=COLSHAPE_None;
    U mode=(index/2)%4;
    auto f=std::shared_ptr<FILE>(file,[](FILE*){});
    {
        BinaryWriteArchive a(f);
        a.Write(RTYPE_Of<ECollisionShape>(),&value,nullptr);
        if (mode==0) {
            for (auto& r:{ref,null,ref}) a.WritePointer(r,kTrackUnowned,nullptr);
        } else if (mode==1) {
            SerSaveConstructResult result;
            t->mSerSaveConstructArgs(&a,&source,0,nullptr,&result);
            Check(result.mState==kTrackUnowned && result.mSaveFields);
            t->mSerSave(&a,&source,0,nullptr);
        } else a.Write(RTYPE_Of<Shape>(),&data,nullptr);
    }
    Trace(mode==1 && index%3==0);
    BinaryReadArchive a(f);
    a.Read(RTYPE_Of<ECollisionShape>(),&loaded,nullptr);
    Check(loaded==value);
    Print(loaded);
    Primitive* object=nullptr;
    if (mode==0) {
        auto* p=a.ReadPointer(nullptr);
        object=static_cast<Primitive*>(p->mObj);
        Check(object && p->mType==t && p->mState==kTrackUnowned);
        Check(!a.ReadPointer(nullptr)->mObj);
        Check(a.ReadPointer(nullptr)->mObj==object);
    } else if (mode==1) {
        SerConstructResult result;
        t->mSerLoadConstruct(&a,0,nullptr,&result);
        object=static_cast<Primitive*>(result.mObj);
        Check(object && result.mType==t && result.mState==kTrackUnowned && result.mLoadFields);
        t->mSerLoad(&a,object,0,nullptr);
    } else {
        Shape storage{};
        a.Read(RTYPE_Of<Shape>(),&storage,nullptr);
        Print(storage);
    }
    if (object) {
        if (auto* box=object->GetBox()) Print(*box);
        else Print(*object->GetSphere());
        Print(object->GetOffset());
        if (mode==1) RRef{object,t}.Delete();
    }
}

static void Test(primitives::Sample<Box> s,U index) {
    if (index&1) TestShape(s.box,s.velocity0,index);
    else TestShape(s.sphere,s.velocity0,index);
}
} // namespace colreflect

int main(int argc,char** argv) {
    colreflect::Init();
    return colreflect::Run<colreflect::Box>(argc,argv,colreflect::Test,"colreflect64.tmp");
}
