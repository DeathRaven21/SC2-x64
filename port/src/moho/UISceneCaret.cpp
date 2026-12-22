#include "UISceneCaret.h"
#include "gpg/Str.h"
#include <algorithm>

namespace Moho::ui {
void SceneCaret::Tick(float dt,float period,float low,float high) {
    if (!focused) return;
    elapsed+=dt;
    if (elapsed>period) elapsed=0;
    float phase=elapsed>period*.5f?period-elapsed:elapsed;
    alpha=low+(high-low)*((phase/period)*2.f);
}

int SceneEdit::Length() const { return gpg::STR_Utf8Len(text.c_str()); }

std::string SceneEdit::Visible() const {
    return gpg::STR_Utf8SubString(text.c_str(),c.first,c.visible);
}

void SceneEdit::SetText(const std::string& value) {
    text=value;
    c.first=0;
    c.cursor=c.visible=Length();
    FitRight(0);
}

void SceneEdit::Clear() {
    text.clear();
    c.cursor=c.first=c.visible=0;
    c.Deselect();
}

std::string SceneEdit::Selection() const {
    if (!c.Selected()) return {};
    return gpg::STR_Utf8SubString(text.c_str(),c.start,c.end-c.start);
}

void SceneEdit::SelectAll() {
    Move(0);
    if (!text.empty()) SelectRight(int(text.size()));
}

void SceneEdit::EraseSelection() {
    if (!c.Selected()) return;
    c.end=std::min(c.end,Length());
    int from=gpg::STR_Utf8ByteOffset(text.c_str(),c.start);
    int to=gpg::STR_Utf8ByteOffset(text.c_str(),c.end);
    text.erase(from,to-from);
    c.cursor=c.start;
    c.first=std::min(c.first,c.cursor);
    c.visible=Length();
    c.Deselect();
}

void SceneEdit::Insert(wchar_t ch) {
    wchar_t value[]={ch,0};
    Insert(gpg::STR_WideToUtf8(value));
}

void SceneEdit::Insert(const std::string& value) {
    EraseSelection();
    int length=Length();
    if (length>=c.limit) return;
    auto part=gpg::STR_Utf8Len(value.c_str())>c.limit-length?
        gpg::STR_Utf8SubString(value.c_str(),0,c.limit-length):value;
    if (part.empty()) return;
    int count=gpg::STR_Utf8Len(part.c_str());
    if (c.cursor==length) {
        text+=part;
        c.cursor+=count;
        c.visible+=count;
        FitRight(0);
    } else {
        text.insert(gpg::STR_Utf8ByteOffset(text.c_str(),c.cursor),part);
        c.cursor+=count;
        if (c.cursor<c.first+c.visible) FitLeft(c.first);
        else FitRight(Length()-c.cursor);
    }
}

void SceneEdit::Erase(bool forward) {
    if (c.Selected()) EraseSelection();
    else {
        if (!forward && !c.cursor) return;
        int index=forward?c.cursor:c.cursor-1;
        int from=gpg::STR_Utf8ByteOffset(text.c_str(),index);
        int to=gpg::STR_Utf8ByteOffset(text.c_str(),index+1);
        text.erase(from,to-from);
        c.visible=Length();
        if (!forward) {
            Left(1);
            if (c.cursor && c.cursor==c.first) --c.first;
        }
    }
    FitLeft(c.first);
}

void SceneEdit::FitRight(int tail) {
    if (!metrics.font) return;
    float width=float(rect.x1-rect.x0);
    const char* base=text.c_str();
    int count=Length();
    if (!(metrics.width(metrics.font,base)>width)) {
        c.visible=count;
        return;
    }
    tail=std::min(count,tail);
    // The original subtracts the byte length of a prefix, even on the
    // right-hand side. A mixed-width string can split a character here.
    const char* end=base+text.size()-gpg::STR_Utf8ByteOffset(base,tail);
    const char* start=end;
    float used=0;
    while (start>base) {
        do { --start; } while (start>base && (*start&0xc0)==0x80);
        wchar_t code;
        auto* next=gpg::STR_DecodeUtf8Char(start,&code);
        used+=metrics.advance(metrics.font,code);
        if (used>width) {
            start=std::min(next,end);
            break;
        }
    }
    c.visible=gpg::STR_Utf8Len(std::string(start,end).c_str());
    c.first=count-tail-c.visible;
}

void SceneEdit::FitLeft(int first) {
    c.first=first;
    if (!metrics.font) return;
    float width=float(rect.x1-rect.x0);
    const char* base=text.c_str();
    int count=Length();
    if (!(metrics.width(metrics.font,base)>width)) {
        c.visible=count;
        return;
    }
    const char* start=base+gpg::STR_Utf8ByteOffset(base,std::min(first,count));
    auto* end=start;
    float used=0;
    // Left-aligned fitting includes the first glyph crossing the boundary.
    // Stop at the end of the suffix even when it fits in its entirety.
    while (*end) {
        wchar_t code;
        end=gpg::STR_DecodeUtf8Char(end,&code);
        used+=metrics.advance(metrics.font,code);
        if (used>width) break;
    }
    c.visible=gpg::STR_Utf8Len(std::string(start,end).c_str());
}

void SceneEdit::Move(int position) {
    if (position<c.cursor) {
        c.cursor=position;
        if (position<c.first) FitLeft(position);
    } else if (position>c.cursor) {
        int count=Length();
        c.cursor=std::min(position,count);
        if (c.cursor>=c.first+c.visible) FitRight(count-c.cursor);
    }
}

void SceneEdit::Left(int count) {
    if (c.cursor) Move(c.cursor-std::min(count,c.cursor));
}

void SceneEdit::Right(int count) { Move(c.cursor+count); }

void SceneEdit::SelectLeft(int count) {
    if (!c.Selected()) c.start=c.end=c.cursor;
    int old=c.cursor;
    Left(count);
    if (old==c.cursor) return;
    if (c.cursor==c.start) c.Deselect();
    else if (c.cursor>c.start) c.end=c.cursor;
    else c.start=c.cursor;
}

void SceneEdit::SelectRight(int count) {
    if (!c.Selected()) c.start=c.end=c.cursor;
    int old=c.cursor;
    Right(count);
    if (old==c.cursor) return;
    if (c.cursor==c.end) c.Deselect();
    else if (c.cursor<c.end) c.start=c.cursor;
    else c.end=c.cursor;
}

int SceneEdit::Hit(float x) const {
    if (!metrics.font) return c.first;
    return c.first+metrics.fit(metrics.font,Visible().c_str(),x-float(rect.x0));
}

void SceneEdit::Drag(float x) {
    int index=Hit(x);
    if (index==c.anchor) {
        c.Deselect();
        return;
    }
    c.start=std::min(index,c.anchor);
    c.end=std::max(index,c.anchor);
    Move(index);
}

void SceneEdit::Drop(float x) {
    if (Hit(x)==c.anchor) c.Deselect();
}
} // namespace Moho::ui