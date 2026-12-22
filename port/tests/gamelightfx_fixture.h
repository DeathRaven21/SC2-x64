#pragma once
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

namespace gamelightfx {
using U=unsigned;
inline void Check(bool value) { if (!value) std::abort(); }
inline U Bits(float value) {
    U word;
    std::memcpy(&word,&value,4);
    return word;
}
inline unsigned mode;
inline bool Disabled() { std::printf(" ?"); return mode==1; }
inline bool Open() { std::printf(" O"); return mode!=2; }
inline int Initialize() { std::printf(" I"); return mode==3?9:0; }
inline void Close() { std::printf(" C"); }
inline void Reset() { std::printf(" R"); }
inline void Release() { std::printf(" X"); }
inline void Update() { std::printf(" U"); }
inline void Light(U mask,U color) {
    Check(mask==0x07ffffff);
    std::printf(" L%08x",color);
}
inline void Log(const char* text) { std::printf(" [%s]",text); }
inline void State(bool enabled,U current,U base,U loops,bool active,U index,U ms,U count,U size) {
    std::printf(" %u.%08x.%08x:%x.%u.%u.%x.%u.%u",U(enabled),current,base,
                loops,U(active),index,ms,count,size);
}
inline void Item(U duration,U color) { std::printf(":%x.%08x",duration,color); }
inline void Color(U r,U g,U b,U a,U packed) {
    std::printf(" (%u,%u,%u,%u)%08x",r,g,b,a,packed);
}
constexpr const char* setup=R"lua(
local long={loops=0}
local colors={'default','red','012345','AABBCCDD','green','00ffff','zzzzzz','bad'}
for i=1,14 do long['item_'..i]={duration=(i-3)/8,color=colors[(i-1)%8+1]} end
definitions=setmetatable({
    flash={loops=1,item_1={duration=9.5,color='red'}},
    repeat_twice={loops=2,item_1={duration=0.25,color='default'},
                  item_2={duration=0.0,color='FF990011'},item_3={duration=-1,color='123456'}},
    gap={loops=-1,item_1={duration=0.5,color='00ff00'},item_3={duration=9,color='red'}},
    empty={loops=4},['variable_list_of_items']=long,
    once={loops=1,item_1={duration=1.25,color='Default'},item_2={duration=4,color='11AAgg'}},
    ['42']={loops=2,item_1={duration=0,color='AAbbCCdd'}}
},{__index=function() error('expected a raw lookup') end})
calls=0
function import(path)
    assert(path=='/lua/common/LightFX.lua')
    calls=calls+1
    return {lightfx=definitions}
end
)lua";
template<class Test> int Run(int argc,char** argv) {
    Test test;
    U count=argc>1?U(std::atoi(argv[1])):256;
    for (U i=0;i<count;++i) {
        std::printf("%u",i);
        mode=i%9;
        U a=0xff201164u+i*0x99334411u;
        test.Begin();
        test.Dump(false);
        test.Pack(a);
        test.Default(a);
        test.Set(~a);
        test.Dump(false);
        test.Init();
        test.Reset();
        test.Dump(false);
        test.Set(a);
        test.Restore();
        test.Set(~a);
        constexpr const char* names[]={"flash","repeat_twice","gap","variable_list_of_items","once","42"};
        test.Start(names[(i/2)%6]);
        test.Dump(true);
        test.Default(~a);
        test.Start("empty");
        test.Start("missing");
        constexpr float deltas[]={0.f,-0.125f,0.0625f,0.125f,0.25f,0.5f,4.f,25.f};
        for (U j=0;j<11;++j) {
            test.Tick(deltas[(i+j)%8]);
            if (j==3 && (i&8)) test.Stop();
            if (j==4 && (i&16)) {
                mode=0;
                test.Init();
            }
            if (j==5 && (i&32)) test.Start(names[(i+1)%6]);
            if (j==7 && (i&64)) test.Start("once");
            if (j==0 || j==3 || j==5 || j==10) test.Dump(false);
        }
        if (i&1) test.Stop();
        test.End();
        std::puts("");
    }
    return 0;
}
} // namespace gamelightfx
