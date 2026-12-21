#include "Economy.h"
#include "BlueprintType.h"
#include "SerializedEnum.h"
#include "../gpg/FloatMath.h"

namespace Moho {
namespace {
using namespace gpg;

void LoadValue(ReadArchive* a,void* obj,int,RRef*) {                           // 0x6239b0
    auto& v=*static_cast<SEconValue*>(obj);
    a->ReadFloat(&v.mEnergy);
    a->ReadFloat(&v.mMass);
    a->ReadFloat(&v.mResearch);
}
void SaveValue(WriteArchive* a,void* obj,int,RRef*) {                          // 0x6239f0
    auto& v=*static_cast<SEconValue*>(obj);
    a->WriteFloat(LoadX87(v.mEnergy));
    a->WriteFloat(LoadX87(v.mMass));
    a->WriteFloat(LoadX87(v.mResearch));
}

// 0x623bf0/0x623ed0 and 0x623c00/0x624010. The stream visits the five
// SEconValue objects before the three counters at the start of the record.
void LoadTotals(ReadArchive* a,void* obj,int,RRef*) {
    auto& totals=*static_cast<SEconTotals*>(obj);
    for (auto& value:totals.mValues) {
        RRef owner{};
        a->Read(RTYPE_Of<SEconValue>(),&value,&owner);
    }
    for (auto& total:totals.mTotals) a->ReadUInt64(&total);
}
void SaveTotals(WriteArchive* a,void* obj,int,RRef*) {
    auto& totals=*static_cast<SEconTotals*>(obj);
    for (auto& value:totals.mValues) {
        RRef owner{};
        a->Write(RTYPE_Of<SEconValue>(),&value,&owner);
    }
    for (auto total:totals.mTotals) a->WriteUInt64(total);
}
} // namespace

void ECON_RegisterReflection() {
    // 0x623610..0x623820, 0x623cf0 and 0x623de0..0x623e20
    static constexpr REnumValue resources[]={
        {ECON_ENERGY,"ECON_ENERGY"},{ECON_MASS,"ECON_MASS"},{ECON_RESEARCH,"ECON_RESEARCH"}};
    detail::RegisterSerializedEnum<EEconResource>("EEconResource",".?AW4EEconResource@Moho@@",
                                                  "ECON_",resources);

    static BlueprintType<SEconValue> value("SEconValue",".?AUSEconValue@Moho@@",nullptr);
    static SerSaveLoadHelper<SEconValue> valueSerializer(LoadValue,SaveValue);   // 0x623d50
    static BlueprintType<SEconTotals> totals("SEconTotals",".?AUSEconTotals@Moho@@",nullptr);
    static SerSaveLoadHelper<SEconTotals> totalSerializer(LoadTotals,SaveTotals);// 0x623db0

    // 0x6241a0..0x624710. There is no primitive serializer on this enum.
    static constexpr REnumValue flags[]={
        {RECON_None,"RECON_None"},{RECON_Radar,"RECON_Radar"},{RECON_Sonar,"RECON_Sonar"},
        {RECON_Omni,"RECON_Omni"},{RECON_LOSNow,"RECON_LOSNow"},{RECON_LOSEver,"RECON_LOSEver"},
        {RECON_KnownFake,"RECON_KnownFake"},{RECON_MaybeDead,"RECON_MaybeDead"},
        {RECON_Exposed,"RECON_Exposed"},{RECON_AnyPing,"RECON_AnyPing"},
        {RECON_RadarSonar,"RECON_RadarSonar"},{RECON_AnySense,"RECON_AnySense"}};
    static detail::SerializedEnumInfo recon(typeid(EReconFlags),"EReconFlags",".?AW4EReconFlags@Moho@@",
                                             "RECON_",flags,sizeof(flags)/sizeof(*flags));
}
} // namespace Moho
