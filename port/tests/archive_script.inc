// Differential test script for the gpg archives (exe 0xb66260 .. 0xb67190 and the binary archives 0xb5b340 ..).
// A random graph of nodes is written through a binary write archive and read back through a binary read archive;
// the transcript holds the bytes written and everything the read side reports.
// Node types 0..3 (all with save and load functions; type 2 also has constructor arguments; type 3 has no "new"
// function and no load-constructor, so writing a pointer to it is an error in the archive).
// The including file provides the A_ adapters and calls ScriptSave / ScriptSaveArgs / ScriptLoad / ScriptLoadConstruct
// / ScriptNew / ScriptDelete from the type functions it installs. Objects are slots of g_nodes; adapters translate
// between slot numbers and addresses with NodeAddr / NodeIndex.
// Not covered: pointer-interface types (RType::IsPointer), shared_ptr tracking, text archives, and reading a
// stream that makes the original read archive fail in the middle of a new object (it dereferences a null type).
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <string>

static uint32_t g_rng = 0xa5c41f3du;
static uint32_t Rnd() { g_rng ^= g_rng << 13; g_rng ^= g_rng >> 17; g_rng ^= g_rng << 5; return g_rng; }
static uint32_t Rn(uint32_t n) { return n ? Rnd() % n : 0; }

enum { kNodes = 24, kTypes = 4, kKids = 3 };
struct Node { int type; int value; int kid[kKids]; int kind[kKids]; bool used; };
static Node g_nodes[kNodes * 2 + 8];             // the first kNodes are written, the rest receive what is read (roots
                                                 // written by value come back as extra objects)
static bool g_allowBad = false;                  // this case may provoke archive errors (it is then not read back)
static int g_made = 0;                           // read side: next free slot of the second half
static void* NodeAddr(int i) { return &g_nodes[i]; }
static int NodeIndex(const void* p) { return p ? static_cast<int>(static_cast<const Node*>(p) - g_nodes) : -1; }

// --- callbacks from the archives (through the adapters) ---
static void ScriptSave(int node, int version) {
    Node& n = g_nodes[node];
    printf(" save(%d v%d)", node, version);
    A_writeInt(n.value);
    if (n.value & 1) A_writeString(std::string(static_cast<size_t>(n.value & 0x1f), static_cast<char>('a' + (n.value >> 5) % 26)).c_str());
    for (int k = 0; k < kKids; k++) {
        A_writeInt(n.kind[k]);
        A_writePointer(n.kid[k], n.kid[k] < 0 ? 0 : g_nodes[n.kid[k]].type, n.kind[k]);
    }
}
static int ScriptSaveArgs(int node, int version, bool* saveFields) {       // type 2: returns the state it reports
    Node& n = g_nodes[node];
    printf(" args(%d v%d)", node, version);
    A_writeInt(n.value ^ 0x5555);
    *saveFields = (n.value & 4) == 0;
    return g_allowBad ? 1 + (n.value >> 3) % 3 : 1;
}
static int ScriptNew(int type) {
    int slot = kNodes + g_made++;
    if (slot >= kNodes * 2 + 8) { printf(" node pool exhausted\n"); exit(5); }
    g_nodes[slot] = Node(); g_nodes[slot].type = type; g_nodes[slot].used = true;
    for (int k = 0; k < kKids; k++) g_nodes[slot].kid[k] = -1;
    printf(" new(t%d)=%d", type, slot - kNodes);
    return slot;
}
static int ScriptLoadConstruct(int version, int* state, bool* loadFields) { // type 2
    int key = 0; A_readInt(&key); key ^= 0x5555;
    int slot = ScriptNew(2); g_nodes[slot].value = key;
    *loadFields = (key & 4) == 0; *state = 1;      // only clean cases are read back, and those report state 1
    printf(" construct(v%d key %d)", version, key);
    return slot;
}
static void ScriptLoad(int node, int version) {
    Node& n = g_nodes[node];
    A_readInt(&n.value);
    printf(" load(%d v%d value %d", node - kNodes, version, n.value);
    if (n.value & 1) printf(" str=[%s]", A_readString().c_str());
    for (int k = 0; k < kKids; k++) {
        int kind = 0, state = 0; A_readInt(&kind);
        int kid = A_readPointer(&state);
        n.kid[k] = kid; n.kind[k] = kind;
        printf(" kid%d=%d/%d", k, kid < 0 ? -1 : kid - kNodes, state);
    }
    printf(")");
}
static void ScriptDelete(int node) { printf(" delete(%d)", node - kNodes); g_nodes[node].used = false; }

