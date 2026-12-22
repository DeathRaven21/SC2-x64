#include "../src/moho/WldSessionLoader.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/LaunchInfo.h"
#include "gpg/Log.h"
#include "wldqueue_fixture.h"
#include <atomic>
#include <chrono>
#include <memory>
#include <thread>

namespace wldqueue {
using namespace Moho;
struct Log : gpg::LogTarget {
    Log() { gpg::GetLogBuffer()->AddTarget(this); }
    void OnMessage(int,const std::string& message,const std::vector<std::string>&,int) override {
        if (!message.compare(0,14,"Error loading ")) {
            auto name=message.substr(14,message.find(':')-14);
            std::printf("E%s ",name.c_str());
        }
    }
};

struct Native {
    Log log;
    std::atomic<bool> cold=false,hot=false,hold=false;
    unsigned aborted=0;
    std::unique_ptr<CWldSessionLoaderImpl> queue;
    Native() {
        auto& global=CWldSessionLoaderImpl::Get();
        Require(&global==&CWldSessionLoaderImpl::Get());
        LuaInitGroups groups;
        PrefetchSessionBinding binding(groups,global);
        auto* form=groups.user.First();
        Require(form);
        Header(form->Name(),form->Help());
    }
    void Begin(bool sync) {
        aborted=0;
        auto worker=[this,sync](const std::string& path,const std::string& mods,
                              CBackgroundTaskControl& control,WldSessionLoad& result) {
            Require(sync==!control.mState);
            if (!sync) {
                auto& gate=path=="hold" ? hold:path=="cool" ? cold:hot;
                try {
                    while (!gate.load()) {
                        control.Checkpoint();
                        std::this_thread::yield();
                    }
                } catch (const XBackgroundTaskAborted&) {
                    ++aborted;
                    throw;
                }
            }
            if (path=="tiny" || path=="hot") result.script=std::make_unique<ScriptState>();
            return Load(path,mods);
        };
        queue=std::make_unique<CWldSessionLoaderImpl>(worker,sync);
        queue->Activate();
        Show();
    }
    bool Ready() { return queue->Ready(); }
    void Show() {
        std::printf("{%d%d%d%d",queue->Active(),queue->Final(),queue->Stopped(),Ready());
        for (const auto& e:queue->Requests())
            Entry(e.path,e.mods,&e==queue->Selected(),&e==queue->Running(),e.discarded,e.ready,
                  e.task ? int(e.task->Status()):-1);
        std::printf("} ");
    }
    void Command(U i,const std::string& name,U id) {
        LaunchCommandSource source{i,name.c_str(),id};
        Source(source.mIndex,source.mName,source.mId);
    }
    void Script(const char* code) {
        LuaInitGroups groups;
        PrefetchSessionBinding binding(groups,*queue);
        ScriptState vm;
        groups.user.Apply(vm.Get());
        Require(!vm.Run(code,"@fixture"));
        Show();
    }
    void Prefetch(const char* path,const std::string& mods,bool high) {
        queue->Prefetch(path,mods,high);
        Show();
    }
    void Request(const char* path,const std::string& mods) { queue->Request(path,mods); Show(); }
    void PauseUpdate() { queue->Update(); }
    void Update() { queue->Update(); Show(); }
    void Wait(const char* path,BackgroundStatus status) {
        auto deadline=std::chrono::steady_clock::now()+std::chrono::seconds(10);
        for (const auto& e:queue->Requests()) if (e.path==path) {
            while (e.task->Status()!=status) {
                Require(std::chrono::steady_clock::now()<deadline);
                std::this_thread::yield();
            }
            return;
        }
        std::abort();
    }
    void Paused(const char* path) { Wait(path,BackgroundStatus::Paused); }
    void Finish(const char* path) {
        (std::strcmp(path,"cool")==0 ? cold:hot)=true;
        Wait(path,BackgroundStatus::Completed);
    }
    void Take() {
        Require(Ready());
        auto out=queue->Take();
        auto moved=std::move(out);
        Require(!out.script && !out.rules && !out.map);
        std::printf("T%d%d%d ",!!moved.script,!!moved.rules,!!moved.map);
        Update();
    }
    void End() {
        queue->Shutdown();
        queue->Shutdown();
        Require(queue->Stopped() && queue->Requests().empty());
        queue.reset();
        std::printf("Z%u\n",aborted);
    }
};
} // namespace wldqueue

int main(int argc,char** argv) {
    return wldqueue::Run<wldqueue::Native>(argc,argv);
}
