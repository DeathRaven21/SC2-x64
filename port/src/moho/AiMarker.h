#pragma once
#include "gpg/Geometry.h"
#include "gpg/VectorSlot.h"
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace gpg { class BdfIO; class RType; struct RRef; }
namespace Moho {
class Sim;
struct SimInitialProp;
class CInfluenceMap;
enum EThreatType : int;

enum EMarkerType : int {
    MARKERTYPE_BaseMarker,MARKERTYPE_DefensivePoint,MARKERTYPE_ExpansionMarker,
    MARKERTYPE_RallyPoint,MARKERTYPE_NavalArea,MARKERTYPE_NavalRallyPoint,
    MARKERTYPE_MassMarker,MARKERTYPE_ExpansionArea,MARKERTYPE_WaterMarker,
    MARKERTYPE_PathNode,MARKERTYPE_All
};

struct AiMarker {
    AiMarker()=default;
    AiMarker(const gpg::Vector3&,std::string);
    AiMarker(const AiMarker&);                                               // 0x91ba30
    AiMarker& operator=(const AiMarker&);                                     // 0x91ab90
    gpg::Vector3 mPosition{};
    std::string mName;
};

struct STreeNode {
    gpg::RType* GetClass() const;                                            // 0x62ad20
    gpg::RRef GetDerivedObjectRef();                                         // 0x62ad40
    STreeNode()=default;
    STreeNode(const STreeNode&);                                              // 0x634900
    STreeNode& operator=(const STreeNode&)=default;
    std::string mName;
    gpg::Vector3 mPosition{};                                                // +0x20
    std::vector<std::string> mAdjacent;                                      // +0x2c
    float mValue3C=0;
    // Simulation graph queries leave their scratch values in the nodes.
    mutable const STreeNode* mPrevious=nullptr;                              // +0x40
    mutable float mValue44=0,mValue48=0;
    mutable bool mFlag4C=false;
};

struct SGraphTree {
    gpg::RType* GetClass() const;                                            // 0x62ad80
    gpg::RRef GetDerivedObjectRef();                                         // 0x62ada0
    std::map<std::string,STreeNode> mNodes;
    std::string mName;
};

class AiMarkerUtility {
public:
    using List=std::vector<AiMarker>;
    explicit AiMarkerUtility(Sim* sim=nullptr);
    static void RegisterArchive();
    gpg::RType* GetClass() const;                                            // 0x911db0
    gpg::RRef GetDerivedObjectRef();                                         // 0x911dd0
    static std::unique_ptr<AiMarkerUtility> Load(Sim&,const char* map,gpg::BdfIO* io=nullptr); // 0x9135e0
    static std::unique_ptr<AiMarkerUtility> Load(Sim&,const char* map,gpg::BdfIO* io,
                                                 std::vector<SimInitialProp>* props);
    void Add(EMarkerType,const gpg::Vector3&,const char* name);                // 0x913fc0
    void Add(const char*,const gpg::Vector3&,const char* name);                // 0x9140d0
    gpg::Vector3 Nearest(EMarkerType,const gpg::Vector3&) const;               // 0x914190
    gpg::Vector3 Nearest(const char*,const gpg::Vector3&) const;               // 0x914290
    List Within(EMarkerType,const gpg::Vector3&,float radius) const;           // 0x914350
    List Markers(EMarkerType) const;                                           // 0x914490
    void Append(EMarkerType,List&) const;                                      // 0x914510

    bool HasGraph(const std::string& graph) const;                            // 0x912e70
    std::string NearestNode(const std::string& graph,const gpg::Vector3& point) const; // 0x9126d0
    std::string NearestNodeToward(const std::string& graph,const gpg::Vector3& point,
                                  const gpg::Vector3& goal) const;             // 0x9127f0
    void FindPath(const std::string& graph,std::vector<gpg::Vector3>& path,float& distance,
                  const gpg::Vector3& from,const gpg::Vector3& to,
                  const CInfluenceMap* influence=nullptr) const;               // 0x9129c0
    void FindPath(const std::string& graph,std::vector<gpg::Vector3>& path,float& distance,
                  const std::string& from,const std::string& to,
                  const CInfluenceMap* influence,EThreatType type) const;      // 0x912a80

    void FindPath(const std::string& graph,std::vector<gpg::Vector3>& path,float& distance,
                  const std::string& from,const std::string& to,
                  const CInfluenceMap* influence,EThreatType type,float weight) const; // AirGraph weight override in 0x9036f0

    std::map<std::string,SGraphTree> mTrees;                                  // +0x18
    Sim* mSim;                                                                // +0x04
    std::map<int,List> mMarkers;                                              // +0x08
    float mGraphDistance=10.f;                                                 // +0x24, 0x911cc0
private:
    // Only the gameplay constructor seeds all eleven marker categories.
    struct ArchiveTag {};
    explicit AiMarkerUtility(ArchiveTag) : mSim(nullptr) {}                   // 0x911df0
    EMarkerType Parse(const char* key) const;
};
using ScenarioGraphs=AiMarkerUtility;

void MARKER_RegisterReflection();
} // namespace Moho

namespace gpg {
template<> inline constexpr std::size_t VectorSlotBytes<Moho::AiMarker> = 40; // 0x918150
} // namespace gpg
