#include "saveloadfiles_native.h"

namespace saveloadfiles {
struct Native : NativeServices {
    Native() {
        Begin();
        rows[Profile()].push_back(std::string("gone.")+Suffix());
        host.stat=[](const char*,DiskFileInfo& info) { info.fileTime=~Stamp{};return false; };
        Check(files.Latest(Campaign()).empty());
        host.stat=Info;
    }
    std::string Path(bool local) { return files.Path(Name(),Campaign(),local); }
    std::string Latest() { return files.Latest(Campaign()); }
    std::string Date() { return files.Date("date"); }
};
} // namespace saveloadfiles
int main(int argc,char** argv) { return saveloadfiles::Run<saveloadfiles::Native>(argc,argv); }
