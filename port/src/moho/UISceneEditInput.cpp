#include "UISceneEditInput.h"
#include "UISceneEdit.h"
#include "MauiEvent.h"
#include "gpg/Str.h"
#include <algorithm>

namespace Moho::ui {
SceneEdit SceneEditInput::Box(Element& e) const {
    auto edit=EditBox(e);
    if (metrics) edit.metrics=metrics(e);
    return edit;
}

Element* SceneEditInput::Current() const {
    auto item=current.lock();
    return item?item->item:nullptr;
}

void SceneEditInput::Acquire(Element& e,bool keys) {
    keyboard=keys;
    auto* old=Current();
    current=e.style.widget.Focus(e);
    if (old && old->kind==Kind::Edit) old->style.widget.Edit().caret.LoseFocus();
    // 0xb0f7e0 and 0xb0f7f0 leave ordinary controls untouched.
    if (e.kind==Kind::Edit) e.style.widget.Edit().caret.GainFocus();
}

void SceneEditInput::Release(Element& e) {
    if (Current()==&e) {
        current.reset();
        keyboard=true;
    }
    if (e.kind==Kind::Edit) e.style.widget.Edit().caret.LoseFocus();
}

void SceneEditInput::Tab(Element& e,const LayerList& list) {
    auto p=std::find(list.rbegin(),list.rend(),&e);
    if (p==list.rend()) return;
    auto next=p;
    for (;;) {
        if (++next==list.rend()) next=list.rbegin();
        if (next==p) return;
        if ((*next)->kind==Kind::Edit) break;
    }
    Release(e);
    Acquire(**next);
    Box(**next).SelectAll();
}

void SceneEditInput::Button(Element& e,const MauiEvent& event) {
    if (!(event.modifiers&8)) return;
    Acquire(e);
    auto edit=Box(e);
    auto& c=edit.c;
    int index=edit.Hit(event.x);
    if (event.type==MET_ButtonPress) c.anchor=index;
    else {
        auto part=edit.Visible();
        int first=gpg::STR_PrevWord(part,index-c.first);
        // The separator search takes a byte offset and returns a byte index.
        auto last=part.find_first_of(gpg::kWordSeparators,first);
        c.start=c.first+first;
        c.end=c.first+(last==std::string::npos?gpg::STR_Utf8Len(part.c_str()):int(last));
        index=c.end;
    }
    edit.Move(index);
}

void SceneEditInput::Character(Element& e,const MauiEvent& event,const LayerList* list) {
    auto edit=Box(e);
    auto& c=edit.c;
    bool shift=event.modifiers&1,control=event.modifiers&2;
    auto copy=[&] {
        if (writeText) writeText(gpg::STR_Utf8ToWide(edit.Selection().c_str()));
    };
    auto paste=[&] { if (readText) edit.Insert(readText()); };
    auto previous=[&] { return gpg::STR_PrevWord(edit.text,c.cursor); };
    auto next=[&] { return gpg::STR_NextWord(edit.text,c.cursor); };
    auto selectPrevious=[&] {
        int count=c.cursor-previous();
        if (count) edit.SelectLeft(count);
    };
    auto selectNext=[&] {
        int count=next()-c.cursor;
        if (count) edit.SelectRight(count);
    };
    int key=event.keyCode;
    switch (key) {
    case 8:
        if (event.modifiers&4) return;
        if (control) selectPrevious();
        else edit.Erase(false);
        edit.EraseSelection();
        return;
    case 9:
        if (!shift && list) Tab(e,*list);
        return;
    case 13:
        return;
    case 27:
        if (edit.text.empty()) Release(e);
        else edit.Clear();
        return;
    case 127:
        if (shift) copy();
        else if (control) selectNext();
        else edit.Erase(true);
        edit.EraseSelection();
        return;
    case 314: // End
        if (shift) {
            int count=edit.Length()-c.cursor;
            if (count) edit.SelectRight(count);
        } else {
            c.cursor=edit.Length();
            c.Deselect();
            edit.FitRight(0);
        }
        return;
    case 315: // Home
        if (shift) {
            if (c.cursor) edit.SelectLeft(c.cursor);
        } else {
            c.cursor=0;
            c.Deselect();
            edit.FitLeft(0);
        }
        return;
    case 316: // Left
        if (shift) {
            if (control) selectPrevious();
            else edit.SelectLeft(1);
        } else {
            if (control) edit.Move(previous());
            else edit.Left(1);
            c.Deselect();
        }
        return;
    case 318: // Right
        if (shift) {
            if (control) selectNext();
            else edit.SelectRight(1);
        } else {
            if (control) edit.Move(next());
            else edit.Right(1);
            c.Deselect();
        }
        return;
    case 324: // Insert
        if (shift) paste();
        else if (control) copy();
        return;
    default:
        if (control) {
            if (key==3) copy();
            if (key==22) paste();
            if (key==24) { copy(); edit.EraseSelection(); }
        } else if (key<300 || key>396) edit.Insert(wchar_t(key));
    }
}

bool SceneEditInput::Handle(Element& item,const MauiEvent& event,const LayerList* layers,
                            const ActionSink& actions) {
    if (event.type==MET_ButtonPress || event.type==MET_ButtonDClick) Button(item,event);
    else if (event.type==MET_Char) Character(item,event,layers);
    return item.Dispatch(event,actions);
}
} // namespace Moho::ui