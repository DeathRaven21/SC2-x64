#include "UserCommand.h"
#include "BoundsReflect.h"
#include "../gpg/FloatMath.h"
#include <algorithm>

namespace Moho {
namespace {
UserEntity* Lookup(const UserEntityMap& entities,EntId id) {
    auto i=entities.find(id.value);
    return i==entities.end()?nullptr:i->second;
}

gpg::Vector3 Copy(gpg::Vector3 v) {
    return {gpg::LoadX87(v.x),gpg::LoadX87(v.y),gpg::LoadX87(v.z)};
}

bool Reached(unsigned at,unsigned beat) {
    return int(at-beat)<=0;
}
} // namespace

UserEntity* UserCommandTarget::Entity() const {
    return type==STITARGET_Entity?entity.Get():nullptr;
}

SSTITarget UserCommandTarget::ToSimulation() const {
    SSTITarget result{STITARGET_None,{0xf0000000u},{}};
    if (type==STITARGET_Entity) {
        result.mType=type;
        if (auto* e=Entity()) result.mEntity=e->mId;
    } else if (type==STITARGET_Position) {
        result.mType=type;
        result.mPosition=Copy(position);
    }
    return result;
}

gpg::Vector3 UserCommandTarget::Position() const {
    if (type==STITARGET_Position) return Copy(position);
    if (auto* e=Entity()) return Copy(e->mPosition);
    return InvalidVector3f();
}

UserCommandTarget::UserCommandTarget(const SSTITarget& target,const UserEntityMap& entities)
    : type(target.mType) {
    if (type==STITARGET_Entity) entity.Set(Lookup(entities,target.mEntity));
    else if (type==STITARGET_Position) position=Copy(target.mPosition);
}
UserCommandTarget::UserCommandTarget(const UserCommandTarget& t)
    : type(t.type),entity(t.entity),position(Copy(t.position)) {}
UserCommandTarget& UserCommandTarget::operator=(const UserCommandTarget& t) {
    type=t.type;
    entity=t.entity;
    position=Copy(t.position);
    return *this;
}

UserCommand::UserCommand(const SSTICommandConstantData& data,bool pending,unsigned beat)
    : mBeat(beat),mConstant(data),mPending(pending) {}

void UserCommand::EditUnit(unsigned beat,UserCommandEdit::Kind kind,UserEntity& unit) {
    if (mEdits.empty() || mEdits.back().beat!=beat || mEdits.back().kind!=kind)
        mEdits.emplace_back(beat,kind);
    mEdits.back().entities.try_emplace(&unit,&unit);
}
void UserCommand::AddUnit(unsigned beat,UserEntity& unit) {
    EditUnit(beat,UserCommandEdit::Add,unit);
}
void UserCommand::RemoveUnit(unsigned beat,UserEntity& unit) {
    EditUnit(beat,UserCommandEdit::Remove,unit);
}
void UserCommand::Increase(unsigned beat,int count) {
    mEdits.emplace_back(beat,UserCommandEdit::Increase).count=count;
}
void UserCommand::Decrease(unsigned beat,int count) {
    mEdits.emplace_back(beat,UserCommandEdit::Decrease).count=count;
}
void UserCommand::SetTarget(unsigned beat,const UserCommandTarget& v) {
    mEdits.emplace_back(beat,UserCommandEdit::Target).target=v;
}
void UserCommand::SetType(unsigned beat,EUnitCommandType type) {
    mEdits.emplace_back(beat,UserCommandEdit::Type).type=type;
}
void UserCommand::SetCells(unsigned beat,const gpg::fastvector<SOCellPos>& cells,gpg::Vector3 point) {
    // 0xaa73d0 records a target edit (kind 4). Although it stores the cells,
    // 0xaa6920 only overrides snapshot cells for a separate kind 6 edit.
    auto& edit=mEdits.emplace_back(beat,UserCommandEdit::Target);
    static_cast<gpg::fastvector<SOCellPos>&>(edit.cells)=cells;
    edit.target.type=STITARGET_Position;
    edit.target.position=Copy(point);
}

UserCommandTarget UserCommand::Target(const UserEntityMap& entities) const {
    for (auto i=mEdits.rbegin();i!=mEdits.rend();++i)
        if (i->kind==UserCommandEdit::Target) return i->target;
    return {mVariable.mTarget,entities};
}
EUnitCommandType UserCommand::Type() const {
    for (auto i=mEdits.rbegin();i!=mEdits.rend();++i)
        if (i->kind==UserCommandEdit::Type) return i->type;
    return mVariable.mType;
}
const gpg::fastvector<SOCellPos>& UserCommand::Cells() const {
    for (auto i=mEdits.rbegin();i!=mEdits.rend();++i)
        if (i->kind==UserCommandEdit::Cells) return i->cells;
    return mVariable.mCells;
}
int UserCommand::Count() const {
    int count=mVariable.mUnknown64;
    for (const auto& edit:mEdits) {
        if (edit.kind==UserCommandEdit::Decrease) {
            count=edit.count==-1 ? 0:std::max(0,int(unsigned(count)-unsigned(edit.count)));
        } else if (edit.kind==UserCommandEdit::Increase && edit.count>0) {
            count=std::max(0,int(unsigned(count)+unsigned(edit.count)));
        }
    }
    return count;
}
bool UserCommand::Contains(const UserEntity& unit) const {
    for (auto i=mEdits.rbegin();i!=mEdits.rend();++i) {
        if (!i->entities.count(&unit)) continue;
        if (i->kind==UserCommandEdit::Add) return true;
        if (i->kind==UserCommandEdit::Remove) return false;
    }
    for (auto id:mVariable.mEntities) if (id.value==unit.mId.value) return true;
    return false;
}
const UserSelection& UserCommand::Members(const UserEntityMap& entities) {
    if (!mDirty) return mMembers;
    mDirty=false;
    mMembers.clear();
    for (auto id:mVariable.mEntities) {
        auto* unit=Lookup(entities,id);
        mMembers.try_emplace(unit,unit);
    }
    for (const auto& edit:mEdits) {
        for (const auto& entry:edit.entities) {
            auto* unit=entry.second.Get();
            if (!unit) continue;
            if (edit.kind==UserCommandEdit::Add) mMembers.try_emplace(unit,unit);
            else if (edit.kind==UserCommandEdit::Remove) mMembers.erase(unit);
        }
    }
    return mMembers;
}

void UserCommand::Apply(const SSTICommandVariableData& data) {
    mVariable=SSTICommandVariableData(data);
    mDirty=true;
}

unsigned UserCommandDB::AllocateId() {
    if (mSource==0xff) return ~0u;
    return (mSource<<24)|mIds.Allocate();
}
UserCommand* UserCommandDB::Find(unsigned id) {
    auto it=mCommands.find(id);
    return it==mCommands.end()?nullptr:&it->second;
}
UserCommand& UserCommandDB::Create(const SSTICommandConstantData& data,bool pending,unsigned beat) {
    auto result=mCommands.try_emplace(unsigned(data.mId),data,pending,beat);
    auto& command=result.first->second;
    if (!result.second) {
        command.mDirty=true;
        command.mPending=false;
    }
    return command;
}
void UserCommandDB::Remove(const std::vector<int>& ids) {
    for (unsigned id:ids) {
        mCommands.erase(id);
        if (id>>24==mSource) mIds.Release(id&0x00ffffffu);
    }
}
void UserCommandDB::Advance(unsigned beat) {
    for (auto it=mCommands.begin();it!=mCommands.end();) {
        auto& command=it->second;
        if (command.mPending && Reached(command.mBeat,beat)) {                  // 0xaa7560
            it=mCommands.erase(it);
            continue;
        }
        auto& edits=command.mEdits;
        while (!edits.empty() && Reached(edits.front().beat,beat)) {
            edits.pop_front();
            command.mDirty=true;
        }
        ++it;
    }
    mIds.Update();
}
} // namespace Moho
