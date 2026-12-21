#include "scenerequest_fixture.h"
#include "../src/moho/ClientManager.h"
#include "../src/moho/GameRules.h"
#include "../src/moho/SimDriver.h"
#include "../src/moho/UISceneInterface.h"
#include "../src/moho/UserFrame.h"

namespace scenerequest {
using namespace Moho;
struct Manager final : CClientManagerImpl {
    Manager():CClientManagerImpl(0,0,false) {}
    void Broadcast(const CMessage&) override { std::abort(); }
};
struct Rules final : RRuleGameRules {
    int NextBlueprintOrdinal() override { return 1; }
    LuaObject GetBlueprint(lua_State*,int) override { return {}; }
};
struct Native {
    Manager manager;
    CMarshaller sink{manager};
    CSimDriver driver{sink};
    UserCommandDB db{0};
    SimConsoleContext view;
    UserOrderContext orders{driver,db,view};
    Rules rules;
    std::unique_ptr<UserFrameReceiver> receiver;
    struct Host final : UISceneInterface {
        Native& owner;
        U id;
        Host(const char* name,Native& d,U n):UISceneInterface(name),owner(d),id(n) {}
        void OnRequest(const STISceneRequest& r) override {
            Event(id,r.mKind,r.mName.Data(),r.mFlag,r.mArgument.Data());
            if (r.mKind==3) owner.Add("late");
        }
    };
    std::unique_ptr<Host> hosts[slots];
    U count=0;
    Native() {
        orders.rules=&rules;
        receiver=std::make_unique<UserFrameReceiver>(orders,128,128);
    }
    void Add(const char* name) {
        Check(count<slots);
        hosts[count]=std::make_unique<Host>(name,*this,count);
        ++count;
    }
    void Remove(U n) { hosts[n].reset(); }
    void Clear() {
        for (auto& host:hosts) host.reset();
        count=0;
        Check(!UISceneInterface::Find("vendor"));
    }
    void Fifo() {
        Remove(2);
        Check(UISceneInterface::Find("middle")==hosts[1].get());
        Check(!UISceneInterface::Find("left") && !UISceneInterface::Find("right"));
    }
    void Vector(const Trial& t) {
        std::vector<Host*> v;
        v.reserve(t.Reserve());
        for (U j=0;j<17;++j) {
            auto* value=hosts[(t.i+j)%count].get();
            auto source=t.Source(j);
            auto it=InsertWeakRecords<0x3fffffffu>(v,t.Position(j),1,source<j ? v[source]:value);
            Check(it==v.begin()+t.Position(j));
            std::printf("%u,",U(v.capacity()));
        }
        for (auto* p:v) std::printf("%u",p->id);
    }
    void Frame(const Trial& t) {
        std::putchar('|');
        SimFrame frame;
        t.Requests([&](U kind,const char* name,bool flag,const char* arg) {
            frame.mSceneRequests.emplace_back(kind,name,flag,arg);
        });
        receiver->Apply(frame);
    }
    void Finish() {
        std::vector<UISceneInterface*> v;
        UISceneInterface* value=nullptr;
        try { InsertWeakRecords<0x3fffffffu>(v,0,0x40000000u,value); }
        catch (const std::length_error& e) {
            Check(!std::strcmp(e.what(),"vector<T> too long") && v.empty());
            return;
        }
        std::abort();
    }
};
} // namespace scenerequest
int main(int argc,char** argv) { return scenerequest::Run<scenerequest::Native>(argc,argv); }
