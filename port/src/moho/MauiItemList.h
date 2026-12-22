#pragma once
#include "MauiControl.h"
#include "D3DFont.h"

namespace Moho {
class CMauiItemList final : public CMauiControl {
public:
    CMauiItemList(const LuaObject& table,CMauiControl* parent=nullptr);        // 0x99d2a0
    static void RegisterReflection();
    gpg::RType* GetClass() const override;                                     // 0x99cfd0
    gpg::RRef GetDerivedObjectRef() override;                                  // 0x99cff0
    void Dump() override;                                                      // 0x99d4c0
    void Draw(PrimitiveBatch&,unsigned) override;                              // 0x99d920
    bool HandleEvent(const MauiEvent&) override;                              // 0x99e000

    void SetFont(CD3DFont::Ptr);                                               // 0x99d570
    using Colors=std::array<std::uint32_t,6>;
    void SetColors(const Colors& colors) { mColors=colors; }                   // 0x99d660
    void SetMaxExternalLeading(float max) { mMaxExternalLeading=max; }         // 0x99d070
    void SetItems(const std::vector<std::string>&);                            // 0x99d6a0
    int GetItemCount() const { return int(mItems.size()); }                    // 0x99d080
    bool Empty() const { return mItems.empty(); }
    const std::string& GetItem(int index) const { return mItems.at(index); }   // 0x99d0d0
    void ModifyItem(int index,const std::string& s) { mItems.at(index)=s; }    // 0x99d6e0
    void AddItem(const std::string&);                                          // 0x99d750
    void DeleteItem(int index);                                                // 0x99d810
    void DeleteAllItems();                                                    // 0x99d8b0
    void SetSelection(int index);                                              // 0x99d8e0
    int GetSelection() const { return mSelection; }                            // 0x99d0f0
    void ShowSelection(bool show) { mShowSelection=show; }                     // 0x99d100
    void ShowMouseoverItem(bool show) { mShowMouseover=show; }                 // 0x99d110
    int GetTopRowIndex() const { return mTopRow; }                             // 0x99d120
    float GetStringAdvance(const char*) const;                                // 0x99d130
    int HitRow(float y) const;                                                 // 0x99df60
    bool IsScrollable(EMauiScrollAxis axis) override { return axis==MSA_Vert; } // 0x99d150
    MauiScrollValues GetScrollValues(EMauiScrollAxis) override;                // 0x99e3d0
    void ScrollLines(EMauiScrollAxis,float) override;                          // 0x99e450
    void ScrollPages(EMauiScrollAxis,float) override;                          // 0x99e4b0
    void ScrollSetTop(EMauiScrollAxis,float) override;                         // 0x99e530
    int VisibleRows();                                                         // 0x99e590
    void ScrollToTop() { ScrollSetTop(MSA_Vert,0); }                           // 0x99e6b0
    void ScrollToBottom() { ScrollSetTop(MSA_Vert,float(GetItemCount())); }    // 0x99e6c0
    void ShowItem(int index);                                                  // 0x99e710
    bool NeedsScrollBar();                                                     // 0x99e740
    float GetRowHeight() const;                                                // 0x99e780

    CD3DFont::Ptr mFont;                                                       // +0x130
    // Foreground and background, in normal, selected and hover order.
    Colors mColors{0xff808080,0xff000000,0xff000000,0xff808080,0xffa0a0a0,0xff202020};
    std::vector<std::string> mItems;                                           // +0x14c
    int mSelection=-1,mMouseover=-1;                                           // +0x15c,+0x160
    bool mShowSelection=true,mShowMouseover=false;                             // +0x164,+0x165
    float mMaxExternalLeading=0;                                               // +0x168
    int mTopRow=0;                                                             // +0x16c
private:
    void Scroll(int visible,int start,float delta);
};
void MAUI_RegisterItemListMethods(lua_State*);
} // namespace Moho
