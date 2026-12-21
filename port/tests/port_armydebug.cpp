#include "army_debug_fixture.h"
#include "../src/moho/ArmyDebug.h"
#include "../src/moho/CAiBrain.h"
#include "../src/moho/HeightMap.h"
#include "../src/moho/STIMap.h"
#include "../src/moho/Sim.h"
#include "../src/moho/SimArmy.h"
#include "../src/moho/SimConsole.h"
#include <algorithm>

namespace armydebug {
using namespace Moho;
struct Native : SimArmy {
    mutable Sim sim;
    CAiBrain brain;
    HeightMap heights;
    STIMap map;
    ScenarioGraphs graphs;
    Sim* GetSim() const override { return &sim; }
    CAiBrain* GetBrain() const override { std::abort(); }
    CArmyStats* GetStats() override { std::abort(); }
    template<class T> void Set(const char* name,T value) {
        auto* var=dynamic_cast<TSimConVar<T>*>(CSimConCommand::Find(name));
        Check(var!=nullptr);
        var->Get(sim)=value;
    }
    explicit Native(const Case& c) : heights(c.w,c.h),map(heights) {
        SIM_RegisterVariables();
        Set("AI_RenderDebugPlayableRect",c.rect);Set("AI_DebugPathGraphs_Type",c.type);
        std::copy(c.heights.begin(),c.heights.end(),heights.Data());
        Check(map.SetPlayableArea({c.x,c.z,c.w,c.h}));
        sim.mMap=&map;sim.mFocusArmy=c.focus ? 1:0;
        sim.mGraphs=&graphs;
        mConstant.mIndex=1;mVariable.mUnknown10C=c.hidden;
        brain.mArmy=this;brain.mSim=&sim;
        for (U i=0;i<c.data.size();i+=2) brain.mAttackVectors.push_back({c.data[i],c.data[i+1]});
        auto& tree=graphs.mTrees[c.Graph()];
        tree.mName="test";
        for (U i=0;i<3;++i) {
            auto& node=tree.mNodes[nodes[i]];
            node.mName=nodes[i];node.mPosition=c.pos[i];
            node.mAdjacent={nodes[(i+1)%3],c.missingEdge && i==2 ? "x":nodes[(i+2)%3]};
        }
    }
    void Playable() { DrawPlayableArea(sim,*this); }
    void Attack() { DrawAttackVectors(brain); }
    void Graph() { DrawPathGraph(brain);Check(graphs.mTrees.begin()->second.mNodes.size()==3); }
    void Copy(U n) {
        auto graph=graphs.mTrees.begin()->second;
        Check(graph.mNodes.size()==3);
        for (int i=0;i<12;++i) {
            std::string name(1,char(n&1?'d'+i:'o'-i));
            auto& node=graph.mNodes[name];
            Check(node.mName.empty() && node.mAdjacent.empty() && node.mValue3C==0);
            node.mPosition={float(i),float(i+1),float(i+2)};
            Check(&graph.mNodes[name]==&node);
        }
        auto& from=graph.mNodes.begin()->second;
        auto snan=floats::FromBits(0x7f812345u);
        from.mPosition={snan,snan,snan};from.mValue3C=from.mValue44=from.mValue48=snan;
        auto nodes=graph.mNodes;
        auto& first=nodes.begin()->second;
        for (auto value:{first.mPosition.x,first.mPosition.y,first.mPosition.z,
                         first.mValue3C,first.mValue44,first.mValue48})
            Check(floats::Bits(value)==0x7fc12345u);
        graph={};
        Check(nodes.size()==15);
        for (auto& pair:nodes) floats::Print(pair.second.mPosition.x);
        for (auto it=nodes.rbegin();it!=nodes.rend();++it) floats::Print(it->second.mPosition.z);
    }
    void Dump(bool missing) {
        if (!sim.mPendingRequest) { std::puts("-");return; }
        auto& lines=sim.PendingDraw().lines;
        Check(sim.mPendingRequest.use_count()==1);
        std::printf("%u ",U(lines.size()));
        for (U i=0;i<lines.size();++i) {
            auto& line=lines[i];
            if (missing && i>=23) {
                if (i==23) Check(line.end.x==0 && line.end.y==0 && line.end.z==0);
                floats::Print(line.first);floats::Print(line.last);
            } else floats::Print(line);
        }
        lines.clear();
        std::puts("");
    }
    ~Native() {
        std::weak_ptr<draw::DebugDraw> weak=sim.mPendingRequest;
        sim.mPendingRequest=std::make_shared<draw::DebugDraw>();
        Check(weak.expired());
        sim.mPendingRequest.reset();
    }
};
} // namespace armydebug
int main(int argc,char** argv) { return armydebug::Cases<armydebug::Native>(argc,argv); }
