#include "SimLog.h"
#include "Sim.h"
#include "SimBoot.h"
#include "SimConsole.h"
#include "SimulationControl.h"
#include <stdexcept>
#include <cstdarg>
#include <cstdio>

namespace Moho {
struct SimSyncLog {
    SimLogFiles files;
    std::string current;                                                      // +0x28
    std::FILE* active=nullptr;
    ~SimSyncLog() { if (active) files.close(active); }
    void Close(Sim& sim) {
        if (sim.mLogFile==active) sim.mLogFile=nullptr;
        files.close(active);
        active=nullptr;
    }
};

void SIM_OpenLog(Sim& sim,const SimLogFiles& files) {
    if (sim.mLogFile) throw std::logic_error("simulation already has a log");
    auto& state=SIM_Control(sim);
    auto log=std::make_shared<SimSyncLog>();
    log->files=files;
    auto& path=log->files.directory;
    if (!path.empty() && path.back()!='/' && path.back()!='\\') path+='/';
    // The initial file is opened from a temporary name. The retained
    // filename field is first assigned at the end of the first beat.
    sim.mLogFile=log->active=files.open(SIM_LogName(path,sim.mBeat).c_str(),"w");
    state.traceEnabled=true;
    state.mSyncLog=std::move(log);
}

void SIM_RotateLog(Sim& sim) {                                                 // 0x87e6a0
    if (!sim.mLogFile || !sim.mControl) return;
    auto& state=*sim.mControl;
    auto* log=state.mSyncLog.get();
    if (!log || log->active!=sim.mLogFile) return;
    log->Close(sim);
    if (!log->files.keepAll && state.traceEnabled)
        state.trace.push_back(log->current);
    SIM_RegisterVariables();
    auto* limit=dynamic_cast<TSimConVar<int>*>(CSimConCommand::Find("sim_SyncLogCount"));
    if (!limit) throw std::logic_error("missing sim_SyncLogCount");
    auto keep=static_cast<long long>(limit->Get(sim))+1;
    while (!state.trace.empty() && static_cast<long long>(state.trace.size())>keep) {
        auto name=std::move(state.trace.front());
        state.trace.erase(state.trace.begin());
        log->files.remove(name.c_str());
    }
    log->current=SIM_LogName(log->files.directory,sim.mBeat);
    sim.mLogFile=log->active=log->files.open(log->current.c_str(),"w");
    state.traceEnabled=true;
}

void SIM_CloseLog(Sim& sim) {                                                  // 0x8784ba
    if (!sim.mControl || !sim.mControl->mSyncLog) return;
    auto& state=*sim.mControl;
    auto log=std::move(state.mSyncLog);
    bool active=log->active!=nullptr;
    if (active) log->Close(sim);
    for (const auto& name:state.trace) log->files.remove(name.c_str());
    state.trace.clear();
    if (active && state.traceEnabled) log->files.remove(log->current.c_str());
}

void SIM_Log(Sim& sim,const char* format,...) {
    if (!sim.mLogFile) return;
    std::va_list args;
    va_start(args,format);
    std::vfprintf(sim.mLogFile,format,args);
    va_end(args);
}
} // namespace Moho
