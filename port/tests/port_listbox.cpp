#include "listbox_fixture.h"
#include "../src/moho/UIListBox.h"

namespace listbox {
using namespace Moho::ui;
struct Native {
    Element widget,child;
    ListBox list;
    ListBox::Font font;
    static void Setup() {}
    explicit Native(Case t) {
        list.element=&widget;
        font={t.Height(),t.Leading(),Width};
        list.font=t.HasFont()?&font:nullptr;
        widget.rect={-15,t.Top(),140,t.Bottom()};
        child.rect={1,2,3,4};
        widget.AddChild(&child);
        list.first=t.First();list.selected=t.Selected();list.hover=17;
    }
    void Insert(U position,bool append,const std::string& text) {
        if (append) Index(list.Append(text.c_str()));
        else list.Insert(position,text.c_str());
    }
    void Copy() {
        ListBox copy;
        copy.Assign(list.items);
        Check(copy.items==list.items);
        list.Assign(copy.items);
    }
    void Replace(U at,const std::string& value) { list.Replace(at,value.c_str()); }
    void Erase(U at) { list.Erase(at); }
    void Dump() {
        Index(list.Scrollable(0));Index(list.Scrollable(1));
        Index(floats::Bits(list.Leading()));
        for (const auto& text:list.items) Text(text);
    }
    void Trace() { State(list.Selected(),list.first,list.hover); }
    void Bounds() {
        Trace();
        auto r=list.ScrollRange();
        const float range[]{r.minimum,r.maximum,r.first,r.last};
        Range(range);
        Index(list.CanScroll());Index(list.Visible());
        Trace();
    }
    void Scroll(U j,float n,U index) {
        switch (j) {
        case 0:list.ScrollLines(n);break;
        case 1:list.ScrollPages(n);break;
        case 2:list.SetTop(n);break;
        case 3:list.EnsureVisible(index);break;
        case 4:list.ToStart();break;
        case 5:list.ToEnd();break;
        case 6:list.EnsureVisible(index);break;
        }
    }
    void Fit(bool measure) {
        list.Fit(measure);
        for (auto r:{widget.rect,child.rect}) Box(r.x0,r.y0,r.x1,r.y1);
    }
    void Clear() { list.Clear(); }
};
} // namespace listbox

int main(int argc,char** argv) { return listbox::Run<listbox::Native>(argc,argv); }