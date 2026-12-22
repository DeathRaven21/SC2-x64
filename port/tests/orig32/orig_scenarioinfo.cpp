#include "vfs.h"
#include "blueprint.h"
#include "../scenarioinfo_fixture.h"

namespace scenarioinfo {
struct Original {
    script32::State vm;
    vfs32::Vfs files{{},"."};
    explicit Original(const char* dir) {
        files.Add(dir,"/lua",true);
        files.Add(dir,"/maps",true);
        blueprint32::Run(vm,begin);
    }
    void Run(const char* path) {
        reftest::Text file;
        file.assign(path,std::strlen(path));
        U out[5]{};
        Expect(Call(0xa81100,{0,P(vm.wrapper),P(&file)},{P(out)})==P(out));
        Expect(!vm.Top());
        blueprint32::Set(vm.Get(),out,"probe");
        blueprint32::Release(out);
        blueprint32::Run(vm,inspect);
        std::puts(blueprint32::Result(vm).c_str());
    }
};
} // namespace scenarioinfo

int main(int argc,char** argv) {
    const bool stock=argc>3 && !std::strcmp(argv[1],"--stock");
    if (!LoadOriginal(OriginalPath(stock?2:argc,argv))) return 2;
    script32::Runtime runtime;
    vfs32::Prepare(nullptr);
    SetImport(0x10c53b0,reinterpret_cast<void*>(RtlUnwind));
    int result=scenarioinfo::Run<scenarioinfo::Original>(argc,argv);
    disk32::Finish();
    return result;
}
