#include "../src/moho/TimeBar.h"
#include "../src/moho/GameTime.h"
#include "../src/moho/BackgroundTask.h"
#include <cstdio>
#include <cstdlib>

namespace bartest {
using namespace Moho;
using Scope=TimeBarScope;
template<class T> static void Print(const T&);
static void Color(unsigned color) { TimeBar::SetThreadColor(color); }
static void Show(bool visible) { TimeBar::ShowCurrentThread(visible); }
static void Mark(const char* name) { TimeBar::Mark(name); }
static void Snapshot(float seconds) {
    static gpg::fastvector_n<TimeBarEntry,2> data;
    TimeBar::Get().Snapshot(data,seconds);
    Print(data);
}
static void Clear() { TimeBar::Get().Clear(); }
} // namespace bartest
#include "timebar_script.inc"
int main(int argc,char** argv) {
    using namespace Moho;
    gpg::time::gLastTicks=INT64_C(1)<<61;
    gpg::time::gFrequency=8;
    gpg::time::gSecondsPerTick=0.125f;
    bartest::Run(argc>1 ? std::atoi(argv[1]) : 4096);
    auto mainColor=TimeBar::Thread().color;
    bool ran=false;
    CBackgroundTask task("profile fixture",[&](CBackgroundTaskControl&) {
        auto& thread=TimeBar::Thread();
        if (thread.color!=0xff440044u || thread.top || !thread.Empty()) std::abort();
        TimeBar::SetThreadColor(0);
        TimeBar::ShowCurrentThread(true);
        ran=true;
        return true;
    });
    task.StartAndWait();
    if (!ran || TimeBar::Thread().color!=mainColor) return 3;
    gpg::fastvector_n<TimeBarEntry,2> after;
    TimeBar::Get().Snapshot(after,-1);
    if (!after.empty()) return 4;
}
