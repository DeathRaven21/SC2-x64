#include "worldsnapshot_native.h"
#include "cameracommands_fixture.h"
#include "../src/moho/CameraList.h"
#include "../src/moho/CameraImpl.h"
#include "../src/moho/ThreadDispatch.h"

namespace worldselect {
struct Commands : Snapshot {
    using Snapshot::Snapshot;
    std::unique_ptr<CameraImpl> cameras[4];
    CameraList list;
    Console console;
    CameraTrackingConsole tracking{console,view,list};
    void Install() {
        for (U i=0;i<4;++i) {
            auto& c=*(cameras[i]=std::make_unique<CameraImpl>(256,256));
            c.tracking.name=names[i];
            c.distance=38.f+i*4;
            c.View().pose.position.x=50.f+i;
            list.Add(c);
        }
        Inspect();
    }
    void Remove(U i) { list.Remove(*cameras[i]);Inspect(); }
    U Index(const CameraImpl* c) {
        for (U i=0;i<4;++i) if (c==cameras[i].get()) return i;
        return ~0u;
    }
    void Inspect() {
        Show(U(list.Cameras().size()));
        for (auto* c:list.Cameras()) Show(Index(c));
        auto views=list.Views();
        Show(U(views.size()));
        for (const auto& v:views) Show(floats::Bits(v.pose.position.x));
        for (auto name:names) Show(Index(list.Find(name)));
    }
    void Command(const char* command,bool active=true) {
        view.session=active?&driver:nullptr;
        console.Execute(command);
        for (const auto& c:cameras) {
            auto* subject=c->TrackedEntity();
            Show(U(c->mode));Show(U(c->tracking.subjects.size()));
            Show(subject?subject->mId.value:~0u);
            Show(floats::Bits(c->TargetDistance()));
            Show(floats::Bits(c->goal.x));Show(floats::Bits(c->goal.z));
        }
    }
};
struct Handler final : IConOutputHandler {
    void Output(const char* text) override { Message(text); }
};
} // namespace worldselect

int main(int argc,char** argv) {
    Moho::MainThreadDispatcher().RegisterCurrentThread();
    worldselect::Handler handler;
    Moho::AddConsoleOutputHandler(handler);
    return RunIdle(argc,argv,worldselect::snapshotUnits,[](auto rules,unsigned n) {
        for (const char* name:{"UI_TrackUnit"}) {
            auto* command=Moho::Console::Get().Find(name);
            worldselect::VerifyInput(command!=nullptr);
            worldselect::Message(command->Name());
            worldselect::Message(command->Help());
        }
        worldselect::CameraCommands<worldselect::Commands>(rules,n);
    });
}
