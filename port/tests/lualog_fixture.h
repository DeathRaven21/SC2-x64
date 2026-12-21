#pragma once
#include <cstdio>
#include <cstdlib>
#include <string>

namespace lualog {
inline void Check(bool ok) { if (!ok) std::abort(); }
inline void Emit(char channel,const char* line) {
    std::printf("%c[",channel);
    for (;*line;++line) std::printf("%02x",unsigned(static_cast<unsigned char>(*line)));
    std::puts("]");
}
inline void Metadata(const char* name,const char* category,const char* help) {
    std::printf("%s|%s|%s\n",name,category,help);
}

template<class VM>
static int Run(unsigned count) {
    VM vm;
    vm.Direct();
    vm.Run(R"lua(
        print()
        LOG('')
        print('\n\nA\n')
        LOG('\t','a\tb','\\','%%','\001\n\t\n')
        print('left\000right','ab%%cd',false,true,nil)
        LOG(string.char(32,127,128,255),123,4.125)
        local original=tostring
        function exercise(i)
            local n=0
            tostring=function(x)
                n=n+1
                if type(x)=='table' then return '<obj>' end
                if type(x)=='function' then return '<fn>' end
                if x==nil then return 777 end
                return original(x)
            end
            local prefix=string.rep('x',i%19)
            print(prefix,'a','b',true,false,{},nil,exercise,i)
            LOG(prefix..'\t\001',string.rep('M',i%63),{},nil)
            WARN(false,exercise,i)
            SPEW(true,{},'abc')
            assert(n==11)
            print(string.char(1+i%31),prefix,string.rep('y',i%9)..'\t')
            LOG(string.char(127+i%129)..'%%',i/8,-i)
            n=0
            tostring=function(x) n=n+1 tostring=original return 'changed' end
            LOG(true,false,{},nil,i)
            assert(n==4)
            tostring=original
        end
    )lua");
    for (unsigned i=0;i<count;++i) vm.Run("exercise("+std::to_string(i)+")");
    return 0;
}
} // namespace lualog
