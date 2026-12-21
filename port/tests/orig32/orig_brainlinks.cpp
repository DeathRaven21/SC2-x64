#include "orig32.h"
#include "../brainlinks_fixture.h"

namespace brainlinks {
inline U Ptr(const void* p) { return U(reinterpret_cast<std::uintptr_t>(p)); }

struct Original {
    struct Link { Link** owner; Link* next; };
    Link* objects[4]{};
    Link links[5]{};
    void Set(Link& item,U i) {
        if (i) {
            item.owner=&objects[i];
            item.next=objects[i];
            objects[i]=&item;
        }
    }
    void Copy(U prior,U left,U right) {
        Set(links[0],prior);Set(links[1],left);Set(links[2],right);
        Call(0x62f900,{Ptr(links+3),Ptr(links+1)});
        for (auto& head:objects) {
            std::putchar('|');
            U count=0;
            for (auto* link=head;link;link=link->next) {
                Check(++count<=5 && link>=links && link<links+5 && link->owner==&head);
                std::putchar('0'+int(link-links));
            }
        }
    }
    void Ring(U i) {
        struct Node { Node* prev;Node* next; };
        Node ring[9]{};
        for (U j=0;j<9;++j) ring[j]={ring+(j+8)%9,ring+(j+1)%9};
        Call(0x6306c0,{Ptr(ring+i+1)});
        Call(0x6306c0,{Ptr(ring+i+1)});
        for (auto& link:ring)
            std::printf("%d%d",int(link.prev-ring),int(link.next-ring));
    }
    void Footprint(U packed) {
        std::printf("/%u",Call(0x63d5c0,{0,Ptr(&packed)})&255);
    }
};
} // namespace brainlinks
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return brainlinks::Cases<brainlinks::Original>(argc,argv);
}
