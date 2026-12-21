#include "../shaderpresets_fixture.h"
#include "statvalues.h"
#include "script_state.h"

namespace presets {

using stats32::Text;
struct Entry { U state,value,extra; };
struct Node {
    Node *left,*parent,*right;
    Text key;
    stats32::Vector<Entry>* list;
    uint8_t color,nil;
};
struct Tree {
    U proxy;
    Node* head;
    U size;
};
struct Library {
    U pad[32];
    Tree samplers,renderStates;
};
static_assert(offsetof(Node,nil)==0x2d && offsetof(Library,renderStates)==0x8c);

static U slots[2],cd[]{P(slots)},renderer[40];
static U __cdecl GetDevice() { return P(cd); }
static U __thiscall GetRenderer(U) { return P(renderer); }

// Substitute only the script file read. Use the original parser, the
// supplied environment table and the same setfenv/call as 0x5039d1.
static U __cdecl Execute(const char* filename,U* environment) {
    if (std::strcmp(filename,path)) std::abort();
    const U state=reinterpret_cast<U*>(environment[0])[7];
    if (script32::Load(state,chunk.c_str(),filename)) std::abort();
    Call(0x4267e0,{0,P(environment)});
    Call(0x50e290,{environment[0]});
    Call(0xececd0,{},{state,0,0});
    return 1;
}

static void Visit(Node* node,bool sampler,bool release) {
    if (node->nil) return;
    Visit(node->left,sampler,release);
    std::printf(" [%s]",node->key.c_str());
    for (auto* p=node->list->begin;p!=node->list->end;++p)
        State(p->state,p->value,sampler ? p->extra : 0);
    Visit(node->right,sampler,release);
    if (release) {
        stats32::Take(node->key);
        std::free(node->list->begin);
        std::free(node->list);
        std::free(node);
    }
}

static void Print(Tree& tree,bool sampler,bool release) {
    Visit(tree.head->parent,sampler,release);
    if (release) std::free(tree.head);
    std::printf("|");
}

void Test(const char* force) {
    Library library{};
    Call(0x466ea0,{0,0,0,0,P(&library.samplers)});
    Call(0x466ea0,{0,0,0,0,P(&library.renderStates)});
    Text filename{},key{};
    stats32::Init(filename,path);
    stats32::Init(key,force);
    Call(0x4641f0,{0,P(&filename)},{P(&library)});
    Print(library.samplers,true,false);
    Print(library.renderStates,false,true);
    Call(0x461d70,{0,0,0,0,0,P(&key)},{P(&library)});
    Print(library.samplers,true,true);
    stats32::Take(filename);
    stats32::Take(key);
}
// The in-capacity branch also supports insertion in the middle. Exercise
// both that path and inserting at end independently of the Lua script.
void TestInsert(U i) {
    Entry data[]{{1,2,3},{4,5,6},{7,8,9},{},{}};
    stats32::Vector<Entry> list{0,data,data+3,data+5};
    Entry added{i,i+1,i+2};
    Entry* result=nullptr;
    Call(0x4692d0,{0,0,0,0,0,P(&list)},{P(&result),P(data+i%4),P(&added)});
    if (result!=data+i%4 || list.end!=data+4) std::abort();
    for (Entry* p=list.begin;p!=list.end;++p) State(p->state,p->value,p->extra);
}
} // namespace presets

int main(int argc,char** argv) {
    using namespace presets;
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    HookJump(0xf05a6b,reinterpret_cast<void*>(&_stricmp));
    HookJump(0x4332a0,reinterpret_cast<void*>(&GetDevice));
    HookJump(0x503090,reinterpret_cast<void*>(&Execute));
    slots[1]=P(reinterpret_cast<void*>(&GetRenderer));
    renderer[0x9c/4]=P(&device);
    return Run(argc,argv);
}
