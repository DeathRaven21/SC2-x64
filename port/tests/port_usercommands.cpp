#include "usercommands_fixture.h"
#include "../src/moho/UserCommand.h"

namespace usercommands {
using namespace Moho;
struct Native {
    const Sample& s;
    UserEntity units[4];
    UserEntityMap view;
    UserCommandDB db{s.source};
    ScopedWeakPtr<UserCommand> observer;
    explicit Native(const Sample& data) : s(data) {
        for (U i=0;i<4;++i) {
            units[i].mId.value=i+12;
            view.emplace(i+12,units+i);
        }
    }
    U Allocate() { return db.AllocateId(); }
    void Create(U id,bool predicted,U beat,U formation) {
        SSTICommandConstantData c;
        c.mId=int(id);c.mFormationId=int(formation);
        c.mData="local command preview";
        auto& order=db.Create(c,predicted,beat);
        Show(db.mCommands.begin()->first);
        Check(db.Find(id)==&order && order.mConstant.mData==c.mData);
    }
    void Bind(U id) {
        auto* cmd=db.Find(id);
        observer.Set(cmd);
        SSTICommandVariableData v;
        v.mUnknown64=int(s.number);
        v.mType=UNITCOMMAND_Move;
        v.mTarget={ESTITargetType(s.offset),{14},{s.point[1],s.point[0],s.point[2]}};
        v.mEntities.resize(s.units,{});
        for (U i=0;i<s.units;++i) v.mEntities[i]=units[i+1].mId;
        v.mCells.resize(1,{4,2});
        cmd->Apply(v);
    }
    void Edit(U id) {
        auto& cmd=*db.Find(id);
        cmd.AddUnit(s.beat,units[0]);
        cmd.AddUnit(s.beat,units[1]);
        cmd.AddUnit(s.beat,units[0]);
        cmd.Increase(s.beat,s.add);
        cmd.SetType(s.beat,EUnitCommandType(s.type));
        cmd.RemoveUnit(s.beat+1,units[1]);
        cmd.RemoveUnit(s.beat+1,units[2]);
        cmd.Decrease(s.beat+1,s.subtract);
        cmd.AddUnit(s.beat+2,units[3]);
        UserCommandTarget target;
        target.type=STITARGET_Entity;
        target.entity.Set(units+1);
        cmd.SetTarget(s.beat+2,target);
        Target(cmd);
        gpg::fastvector_n<SOCellPos,2> cells;
        cells.resize(4,{});
        std::memcpy(cells.begin(),s.cells,sizeof s.cells);
        cmd.SetCells(s.beat+3,cells,{s.point[0],s.point[1],s.point[2]});
    }
    void Target(const UserCommand& cmd) {
        auto t=cmd.Target(view);
        Show(t.type);
        if (t.type==STITARGET_Entity) Show(t.entity.Get()->mId.value);
        if (t.type==STITARGET_Position) {
            U p[3];std::memcpy(p,&t.position,12);
            for (auto v:p) Show(v);
        }
    }
    void Read(U id) {
        auto* cmd=db.Find(id);
        Show(cmd!=nullptr);
        if (!cmd) return;
        Show(cmd->mBeat);Show(cmd->mConstant.mFormationId);
        Show(cmd->mPending);Show(cmd->mDirty);
        Show(cmd->Count());Show(cmd->Type());Target(*cmd);
        Show(cmd->Cells().size());
        if (!cmd->Cells().empty()) Show(cmd->Cells()[0].x);
        for (auto& unit:units) Show(cmd->Contains(unit));
        auto& members=cmd->Members(view);
        Show(U(members.size()));
        for (const auto& item:members) Show(item.second.Get()->mId.value);
        Show(U(cmd->mEdits.size()));
        for (auto& edit:cmd->mEdits) {
            Show(edit.beat);Show(edit.kind);Show(U(edit.entities.size()));Show(edit.cells.size());
            for (auto& cell:edit.cells) Show(U(std::uint16_t(cell.x))|(U(std::uint16_t(cell.z))<<16));
        }
    }
    void Advance(U beat) { db.Advance(beat); }
    void Remove(U a,U b) { db.Remove({int(a),int(b)}); }
    void CheckEmpty() { Check(!observer.Get() && db.mCommands.empty()); }
};
} // namespace usercommands
int main(int argc,char** argv) {
    return usercommands::Test<usercommands::Native>(argc,argv);
}
