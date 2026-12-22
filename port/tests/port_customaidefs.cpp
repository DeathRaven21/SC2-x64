#include "customaidefs_native.h"

namespace customaidefs {
struct Native : NativeDefs {
    void Test(Case t) {
        Setup(t);
        menu.LoadDefinitions(ECustomAIDiff(t.Level()));
        Dump();
        Clear();
    }
};
} // namespace customaidefs

int main(int argc,char** argv) { return customaidefs::Run<customaidefs::Native>(argc,argv); }