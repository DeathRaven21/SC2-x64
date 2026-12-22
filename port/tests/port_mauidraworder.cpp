#include "mauicontrol_native.h"
#include "mauidraworder_fixture.h"
#include "../src/moho/MauiDrawOrder.h"
#include "../src/moho/PrimitiveBatch.h"
#include "../src/moho/SimVectorCount.h"
#include "gpg/DListNode.h"

namespace mauitest {
using namespace Moho;
struct Batch : PrimitiveBatch { void Submit() override { std::abort(); } };
struct Control : CMauiControl {
    U id;
    Control(const LuaObject& table,Control* parent,U i):CMauiControl(table,parent),id(i) {}
    void Draw(PrimitiveBatch&,unsigned pass) override { mauitest::Draw(id,pass); }
    void Pause(bool b) override { mauitest::Pause(id,b);CMauiControl::Pause(b); }
};
struct Native : maui64::State {
    std::unique_ptr<Control> nodes[controls];
    Batch batch;
    Native() {
        for (U i=0;i<controls;++i) {
            Run("c={}");
            nodes[i]=std::make_unique<Control>(Global("c"),i?nodes[Parent(i)].get():nullptr,i);
            if (!i) nodes[i]->mRootFrame=nodes[i].get();
        }
    }
    void Set(U i,float depth,float alpha,U pass,bool hidden,bool dead) {
        auto& c=*nodes[i];
        c.mDepth.Set(depth);
        c.mAlpha=alpha;
        c.mRenderPass=pass;
        c.mHidden=hidden;
        c.mDestroyed=dead;
    }
    void Build(bool dirty,U pass) {
        auto& c=*nodes[0];
        c.mDirty=dirty;
        c.RebuildDrawOrder();
        auto& list=c.mDrawOrder;
        std::printf(" /%u.%d",U(list.capacity()),c.mDirty);
        for (auto* p:list) Item(static_cast<Control*>(p)->id);
        for (auto& p:nodes) std::printf(" %08x",Bits(p->mCachedDepth));
        if (list.empty()) return;
        auto slot=pass%list.size();
        auto* saved=list[slot];
        list[slot]=nullptr;
        c.DrawControls(batch,pass);
        list[slot]=saved;
    }
    void PauseTree(bool paused) { nodes[0]->CMauiControl::Pause(paused); }
    void Standalone(U count,U available,U seed) {
        maui_order::Controls order;
        for (U i=0;i<count;++i) {
            auto* c=nodes[Next(seed)%controls].get();
            auto pos=(i%4)?i:Next(seed)%(i+1);
            maui_order::Insert(order,pos,c);
        }
        if (available==~0u) maui_order::Sort(order);
        else {
            maui_order::Controls scratch(available);
            maui_order::Sort(order,scratch.data(),scratch.size());
        }
        std::printf(" /%u",U(order.capacity()));
        for (auto* p:order) Item(static_cast<Control*>(p)->id);
    }
};
} // namespace mauitest
int main(int argc,char** argv) {
    using namespace mauitest;
    gpg::DListNode root,node;
    node.MoveToTailOf(&root);
    node.Unlink();
    Check(root.Empty() && node.Empty());
    try { Moho::SimVectorAppendCapacity<4>(0x3fffffffu);Check(false); }
    catch (const std::length_error& e) { Check(!std::strcmp(e.what(),"vector<T> too long")); }
    return Cases<Native>(argc,argv);
}
