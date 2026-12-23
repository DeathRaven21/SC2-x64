#pragma once
#include "saveloadfiles_fixture.h"

namespace saveloadinput {
using namespace saveloadfiles;
inline bool HasWorld() { return i%7!=5; }
inline int Total() { return 9+int(i%14); }
inline int First() { return i%5==0?0:int(i%unsigned(Total()-8)); }
inline int Row() { return i%5==0?0:i%5==1?8:int(i%9); }
inline bool Enabled() { return i%4!=2; }
inline int Move() {
    int values[]{-32768,7849,7850,-7849,-7850,0,32767};
    return values[i%7];
}
inline std::string NameAt(int j) { return "selection0"+std::to_string(j+1); }
inline std::string KeyAt(int j) { return "key0"+std::to_string(j+1); }
inline std::string LabelAt(int j) {
    return (j%2?"folder\\AB.":"A very long title.")+std::to_string(j)+".sav";
}
inline constexpr const char* choices[]{"First save","Player slot name (copied)","Three.sav"};
inline std::string Script() {
    return "available="+std::string(i%3?"true":"false")+
        "; scenario={description='"+(i%2?"SC2_CA_U01":"COOP_CA_Z19")+"'}"+R"(
result=''
function LOC(t) result=result..'loc('..t..')' return 'Title ('..t..')' end
function import(path)
    if path=='/lua/user/prefs.lua' then return {GetCurrentProfile=function() return {Name=profile} end} end
    result=result..'import('..path..')'
    if available then return {OPERATION_NAME='<LOC Mission>New mission'} end
end
)";
}
inline void Action(const char* action,const std::string& text) {
    std::printf(" %s[%s]",action,text.c_str());
}
inline void State(int row,int first,const std::string& text,const std::string& name) {
    std::printf(" %d.%d edit[%s] name[%s]",row,first,text.c_str(),name.c_str());
}
inline void Refreshed(int row,int state) { std::printf(" refresh%d=%d",row,state); }
inline void Populate() { std::printf(" list"); }
inline void Close() { std::printf(" close"); }
template<class Probe> int Run(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):256;
    for (i=0;i<n;++i) {
        std::printf("%u",i);
        Probe p;
        Action("suggest",p.Suggest());
        p.Pick(Row(),First());
        Action("key",p.Key(false));
        Action("name",p.Key(true));
        p.Send(3,0);
        p.Send(0,i%3);
        p.Send(1,(i>>2)%3);
        p.Send(2,(i>>4)%3);
        p.Send(4,0,12,0,1,Move(),i%2?32767:-32768);
        p.Dump();
        p.Pick(8,First());
        p.Send(4,0,i%4?12:13,0,i%3?1:2,16500,-32768);
        p.Dump();
        p.Pick(0,First());
        p.Send(4,0,12,0,1,-17000,32767);
        p.Dump();
        p.Pick(Row(),First());
        p.Send(5,0,16,4);
        p.Dump();
        if (HasWorld() || Row()+First()>0) {
            p.Pick(Row(),First());
            p.Send(5,0,16,2);
            p.Dump();
        }
        p.Send(5,0,16,3);
        p.Send(5,0,16,5);
        p.Send(5,0,13,2);
        p.Finish();
    }
    return 0;
}
} // namespace saveloadinput
