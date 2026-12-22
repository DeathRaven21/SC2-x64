#include "UISceneStack.h"
#include "gpg/Bdf.h"
using BaseIO=gpg::BdfIO;
using File=gpg::Bdf;
#include "scenegroup_fixture.h"

namespace scenegroup {
using namespace Moho::ui;
struct Native {
    SceneStackHost host;
    SceneStack stack;
    Scene* scene;
    explicit Native(Memory& io):host(io),stack(host),scene(stack.Load("test","fixture")) {
        Check(scene);
        for (auto* e:scene->Layers()) Check(e->kind==Kind::Group && e->skipHit);
    }
    void Reverse(U i,bool changed) {
        auto copy=scene->Layers();
        auto snapshot=copy;
        copy.clear();
        U index=U(snapshot.size());
        for (auto it=snapshot.rbegin();it!=snapshot.rend();++it) {
            --index;
            auto& item=**it;
            Check(item.skipHit==(!changed || Skip(i,index)));
            Entry(item.id,item.skipHit);
        }
        Check(!index);
    }
    void Step(U i) {
        U n=0;
        for (auto* e:scene->Layers()) e->skipHit=Skip(i,n++);
        stack.Update(Elapsed(i));
    }
    U Pick(int x,int y,bool mode) {
        auto* e=scene->Pick(x,y,mode);
        return e?e->id:0;
    }
};
} // namespace scenegroup
int main(int argc,char** argv) { return scenegroup::Run<scenegroup::Native>(argc,argv); }
