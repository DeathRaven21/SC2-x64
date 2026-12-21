#include "../src/moho/LuaDoc.h"
#include "gpg/Log.h"
#include "luadoc_fixture.h"
#include "../src/moho/DiskBootstrap.h"
#include <memory>
#include <system_error>

namespace luadoc {
using namespace Moho;
struct Target final : gpg::LogTarget {
    void OnMessage(int category,const std::string& text,const std::vector<std::string>& context,int prev) override {
        Emit(category,text,context,prev);
    }
};
struct Native {
    Target output;
    Native() {
        gpg::GetLogBuffer()->AddTarget(&output);
        auto* a=&std::system_category();
        auto* b=&std::generic_category();
        Check(a!=b && b==&std::generic_category() && a==&std::system_category());
        DISK_AddHook("/fixture/hook/path");
        Check(!DISK_Hooks().empty());
    }
    void Defaults() {
        Console& c=Console::Get();
        auto* cmd=c.Find("luadoc");
        Check(cmd);
        std::printf("%s [%s]\n",cmd->Name(),cmd->Help());
        c.Execute("luadoc ignored");
    }
    void Custom(const std::vector<Record>& records) {
        Console c;
        LuaInitGroups groups;
        std::vector<std::unique_ptr<CScrLuaBinder>> forms;
        for (auto& r:records) {
            LuaBinding meta{r[1].c_str(),r[2].c_str(),nullptr};
            forms.push_back(std::make_unique<CScrLuaBinder>(groups.core,meta,r[0].c_str()));
        }
        CScrLuaBinder noHelp(groups.core,{"abc",nullptr,nullptr});
        CScrLuaBinder noName(groups.core,{nullptr,"xyz",nullptr});
        CScrLuaBinder noCategory(groups.core,{"name","help",nullptr},nullptr);
        {
            LuaDocCommand doc(c,&groups);
            c.Execute("LUADOC");
        }
        Check(!c.Find("LUADOC"));
    }
    void Heap(std::vector<Record> records) {
        std::vector<Record> inserted;
        inserted.reserve(100);
        for (const auto& r:records) inserted.insert(inserted.size()%3 ? inserted.begin() : inserted.end(),r);
        for (const auto& r:inserted) Print(r);
        std::make_heap(records.begin(),records.end());
        std::sort_heap(records.begin(),records.end());
        for (const auto& r:records) Print(r);
    }
};
} // namespace luadoc

int main(int argc,char** argv) {
    return luadoc::Run<luadoc::Native>(argc>1 ? std::atoi(argv[1]) : 128);
}
