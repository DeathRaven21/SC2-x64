#pragma once
#include "bpdata_fixture.h"
#include "float_fixture.h"
#include <array>

namespace rulecatalog {
using U=std::uint32_t;
inline void Require(bool b) { if (!b) std::abort(); }
inline void Print(const std::string& v) {
    for (unsigned char c:v) std::printf("%02x",c);
    std::putchar(' ');
}

// No synthetic identity is dereferenced. They are only compared for
// membership and lookup precedence, including the three fallback chains.
struct alignas(32) Identity { unsigned char data[32]; };
inline Identity tokens[24][32];
inline U Index(const void* token) {
    if (!token) return 0;
    auto address=reinterpret_cast<std::uintptr_t>(token);
    auto offset=address-reinterpret_cast<std::uintptr_t>(tokens);
    Require(offset<sizeof(tokens) && offset%sizeof(Identity)==0);
    return 1+unsigned(offset/sizeof(Identity));
}
inline std::vector<std::string> Names(U round) {
    return {"","id","ID","id2","ids","zero","aa","some long path to a unit blueprint",
            "one","two","three","four",std::string("id\0tail",7),std::string("\0abc",4),
            "static"+std::to_string(round),"pre\x81" "fix"};
}
template<class Fixture> int Run(int n) {
    floats::Random random{0x5b5bb0};
    const char* mods[]={"nil","false","{}","{{},{shadowdir='mods/'}}","{{shadowdir='mods/'},{shadowdir='pack/'}}",
                        "{{shadowdir=false},{shadowdir='pack/'}}","{false,{shadowdir='mods/'}}",
                        "{{shadowdir=''}}","{{shadowdir='MODS/'}}","{{shadowdir='mods/pack/'}}"};
    for (int i=0;i<n;++i) {
        Fixture f;
        auto names=Names(random.Next());
        for (unsigned type=0;type<24;++type)
            for (unsigned key=0;key<names.size();++key)
                if (i%11!=0 && (i%11==1 || random.Next()&1))
                    f.Add(type,names[key],&tokens[type][key]);
        f.Finish(i%8);
        for (const auto& key:names) f.Find(key);
        for (const auto* miss:{"!","pre","ZeRo","id2x","some long path","\xfe"}) f.Find(miss);
        f.Script(std::string("__active_mods=")+mods[i%10]+
                 " __blueprints={[-1]=false,[0]={name='alpha',data={true,5}},[1]='value',[3]=12.5}");
        for (auto s:{std::string(""),std::string("mods/pack/name"),std::string("prefix/mods/path"),
                    std::string("pack/mods/pack/"),std::string("MODS/ABC"),std::string("a\0mods/b",8)}) {
            std::printf("%d ",int(f.Resolve(s)));
            Print(s);
        }
        for (int j=-1;j<=4;++j) f.Copy(j,i&1);
        std::putchar('\n');
    }
    return 0;
}
}
