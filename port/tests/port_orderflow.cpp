#include "../src/moho/CommandDecoder.h"
#include "../src/moho/ClientManager.h"
#include "../src/moho/AiBuilder.h"
#include "../src/moho/CommandDB.h"
#include "../src/moho/CommandDispatch.h"
#include "../src/moho/CommandQueue.h"
#include "../src/moho/EntityDB.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/SimArmy.h"
#include "../src/moho/Unit.h"
#include "../src/moho/STIMap.h"
#include "../src/moho/UnitMotion.h"
#include "orderflow_fixture.h"

namespace orderflow {
using namespace Moho;
struct Recorder : gpg::Stream {
    bool VirtWrite(const char* data,unsigned n) override { Record(data,n);return true; }
    bool VirtFlush() override { std::putchar('F');return true; }
    ~Recorder() { std::putchar('X'); }
};
struct Army : SimArmy {
    Sim* GetSim() const override { return nullptr; }
    CAiBrain* GetBrain() const override { return nullptr; }
    CArmyStats* GetStats() override { return nullptr; }
};
struct Dispatch : IAiCommandDispatch,IAiCommandILDispatch {
    U index;
    void Wake() override { orderflow::Wake(index); }
    void DetachAll() override { std::abort(); }
};
static bool Accept(const SUnitCommand& cmd,Unit& u,bool clear,CommandUnits members) {
    std::vector<U> selected;
    for (auto* e:members.mMembers) selected.push_back(e->mConstant.mEntity.value);
    return Admit(u.GetId().value,cmd.mType,clear,selected);
}

struct Native {
    ScriptState vm;
    Sim sim;
    EntityDB entities;
    CCommandDB db{&sim};
    Army armies[nUnits];
    Unit actors[nUnits];
    Dispatch dispatch[nUnits];
    CUnitCommandQueue main[nUnits],alternate[nUnits];
    CUnitCommandIL immediate[nUnits];
    CAiBuilderImpl builders[nUnits];
    STIMap map{64,64};
    std::unique_ptr<CUnitMotion> motion[nUnits];
    SimulationCommandSink sink{sim};
    CClientManagerImpl clients{1,3,false};
    CMarshaller send{clients};
    CDecoder decoder{sink,std::make_unique<Recorder>(),nullptr,vm.Get()};
    Native(const Input& t) {
        CScriptObject::Register(vm.Get());
        sim.mLua=vm.Get();sim.mEntities=&entities;sim.mCommandManager=&db;
        sim.mConsole.mCheatsEnabled=t.cheats;sim.mConsole.mNames.resize(3);
        if (t.validate) sim.mMap=&map;
        else sink.mAdmit=Accept;
        sink.mAdvance=[](Sim&,U delta){ReportAdvance(delta);};
        clients.AddLocal("local",0,42,t.source);
        clients.Register(0,31,decoder);
        for (U i=0;i<nUnits;++i) {
            auto& unit=actors[i];
            unit.mSim=&sim;unit.mConstant.mEntity={Id(i)};
            if (t.validate) {
                unit.GetAttributes().mCommandCaps=ERuleBPUnitCommandCaps(t.Capabilities(i));
                unit.mUnitVariable.mMovement=t.Mobile(i) ? RULEUMT_SurfacingSub:RULEUMT_Land;
                if (t.Mobile(i)) {
                    motion[i]=std::make_unique<CUnitMotion>(unit);
                    unit.mUnitMotion=motion[i].get();
                }
            }
            Check(entities.Index(unit));
            auto& army=armies[i];
            if (t.flags[i]!=0) unit.mArmy=&army;
            if (t.flags[i]&1) army.mVariable.mSetC0.Add(t.source);
            army.mVariable.mUnknown160=t.flags[i]==3;
            unit.mCommandQueue=main+i;unit.mAlternateQueue=alternate+i;unit.mCommandIL=immediate+i;
            main[i].mUnit=alternate[i].mUnit=immediate[i].mUnit=&unit;
            dispatch[i].index=i;
            unit.mDispatch=unit.mAlternateDispatch=dispatch+i;
            unit.mDispatchIL=dispatch+i;
            builders[i].mUnit=&unit;
            builders[i].SetEnabled(i!=3);
            if (i!=4) unit.mBuilder=builders+i;
        }
    }
    void EditQueued(const Input& t) {
        Edit e(t);
        if (e.deny) armies[0].mVariable.mUnknown160=true;
        send.SetCommandType(int(e.id),EUnitCommandType(e.newType));
        send.IncreaseCommandCount(int(e.id),int(e.amount));
        SSTITarget target;
        std::memcpy(&target,e.target,20);
        send.SetCommandTarget(int(e.id),target);
        if (e.cells) {
            gpg::fastvector_n<SOCellPos,2> cells;
            cells.resize(e.packed.size(),{});
            if (!cells.empty()) std::memcpy(cells.begin(),e.packed.data(),e.packed.size()*4);
            gpg::Vector3 point;std::memcpy(&point,e.point,12);
            send.SetCommandCells(int(e.id),cells,point);
        }
        if (e.cancel) send.RemoveUnitFromCommand(int(e.id),{e.unit});
        send.DecreaseCommandCount(int(e.id),int(e.decrement));
        if (auto* c=db.Find(int(t.number))) c->mDirty=false;
        send.Advance(1);
        clients.DispatchBeat(2);
        if (auto* c=db.Find(int(t.number))) {
            Number(c->mDirty);
            auto& v=c->mVariable;
            Number(v.mType);Number(v.mUnknown60);Number(v.mUnknown64);
            U words[5];std::memcpy(words,&v.mTarget,20);
            for (U x:words) Number(x);
            for (auto pos:v.mCells) {
                U bits;std::memcpy(&bits,&pos,4);Number(bits);
            }
        }
        if (auto* c=db.Find(int(t.number))) c->mDirty=false;
        gpg::Vector3 redirect;std::memcpy(&redirect,e.point,12);
        sink.SetCommandPosition(int(e.id),redirect);
        if (auto* c=db.Find(int(t.number))) {
            Number(c->mDirty);
            U words[5];std::memcpy(words,&c->mVariable.mTarget,20);
            for (U x:words) Number(x);
        }
        for (U i=0;i<nUnits;++i) {
            Number(actors[i].mVariable.mUnknown116);
            Number(U(main[i].mCommands.size()));Number(U(alternate[i].mCommands.size()));
            Number(U(builders[i].Size()));
        }
    }
    void Run(const Input& t) {
        BVIntSet selection;
        for (U id:t.selected) selection.Add(id);
        SUnitCommand order(EUnitCommandType(t.type));
        order.mId=int(t.number);
        order.mTarget={STITARGET_Position,{0xf0000000u},{4.0f,8.0f,15.0f}};
        send.SetCommandSource(t.source);
        for (U pass=0;pass<=unsigned(t.repeat);++pass) {
            if (t.mode<2) send.IssueCommand(selection,order,t.clear,t.mode==1);
            else if (t.mode==2) send.IssueMobileFactoryCommand(selection,order,t.clear);
            else send.IssueFactoryCommand(selection,order,t.clear);
        }
        if (t.stop) send.StopRecording();
        if (t.eject) send.EjectOthers();
        send.Advance(1);
        Check(db.mCommands.empty());
        clients.DispatchBeat(1);
        Number(sim.mConsole.mSender);Number(sim.mOthersEjected);
        Number(U(db.mCommands.size()));Number(sim.mCommandSequence);
        for (U i=0;i<nUnits;++i) {
            Number(U(main[i].mCommands.size()));
            Number(U(alternate[i].mCommands.size()));
            Number(U(immediate[i].mCommands.size()));
            Number(U(builders[i].Size()));
        }
        EditQueued(t);
        if (auto* c=db.Find(int(t.number))) {
            Number(c->mConstant.mId);
            for (auto* e:c->mUnits.mMembers) Number(e->mConstant.mEntity.value);
            for (auto& q:main) q.Clear();
            for (auto& q:alternate) q.Clear();
            for (auto& b:builders) b.ClearCommands();
            delete c;
        }
        Check(db.mCommands.empty());
        for (auto id:db.mRemoved) Number(id);
        for (auto id:sim.mConsole.mRequesters) Number(id);
        U digest[4];sim.mSync.Final(digest);
        for (U x:digest) Number(x);
    }
};
} // namespace orderflow
int main(int argc,char** argv) {
    unsigned count=argc>1?unsigned(std::atoi(argv[1])):6144;
    orderflow::Cases<orderflow::Native>(count/3,true);
    return orderflow::Cases<orderflow::Native>(count-count/3);
}
