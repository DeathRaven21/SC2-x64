#pragma once
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

namespace diag {
inline void Check(bool ok) { if (!ok) std::abort(); }
inline const char* const names[]={"alpha","beta","Gamma","VeryLongNamedOption"};
inline const char* const choices[]={"alpha","ALPHA","F_beta|8","gamma|0x40","12","Value","unknown|beta",
                                    "beta|F_Gamma","alpha|notanoption","VeryLongNamedOption","-1",
                                    "F_alpha|F_beta","alpha|","0x80000","-error-",""};
inline const char* choice;
inline int value;

template<class VM> int Run(int n) {
    VM vm;
    vm.Trace();
    for (int i=0;i<n;++i) {
        std::string input;
        for (int j=0;j<i%77;++j) input.push_back(char((i*77+j*13)%255+1));
        if (i%3==1) input+="\'\\\"";
        if (i%3==2) input+="\n\t\r";
        std::puts(vm.Quote(input.c_str()).c_str());
        value=i+0x1234;
        std::string bad(600,'z');
        choice=i%53==17 ? bad.c_str() : choices[i%16];
        std::string name;
        switch (i%7) {
            case 0:name="@/lua/test.lua"; break;
            case 1:name="=named";break;
            case 2:name="--compiled\nchunk";break;
            case 3:name="@/path/"+std::string(i%600+1,'x')+"/test.lua";break;
            case 4:name=std::string(i%600+1,'y')+"\nfoo";break;
            default:name="@other";
        }
        const std::string script=
            "local function probe() \n"
            "  local ok,e=pcall(test)\n"
            "  return ok,e\n"
            "end\n"
            "local function rec(n)\n"
            "  if n==0 then return probe() end\n"
            "  local ok,e=rec(n-1)\n"
            "  return ok,e\n"
            "end\n"
            "ok,msg=rec("+std::to_string(i%13)+")";
        vm.Run(script.c_str(),name.c_str());
        std::printf("value %d\n",value);
    }
    return 0;
}
} // namespace diag
