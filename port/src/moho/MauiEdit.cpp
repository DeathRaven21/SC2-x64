#include "MauiEdit.h"
#include "MauiKeyCode.h"
#include "AppWindow.h"
#include "BatchCache.h"
#include "PrimitiveBatch.h"
#include "gpg/Str.h"
#include "gpg/Log.h"
#include <algorithm>
extern "C" {
#include <lua.h>
}

namespace Moho {
namespace {
struct EditType final : gpg::RType {
    EditType() { gpg::RTYPE_Register(&typeid(CMauiEdit),this,".?AVCMauiEdit@Moho@@"); } // 0x98ea80
    void Init() override {                                                     // 0x98eae0, 0x995080
        mSize=sizeof(CMauiEdit);
        auto* control=gpg::RTYPE_Of<CMauiControl>();
        AddBase({control->GetName(),control,0});
        Finish();
    }
    const char* GetName() const override { return "CMauiEdit"; }
};

LuaObject TextArgument(lua_State* L,const std::string& s) {
    lua_pushlstring(L,s.data(),s.size());
    LuaObject object(L,-1);
    lua_pop(L,1);
    return object;
}
} // namespace

void CMauiEdit::RegisterReflection() {
    CMauiControl::RegisterReflection();
    static EditType type;
}
gpg::RType* CMauiEdit::GetClass() const { return gpg::RTYPE_Of<CMauiEdit>(); }
gpg::RRef CMauiEdit::GetDerivedObjectRef() { return {this,GetClass()}; }

CMauiEdit::CMauiEdit(const LuaObject& table,CMauiControl* parent)
    : CMauiControl(table,parent,"edit") {
    RegisterReflection();
    SetFont(CD3DFont::Get(14,"Courier New"));
    mNeedsFrameUpdate=true;
}
CMauiEdit::~CMauiEdit()=default;                                              // 0x98ed90

void CMauiEdit::Dump() {
    CMauiControl::Dump();
    gpg::LOG_Printf("CMauiEdit");
    gpg::LOG_Printf("FG Color = %#08X BG Color = %#08X HLFG Color = %#08X HLBG Color = %#08X Show BG = %s MaxChars = %d",
                    mForeground,mBackground,mHighlightForeground,mHighlightBackground,
                    mShowBackground ? "true":"false",mMaxChars);
    gpg::LOG_Printf("Current Text = %s",mText.c_str());
}
void CMauiEdit::AcquireFocus() {
    if (!mEnabled) return;
    mShowCaret=true;
    MAUI_SetKeyboardFocus(this,true);
}
void CMauiEdit::AbandonKeyboardFocus() {
    mShowCaret=false;
    CMauiControl::AbandonKeyboardFocus();
}
void CMauiEdit::AcquireJoystickFocus() {
    if (!mEnabled) return;
    mShowCaret=true;
    MAUI_SetJoystickFocus(this);
}
void CMauiEdit::AbandonJoystickFocus() {
    mShowCaret=false;
    if (MAUI_JoystickFocus()==this) MAUI_SetJoystickFocus(nullptr);
}
void CMauiEdit::OnLoseJoystickFocus() { AbandonJoystickFocus(); }
void CMauiEdit::OnLoseKeyboardFocus() {
    AbandonKeyboardFocus();
    CMauiControl::OnLoseKeyboardFocus();
}
void CMauiEdit::EnableInput(bool enabled) {
    mEnabled=mShowCaret=enabled;
    if (!enabled) AbandonKeyboardFocus();
}

void CMauiEdit::Draw(PrimitiveBatch& batch,unsigned) {
    if (!mFont) return;
    auto* renderer=dynamic_cast<IGlyphRenderer*>(&batch);
    if (!renderer) return;
    const float left=mLeft.Get(),right=mRight.Get(),top=mTop.Get(),bottom=mBottom.Get();
    auto fill=[&](float x1,float y1,float x2,float y2,std::uint32_t solid,std::uint32_t color) {
        renderer->SetTexture(BatchTextureCache::Get().Solid(solid));
        renderer->DrawQuad({{x1,y1,0},color,{0,0}},{{x2,y1,0},color,{1,0}},
                           {{x2,y2,0},color,{1,1}},{{x1,y2,0},color,{0,1}});
    };
    if (mShowBackground) fill(left,top,right,bottom,mBackground,mColor);

    float x=left;
    auto run=[&](int first,int end,bool highlight) {
        if (first>=end) return;
        auto text=gpg::STR_Utf8SubString(mText.c_str(),first,end-first);
        float width=mFont->Width(text.c_str());
        if (highlight && mShowBackground) fill(x,top,x+width,bottom,mHighlightBackground,mColor);
        float baseline=mTop.Get()+mFont->Metrics().ascent;
        if (mDropShadow) mFont->Draw(text.c_str(),*renderer,{x+1,baseline+1},TextColor(0));
        mFont->Draw(text.c_str(),*renderer,{x,baseline},TextColor(highlight?mHighlightForeground:mForeground));
        x+=width;
    };
    const int end=mFirst+mVisible;
    run(mFirst,std::min(mSelectionStart,end),false);
    run(std::max(mFirst,mSelectionStart),std::min(mSelectionEnd,end),true);
    run(std::max(mFirst,mSelectionEnd),end,false);
    if (mShowCaret && mFirst<=mCaret && mCaret<=end) {
        auto prefix=gpg::STR_Utf8SubString(mText.c_str(),mFirst,mCaret-mFirst);
        float width=mFont->Width(prefix.c_str());
        float start=mLeft.Get()+width,y=mTop.Get();
        const auto& metrics=mFont->Metrics();
        fill(start,y,start+1,metrics.descent+metrics.ascent+y,mForeground,mCaretColor|(mCaretAlpha<<24));
    }
}

void CMauiEdit::SetFont(CD3DFont::Ptr font) {
    mFont=font ? std::move(font):CD3DFont::Get(14,"Courier New");
    ShowStarting(mFirst);
}
float CMauiEdit::GetStringAdvance(const char* s) const { return mFont ? mFont->Width(s):0; }
float CMauiEdit::GetFontHeight() const { return mFont ? mFont->Metrics().height:0; }
void CMauiEdit::SetCaretCycle(float seconds,std::uint8_t minimum,std::uint8_t maximum) {
    mCycleSeconds=seconds;
    mMinAlpha=minimum;
    mMaxAlpha=maximum;
}
void CMauiEdit::OnFrame(float seconds) {
    CMauiControl::OnFrame(seconds);
    mElapsed+=seconds;
    if (mElapsed>mCycleSeconds) mElapsed=0;
    float part=mElapsed>mCycleSeconds*.5f ? mCycleSeconds-mElapsed:mElapsed;
    float scale=part/mCycleSeconds*2.f;
    // The subtract is unsigned before the x87 conversion. Mask off the high
    // half of the truncated qword, including its indefinite result for NaN.
    long double alpha=static_cast<long double>(mMaxAlpha-mMinAlpha)*scale+mMinAlpha;
    mCaretAlpha=alpha>=-0x1p63L && alpha<0x1p63L ? std::uint32_t(std::int64_t(alpha)):0;
}

void CMauiEdit::TextChanged(const std::string& previous) {                    // 0x9950e0
    if (mChanging) return;
    mChanging=true;
    ScopedWeakPtr<CScriptObject> self(this);
    auto* L=Table().State();
    std::vector<LuaObject> unused;
    Call("OnTextChanged",unused,TextArgument(L,mText),TextArgument(L,previous));
    if (self.Get()) mChanging=false;
}
int CMauiEdit::Length() const { return gpg::STR_Utf8Len(mText.c_str()); }
void CMauiEdit::SetText(const std::string& value) {
    auto old=mText;
    mText=gpg::STR_Utf8SubString(value.c_str(),0,mMaxChars);
    mCaret=mVisible=Length();
    mFirst=0;
    ShowEnding(0);
    TextChanged(old);
}
void CMauiEdit::ClearText() {
    auto old=mText;
    mText.clear();
    mCaret=mVisible=mFirst=0;
    ClearSelection();
    TextChanged(old);
}
void CMauiEdit::SetMaxChars(int maximum) {
    mMaxChars=maximum;
    // Reducing the limit doesn't reposition the caret or send a text event.
    if (maximum<Length()) mText=gpg::STR_Utf8SubString(mText.c_str(),0,maximum);
}

void CMauiEdit::ShowEnding(int tail) {
    if (!mFont) return;
    const char* text=mText.c_str();
    if (!(mFont->Width(text)>mWidth.Get())) { mVisible=Length();return; }
    tail=std::min(tail,Length());
    const auto end=mText.size()-gpg::STR_Utf8ByteOffset(text,tail);
    auto p=text+end;
    float used=0;
    while (p>text) {
        do { --p; } while (p>text && (*p&0xc0)==0x80);
        wchar_t c;
        auto next=gpg::STR_DecodeUtf8Char(p,&c);
        used+=mFont->Glyph(c).advance;
        if (used>mWidth.Get()) { p=std::min(next,text+end);break; }
    }
    mVisible=gpg::STR_Utf8Len(std::string(p,text+end).c_str());
    mFirst=Length()-tail-mVisible;
}

void CMauiEdit::ShowStarting(int first) {
    mFirst=first;
    if (!mFont) return;
    const char* text=mText.c_str();
    if (!(mFont->Width(text)>mWidth.Get())) { mVisible=Length();return; }
    auto begin=gpg::STR_Utf8ByteOffset(text,std::min(first,Length()));
    auto p=text+begin;
    float used=0;
    while (*p) {
        wchar_t c;
        p=gpg::STR_DecodeUtf8Char(p,&c);
        used+=mFont->Glyph(c).advance;
        if (used>mWidth.Get()) break;
    }
    // 0x990daf counts a span beginning at the scan's end plus the byte
    // offset. At the right edge this can point outside even the allocation.
    // Use the scanned suffix there, without reading beyond the terminator.
    const auto span=std::size_t(p-text-begin);
    const auto start=std::size_t(p-text+begin);
    const auto source=start>mText.size() ? std::size_t(begin):start;
    mVisible=gpg::STR_Utf8Len(mText.substr(source,span).c_str());
}

void CMauiEdit::SetCaretPosition(int pos) {
    if (pos<mCaret) {
        mCaret=pos;
        if (pos<mFirst) ShowStarting(pos);
    } else if (pos>mCaret) {
        mCaret=std::min(pos,Length());
        if (mCaret>=mFirst+mVisible) ShowEnding(Length()-mCaret);
    }
}
void CMauiEdit::MoveLeft(int n) {
    if (mCaret) SetCaretPosition(mCaret-std::min(n,mCaret));
}
void CMauiEdit::MoveRight(int n) { SetCaretPosition(mCaret+n); }
void CMauiEdit::SelectLeft(int n) {
    if (!HasSelection()) mSelectionStart=mSelectionEnd=mCaret;
    auto old=mCaret;
    MoveLeft(n);
    if (old==mCaret) return;
    if (mSelectionStart==mCaret) ClearSelection();
    else if (mSelectionStart<mCaret) mSelectionEnd=mCaret;
    else mSelectionStart=mCaret;
}
void CMauiEdit::SelectRight(int n) {
    if (!HasSelection()) mSelectionStart=mSelectionEnd=mCaret;
    auto old=mCaret;
    MoveRight(n);
    if (old==mCaret) return;
    if (mSelectionEnd==mCaret) ClearSelection();
    else if (mSelectionEnd<mCaret) mSelectionEnd=mCaret;
    else mSelectionStart=mCaret;
}

std::string CMauiEdit::GetSelectedText() const {
    return HasSelection() ? gpg::STR_Utf8SubString(mText.c_str(),mSelectionStart,
                                                   mSelectionEnd-mSelectionStart):std::string{};
}
void CMauiEdit::DeleteSelection(bool silent) {
    if (!HasSelection()) return;
    auto old=mText;
    mSelectionEnd=std::min(mSelectionEnd,Length());
    mCaret=mSelectionStart;
    int begin=gpg::STR_Utf8ByteOffset(mText.c_str(),mSelectionStart);
    mText.erase(begin,gpg::STR_Utf8ByteOffset(mText.c_str(),mSelectionEnd)-begin);
    mFirst=std::min(mFirst,mCaret);
    ClearSelection();
    if (!silent) TextChanged(old);
}
void CMauiEdit::Insert(wchar_t c) {
    const wchar_t text[]{c,0};
    Insert(gpg::STR_WideToUtf8(text));
}
void CMauiEdit::Insert(const std::string& value) {
    const auto size=Length();
    auto add=value;
    // The original checks the length before erasing the selection.
    if (size+gpg::STR_Utf8Len(add.c_str())>mMaxChars) {
        if (size>=mMaxChars) return;
        add=gpg::STR_Utf8SubString(add.c_str(),0,mMaxChars-size);
    }
    DeleteSelection(false);
    auto old=mText;
    if (!add.empty()) {
        int count=gpg::STR_Utf8Len(add.c_str());
        if (mCaret==Length()) {
            mText+=add;
            mCaret+=count;
            mVisible+=count;
            ShowEnding(0);
        } else {
            mText.insert(gpg::STR_Utf8ByteOffset(mText.c_str(),mCaret),add);
            mCaret+=count;
            if (mCaret<mFirst+mVisible) ShowStarting(mFirst);
            else ShowEnding(Length()-mCaret);
        }
    }
    TextChanged(old);
}
void CMauiEdit::DeleteChar(bool forward) {
    auto old=mText;
    if (HasSelection()) {
        DeleteSelection(false);
        ShowStarting(mFirst);
    } else if (forward) {
        if (mCaret!=Length()) {
            auto at=gpg::STR_Utf8ByteOffset(mText.c_str(),mCaret);
            mText.erase(at,gpg::STR_Utf8ByteOffset(mText.c_str(),mCaret+1)-at);
        }
        ShowStarting(mFirst);
    } else if (mCaret) {
        auto at=gpg::STR_Utf8ByteOffset(mText.c_str(),mCaret-1);
        mText.erase(at,gpg::STR_Utf8ByteOffset(mText.c_str(),mCaret)-at);
        MoveLeft(1);
        if (mCaret && mCaret==mFirst) ShowStarting(mFirst-1);
    }
    TextChanged(old);
}
bool CMauiEdit::HandleEvent(const MauiEvent& event) {
    switch (event.type) {
    case MET_ButtonPress:case MET_ButtonDClick:Button(event);break;
    case MET_Char:Character(event);break;
    default:break;
    }
    // The parent also sees the original event after the edit has processed it.
    return false;
}

int CMauiEdit::HitCharacter(const MauiEvent& event) const {
    const float x=event.x-mLeft.Get();
    auto text=gpg::STR_Utf8SubString(mText.c_str(),mFirst,mVisible);
    return mFont ? mFont->Fit(text.c_str(),x):0;
}
void CMauiEdit::OnMove(const MauiEvent& event) {
    const int hit=mFirst+HitCharacter(event);
    if (hit==mAnchor) {
        ClearSelection();
        return;
    }
    mSelectionStart=std::min(hit,mAnchor);
    mSelectionEnd=std::max(hit,mAnchor);
    SetCaretPosition(hit);
}
void CMauiEdit::OnRelease(const MauiEvent& event) {
    if (mFirst+HitCharacter(event)==mAnchor) ClearSelection();
}
void CMauiEdit::Button(const MauiEvent& event) {                               // 0x991230
    if (!(event.modifiers&8)) return;
    AcquireFocus();
    const int hit=HitCharacter(event);
    if (event.type==MET_ButtonPress) {
        MAUI_SetDragger(mRootFrame,this,&event);
        mAnchor=mFirst+hit;
        SetCaretPosition(mAnchor);
        return;
    }
    auto visible=gpg::STR_Utf8SubString(mText.c_str(),mFirst,mVisible);
    int first=gpg::STR_PrevWord(visible,hit);
    // The original uses the string's byte search from a character index.
    auto last=visible.find_first_of(gpg::kWordSeparators,first);
    mSelectionStart=mFirst+first;
    mSelectionEnd=mFirst+(last==std::string::npos ? gpg::STR_Utf8Len(visible.c_str()):int(last));
    SetCaretPosition(mSelectionEnd);
}

bool CMauiEdit::Intercept(const char* method,const LuaObject& arg) {
    std::vector<LuaObject> result;
    if (!Call(method,result,arg) || result.empty() || !result.front().Push()) return false;
    auto* L=arg.State();
    bool stop=lua_toboolean(L,-1)!=0;
    lua_pop(L,1);
    return stop;
}
void CMauiEdit::CopySelection() {
    if (!mWindows) return;
    auto text=gpg::STR_Utf8ToWide(GetSelectedText().c_str());
    mWindows->SetClipboardText(text.c_str());
}
void CMauiEdit::Character(const MauiEvent& event) {                            // 0x9913e0
    auto* L=Table().State();
    auto keyArgument=[L](int key) {
        lua_pushnumber(L,float(key));
        LuaObject result(L,-1);
        lua_pop(L,1);
        return result;
    };
    auto previous=[&] { return gpg::STR_PrevWord(mText,mCaret); };
    auto next=[&] { return gpg::STR_NextWord(mText,mCaret); };
    auto paste=[&] { Insert(mWindows ? mWindows->ClipboardText():std::string{}); };
    const bool shift=(event.modifiers&1)!=0,ctrl=(event.modifiers&2)!=0;
    const int key=event.keyCode;
    switch (key) {
    case MKEY_BACK:
        if (event.modifiers&4) return;
        if (ctrl) {
            if (int n=mCaret-previous()) SelectLeft(n);
        } else DeleteChar(false);
        DeleteSelection(true);
        break;
    case MKEY_DELETE:
        if (shift) CopySelection();
        else if (ctrl) {
            if (int n=next()-mCaret) SelectRight(n);
        } else DeleteChar(true);
        DeleteSelection(true);
        break;
    case MKEY_ESCAPE:
        if (Intercept("OnEscPressed",TextArgument(L,mText))) return;
        if (mText.empty()) AbandonKeyboardFocus();
        else ClearText();
        break;
    case MKEY_RETURN:
        if (!Intercept("OnEnterPressed",TextArgument(L,mText))) ClearText();
        break;
    case MKEY_END:
        if (shift) {
            if (int n=Length()-mCaret) SelectRight(n);
        } else {
            ClearSelection();
            mCaret=Length();
            ShowEnding(0);
        }
        break;
    case MKEY_HOME:
        if (shift) {
            if (mCaret) SelectLeft(mCaret);
        } else {
            mCaret=0;
            ClearSelection();
            ShowStarting(0);
        }
        break;
    case MKEY_LEFT:
        if (shift) {
            if (int n=ctrl ? mCaret-previous():1) SelectLeft(n);
        } else {
            if (ctrl) SetCaretPosition(previous());
            else MoveLeft(1);
            ClearSelection();
        }
        break;
    case MKEY_RIGHT:
        if (shift) {
            if (int n=ctrl ? next()-mCaret:1) SelectRight(n);
        } else {
            if (ctrl) SetCaretPosition(next());
            else MoveRight(1);
            ClearSelection();
        }
        break;
    case MKEY_INSERT:
        if (shift) paste();
        else if (ctrl) CopySelection();
        break;
    default:
        if (ctrl) {
            if (key==3) CopySelection();
            else if (key==22) paste();
            else if (key==24) {
                CopySelection();
                DeleteSelection(true);
            }
        } else if (key>MKEY_START) {
            bool translated=false;
            int code=KeycodeMauiToMSW(key,translated);
            std::vector<LuaObject> unused;
            Call("OnNonTextKeyPressed",unused,keyArgument(code),event.ToLua(L));
        } else if (!Intercept("OnCharPressed",keyArgument(key))) Insert(wchar_t(key));
        break;
    }
}
} // namespace Moho
