#include "log_fixture.h"

static OTarget* targets[2];
static void L_create(int i,bool detached) {
    auto* target=targets[i]=static_cast<OTarget*>(std::malloc(sizeof(OTarget)));
    *target={P(g_vtable),0,i};
    if (!detached) Call(0xb7d040,{0,P(target),0,0,0,Log()});
}
static void L_destroy(int i) {
    auto* target=targets[i];
    if (i) {
        Call(0xb7d420,{0,P(target)},{1});
    } else {
        Call(0xb7d470,{0,P(target)});
        if (target->node) std::abort();
        std::free(target);
    }
    targets[i]=nullptr;
}
static bool L_active(int i) { return g_scopes[i]!=0; }
static void EndStack() {
    if (!g_tss) return;
    Call(0xb7c990,{0,0,0,0,P(g_tss)});
    std::free(g_tss);
    g_tss=nullptr;
}
// Model the two TLS slots on the loader thread. Only its mapped TLS is
// initialized. Run the original stack destructor before switching back.
template<class F> static void L_worker(F work) {
    void* mainStack=g_tss;
    g_tss=nullptr;
    work();
    EndStack();
    g_tss=mainStack;
}
#include "../loglife_script.inc"
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    InitLog();
    if (!Log()) return 3;
    int result=RunScript(argc>1 ? std::atoi(argv[1]) : 512);
    EndStack();
    return result;
}
