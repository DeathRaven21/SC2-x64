#include "MauiItemList.h"
#include "MauiChildLua.h"
#include "MauiKeyCode.h"
#include "BatchCache.h"
#include "PrimitiveBatch.h"
#include "SimVectorCount.h"
#include "gpg/Log.h"
#include <algorithm>
#include <cmath>
#include <limits>

namespace Moho {
namespace {
int RoundRow(float value) {
    // x87 FISTP stores the indefinite integer for overflow and NaN.
    float rounded=std::nearbyint(value);
    return rounded>=-0x1p31f && rounded<0x1p31f ? int(rounded):std::numeric_limits<int>::min();
}
} // namespace

void CMauiItemList::RegisterReflection() {
    maui_lua::RegisterChildType<CMauiItemList>("CMauiItemList",".?AVCMauiItemList@Moho@@");
}
gpg::RType* CMauiItemList::GetClass() const { return gpg::RTYPE_Of<CMauiItemList>(); }
gpg::RRef CMauiItemList::GetDerivedObjectRef() { return {this,GetClass()}; }
CMauiItemList::CMauiItemList(const LuaObject& table,CMauiControl* parent)
    : CMauiControl(table,parent,"itemlist") {
    RegisterReflection();
    SetFont({});
}
void CMauiItemList::Dump() {
    CMauiControl::Dump();
    gpg::LOG_Printf("CMauiItemList");
    gpg::LOG_Printf("FG Color = %#08X BG Color = %#08X HLFG Color = %#08X HLBG Color = %#08X MOFG Color = %#08X MOBG Color = %#08X",
                    mColors[0],mColors[1],mColors[2],mColors[3],mColors[4],mColors[5]);
    const char* text=unsigned(mSelection)<mItems.size() ? mItems[mSelection].c_str():"";
    gpg::LOG_Printf("Current Selection = %d Text = %s",mSelection,text);
}
void CMauiItemList::SetFont(CD3DFont::Ptr font) {
    mFont=font ? std::move(font):CD3DFont::Get(16,"New Times Roman");
}
float CMauiItemList::GetStringAdvance(const char* s) const {
    return mFont ? mFont->Width(s):0;
}
void CMauiItemList::SetItems(const std::vector<std::string>& items) {
    SimVectorCount<28>(items.size());
    mItems=items;
    // The original deliberately tests greater-than here. A selection equal
    // to the new size survives and follows subsequent appends.
    if (mSelection>GetItemCount()) mSelection=-1;
}
void CMauiItemList::AddItem(const std::string& s) {
    int index=GetItemCount();
    if (mItems.size()==mItems.capacity()) {
        auto copy=s;
        mItems.reserve(SimVectorAppendCapacity<28>(mItems.size()));
        mItems.push_back(std::move(copy));
    } else mItems.push_back(s);
    if (index<=mSelection) ++mSelection;
}
void CMauiItemList::DeleteItem(int index) {
    if (unsigned(index)>=mItems.size()) return;
    mItems.erase(mItems.begin()+index);
    if (index<mSelection) --mSelection;
    else if (mSelection==GetItemCount()) mSelection=-1;
}
void CMauiItemList::DeleteAllItems() {
    mItems.clear();
    mSelection=-1;
}
void CMauiItemList::SetSelection(int index) {
    mSelection=unsigned(index)<mItems.size() ? index:-1;
}

float CMauiItemList::GetRowHeight() const {
    if (!mFont) return 0;
    const auto& metrics=mFont->Metrics();
    return metrics.externalLeading+metrics.height;
}
int CMauiItemList::VisibleRows() {
    if (!mFont) return 0;
    const float height=mHeight.Get();
    // The max-leading setter just stores the value. Layout uses the font's
    // original external leading, including one trailing row without a gap.
    const float count=(mFont->Metrics().externalLeading+height)/GetRowHeight();
    const auto rows=unsigned(RoundRow(std::floor(count)));
    if (rows>mItems.size()) {
        mTopRow=0;
        return GetItemCount();
    }
    if (unsigned(mTopRow)+rows>mItems.size()) mTopRow=GetItemCount()-int(rows);
    return int(rows);
}
MauiScrollValues CMauiItemList::GetScrollValues(EMauiScrollAxis) {
    const int visible=VisibleRows();
    return {0,float(GetItemCount()),float(mTopRow),float(mTopRow+visible)};
}
void CMauiItemList::Scroll(int visible,int start,float delta) {
    int target=int(unsigned(start)+unsigned(RoundRow(delta)));
    mTopRow=std::clamp(target,0,GetItemCount()-visible);
}
void CMauiItemList::ScrollLines(EMauiScrollAxis,float lines) {
    int rows=VisibleRows();
    Scroll(rows,mTopRow,lines);
}
void CMauiItemList::ScrollPages(EMauiScrollAxis,float pages) {
    int rows=VisibleRows();
    Scroll(rows,mTopRow,static_cast<long double>(rows)*pages);
}
void CMauiItemList::ScrollSetTop(EMauiScrollAxis,float top) {
    Scroll(VisibleRows(),0,top);
}
void CMauiItemList::ShowItem(int index) {
    int rows=VisibleRows();
    if (index<mTopRow || index>=mTopRow+rows) ScrollSetTop(MSA_Vert,float(index));
}
bool CMauiItemList::NeedsScrollBar() {
    int rows=VisibleRows();
    return rows<GetItemCount();
}
int CMauiItemList::HitRow(float y) const {
    if (!mFont) return -1;
    long double dy=static_cast<long double>(y)-mTop.Get();
    const auto& metrics=mFont->Metrics();
    long double row=static_cast<long double>(metrics.externalLeading)+metrics.height;
    long double offset=dy/row;
    unsigned relative=offset>=-0x1p63L && offset<0x1p63L ? unsigned(std::int64_t(offset)):0u;
    unsigned index=relative+unsigned(mTopRow);
    return index<mItems.size() && metrics.height>std::fmod(dy,row) ? int(index):-1;
}

bool CMauiItemList::HandleEvent(const MauiEvent& event) {
    if (CMauiControl::HandleEvent(event)) return true;
    auto notify=[&](const char* method,int index,bool withEvent=false) {
        auto* L=Table().State();
        lua_pushnumber(L,float(index));
        LuaObject arg(L,-1);
        lua_pop(L,1);
        std::vector<LuaObject> result;
        Call(method,result,arg,withEvent ? event.ToLua(L):LuaObject{});
    };
    auto click=[&] {
        if (int row=HitRow(event.y);row>=0)
            notify(event.type==MET_ButtonPress?"OnClick":"OnDoubleClick",row,true);
        return true;
    };
    switch (event.type) {
    case MET_Char:
        switch (event.keyCode) {
        case MKEY_UP:
            SetSelection(std::max(0,mSelection-1));
            ShowItem(mSelection);
            break;
        case MKEY_DOWN:
            SetSelection(std::min(mSelection+1,GetItemCount()-1));
            ShowItem(mSelection);
            break;
        case MKEY_PRIOR:case MKEY_PAGEUP: {
            int top=mTopRow,delta=mSelection-top;
            ScrollPages(MSA_Vert,-1);
            SetSelection(mTopRow==top ? 0:delta+mTopRow);
            break;
        }
        case MKEY_NEXT:case MKEY_PAGEDOWN: {
            int top=mTopRow,delta=mSelection-top;
            ScrollPages(MSA_Vert,1);
            int end=GetItemCount()-1;
            SetSelection(mTopRow==top ? end:std::min(delta+mTopRow,end));
            break;
        }
        case MKEY_HOME:ScrollToTop();SetSelection(0);break;
        case MKEY_END:ScrollToBottom();SetSelection(GetItemCount()-1);break;
        default:
            // Unmapped characters share the original double-click branch.
            return click();
        }
        notify("OnKeySelect",mSelection);
        return true;
    case MET_ButtonPress:case MET_ButtonDClick:return click();
    case MET_MouseMotion: {
        if (!mShowMouseover) return false;
        int old=mMouseover;
        mMouseover=HitRow(event.y);
        if (old!=mMouseover) notify("OnMouseoverItem",mMouseover);
        return true;
    }
    case MET_WheelRotation:ScrollLines(MSA_Vert,event.wheelRotation>0 ? -1:1);return true;
    case MET_MouseExit:
        if (mMouseover!=-1) {
            mMouseover=-1;
            notify("OnMouseoverItem",mMouseover);
        }
        return true;
    default:return false;
    }
}

void CMauiItemList::Draw(PrimitiveBatch& batch,unsigned) {
    auto* renderer=dynamic_cast<IGlyphRenderer*>(&batch);
    if (!mFont || !renderer) return;
    int rows=VisibleRows();
    float left=mLeft.Get(),top=mTop.Get(),right=mRight.Get(),bottom=mBottom.Get();
    auto fill=[&](float y,float end,std::uint32_t color) {
        renderer->SetTexture(BatchTextureCache::Get().Solid(color));
        renderer->DrawQuad({{left,y,0},mColor,{0,0}},{{right,y,0},mColor,{1,0}},
                           {{right,end,0},mColor,{1,1}},{{left,end,0},mColor,{0,1}});
    };
    fill(top,bottom,mColors[1]);
    const auto& metrics=mFont->Metrics();
    const long double height=static_cast<long double>(metrics.height)+metrics.externalLeading;
    auto highlight=[&](int index,std::uint32_t color) {
        if (index>=mTopRow && index<mTopRow+rows) {
            float y=height*(index-mTopRow)+top;
            fill(y,y+metrics.height,color);
        }
    };
    // Selection covers the hover rectangle. Hover text takes precedence.
    if (mShowMouseover) highlight(mMouseover,mColors[5]);
    if (mShowSelection) highlight(mSelection,mColors[3]);
    for (int i=0;i<rows;++i) {
        int index=mTopRow+i;
        if (unsigned(index)>=mItems.size()) break;
        float baseline=height*i+metrics.ascent+top;
        auto color=mShowMouseover && index==mMouseover ? mColors[4]:
                   mShowSelection && index==mSelection ? mColors[2]:mColors[0];
        float width=mWidth.Get();
        if (unsigned(index)>=mItems.size()) break;
        mFont->Draw(mItems[index].c_str(),*renderer,{left,baseline,0},{1,0,0},{0,-1,0},color,width);
    }
}
} // namespace Moho
