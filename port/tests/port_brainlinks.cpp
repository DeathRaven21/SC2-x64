#include "brainlinks_fixture.h"
#include "../src/moho/ScopedWeakPtr.h"
#include "../src/moho/SimulationCoords.h"

namespace brainlinks {
using namespace Moho;
struct Target { WeakLink* mWeakHead=nullptr; };
using Ref=ScopedWeakPtr<Target>;
struct Duo { Ref left,right; };

struct Native {
    Target objects[4];
    Target* Object(U i) { return i?&objects[i]:nullptr; }

    void Copy(U prior,U left,U right) {
        Ref old(Object(prior));
        Duo source{Ref(Object(left)),Ref(Object(right))};
        {
            Duo result(source);
            WeakLink* refs[]={&old,&source.left,&source.right,&result.left,&result.right};
            for (auto& object:objects) {
                std::putchar('|');
                U count=0;
                for (auto* link=object.mWeakHead;link;link=link->mNext) {
                    U index=0;
                    while (index<5 && link!=refs[index]) ++index;
                    Check(++count<=5 && index<5 && link->mOwner==&object.mWeakHead);
                    std::putchar('0'+index);
                }
            }
        }
        for (auto& object:objects) WEAK_InvalidateAll(object.mWeakHead);
        Check(!old.mOwner && !source.left.mOwner && !source.right.mOwner);
    }
    void Ring(U i) {
        gpg::DListNode links[9];
        for (int j=1;j<=8;++j) links[j].MoveToTailOf(links);
        links[i+1].Unlink();
        links[i+1].Unlink();
        for (auto& link:links)
            std::printf("%d%d",int(link.mPrev-links),int(link.mNext-links));
    }
    void Footprint(U packed) {
        SFootprint f{};
        f.mSizeX=packed&255;
        f.mSizeZ=(packed>>8)&255;
        std::printf("/%u",unsigned(f.MaxDimension()));
    }
};
} // namespace brainlinks

int main(int argc,char** argv) { return brainlinks::Cases<brainlinks::Native>(argc,argv); }
