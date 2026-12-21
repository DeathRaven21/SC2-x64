#include "float_fixture.h"
#include <fcntl.h>
#include <io.h>
#include <string>

namespace scr {
inline void Print(const std::string& s) {
    floats::Print(unsigned(s.size()));
    std::fwrite(s.data(),1,s.size(),stdout);
}
inline int Run(int argc,char** argv) {
    _setmode(_fileno(stdout),_O_BINARY);
    floats::Random r{0x4e47b0};
    unsigned count=argc>1?unsigned(std::atoi(argv[1])):2048;
    const std::string cases[]={
        "",":","enabled:","enabled:56","enabled::48:/lua/util.lua:",
        "Enabled:104:foo","::::disabled:xx:script","enabled:-1:C:/data/foo.lua",
        "enabled: +999x:x.y",":enabled::0::folder/file.lua:",
        "enabled:2147483647:a","enabled:-2147483648:b","enabled:2147483648:b",
        "disabled:-9191818181818181818181:test.lua","enabled:0x31:/folder/file.lua",
        "enabled::::bad:::a::b","enabled:3:","disabled:123:source with spaces.lua"
    };
    for (unsigned i=0;i<count;++i) {
        std::string source="/lua/"+std::string(r.Next()%75,char('a'+i%26))+".lua";
        std::string name(r.Next()%103,char('A'+i%26));
        int line=int(r.Next());
        if (i%13==1) source.clear();
        if (i%17==1) source+=":suffix";
        if (i%31==1) source+=std::string("\0hidden",7);
        if (i%47==1) name+=std::string("\0hidden",7);
        std::string raw;
        if (i%3==0) raw=cases[(i/3)%(sizeof(cases)/sizeof(cases[0]))];
        else raw=std::string(i%2?"enabled:":"disabled:")+std::to_string(line)+":"+source;
        Frame frame(source,name,line);
        frame.Show();
        Point first(source,line);
        first.Show();
        first.Parse(raw);
        first.Show();
        Point second(raw);
        second.Show();
        Point third(second.Format());
        third.Show();
        std::putchar('\n');
    }
    return 0;
}
} // namespace scr
