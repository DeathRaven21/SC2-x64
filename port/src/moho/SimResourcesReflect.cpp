#include "SimResources.h"
#include "BlueprintType.h"
#include "SerializedEnum.h"
#include "gpg/RVectorType.h"

namespace Moho {
namespace {
using namespace gpg;

void LoadDeposit(ReadArchive* a,void* p,int,RRef*) {                            // 0x5e8800, 0x5eae10
    auto& v=*static_cast<ResourceDeposit*>(p);
    RRef area,type;
    a->Read(RTYPE_Of<Rect2i>(),&v.area,&area);
    a->Read(RTYPE_Of<EResourceType>(),&v.type,&type);
}
void SaveDeposit(WriteArchive* a,void* p,int,RRef*) {                          // 0x5e8810, 0x5eae90
    auto& v=*static_cast<ResourceDeposit*>(p);
    RRef area,type;
    a->Write(RTYPE_Of<Rect2i>(),&v.area,&area);
    a->Write(RTYPE_Of<EResourceType>(),&v.type,&type);
}
void LoadResources(ReadArchive* a,void* p,int,RRef*) {                          // 0x5e93c0
    RRef owner;
    a->Read(RTYPE_Of<IResources::List>(),&static_cast<CSimResources*>(p)->Deposits(),&owner);
}
void SaveResources(WriteArchive* a,void* p,int,RRef*) {                        // 0x5e9410, 0x5ebf80
    RRef owner;
    a->Write(RTYPE_Of<IResources::List>(),&static_cast<CSimResources*>(p)->Deposits(),&owner);
}
} // namespace

void SIMRESOURCES_RegisterReflection() {
    static constexpr REnumValue types[]={
        {RESTYPE_None,"RESTYPE_None"},{RESTYPE_Mass,"RESTYPE_Mass"},
        {RESTYPE_Hydrocarbon,"RESTYPE_Hydrocarbon"},{RESTYPE_Max,"RESTYPE_Max"}};
    detail::RegisterSerializedEnum<EResourceType>("EResourceType",".?AW4EResourceType@Moho@@",
                                                  "RESTYPE_",types);
    static BlueprintType<ResourceDeposit> deposit("ResourceDeposit",".?AUResourceDeposit@Moho@@",nullptr);
    static SerSaveLoadHelper<ResourceDeposit> depositSer(LoadDeposit,SaveDeposit);
    static BlueprintType<IResources> base("IResources",".?AVIResources@Moho@@",nullptr);
    static BlueprintType<ISimResources> sim("ISimResources",".?AVISimResources@Moho@@",
        [](BlueprintType<ISimResources>& t) { t.Base<IResources>(); });
    static BlueprintType<CSimResources> resources("CSimResources",".?AVCSimResources@Moho@@",
        [](BlueprintType<CSimResources>& t) { t.Defaults(); t.Base<ISimResources>(); });
    static SerSaveLoadHelper<CSimResources> serializer(LoadResources,SaveResources);
    RTYPE_RegisterVector<ResourceDeposit>(
        ".?AV?$vector@UResourceDeposit@Moho@@V?$allocator@UResourceDeposit@Moho@@@std@@@std@@");
}
} // namespace Moho
