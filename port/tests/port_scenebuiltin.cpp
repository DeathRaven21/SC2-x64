#include "../src/moho/UISceneBuiltins.h"
#include "../src/moho/UISceneStack.h"
#include "../src/moho/MauiEvent.h"
using BaseIO=gpg::BdfIO;
using File=gpg::Bdf;
#include "scenebuiltin_fixture.h"

namespace scenebuiltin {
using namespace Moho::ui;
struct Native {
    Case c;
    Memory io;
    Element control,button,parent;
    SceneStackHost host{io};
    SceneStack stack{host};
    SceneBuiltins builtins{stack};
    SceneActions table;
    SceneScroll bar;
    SceneAnimation* animation;
    explicit Native(Case test):c(test) {
        io.data=scenemenu::Case{c.i}.Make();
        auto* scene=stack.Load("test","fixture");
        Check(scene);
        auto* root=c.Kind()==18?scene->Layers().back():&parent;
        if (c.Kind()!=18) root->kind=c.Kind()==11?Kind::Scroll:Kind::Group;
        root->children.clear();
        root->rect={17,12,0,0};
        control.SetParent(c.Kind()?root:nullptr);
        button.SetParent(&control);
        button.kind=Kind::Button;
        button.visible=false;
        scene->AddLayer(control);
        auto a=std::make_unique<SceneAnimation>();
        a->scene=scene;
        a->name="Move";
        a->state=SceneAnimation::Paused;
        a->elapsed=3.5f;
        a->finished=[](){ Check(false); };
        animation=a.get();
        stack.Animations(scene)->items.push_back(std::move(a));
        bar.axis=c.Axis();bar.custom=c.Custom();bar.bounds=c.Limits(true);
        bar.customLines=[](int axis,float value){ Lines(true,axis,value); };
        if (c.Target()) {
            bar.query=[this](int axis){ Query(axis);return c.Limits(false); };
            bar.lines=[](int axis,float value){ Lines(false,axis,value); };
        }
        builtins.scroll=[this](Element& owner){ Check(&owner==&parent);return &bar; };
        builtins.play=[](const char* path){
            if (!Sound(path)) return false;
            Start();return true;
        };
        builtins.execute=Execute;
    }
    void Install() { builtins.Install(table);Check(table.Size()==9); }
    Bounds GetRange() { return bar.GetRange(); }
    bool Invoke(const char* name,const char* arg) {
        Moho::MauiEvent event;
        event.type=Moho::EMauiEventType(1+c.i%20);event.keyCode=int(c.Key());
        return table.Dispatch(control,event,name,arg);
    }
    void State() {
        Dump(animation->state,Bits(animation->elapsed),bool(animation->finished),
             button.rect.x0,button.rect.y0,button.visible);
    }
};
} // namespace scenebuiltin
int main(int argc,char** argv) { return scenebuiltin::Run<scenebuiltin::Native>(argc,argv); }