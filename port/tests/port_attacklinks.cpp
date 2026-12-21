#include "attacklinks_fixture.h"
#include "../src/moho/Entity.h"
#include "../src/moho/ScopedWeakPtr.h"
#include <vector>

namespace attacklinks {
using namespace Moho;
struct Native {
    Entity targets[3];
    using Link=ScopedWeakPtr<Entity>;
    Link links[count];
    static void Init() {}
    void Set(U i,U dst) { links[i].Set(dst<3 ? &targets[dst]:nullptr); }
    void Copy(U i,U src) { links[i]=links[src]; }                              // 0x6992e0
    void Log(const Link* extra=nullptr,U size=0) const {
        for (auto& t:targets) {
            std::putchar('/');
            U k=0;
            for (auto* p=t.mWeakHead;p;p=p->mNext) {
                Check(++k<=count+size && p->mOwner==&t.mWeakHead);
                U i=0;
                while (i<count+size && p!=(i<count ? &links[i]:&extra[i-count])) ++i;
                Check(i<count+size);
                Mark(i);
            }
        }
    }
    void Unwind(U n) {
        struct Exit {};
        try {
            // The command vector copies and destroys these same two-word
            // links. Throw after construction to exercise the cleanup path.
            std::vector<Link> dest(links,links+n);
            Log(dest.data(),n);
            throw Exit{};
        } catch (const Exit&) {
            Log();
        }
    }
};
} // namespace attacklinks

int main(int argc,char** argv) {
    return attacklinks::Cases<attacklinks::Native>(argc>1 ? std::atoi(argv[1]):512);
}
