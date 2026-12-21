#include "statvalues.h"
#include "../diskpath_script.inc"
static void Inspect(const char* s,const char* append) {
    using namespace stats32;
    Text path{}, out{};
    Call(0x476280,{},{P(&path),P(s)});
    struct Iterator { Text text; U source, pos; } it{};
    Call(0x47c900,{},{P(&path),P(&it)});
    std::vector<std::string> parts;
    while (it.pos<path.size) {
        parts.emplace_back(it.text.c_str());
        if (parts.size()>path.size+1) std::abort();
        Call(0x47dc20,{0,P(&it)});
    }
    Take(it.text);
    Print(parts);
    Call(0x4763e0,{P(&out),0,0,0,P(&path)});
    Print({path.c_str(),Take(out)});
    Call(0x47c5c0,{0,P(&path),0,0,0,P(&out)});
    Print({Take(out)});
    Call(0x47c6e0,{0,P(&path)},{P(&out)});
    Print({Take(out)});
    Call(0x476300,{P(&path),0,0,0,P(&out)});
    Print({Take(out)});
    auto complete=Call(0x47c810,{0,0,0,0,P(&path)})&255;
    auto hasName=Call(0x47c880,{0,P(&path)})&255;
    auto hasRoot=Call(0x47c8c0,{0,P(&path)})&255;
    std::printf("%u%u%u",complete,hasName,hasRoot);
    Call(0x47b420,{},{P(&path)});
    Call(0x4763e0,{P(&out),0,0,0,P(&path)});
    Print({path.c_str(),Take(out)});
    Call(0x47b080,{P(append),P(&path)});
    Print({Take(path)});
    Call(0x476390,{},{P(&path),P(s)});
    Text src{}, clone{}, suffix{};
    stats32::Init(src,s);
    stats32::Init(suffix,append);
    Call(0x476330,{},{P(&out),P(&src)});
    Call(0x47c370,{},{P(&clone),P(&src)});
    if (std::strcmp(path.c_str(),clone.c_str()) || std::strcmp(out.c_str(),clone.c_str())) std::abort();
    Call(0x4762d0,{0,0,0,0,P(&clone)});
    Call(0x47cc60,{0,0,0,0,P(&clone),P(&suffix)},{P(&path)});
    Print({Take(clone)});
    Take(src);
    Take(suffix);
    Take(out);
    Take(path);
}
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return Run(argc>1 ? std::atoi(argv[1]) : 4096);
}
