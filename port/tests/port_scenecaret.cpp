#include "scenecaret_fixture.h"
#include "UISceneCaret.h"

namespace scenecaret {
struct Native {
    Font font;
    Moho::ui::SceneCaret c;
    std::string text;
    gpg::Rect2i rect{LeftEdge(),0,LeftEdge()+Width(),32};
    Moho::ui::SceneEdit edit{c,text,rect,Moho::ui::EditMetrics(WithFont()?&font:nullptr)};
    Native() {
        Check(c.limit==1024);
        c.limit=Limit();
    }
    void Set(const char* s) { edit.SetText(s); }
    void Clear() { edit.Clear(); }
    void Move(int n) { edit.Move(n); }
    void Left(int n) { edit.Left(n); }
    void Right(int n) { edit.Right(n); }
    void SelectLeft(int n) { edit.SelectLeft(n); }
    void SelectRight(int n) { edit.SelectRight(n); }
    void SelectAll() { edit.SelectAll(); }
    void EraseSelection() { edit.EraseSelection(); }
    void Deselect() { c.Deselect(); }
    void Insert(const char* s) { edit.Insert(s); }
    void InsertChar(wchar_t ch) { edit.Insert(ch); }
    void Erase(bool forward) { edit.Erase(forward); }
    void FitLeft(int n) { edit.FitLeft(n); }
    void FitRight(int n) { edit.FitRight(n); }
    void Anchor(int n) { c.anchor=n; }
    void Drag(float x) { edit.Drag(x); }
    void Drop(float x) { edit.Drop(x); }
    void Focus(bool on) { if (on) c.GainFocus(); else c.LoseFocus(); }
    void Tick(float dt) { c.Tick(dt,Period(),Low(),High()); }
    void Show() {
        State(text,c.cursor,c.start,c.end,c.Selected(),c.first,c.visible,edit.Selection(),
              c.focused,c.elapsed,c.alpha);
    }
};
static void SplitCharacter() {
    // A suffix offset measured from the other end lands inside the first
    // character. With no room, skipping it must leave an empty slice.
    Font f;
    Moho::ui::SceneCaret c;
    std::string value=u8"京a";
    gpg::Rect2i rect{};
    Moho::ui::SceneEdit edit{c,value,rect,Moho::ui::EditMetrics(&f)};
    edit.FitRight(1);
    Check(c.visible==0 && c.first==1);
    edit.FitLeft(2);
    Check(c.visible==0 && c.first==2);
}
} // namespace scenecaret
int main(int argc,char** argv) {
    scenecaret::SplitCharacter();
    return scenecaret::Run<scenecaret::Native>(argc,argv);
}