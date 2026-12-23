#include "replayfiles_fixture.h"
#include "../src/moho/ReplayFiles.h"
#include "../src/moho/UIListBox.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/SpecialFileLua.h"
#include "gpg/Str.h"

namespace replayfiles {
// Exercise the shared profile, directory and enumeration adapters together,
// separately from the randomized input order compared with the PC executable.
static void CheckServices() {
    struct Directories : Moho::UserDirectories {
        bool Documents(std::wstring&) const override { return false; }
        void Create(const std::wstring& path) const override { Check(path==L"replays\\"); }
    } directories;
    struct Search : Moho::SpecialFileSearch {
        std::wstring suffix;
        Handle First(const wchar_t* pattern,Entry& out) override {
            if (std::wstring(pattern)==L"replays\\*") { out={true,L"Guest"};return 0; }
            Check(pattern==L"replays\\Guest\\*."+suffix);
            out={false,L"Example."+suffix};
            return 1;
        }
        bool Next(Handle,Entry&) override { return false; }
        unsigned LastError() override { return 18; }
        void Close(Handle) override {}
    } search;
    Moho::ScriptState state;
    Check(!state.Run("function import() return {GetCurrentProfile=function() return {Name='Guest'} end} end",
                     "@replayfiles"));
    Moho::SpecialDirectories paths{directories,{}};
    Moho::SpecialFileServices host{paths,search};
    Moho::ReplayFiles files(state.Get(),host);
    Moho::ui::ListBox list;
    search.suffix=gpg::STR_Utf8ToWide(paths.ReplayExtension().c_str());
    files.Refresh(list);
    Check(list.items.size()==1 && list.items[0]=="Example");
    Check(files.Path(list.items[0])=="replays\\Guest\\Example."+paths.ReplayExtension());
}

struct Native {
    Trial t;
    Moho::ReplayFiles files;
    explicit Native(Trial test):t(test) {
        files.directory=[this]{return t.Root();};
        files.profile=[this]{return t.Profile();};
        files.extension=[this]{return t.Suffix();};
        files.account=[this]() -> std::optional<std::string> {
            if (t.SignedIn()) return t.Account();
            return std::nullopt;
        };
        files.enumerate=[this](Moho::SpecialFileIndex& output) {
            t.Enumerate([&](auto owner,auto name){Moho::AddSpecialFile(output,owner,name);});
        };
    }
    void Refresh() {
        Moho::ui::ListBox list;
        list.selected=0;
        list.first=3;
        list.hover=4;
        list.items={"previous"};
        files.Refresh(list);
        Check(list.selected==-1 && !list.first && list.hover==4);
        for (auto& name:list.items) std::printf(" (%s)",name.c_str());
    }
    std::string Path(bool profileOnly) { return files.Path(t.Name(),profileOnly); }
};
} // namespace replayfiles
int main(int argc,char** argv) {
    replayfiles::CheckServices();
    return replayfiles::Run<replayfiles::Native>(argc,argv);
}
