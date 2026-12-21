#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iterator>
#include <memory>
#include <string>

namespace cmdscript {
using U=std::uint32_t;
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"script check %d\n",line);std::abort(); }
}
inline void Show(U v) { std::printf("%x,",v); }
inline U Bits(float value) { U u;std::memcpy(&u,&value,4);return u; }
inline std::string source=R"(
unit={key=23}
local base=moho.ScriptTask_Methods
local function class(kind)
  local c={}
  setmetatable(c,{__index=base})
  c.__index=c
  function c:OnCreate(d)
    assert(self:GetUnit()==unit and d==data)
    self.d=d
    self.i=0
    log=log..'C'..kind..d.n..';'
    instance=self
    self:SetAIResult(d.begin)
  end
  function c:TaskTick()
    self.i=self.i+1
    local d=self.d
    log=log..'T'..self.i..self:GetUnit().key
    if self.i==1 then
      if d.move==1 then LUnitMove(self,d.target)
      elseif d.move==2 then LUnitMoveNear(self,d.target,d.radius) end
    end
    self:SetAIResult(d.result)
    return d.delay
  end
  function c:OnDestroy()
    log=log..'D'..self:GetUnit().key
    if self.d.finish then self:SetAIResult(self.d.finish) end
  end
  return c
end
local fallback=class('F')
local regular=class('R')
local stateful=class('S')
local disabled=class('D')
disabled.TaskTick=false
local empty=class('E')
empty.TaskTick=nil
local imported=setmetatable({},{__index={Inherited=regular}})
function import(path)
  log=log..'I'..path..';'
  if path=='/lua/sim/tasks/ScriptTask.lua' then return {ScriptTask=fallback} end
  if path=='/lua/sim/tasks/Regular.lua' then return {Regular=regular} end
  if path=='/lua/sim/tasks/Inherited.lua' then return imported end
  if path=='/lua/sim/tasks/VeryLongNameForAScriptTask.lua' then return {VeryLongNameForAScriptTask=stateful} end
  if path=='/lua/sim/tasks/Disabled.lua' then return {Disabled=disabled} end
  if path=='/lua/sim/tasks/Empty.lua' then return {Empty=empty} end
  return {}
end
function beginCase(n)
  log=''
  instance=nil
  local names={'Regular','Disabled','VeryLongNameForAScriptTask','Inherited','Empty','Missing','Regular'}
  local mode=n%8
  local delays={1,0,-1,-2,-3,-4,14.75,'3.9',false,0.75,-2.75}
  data={n=n,TaskName=names[mode+1],begin=n%4,result=math.floor(n/5)%4,
        delay=delays[1+n%12],move=math.floor(n/8)%3,radius=(n%47)*0.125,
        target={Type='position',Position={(n%35)*0.75,4,72-(n%53)*0.5}}}
  local id=math.floor(n/24)%4
  if id==1 then data.target={Type='EnTiTy',EntityId='139'} end
  if id==2 then data.target={Type='entity',EntityId='438'} end
  if n%5==1 then data.finish=n%3 end
  if mode==6 then
    data.TaskName=nil
    setmetatable(data,{__index={TaskName='Regular'}})
  end
end
)";
template<class Host> int Run(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):512;
    bool supplied=argc>3;
    if (supplied) {
        std::ifstream f(argv[3],std::ios::binary);
        Check(bool(f));
        source.assign(std::istreambuf_iterator<char>(f),{});
        Check(!source.empty());
    }
    auto w=std::make_unique<Host>();
    for (U i=0;i<n;++i) {
        std::printf("%u ",i);
        w->Start("beginCase("+std::to_string(i)+")");
        if (supplied) {
            for (U k=0;k<1024;++k) {
                int result=w->Tick();
                if (result==-1 || (i%6==5 && k==2)) break;
                Check(k<1023 && (result==0 || result==1));
            }
        } else {
            w->Tick();
            w->Notify(i%3!=1);
            w->Tick();
        }
        w->Drop();
    }
    if (!supplied) { w->Fault();std::puts(""); }
    return 0;
}
} // namespace cmdscript
