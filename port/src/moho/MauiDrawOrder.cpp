#include "MauiDrawOrder.h"
#include "MauiControl.h"
#include "SimVectorCount.h"
#include <algorithm>
#include <cmath>
#include <memory>
#include <new>
#include <numeric>

namespace Moho {
namespace maui_order {
namespace {
using Range=CMauiControl**;
using Size=std::size_t;
constexpr Size runSize=32;
bool Before(CMauiControl* a,CMauiControl* b) { return a->mCachedDepth<b->mCachedDepth; }

// Depth can be unordered. Match the individual comparisons and the run
// boundaries of the original stable sort instead of assuming a total order.
void Insertion(Range items,Size count) {                                       // 0x98a410
    for (Size i=1;i<count;++i) {
        auto* item=items[i];
        if (Before(item,items[0])) {
            std::copy_backward(items,items+i,items+i+1);                       // 0x98af30
            items[0]=item;
        } else {
            Size j=i;
            for (;j && Before(item,items[j-1]);--j) items[j]=items[j-1];
            items[j]=item;
        }
    }
}

// The left source can be a temporary buffer and the output can overlap
// the right source. Equal depths retain their traversal order.
void Forward(Range a,Size left,Range b,Size right,Range out) {                  // 0x98abf0, 0x98b140, 0x98b2b0
    while (left && right) {
        if (Before(*b,*a)) { *out++=*b++;--right; }
        else { *out++=*a++;--left; }
    }
    while (left) { *out++=*a++;--left; }
    while (right) { *out++=*b++;--right; }
}

void MergeRuns(Range items,Size count,Size step,Range out) {                    // 0x98a930, 0x98aa60
    while (count>step) {
        const Size right=std::min(count-step,step);
        Forward(items,step,items+step,right,out);
        items+=step+right;
        out+=step+right;
        count-=step+right;
    }
    std::copy_n(items,count,out);
}

void Buffered(Range items,Size count,Range scratch) {                          // 0x989f30
    for (Size i=0;i<count;i+=runSize) Insertion(items+i,std::min(runSize,count-i));
    for (Size step=runSize;step<count;step*=4) {
        MergeRuns(items,count,step,scratch);
        MergeRuns(scratch,count,step*2,items);
    }
}

void Rotate(Range items,Size left,Size right,Range scratch,Size available) {     // 0x98a6c0
    if (!left || !right) return;
    if (left<=right && left<=available) {
        std::copy_n(items,left,scratch);
        std::copy_n(items+left,right,items);                                   // 0x98b030
        std::copy_n(scratch,left,items+right);
    } else if (right<=available) {
        std::copy_n(items+left,right,scratch);
        std::copy_backward(items,items+left,items+left+right);
        std::copy_n(scratch,right,items);                                      // 0x98b0c0
    } else {                                                                   // 0x98b330
        const Size n=left+right;
        for (Size k=std::gcd(n,left);k>0;--k) {
            auto* old=items[k];
            Size i=k;
            for (Size j=(i+left)%n;j!=k;j=(i+left)%n) {
                items[i]=items[j];
                i=j;
            }
            items[i]=old;
        }
    }
}

Size Split(Range items,Size n,CMauiControl* pivot,bool upper) {                 // 0x98ad40, 0x98ada0
    Size first=0;
    while (n) {
        const Size half=n/2;
        auto* item=items[first+half];
        if (upper ? !Before(pivot,item) : Before(item,pivot)) {
            first+=half+1;
            n-=half+1;
        } else n=half;
    }
    return first;
}

void Merge(Range items,Size left,Size right,Range scratch,Size available,Range end) { // 0x98a010
    Range mid=items+left;
    if (left+right==2) {
        // The original tests the sum before the counts. Empty right runs
        // can still compare against the following item in the outer range.
        if (left && mid!=end && Before(*mid,*items)) std::swap(*mid,*items);
        return;
    }
    if (!left || !right) return;
    if (left<=right && left<=available) {
        std::copy_n(items,left,scratch);                                       // 0x98a580, 0x98ab50
        Forward(scratch,left,mid,right,items);                                 // 0x98a5e0
    } else if (right<=available) {                                             // 0x98ac80
        std::copy_n(mid,right,scratch);
        Size out=left+right;
        while (left && right) {
            if (Before(scratch[right-1],items[left-1])) items[--out]=items[--left];
            else items[--out]=scratch[--right];
        }
        while (right) items[--out]=scratch[--right];
    } else {
        Size a=left/2,b=right/2;
        if (left>right) b=Split(mid,right,items[a],false);
        else a=Split(items,left,mid[b],true);
        Rotate(items+a,left-a,b,scratch,available);
        Merge(items,a,b,scratch,available,end);
        Merge(items+a+b,left-a,right-b,scratch,available,end);
    }
}

void SortRange(Range items,Size n,Range scratch,Size available,Range end) {     // 0x989d20
    if (n<=runSize) { Insertion(items,n);return; }
    const Size left=(n+1)/2;
    if (left<=available) {
        Buffered(items,left,scratch);
        Buffered(items+left,n-left,scratch);
    } else {
        SortRange(items,left,scratch,available,end);
        SortRange(items+left,n-left,scratch,available,end);
    }
    Merge(items,left,n-left,scratch,available,end);
}
} // namespace

void Insert(Controls& order,std::size_t position,CMauiControl* c) {
    if (position>order.size()) throw std::out_of_range("Maui draw order index");
    if (order.size()==order.capacity()) order.reserve(SimVectorAppendCapacity<4>(order.size()));
    order.insert(order.begin()+position,c);
}
void Sort(Controls& order,CMauiControl** scratch,std::size_t available) {
    if (!order.empty()) SortRange(order.data(),order.size(),scratch,available,order.data()+order.size());
}
void Sort(Controls& order) {
    auto n=order.size()>runSize?(order.size()+1)/2:0;
    std::unique_ptr<CMauiControl*[]> scratch;
    while (n) {                                                               // 0x989e80, 0x98a2d0
        scratch.reset(new(std::nothrow) CMauiControl*[n]);
        if (scratch) break;
        n/=2;
    }
    Sort(order,scratch.get(),n);
}
} // namespace maui_order

void CMauiControl::RebuildDrawOrder() {
    if (mDestroyed) return;
    bool changed=false;
    for (auto* c=this;c;c=c->Next(this)) {
        if (c->IsHidden()) continue;
        const float depth=c->mDepth.Get();
        if (depth!=c->mCachedDepth) {
            c->mCachedDepth=depth;
            changed=true;
        }
    }
    if (!changed && !mDirty) return;
    mDrawOrder.clear();
    for (auto* c=this;c;c=c->Next(this))
        if (!c->mDestroyed) maui_order::Insert(mDrawOrder,mDrawOrder.size(),c);
    maui_order::Sort(mDrawOrder);
    mDirty=false;
}

void CMauiControl::DrawControls(PrimitiveBatch& batch,unsigned pass) {
    if (mDestroyed) return;
    for (std::size_t i=0;i<mDrawOrder.size();++i) {
        auto* c=mDrawOrder[i];
        if (!c || c->IsHidden() || std::fabs(c->mAlpha)<.001f) continue;
        if (pass&c->mRenderPass) c->Draw(batch,pass);
    }
}

void CMauiControl::Pause(bool paused) {
    for (std::size_t i=0;i<mChildren.size();) {
        auto* child=mChildren[i];
        child->Pause(paused);
        if (i<mChildren.size() && mChildren[i]==child) ++i;
    }
}
} // namespace Moho
