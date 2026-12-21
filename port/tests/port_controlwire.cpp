#include "controlwire_fixture.h"
#include "../src/moho/ClientManager.h"
#include "../src/moho/CommandDecoder.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/SimulationCoords.h"
extern "C" {
#include "lua.h"
}

namespace controlwire {
using namespace Moho;
struct Native {
    struct Manager : CClientManagerImpl,Wire {
        Manager() : CClientManagerImpl(0,0,false) {}
        void Broadcast(const CMessage& m) override { Capture(m.Data(),m.Size()); }
    } manager;
    ScriptState source,destination;
    CMarshaller send{manager};
    CDecoder decode{send,{},nullptr,destination.Get()};
    Native() {
        // Only run invalid inputs against the bounds-checked native reader.
        const char bad[]="abcdkey-no-end";
        for (U type:{3,8,10,11,12,13,14,0x12,0x13,0x1b,0x1c}) {
            CMessage empty{uint8_t(type)};
            Check(!decode.Decode(empty));
        }
        for (U type:{10,11,14,0x1a,0x1b,0x1c}) {
            CMessage truncated{uint8_t(type)};
            truncated.Append(bad,sizeof(bad)-1);
            Check(!decode.Decode(truncated));
        }
        CMessage noValue(14);
        noValue.Append("abcdkey\\0no-end",14);
        Check(!decode.Decode(noValue));
        auto* L=source.Get();
        Check(!source.Run("v={};v[1]=v","@cyclic"));
        lua_getglobal(L,"v");
        LuaObject cyclic(L,-1);lua_pop(L,1);
        bool rejected=false;
        try { send.ExecuteLua("fn",cyclic); }
        catch (const LuaRuntimeError&) { rejected=true; }
        Check(rejected && manager.bytes.empty() && !lua_gettop(L));
    }
    void Send(const Sample& x) {
        auto* w=x.w;
        auto* L=source.Get();
        Check(!source.Run(x.script,"@control"));
        lua_getglobal(L,"v");
        LuaObject data(L,-1);lua_pop(L,1);
        switch(x.type) {
        case 2:send.CommandSourceTerminated();break;
        case 3:send.CheckSync({w[0],w[1],w[2],w[3]},w[4]);break;
        case 4:send.Pause();break;
        case 5:send.Resume();break;
        case 6:send.QuitGame();break;
        case 7:send.RequestBet();break;
        case 8:send.RespondToBet(x.bit);break;
        case 9:send.SingleStep();break;
        case 10: {
            RResId bp;bp.mName=x.name;
            SCoordsVec2 pos;std::memcpy(&pos,w+1,8);
            send.CreateUnit(w[0],bp,pos,floats::FromBits(w[3]));break;
        }
        case 11: {
            gpg::Vector3 pos;std::memcpy(&pos,w,12);
            send.CreateProp(x.name.c_str(),pos);break;
        }
        case 12:send.DestroyEntity({w[0]});break;
        case 13: {
            VTransform pose;std::memcpy(&pose,w+1,28);
            send.WarpEntity({w[0]},pose);break;
        }
        case 14:send.UnitCommand({w[0]},x.name.c_str(),x.value.c_str());break;
        case 0x12: {
            SResearchCommand cmd(w[2],w[3]);cmd.mId.value=w[0];cmd.mUnknown04=int(w[1]);
            cmd.mType=EResearchCommandType(w[4]);
            send.IssueResearchCommand(cmd,x.bit);break;
        }
        case 0x13: {
            SArmyCommand cmd{EArmyCommandType(w[0]),w[1],w[2],data};
            SArmyCommand copy(cmd);
            send.IssueArmyCommand(copy);break;
        }
        case 0x1b:send.ExecuteLua(x.name.c_str(),data);break;
        case 0x1c: {
            BVIntSet selection;
            for (U id:x.ids) selection.Add(id);
            auto first=selection.begin(),last=selection.end();
            Check(first.mSet==&selection && last.mSet==&selection);
            floats::Print(first.mPos);floats::Print(last.mPos);
            send.SimCallback(x.name.c_str(),data,selection);
            selection.ResetStorage();
            Check(selection.empty() && selection.mWords.capacity()==2);
            gpg::fastvector_n<SOCellPos,4> cells;
            gpg::fastvector_n<unsigned,4> ids;
            cells.resize(x.ids.size(),{});
            ids.resize(x.ids.size(),0);
            cells.ResetStorage();ids.ResetStorage();
            Check(cells.empty() && cells.capacity()==4 && ids.empty() && ids.capacity()==4);
            break;
        }
        }
        auto packet=manager.Input(x);
        CMessage message{uint8_t(packet[0])};
        message.Append(packet.data()+3,U(packet.size()-3));
        Check(decode.Decode(message));
        Check(!lua_gettop(L) && !lua_gettop(destination.Get()));
    }
};
} // namespace controlwire
int main(int argc,char** argv) { return controlwire::Run<controlwire::Native>(argc,argv); }
