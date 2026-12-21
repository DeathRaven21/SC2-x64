#include "transfer_lua.h"
#include "statvalues.h"

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    transferlua::Register();
    for (const char* s:{"FIRST","a-long-name-for-an-army-lookup"}) {
        stats32::Text name{};
        stats32::Init(name,s);
        Call(0x81e100,{0,0,0,0,P(&name)});
        if (name.capacity!=15 || name.size || name.small[0]) std::abort();
    }
    int rc=transferlua::Cases<transferlua::Original>(argc,argv);
    weaponvm::Finish();
    return rc;
}
