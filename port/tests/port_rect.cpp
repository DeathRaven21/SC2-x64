#include "gpg/Archive.h"
#include "gpg/Rect.h"
#include <cstdint>
#include <cstdlib>
#include <cstring>

static gpg::RType* types[2];

static void Metadata(int k) {
    const auto* t = types[k];
    printf("%s %d", t->GetName(), t->mSize);
    for (const auto& f : t->mFields)
        printf(" %s:%s:%d:%d:%d", f.mName, f.mType->GetName(), f.mOffset, f.mV, f.mDesc != nullptr);
    printf("\n");
}
struct Writer : gpg::BinaryWriteArchive {
    uint32_t* cursor;
    explicit Writer(uint32_t* p) : BinaryWriteArchive({}), cursor(p) {}
    void WriteInt(int x) override { memcpy(cursor++, &x, 4); }
    void WriteFloat(float x) override { memcpy(cursor++, &x, 4); }
};
struct Reader : gpg::BinaryReadArchive {
    const uint32_t* cursor;
    explicit Reader(const uint32_t* p) : BinaryReadArchive({}), cursor(p) {}
    void ReadInt(int* x) override { memcpy(x, cursor++, 4); }
    void ReadFloat(float* x) override { memcpy(x, cursor++, 4); }
};
static void Save(int k, uint32_t* input, uint32_t* wire) {
    Writer writer(wire);
    gpg::Rect2i i;
    gpg::Rect2f f;
    void* rect = k ? (void*)&f : (void*)&i;
    memcpy(rect, input, 16);
    types[k]->mSerSave(&writer, rect, 0, nullptr);
    if (writer.cursor != wire + 4) abort();
}
static void Load(int k, uint32_t* input, uint32_t* loaded) {
    Reader reader(input);
    gpg::Rect2i i{};
    gpg::Rect2f f{};
    void* rect = k ? (void*)&f : (void*)&i;
    types[k]->mSerLoad(&reader, rect, 0, nullptr);
    if (reader.cursor != input + 4) abort();
    memcpy(loaded, rect, 16);
}
#include "rect_script.inc"
int main(int argc, char** argv) {
    gpg::SER_RunHelpers();
    types[0] = gpg::RTYPE_Of<gpg::Rect2i>();
    types[1] = gpg::RTYPE_Of<gpg::Rect2f>();
    return RunScript(argc > 1 ? atoi(argv[1]) : 20000);
}
