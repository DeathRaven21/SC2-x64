#include "statvalues.h"
#include "../shaderparse_fixture.h"

namespace shaderparse {
using stats32::U;
struct Stream {
    U* vt;
    char *start,*pos,*end;
    U write[3];
    Input* input;
    static U __thiscall Read(Stream* self,char* out,U count) {
        return self->input->Read(out,count);
    }
};

void Test(Input& input,const std::string& rhs) {
    static U vt[]{0,0,0,P(reinterpret_cast<void*>(&Stream::Read))};
    Input copy=input;
    auto* data=copy.bytes.data();
    Stream binary{vt,data,data,data+copy.buffered,{},&copy};
    Stream* reader=&binary;
    std::string raw;
    for (size_t i=0;i<copy.bytes.size();++i)
        raw.push_back(char(Call(0x46d500,{P(&reader)})&255));
    Output(raw,U(binary.pos-binary.start),copy);

    char* bytes=input.bytes.data();
    Stream stream{vt,bytes,bytes,bytes+input.buffered,{},&input};
    Stream* ptr=&stream;
    stats32::Text text{},other{};
    if (Call(0x45df50,{0,0,0,0,P(&ptr)},{P(&text)})!=P(&text)) std::abort();
    Output(std::string(text.c_str(),text.size),U(stream.pos-stream.start),input);
    for (U addr:{0x45ec80,0x45ed40,0x45ede0,0x45efd0,0x45f090,0x45f1c0,0x45f230})
        std::printf("%u ",Call(addr,{0,0,0,0,0,P(&text)}));
    stats32::Init(other,rhs.c_str());
    std::printf("%u %u\n",Call(0x45dff0,{P(&other),P(&text)})&255,Call(0x45dff0,{P(&text),P(&other)})&255);
    stats32::Take(text);
    stats32::Take(other);
}
}
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    HookJump(0xf05a6b,reinterpret_cast<void*>(&_stricmp));
    return shaderparse::Run(argc,argv);
}
