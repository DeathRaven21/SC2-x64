#include "shaderparse_fixture.h"
#include "../src/moho/ShaderParser.h"
#include "gpg/Stream.h"

namespace shaderparse {
struct Stream final:gpg::Stream {
    Input& input;
    explicit Stream(Input& data):input(data) {
        mReadStart=mReadPos=data.bytes.data();
        mReadEnd=mReadStart+data.buffered;
    }
    unsigned VirtRead(char* out,unsigned count) override { return input.Read(out,count); }
};

void Test(Input& input,const std::string& rhs) {
    using namespace Moho;
    Input copy=input;
    Stream binary(copy);
    std::string bytes;
    for (size_t i=0;i<copy.bytes.size();++i) {
        uint8_t value;
        if (!binary.ReadUInt8(value)) std::abort();
        bytes.push_back(char(value));
    }
    Output(bytes,unsigned(binary.mReadPos-binary.mReadStart),copy);
    uint8_t eof=123;
    if (binary.ReadUInt8(eof) || eof) std::abort();

    Stream stream(input);
    auto text=ReadShaderString(stream);
    Output(text,unsigned(stream.mReadPos-stream.mReadStart),input);
    for (auto parse:{ParseShaderAddress,ParseShaderFilter,ParseShaderBlend,ParseShaderBlendOp,
                     ParseShaderCompare,ParseShaderCull,ParseShaderStencilOp})
        std::printf("%u ",parse(text));
    std::printf("%d %d\n",ShaderNameLess{}(text,rhs),ShaderNameLess{}(rhs,text));
}
}
int main(int argc,char** argv) { return shaderparse::Run(argc,argv); }
