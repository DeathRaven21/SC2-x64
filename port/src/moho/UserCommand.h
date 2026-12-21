#pragma once
#include "IdPool.h"
#include "STICommand.h"
#include "ScopedWeakPtr.h"
#include "UserEntity.h"
#include <deque>
#include <map>
#include <vector>

namespace Moho {
// The user session looks up entities by ID but keeps the selection ordered
// by object address. The weak links expire independently of simulation IDs.
using UserEntityMap=std::map<unsigned,UserEntity*>;
using UserSelection=std::map<const UserEntity*,ScopedWeakPtr<UserEntity>>;

struct UserCommandTarget {
    ESTITargetType type=STITARGET_None;
    ScopedWeakPtr<UserEntity> entity;
    gpg::Vector3 position{};
    UserCommandTarget()=default;
    UserCommandTarget(const SSTITarget&,const UserEntityMap&);                 // 0xab4dd0
    UserCommandTarget(const UserCommandTarget&);                               // 0xaa6830
    SSTITarget ToSimulation() const;                                         // 0xab4e60
    gpg::Vector3 Position() const;                                           // 0xab4ef0
    UserEntity* Entity() const;                                              // 0xab4fd0
    UserCommandTarget& operator=(const UserCommandTarget&);                     // 0xaa6540
};

struct UserCommandEdit {
    enum Kind { Add,Increase,Decrease,Remove,Target,Type,Cells };
    UserCommandEdit(unsigned beat,Kind kind) : beat(beat),kind(kind) {}         // 0xaa64b0
    unsigned beat;
    Kind kind;
    UserSelection entities;
    int count=0;
    UserCommandTarget target;
    gpg::fastvector_n<SOCellPos,2> cells;
    EUnitCommandType type=UNITCOMMAND_None;
};

class UserCommand : public WeakObject {
public:
    UserCommand(const SSTICommandConstantData&,bool pending,unsigned beat);    // 0xaa65b0
    static UserCommand* FromWeakHead(WeakLink** head) {
        return head ? static_cast<UserCommand*>(reinterpret_cast<WeakObject*>(head)) : nullptr;
    }
    void AddUnit(unsigned beat,UserEntity&);                                   // 0xaa7030
    void RemoveUnit(unsigned beat,UserEntity&);                                // 0xaa7150
    void Increase(unsigned beat,int count);                                    // 0xaa7200
    void Decrease(unsigned beat,int count);                                    // 0xaa7270
    void SetTarget(unsigned beat,const UserCommandTarget&);                    // 0xaa72e0
    void SetType(unsigned beat,EUnitCommandType);                              // 0xaa7360
    void SetCells(unsigned beat,const gpg::fastvector<SOCellPos>&,gpg::Vector3);// 0xaa73d0
    UserCommandTarget Target(const UserEntityMap&) const;                      // 0xaa6780
    EUnitCommandType Type() const;                                             // 0xaa6880
    const gpg::fastvector<SOCellPos>& Cells() const;                          // 0xaa6920
    int Count() const;                                                         // 0xaa69c0
    bool Contains(const UserEntity&) const;                                    // 0xaa6b70
    const UserSelection& Members(const UserEntityMap&);                         // 0xaa6cc0

    void Apply(const SSTICommandVariableData&);                               // 0xaa7610

    unsigned mBeat;
    std::deque<UserCommandEdit> mEdits;
    UserSelection mMembers;
    SSTICommandVariableData mVariable;
    SSTICommandConstantData mConstant;
    bool mUnknownEC=false,mPending,mDirty=true;
private:
    void EditUnit(unsigned beat,UserCommandEdit::Kind,UserEntity&);
};

// The user keeps tentative commands and edits until the simulation reaches
// their submission beats. Authoritative records then replace predictions.
class UserCommandDB {
public:
    explicit UserCommandDB(unsigned source) : mSource(source) {}              // 0xaa8380
    unsigned AllocateId();                                                     // 0xaa8630
    UserCommand* Find(unsigned id);                                            // 0xaa8690
    UserCommand& Create(const SSTICommandConstantData&,bool pending,unsigned beat); // 0xaa8550
    void Remove(const std::vector<int>& ids);                                  // 0xaa86f0
    void Advance(unsigned beat);                                               // 0xaa87c0
    IdPool mIds;
    unsigned mSource;
    std::map<unsigned,UserCommand> mCommands;
};
} // namespace Moho
