#include "AiMarker.h"
#include "LuaDiagnostic.h"
#include "SerializedEnum.h"
#include "Sim.h"
#include "SimVectorCount.h"
#include "../gpg/FloatMath.h"
#include "gpg/Sort.h"
#include <stdexcept>
#include <utility>

namespace Moho {
namespace {
// The original marker copies load and store all three coordinates with x87.
gpg::Vector3 CopyPosition(const gpg::Vector3& p) {
    return {gpg::LoadX87(p.x),gpg::LoadX87(p.y),gpg::LoadX87(p.z)};
}
} // namespace

AiMarker::AiMarker(const gpg::Vector3& p,std::string name)
    : mPosition(p),mName(std::move(name)) {}
AiMarker::AiMarker(const AiMarker& other) : AiMarker(CopyPosition(other.mPosition),other.mName) {}
AiMarker& AiMarker::operator=(const AiMarker& other) {
    mPosition=CopyPosition(other.mPosition);
    mName=other.mName;
    return *this;
}

void MARKER_RegisterReflection() {
    static constexpr gpg::REnumValue entries[]={
        {MARKERTYPE_BaseMarker,"MARKERTYPE_BaseMarker"},
        {MARKERTYPE_DefensivePoint,"MARKERTYPE_DefensivePoint"},
        {MARKERTYPE_ExpansionMarker,"MARKERTYPE_ExpansionMarker"},
        {MARKERTYPE_RallyPoint,"MARKERTYPE_RallyPoint"},
        {MARKERTYPE_NavalArea,"MARKERTYPE_NavalArea"},
        {MARKERTYPE_NavalRallyPoint,"MARKERTYPE_NavalRallyPoint"},
        {MARKERTYPE_MassMarker,"MARKERTYPE_MassMarker"},
        {MARKERTYPE_ExpansionArea,"MARKERTYPE_ExpansionArea"},
        {MARKERTYPE_WaterMarker,"MARKERTYPE_WaterMarker"},
        {MARKERTYPE_PathNode,"MARKERTYPE_PathNode"},
        {MARKERTYPE_All,"MARKERTYPE_All"}
    };
    static detail::SerializedEnumInfo type(typeid(EMarkerType),"EMarkerType",
        ".?AW4EMarkerType@Moho@@","MARKERTYPE_",entries,sizeof(entries)/sizeof(*entries));
}

AiMarkerUtility::AiMarkerUtility(Sim* sim) : mSim(sim) {
    for (int i=0;i<=MARKERTYPE_All;++i) mMarkers[EMarkerType(i)]={};
}

EMarkerType AiMarkerUtility::Parse(const char* key) const {
    if (!mSim || !mSim->mLua) throw std::logic_error("marker name requires a simulation Lua state");
    EMarkerType type{};
    LuaSetEnum(mSim->mLua,gpg::REF_MakeDynamic(&type),key);
    return type;
}
namespace {
void ReserveMarker(AiMarkerUtility::List& list) {                             // 0x9157b0
    if (list.size()==list.capacity())
        list.reserve(SimVectorAppendCapacity<gpg::VectorSlotBytes<AiMarker>>(list.size()));
}
} // namespace

void AiMarkerUtility::Add(EMarkerType kind,const gpg::Vector3& position,const char* name) {
    auto it=mMarkers.find(kind);
    if (it==mMarkers.end()) return;
    AiMarker marker{position,name};
    ReserveMarker(it->second);
    it->second.push_back(marker);
}
void AiMarkerUtility::Add(const char* key,const gpg::Vector3& position,const char* name) {
    Add(Parse(key),position,name);
}

AiMarkerUtility::List AiMarkerUtility::Markers(EMarkerType kind) const {
    auto it=mMarkers.find(kind);
    return it!=mMarkers.end() ? it->second:List{};
}
void AiMarkerUtility::Append(EMarkerType kind,List& out) const {
    auto it=mMarkers.find(kind);
    if (it==mMarkers.end()) return;
    const auto n=it->second.size();
    for (std::size_t i=0;i<n;++i) {
        ReserveMarker(out);
        out.push_back(it->second[i]);
    }
}

namespace {
float DistanceSquared(const AiMarker& marker,const gpg::Vector3& point) {
    float dx=marker.mPosition.x-point.x,dz=marker.mPosition.z-point.z;
    return dz*dz+dx*dx;
}
void ByDistance(AiMarkerUtility::List& markers,const gpg::Vector3& point) {
    // The original sorts a copy even to find one marker. Equal distances
    // can change order when the range is partitioned above 32 elements.
    gpg::Sort(markers.begin(),markers.end(),[&](const AiMarker& a,const AiMarker& b) {
        return DistanceSquared(a,point)<DistanceSquared(b,point);
    });
}
} // namespace

gpg::Vector3 AiMarkerUtility::Nearest(EMarkerType kind,const gpg::Vector3& point) const {
    auto values=Markers(kind);
    ByDistance(values,point);
    return values.empty() ? gpg::Vector3{}:values.front().mPosition;
}
gpg::Vector3 AiMarkerUtility::Nearest(const char* key,const gpg::Vector3& point) const {
    return Nearest(Parse(key),point);
}
AiMarkerUtility::List AiMarkerUtility::Within(EMarkerType kind,const gpg::Vector3& point,float radius) const {
    auto values=Markers(kind);
    ByDistance(values,point);
    List result;
    for (auto& entry:values)
        if (DistanceSquared(entry,point)<radius*radius) {
            ReserveMarker(result);
            result.push_back(entry);
        }
    return result;
}
} // namespace Moho
