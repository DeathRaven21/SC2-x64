#include "gpg/Archive.h"
#include "binaryvalues_fixture.h"

using namespace binary;
using namespace gpg;
static std::shared_ptr<FILE> Borrow(FILE* s) { return {s,[](FILE*){}}; }
struct Writer {
    BinaryWriteArchive out;
    explicit Writer(FILE* s):out(Borrow(s)) {}
    void Write(const Record& r) {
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
    }
};
struct Reader {
    BinaryReadArchive in;
    explicit Reader(FILE* s):in(Borrow(s)) { Check(in.Unknown1()); }
    void Read(Record& r) {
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
    }
    void Short(unsigned long long& x) { in.ReadUInt64(&x); }
};

static void Construct(U index,U flags) {
    SerConstructResult s;
    s.mLoadFields=(index&1)!=0;
    auto* type=reinterpret_cast<RType*>(objects+2);
    RRef ref{index&2 ? objects : nullptr,index&4 ? type : nullptr};
    std::shared_ptr<void> a(objects,[](void*){}), b(objects+1,[](void*){});
    auto dump=[&]() { Trace(s.mObj,s.mType,s.mShared.get(),s.mState,s.mLoadFields,
                           unsigned(a.use_count()),unsigned(b.use_count())); };
    s.SetOwned(ref,flags); dump();
    s.SetUnowned(ref,~flags); dump();
    s.SetShared(ref,flags); dump();
    s.SetShared(a,type); dump();
    s.SetShared(a,nullptr); dump();
    s.SetShared(b,type); dump();
    s.SetOwned(ref,0); dump();
    s.SetShared(std::shared_ptr<void>{},nullptr); dump();
}
#include "binaryvalues_script.inc"

int main(int argc,char** argv) {
    return Run(argc>1 ? U(std::atoi(argv[1])) : 4096,"binaryvalues_port.tmp");
}