static int RunScript(int cases) {
    if (getenv("SC2_UNBUFFERED")) setvbuf(stdout, nullptr, _IONBF, 0);     // for finding a crash: nothing is lost in the buffer
    A_setup();
    for (int id = 0; id < cases; id++) {
        printf("case %d", id);
        // A random graph: kids point to any node (cycles included) or to nothing.
        // The cases that provoke errors (a pointer to a type that cannot be constructed, an object owned twice,
        // pre-registered twice ...) use nodes without kids and few distinct roots, so every error happens at the
        // top level. After an error inside a nested write the original goes on using a freed map entry, and what
        // it then does depends on its memory allocator.
        bool allowBad = Rn(6) == 0; g_allowBad = allowBad;              // now and then: type 3 behind a pointer, or conflicting owners
        for (int i = 0; i < kNodes; i++) {
            Node& n = g_nodes[i]; n.type = static_cast<int>(Rn(allowBad ? 4u : 3u)); n.value = static_cast<int>(Rnd() & 0xffff); n.used = true;
            for (int k = 0; k < kKids; k++) { n.kid[k] = (!allowBad && Rn(3)) ? static_cast<int>(Rn(kNodes)) : -1; n.kind[k] = allowBad ? 1 + static_cast<int>(Rn(3)) : (Rn(4) ? 1 : 3); }
        }
        int roots = 1 + static_cast<int>(Rn(3)), root[3], how[3];
        A_openWrite();
        for (int r = 0; r < roots; r++) {
            root[r] = static_cast<int>(Rn(allowBad ? 4u : static_cast<uint32_t>(kNodes))); how[r] = static_cast<int>(Rn(4));
            // In clean cases, pre-registering and owning are only valid for an object the archive has not seen yet.
            if (!allowBad && r > 0 && (how[r] == 1 || how[r] == 3)) how[r] = 2;
            // Owning a root through a pointer is left to the error cases: a shared pointer back to the root from
            // inside its own graph makes the root shared before the archive gets to mark it owned, which it rejects.
            if (!allowBad && how[r] == 3) how[r] = 2;
            printf(" W%d:%d", how[r], root[r]);
            if (how[r] == 0) A_writeObject(g_nodes[root[r]].type, root[r]);                       // by value
            else if (how[r] == 1) { A_preRegister(root[r], g_nodes[root[r]].type); A_writeObject(g_nodes[root[r]].type, root[r]); }
            else A_writePointer(root[r], g_nodes[root[r]].type, how[r] == 2 ? 1 : 2);
            A_writeInt(0x600d + r);
        }
        if (Rn(2)) { printf(" close"); A_closeWrite(); }
        printf(" types=%d ptrs=%d", A_writeTypeCount(), A_writePointerCount());
        unsigned size = 0, hash = A_endWrite(&size);
        printf(" file=%u/%08x", size, hash);
        // read it back when nothing went wrong while writing (a failed write leaves a stream the original read
        // archive cannot survive)
        if (!allowBad) {
            g_made = 0;
            A_openRead();
            for (int r = 0; r < roots; r++) {
                printf(" R%d:", how[r]);
                if (how[r] == 0 || how[r] == 1) {
                    int slot = ScriptNew(g_nodes[root[r]].type);
                    if (how[r] == 1) A_preRegisterRead(slot, g_nodes[slot].type);
                    A_readObject(g_nodes[slot].type, slot);
                } else { int state = 0; int got = A_readPointer(&state); printf(" ->%d/%d", got < 0 ? -1 : got - kNodes, state); }
                int mark = 0; A_readInt(&mark); printf(" mark=%x", mark);
            }
            printf(" rtypes=%d rptrs=%d", A_readTypeCount(), A_readPointerCount());
            A_endRead();
        }
        printf("\n");
    }
    printf("done %d cases\n", cases);
    return 0;
}
