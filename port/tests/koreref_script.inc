#include <cstdio>
#include <cstdlib>
#include <string>
#include <fcntl.h>
#include <io.h>
namespace koreref {
static const char* init=R"lua(
collectgarbage('stop')
local meta={}
__serialize_name_for_object={[math.abs]='abs',[meta]='meta'}
__serialize_object_for_name={abs=math.abs,meta=meta}
function setloaded(k,v) _G[k]=v end
function build(i)
    a={}; b={a}
    a[1],a[2],a[3],a[4]=b,b,'a\000z'..i,i
    if i%2==1 then setmetatable(a,meta) end
    if i%3==1 then b[2]=b end
    c=math.abs; d=a; f=(i%5==0)
end
)lua";
static int Run(int argc,char** argv,const char* path) {
    _setmode(_fileno(stdout),_O_BINARY);
    unsigned count=argc>1?unsigned(std::atoi(argv[1])):256;
    auto* f=std::fopen(path,"w+b");
    if (!f) return 2;
    VM input,output;
    input.Run(init);
    output.Run(init);
    for (unsigned i=0;i<count;++i) {
        std::rewind(f);
        input.Run("build("+std::to_string(i)+")");
        input.Save(f);
        auto n=std::ftell(f);
        if (n<=0 || n>65536) std::abort();
        std::rewind(f);
        std::string bytes(n,0);
        if (std::fread(bytes.data(),1,bytes.size(),f)!=bytes.size()) std::abort();
        std::fwrite(bytes.data(),1,bytes.size(),stdout);
        std::rewind(f);
        output.Load(f);
        if (std::ftell(f)!=n) std::abort();
        output.Run("assert(a==d and a[1]==b and b[1]==a and a[2]==b and c==math.abs and e==nil and a[4]=="+
                   std::to_string(i)+" and f=="+(i%5==0?"true":"false")+")");
        output.Run("assert((getmetatable(a)==__serialize_object_for_name.meta)==(a[4]%2==1))");
    }
    std::fclose(f);
    std::remove(path);
    return 0;
}
} // namespace koreref
