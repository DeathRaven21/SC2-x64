#include "../src/moho/UISceneEditInput.h"
#include "../src/moho/UISceneEdit.h"
#include "../src/moho/MauiEvent.h"
#include "../src/moho/UISceneConsole.h"
#include "../src/moho/GameBrowser.h"
#include "editinput_fixture.h"
using BaseIO=gpg::BdfIO;
using File=gpg::Bdf;
#include "editinit_fixture.h"

namespace editinput {
using namespace Moho;
using namespace Moho::ui;
struct Font {
    struct GlyphRecord { float advance; };
    GlyphRecord Glyph(wchar_t) { return {4.5f}; }
    float Width(const char*) { return 0; }
    int Fit(const char* text,float x) { return editinput::Fit(text,x); }
};
struct Native {
    Element boxes[3],filler;
    SceneEditInput input;
    LayerList layers;
    Font font;
    Native() {
        input.readText=ReadText;
        input.writeText=[](const std::wstring& value) { WriteText(value.c_str()); };
        input.metrics=[this](Element&){return EditMetrics(&font);};
        for (int i=0;i<3;++i) {
            auto& e=boxes[i];
            e.kind=Kind::Edit;e.rect={4,0,404,32};
            auto edit=EditBox(e);edit.c.limit=Limit();edit.SetText(Contents(i));
            for (int event:{5,6,7,11}) e.events[event].push_back({"event",""});
        }
        layers={boxes,&filler,boxes+1,boxes+2};
    }
    void Acquire(int i,bool keys) { input.Acquire(boxes[i],keys); }
    void Release(int i) { input.Release(boxes[i]); }
    bool Event(int i,U type,U key,U mask,float x) {
        MauiEvent event;
        event.type=EMauiEventType(type);event.x=x;event.keyCode=key;event.modifiers=mask;
        return input.Handle(boxes[i],event,&layers,[](Element& e,const MauiEvent& event,const char*,const char*) {
            return Dispatched(event.type,event.keyCode,e.style.text.c_str());
        });
    }
    void Show(int i) {
        int current=-1;
        for (int j=0;j<3;++j) if (input.Current()==boxes+j) current=j;
        auto& c=EditBox(boxes[i]).c;
        Box(current,input.keyboard,c.focused,boxes[i].style.text.c_str(),
            c.cursor,c.start,c.end,c.anchor,c.visible);
    }
};
static void Browser() {
    (void)&uiscene::Generate;
    uiscene::Memory io;
    io.data=editinit::Case{42}.Make();
    SceneDisplay display;
    SceneRuntime runtime(io,display);
    auto* scene=runtime.stack.Load("browser","fixture");
    Check(scene!=nullptr);
    auto* box=scene->Find(7);
    Check(box && box->kind==Kind::Edit);
    GameBrowserHost host;
    host.BindEdits(runtime.edits);
    host.setEdit(*box,"search");
    host.acquireEdit(*box);
    host.selectAll(*box);
    Check(host.editFocus()==box && EditBox(*box).Selection()=="search");
    MauiEvent event;
    event.type=MET_Char;event.keyCode='b';
    runtime.ticks.Dispatch(*box,event);
    Check(box->style.text=="b" && !EditBox(*box).c.Selected());
    runtime.stack.Update(.0625f);
    Check(EditBox(*box).c.elapsed==.0625f);
    host.releaseInput();
    Check(!host.editFocus() && !EditBox(*box).c.focused);
    host.acquireEdit(*box);
    runtime.stack.Remove("browser");
    Check(!host.editFocus());
}

static void Lifetime() {
    SceneEditInput input;
    Element copy;
    {
        Element field;
        field.kind=Kind::Edit;
        input.Acquire(field);
        copy=field;
        Check(input.Current()==&field);
    }
    Check(!input.Current());
    input.Acquire(copy);
    Element next=std::move(copy);
    Check(!input.Current() && !EditBox(next).c.focused);
}
} // namespace editinput
int main(int argc,char** argv) {
    editinput::Lifetime();
    editinput::Browser();
    return editinput::Run<editinput::Native>(argc,argv);
}