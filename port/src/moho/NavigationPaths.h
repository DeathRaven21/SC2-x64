#pragma once
#include "NavigationRoute.h"
#include <deque>

namespace Moho {
class NavigationPaths;
struct NavigationPathLayer;
struct NavigationWave;

class PlannedRoute final : public NavigationRoute {
public:
    void CheckBlockage(SOCellPos) override;                                   // 0xb4e210
    unsigned Id() const { return mId; }
    bool Aliased() const { return mAlias; }
private:
    friend class NavigationPaths;
    unsigned mId=0;
    NavigationPaths* mOwner=nullptr;
    bool mAlias=false;
};

// The simulation uses separate objects at +0x92c (routes and grids) and
// +0x930 (agents and groups). A route retains its source layers if the
// owning path service is cleared before the last agent releases it.
class NavigationPaths {
public:
    explicit NavigationPaths(NavigationGroupPlanner&);
    ~NavigationPaths();
    NavigationPaths(const NavigationPaths&)=delete;
    NavigationPaths& operator=(const NavigationPaths&)=delete;
    void Clear();                                                             // 0xb4bb30
    std::uint8_t* CreateCosts(EPathMoveType,unsigned w,unsigned h);             // 0xb4bd00
    std::uint8_t* CreateRegions(EPathMoveType,unsigned w,unsigned h);           // 0xb4c660
    const PathGrids& Grids() const { return mGrids; }
    void SetObstacles(PathObstacles* p) { mGrids.obstacles=p; }
    void SetPriorityEnabled(bool);                                            // 0xb4dd80
    bool ReuseEnabled() const { return mReuse; }                               // 0xb4ddf0
    bool PriorityEnabled() const { return mPriority; }
    void SetReuseEnabled(bool enabled) { mReuse=enabled; }                     // 0xb4dde0
    void InitializeSolvers();                                                 // 0xb4ba50
    void Update(unsigned tick);                                               // 0xb4d9c0
    unsigned ActiveCount() const { return mSlots.size()-mFreeSlots.size()-1; }
    bool HasSolver(unsigned id) const {                                       // 0xb4f910
        return id && id<mSlots.size() && mSlots[id].wave;
    }
    unsigned DirectionCount() const { return mDirectionCount; }
    std::shared_ptr<PlannedRoute> Create(EPathMoveType,SCoordsVec2,float,
                                         unsigned requested=0);               // 0xb4d880
    std::shared_ptr<NavigationRoute> Request(EPathMoveType,SOCellPos,
                                              SCoordsVec2,float);             // 0xb4dcd0
    void CollectUnused();
    bool Save(const char* name) const;                                        // 0xb4d050
    // The optional diagnostic grid must outlive the reconstructed routes.
    bool Load(const char* name,const PathGrid* fallback=nullptr);               // 0xb4d410
    PlannedRoute* FirstRoute() const {                                         // 0xb4d820
        return mOrder.empty()?nullptr:Route(mOrder.front());
    }
    const std::vector<unsigned>& Order() const { return mOrder; }
    PlannedRoute* Route(unsigned id) const;
private:
    NavigationGroupPlanner& mPlanner;
    bool mPriority=false,mReuse=true;
    PathGrids mGrids;
    using Layers=std::vector<std::shared_ptr<NavigationPathLayer>>;
    Layers mCosts,mRegions;
    std::vector<std::shared_ptr<PlannedRoute>> mRoutes;
    std::deque<unsigned> mFree;
    std::vector<unsigned> mOrder;
    unsigned AllocateId(unsigned);

    // Solver objects are reused in LIFO order. The separate small integer
    // slot IDs return to a FIFO queue, just like request handles.
    unsigned mDirectionCount=0;
    std::vector<std::unique_ptr<NavigationWave>> mWaves;
    std::vector<NavigationWave*> mIdle;
    // Slot zero anchors the live list. Reused IDs are appended in acquisition
    // order, which is also the order of solver records in a .paths dump.
    struct Slot {
        NavigationWave* wave=nullptr;
        unsigned next=0,prev=0;
    };
    std::vector<Slot> mSlots{1};
    std::deque<unsigned> mFreeSlots;
    bool InsertSolver(unsigned,NavigationWave*);                              // 0xb512b0
    void Acquire(NavigationRouteState&);                                      // 0xb4ce90
    void Release(NavigationRouteState&);                                      // 0xb4cfe0
    void Drop(PlannedRoute&);                                                 // 0xb4e120
    void PrepareDirections(NavigationRouteState&);                            // 0xb4cf20
    PlannedRoute* Reusable(PlannedRoute&);                                    // 0xb4cb40
    bool Begin(PlannedRoute&);                                                // 0xb4cd50
    void Advance(PlannedRoute&,int);                                          // 0xb4c7e0
    void Visit(unsigned tick,bool advance);
};
} // namespace Moho
