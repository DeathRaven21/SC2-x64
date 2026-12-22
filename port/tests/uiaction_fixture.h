#pragma once
#include "float_fixture.h"
#include <string>
#include <vector>

namespace uiaction {
using U=unsigned;
inline void Check(bool ok) { if (!ok) std::abort(); }
struct Point { int x,y; };
struct Entry { int id;std::string name; };
inline std::string prefix;
inline std::vector<Entry> entries;
inline void Token(int id,const char* name) {
    entries.push_back({id,name});
    std::printf("%d %s\n",id,name);
}
template<class Driver> int Run(int argc,char** argv) {
    Driver::Setup();
    Check(entries.size()==7 && entries.back().id==7);
    std::printf("Prefix [%s]\n",prefix.c_str());
    U n=argc>1?std::atoi(argv[1]):1024;
    floats::Random rng{0xa216b0u};
    for (U i=0;i<n;++i) {
        auto& e=entries[i%entries.size()];
        std::string name=e.name;
        switch (i/entries.size()%8) {
        case 1: name=prefix+name;break;
        case 2: for (auto& c:name) if (c>='A' && c<='Z') c+=32;break;
        case 3: name=name.substr(1);break;
        case 4: name="";break;
        case 5: name+="?";break;
        case 6: name=std::to_string(i%10);break;
        case 7: name="_End";break;
        }
        int value=-33;
        bool ok=Driver::Lookup(name,value);
        auto text=Driver::Lexical(i&64?int(i%10):e.id);
        float x=rng.Value(),y=rng.Value();
        if (i%3==0) {
            x=float(int(i%257)-128)+.5f;
            y=-x;
        } else if (i%3==1) {
            x=floats::FromBits(rng.Next());y=floats::FromBits(rng.Next());
        }
        Point p=Driver::Round(x,y);
        std::printf("[%s] %d %d [%s] %d %d\n",name.c_str(),ok,value,text.c_str(),p.x,p.y);
    }
    Driver::Finish();
    return 0;
}
} // namespace uiaction
