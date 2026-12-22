#include "influence_host.h"
#include "marker_path_fixture.h"
#include "../src/moho/AiMarker.h"
#include "../src/moho/CAiBrain.h"
#include "../src/moho/PositionSort.h"
#include "../src/moho/GameSort.h"
#include <windows.h>

namespace markerpath {
struct Army : SimArmy {
    Sim* sim=nullptr;
    Sim* GetSim() const override { return sim; }
    CAiBrain* GetBrain() const override { return nullptr; }
    CArmyStats* GetStats() override { return nullptr; }
};
struct Native : Map {
    Sim sim;
    Army army;
    STIMap terrain{256,256};
    AiMarkerUtility graphs;
    Native() {
        army.sim=&sim;sim.mMap=&terrain;sim.mArmies.resize(1);
        Init(sim,army);
    }
    void Start(float scale) {
        graphs.mGraphDistance=scale;
        graphs.mTrees.clear();
    }
    void Add(U i,Point p,const std::vector<std::string>& edges,float cost) {
        auto& node=graphs.mTrees["LandGraph"].mNodes[Name(i)];
        node.mName=Name(i);node.mPosition=Position(p);node.mValue3C=cost;
        node.mAdjacent=edges;
    }
    void Order(const markerpath::Query& q,const std::vector<Point>& points,bool heap) {
        CAiBrain brain;
        brain.mSim=&sim;
        sim.mGraphs=&graphs;
        PositionQuery query(brain);
        auto& v=query.mCandidates;
        for (auto p:points) v.push_back(Position(p));
        if (heap) GameSort(v.begin(),v.end(),0,position_sort::PathCost{graphs,q.graph,Position(q.start)});
        else query.SortPathDistance(Position(q.start),q.graph);
        for (auto& p:v) std::printf(" %u",U(p.y));
        for (auto& item:graphs.mTrees.at("LandGraph").mNodes) {
            auto& node=item.second;
            std::printf(" %d/%x",int(node.mFlag4C),Bits(node.mValue44));
        }
        sim.mGraphs=nullptr;
    }
    void Run(const markerpath::Query& q) {
        auto a=Position(q.start),b=Position(q.goal);
        std::printf("%d %s %s ",int(graphs.HasGraph(q.graph)),graphs.NearestNode(q.graph,a).c_str(),
                    graphs.NearestNodeToward(q.graph,a,b).c_str());
        float distance=-1;
        std::vector<gpg::Vector3> path{{1,2,3},{4,5,6}};
        auto* influence=q.withThreat?&map:nullptr;
        if (q.byName) graphs.FindPath(q.graph,path,distance,q.from,q.to,influence,EThreatType(q.type));
        else graphs.FindPath(q.graph,path,distance,a,b,influence);
        influence::Show(Bits(distance));influence::Show(U(path.size()));
        for (auto& p:path) Show({p.x,p.y,p.z});
        for (auto& entry:graphs.mTrees.at("LandGraph").mNodes) {
            auto& v=entry.second;
            std::printf("%d/%s ",int(v.mFlag4C),v.mPrevious?v.mPrevious->mName.c_str():"");
            influence::Show(Bits(v.mValue44));influence::Show(Bits(v.mValue48));
        }
    }
};
} // namespace markerpath
int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    return markerpath::Cases<markerpath::Native>(argc>1?std::atoi(argv[1]):512);
}
