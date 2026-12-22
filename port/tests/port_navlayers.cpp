#include "navlayers_fixture.h"
#include "../src/moho/NavigationPathLayer.h"

namespace navlayers {
using namespace Moho;
struct Native {
    using Ptr=std::shared_ptr<NavigationPathLayer>;
    Ptr owners[4];
    std::vector<Ptr> layers;
    explicit Native(bool) {
        for (U i=1;i<=3;++i) owners[i]=std::make_shared<NavigationPathLayer>(3,3);
    }
    U Size() const { return layers.size(); }
    void Resize(U n,U value) { ResizePathLayers(layers,n,owners[value]); }
    void Pop(U n) { layers.resize(layers.size()-n); }
    void Clear(bool) { layers.clear(); }
    void Counts() {
        for (U i=1;i<=3;++i) Out(owners[i].use_count()-1);
    }
    void Dump() {
        Out(Size());Out(layers.capacity());
        for (auto& layer:layers) {
            U i=0;
            while (i<4 && layer!=owners[i]) ++i;
            Out(i);
        }
        Counts();
    }
    void Finish(bool) { std::vector<Ptr>().swap(layers);Counts(); }
};
} // namespace navlayers
int main(int argc,char** argv) { return navlayers::Run<navlayers::Native>(argc,argv); }
