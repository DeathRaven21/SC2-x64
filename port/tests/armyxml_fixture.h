#pragma once
#include "freshproduction_fixture.h"

namespace armyxml {
using namespace freshproduction;
struct Trial : Plan {
    U n;
    std::string prefix;
    explicit Trial(U i):Plan(i,false,nullptr),n(i) {
        count=1+n%3;
        if (n%2) teamOptions+="setup0.PlayerName='Long & <test> player name'\n";
        if (n%3) prefix.assign(n%5?2:20,' ');
        if (n%17==0) prefix="\t";
        records.insert(records.find("Source="),"Description='Small & tall',");
        records.insert(records.rfind("Source="),"Description='A longer unit description',");
        if (n%2) records.insert(records.rfind("'MOBILE'"),"'AIR','ARTILLERY','TECH3','ENGINEER',");
        if (n%3) records.insert(records.find("'LAND'"),"'DEFENSE','TECH2','ENERGYPRODUCTION',");
        if (n%5) records.insert(records.find("'LAND'"),"'NAVAL','ANTIAIR','TRANSPORTATION','MASSPRODUCTION','TECH1',");
    }
    template<class Set,class Add> void Fill(U j,Set set,Add add) const {
        int base=int(n*13)-int(j*23);
        for (const char* name:{"Economy_TotalProduced_Energy","Economy_TotalConsumed_Energy",
                "Economy_MaxStorage_Energy","Economy_TotalProduced_Mass","Economy_TotalConsumed_Mass",
                "Economy_MaxStorage_Mass"}) {
            set(name,base*.0625f);base+=37;
        }
        for (U i=0;i<2;++i) {
            if ((n+j)&(1u<<i)) add("Units_Active",i,(n%23 ? base*.125f : 0.f));
            if ((n+j)&(4u<<i)) add("Enemies_Killed",i,(base-55)*.0625f);
            add("Units_History",i,9999.f);
            add("Units_Killed",i,(base-345)*.25f);
            add("Units_TotalDamageDealt",i,(base-134)*.125f);
            add("Units_TotalDamageReceive",i,(base+12)*.0625f);
            base+=21;
        }
    }
    U Key(U k) const { return ((k*(1+n%11)+n)%19)*0xdeadbee1u; }
};
inline void Print(std::string s,bool factoryFirst) {
    // Verify the runtime's own pointer order before putting the two rows
    // into the same order for comparison across unrelated heaps.
    auto f=s.find("<Unit id=\"factory\""),t=s.find("<Unit id=\"tank\"");
    if (f!=s.npos && t!=s.npos) {
        Verify((f<t)==factoryFirst);
        if (t<f) {
            auto begin=s.rfind('\n',t)+1,middle=s.rfind('\n',f)+1,end=s.find('\n',f)+1;
            Verify(s.find('\n',t)+1==middle && end>middle);
            s.replace(begin,end-begin,s.substr(middle,end-middle)+s.substr(begin,middle-begin));
        }
    }
    Verify(s.find('|')==s.npos);
    for (char ch:s) std::putchar(ch=='\n'?'|':ch);
}
} // namespace armyxml
