#pragma once
#include <cstdio>
#include <cstdlib>
#include <string>

namespace userluastate {
inline void Check(bool ok) { if (!ok) std::abort(); }
inline unsigned forms;
inline void Applied(unsigned id,bool core,bool user) {
    Check(core && (user==(id==3)));
    forms=forms*10+id;
}

template<class Host> void Run(Host& h,int count) {
    h.Execute("LUA");
    Check(!h.Ready() && !forms);
    h.Execute("lUa count = 0");
    Check(h.Ready() && forms==213);
    h.Verify("assert(count==0)");
    int total=0;
    for (int i=0;i<count;++i) {
        int add=1+i*17%71;
        std::string n=std::to_string(add);
        std::string cmd;
        switch (i%9) {
        case 0: cmd="LUA   count= count  +  "+n; break;
        case 1: cmd="lua \"count = count + "+n+"\""; break;
        case 2: cmd="LuA count=count+"+n+" return count, nil, count"; break;
        case 3: cmd="lua \"count=count+"+n+" error('oops')\""; break;
        case 4: cmd="lua count = "+n+" + )"; add=0; break;
        case 5: cmd="lua count=count+"+n+" -- %s %d %%"; break;
        case 6: cmd="lua \"count=count   +\" "+n+"; lua count=count+1"; ++add; break;
        case 7: cmd="lua"; add=0; break;
        default: cmd="LUA \"do local extra = "+n+" count = count + extra end\""; break;
        }
        h.Execute(cmd.c_str());
        total+=add;
        h.Tick();
        h.Verify("assert(count=="+std::to_string(total)+")");
        Check(forms==213 && h.Ready());
        std::printf("%d %u %d\n",i,forms,total);
    }
}
} // namespace userluastate
