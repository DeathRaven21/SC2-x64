#include "gpg/Archive.h"
#include "binaryvalues_fixture.h"
#include <sstream>
using namespace binary;
using namespace gpg;

static std::string Write(const Record& r,const std::string& label,int token) {
    auto stream=std::make_shared<std::ostringstream>();
    TextWriteArchive out(stream);
    out.WriteBool(r.vBool);
    out.WriteChar(r.vChar);
    out.WriteUChar(r.vUChar);
    out.WriteShort(r.vShort);
    out.WriteUShort(r.vUShort);
    out.WriteInt(r.vInt);
    out.WriteUInt(r.vUInt);
    out.WriteLong(r.vLong);
    out.WriteULong(r.vULong);
    out.WriteInt64(r.vInt64);
    out.WriteUInt64(r.vUInt64);
    out.WriteFloat(r.vFloat);
    out.WriteBytes(r.data,r.used);
    out.WriteString(label);
    out.WriteToken(token);
    return stream->str();
}
static int Read(const std::string& input,Record& r,std::string& label) {
    auto stream=std::make_shared<std::istringstream>(input);
    TextReadArchive in(stream);
    in.ReadBool(&r.vBool);
    in.ReadChar(&r.vChar);
    in.ReadUChar(&r.vUChar);
    in.ReadShort(&r.vShort);
    in.ReadUShort(&r.vUShort);
    in.ReadInt(&r.vInt);
    in.ReadUInt(&r.vUInt);
    in.ReadLong(&r.vLong);
    in.ReadULong(&r.vULong);
    in.ReadInt64(&r.vInt64);
    in.ReadUInt64(&r.vUInt64);
    in.ReadFloat(&r.vFloat);
    in.ReadBytes(r.data,r.used);
    in.ReadString(&label);
    return in.NextToken();
}

#include "textvalues_script.inc"
int main(int argc,char** argv) {
    return Run(argc>1 ? U(std::atoi(argv[1])) : 4096);
}
