#pragma once
#include <cstdio>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <string>
#include "float_fixture.h"

namespace wldui {
using U=std::uint32_t;
#define CheckUI(ok) do { if (!(ok)) { std::fprintf(stderr,"wldui line %d\n",__LINE__);std::abort(); } } while (false)

inline constexpr char intro[]=R"(
result=''
local function log(s) result=result..s end
events={
    StartLoadingDialog=function(self,name) log(self.id..name) end,
    UpdateLoadingDialog=function(self,t) log(t==.25 and 'u' or '?') end,
    StopLoadingDialog=function(self) log('s');return self.answer,not self.answer end,
    StartWaitingDialog=function(self) log('w') end,
    UpdateWaitingDialog=function(self,t) log(t==-.125 and 'v' or '?') end,
    StopWaitingDialog=function(self) log('x') end,
    GetPrefetchTextures=function(self) log('g');return self.names,'ignored' end,
    CreateGameInterface=function(self,flag) log(flag==true and 'Y' or flag==false and 'N' or '?') end,
    OnStart=function(self) log('o') end,
    DestroyGameInterface=function(self) log('d') end,
    CreateNewUI=function(self) log('c') end,
    PostNewUIInit=function(self) log('p') end
}
function create(id)
    local item=setmetatable({id=id},{__index=events})
    log(InternalCreateWldUIProvider(item)==item and '+' or '-')
    log(IsDestroyed(item) and '?' or '!')
    return item
end
function verify(item) log(IsDestroyed(item) and 'z' or 'a') end
)";
inline constexpr const char* values[]={
    "active.answer=false","active.answer=true","active.answer=nil",
    "active.answer=0","active.answer='false'","active.answer={}",
    "active.StopLoadingDialog=false","active.StopLoadingDialog=function(self) end"
};
inline constexpr const char* textures[]={
    "active.names={a='z.dds',b='a.dds',c='z.dds',d='textures/long/prefetch_name.dds'}",
    "active.names={'B.dds','a.dds','missing.dds',42,'b.dds'}",
    "active.names={}","active.names=nil","active.names='file.dds'",
    "active.names={'last.dds'}","active.GetPrefetchTextures=false"
};
inline bool Requested(const char* name) {
    std::printf("%s ",name);
    return std::strcmp(name,"missing.dds")!=0;
}
inline void Form(const char* name,const char* category,const char* help) {
    std::printf("%s [%s] %s\n",name,category,help);
}
inline void Status(bool yes) { std::putchar(yes?'y':'n'); }

template<class Session> int Run(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):256;
    Session vm;
    vm.Script(intro);
    for (U j=0;j<n;++j) {
        std::printf("provider %u ",j);
        vm.Script("result='' active=create('A')");
        vm.Script(values[j%8]);
        vm.Script(textures[j%7]);
        if (j%13==3) vm.Script("active.OnStart=false active.UpdateWaitingDialog=false");
        if (j%17==5) vm.Script("setmetatable(active,nil)");
        vm.Exercise(j);
        if (j&1) {
            vm.Script("old=active active=create('B')");
            vm.Script("verify(old) verify(active)");
        }
        vm.Destroy();
        vm.Script("verify(active)");
        std::printf(" %s\n",vm.Result().c_str());
    }
    return 0;
}
} // namespace wldui
