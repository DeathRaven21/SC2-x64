#include "CollisionPrimitive.h"
#include "SerializedEnum.h"
#include <type_traits>

namespace Moho {
namespace {
template<class T>
struct PrimitiveTypeInfo final : gpg::RType {
    const char* mName;
    PrimitiveTypeInfo(const char* name,const char* descriptor) : mName(name) {   // 0x52fa80, 0x52fbb0, 0x530560
        gpg::RTYPE_Register(&typeid(T),this,descriptor);
    }
    const char* GetName() const override { return mName; }                      // 0x52faf0, 0x52fc30, 0x5305e0
    void Init() override {                                                      // 0x52fae0, 0x52fc10, 0x5305c0
        mSize=sizeof(T);
        if constexpr (!std::is_same_v<T,CColPrimitiveBase>) {                   // 0x531640, 0x5317b0
            auto* base=gpg::RTYPE_Of<CColPrimitiveBase>();
            AddBase({base->GetName(),base});
        }
        Finish();
    }
};
} // namespace

struct CollisionSerializer {
    template<class Shape>
    static void Save(gpg::WriteArchive* a,void* object,int,gpg::RRef*,gpg::SerSaveConstructResult* out) {
        auto* p=static_cast<CColPrimitive<Shape>*>(object);                      // 0x5301e0, 0x530d10
        const Shape* shape;
        if constexpr (std::is_same_v<Shape,gpg::Sphere>) shape=p->GetSphere(); // 0x530270
        else shape=p->GetBox();                                                 // 0x530db0
        gpg::RRef shapeOwner;
        a->Write(gpg::RTYPE_Of<Shape>(),const_cast<Shape*>(shape),&shapeOwner);
        gpg::RRef offsetOwner;
        auto offset=p->GetOffset();
        a->Write(gpg::RTYPE_Of<gpg::Vector3>(),&offset,&offsetOwner);
        out->mState=gpg::kTrackUnowned;
    }
    template<class Shape>
    static void Construct(gpg::ReadArchive* a,int,gpg::RRef*,gpg::SerConstructResult* out) {
        using Primitive=CColPrimitive<Shape>;                                  // 0x5303a0, 0x530ee0
        Shape shape;
        gpg::Vector3 offset;
        gpg::RRef shapeOwner,offsetOwner;
        a->Read(gpg::RTYPE_Of<Shape>(),&shape,&shapeOwner);
        a->Read(gpg::RTYPE_Of<gpg::Vector3>(),&offset,&offsetOwner);
        if constexpr (std::is_same_v<Shape,draw::Box3f>) shape=draw::LoadBox(shape);
        auto* p=new Primitive(typename Primitive::ArchiveTag{},shape,offset);
        out->SetUnowned(gpg::REF_MakeDynamic(p),0);                              // 0x531a00, 0x531bb0
    }
    template<class Shape>
    static void Delete(void* object) { delete static_cast<CColPrimitive<Shape>*>(object); }
    static void LoadFields(gpg::ReadArchive*,void*,int,gpg::RRef*) {}           // 0x5304b0, 0x531000
    static void SaveFields(gpg::WriteArchive*,void*,int,gpg::RRef*) {}          // 0x5304c0, 0x531010

    template<class Shape>
    static void Register(const char* name,const char* descriptor) {
        using T=CColPrimitive<Shape>;
        static PrimitiveTypeInfo<T> type(name,descriptor);
        static gpg::SerSaveConstructHelper<T> save(Save<Shape>);                // 0x531230, 0x5313e0
        static gpg::SerConstructHelper<T> load(Construct<Shape>,Delete<Shape>); // 0x531290, 0x531440
        static gpg::SerSaveLoadHelper<T> fields(LoadFields,SaveFields);          // 0x5312f0, 0x5314a0
    }
};

void COLLISION_RegisterReflection() {
    BOX_RegisterReflection();
    // 0x52f810..0x52fa20, 0x531570 and 0x531590
    static constexpr gpg::REnumValue shapes[]={
        {COLSHAPE_None,"COLSHAPE_None"},{COLSHAPE_Box,"COLSHAPE_Box"},{COLSHAPE_Sphere,"COLSHAPE_Sphere"}
    };
    detail::RegisterSerializedEnum<ECollisionShape>("ECollisionShape",".?AW4ECollisionShape@Moho@@",
                                                   "COLSHAPE_",shapes);
    static PrimitiveTypeInfo<CColPrimitiveBase> base("CColPrimitiveBase",".?AVCColPrimitiveBase@Moho@@");
    CollisionSerializer::Register<gpg::Sphere>("DColPrimSphere",".?AV?$CColPrimitive@V?$Sphere3@M@Wm3@@@Moho@@");
    CollisionSerializer::Register<draw::Box3f>("DColPrimBox",".?AV?$CColPrimitive@V?$Box3@M@Wm3@@@Moho@@");
}
} // namespace Moho
