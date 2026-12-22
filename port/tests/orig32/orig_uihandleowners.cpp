#include "vector_length.h"
#include "../uihandleowners_fixture.h"

namespace uihandleowners {
struct Ref {
    U table,strong,weak,id;
    static void __thiscall Dispose(Ref* r) { Check(!r->strong && r->weak==1);Release(r->id); }
    static void __thiscall Destroy(Ref* r) { Check(!r->strong && !r->weak); }
};
struct Pair { U key,id; Ref* control; };
struct Node { Node *left,*parent,*right;Pair value;unsigned char color,nil; };
struct Map { U proxy;Node* head;U size; };
static_assert(sizeof(Node)==28);
struct Handle { U id;Ref* control; };
struct Handles { Handle first,second; };
struct Array { U proxy;Handles *first,*last,*end; };
static_assert(sizeof(Handles)==16);
static U onExit;
static int __cdecl OnExit(U f) { onExit=f;return 0; }
struct Original {
    U ops[3]{0,P(reinterpret_cast<void*>(Ref::Dispose)),P(reinterpret_cast<void*>(Ref::Destroy))};
    Ref refs[20]{};
    Map& q=*reinterpret_cast<Map*>(0x18efee8);
    Array& values=*reinterpret_cast<Array*>(0x18efed8);
    Original() {
        for (U j=1;j<20;++j) refs[j]={P(ops),1,1,j};
        Call(0x108bb50);
        Check(onExit==0x10bced0 && !values.first && !values.last && !values.end);
        Call(0x108bb60);
        Check(onExit==0x10bcee0 && !q.size && q.head && q.head->nil && q.head->color &&
              q.head->left==q.head && q.head->right==q.head && q.head->parent==q.head);
    }
    void Reserve(U n) {
        if (!n) return;
        values.first=values.last=reinterpret_cast<Handles*>(Call(0xefe00e,{},{n*16}));
        values.end=values.first+n;
    }
    void Append(U a,U b) {
        auto handle=[&](U j) {
            if (j) ++refs[j].strong;
            return Handle{j,j?refs+j:nullptr};
        };
        Check(values.last!=values.end);
        *values.last++={handle(a),handle(b)};
    }
    U Size() const { return q.size; }
    bool Insert(U key,U index) {
        struct { Node* where;unsigned char inserted; } out{};
        Pair pair{};
        Ref* r=index?&refs[index]:nullptr;
        if (r) ++r->strong;
        Call(0xa572c0,{},{P(&pair),key,index,P(r)});
        Check(pair.key==key && pair.id==index && pair.control==r);
        Call(0xa54c50,{P(&q)},{P(&out),P(&pair)});
        Check(out.where!=q.head && out.where->value.key==key);
        Call(index&1?0xa533d0:0xa53410,{P(&pair)});
        return out.inserted;
    }
    Node* At(U n) const {
        Node* it=nullptr;
        Call(0xa5dac0,{P(&it),P(q.head->left)});
        while (n--) Call(0xa5db00,{0,0,P(&it)});
        return it;
    }
    void Erase(U first,U last) {
        Node* out=nullptr;
        Call(0xa5d3b0,{0,0,0,0,P(&out)},{P(At(first)),P(At(last))});
        Check(out==At(first));
    }
    void Trace() const {
        std::printf(" %x:",Size());
        auto* it=At(0);
        if (Size()) {
            Check(Call(0xa5d9c0,{P(q.head->parent)})==P(q.head->right));
            Check(Call(0xa5d9e0,{P(q.head->parent)})==P(it));
        }
        for (U j=0;j<Size();++j) {
            Check(it!=q.head);
            const auto& v=it->value;
            Check(v.id<20 && v.control==(v.id?refs+v.id:nullptr));
            std::printf("%x.%x.%x,",v.key,v.id,v.control?v.control->strong:0);
            Call(0xa5db00,{0,0,P(&it)});
        }
        Check(it==q.head);
    }
    void DropReferences() { for (auto& r:refs) if (r.id) Call(0x429250,{0,P(&r)}); }
    void DropPairs() { Call(0xa5d140);Check(!values.first && !values.last && !values.end); }
    void Finish() {
        Call(0x10bcee0);
        Check(!q.size && !q.head);
        Call(0x10bced0);
        Check(!values.first && !values.last && !values.end);
        for (auto& r:refs) Check(!r.strong && !r.weak);
    }
    static void Limits() {
        HookJump(0xf0dc2a,reinterpret_cast<void*>(vector32::CaptureAlignedThrow));
        Call(0xa5d2a0);
        Check(vector32::captured);
        std::puts(vector32::expectedMessage);
    }
};
} // namespace uihandleowners
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    HookJump(0xefdfec,reinterpret_cast<void*>(uihandleowners::OnExit));
    return uihandleowners::Cases<uihandleowners::Original>(argc,argv);
}
