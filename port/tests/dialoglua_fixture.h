#pragma once
#include "uidialog_fixture.h"

namespace dialoglua {
using uidialog::Check;
using uidialog::U;
inline std::string Script(unsigned i) {
    const char* flags[]={"",",true",",false",",nil",",0",",''",",{} ",",false,12345"};
    const char* labels[]={"'left'","''","'many words make a long caption'","'a\\000b'","45"};
    const char* actions[]={"'ExitGame'","'RestartGame'","'CampaignSummary'","'exitgame'","''",
                            "'RestartGameLater'","'ExitGame\\000tail'","99"};
    std::string out="seen='' ";
    if (i%4) out+="LOC=function(s) seen=seen..'|'..s return '('..seen..')' end ";
    else out+="LOC=nil ";
    out+="local v=UIShowDialog('body'";
    for (int n=0;n<3;++n) {
        out+=',';
        out+=labels[(i/3+3*n)%5];
        out+=',';
        out+=actions[(i/7+n)%8];
    }
    out+=flags[(i/8)%8];
    out+=") result=seen..'='..(type(v)=='table' and 'table' or tostring(v))";
    return out;
}
inline std::string Message(U i) {
    const char* values[]={"'waiting'","45","''","'line 1\\nline 2'","'one\\000two'","'long body with spaces'"};
    const char* rest[]={"",",true",",nil",",434",",false,{}",",false,42,'result'"};
    return std::string("seen='' local v=UIShowDialogMsg(")+values[i%6]+rest[i/6%6]+
           ") result=seen..'='..(type(v)=='table' and 'table' or tostring(v))";
}
inline std::string Hide(U i) {
    const char* args[]={"","nil","true","'last'","33","false,{}"};
    return std::string("local v=UIHideDialog(")+args[i%6]+") result=type(v).."+
           "((type(v)=='table' or type(v)=='function') and '' or tostring(v))";
}
template<class Probe> int Run(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):512;
    for (U i=0;i<count;++i) {
        std::printf("%u",i);
        Probe p({i});
        p.Run(i,Script(i));
        std::puts("");
    }
    return 0;
}
} // namespace dialoglua
