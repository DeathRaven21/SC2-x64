#include "../src/moho/UISceneEditDraw.h"
#include "editdraw_fixture.h"

namespace editdraw {
struct Native {
    Case c;
    Moho::ui::Element e;
    explicit Native(Case c):c(c) {
        e.kind=Moho::ui::Kind::Edit;
        e.rect={c.Left(),c.Top(),c.Right(),c.Top()+c.Height()};
        auto& s=e.style;
        s.color=c.Tint();s.text=c.Value();s.shadow=c.Shadow()!=0;s.opacity=c.Opacity();
        auto& data=s.widget.Edit();
        data.selectedColor=c.Selected();data.highlight=c.Background();data.caretColor=c.Caret();
        auto& cursor=data.caret;
        cursor.alpha=c.Alpha();cursor.focused=c.Focused();cursor.cursor=c.Cursor();
        cursor.start=c.Begin();cursor.end=c.End();cursor.first=c.First();cursor.visible=c.Count();
    }
    U Color(U color,float opacity) { return Moho::ui::EditColor(color,opacity); }
    void Draw() {
        using V=Moho::TextureVertex;
        Moho::ui::DrawEdit(e,c.Ascent(),c.Descent(),Measure,Emit,
            [](U texture,const V& a,const V& b,const V& c,const V& d) {
                Quad(texture,&a,&b,&c,&d);
            });
    }
};
} // namespace editdraw
int main(int argc,char** argv) { return editdraw::Run<editdraw::Native>(argc,argv); }