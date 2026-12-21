#include "SpatialDB.h"
#include "GridLine.h"
#include <algorithm>
#include <cassert>
#include <climits>
#include <cmath>
#include <stdexcept>

namespace Moho {
namespace {
int Truncate(float x) {
    return x>=-2147483648.f && x<2147483648.f?int(x):INT_MIN;
}
int End(int n) { return int(unsigned(n)+3)>>2; }
SpatialArea MakeArea(int left,int top,int right,int bottom,int minimum) {
    const int x=std::clamp(left>>2,0,65535);
    const int y=std::clamp(top>>2,0,65535);
    const int w=std::max(minimum,std::min(End(right),65535)-x);
    const int h=std::max(minimum,std::min(End(bottom),65535)-y);
    return {std::uint16_t(x),std::uint16_t(y),std::uint16_t(w),std::uint16_t(h)};
}
unsigned Layer(unsigned flags) { return (flags&0x100)?0:(flags&0x200)?1:2; }

} // namespace

// The marker is also cleared if growing the result vector throws.
struct SpatialDB::ClearMarkers {
    Results& results;
    ~ClearMarkers() {
        for (auto* entry:results) entry->mVisited=false;
    }
};

SpatialArea SpatialArea::FromRect(gpg::Rect2i r) {
    return MakeArea(r.x0,r.y0,r.x1,r.y1,1);
}
SpatialArea SpatialArea::FromRect(gpg::Rect2f r) {
    return MakeArea(Truncate(r.x0),Truncate(r.y0),Truncate(r.x1),Truncate(r.y1),1);
}
SpatialArea SpatialArea::FromBox(const gpg::AxisAlignedBox& b) {
    return MakeArea(FloorToInt(b.low.x),FloorToInt(b.low.z),
                    Truncate(std::ceil(b.high.x)),Truncate(std::ceil(b.high.z)),0);
}

SpatialDB::SpatialDB(unsigned mapWidth,unsigned mapHeight)
    : mWidth(mapWidth>>2),mHeight(mapHeight>>2),mMask(mWidth*mHeight-1),mShift(0) {
    if (!mWidth || !mHeight) throw std::invalid_argument("empty spatial grid");
    if (std::uint64_t(mWidth)*mHeight>0x3fffffffu)
        throw std::length_error("spatial grid exceeds original allocation range");
    for (unsigned n=mWidth;n>1;n>>=1) ++mShift;
    for (auto& layer:mCells) layer.resize(mMask+1,nullptr);
}

void SpatialDB::Reserve(std::size_t needed) {
    // The old pool can address at most 65,535 complete 64 KiB blocks.
    // A malformed full-range box would overflow its signed reserve count.
    if (needed>std::size_t(65535)*BlockSize)
        throw std::length_error("spatial area exceeds original allocation range");
    while (mFreeCount<needed) {
        auto block=std::make_unique<Link[]>(BlockSize);
        for (unsigned i=1;i<BlockSize;++i) block[i-1].next=&block[i];
        block[BlockSize-1].next=mFree;
        mBlocks.push_back(std::move(block));
        mFree=mBlocks.back().get();
        mFreeCount+=BlockSize;
    }
}
void SpatialDB::Insert(unsigned index,SpatialEntry& entry) {
    if (!(entry.mFlags&0xf00)) return;
    auto& head=mCells[Layer(entry.mFlags)][index];
    const auto link=mFree;
    mFree=link->next;
    link->item=&entry;
    link->next=head;
    head=link;
    --mFreeCount;
}
void SpatialDB::Erase(unsigned index,SpatialEntry& entry) {
    if (!(entry.mFlags&0xf00)) return;
    auto** slot=&mCells[Layer(entry.mFlags)][index];
    while (*slot && (*slot)->item!=&entry) slot=&(*slot)->next;
    assert(*slot);
    if (!*slot) return;
    auto link=*slot;
    *slot=link->next;
    link->item=nullptr;
    link->next=mFree;
    mFree=link;
    ++mFreeCount;
}

SpatialEntry::~SpatialEntry() { Remove(); }
void SpatialEntry::Add(SpatialArea a) {
    mDatabase.Reserve(unsigned(a.width)*a.height);
    mArea=a;
    unsigned row=(unsigned(a.y)<<mDatabase.mShift)+a.x;
    for (unsigned j=0;j<a.height;++j,row+=mDatabase.mWidth)
        for (unsigned i=0;i<a.width;++i)
            mDatabase.Insert((row+i)&mDatabase.mMask,*this);
}
void SpatialEntry::Remove() {
    unsigned row=(unsigned(mArea.y)<<mDatabase.mShift)+mArea.x;
    for (unsigned j=0;j<mArea.height;++j,row+=mDatabase.mWidth)
        for (unsigned i=0;i<mArea.width;++i)
            mDatabase.Erase((row+i)&mDatabase.mMask,*this);
    mArea={};
}
void SpatialEntry::Move(SpatialArea area) {
    if (area==mArea) return;
    Remove();
    Add(area);
}
void SpatialEntry::Update(const SpatialBoundsSource* source) {
    Move(source?SpatialArea::FromBox(source->Bounds()):SpatialArea{});
}
void SpatialEntry::Update(const gpg::AxisAlignedBox& box) {
    Move(SpatialArea::FromBox(box));
}

void SpatialDB::Collect(unsigned index,unsigned flags,bool line,Results& out) const {
    auto visit=[&](unsigned layer) {
        for (auto link=mCells[layer][index];link;link=link->next) {
            auto entry=link->item;
            if (layer==2 && !(entry->mFlags&flags)) continue;
            if (entry->mVisited) continue;
            out.InsertRange(out.end(),&entry,&entry+1);
            entry->mVisited=true;
        }
    };
    // Line queries visit the mixed layer first. Rectangle queries visit it last.
    if (line && (flags&0xc00)) visit(2);
    if (flags&0x100) visit(0);
    if (flags&0x200) visit(1);
    if (!line && (flags&0xc00)) visit(2);
}

void SpatialDB::Query(SpatialArea a,unsigned flags,Results& out) const {
    out.ResetStorage();
    ClearMarkers cleanup{out};
    const int w=std::min(int(a.width),int(mWidth)-a.x);
    const int h=std::min(int(a.height),int(mHeight)-a.y);
    unsigned row=(unsigned(a.y)<<mShift)+a.x;
    for (int j=0;j<h;++j,row+=mWidth)
        for (int i=0;i<w;++i)
            Collect((row+unsigned(i))&mMask,flags,false,out);
}

void SpatialDB::QueryLine(gpg::Vector3 from,gpg::Vector3 to,unsigned flags,Results& out) const {
    out.ResetStorage();
    ClearMarkers cleanup{out};
    GridLine line(from.x*0.25f,from.z*0.25f,to.x*0.25f,to.z*0.25f,1);
    // Reject endpoints that would leave the original signed loop unable to exit.
    for (float v:{line.x0,line.y0,line.x1,line.y1})
        if (!(v>=-2147483648.f && v<2147483648.f)) return;
    while (float(line.cellX)<=line.x1 && float(line.cellY)<=line.y1) {
        const auto x=unsigned(line.cellX^line.maskX);
        const auto y=unsigned(line.cellY^line.maskY);
        Collect(((y<<mShift)+x)&mMask,flags,true,out);
        const float sx=(float(line.cellX+1)-line.x1)*line.dy;
        const float sy=(float(line.cellY+1)-line.y1)*line.dx;
        if (sy>sx) ++line.cellX;
        else ++line.cellY;
    }
}

} // namespace Moho
