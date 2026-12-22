#include "vector_length.h"
#include "../placementmap_fixture.h"

namespace placementmap {
struct Ref {
    U table,strong,weak,id;
    static void __thiscall Dispose(Ref* r) { Check(!r->strong && r->weak==1);Release(r->id); }
    static void __thiscall Destroy(Ref* r) { Check(!r->strong && !r->weak); }
};
struct Pair { U key,id; Ref* control; };
struct Node { Node *left,*parent,*right;Pair value;unsigned char color,nil; };
struct Map { U proxy;Node* head;U size; };
static_assert(sizeof(Node)==28);
// 0xa55700 uses EBP for the parent node after saving it below its SEH record.
__attribute__((naked)) static void __stdcall CaptureLength(U,U) {
    __asm__ volatile("pushl 8(%esp)\n\tpushl 8(%esp)\n\tcall _CaptureVectorLengthError\n\t"
                     "movl %fs:0,%esp\n\tmovl -0x4c(%esp),%ebp\n\t"
                     "popl %eax\n\tmovl %eax,%fs:0\n\taddl $8,%esp\n\tret");
}
struct Original {
    U ops[3]{0,P(reinterpret_cast<void*>(Ref::Dispose)),P(reinterpret_cast<void*>(Ref::Destroy))};
    Ref refs[20]{};
    Map q{},other{};
    Original() {
        for (U j=1;j<20;++j) refs[j]={P(ops),1,1,j};
        for (Map* m:{&q,&other}) Check(Call(0xa54bd0,{0,0,0,0,P(m)})==P(m));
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
    U Find(U key) {
        Node* it=nullptr;
        Call(0xa54d10,{P(&it),P(&q)},{P(&key)});
        return it==q.head?~0u:it->value.id;
    }
    void Copy() {
        Map clone{};
        Call(0xa55600,{},{P(&clone),P(&q)});
        Check(clone.head!=q.head);
        Call(0xa54d70,{0,P(&other),P(&clone)});
        Call(0xa558d0,{P(&clone)});
    }
    void Swap(bool self) { Call(0xa54d70,{0,P(&q),P(self?&q:&other)}); }
    void Assign(bool self) { Call(0xa55690,{P(&q)},{P(self?&q:&other)}); }
    Node* At(U n) const {
        Node* it=q.head->left;
        while (n--) Call(0xa56a60,{0,0,P(&it)});
        return it;
    }
    void Erase(U first,U last) {
        Node* out=nullptr;
        Call(0xa563f0,{0,0,0,0,P(&q),P(&out)},{P(At(first)),P(At(last))});
        Check(out==At(first));
    }
    void Trace() const {
        std::printf(" %x:",Size());
        auto* it=q.head->left;
        if (Size()) {
            Check(Call(0xa56f70,{P(q.head->parent)})==P(q.head->right));
            Check(Call(0xa56f90,{P(q.head->parent)})==P(it));
        }
        for (U j=0;j<Size();++j) {
            Check(it!=q.head);
            const auto& v=it->value;
            Check(v.id<20 && v.control==(v.id?refs+v.id:nullptr));
            std::printf("%x.%x.%x,",v.key,v.id,v.control?v.control->strong:0);
            auto* prev=it;
            Call(0xa56a60,{0,0,P(&it)});
            auto* back=it;
            Call(0xa57030,{0,0,P(&back)});
            Check(back==prev);
        }
        Check(it==q.head);
    }
    void DropReferences() { for (auto& r:refs) if (r.id) Call(0x429250,{0,P(&r)}); }
    void Finish() {
        Call(0xa514a0,{P(&q)});
        Call(0xa558d0,{P(&other)});
        Check(!q.head && !other.head);
        for (auto& r:refs) Check(!r.strong && !r.weak);
    }
    static void Limits() {
        HookJump(0xf0dc2a,reinterpret_cast<void*>(CaptureLength));
        vector32::expectedMessage="map/set<T> too long";
        Map full{0,nullptr,0x15555554};
        Call(0xa55700,{0,0,0,0,0,P(&full)},{0,1,0,0});
        Check(vector32::captured);
        std::puts(vector32::expectedMessage);
    }
};
} // namespace placementmap
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return placementmap::Cases<placementmap::Original>(argc,argv);
}
