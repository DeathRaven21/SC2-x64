#pragma once
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

namespace uimessage {
using U=unsigned;
inline void Check(bool ok) { if (!ok) std::abort(); }
constexpr const char script[]=R"(
unit={id='unit'}
__blueprints={[7]={id='bp'}}
function import(path)
    if broken then error('import') end
    result=result..'['..path..']'
    return {
        ReceiveChat=function(sender,message,...)
            if fail then error('message') end
            result=result..'msg('..tostring(sender)..','..type(message)..','
            if type(message)=='table' then
                result=result..message.text..'/'..tostring(message.nested.ready)
            else result=result..tostring(message) end
            result=result..','..select('#',...)..')'
        end,
        OnDetectAdjacencyBonus=function(u,bp,...)
            if fail then error('adjacency') end
            result=result..'adj('..tostring(u==unit)..','..tostring(bp==__blueprints[7])..','..select('#',...)..')'
            return response
        end
    }
end
)";
struct Trial {
    U i;
    const char* Sender() const {
        const char* names[]={"","Player","a player with a longer display name","%s"};
        return names[i/9%4];
    }
    std::string Begin() const {
        const char* values[]={"true","false","nil","0","1","''","{}","'false'"};
        return std::string("result='' response=")+values[i/3%8];
    }
    std::string Message() const {
        std::string data;
        auto text=[&](const std::string& s) { data+=char(1);data+=s;data+=char(0); };
        switch (i%9) {
        case 0:data+=char(2);break;
        case 1:case 2:data+=char(3);data+=char(i%2);break;
        case 3:{
            float value=float(int(i)-17)*.125f;
            data+=char(0);
            data.append(reinterpret_cast<const char*>(&value),4);
            break;
        }
        case 4:text("");break;
        case 5:text("msg "+std::to_string(i));break;
        case 6:text(std::string(i%157+31,'X'));break;
        default:
            data+=char(4);
            text("nested");data+=char(4);text("ready");data+=char(3);data+=char(i%2);data+=char(5);
            text("text");text("value "+std::to_string(i));data+=char(5);
        }
        return data;
    }
};
template<class Driver> int Cases(int argc,char** argv) {
    Driver d;
    U count=argc>1?U(std::atoi(argv[1])):512;
    for (U i=0;i<count;++i) {
        Trial t{i};
        d.Begin(t);
        d.Receive(t.Sender(),t.Message());
        bool ok=d.Detect();
        std::printf("%u %d %s\n",i,ok,d.Result().c_str());
    }
    return 0;
}
} // namespace uimessage