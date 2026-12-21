#pragma once
#include <cstdio>
#include <cstdlib>
#include <string>

namespace luabinder {
inline void Check(bool ok) { if (!ok) std::abort(); }
inline std::string Path(unsigned i) {
    if (i%5==0) return "Root";
    if (i%5==1) return ".Root.";
    if (i%5==2) return "NS.LongNamespaceThatForcesHeapStorage.Derived";
    if (i%5==3) return "NS.X..Y";
    return "NS.X.Base.Derived"+std::to_string(i);
}
inline std::string GetPath(const std::string& path) {
    std::string result="_G";
    for (std::size_t i=0;;) {
        auto j=path.find('.',i);
        result+="['"+path.substr(i,j-i)+"']";
        if (j==std::string::npos) return result;
        i=j+1;
    }
}

template<class VM>
static int Run(unsigned count) {
    for (unsigned i=0;i<count;++i) {
        std::string path=Path(i);
        VM vm(path);
        Check(vm.Try("NS=setmetatable({},{__index=function() error('bad read') end,"
                      "__newindex=function() error('bad write') end})"));
        Check(vm.Top()==0);
        for (unsigned j=1;j<=i%4+1;++j) {
            vm.Apply();
            Check(vm.Top()==1);
            std::string test="local c="+GetPath(path)+R"lua(
                assert(c==Derived and Alias==c)
                assert(c.__index==c and c[1]==Parent and Parent.__index==Parent)
                assert(c:test(55)==55 and echo('x')=='x')
                assert(select('#',echo())==0)
                calls=(calls or 0)+1
                assert(c[calls]==Parent)
                assert((newcalls or 0)==calls-1)
                if calls==1 then
                    setmetatable(c,{__newindex=function(t,k,v)
                        newcalls=(newcalls or 0)+1
                        rawset(t,k,v)
                    end})
                end
                c.test=nil
                return 'one',calls,echo(5)
            )lua";
            Check(vm.Try(test));
            Check(vm.Top()==1);
            for (auto* bad:{"local = nil","error('fail')","error({k=7})","return nil()"})
                Check(!vm.Try(bad) && vm.Top()==1);
            Check(vm.Try("assert(calls=="+std::to_string(j)+")") && vm.Top()==1);
            std::printf("%u/%u %s %d\n",i,j,path.c_str(),vm.Top());
        }
    }
    return 0;
}
} // namespace luabinder
