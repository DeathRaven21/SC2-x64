#pragma once
#include "freshproduction_fixture.h"
#include <chrono>
#include <filesystem>
#include <fstream>
#include <process.h>

namespace armydump {
using namespace freshproduction;
struct Trial : Plan {
    U n;
    explicit Trial(U i):Plan(i,false,nullptr),n(i) {
        count=1+n%3;
        records.insert(records.find("Source="),"Description='Small',");
        records.insert(records.rfind("Source="),"Description='Long test description',");
        if (n%2) records.insert(records.rfind("'MOBILE'"),"'AIR','TECH2','ARTILLERY','ANTIMISSILEENERGYPRODUCTION',");
        if (n%3) records.insert(records.find("'LAND'"),"'NUKE','ENGINEER','RADARSHIELDTRANSPORTATION',");
    }
    template<class Set,class Add> void Fill(U j,Set set,Add add) const {
        int v=int(n*7)-int(j*31)-123;
        for (const char* key:{"Units_Active","Units_History","Units_Killed","Enemies_Killed",
                "Economy_TotalProduced_Energy","Economy_TotalConsumed_Energy","Economy_Income_Energy",
                "Economy_Output_Energy","Economy_Stored_Energy","Economy_Reclaimed_Energy","Economy_MaxStorage_Energy",
                "Economy_PeakStorage_Energy","Economy_TotalProduced_Mass","Economy_TotalConsumed_Mass","Economy_Income_Mass",
                "Economy_Output_Mass","Economy_Stored_Mass","Economy_Reclaimed_Mass","Economy_MaxStorage_Mass",
                "Economy_PeakStorage_Mass"}) {
            set(key,v*.125f);v+=11;
        }
        if (n%5) add("Units_History",(n+j)%2,(v-211)*.25f);
        if (n%7) add("Enemies_Killed",(n+1+j)%2,(v-379)*.125f);
        add("Units_Active",1,18.f);
    }
};

// Each run owns a new relative directory under the test working directory.
// Only the two expected snapshot paths are ever opened or removed.
struct Folder {
    std::string path="tmp_armydump_"+std::to_string(_getpid())+"_"+
                     std::to_string(std::chrono::steady_clock::now().time_since_epoch().count());
    Folder() { Verify(std::filesystem::create_directory(path)); }
    ~Folder() { Verify(std::filesystem::remove(path)); }
    void Read() {
        static unsigned next;
        auto name=path+"/SnapShot"+std::to_string(next++)+".txt";
        std::ifstream stream(name,std::ios::binary);
        Verify(stream.good());
        std::string s((std::istreambuf_iterator<char>(stream)),{});
        stream.close();
        Verify(!s.empty() && s.find_first_of("|~")==s.npos);
        for (char c:s) std::putchar(c=='\r'?'~':c=='\n'?'|':c);
        Verify(std::filesystem::remove(name));
    }
};
template<class Run>
void Commands(const Trial& t,Folder& folder,Run run) {
    run("DebugDumpArmyStats",true);
    run("DebugDumpArmyStats -1",true);
    run("DebugDumpArmyStats 3",true);
    if (t.n%9==0) run("DebugDumpArmyStats 0",false);
    Verify(std::filesystem::is_empty(folder.path));
    std::string text="DebugDumpArmyStats "+std::to_string(t.n/3%t.count)+" extra";
    run(text.c_str(),true);
    folder.Read();
    if (t.n%4==0) {
        run("DebugDumpArmyStats bad",true);
        folder.Read();
    }
}
} // namespace armydump
