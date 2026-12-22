#include "listboxevents_fixture.h"
#include "../src/moho/UIListBox.h"
#include "../src/moho/MauiEvent.h"

namespace listboxevents {
using namespace Moho;
struct Native {
    ui::ListBox list;
    ui::ListBox::Font font;
    ui::Element widget;
    static void Setup() {}
    explicit Native(Case t) {
        list.element=&widget;
        font={t.Height(),t.Leading(),Width};list.font=&font;
        widget.rect={-15,t.Top(),140,t.Bottom()};
        list.items.resize(t.i%24);
        list.first=t.First();list.selected=t.Selected();list.hover=17;
        list.trackHover=t.i&1;
        widget.events[5]={{"first","longer selection argument"},{"Second button handler","last"}};
        widget.events[3]={{"leave","abc"}};
        widget.events[11]={{"Key","1234"},{"again","m"}};
    }
    void Send(Input e) {
        MauiEvent event{};
        event.type=EMauiEventType(e.type);event.keyCode=int(e.key);
        event.y=e.y;event.wheelRotation=e.wheel;
        bool result=list.Handle(event,[&](ui::Element& item,const MauiEvent& ev,const char* name,const char* arg) {
            Check(&item==&widget && &ev==&event);
            return Action(name,arg,U(ev.keyCode),list.selected,list.hover,list.first);
        });
        Update(result,list.Selected(),list.hover,list.first);
    }
};
} // namespace listboxevents

int main(int argc,char** argv) { return listboxevents::Run<listboxevents::Native>(argc,argv); }