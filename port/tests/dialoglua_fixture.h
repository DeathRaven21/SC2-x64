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