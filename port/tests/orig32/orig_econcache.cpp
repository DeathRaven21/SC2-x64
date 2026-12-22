#include "vector_length.h"
#include "../econcache_fixture.h"

namespace econcache {
struct Pair { U key;Entry value; };
struct Node { Node *left,*parent,*right;Pair pair;unsigned char color,nil; };
struct Map { U proxy;Node* head;U size; };
static_assert(sizeof(Node)==36);
static int __cdecl OnExit(U f) { Check(f==0x10bce70);return 0; }
extern "C" __attribute__((used)) void __cdecl CaptureInvalid(U object,U info) {
    Check(info==0x1443560 && *reinterpret_cast<U*>(object)==0x130b3c0);
    for (U p:{object+12,object-28}) {
        auto* text=reinterpret_cast<stats32::Text*>(p);
        Check(std::string(text->c_str(),text->size)=="invalid map/set<T> iterator");
        Call(0x4034a0,{0,p});
    }
    vector32::captured=true;
}
__attribute__((naked)) static void __stdcall EndThrow(U,U) {
    __asm__ volatile("pushl 8(%esp)\n\tpushl 8(%esp)\n\tcall _CaptureInvalid\n\t"
                     "movl %fs:0,%esp\n\tpopl %eax\n\tmovl %eax,%fs:0\n\taddl $8,%esp\n\tret");
}
struct Original {
    Map& q=*reinterpret_cast<Map*>(0x18efec8);
    Original() {
        Call(0x108bb00);
        Check(!q.size && q.head && q.head->nil && q.head->color &&
              q.head->left==q.head && q.head->right==q.head && q.head->parent==q.head);
    }
    ~Original() { Call(0x10bce70);Check(!q.size && !q.head); }
    U Size() const { return q.size; }
    Node* At(U index) const {
        Node* it=q.head->left;
        while (index--) Call(0xa5cd80,{0,0,P(&it)});
        return it;
    }
    void Get(U key,const Entry& v) {
        auto& ref=*reinterpret_cast<Entry*>(Call(0xa5be70,{P(&key)}));
        Print(ref);
        ref=v;
    }
    void Insert(U key,const Entry& v,U pos) {
        Pair pair{key,v};
        Node* out=nullptr;
        Call(0xa5c0c0,{P(&pair)},{P(&out),P(At(pos))});
        Check(out!=q.head && out->pair.key==key);
        Print(out->pair.value);
    }
    void Find(U key) {
        auto show=[&](Node* it) {
            if (it==q.head) std::printf("*");
            else std::printf("%x:",it->pair.key);
        };
        Node *first=nullptr,*found=nullptr,*range[2]{};
        Call(0xa5c800,{P(&key)},{P(range)});
        Call(0xa5c290,{P(&first)},{P(&key)});
        Call(0xa5bfd0,{0,0,0,0,P(&key),P(&found)});
        Check(first==range[0]);
        show(first);show(range[1]);show(found);
    }
    U Remove(U k) { return Call(0xa5bf40,{},{P(&k)}); }
    void Erase(U index) {
        Node* out=nullptr;
        Call(0xa5c540,{},{P(&out),P(At(index))});
        Check(out==At(index));
    }
    void Erase(U first,U last) {
        Node* out=nullptr;
        Call(0xa5c1e0,{0,0,0,0,P(&out)},{P(At(first)),P(At(last))});
        Check(out==At(first));
    }
    void Trace() {
        std::printf(" %x:",Size());
        auto* it=q.head->left;
        if (Size()) {
            Check(Call(0xa5cbe0,{P(q.head->parent)})==P(q.head->right));
            Check(Call(0xa5cc00,{P(q.head->parent)})==P(it));
        }
        for (U i=0;i<Size();++i) {
            Check(it!=q.head);
            std::printf("%x=",it->pair.key);Print(it->pair.value);
            auto* prev=it;
            Call(0xa5cd80,{0,0,P(&it)});
            auto* back=it;
            Call(0xa5cd20,{0,0,P(&back)});
            Check(prev==back);
        }
        Check(it==q.head);
    }
    void Clear() { Call(0xa5bf90); }
    static void Limits() {
        Original h;
        HookJump(0xf0dc2a,reinterpret_cast<void*>(EndThrow));
        Node* out=nullptr;
        Call(0xa5c540,{},{P(&out),P(h.q.head)});
        Check(vector32::captured);
        std::puts("invalid map/set<T> iterator");
        HookJump(0xf0dc2a,reinterpret_cast<void*>(vector32::CaptureThrow));
        vector32::expectedMessage="map/set<T> too long";
        vector32::captured=false;
        h.q.size=0x0ccccccb;
        Call(0xa5c8b0);
        h.q.size=0;
        Check(vector32::captured);
        std::puts(vector32::expectedMessage);
    }
};
} // namespace econcache
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    HookJump(0xefdfec,reinterpret_cast<void*>(econcache::OnExit));
    return econcache::Cases<econcache::Original>(argc,argv);
}
