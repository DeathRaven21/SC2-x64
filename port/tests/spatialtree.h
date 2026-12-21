#pragma once
#include "../src/moho/SpatialTreeInternals.h"
#include "spatialtree_fixture.h"

namespace Moho {
struct SpatialTreeProbe {
    static const spatial::Storage& Get(const SpatialTree& tree) { return *tree.mStorage; }
    static void Refresh(SpatialTreeEntry& e) { e.mBucket->Refresh(); }
};
} // namespace Moho
namespace tree {
using namespace Moho;

struct Native {
    SpatialTree db;
    SpatialTreeEntry slots[Slots];
    static gpg::AxisAlignedBox Convert(const Box& b) {
        return {{b.low.x,b.low.y,b.low.z},{b.high.x,b.high.y,b.high.z}};
    }
    void Resize(int w,int h) { db.Resize(w,h); }
    bool Has(int i) const { return slots[i].Attached(); }
    void Attach(int i,U flags) { slots[i].Attach(db,&slots[i],flags); }
    void AttachAt(int i,U flags,const Box& box) { slots[i].Attach(db,&slots[i],flags,Convert(box)); }
    void Detach(int i) { slots[i].Detach(); }
    void Key(int i,float key) { slots[i].SetOrder(key); }
    void Move(int i,const Box& box) { slots[i].Update(Convert(box)); }
    void Refit(int i) { slots[i].Refit(); }
    void Refresh(int i) { SpatialTreeProbe::Refresh(slots[i]); }
    void List(Digest& h,const std::list<spatial::Item>& list,bool located) {
        h.Add(U(list.size()));
        for (auto& item:list) {
            Check(item.entry==item.object);
            if (located) h.Data(&item.bounds,6);
            h.Add(item.flags);
            h.Add(Bits(item.order));
            h.Add(U(item.entry-slots)+1);
        }
    }
    void Cell(Digest& h,const spatial::Bucket& cell) {
        h.Add(cell.changes);
        h.Add(cell.mask);
        h.Data(&cell.bounds,6);
        for (auto& list:cell.lists) List(h,list,true);
    }
    void Node(Digest& h,const spatial::Node& node) {
        h.Data(&node.rect,4);
        h.Add(node.level);
        h.Data(node.counts,4);
        h.Data(&node.bounds,6);
        for (int i=0;i<16;++i) {
            if (node.level) Node(h,node.children[i]);
            else Cell(h,node.cells[i]);
        }
    }
    void Show(int k) {
        auto& s=SpatialTreeProbe::Get(db);
        Digest h;
        for (int x:{s.width,s.height,s.cols,s.rows,s.depth}) h.Add(x);
        List(h,s.pending,false);
        Cell(h,s.outside);
        if (s.roots[0]) {
            for (U mask:{0u,0x100u,0x400u,0x200u,0x800u,0x1ffu,0x20u}) {
                h.Add(s.roots[0]->EmptyFor(mask));
                h.Add(s.outside.EmptyFor(mask));
            }
        }
        U all=0;
        for (auto& node:s.roots) if (node) { Node(h,*node); ++all; }
        std::printf("%d %08x %u\n",k,h.word,all);
    }
};
} // namespace tree
