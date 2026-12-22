#include "ref_view.h"
#include "../templatesort_fixture.h"
#include <memory>

namespace templatesort {
struct Item { float x; U y,z,index; reftest::Text name; };
static_assert(sizeof(Item)==44);
struct Original {
    static void Sort(const Input& entries,U kind) {
        U n=U(entries.size());
        auto items=std::make_unique<Item[]>(n+1);
        for (U i=0;i<n;++i) {
            auto& e=entries[i];
            items[i].x=float(i);
            items[i].y=e.y;
            items[i].z=e.z;
            items[i].index=e.index;
            items[i].name.assign(e.name.data(),e.name.size());
        }
        U first=P(items.get()),last=first+n*sizeof(Item);
        if (kind==1 || kind==2) Call(0xa935b0,{},{first,last,kind-1,0});
        else if (kind==3) {
            Call(0xa93c40,{0,0,0,0,last,first},{0});
            if (n>1) {
                Call(0xa946f0,{0,last,0,0,first},{0});
                last-=sizeof(Item);
            }
            Call(0xa93c70,{0,first},{last,0});
        } else if (kind==4 && n>2) {
            U bounds[2]{};
            Call(0xa93ac0,{},{P(bounds),first,last,0});
            std::printf(" %u:%u",U((bounds[0]-first)/sizeof(Item)),U((bounds[1]-first)/sizeof(Item)));
        } else if (kind==5 && n>1) {
            Call(0xa93f80,{0,first,0,0,U(last-sizeof(Item))});
        } else if (kind==6 && n>1) {
            Call(0xa94720,{},{first,U(last-sizeof(Item)),last});
        } else if (kind==7 && n<=32) Call(0xa93c90,{0,last,first},{0});
        else Call(0xa92d60,{0,0,0,0,last,first},{0});
        for (U i=0;i<n;++i) {
            auto& e=items[i];
            Record(entries,e.x,e.y,e.z,e.index,std::string(reftest::Data(e.name),e.name.size));
        }
    }
};
} // namespace templatesort
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return templatesort::Run<templatesort::Original>(argc,argv);
}
