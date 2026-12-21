#include "../src/moho/ConsoleOutput.h"
#include "../src/moho/ThreadDispatch.h"
#include <windows.h>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <thread>

using namespace Moho;
static void Delivered(unsigned id,const char* text);
struct Handler final : IConOutputHandler {
    unsigned id;
    explicit Handler(unsigned i) : id(i) {}
    void Output(const char* text) override {
        if (!MainThreadDispatcher().IsCurrentThread()) std::abort();
        Delivered(id,text);
    }
    void Add() { AddConsoleOutputHandler(*this); }
    void Remove() { RemoveConsoleOutputHandler(*this); }
};
static void Init() {}
static void Register() { MainThreadDispatcher().RegisterCurrentThread(); }
static void Drain() { while (SleepEx(0,TRUE)==WAIT_IO_COMPLETION) {} }
static void Print(unsigned key,const char* text,bool worker) {
    auto write=[&] {
        ConsolePrint("%u:%s",key,text);
        if (key%11==0) ConsolePrint(nullptr);
        if (key%19==0) ConsolePrint("literal");
    };
    if (worker) std::thread(write).join();
    else write();
}
static void Finish() {
    // Removing the active receiver is unsafe in the x86 handler loop.
    struct Once final : IConOutputHandler {
        int count=0;
        void Output(const char*) override { ++count; RemoveConsoleOutputHandler(*this); }
    } once;
    AddConsoleOutputHandler(once);
    ConsolePrint("one");
    ConsolePrint("two");
    if (once.count!=1) std::abort();
}
#include "consoleout_script.inc"
int main(int argc,char** argv) {
    return Run(argc>1?std::atoi(argv[1]):1000);
}
