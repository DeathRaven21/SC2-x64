#include "../src/moho/CommandDecoder.h"
#include "../src/moho/SimConsole.h"
#include "../src/moho/SimArmy.h"
#include "../src/moho/ClientManager.h"
#include "../src/moho/EntityDB.h"
#include "../src/moho/Unit.h"
#include "../src/moho/CommandUnits.h"
#include "simcommand_fixture.h"

namespace simcmd {
using namespace Moho;
struct Native {
    struct Manager : CClientManagerImpl {
        std::vector<char> bytes;
        Manager() : CClientManagerImpl(0,0,false) {}
        void Broadcast(const CMessage& m) override {
            bytes.assign(m.Data(),m.Data()+m.Size());
            Packet(m.Data(),m.Size());
        }
    } manager;
    CMarshaller marshaller{manager};
    struct Army : SimArmy {
        Sim* GetSim() const override { return nullptr; }
        CAiBrain* GetBrain() const override { return nullptr; }
        CArmyStats* GetStats() override { return nullptr; }
    } armies[2];
    Sim sim;
    EntityDB db;
    Unit units[nEntities];
    Entity plain;
    CSimConFunc command{"capture",true,Capture};
    Native() {
        sim.mEntities=&db;
        sim.mArmies={armies,armies+1};
        for (U i=0;i<nEntities;++i) {
            if (i==8) continue;
            Entity& e=i==3 ? plain : static_cast<Entity&>(units[i]);
            e.mConstant.mEntity={Id(i)};
            Check(db.Index(e));
        }
    }
    static void Capture(Sim& sim,const ConsoleArgs& args,SimCommandArgs c) {
        U army=c.army==sim.mArmies[0]?0:c.army==sim.mArmies[1]?1:~0u;
        Check(army!=~0u || !c.army);
        std::vector<U> selected;
        for (auto* p:c.units->mMembers) selected.push_back(p->mConstant.mEntity.value);
        Resolved(c.position,army,selected,args);
    }
    struct Recording : gpg::Stream {
        bool& destroyed;
        explicit Recording(bool& flag) : destroyed(flag) {}
        ~Recording() { destroyed=true; }
        bool VirtWrite(const char* data,unsigned size) override { Packet(data,size);return true; }
    };
    void Receive(const Input& s) {
        Unsorted(manager.bytes,s);
        CMessage m(0x1a);
        m.Append(manager.bytes.data()+3,unsigned(manager.bytes.size()-3));
        CMessageDispatcher dispatcher;
        SimulationCommandSink sink(sim);
        bool destroyed=false;
        {
            std::unique_ptr<Recording> out;
            if (s.point[2]&1) out=std::make_unique<Recording>(destroyed);
            CDecoder decoder(sink,std::move(out));
            Check(!out);
            dispatcher.Register(0x1a,0x1b,decoder);
            Check(dispatcher.Dispatch(m));
            Check(!destroyed);
        }
        Check(destroyed==bool(s.point[2]&1) && !dispatcher.Receiver(0x1a));
        CDecoder echo(marshaller);
        Check(echo.Decode(m));
        // Short input must never deliver an incomplete request.
        for (unsigned n:{m.PayloadSize()-1,5u,0u}) {
            m.Resize(n);
            Check(!echo.Decode(m));
        }
    }
    void Run(const Input& s) {
        SimConsoleRequest req;
        req.text=s.text;req.army=s.army;
        std::memcpy(&req.position,s.point,12);
        for (auto id:s.ids) req.selection.Add(id);
        marshaller.DoSimCommand(req);
        SIM_DoSimCommand(sim,req);
        Receive(s);
    }
};
} // namespace simcmd
int main(int argc,char** argv) {
    return simcmd::Cases<simcmd::Native>(argc>1?std::atoi(argv[1]):512);
}
