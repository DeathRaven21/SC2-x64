#include "../src/moho/RefDigest.h"
#include "ref_native.h"
#include "ref_fixture.h"
#include <sstream>

namespace reftest {
static int GetCount(const Ref& r) { return Moho::REF_GetCount(r); }
static Ref GetField(const Ref& r,unsigned n) { return Moho::REF_GetField(r,n); }
static Ref Subscript(const Ref& r,int i) { return Moho::REF_Subscript(r,i); }
static std::string Lexical(const Ref& r) { return Moho::REF_GetLexical(r); }
static std::string Digest(const Ref& r,std::string* out,unsigned depth) {
    std::ostringstream trace;
    gpg::MD5Context context;
    context.Init();
    Moho::REF_UpdateDigest(context,r,out ? &trace : nullptr,depth);
    gpg::MD5Digest digest;
    context.Final(digest.data());
    if (out) *out=trace.str();
    return gpg::MD5Context::Hex(digest.data());
}
}
#include "refdigest_script.inc"
int main(int argc,char** argv) { reftest::Run(argc>1 ? std::atoi(argv[1]) : 512); }
