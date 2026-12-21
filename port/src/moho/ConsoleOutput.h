#pragma once
#include "gpg/DListNode.h"

namespace Moho {

// The main thread owns a ring of borrowed handlers. Secondary threads
// enqueue a copy of formatted text through MainThreadDispatcher.
struct IConOutputHandler : public gpg::DListNode {
    IConOutputHandler() = default;
    IConOutputHandler(const IConOutputHandler&) = delete;
    IConOutputHandler& operator=(const IConOutputHandler&) = delete;
    virtual void Output(const char* text) = 0;
protected:
    ~IConOutputHandler() { Unlink(); }
};

void AddConsoleOutputHandler(IConOutputHandler&);
void RemoveConsoleOutputHandler(IConOutputHandler&);
void ConsolePrint(const char* format,...);

} // namespace Moho
