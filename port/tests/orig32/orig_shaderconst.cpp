#include "../shaderconst_fixture.h"
#include "statvalues.h"

namespace shaderconst {
struct Entry { int index; D3DXCONSTANT_DESC desc; ID3DXConstantTable* table; D3DXHANDLE handle; };
struct Node {
    Node *left,*parent,*right;
    stats32::Text key;
    Entry* value;
    uint8_t color,nil;
};
struct Tree {
    U proxy;
    Node* head;
    U size;
};
struct Library {
    U pad[22];
    Tree vertex,pixel;
    stats32::Vector<Entry*> entries;
};
struct Indices { int vertex,pixel; };
static_assert(sizeof(Entry)==0x3c && offsetof(Entry,table)==0x34);
static_assert(offsetof(Node,nil)==0x2d && offsetof(Library,entries)==0x70);
static Library library{};
static U cdSlots[16],cd[]{P(cdSlots)},renderer[40];
static U __cdecl GetCD() { return P(cd); }
static U __thiscall GetLibrary(U) { return P(&library); }
static U __thiscall GetRenderer(U) { return P(renderer); }

void Test(const Case& t) {
    Entry data[4]{};
    Entry* pointers[4]{};
    for (unsigned i=0;i<4;++i) {
        pointers[i]=data+i;
        data[i].index=int(i);
        data[i].desc.RegisterIndex=t.reg[i];
        data[i].table=tables+i;
        data[i].handle=handles+i;
    }
    library.entries={0,pointers,pointers+4,pointers+4};
    Node roots[2]{},items[2]{};
    for (int i=0;i<2;++i) {
        roots[i].nil=1;
        items[i].left=items[i].parent=items[i].right=roots+i;
        stats32::Init(items[i].key,t.key.c_str());
    }
    auto install=[&](U mask,U first) {
        for (U i=0;i<2;++i) {
            U present=(mask>>i)&1;
            roots[i].left=roots[i].parent=roots[i].right=present ? items+i : roots+i;
            items[i].value=data+first+i;
            (i ? library.pixel : library.vertex)={0,roots+i,present};
        }
    };
    auto* globals=reinterpret_cast<Indices*>(0x1527b28);
    for (unsigned i=0;i<numNames;++i) Call(0x45f360,{P(globals+i)});
    auto snapshot=[&]() {
        for (unsigned i=0;i<numNames;++i)
            Slot(i,globals[i].vertex,globals[i].pixel);
        std::printf("|");
    };
    Indices lookup{};
    Call(0x45f360,{P(&lookup)});
    install(t.mask,0);
    Call(0x45e080,{0,0,0,0,P(t.key.c_str())});
    snapshot();
    Call(0x45e080,{0,0,0,0,P(t.name.c_str())});
    snapshot();
    Call(0x45fbe0,{},{P(&lookup),P(t.lookup.c_str())});
    Pair(lookup.vertex,lookup.pixel);
    install(3,2);
    Call(0x45e080,{0,0,0,0,P(t.name.c_str())});
    snapshot();
    Call(0x45fbe0,{},{P(&lookup),P(t.name.c_str())});
    Pair(lookup.vertex,lookup.pixel);

    Indices pair{t.mask&1 ? 0 : -1,t.mask&2 ? 3 : -1};
    globals[0]=globals[7]=globals[16]=pair;
    U v=P(t.values);
    Call(0x45f380,{P(&pair)},{U(t.flag)});
    Call(0x45f420,{P(&pair)},{U(t.value)});
    Call(0x45f4c0,{},{floats::Bits(t.values[0])});
    Call(0x45f570,{v},{P(&pair)});
    Call(0x45f660,{v},{P(&pair)});
    Call(0x45f760,{P(&pair)},{v});
    Call(0x45f800,{P(&pair)},{v+16});
    Call(0x45f8a0,{P(&pair)},{v,t.count});
    Call(0x45f950,{0,0,0,0,0,t.regs},{v});
    Call(0x45fa00,{P(globals+7)},{v});
    Call(0x45faa0,{P(&pair)},{v,t.count});
    Call(0x45fb40,{P(&pair)},{v,t.count});
    for (auto& item:items) stats32::Take(item.key);
}
}

int main(int argc,char** argv) {
    using namespace shaderconst;
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    HookJump(0xf05a6b,reinterpret_cast<void*>(&_stricmp));
    HookJump(0x4332a0,reinterpret_cast<void*>(&GetCD));
    cdSlots[1]=P(reinterpret_cast<void*>(&GetRenderer));
    cdSlots[15]=P(reinterpret_cast<void*>(&GetLibrary));
    renderer[39]=P(&device);
    return Run(argc,argv);
}
