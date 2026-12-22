#pragma once
#include "float_fixture.h"
#include <string>

namespace userdirectories {
using U=uint32_t;
inline void Check(bool ok) { if (!ok) std::abort(); }
struct Trial {
    U i;
    std::wstring Root() const {
        if (i%4==0) return L"";
        if (i%4==1) return L"V:\\offline\\\u0416\u30c6\u03a9";
        if (i%4==2) return L"Q:\\sandbox\\";
        return L"A:\\"+std::wstring(i%127,L'p');
    }
    std::string Script() const {
        switch (i%4) {
        case 0:return "LOC=nil";
        case 1:return "function LOC(x) assert(x=='<LOC Engine0020>My Games'); return 'Mes jeux' end";
        case 2:return "function LOC(x) return x:sub(17)..' - '..'\\195\\164' end";
        default:return "function LOC(x) return '' end";
        }
    }
    bool Documents(std::wstring& out) const {
        std::printf("root ");
        out=Root();
        return i%11!=1;
    }
    bool Move(const std::wstring& from,const std::wstring& to) const {
        std::printf("move ");
        Create(from);
        Create(to);
        return (i&2)!=0;
    }
    bool Create(const std::wstring& path) const {
        for (auto c:path) std::printf("%04x",U(c));
        std::putchar(' ');
        return i%3!=0;
    }
};
template<class Host> int Run(int argc,char** argv) {
    Host host;
    U count=argc>1?std::atoi(argv[1]):512;
    for (U i=0;i<count;++i) {
        Trial s{i};
        host.Setup(s);
        host.Initialize();
        for (U selector=0;selector<3;++selector) {
            auto result=host.GetPath(selector);
            std::printf("[%s] ",result.c_str());
        }
        host.Move();
        std::putchar('\n');
    }
    return 0;
}
} // namespace userdirectories
