#include "gpg/Log.h"
#include <cstdio>
#include <cstdlib>
#include <thread>

static bool ScriptLine(int,int,const std::string&,const std::vector<std::string>&,int);
struct Target final:gpg::LogTarget {
    int index;
    explicit Target(int n):index(n) {}
    void OnMessage(int category,const std::string& text,const std::vector<std::string>& ctx,int prev) override {
        ScriptLine(index,category,text,ctx,prev);
    }
};
static gpg::LogTarget* targets[2];
static gpg::LogContext* scopes[6];
static void L_create(int i,bool detached) {
    targets[i]=new Target(i);
    if (!detached) gpg::GetLogBuffer()->AddTarget(targets[i]);
}
static void L_destroy(int i) { delete targets[i]; targets[i]=nullptr; }
static void L_open(int i,const char* name) { scopes[i]=new gpg::LogContext(name); }
static void L_close(int i) { delete scopes[i]; scopes[i]=nullptr; }
static bool L_active(int i) { return scopes[i]->mEntry!=nullptr; }
static void L_write(int i,const char* text) { gpg::LOG_Write(i,text); }
template<class F> static void L_worker(F work) { std::thread(work).join(); }
#include "loglife_script.inc"
int main(int argc,char** argv) {
    return RunScript(argc>1 ? std::atoi(argv[1]) : 512);
}
