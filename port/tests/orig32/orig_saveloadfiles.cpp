#include "save_load_files.h"

namespace saveloadfiles {
struct Original : OriginalServices {
    std::string Path(bool local) {
        Text name{},out{};
        stats32::Init(name,Name());
        U v[7];
        std::memcpy(v,&name,sizeof v);
        Check(Call(0xc8f430,{},{menu,P(&out),v[0],v[1],v[2],v[3],v[4],v[5],v[6],U(local)})==P(&out));
        return stats32::Take(out);
    }
    std::string Latest() {
        Text out{};
        Check(Call(0xc8d2b0,{},{P(&out)})==P(&out));
        return stats32::Take(out);
    }
    std::string Date() {
        Text out{},file{};
        stats32::Init(file,"date");
        Check(Call(0xc8fcb0,{},{P(&out),P(&file)})==P(&out));
        stats32::Take(file);
        return stats32::Take(out);
    }
};
} // namespace saveloadfiles
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return saveloadfiles::Run<saveloadfiles::Original>(argc,argv);
}
