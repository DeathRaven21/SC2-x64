#pragma once
#include "commandtask_fixture.h"
#include "../src/moho/CommandTask.h"
#include "gpg/Archive.h"

namespace command64 {
using namespace Moho;
struct Probe final : CCommandTask {
    Probe()=default;
    Probe(CTaskThread* th,Unit* u,Sim* s,EAiResult* out):CCommandTask(th,u,s,out) {}
    explicit Probe(CCommandTask& parent):CCommandTask(parent) {}
    int Execute() override { return kTaskDone; }
};
inline void Register() {
    COMMANDTASK_RegisterTypes();
    gpg::SER_RunHelpers();
    gpg::RTYPE_Register(&typeid(Probe),gpg::RTYPE_Of<CCommandTask>(),".?AVCCommandTask@Moho@@");
}
} // namespace command64
