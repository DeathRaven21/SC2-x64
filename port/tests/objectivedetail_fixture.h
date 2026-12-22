#pragma once
#include "objectivepanel_fixture.h"

namespace objectivedetail {
using namespace objectivepanel;
inline constexpr const char* codes[]{"CA","CB","CC","CL","CS","IA","IB","IC","IL","IS",
                                     "UA","UB","UC","UL","US","ua","Unknown","XX",""};
inline std::string Code(int i) { return std::string(codes[i%19])+"101"; }
inline std::string Goal(U i,int k,int kind) {
    std::string result="SetObjectives({"+Key(k)+"={type='";
    result+=((i+k)%3?"Primary":"Secondary");
    result+="',description='Full description "+Key(k)+"',title='Task "+std::to_string(k)+
            "',progress='(1/4)',complete='incomplete',";
    if ((i+k)%4) result+="actionImage='/icons/task_"+std::to_string(k)+".dds',";
    result+="targets={";
    if (kind==1) result+="{Type='Timer',Time=20}";
    if (kind==2) result+="{Type='Invalid'}";
    if (kind>=3) {
        for (int j=0;j<kind-2;++j) result+="{Type='Research',Name='R"+std::to_string(j)+
                                          "',Value='"+Code(int(i)+j)+"'},";
    }
    return result+"}}})";
}
constexpr const char layout[]=R"(
function import(path)
    local t={}
    for faction,n in pairs({U='UEF',I='ILLUMINATE',C='CYBRAN'}) do
        for type,s in pairs({A='AIR',B='STRUCTURES',C='COMMANDER',L='LAND',S='NAVAL'}) do
            local id=faction..type..'101'
            local name=n..'_'..s
            t[name]={[id]={icon='/'..name..'/'..id..'.dds'}}
        end
    end
    return {research_layout=t}
end
)";
inline void Refresh(int index,bool value) { std::printf(" R%d:%u",index,value); }
inline void Open() { std::printf(" open"); }
inline void ClosePanel() { std::printf(" close"); }
inline constexpr U ids[]{123,456,123,123,0xffffffffu};
inline void Category(const char* suffix) { std::printf(" type:%s",suffix); }
inline void Built(const std::string& group,bool force) { std::printf(" tree:%s/%u",group.c_str(),force); }
inline U Id(const std::string& name) {
    std::printf(" tech:%s",name.c_str());
    return (name.size()%4==0)?456:name[0]=='C'?123:name[0]=='U'?0xffffffffu:99;
}
inline void Focus(int index) { std::printf(" focus:%d",index); }
inline void Flags(U mask,U dirty,int count,int selected) {
    std::printf(" f%02x/%x/%d/%d",mask,dirty,count,selected);
}
template<class Probe> int Test(int argc,char** argv) {
    U trials=argc>1?U(std::atoi(argv[1])):256;
    for (U i=0;i<trials;++i) {
        std::printf("%u",i);
        Probe p(i);
        p.Run(layout);
        p.Initialize();
        int k=int(i%4),kind=int((i/4)%7);
        for (int j=0;j<4;++j) p.Run(Goal(i,j,j==k?kind:(kind+j)%3));
        if (kind>=3 && i%3==1)
            p.Run("SetObjectivesUpdate({{tag='"+Key(k)+"',updateField='target',updateData="
                  "{Type='Research',Value='"+Code(int(i))+":active:(3/4)'}}})");
        p.Tick(.5f,false,false);
        auto perform=[&](int action,int index,int button=1) {
            std::printf(" A%d",action);
            p.Event(action,index,button);
            p.Dump();
        };
        perform(3,Button+k);
        perform(4,Button+k);
        perform(0,Button+k,2);
        perform(3,Button+(k+1)%4);
        perform(6,Close,2);
        perform(6,Close);
        perform(0,Button+k);
        perform(0,Button+k);
        perform(2,Arrow,i&1?1:2);
        p.Allow();
        perform(0,Button+k);
        p.Run(Change(k,"progress","(2/4)"));
        p.Tick(.125f,false,false);
        p.Dump();
        if (kind>=3) {
            int row=int(i%unsigned(std::min(kind-2,3)));
            perform(5,Row+row,2);
            perform(5,Row+row);
            perform(0,Button+k,3);
        } else perform(1,Zoom,2);
        perform(6,Close);
        p.Run(Change(1,"complete","complete"));
        perform(3,Button+3);
        perform(0,Button+3);
        p.Stop();
        std::puts("");
    }
    return 0;
}
} // namespace objectivedetail