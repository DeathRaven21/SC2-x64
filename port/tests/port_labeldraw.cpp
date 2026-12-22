#include "../src/moho/UISceneLabel.h"
#include "labeldraw_fixture.h"

namespace labeldraw {
struct Native {
    Moho::ui::Element item;
    Moho::ui::SceneLabel label;
    Case c;
    explicit Native(Case c):c(c) {
        item.kind=Moho::ui::Kind::Label;
        item.rect={c.Left(),c.Top(),c.Right(),c.Top()+c.Height()};
        item.style.horizontal=c.Horizontal();item.style.vertical=c.Vertical();
        item.style.color=c.Tint();item.style.shadow=c.Shadow()!=0;
        for (int i=0;i<c.Count();++i) label.lines.push_back(c.Line(i));
        label.height=c.Size();label.ascent=c.Ascent();
        label.first=c.First();
        label.scrolling=c.Scrolling();label.speed=c.Speed();label.elapsed=c.Elapsed();
        for (int axis:{0,1,2,-1}) Check(label.Supports(axis)==(axis==0));
    }
    void Draw() { label.Draw(item,Measure,Emit); }
    void Lines(float amount) { label.ScrollLines(c.Height(),amount); }
    void Pages(float amount) { label.ScrollPages(c.Height(),amount); }
    void To(float amount) { label.ScrollTo(c.Height(),amount); }
    void Top() { label.Top(c.Height()); }
    void Bottom() { label.Bottom(c.Height()); }
    void Report() {
        auto range=label.Range(c.Height());
        int page=label.PageSize(c.Height());
        State(label.first,page,range);
    }
};
} // namespace labeldraw
int main(int argc,char** argv) { return labeldraw::Run<labeldraw::Native>(argc,argv); }