#include "../src/moho/CommandDecoder.h"
#include "../src/moho/ClientManager.h"
#include "../src/moho/EntityBlueprint.h"
#include "../src/moho/GameRules.h"
#include "../src/moho/ScriptState.h"
#include "orderpacket_fixture.h"
extern "C" {
#include <lua.h>
}

namespace orders {
using namespace Moho;
struct Native {
    struct Manager : CClientManagerImpl,Wire {
        Manager() : CClientManagerImpl(0,0,false) {}
        void Broadcast(const CMessage& m) override { Capture(m.Data(),m.Size()); }
    } manager;
    struct Rules : RRuleGameRules {
        bool trace=true;
        REntityBlueprint* found=nullptr;
        REntityBlueprint* FindEntity(const RResId& id) override {
            if (trace) Output(id.mName.c_str());
            return id.mName=="missing"?nullptr:found;
        }
        int NextBlueprintOrdinal() override { return 1; }
        LuaObject GetBlueprint(lua_State*,int) override { return {}; }
    } rules;
    ScriptState source,destination;
    struct BP : REntityBlueprint {
        using REntityBlueprint::REntityBlueprint;
        gpg::RType* GetClass() const override { return nullptr; }
        gpg::RRef GetDerivedObjectRef() override { return {}; }
    } bp{"canonical",&rules};
    CMarshaller send{manager};
    CDecoder decode{send,{},&rules,destination.Get()};
    void Run(const Trial& t) {
        rules.found=&bp;
        SUnitCommand c(EUnitCommandType(t.words[3]));
        auto* w=t.words;
        c.mId=int(w[0]);c.mUnknown04=int(w[1]);c.mUnknown08=int(w[2]);
        std::memcpy(&c.mTarget,w+4,20);
        std::memcpy(&c.mSecondaryTarget,w+9,20);
        c.mFormationId=int(w[14]);
        std::memcpy(&c.mOrientation,w+15,16);
        std::memcpy(&c.mScale,w+19,4);
        c.mUnknown70=int(w[28]);c.mUnknown74=int(w[29]);
        std::memcpy(&c.mUnknown78,w+30,4);
        std::memcpy(&c.mUnknown7C,w+31,4);
        if (!t.blueprint.empty()) {
            c.mBlueprint=&bp;
            bp.mBlueprintId=t.blueprint;
        }
        c.mCells.resize(t.cells.size(),{});
        if (!t.cells.empty()) std::memcpy(c.mCells.begin(),t.cells.data(),4*t.cells.size());
        Check(!source.Run(t.lua,"@order"));
        auto* L=source.Get();
        lua_getglobal(L,"v");
        c.mData=LuaObject(L,-1);
        lua_pop(L,1);
        BVIntSet ids;
        for (auto id:t.ids) ids.Add(id);
        if (!t.kind) send.IssueCommand(ids,c,t.clear,t.immediate);
        else if (t.kind==1) send.IssueMobileFactoryCommand(ids,c,t.clear);
        else send.IssueFactoryCommand(ids,c,t.clear);
        auto& bytes=manager.bytes;
        CMessage message(uint8_t(bytes.front()));
        message.Append(bytes.data()+3,unsigned(bytes.size()-3));
        bp.mBlueprintId="canonical";
        Check(decode.Decode(message));
        Check(!lua_gettop(L) && !lua_gettop(destination.Get()));
        rules.trace=false;
        message.Resize(message.PayloadSize()-1);
        Check(!decode.Decode(message));
        rules.trace=true;
        Check(!lua_gettop(destination.Get()));
    }
};
} // namespace orders
int main(int argc,char** argv) {
    return orders::Cases<orders::Native>(argc>1?std::atoi(argv[1]):1024);
}
