#pragma once
#include "UserOrder.h"
#include "UnitEnums.h"
#include "UIAction.h"
#include "UserSound.h"

namespace Moho {
// The view, Lua VM and game map outlive the temporary order event.
class CommandLine;
class STIMap;
class IResources;
struct BuildSite;
struct BuildTemplate;
struct UserCommandMode;
struct SCoordsVec2;
struct SFootprint;
class SpatialTree;

bool UserFootprintClear(const STIMap&,const SpatialTree&,const SFootprint&,SOCellPos); // 0xab8290
// Each cursor snapshot owns its own weak link. The event retains the
// command under the cursor at press separately from its final command ID.
struct WorldCursor {
    bool valid=false;
    gpg::Vector3 position{};
    ScopedWeakPtr<UserEntity> target;
    unsigned hoveredCommand=~0u;
    gpg::Vector3 feedback{};                                                  // x,y screen coordinates
};

struct WorldOrderEvent : WorldCursor {
    enum Kind {
        None=EUIAT_None,Command=EUIAT_Command,Place=EUIAT_Build,Build=EUIAT_BuildAnchored,
        Select=EUIAT_Select,Edit=EUIAT_EditGraphDrag,End=6,Cancel=EUIAT_Cancel
    };
    WorldOrderEvent()=default;
    WorldOrderEvent(const WorldCursor& cursor,unsigned keys)
        : WorldCursor(cursor),kind(None),action(ERuleBPUnitCommandCaps(0)),modifiers(keys) {}
    Kind kind=Command;
    ERuleBPUnitCommandCaps action=RULEUCC_Invalid;
    REntityBlueprint* blueprint=nullptr;
    WorldCursor secondary;                                                    // +0x30
    unsigned modifiers=0;                                                     // +0x54
    unsigned commandId=~0u;                                                   // +0x58
    unsigned index=~0u;                                                       // +0x5c
};

struct WorldOrderServices {
    const STIMap* map=nullptr;
    const CommandLine* options=nullptr;
    const IResources* resources=nullptr;
    bool checkPlacement=false;                                               // user view +0x531
    bool waterChecks=false;
    std::function<UserOrderContext::Units(const gpg::AxisAlignedBox&,unsigned)> queryUnits;
    bool controller=false;
    bool hasWorldView=true;
    UserSelection cargo;                                                     // user view +0xfc
    UserSelection formationUnits;
    bool dragging=false;
    int anchorMode=2;
    gpg::Vector3 anchor{},extent{},direction{};
    int formationValue3C=-1;                                                     // +0x3c
    float distance=0.f;
    void ResetFormation();                                                     // 0xa36830
    void SetFormationDragging(UserSelection&,bool);                             // 0xa369d0
    enum class Composition { NoAir, AllAir, Mixed };
    static Composition FormationComposition(UserSelection&);                    // 0xa36910
    int formationId=-1;
    int formationCount=0;
    void CycleFormation();                                                    // 0xa36a30
    Quaternionf orientation{0,0,0,1};
    float scale=1;
    float spacing=.5f;
    std::function<void(const char*)> sound=[](const char* cue) {
        CUserSoundManagerImpl::Get().Play(cue);
    };
    std::function<void(gpg::Vector3,const char*,unsigned,float,bool)> message;
    lua_State* preferences=nullptr;                                           // optional separate user VM, 0x18ca654
    BuildTemplate* buildTemplate=nullptr;                                // borrowed from the active view
};

EUnitCommandType CommandForAction(ERuleBPUnitCommandCaps action);             // 0xa214e0

// Order processing for a user view. The caller owns the session, cursor
// and selected entities. Each temporary selection borrows their weak links.
class UserWorldView {
public:
    explicit UserWorldView(UserOrderContext& orders) : mOrders(orders) {}

    void Dispatch(const WorldOrderEvent&,WorldOrderServices&,bool replaceLast=false);

