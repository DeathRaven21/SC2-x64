#include "mauiframe_native.h"
#include "mauiitemlist_fixture.h"
#include "../src/moho/MauiItemList.h"

namespace mauitest {
struct Native : FrameRoot {
    CMauiItemList* child=nullptr;
    Native() { MAUI_RegisterItemListMethods(vm.Get()); }
    void Direct() {
        CMauiItemList list(Global("manual"));
        Check(!list.mParent && !list.mMaxExternalLeading);
        list.SetFont({});
        list.SetMaxExternalLeading(-3.125f);
        Check(list.mMaxExternalLeading==-3.125f);
        list.SetColors({1,2,3,4,5,6});
        for (U k=0;k<6;++k) Check(list.mColors[k]==1+k);
        list.ShowSelection(false);
        list.ShowMouseoverItem(true);
        Check(!list.mShowSelection && list.mShowMouseover);
        list.SetItems(std::vector<std::string>(3,"A long string remains copied"));
        Check(list.GetItemCount()==3 && !list.Empty());
        Check(list.GetItem(1)=="A long string remains copied");
        list.SetSelection(2);
        list.SetItems(std::vector<std::string>(2,"A long string remains copied"));
        Check(list.GetSelection()==2 && list.GetItemCount()==2);
        Run("assert(moho.item_list_methods.AddItem(manual,'extra')==manual)");
        Check(list.GetSelection()==3 && list.GetItemCount()==3);
        list.SetItems({});
        Check(list.GetSelection()==-1 && list.Empty());
        list.DeleteAllItems();
        Run("local f=moho.item_list_methods assert(not pcall(f.GetItem,manual,0)) "
            "assert(not pcall(f.ModifyItem,manual,0,'x')) assert(not pcall(f.AddItem,manual,nil))");
        Check(list.Empty());
        Run("assert(moho.item_list_methods.SetNewColors(manual,'badxyz',nil)==manual)");
        Check(!list.mColors[0] && list.mColors[1]==2 && list.mColors[5]==6);
    }
    void BindChild() {
        child=dynamic_cast<CMauiItemList*>(frame->Next(frame.get()));
        Check(child);
        auto ref=child->GetDerivedObjectRef();
        Check(ref.mType==child->GetClass() && ref.mObj==child);
        Check(std::strcmp(ref.mType->GetName(),"CMauiItemList")==0);
        Check(child->IsScrollable(MSA_Vert) && !child->IsScrollable(MSA_Horz));
    }
    float Row() { return child->GetRowHeight(); }
    U Hit(float y) { return child->HitRow(y); }
    void Draw(U i) {
        child->mColor=Style{i}.Color(3);
        Target renderer;
        child->Draw(renderer,i);
    }
    void Scroll(U axis,U op,float value) {
        EMauiScrollAxis a=EMauiScrollAxis(axis);
        if (op==0) child->ScrollLines(a,value);
        if (op==1) child->ScrollPages(a,value);
        if (op==2) child->ScrollSetTop(a,value);
    }
    void Log() {
        dump=true;
        child->Dump();
        dump=false;
    }
    bool Event(U type,U key,int wheel,float y) {
        MauiEvent e;
        e.type=EMauiEventType(type);
        e.x=7;e.y=y;e.wheelRotation=wheel;e.wheelDelta=120;
        e.keyCode=key;e.rawKeyCode=key+7;e.modifiers=8;
        int before=lua_gettop(vm.Get());
        bool handled=child->HandleEvent(e);
        Check(before==lua_gettop(vm.Get()));
        return handled;
    }
    void Snapshot() {
        for (auto c:child->mColors) geometry.Word(c);
        geometry.Word(child->GetItemCount());
        geometry.Word(U(child->mItems.capacity()));
        geometry.Word(child->GetSelection());
        geometry.Word(child->mMouseover);
        geometry.Word(child->mShowSelection|(child->mShowMouseover<<8));
        geometry.Word(Bits(child->mMaxExternalLeading));
        geometry.Word(child->GetTopRowIndex());
        geometry.Word(Bits(child->GetStringAdvance("AV test")));
        geometry.Word(child->NeedsScrollBar());
        for (float x:child->GetScrollValues(MSA_Horz)) geometry.Word(Bits(x));
    }
};
} // namespace mauitest
int main(int argc,char** argv) {
    mauitest::Sink sink;
    gpg::GetLogBuffer()->AddTarget(&sink);
    return mauitest::ListCases<mauitest::Native>(argc,argv);
}
