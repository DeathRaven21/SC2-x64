#include <string>

static int Run(unsigned count) {
    Setup();
    for (unsigned i=0;i<count;++i) {
        auto n=std::to_string(i*17+7);
        std::string script="local n="+n+"\n";
        script+="setmetatable(_G,nil)\n";
        switch (i%9) {
        case 0: script+="LOC=nil"; break;
        case 1: script+="LOC=function(x) return '['..n..'/'..x..']' end"; break;
        case 2: script+="LOC=function(x) return n*2 end"; break;
        case 3: script+="LOC=function(x) return x..'\\000hidden' end"; break;
        case 4: script+="LOC=function(x) return '',x end"; break;
        case 5: script+="LOC=function(x) return GetXboxLanguageId()..':'..x..GetXboxLocaleRatingsId() end"; break;
        case 6: script+="LOC=nil setmetatable(_G,{__index={LOC=function(x) return 'inherited' end}})"; break;
        case 7: script+="LOC=setmetatable({},{__call=function(t,x) return x..'!' end})"; break;
        case 8: script+="LOC=function(x) LOC=nil return '\\195\\169'..x end"; break;
        }
        if (Evaluate(script.c_str())) return 3;
        auto text=std::string(i%63,'a')+n;
        for (auto* s:{"",text.c_str()," <LOC x> test / "}) {
            auto value=Translate(s);
            std::printf("%zu:%s ",value.size(),value.c_str());
        }
        std::putchar('\n');
    }
    return 0;
}
