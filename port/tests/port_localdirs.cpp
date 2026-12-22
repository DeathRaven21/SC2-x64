#include "../src/moho/LocalGameDirectories.h"
#include "localdirs_fixture.h"
namespace localdirs {
struct Native {
    Moho::LocalGameDirectories paths;
    const Trial* item=nullptr;
    Native() {
        paths.localAppData=[this](std::wstring& out) { return item->Folder(out); };
        paths.createDirectory=[this](auto& path) { item->Create(path.c_str()); };
    }
    void Set(const Trial& trial) {
        item=&trial;
        auto& names=Moho::GamePathNames::Get();
        names.SetPublisher(trial.Publisher().c_str());
        names.SetGame(trial.Product().c_str());
        names.SetPrefix(trial.Prefix().c_str());
        Check(names.prefix==trial.Prefix());
    }
    std::string Game() { return paths.Game(); }
    std::string Cache() { return paths.Cache(); }
    void Request() {
        paths.RequestCacheClear([this](U op,const char* path,U flags) { return item->Action(op,path,flags); });
    }
};
} // namespace localdirs
int main(int argc,char** argv) { return localdirs::Run<localdirs::Native>(argc,argv); }
