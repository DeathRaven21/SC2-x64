#include "MauiInputCapture.h"
#include "MauiControl.h"

namespace Moho {
MauiCaptureStack& MAUI_InputCaptures() {
    static MauiCaptureStack stack;
    return stack;
}

void MauiCaptureStack::Insert(std::size_t index,CMauiControl* control) {
    // 0x9b8bd0 links the inserted slot first on allocation, then copies the
    // prefix and suffix before unlinking the previous allocation.
    InsertWeak(mStack,index,1,Link(control));
}
void MauiCaptureStack::Erase(std::size_t index,std::size_t count) {
    if (index>mStack.size() || count>mStack.size()-index)
        throw std::out_of_range("Maui capture range");
    if (count) mStack.erase(mStack.begin()+index,mStack.begin()+index+count);
}
void MauiCaptureStack::Add(CMauiControl* control) { Insert(mStack.size(),control); }

void MauiCaptureStack::Remove(CMauiControl* control) {
    for (auto i=mStack.size();i>0;--i) {
        if (mStack[i-1].Get()==control) {
            Erase(i-1,1);
            return;
        }
    }
}
void MauiCaptureStack::Prune() {
    // The original records all expired indices before erasing in ascending
    // order. Earlier erases shift later targets. Keep this observable order.
    std::vector<std::size_t> expired;
    for (std::size_t i=0;i<mStack.size();++i)
        if (!mStack[i].Get()) expired.push_back(i);
    for (auto index:expired) {
        if (index>=mStack.size()) {
            // At 0x9b6f38 the source could start past end. In that case
            // remove the last remaining expired slot within the live range.
            auto dead=std::find_if(mStack.rbegin(),mStack.rend(),[](const Link& link) {
                return !link.Get();
            });
            if (dead==mStack.rend()) break;
            index=std::size_t(mStack.rend()-dead-1);
        }
        Erase(index,1);
    }
}
CMauiControl* MauiCaptureStack::Current() {
    if (Any()) Prune();
    return Any() ? static_cast<CMauiControl*>(mStack.back().Get()) : nullptr;
}
} // namespace Moho
