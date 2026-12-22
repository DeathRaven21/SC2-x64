#include "Camera.h"
#include "ClientManager.h"
#include "SelectionPass.h"
#include "UIBuildDragger.h"
#include "UserSelectionInsert.h"
#include "ordergroups_fixture.h"

namespace ordergroups {
using namespace Moho;
struct Manager final : CClientManagerImpl {
    Manager() : CClientManagerImpl(0,0,false) {}
    void Broadcast(const CMessage&) override { std::abort(); }
};
struct Native {
    Manager manager;
    CMarshaller send{manager};
    CSimDriver driver{send};
    UserCommandDB db{0};
    SimConsoleContext view;
    UserEntity actors[8];
    UserOrderContext orders{driver,db,view};
    UserSelection source;
    UserSelection& Set(U id) { return id==0 ? source : id==1 ? orders.builders:orders.highlighted; }
    void Source(U mask) {
        source.clear();
        for (U i=0;i<8;++i) if (mask&(1u<<i))
            InsertUserSelection(source,&actors[i],&actors[i]);
    }
    void Copy(U dst,U src) {
        if (dst==1) orders.SetBuilders(Set(src));
        else orders.SetHighlighted(Set(src));
    }
    void Trace() {
        const WeakLink* links[8][3]{};
        for (U j=0;j<3;++j) for (const auto& [actor,link]:Set(j)) {
            Check(link.Get()==actor);
            links[actor-actors][j]=&link;
        }
        for (U i=0;i<8;++i) {
            U n=0;
            for (auto* p=actors[i].mWeakHead;p;p=p->mNext) {
                U j=0;
                while (j<3 && p!=links[i][j]) ++j;
                Check(j<3 && ++n<=3);
                std::putchar('1'+int(j));
            }
            std::putchar('.');
        }
    }
};

struct Capture : draw::SelectionTarget {
    U emitted=0;
    void View(const draw::Camera&) override {}
    void Select(const char*) override {}
    bool Load(const char*) override { return true; }
    void Bind() override {}
    void Emit(const UserEntity& actor,float,float) override { emitted|=1u<<actor.mId.value; }
    void Flush() override {}
};
void ConsumerChecks() {
    Native host;
    for (U i=0;i<8;++i) host.actors[i].mId={i};
    UserWorldView view(host.orders);
    WorldOrderServices world;
    host.Source(0xa5);
    host.Copy(1,0);
    UIBuildDragger drag(host.orders,view,world);
    Check(&drag.mBuilders==&host.orders.builders);
    host.Source(0x3c);
    host.Copy(2,0);
    host.Source(0);
    Check(drag.mBuilders.size()==4 && drag.mBuilders.count(host.actors));
    draw::SelectionPass pass;
    draw::Camera camera;
    Capture trace;
    pass.Draw(trace,camera,host.orders,1,0);
    Check(trace.emitted==0x3c);
    host.Copy(1,0);
    host.Copy(2,0);
    Check(drag.mBuilders.empty());
    trace.emitted=0;
    pass.Draw(trace,camera,host.orders,1,0);
    Check(!trace.emitted);
}
} // namespace ordergroups
int main(int argc,char** argv) {
    ordergroups::ConsumerChecks();
    return ordergroups::Run<ordergroups::Native>(argc,argv);
}
