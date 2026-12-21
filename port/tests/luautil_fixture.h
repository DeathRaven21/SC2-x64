#pragma once
#include <cstdlib>
#include <cstdio>
#include <cstring>
#include <string>

namespace util {
inline void Check(bool ok) { if (!ok) std::abort(); }
inline bool Info(const char* name) {
    std::printf("vfs %s\n",name);
    return *name=='/';
}
inline void Metadata(const char* name,const char* category,const char* help) {
    std::printf("%s %s %s\n",name,category,help);
}
template<class VM> int Run(int n) {
    VM vm;
    vm.Console();
    vm.Run(R"(
      local names={false,42,'word',nil,{},STR_itox}
      function record(v) received=v end
      function import(k)
        importKey=k
        expected=names[(case%6)+1]
        return expected,'discarded'
      end
      function utility(i)
        case=i
        local input={'','A\195\169BC','\240\159\146\169x\128','ab\000cd','\128\191\128x','\226\130\172\195\169z','simple','0123456789abcdefghijk'}
        local split={'  a b  c ','a,,b:c,','a b,,','',',,,','1,22:333','a\000b','a,b c,d:e',123456,'longer-than-small-string,tail'}
        local delims={' ', ',:', '', 'abc', 'a\000b', ', ', 2}
        local hex={'A23f','0xFF','9Q3','ffffffff','80000000','+23','-1','123456789',42,'','7fff\000A'}
        local values={0,-1,1234.875,-42.9,4294967296,'123','-55',false,{},'hello',1/0,0/0}
        local function sel(list,m) return list[(m%#list)+1] end
        local x=sel(input,i)
        local tokens=STR_GetTokens(sel(split,i),sel(delims,math.floor(i/10)))
        local s=''
        for j=-1,6 do s=s..'|'..tostring(tokens[j]) end
        local start=(math.floor(i/8)%9)+1
        local count=(math.floor(i/72)%7)
        local function sub(a,b) return STR_Utf8SubString(x,a,b) end
        out=GetVersion()..':'..tostring(STR_xtoi(sel(hex,i)))..':'..STR_itox(sel(values,i))
           ..':'..STR_itox()..':'..STR_Utf8Len(x)..':'..sub(start,count)..':'..sub('2.7',2)..':'..sub(1,-1)
           ..':'..sub(1)..':'..tostring(exists((i%2==0 and '/maps/' or 'none/')..i))
           ..':'..#tokens..s
      end
    )");
    for (int i=0;i<n;++i) {
        auto key="module_"+std::to_string(i);
        vm.Run("utility("+std::to_string(i)+")");
        vm.Output();
        vm.Import(key.c_str());
        vm.Run("assert(importKey=='"+key+"' and expected==received)");
        std::printf("direct=%d\n",vm.Exists(i%3 ? key.c_str() : "/test.txt"));
    }
    return 0;
}
} // namespace util
