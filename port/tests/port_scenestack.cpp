#include "../src/moho/UISceneStack.h"
#include "../src/moho/UISceneDisplay.h"
#include "../src/moho/UISceneTextures.h"
using BaseIO=gpg::BdfIO;
using File=gpg::Bdf;
#include "scenestack_fixture.h"

namespace scenestack {
using namespace Moho::ui;
struct Native {
    Memory io;
    SceneDisplay display;
    SceneTextures textures;
    SceneStackHost host{io};
    SceneStack stack{host};
    Scene* scenes[3]{};
    Native() {
        host.display=&display;
        host.textures=&textures;
        host.resolve=Backing;
        host.update=[](Element& item,float elapsed){ Tick(item.id,elapsed); };
        textures.collecting=true;
    }
    void Empty(Bytes data) {
        io.data=std::move(data);
        auto* scene=stack.Load("empty","file");
        Check(scene && scene->Layers().empty());
        stack.Remove("empty");
    }
    void Insert(U i) {
        SceneAnimations list;
        for (U n=0;n<i%33;++n) {
            auto item=std::make_unique<SceneAnimation>();
            item->current=n;
            list.Insert((i+n*17)%(n+1),std::move(item));
        }
        std::printf(" %u",U(list.items.capacity()));
        for (const auto& a:list.items) std::printf(".%u",U(a->current));
    }
    void Load(Case t,U j) {
        io.data=t.Make();
        host.width=t.Width();host.height=t.Height();
        auto name=Name(j);
        auto* scene=stack.Load(name.c_str(),"file");
        Check(scene && scene->active && scene->visible && scene->Layers().size()==t.Count());
        scenes[j]=scene;
        auto* animations=stack.Animations(scene);
        Check(animations && animations->items.size()==t.Animations());
        if (t.Animations()) animations->Play("animation0",j%2);
        scene->active=t.i%3!=1;
        scene->visible=t.i%5!=2;
        auto* first=scene->Layers().front();
        first->enabled=t.i%4!=2;
        Node(first->id,first->rect.x0,first->rect.x1,first->rect.y0,first->rect.y1,first->visible);
        Check(first->skipHit);
    }
    void Move(U i) {
        stack.Lower(scenes[(i+1)%3]);
        stack.Raise(scenes[i%3]);
    }
    void Select(U i) {
        host.current=scenes[(i+1)%3]->Layers()[0];
        host.capture=scenes[i%3]->Layers()[0];
    }
    void TickAll(U i) { stack.Update((i%16)*.125f); }
    void Remove(const char* name) { stack.Remove(name); }
    void Clear() { stack.Clear(); }
    void Dump() {
        auto& all=stack.Entries();
        Check(display.scenes.size()==all.size());
        std::printf(" s%d%d%d:%u",int(bool(host.current)),int(bool(host.capture)),
                    int(textures.collecting),U(all.size()));
        for (U j=0;j<all.size();++j) {
            auto& item=all[j];
            Check(item.scene.get()==display.scenes[j] && item.file->Count()==1);
            std::printf(" %s.%u/%u",item.alias.c_str(),U(item.animations.items.size()),
                        U(item.animations.items.capacity()));
            for (auto& a:item.animations.items)
                Animation(a->state,U(a->current),U(a->last),a->elapsed);
        }
    }
};
void CheckFailure() {
    Native test;
    Check(!test.stack.Load("missing","missing"));
    Check(test.stack.Entries().empty() && test.display.scenes.empty());
    Packed p;
    p.Space(152);
    Put(p.raw,144,1);
    test.io.data=p.Finish();
    Check(!test.stack.Load("invalid","invalid"));
    Check(test.stack.Entries().empty() && test.display.scenes.empty());
}
} // namespace scenestack
int main(int argc,char** argv) {
    scenestack::CheckFailure();
    int result=scenestack::Run<scenestack::Native>(argc,argv);
    try {
        Moho::SimVectorAppendCapacity<4>(0x3fffffffu);
        scenestack::Check(false);
    } catch (const std::length_error& e) { std::puts(e.what()); }
    return result;
}