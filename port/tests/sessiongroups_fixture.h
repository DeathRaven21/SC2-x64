#pragma once
#include "worldgroups_fixture.h"
#include <set>
#include <vector>

namespace worldselect {
using SavedEntries=std::vector<std::pair<U,std::string>>;
template<class Driver,class Rules> void RoundTrip(Rules rules,U n,const char* path) {
    Data grids;
    for (U i=0;i<n;++i) {
        Show(i);
        SnapshotPlan plan(i);
        grids.Apply(i);
        Driver host(grids,rules);
        host.Apply(plan);
        host.Begin(plan);
        host.Script(groupScript);
        SavedEntries expected;
        for (U j=0;j<3;++j) {
            std::set<std::string> names;
            if (i%7) {
                if ((i>>j)&1) names.emplace("1");
                if ((i+j)%4) names.emplace("friends");
                if ((3*i+j)%5) names.emplace("named group with spaces");
                names.emplace(std::to_string((i+5*j)%11));
            }
            for (const auto& name:names) {
                std::string line=std::string(1,char('a'+j))+":AddSelectionSet('"+name+"')";
                host.Script(line.c_str());
                host.Script(line.c_str());
                if (i%11!=j) expected.emplace_back(j+12,name);
            }
        }
        host.Script("inspectGroups()");
        auto* f=std::fopen(path,"w+b");
        VerifyInput(f);
        host.Save(f,expected,i%11);
        std::rewind(f);
        for (int c;(c=std::fgetc(f))!=EOF;) std::printf("%02x",c);
        std::rewind(f);
        host.Script("for _,u in ipairs({a,b,c}) do for _,name in ipairs(u:GetSelectionSets()) do "
                    "u:RemoveSelectionSet(name) end end inspectGroups()");
        host.Load(f,expected);
        VerifyInput(std::fgetc(f)==EOF);
        std::fclose(f);
        VerifyInput(!std::remove(path));
        host.Script("inspectGroups()");
        host.ShowQueues();
        host.End();
        std::puts("");
    }
}
} // namespace worldselect
