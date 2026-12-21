#include "BuilderSites.h"
#include "gpg/Str.h"
#include <limits>

namespace Moho {
namespace {
using namespace gpg;

unsigned Key(SOCellPos cell) {
    return unsigned(int(cell.x)*10000+int(cell.z));
}

class BuilderSiteMapType final : public RType {
    static void Load(ReadArchive* a,void* p,int,RRef* owner) {                 // 0x65b480
        auto& entries=*static_cast<BuilderSiteMap*>(p);
        unsigned count;
        a->ReadUInt(&count);
        entries.clear();
        for (unsigned i=0;i<count;++i) {
            unsigned key;
            a->ReadUInt(&key);
            const auto* ptr=a->ReadPointer(owner);
            const RUnitBlueprint* bp=nullptr;
            if (ptr->mObj) {
                auto ref=REF_UpcastStatic({ptr->mObj,ptr->mType},RTYPE_Of<RUnitBlueprint>());
                bp=static_cast<RUnitBlueprint*>(ref.mObj);
            }
            entries.emplace(key,bp);
        }
    }
    static void Save(WriteArchive* a,void* p,int,RRef* owner) {                // 0x65b560
        auto& entries=*static_cast<const BuilderSiteMap*>(p);
        a->WriteUInt(unsigned(entries.size()));
        for (auto [key,bp]:entries) {
            a->WriteUInt(key);
            a->WritePointer(REF_MakeDynamic(const_cast<RUnitBlueprint*>(bp)),kTrackUnowned,owner);
        }
    }
public:
    BuilderSiteMapType() {                                                     // 0x65d820
        RTYPE_Register(&typeid(BuilderSiteMap),this,
            ".?AV?$map@IPBVRUnitBlueprint@Moho@@U?$less@I@std@@"
            "V?$allocator@U?$pair@$$CBIPBVRUnitBlueprint@Moho@@@std@@@4@@std@@");
    }
    const char* GetName() const override {                                    // 0x65a820
        static const auto name=STR_Printf("map<%s,%s>",RTYPE_Of<unsigned>()->GetName(),
                                           RPointerType<RUnitBlueprint>::Get()->GetName());
        return name.c_str();
    }
    void Init() override {                                                     // 0x65a8d0
        mSize=sizeof(BuilderSiteMap);
        mVersion=1;
        mSerLoad=Load;
        mSerSave=Save;
    }
    std::string GetLexical(const RRef& ref) const override {                   // 0x65a8f0
        return STR_Printf("%s, size=%d",RType::GetLexical(ref).c_str(),
                          int(static_cast<const BuilderSiteMap*>(ref.mObj)->size()));
    }
};
} // namespace

void BUILDER_RegisterSites() {
    UNIT_RegisterBlueprintReflection();
    static BuilderSiteMapType type;
}

void BuilderSites::Set(SOCellPos cell,const RUnitBlueprint* blueprint) {
    mEntries[Key(cell)]=blueprint;
}

void BuilderSites::Remove(SOCellPos cell) {
    auto it=mEntries.find(Key(cell));
    if (it!=mEntries.end()) mEntries.erase(it);
}

const RUnitBlueprint* BuilderSites::Nearest(SOCellPos& result,const BuildOccupancy& occupancy,
                                             const gpg::Vector3& position) const {
    result={0,0};
    const RUnitBlueprint* selected=nullptr;
    float best=std::numeric_limits<float>::infinity();                         // 0x106dab0
    for (auto [key,bp]:mEntries) {
        if (!bp) continue;
        const SOCellPos cell{std::int16_t(key/10000),std::int16_t(key%10000)};
        const auto& footprint=bp->mFootprint;
        const auto center=footprint.Center(occupancy.map,cell);
        const float x=center.x-position.x,y=center.y-position.y,z=center.z-position.z;
        const float distance=(z*z+y*y)+x*x;
        if (distance<best && occupancy.Layers(cell,footprint)) {
            result=cell;
            selected=bp;
            best=distance;
        }
    }
    return selected;
}
} // namespace Moho
