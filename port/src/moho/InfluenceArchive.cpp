#include "InfluenceMap.h"
#include "BlueprintType.h"
#include "MathReflect.h"
#include "SimArmyReflect.h"
#include "UnitBlueprint.h"
#include "../gpg/FloatMath.h"
#include "gpg/RMapType.h"
#include "gpg/RVectorType.h"
#include <limits>
#include <stdexcept>

namespace Moho {
using namespace gpg;
namespace {
template<class T> void Field(ReadArchive& a,T& value) {
    RRef owner{};
    a.Read(RTYPE_Of<T>(),&value,&owner);
}
template<class T> void Field(WriteArchive& a,T& value) {
    RRef owner{};
    a.Write(RTYPE_Of<T>(),&value,&owner);
}

void Construct(ReadArchive*,int,RRef*,SerConstructResult* out) {               // 0x82f8b0, 0x82f8c0
    out->SetUnowned(REF_MakeDynamic(new CInfluenceMap),0);
}

template<class A> void Map(A* a,void* p,int,RRef*) {                           // 0x839170, 0x839230
    auto& map=*static_cast<CInfluenceMap*>(p);
    RRef army{};
    if constexpr (std::is_same_v<A,ReadArchive>) {
        ReadSimArmy(*a,map.mArmy,&army);
        a->ReadInt(&map.mCount);
        a->ReadInt(&map.mWidth);
        a->ReadInt(&map.mHeight);
        a->ReadInt(&map.mCellSize);
    } else {
        WriteSimArmy(*a,map.mArmy,&army);
        a->WriteInt(map.mCount);
        a->WriteInt(map.mWidth);
        a->WriteInt(map.mHeight);
        a->WriteInt(map.mCellSize);
    }
    Field(*a,map.mLocations);
    Field(*a,map.mCells);
    if constexpr (std::is_same_v<A,ReadArchive>) {
        // Queries address the vector by the stored dimensions and return
        // centers in signed world coordinates. Reject inconsistent saves.
        using Wide=std::int64_t;
        constexpr auto limit=std::numeric_limits<int>::max();
        if (map.mWidth<0 || map.mHeight<0 || map.mCellSize<0 ||
            Wide(map.mWidth)*map.mHeight!=map.mCount ||
            map.mCells.size()!=unsigned(map.mCount) ||
            (map.mCount && !map.mCellSize) ||
            Wide(map.mWidth)*map.mCellSize>limit || Wide(map.mHeight)*map.mCellSize>limit)
            throw std::runtime_error("invalid influence map dimensions");
    }
}

template<class A> void Entry(A* a,void* p,int,RRef*) {                         // 0x835d60, 0x835e60
    auto& v=*static_cast<InfluenceMapEntry*>(p);
    Field(*a,v.mId);
    RRef army{},bp{};
    if constexpr (std::is_same_v<A,ReadArchive>) ReadSimArmy(*a,v.mArmy,&army);
    else WriteSimArmy(*a,v.mArmy,&army);
    Field(*a,v.mPosition);
    if constexpr (std::is_same_v<A,ReadArchive>) {
        auto* info=a->ReadPointer(&bp);
        v.mBlueprint=info->mObj ? static_cast<RUnitBlueprint*>(
            REF_UpcastStatic({info->mObj,info->mType},RTYPE_Of<RUnitBlueprint>()).mObj) : nullptr;
        Field(*a,v.mLayer);
        a->ReadBool(&v.mIdentified);
        a->ReadFloat(&v.mScale);
        a->ReadInt(&v.mTicks);
    } else {
        a->WritePointer(REF_MakeDynamic(v.mBlueprint),kTrackUnowned,&bp);
        Field(*a,v.mLayer);
        a->WriteBool(v.mIdentified);
        a->WriteFloat(LoadX87(v.mScale));
        a->WriteInt(v.mTicks);
    }
}

template<class A> void Threat(A* a,void* p,int,RRef*) {                        // 0x835fa0, 0x836030
    for (auto& v:static_cast<SThreat*>(p)->mValues) {
        if constexpr (std::is_same_v<A,ReadArchive>) a->ReadShort(&v);
        else a->WriteShort(v);
    }
}
template<class A> void Decay(A* a,void* p,int,RRef*) {                         // 0x8360d0, 0x836160
    for (auto& v:static_cast<SDecay*>(p)->mValues) {
        if constexpr (std::is_same_v<A,ReadArchive>) a->ReadFloat(&v);
        else a->WriteFloat(LoadX87(v));
    }
}

template<class A> void Grid(A* a,void* p,int version,RRef*) {                  // 0x836210, 0x836390
    auto& grid=*static_cast<InfluenceGrid*>(p);
    Field(*a,grid.mEntries);
    Field(*a,grid.mObserved);
    if (version>0) {
        Field(*a,grid.mAssigned);
        Field(*a,grid.mDecay);
    } else {
        // Version zero carries two discarded aggregate scores. Reading
        // these into the temporary preserves the two live assignment lists.
        SThreat scratch{};
        Field(*a,scratch);
        Field(*a,scratch);
    }
}
} // namespace

void INFLUENCE_RegisterArchive() {
    ARMY_RegisterSim();
    STI_RegisterStates();
    SIM_RegisterEnums();
    MATH_RegisterReflection();
    UNIT_RegisterBlueprintReflection();
    static BlueprintType<CInfluenceMap> map("CInfluenceMap",".?AVCInfluenceMap@Moho@@",nullptr);
    static SerConstructHelper<CInfluenceMap> create(Construct,[](void* p) {
        delete static_cast<CInfluenceMap*>(p);                                // 0x835ce0
    });
    static SerSaveLoadHelper<CInfluenceMap> maps(Map<ReadArchive>,Map<WriteArchive>);
    static BlueprintType<InfluenceMapEntry> entry("InfluenceMapEntry",".?AUInfluenceMapEntry@Moho@@",nullptr);
    static SerSaveLoadHelper<InfluenceMapEntry> entries(Entry<ReadArchive>,Entry<WriteArchive>);
    static BlueprintType<SThreat> threat("SThreat",".?AUSThreat@Moho@@",nullptr);
    static SerSaveLoadHelper<SThreat> threats(Threat<ReadArchive>,Threat<WriteArchive>);
    static BlueprintType<SDecay> decay("SDecay",".?AUSDecay@Moho@@",nullptr);
    static SerSaveLoadHelper<SDecay> rates(Decay<ReadArchive>,Decay<WriteArchive>);
    static BlueprintType<InfluenceGrid> grid("InfluenceGrid",".?AUInfluenceGrid@Moho@@",
        [](auto& t) { t.mVersion=1; });
    static SerSaveLoadHelper<InfluenceGrid> grids(Grid<ReadArchive>,Grid<WriteArchive>);
    static RMapType<unsigned,int> locations(                                   // 0x837140
        ".?AV?$map@IHU?$less@I@std@@V?$allocator@U?$pair@$$CBIH@std@@@2@@std@@");
    RTYPE_RegisterVector<InfluenceGrid>(                                       // 0x8371a0
        ".?AV?$vector@UInfluenceGrid@Moho@@V?$allocator@UInfluenceGrid@Moho@@@std@@@std@@");
    static RMapType<unsigned,InfluenceMapEntry> contacts(                      // 0x837210
        ".?AV?$map@IUInfluenceMapEntry@Moho@@U?$less@I@std@@V?$allocator@U?$pair@"
        "$$CBIUInfluenceMapEntry@Moho@@@std@@@4@@std@@");
    RTYPE_RegisterVector<SThreat>(                                             // 0x837270
        ".?AV?$vector@USThreat@Moho@@V?$allocator@USThreat@Moho@@@std@@@std@@");
    RTYPE_RegisterVector<SDecay>(                                              // 0x8372e0
        ".?AV?$vector@USDecay@Moho@@V?$allocator@USDecay@Moho@@@std@@@std@@");
}
} // namespace Moho
