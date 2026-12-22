#include "simreserve_fixture.h"
#include "../src/moho/SimVectorCount.h"
#include <memory>
#include <string>
#include <vector>

namespace simreserve {
using Moho::SimVectorCount;

struct Native {
    std::shared_ptr<U> tags[2]{std::make_shared<U>(1),std::make_shared<U>(2)};
    std::vector<std::shared_ptr<void>> meshes;
    std::vector<U*> armies,other;
    void Reserve(U n) {
        meshes.reserve(SimVectorCount<8>(n));
        armies.reserve(SimVectorCount<4>(n));
    }
    void Append(U k) {
        auto tag=tags[k%2].get();
        armies.push_back(k ? tag:nullptr);
        if (!k) meshes.emplace_back();
        else meshes.emplace_back(tags[k%2],k==4 ? nullptr:tag);
    }
    void Swap(bool self) {
        if (self) armies.swap(armies);
        else armies.swap(other);
    }
    void Trace() {
        Show(U(meshes.capacity()));
        for (auto& m:meshes) Show(m ? *static_cast<U*>(m.get()):0);
        for (auto& tag:tags) Show(U(tag.use_count()));
        for (auto* v:{&armies,&other}) {
            Show(U(v->capacity()));
            for (auto* t:*v) Show(t ? *t:0);
        }
    }
    template<U width> static void Bounds() {
        constexpr U maximum=0xffffffffu/width;
        Check(SimVectorCount<width>(maximum)==maximum);
        try { (void)SimVectorCount<width>(maximum+1); }
        catch (const std::length_error& e) {
            Check(std::string(e.what())=="vector<T> too long");
            return;
        }
        std::abort();
    }
    static void Exceptions() { Bounds<8>();Bounds<4>(); }
};
} // namespace simreserve

int main(int argc,char** argv) {
    return simreserve::Cases<simreserve::Native>(argc,argv);
}
