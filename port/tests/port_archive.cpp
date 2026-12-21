// port64_archive.exe: runs tests/archive_script.inc against the 64-bit port of the gpg archives.
#include "gpg/Archive.h"
#include <cstdlib>
#include <string>

static void* NodeAddr(int i);
static int NodeIndex(const void* p);
static void ScriptSave(int node, int version);
static int ScriptSaveArgs(int node, int version, bool* saveFields);
static int ScriptNew(int type);
static int ScriptLoadConstruct(int version, int* state, bool* loadFields);
static void ScriptLoad(int node, int version);
static void ScriptDelete(int node);

struct NodeType : gpg::RType { const char* mName = ""; const char* GetName() const override { return mName; } };
static NodeType g_types[4];
static gpg::BinaryWriteArchive* g_w; static gpg::BinaryReadArchive* g_r;
static std::shared_ptr<FILE> g_file;
static const char* kPath = "archive_port.tmp";

static void FnSave(gpg::WriteArchive*, void* obj, int version, gpg::RRef*) { ScriptSave(NodeIndex(obj), version); }
static void FnSaveArgs(gpg::WriteArchive*, void* obj, int version, gpg::RRef*, gpg::SerSaveConstructResult* r) { r->mState = ScriptSaveArgs(NodeIndex(obj), version, &r->mSaveFields); }
static void FnLoad(gpg::ReadArchive*, void* obj, int version, gpg::RRef*) { ScriptLoad(NodeIndex(obj), version); }
static void FnLoadConstruct(gpg::ReadArchive*, int version, gpg::RRef*, gpg::SerConstructResult* r) {
    int state = 0; bool load = true; int slot = ScriptLoadConstruct(version, &state, &load);
    gpg::RRef ref; ref.mObj = NodeAddr(slot); ref.mType = &g_types[2];
    if (state == 1) r->SetUnowned(ref, load ? 0 : 1); else if (state == 2) r->SetOwned(ref, load ? 0 : 1); else r->SetShared(ref, load ? 0 : 1);
}
template <int T> static gpg::RRef* FnNew(gpg::RRef* out) { out->mObj = NodeAddr(ScriptNew(T)); out->mType = &g_types[T]; return out; }
static void FnDelete(void* obj) { ScriptDelete(NodeIndex(obj)); }

static void A_setup() {
    static const char* const kNames[] = {"NodeA", "NodeB", "NodeWithArgs", "NodeNoNew"};
    for (int t = 0; t < 4; t++) {
        g_types[t].mName = kNames[t]; g_types[t].mVersion = 3 + t; g_types[t].mSerSave = FnSave; g_types[t].mSerLoad = FnLoad;
        g_types[t].mFuncs[2] = reinterpret_cast<void*>(&FnDelete);
        g_types[t].RegisterName();
    }
    g_types[0].mFuncs[0] = reinterpret_cast<void*>(&FnNew<0>); g_types[1].mFuncs[0] = reinterpret_cast<void*>(&FnNew<1>);
    g_types[2].mSerSaveConstructArgs = FnSaveArgs; g_types[2].mSerLoadConstruct = FnLoadConstruct;
}
static gpg::RRef Ref(int node, int type) { gpg::RRef r; r.mObj = node < 0 ? nullptr : NodeAddr(node); r.mType = &g_types[type]; return r; }
static void A_openWrite() { g_file.reset(fopen(kPath, "wb"), fclose); g_w = new gpg::BinaryWriteArchive(g_file); }
static void A_writeInt(int v) { g_w->WriteInt(v); }
static void A_writeString(const char* s) { g_w->WriteString(s); }
static void A_writePointer(int node, int type, int kind) { g_w->WritePointer(Ref(node, type), kind, nullptr); }
static void A_writeObject(int type, int node) { g_w->Write(&g_types[type], NodeAddr(node), nullptr); }
static void A_preRegister(int node, int type) { g_w->PreRegisterOwned(Ref(node, type)); }
static void A_closeWrite() { g_w->Close(); }
static int A_writeTypeCount() { return static_cast<int>(g_w->mTypes.size()); }
static int A_writePointerCount() { return static_cast<int>(g_w->mPointers.size()); }
static unsigned A_endWrite(unsigned* size) {
    delete g_w; g_w = nullptr; g_file.reset();
    FILE* f = fopen(kPath, "rb"); unsigned h = 2166136261u, n = 0; int c;
    while ((c = fgetc(f)) != EOF) { h = (h ^ static_cast<unsigned>(c)) * 16777619u; n++; }
    fclose(f); *size = n; return h;
}
static void A_openRead() { g_file.reset(fopen(kPath, "rb"), fclose); g_r = new gpg::BinaryReadArchive(g_file); }
static void A_readInt(int* v) { g_r->ReadInt(v); }
static std::string A_readString() { std::string s; g_r->ReadString(&s); return s; }
static int A_readPointer(int* state) { gpg::TrackedPointerInfo* p = g_r->ReadPointer(nullptr); *state = p->mState; return NodeIndex(p->mObj); }
static void A_readObject(int type, int node) { g_r->Read(&g_types[type], NodeAddr(node), nullptr); }
static void A_preRegisterRead(int node, int type) { g_r->PreRegister(Ref(node, type)); }
static int A_readTypeCount() { return static_cast<int>(g_r->mTypes.size()); }
static int A_readPointerCount() { return static_cast<int>(g_r->mPointers.size()); }
static void A_endRead() { delete g_r; g_r = nullptr; g_file.reset(); }

#include "archive_script.inc"

int main(int argc, char** argv) { return RunScript(argc > 1 ? atoi(argv[1]) : 3000); }
