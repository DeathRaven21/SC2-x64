#pragma once
#include <cstdio>
#include <cstdint>
#include <cstdlib>
#include <string>
#include <cstring>

namespace luatasks {
using U=std::uint32_t;
inline void Check(bool ok) { if (!ok) std::abort(); }

static const char* init=R"lua(
collectgarbage('stop')
marks=''
event={}
local function note(x) marks=marks..'/'..tostring(x) end
function create(i,mode)
    task=ForkThread(function(a,b,c,d,e)
        note(a)
        note(b)
        note(c==nil)
        note(d==event)
        note(e==marks)
        if mode==0 then
            note('done')
        elseif mode==1 then
            note(SuspendCurrentThread())
            note('resumed')
        elseif mode==2 then
            note(WaitFor(d))
            note('event')
        elseif mode==3 then
            child=ForkThread(function(a,b)
                note('nested')
                note(a)
                note(b)
                SuspendCurrentThread()
                note('nestedresumed')
            end,a+1,b)
            note('parent')
        elseif mode==4 then
            note(CurrentThread()==task)
            note(CurrentThread()==CurrentThread())
            note(type(CurrentThread()))
        elseif mode==5 then
            note('kill')
            KillThread(task)
            note('after')
        elseif mode==6 then
            WaitFor(event)
            note('cancelled')
        elseif mode==7 then
            SuspendCurrentThread()
            note('cancelled')
        elseif mode==8 then
            error('abort')
        elseif mode==9 then
            return -5
        elseif mode==10 then
            return '4'
        elseif mode==11 then
            return 2.6
        elseif mode==12 then
            note('first')
            WaitFor(d)
            note('immediate')
        elseif mode==13 then
            note('killed before start')
        elseif mode==14 then
            note('retry')
            WaitFor(d)
            note('finish')
        elseif mode==15 then
            note('before')
            local resumed=SuspendCurrentThread()
            note(resumed)
            WaitFor(d)
            note('both')
        elseif mode==16 then
            local x,y=delay(3.75,'return')
            note(x)
            note(y)
        elseif mode==17 then
            delay('2')
            note('after string')
        elseif mode==18 then
            delay(-2.5)
            note('after negative')
        elseif mode==19 then
            note(delay(0))
            note(delay(1))
        elseif mode==20 then
            task2=ForkThread(function() note('sibling') WaitFor(d) note('sibling.done') end)
            WaitFor(d)
            note('parent.done')
        elseif mode==21 then
            note(WaitFor(d._c_object))
            note('holder')
        elseif mode==22 then
            note(delay(-0.2))
            note(delay(4))
        elseif mode==23 then
            note('first')
            delay(8)
            note('later')
        end
    end,i,'a'..i,nil,event,marks)
    assert(type(task)=='thread')
    if mode==13 then KillThread(task) end
end
)lua";

template<class VM>
static int Run(unsigned n) {
    {
        VM vm;
        vm.Run("types={false,2,'3',{},function() end,math.abs,CurrentThread()}");
        vm.Values();
    }
    VM::Counts();
    // Repeated waits used by stock victory, score and stats sync threads.
    // Compare every resume with the original scheduler, including the first
    // tick and the countdown just after yielding a second time.
    {
        VM vm;
        vm.Run(init);
        vm.Attach();
        vm.Run(R"lua(
            tick=0
            local function repeatAt(name,interval)
                while tick<=30 do
                    marks=marks..'/'..name..tick
                    delay(interval)
                end
            end
            task=ForkThread(repeatAt,'v',1)
            ForkThread(repeatAt,'s',5)
            ForkThread(repeatAt,'r',10)
        )lua");
        for (int tick=1;tick<=40;++tick) {
            vm.Run("tick="+std::to_string(tick));
            vm.Tick();
            vm.Show();
        }
        vm.Run("assert(string.find(marks,'/r28') and string.find(marks,'/s29') and string.find(marks,'/v30'))");
        std::puts("");
    }
    VM::Counts();
    for (unsigned i=0;i<n;++i) {
        unsigned mode=i%24;
        {
            VM vm;
            vm.Run(init);
            vm.Attach();
            vm.Run("create("+std::to_string(i)+","+std::to_string(mode)+")");
            if (mode==12) vm.Set();
            std::printf("%u ",i);
            vm.Show();
            for (int tick=0;tick<6;++tick) {
                vm.Tick();
                vm.Show();
                // A numeric return schedules a retry even when the Lua
                // function has returned. Cancel before the legacy VM
                // would treat that number as a function pointer.
                if (tick==0 && mode==11) vm.Run("KillThread(task)");
                if (tick==0 && mode==14) vm.Run("ResumeThread(task)");
                if (tick==1 && (mode==1 || mode==15)) vm.Run("ResumeThread(task)");
                if (tick==1 && mode==3) vm.Run("ResumeThread(child)");
                if (tick==1 && (mode==6 || mode==7)) vm.Run("KillThread(task)");
                if (tick==3) vm.Set();
            }
            vm.Run("KillThread(nil) KillThread(task) ResumeThread(task)");
            vm.Tick();
            vm.Show();
            std::puts("");
        }
        VM::Counts();
    }
    return 0;
}
} // namespace luatasks
