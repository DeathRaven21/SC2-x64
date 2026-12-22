#pragma once
#include "maui_host.h"

namespace mauitest {
inline constexpr char focusScript[]=R"(
local mode,data,original
local command={}
function begin(name,kind)
  result=''
  mode=({'order','order','build','Order','order','order','','a long command mode value'})[kind+1]
  data={name=name,id=43}
  if kind==1 then data=123 end
  if kind==4 then data=nil end
  original=data
end
function replace(kind)
  if kind==1 then mode='ping' data={name='RULEUCC_Move'} end
  if kind==2 then mode='build' data=9 end
  if kind==3 then mode='order' data={name='RULEUCC_Repair'} end
  if type(original)=='table' then original.id=47 end
end
function command.GetCommandMode()
  result=result..'G'..tostring(mode)..'.'..type(data)..';'
  return mode,data
end
function command.StartCommandMode(name,t)
  assert(name=='order' and t==original)
  result=result..'S'..t.name..t.id..';'
  mode=name data=t
end
function command.EndCommandMode(cancel,...)
  assert(cancel==false and select('#',...)==0)
  result=result..'E;'
  mode='' data=nil
end
function import(path)
  assert(path=='/lua/ui/game/commandmode.lua')
  return command
end
)";
struct FocusPlan {
    U i;
    bool captured,disabled,active,controller;
    U mask,slot;
    const char* name;
    std::string init,replace;
    explicit FocusPlan(U n):i(n),captured(n&1),disabled(n&2),active(n%5!=1),
        controller(n%11==3),mask(n%3==0?0:n%3==1?~0u:0x41),slot((n/7)%11) {
        const char* commands[]{"RULEUCC_Move","RULEUCC_Attack","RULEUCC_Repair","RULEUCC_Sacrifice",
                               "RULEUCC_RetaliateToggle","RULEUCC_Teleport","RULEUCC_Ability","RULEUCC_Jump"};
        name=commands[(n/3)%8];
        init="begin('"+std::string(name)+"',"+std::to_string(n%2?(n/47)%8:0)+")";
        replace="replace("+std::to_string((n/131)%4)+")";
    }
};
inline void PointerMoved(int x,int y) { std::printf(" p%d/%d",x,y); }
inline void FocusState(bool active,bool captured,bool visible,bool dirty,bool saved,const char* name) {
    std::printf(" [%d%d%d%d%d:%s]",int(active),int(captured),int(visible),int(dirty),int(saved),name);
}
template<class Host> int FocusCases(int argc,char** argv) {
    Host host;
    U n=argc>1?U(std::atoi(argv[1])):1024;
    for (U i=0;i<n;++i) {
        FocusPlan p(i);
        std::printf("%u",i);
        host.Begin(p);
        std::printf(" %d",host.Allow(false));
        host.Lose();
        host.Show();
        host.Lose();
        if (i%13==5) std::printf(" %d",host.Allow(true));
        else if (i%19==7) host.Clear();
        host.Replace(p);
        host.Gain();
        host.Show();
        host.Gain();
        std::printf(" %d",host.Allow(true));
        host.Show();
        host.Finish();
        std::puts("");
    }
    return 0;
}
} // namespace mauitest
