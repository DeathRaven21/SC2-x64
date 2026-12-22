#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>

namespace dumptest {
using U=std::uint32_t;
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"dump check at %u\n",line);std::abort(); }
}
inline void Bytes(const std::string& text) {
    std::printf("%zu.",text.size());
    for (unsigned char c:text) std::printf("%02x",c);
    std::printf(" ");
}
inline bool Opened(const char* path) {
    std::printf("open ");
    Bytes(path);
    return std::string(path)!="reject";
}
inline void Written(const std::string& text) { std::printf("sync ");Bytes(text); }
inline void Closed() { std::printf("close "); }
inline void Logged(int category,const std::string& message) {
    std::printf("log%d ",category);Bytes(message);
}
inline std::string Source(U index) {
    return "local i="+std::to_string(index)+R"lua(
local function show(...)
    result=result..'/'..select('#',...)..'.'..tostring((...))
end
result=''
local label='trace '..i
local text=i%2==0 and ('unit '..i..'\nline\000ignored') or (i-2048)
show(CloseFile('nothing'))
show(WriteToDumpFile('early',i+2))
show(OpenDumpFileForWrite(i%7==1 and 'reject' or label,i))
show(WriteToDumpFile(text))
show(WriteToDumpFile('first'..i,true))
if i%3==0 then show(DumpPrefsToConsole('log')) end
if i%4==0 then show(CloseFile()) else show(CloseFile('done')) end
show(CloseFile('again'))
show(WriteToDumpFile('late',i))
)lua";
}
template<class Host> int Run(int argc,char** argv) {
    std::setvbuf(stdout,nullptr,_IONBF,0);
    Host host;
    U count=argc>1?U(std::atoi(argv[1])):128;
    for (U i=0;i<count;++i) {
        std::printf("%u ",i);
        Bytes(host.Eval(i));
        std::putchar('\n');
    }
    return 0;
}
} // namespace dumptest
