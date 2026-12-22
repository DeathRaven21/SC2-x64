#include "mauicontrol_native.h"
#include "mauitreewheel_fixture.h"
#include "../src/moho/MauiControlLua.h"
#include "../src/moho/MauiTreeWheel.h"
#include "../src/moho/PrimitiveBatch.h"
#include <iterator>
#include <stdexcept>

namespace treewheel {
using namespace Moho;
using Tree=MauiTreeWheelEntry::Tree;

static void Fill(Tree& t,U n) {
    for (U i=0;i<n;++i) t.emplace(Name(i),MauiTreeWheelEntry::Payload{i,i+1,i+2});
}
struct Native : maui64::State {
    MauiControlLua owner{vm.Get()};
    CMauiControl* root=nullptr;
    CMauiTreeWheel* wheel=nullptr;
    Tree tree;
    Native() {
        MAUI_RegisterTreeWheelMethods(vm.Get());
        Run("root={} assert(not pcall(InternalCreateTreeWheel,{}))");
        root=&owner.Create<CMauiControl>(Global("root"));
        root->mRootFrame=root;
    }
    void Start() {
        Check(root->mChildren.size()==1);
        wheel=dynamic_cast<CMauiTreeWheel*>(root->mChildren[0]);
        Check(wheel && !wheel->mValue && wheel->mEntries.empty());
        auto ref=wheel->GetDerivedObjectRef();
        Check(ref.mObj==wheel && ref.mType==wheel->GetClass() &&
              !std::strcmp(ref.mType->GetName(),"CMauiTreeWheel"));
    }
    void Slots(U pass) {
        struct Batch final : PrimitiveBatch { void Submit() override { std::abort(); } } batch;
        wheel->Draw(batch,pass);
        batch.Flush();
        wheel->Dump();
        Check(!wheel->HandleEvent(MauiEvent{}));
    }
    void Populate(U n) {
        try { wheel->ReserveEntries(CMauiTreeWheel::MaxEntries+1);std::abort(); }
        catch (const std::length_error& e) { Check(!std::strcmp(e.what(),"vector<T> too long")); }
        wheel->ReserveEntries(n);
        wheel->mEntries.resize(n);
        for (U i=0;i<n;++i) {
            auto& entry=wheel->mEntries[i];
            entry.name=Name(i);
            for (U j=0;j<3;++j) Fill(entry.groups[j].items,(1u<<((i+j)%4))-1);
        }
    }
    void Initialize(U n) { Fill(tree,n); }
    void Erase(U i,U j) {
        auto end=std::next(tree.begin(),j);
        auto after=tree.erase(std::next(tree.begin(),i),end);
        Check(after==end);
        std::printf("%u:",unsigned(tree.size()));
        for (auto& item:tree)
            std::printf("%s/%u ",item.first.c_str(),item.second[0]);
    }
    void End() {
        root->Destroy();
        Check(wheel->mDestroyed);
        owner.Collect();
    }
};
} // namespace treewheel
int main(int argc,char** argv) { return treewheel::Run<treewheel::Native>(argc,argv); }