    WorldOrderEvent PrimaryEvent(const WorldCursor&,unsigned modifiers) const;   // 0xa1f730
    WorldOrderEvent SecondaryEvent(const WorldCursor&,unsigned modifiers) const; // 0xa1fc60
    WorldOrderEvent CancelEvent(const WorldCursor&,unsigned modifiers) const;    // 0xa1ff70
    WorldOrderEvent SelectionEvent(const WorldCursor&,unsigned modifiers) const; // 0xa212d0
    WorldOrderEvent ContextEvent(const WorldCursor&,unsigned modifiers,
                                 const WorldOrderServices&,bool controller) const; // 0xa1e870,0xa20090
    void StartControllerOrder(const WorldOrderServices&,const std::string& name,
                              bool holdGround);                                 // 0xc24230
    void DispatchPair(const WorldOrderEvent&,int,const WorldOrderEvent&,int,
                      WorldOrderServices&);                                   // 0xc22280

    bool WithinBuildRange(const STIMap&,const RUnitBlueprint&,SCoordsVec2) const; // 0xab8470
    bool CanBuild(const WorldOrderServices&,const RUnitBlueprint&,SCoordsVec2,
                  BuildSite&,const UserCommand* ignore=nullptr) const;       // 0xab8720

    bool CanBuildAtCell(const WorldOrderServices&,const RUnitBlueprint&,
                        SOCellPos,BuildSite&) const;                           // 0xab8ba0

    void SplitRally(const UserSelection&,UserSelection& rally,UserSelection& other) const;
    void SplitTransport(const UserSelection&,UserSelection& air,UserSelection& land) const;
    void SplitRebuilders(const UserSelection&,UserSelection& other,UserSelection& rebuilders) const;
    void SplitFireState(const UserSelection&,UserSelection& mobile,UserSelection& other) const;
    bool HasTeleportation(const UserSelection&) const;

    // The world cursor and the order point can differ while dragging.
    void FilterConnected(UserSelection&) const;                              // 0xc1db90
    bool CanMove();                                                         // 0xc28780
    void InvalidatePath() { mCacheValid=false; }

    bool CanAttack(const UserUnit&,const UserEntity* target,bool checkRange) const; // 0xab74b0
    UserSelection ValidAttackingUnits() const;                               // 0xa8c340
    bool HasAttacker(const UserEntity*) const;                                // 0xa1db50
    bool CanBoard(const UserEntity*) const;                                   // 0xa1dc30
    bool CanPickUp(const UserEntity*) const;                                  // 0xa1e170
    bool AllFactories() const;                                                // 0xa1e510
    bool OnlyTarget(const UserEntity*) const;                                 // 0xa1e640
    bool MatchesArmy(const UserEntity&) const;
    bool CanJoinAttack(unsigned commandId) const;                              // 0xc1d960
    UserCommand* OrderAt(const UserSelection&,gpg::Vector3 position,
                         const REntityBlueprint&) const;                      // 0xc1e200
    bool CanPatrol(const UserSelection&,UserCommand*) const;                  // 0xa1e6d0
    void ConvertToPatrol(const UserSelection&,UserCommand&);                  // 0xc1d360
    bool PatrolStart(const UserSelection&,gpg::Vector3& start,bool clear) const;
    bool FerryStart(const UserSelection&,gpg::Vector3& start) const;

    bool mCheckPath=false;                                                  // +0x8e1
private:
    friend class UserWorldInput;
    void ApplyMode(WorldOrderEvent&,const UserCommandMode&,bool primary,bool ping) const;
    WorldOrderEvent MakeEvent(const WorldCursor&,unsigned modifiers,bool primary) const;
    void Guard(UserSelection&,const WorldOrderEvent&,WorldOrderServices&,bool clear,UserEntity*);
    void Transport(UserSelection&,const WorldOrderEvent&,const WorldOrderServices&,bool clear,
                   UserEntity*);
    void CallTransport(UserSelection&,bool clear,UserEntity&);
    void Attack(UserSelection&,const WorldOrderEvent&,const WorldOrderServices&,bool clear,
                UserEntity*,bool replaceLast);
    void Move(UserSelection&,const WorldOrderEvent&,const WorldOrderServices&,bool clear);
    void Patrol(UserSelection&,const WorldOrderEvent&,const WorldOrderServices&,bool clear);
    void Ferry(UserSelection&,const WorldOrderEvent&,const WorldOrderServices&,bool clear);
    UserOrderContext& mOrders;
    SOCellPos mCachedCursor{};                                               // +0x8dc
    bool mCacheValid=false;
    bool mCachedResult=false;                                                // +0x8e0
};
} // namespace Moho
