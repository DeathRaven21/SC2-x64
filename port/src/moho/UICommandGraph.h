#pragma once
#include "UserWorldView.h"
#include "GraphTable.h"
#include "CountedObject.h"
#include "GraphLines.h"
#include "WaypointStyle.h"
#include "gpg/fastvector.h"

namespace Moho {
class SpatialTree;
class CD3DFont;
struct CommandTextures;
struct CommandGhostResources;
namespace draw { struct CommandGraphTarget; struct Camera; struct Point2; class MeshInstance; }

struct CommandWaypointParams {
    int curveSegments=20;
    float curveSmoothness=50,pathSmoothness=2,maxTextLOD=80;
    int maxNodeUnits=1;
    float minSize=7,maxSize=100,lineScale=1,clickScale=1;
};
struct CommandEdge;

// An editable waypoint in the player command graph. The simulation can
// retire a command while its pointer is still captured by the UI.
struct CommandWaypoint {
    unsigned id=~0u;
    ScopedWeakPtr<UserCommand> command;
    gpg::Vector3 position{};
    float weight=0;
    bool dragging=false,terminal=false,valid=true;
    std::shared_ptr<draw::MeshInstance> ghost;
    gpg::Vector3 tangent{},source{};
    float size=0;
    unsigned arrival=0;
    gpg::fastvector_n<CommandEdge*,1> incoming,outgoing;
    unsigned BuildTicks(UserOrderContext&) const;                               // 0xa26950
    void Estimate(UserOrderContext&,unsigned tick);                             // 0xa26d40
    bool Selected(UserOrderContext&) const;                                    // 0xa28030
    gpg::Vector3 Position() const { return position*(1.f/weight); }             // 0xa23be0
};

struct CommandEdge {
    int count=0;
    float width=0;
    CommandWaypoint *source=nullptr,*dest=nullptr;
    float output=0,input=0;
    bool highlighted=false;
    unsigned TravelTicks(const UserEntityMap&) const;                         // 0xa266a0
};

class UICommandGraph {
public:
    UICommandGraph(UserOrderContext&,UserWorldView&,WorldOrderServices&);
    ~UICommandGraph();
    UICommandGraph(const UICommandGraph&)=delete;
    UICommandGraph& operator=(const UICommandGraph&)=delete;
    void Initialize(const CommandTextures&,unsigned tick,unsigned hoveredId=~0u,
                    CommandGhostResources* resources=nullptr);                // 0xa23db0
    void Invalidate() { mDirty=true; }                                         // 0xa8c140
    bool Dirty() const { return mDirty; }
    void Update(unsigned tick,unsigned hoveredId=~0u,CommandGhostResources* resources=nullptr); // 0xa28d40
    void Draw(draw::CommandGraphTarget&,const draw::Camera&,int animationTick,float fraction,
              unsigned currentTick,unsigned hoveredId);                       // 0xa28ea0
    void Show(bool);                                                            // 0xa23c60
    bool Visible() const { return mVisible; }
    void LoadStyles(const CommandTextures&);
    void ReadWaypointParams();                                                  // 0xa24730
    const CommandWaypointParams& Params() const { return mParams; }
    unsigned Pick(const draw::Camera&,draw::Point2) const;                     // 0xa29390
    void Collect(unsigned hoveredId=~0u);                                      // 0xa260d0
    void Layout();                                                            // 0xa265f0
    const auto& Lines() const { return mLines; }
    const auto& Styles() const { return mStyles; }
    const auto& Waypoints() const { return mWaypoints; }
    const CommandWaypoint* FindOrigin(UserCommand&) const;
    CommandWaypoint& Track(UserCommand&);                                      // 0xa29c90
    CommandWaypoint* Find(UserCommand&);
    void Move(unsigned id,const gpg::Vector3&,bool finish);                   // 0xa29640
    void Cancel(unsigned id);                                                  // 0xa29ba0
    const SpatialTree* scene=nullptr;
private:
    void ClearEdges();                                                         // 0xa25990
    void AddQueue(UserUnit&,UserCommandQueue*,unsigned hoveredId);             // 0xa25ae0
    void Connect(CommandWaypoint&,CommandWaypoint&,bool highlighted);           // 0xa262f0
    float LineWidth(int count);
    void Retarget(UserCommand&,UserEntity&,gpg::Vector3);
    UserOrderContext& mOrders;
    UserWorldView& mView;
    WorldOrderServices& mServices;
    GraphTable<UserCommand*,CommandWaypoint> mWaypoints,mOrigins;
    GraphTable<std::pair<CommandWaypoint*,CommandWaypoint*>,CommandEdge> mEdges;
    GraphTable<int,float> mWidths;
    CommandStyles mStyles;
    GraphLines mLines;
    CommandWaypointParams mParams;
    friend class UserWorldInput;
    bool mVisible=false,mDirty=true;
    CountedPtr<CD3DFont> mFont;
};
} // namespace Moho
