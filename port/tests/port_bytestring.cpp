#include "gpg/ByteString.h"
#include "gpg/Str.h"
#include "float_fixture.h"
using Text = gpg::ByteString;
static int Encode(wchar_t c, int limit, char* out) {
    return int(gpg::STR_EncodeUtf8Char(c, limit < 0 ? nullptr : out + limit, out) - out);
}
#include "bytestring_script.inc"
int main(int argc, char** argv) {
    Text t;
    t.Format("%04300d", 1);
    if (!t.Data() || std::strlen(t.Data()) != 4096) return 3;
    t = Text();
    const char bounded[2] = {'a','b'};
    t.Append(bounded, 2);
    t.Insert(9, "xyz");
    if (std::strcmp(t.Data(), "ab")) return 4;
    return Run(argc > 1 ? std::atoi(argv[1]) : 12000);
}
