#include "frontend_preferences.h"
#include "statvalues.h"
#include "../frontplayer_fixture.h"

namespace frontplayer {
using bvser32::Word;
static U ids[3]{},names[8]{},account=P(ids),friends=P(names);
static U __cdecl Account() { return P(&account); }
static U __cdecl Friends() { return P(&friends); }
static U __thiscall GetID(U self,U* id) {
    Check(self==P(&account));
    auto value=User();
    id[0]=U(value);
    id[1]=U(value>>32);
    return P(id);
}
static const char* __thiscall GetName(U self,U low,U high) {
    Check(self==P(&friends));
    return Display((ID(high)<<32)|low);
}
struct Original : frontend32::Preferences {
    unsigned char platform[0x360]{};
    Original() {
        ids[2]=P(reinterpret_cast<void*>(GetID));
        names[7]=P(reinterpret_cast<void*>(GetName));
        Word(0x18f207c)=P(platform);
        Word(0x10c5b30)=P(reinterpret_cast<void*>(Account));
        Word(0x10c5b20)=P(reinterpret_cast<void*>(Friends));
    }
    ~Original() { Word(0x18f207c)=0; }
    void Select(bool enabled,bool active) {
        platform[0x359]=enabled;
        Activate(active);
    }
    std::string Raw() const {
        char* out=nullptr;
        Check(Call(0xb02e40,{P(platform),P(&out)})==P(&out));
        std::string result(out?out:"[null]");
        std::free(out);
        return result;
    }
    std::string Name() const {
        stats32::Text result{};
        Check(Call(0xc4ae70,{},{P(&result)})==P(&result));
        return stats32::Take(result);
    }
};
} // namespace frontplayer
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    bvser32::Redirect();
    return frontplayer::Run<frontplayer::Original>(argc,argv);
}
