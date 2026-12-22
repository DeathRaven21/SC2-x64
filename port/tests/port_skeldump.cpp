#include "skeldump_fixture.h"
#include "../src/moho/SelectionConsole.h"
#include "../src/moho/UserOrder.h"
#include "../src/moho/ScmResource.h"
#include "../src/moho/AniPose.h"
#include "../src/moho/ThreadDispatch.h"
#include "gpg/Log.h"
#include <set>

namespace skeldump {
using namespace Moho;
struct Handler : IConOutputHandler {
    void Output(const char* text) override { Message(text); }
};
struct Capture : gpg::LogTarget {
    void OnMessage(int level,const std::string& s,const std::vector<std::string>&,int) override {
        if (level==1) Log(s.c_str());
    }
};
struct Trees64 {
    // Normalize the native bone pointer order to the fixture's array indices.
    std::map<U,std::set<U>> tree;
    void Add(U key,U child) {
        std::printf("%u",U(tree[key].insert(child).second));
    }
    template<class T> static void Cut(T& t,U x,U y) {
        U n=U(t.size()),f=x%(n+1),l=f+y%(n-f+1);
        t.erase(std::next(t.begin(),f),std::next(t.begin(),l));
        std::printf(" %u",U(t.size()));
    }
    void Copy(U x,U y) {
        auto copy=tree[0];
        Cut(copy,x,y);
        for (const auto child:copy) std::printf("/%u",child);
    }
    void Trim(U x,U y) {
        Cut(tree,x,y);
        for (const auto& [key,children]:tree) std::printf("/%u~%u",key,U(children.size()));
    }
};
struct Player {
    void Trees(U i) { Trees64 tree;TreeCase(i,tree); }
    Console console;
    SimConsoleContext view;
    SelectionConsole commands{console,view};
    Handler handler;
    Capture log;
    Player() {
        auto* cmd=console.Find(name);
        Check(cmd);
        std::printf("%s %s\n",cmd->Name(),cmd->Help());
        AddConsoleOutputHandler(handler);
        gpg::GetLogBuffer()->AddTarget(&log);
    }
    void Test(const Plan& p) {
        auto mesh=RScmResource::Create("test.scm",gpg::CopyMemBuffer(file.data(),unsigned(file.size())));
        Check(bool(mesh));
        auto pose=std::make_shared<CAniPose>(1.f,mesh);
        UserUnit units[3];
        UserEntity prop;
        for (U j=0;j<4;++j) {
            UserEntity* entity=j==3?&prop:&units[j];
            if (j!=3) units[j].mPoses[(p.poses>>j)&1]=pose;
            if (p.active&(1u<<j)) view.selected.try_emplace(40-j,entity);
            if (p.expired&(1u<<j)) WEAK_InvalidateAll(entity->mWeakHead);
        }
        console.Execute("ani_dumpskeleton ignored");
        std::printf(" live %u",U(view.selected.size()));
        auto filtered=SelectedUserUnits(view);
        for (U j=0;j<3;++j) if (scmtest::trial&(1u<<j)) WEAK_InvalidateAll(units[j].UserEntity::mWeakHead);
        U id=0;
        for (auto& entry:filtered) if (auto* e=entry.second.Get()) {
            id=40-U(static_cast<UserUnit*>(e)-units);
            break;
        }
        std::printf(" first %u ",id);
        view.selected.clear();
    }
};
} // namespace skeldump
int main(int argc,char** argv) {
    Moho::MainThreadDispatcher().RegisterCurrentThread();
    return skeldump::Run<skeldump::Player>(argc,argv);
}
