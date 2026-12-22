#pragma once
#include "Broadcaster.h"
#include "SimConsoleCommands.h"
#include "UserUnit.h"
#include "gpg/Rect.h"

namespace Moho {
struct SSTIArmyVariableData;
struct PathGrids;
struct UserArmyContext;
class RRuleGameRules;

UserSelection SelectedUserUnits(SimConsoleContext&);                          // 0xa8c2a0

struct UserSelectionChange {
    const UserSelection &previous,&current,&added,&removed;
};

class UserOrderContext {
public:
    using Units=std::vector<UserUnit*>;
    UserOrderContext(CSimDriver& driver,UserCommandDB& commands,SimConsoleContext& view)
        : driver(driver),commands(commands),view(view) {}
    void Issue(const Units&,SUnitCommand,bool clear,bool immediate);            // 0xaa0d90
    void Issue(UserSelection&,const SUnitCommand&,bool clear,bool immediate);   // 0xaa1290

    void IssueFactory(const Units&,SUnitCommand,bool clear);                   // 0xaa13f0
    void IssueFactory(const UserSelection&,const SUnitCommand&,bool clear);     // 0xaa17d0
    void NotifyIssued(const UserSelection&,const SUnitCommand&,bool clear);    // 0xa3d520
    void IncreaseCount(UserCommand&,int);                                     // 0xaa1a30
    void DecreaseCount(UserCommand&,int);                                     // 0xaa1a60
    void SetTarget(UserCommand&,const UserCommandTarget&);                      // 0xaa1a90
    void SetType(UserCommand&,EUnitCommandType);                              // 0xaa1ee0
    void SetCells(UserCommand&,const gpg::fastvector<SOCellPos>&,gpg::Vector3);// 0xaa1f10
    void Remove(UserCommand*,UserUnit*);                                      // 0xaa1f50
    void RemoveLast(const Units&);                                            // 0xaa1fa0
    void RemoveLast(const UserSelection&);                                    // 0xaa2040

    void SetWorldCursor(gpg::Vector3 position,UserEntity* target,gpg::Vector3 screen={}) {
        view.cursor=position;
        view.pointerX=screen.x;
        view.pointerY=screen.y;
        cursorTarget.Set(target);
    }
    UserSelection Selected();                                                  // 0xa8c2a0
    void Select(const UserSelection&,bool endMode=true);                       // 0xa8c3f0
    void RefreshSelection();                                                  // 0xa89da0
    UserUnit* SelectableUnit(UserUnit&) const;
    void SetBuilders(const UserSelection&);                                    // 0xa8c890
    void SetHighlighted(const UserSelection&);                                 // 0xa8c8d0

    CSimDriver& driver;
    UserCommandDB& commands;
    SimConsoleContext& view;
    UserEntityMap entities;
    std::vector<const SSTIArmyVariableData*> armies;
    const gpg::Rect2i* playable=nullptr;
    RRuleGameRules* rules=nullptr;
    std::function<void(const Units&,const SUnitCommand&,bool)> onIssued;
    std::weak_ptr<bool> refresh;
    Broadcaster<const UserSelectionChange&> selectionChanged;
    std::function<bool(bool)> allowEndMode;
    std::function<void()> endCommandMode;
    unsigned selectionCount=0;                                                // +0x4f0
    const PathGrids* paths=nullptr;                                           // local session path grids
    UserArmyContext* player=nullptr;                                         // borrowed user armies and local client
    ScopedWeakPtr<UserEntity> cursorTarget;                                   // user view +0x51c
    UserSelection builders,highlighted;                                       // +0x4d8,+0x4e4
private:
    void NotifyIssued(const Units&,const SUnitCommand&,bool clear);
    bool InBounds(gpg::Vector3) const;
    bool InBounds(const SSTITarget&,bool factory) const;
    void Submit(const Units&,SUnitCommand&,bool clear,bool immediate,bool factory);
};
} // namespace Moho
