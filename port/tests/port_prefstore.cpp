#include "../src/moho/UserPrefsStore.h"
#include "../src/moho/LocalGameDirectories.h"
#include "../src/moho/DiskBootstrap.h"
#include "../src/moho/UserPrefsLua.h"
#include "prefstore_fixture.h"
#include <sstream>
extern "C" {
#include <lua.h>
}

namespace storetest {
using namespace Moho;
struct Native final : UserPrefsFiles {
    Fixture& sample;
    UserPrefsStore store{*this};
    explicit Native(Fixture& files) : sample(files) {
        auto& names=GamePathNames::Get();
        names.SetPublisher("Lab");
        names.SetGame("Project");
        DISK_SetFileSystem(DISK_CreateFileSystem({},"."));
    }
    ~Native() { DISK_SetFileSystem({}); }
    bool LocalDirectory(std::wstring& root) const override { return sample.Local(root); }
    std::string LaunchDirectory() const override { return DISK_LaunchDirectory(sample.command.c_str()); }
    void Create(const std::wstring& path) override { sample.Create(path); }
    bool Exists(const std::wstring& path) const override { return sample.Exists(path); }
    bool Publish(const std::wstring& from,const std::wstring& to,bool replace) override {
        return sample.Publish(from,to,replace);
    }
    bool Write(const std::wstring& file,const CUserPrefs& prefs) override {
        if (!sample.Open(file)) return false;
        std::ostringstream contents;
        prefs.WriteText(contents);
        sample.Closed(contents.str());
        return true;
    }
    void RoundTrip() {
        WindowsUserPrefsFiles host(sample.folder,LaunchDirectory());
        UserPrefsStore actual(host);
        std::string name="Saved.prefs";
        std::string path=sample.app+"\\"+name;
        std::wstring full(path.begin(),path.end());
        Check(!host.Exists(full) && actual.Load(name) && !actual.Get().Corrupted());
        auto& initial=actual.Get();
        Check(initial.ReadInt("value",0)==57);
        initial.WriteInt("value",73);
        initial.WriteString("sample","O'Brien\r\nLine 2");
        initial.RequestSave();
        initial.Flush();
        Check(!initial.SavePending() && host.Exists(full) && !host.Exists(full+L".new"));
        sample.files.push_back(path);
        Check(actual.Load(name));
        Check(actual.Get().ReadInt("value",0)==73);
        Check(actual.Get().ReadString("sample",{})=="O'Brien\r\nLine 2");
        actual.Get().WriteInt("value",74);
        Check(actual.Save() && !host.Exists(full+L".new"));
        Check(actual.Load(name) && actual.Get().ReadInt("value",0)==74);
        // Exercise the actual open failure without altering the saved file.
        auto temp=path+".new";
        Check(!_mkdir(temp.c_str()));
        actual.Get().WriteInt("value",75);
        Check(!actual.Save());
        Check(!_rmdir(temp.c_str()));
        Check(actual.Load(name) && actual.Get().ReadInt("value",0)==74);
        // Relocate a broken file twice. The second move replaces the first.
        std::string bad=sample.app+"\\Malformed.prefs";
        for (unsigned i=0;i<2;++i) {
            sample.Write(bad,i?"version={major=7};value=78":"value=89;malformed(");
            Check(!actual.Load("Malformed.prefs"));
            Check(!actual.Get().Corrupted() && actual.Get().ReadInt("value",0)==57);
            std::wstring target(bad.begin(),bad.end());
            Check(!host.Exists(target) && host.Exists(target+L".bad"));
        }
        sample.files.push_back(bad+".bad");
    }
    void Before() {
        RoundTrip();
        Check(!store.Current() && !store.Save());
        auto* a=&store.Get();
        Check(a==store.Current() && a==&store.Get() && !a->HasFile() && !store.Save());
    }
    void Load() {
        bool valid=store.Load(sample.Name(),sample.Rename()?"Default":nullptr);
        auto& data=store.Get();
        std::printf("%d <%s> <%s> %d %d %d",valid,data.BaseName().c_str(),
                    sample.Trim(data.FileName()).c_str(),data.ReadInt("version.major",0),
                    data.ReadInt("value",0),data.ReadInt("partial",0));
        store.Save();
        Check(!data.SavePending() && !data.Corrupted() && !lua_gettop(data.State()));
    }
};
} // namespace storetest
int main(int argc,char** argv) { return storetest::Run<storetest::Native>(argc,argv); }
