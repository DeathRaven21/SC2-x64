#pragma once
#include "ArmyVariableData.h"
#include "ArmyResearch.h"
#include "IdPool.h"
#include "ResearchCommand.h"
#include "ScopedWeakPtr.h"
#include "WeakObject.h"
#include "UserCommand.h"
#include <deque>
#include <map>
#include <stdexcept>
#include <vector>

namespace Moho {
class UserArmy;
struct UserArmyContext;
class UserUnit;
class CSimDriver;
class IClientManager;

// The UI predicts research orders immediately and reconciles them with
// authoritative command snapshots after the submission beat arrives.
class UserResearchCommand : public WeakObject {
public:
    UserResearchCommand(const SSTIResearchCommandConstantData& data,bool pending,unsigned beat)
        : mConstant(data),mPending(pending),mBeat(beat) {}                      // 0xacf5b0
    static UserResearchCommand* FromWeakHead(WeakLink** head) {
        return head?static_cast<UserResearchCommand*>(reinterpret_cast<WeakObject*>(head)):nullptr;
    }
    struct Edit {
        enum Kind { AddArmy=0, RemoveArmy=3, Type=4 };
        Edit(unsigned beat,Kind kind):beat(beat),kind(kind) {}
        unsigned beat;
        Kind kind;
        std::map<const UserArmy*,ScopedWeakPtr<UserArmy>> armies;
        EResearchCommandType type=RESEARCHCOMMAND_None;
    };
    void EditArmy(unsigned beat,Edit::Kind,UserArmy&);                         // 0xacf800, 0xacf920
    EResearchCommandType Type() const;                                        // 0xacf740

    unsigned Word8() const { return mVariable.mWord8; }                         // 0xacf7e0
    void Confirm() { mPending=false; }                                         // 0xacf7f0
    void Apply(const SSTIResearchCommandVariableData& data) { mVariable=data; }  // 0xacfae0

    SSTIResearchCommandConstantData mConstant;
    SSTIResearchCommandVariableData mVariable;
    bool mPending;
    unsigned mBeat;
    std::deque<Edit> mEdits;
};

class UserResearchCommandDB {
public:
    explicit UserResearchCommandDB(unsigned source):mSource(source) {}         // 0xad1920
    ResearchCmdId Allocate();                                                 // 0xad1bc0
    UserResearchCommand& Create(const SSTIResearchCommandConstantData&,bool pending,unsigned beat);
    UserResearchCommand* Find(ResearchCmdId);                                 // 0xad1c20
    void Remove(const std::vector<ResearchCmdId>&);                            // 0xad1c80
    void Advance(unsigned beat);                                              // 0xad1d50

    IdPool mIds;
    unsigned mSource;
    std::map<ResearchCmdId,UserResearchCommand> mCommands;
};

class UserResearchQueue {
public:
    using Link=ScopedWeakPtr<UserResearchCommand>;
    using Entries=gpg::managed_fastvector_n<Link,2>;
    explicit UserResearchQueue(UserArmy& owner):mOwner(owner) {}               // 0xad2c00
    void Apply(UserResearchCommandDB&,const std::vector<ResearchCmdId>&);      // 0xad2d10
    void Add(UserResearchCommand&,unsigned beat);                             // 0xad2e80
    void Clear(unsigned beat);                                                // 0xad2f00
    void Remove(UserResearchCommand&,unsigned beat);                          // 0xad2f80
    const Entries& Commands();                                                // 0xad3000
    UserResearchCommand* First();                                             // 0xad3300
    UserResearchCommand* Last();                                              // 0xad3340
    void Advance(unsigned beat);                                              // 0xad3370
    bool Contains(const UserResearchCommand*);                                 // 0xad3420
private:
    struct Edit {
        enum Kind { Append,Clear,Remove };
        unsigned beat;
        Kind kind;
        Link command;
    };
    UserArmy& mOwner;
    Entries mReceived;
    std::deque<Edit> mEdits;
    Entries mResult;
    bool mDirty=false;
    void Invalidate();
};

namespace detail {
inline void CheckUserResearchSize(std::size_t count) {
    if (count>=0x4444443) throw std::length_error("map/set<T> too long");      // 0xaa47b0
}
} // namespace detail

struct UserResearchState {
    unsigned flags=0,count=0;                                                 // +0x1c, +0x20
    std::vector<unsigned> costs;                                              // +0x28
    unsigned completed=0;                                                     // +0x24
    std::string name{};                                                       // +0x00
};

class UserArmy : public IArmy, public WeakObject {
public:
    UserArmy()=default;
    UserArmy(const UserArmyContext&,const SSTIArmyConstantData&);             // 0xaa2240
    ~UserArmy();                                                             // 0xaa24a0
    const UserArmyContext* Player() const { return mPlayer; }
    static UserArmy* FromWeakHead(WeakLink** head) {
        return head?static_cast<UserArmy*>(reinterpret_cast<WeakObject*>(head)):nullptr;
    }
    void InitializeResearch(const STIResearchDefinitions&);                     // 0xaa3500
    void ApplyResearch(const ResearchChanges&,const UserArmy* focus,
                       void (*changed)(unsigned)=nullptr);                     // 0xaa3840
    UserResearchState* FindResearch(unsigned id);                              // 0xaa39e0
    UserResearchQueue mResearchQueue{*this};                                   // +0x29c
    std::map<unsigned,UserResearchState> mResearch;                            // +0x2a0
    unsigned mResearchSpent=0;                                                // +0x2ac
    using QuickSelectList=std::vector<ScopedWeakPtr<UserUnit>>;
    void AddQuickSelect(UserUnit*);                                            // 0xaa3180
    void RemoveQuickSelect(UserUnit*);                                         // 0xaa32d0
    QuickSelectList GetQuickSelect() const;                                    // 0xaa3360
    void SetIdleEngineer(UserUnit&,bool);                                     // 0xaa3380,0xaa33a0
    void SetIdleFactory(UserUnit&,bool);                                      // 0xaa3480,0xaa34a0
    void SetIdleExperimental(UserUnit&,bool);                                 // 0xaa3400,0xaa3420
    UserSelection GetIdleEngineers();                                         // 0xaa33b0
    UserSelection GetIdleFactories();                                         // 0xaa34b0
    UserSelection GetIdleExperimentals();                                     // 0xaa3430
private:
    QuickSelectList mQuickSelect;                                            // +0x268
    UserSelection mIdleEngineers;                                             // +0x278
    UserSelection mIdleFactories;                                             // +0x284
    UserSelection mIdleExperimentals;                                         // +0x290
    const UserArmyContext* mPlayer=nullptr;                                   // +0x264, borrowed
};

struct UserArmyContext {
    explicit UserArmyContext(unsigned source):research(source) {}
    UserResearchCommandDB research;
    IClientManager* clients=nullptr;
    std::vector<UserArmy*> armies;
    UserArmy* Army(unsigned index) const {
        return index<armies.size()?armies[index]:nullptr;
    }
    void IssueResearch(CSimDriver&,unsigned army,SResearchCommand,bool clear); // 0xaa1930
};
} // namespace Moho
